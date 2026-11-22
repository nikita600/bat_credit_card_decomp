#!/usr/bin/env python3
"""Build / refresh config/layout/rename_map.tsv, the inventory of every function, data symbol and type of the C code base.

Read-only with respect to the sources. The map is the single place where new (original-style) names are decided;
a later tool applies it to config/symbols/symbol_addrs*.txt (and so to the asm) and to the C code.

Key of a row: (module, address). Addresses overlap between overlays, so the module is part of the key.
Types have no address; their key is (types, '', old_name).

Columns:
  module     main | ovl1..ovl6 | types
  address    0x8XXXXXXX (empty for types)
  kind       func | data | jtbl | type
  old_name   current name (a func_/D_/jtbl_ placeholder, or an earlier name from Ghidra / by hand)
  new_name   the decided name (empty = not decided yet)
  status     unnamed (placeholder, nothing decided) | legacy (has an earlier name, to be reviewed)
             | proposed | confirmed  (the last two are set by hand / by the naming pass, never by this script)
  size       size from symbol_addrs (hex) if known
  defined_in C file with the definition (or header with the declaration)
  refs       number of mentions in src/ include/ tools/
  aliases    other names seen for the same address (asm-label tricks, _2 variants)
  evidence   why the new name was chosen (string, caller, behaviour); filled by hand
  desc       first sentence of the description comment of the function (from the C code)

Re-running keeps new_name / status / evidence of existing rows (matched by module+address+old_name).

  python3 tools/rename_inventory.py            # refresh config/layout/rename_map.tsv
  python3 tools/rename_inventory.py --stats    # only print the statistics
"""
import csv, glob, os, re, sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modules

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAP = os.path.join(ROOT, 'config', 'layout', 'rename_map.tsv')
COLS = ['module', 'address', 'kind', 'old_name', 'new_name', 'status', 'size', 'defined_in', 'refs', 'aliases',
        'evidence', 'desc']

PLACEHOLDER = re.compile(r'^(func|D|jtbl)_([0-9A-Fa-f]{8})(_\w+)?$')
ADDR_ID = re.compile(r'\b(func|D|jtbl)_([0-9A-Fa-f]{8})\b')
SYM_LINE = re.compile(r'^\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(?:\s*//\s*(.*))?')
# Address marker line "// 0x80090400" or "/* 0x80090400 */"; the description comment stands either right after it
# (newer files) or right before it (older files); then the function header line.
FUNC_DEF = re.compile(
    r'^(?://|/\*)[ \t]*(0x[0-9A-Fa-f]{8})[^\n]*\n((?:\s*/\*.*?\*/[ \t]*\n)*)'
    r'[ \t]*(?:static\s+|inline\s+|extern\s+)*[\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:__attribute__\(\([^)]*\)\)\s*)?\{',
    re.M | re.S)
def comment_before(txt, pos):
    """The /* ... */ block that ends right before position pos (only blank space between), or ''."""
    head = txt[:pos].rstrip()
    if not head.endswith('*/'):
        return ''
    blk = head[head.rfind('/*'):]
    if blk.count('/*') != 1 or re.match(r'/\*\s*(cflags|0x[0-9A-Fa-f]{8})', blk):
        return ''
    return blk


TYPE_DEF = re.compile(r'^\s*(?:typedef\s+(?:struct|union|enum)\s*(?:\w+)?\s*\{|typedef\s+[^;{]+?\b(\w+)\s*;|'
                      r'(?:struct|union|enum)\s+(\w+)\s*\{)', re.M)
TYPEDEF_CLOSE = re.compile(r'^\}\s*(\w+)\s*;', re.M)


def read(p):
    with open(p, encoding='utf8', errors='replace', newline='') as f:
        return f.read().replace('\r\n', '\n')


def first_sentence(block):
    t = re.sub(r'/\*+|\*+/|^\s*\*', ' ', block, flags=re.M)
    t = re.sub(r'\s+', ' ', t).strip()
    m = re.match(r'(.+?[.;])(\s|$)', t)
    s = (m.group(1) if m else t)
    return s[:200]


def module_of_header(path):
    b = os.path.basename(path)
    m = re.match(r'(ovl\d)\.h$', b)
    return m.group(1) if m else None


def main():
    mods = {n: modules.Module(n) for n in modules.NAMES if os.path.exists('config/%s.yaml' % n) or n == 'main'} \
        if os.chdir(ROOT) is None else {}

    rows = {}   # (module, address) -> dict

    def row(mod, addr, name):
        key = (mod, addr.upper().replace('0X', '0x'))
        r = rows.get(key)
        if r is None:
            r = rows[key] = dict(module=mod, address=key[1], kind='', names=[], size='', defined_in='', refs=0,
                                 desc='')
        if name and name not in r['names']:
            r['names'].append(name)
        return r

    # 1. config/symbols/symbol_addrs*.txt
    for n, m in mods.items():
        for f in (m.symbol_files if m.is_main else m.symbol_files[1:]):
            for line in read(f).split('\n'):
                s = SYM_LINE.match(line)
                if not s:
                    continue
                name, addr, rest = s.group(1), s.group(2), s.group(3) or ''
                addr = '0x%08X' % int(addr, 16)
                r = row(n, addr, name)
                t = re.search(r'type:(\w+)', rest)
                if t:
                    r['kind'] = {'func': 'func'}.get(t.group(1), 'data')
                sz = re.search(r'size:(0x[0-9A-Fa-f]+)', rest)
                if sz:
                    r['size'] = sz.group(1)
                if not r['defined_in']:
                    r['defined_in'] = ''
                r['sym'] = name

    # 2. function definitions in C: address comment -> name + description
    for n, path in modules.all_sources():
        txt = read(path)
        rel = os.path.relpath(path, ROOT).replace('\\', '/')
        for d in FUNC_DEF.finditer(txt):
            addr = '0x%08X' % int(d.group(1), 16)
            name = d.group(3)
            r = row(n, addr, name)
            r['kind'] = 'func'
            r['defined_in'] = rel
            r['cname'] = name
            blk = comment_before(txt, d.start()) or d.group(2).strip()
            if blk:
                r['desc'] = first_sentence(blk)

    # 3. every placeholder mentioned anywhere (data, jump tables, callees)
    files = []
    for pat in ('src/**/*.c', 'include/*.h', 'tools/**/*.py'):
        files += glob.glob(os.path.join(ROOT, pat), recursive=True)
    known_mods = list(mods)
    ovl_range = {}      # overlay image + 0x1000 bytes of bss; anything outside belongs to the EXE
    for n_, m_ in mods.items():
        if n_ != 'main' and os.path.exists(m_.orig):
            ovl_range[n_] = (m_.base, m_.base + os.path.getsize(m_.orig) - m_.hdr + 0x1000)
    by_addr = defaultdict(list)
    for (mod, addr), r in rows.items():
        by_addr[addr].append(mod)
    for path in sorted(files):
        rel = os.path.relpath(path, ROOT).replace('\\', '/')
        txt = read(path)
        fmod = None
        mm = re.match(r'src/reimpl/overlay(\d)/', rel)
        if mm:
            fmod = 'ovl' + mm.group(1)
        elif rel.startswith('src/reimpl/'):
            fmod = 'main'
        elif rel.startswith('include/'):
            fmod = module_of_header(rel)
        for a in ADDR_ID.finditer(txt):
            kindp, hexa = a.group(1), a.group(2)
            addr = '0x%08X' % int(hexa, 16)
            if fmod and fmod != 'main' and (fmod, addr) not in rows and ('main', addr) in rows:
                mod = 'main'      # overlay code calling / reading an EXE symbol
            elif fmod:
                mod = fmod
            else:
                cands = by_addr.get(addr, [])
                mod = cands[0] if len(cands) == 1 else ('main' if 'main' in cands or not cands else cands[0])
                if not cands and kindp == 'func' and int(hexa, 16) >= 0x8008CC90:
                    mod = 'ovl?'      # overlay code declared in a main header, overlay not known yet
            if mod in ovl_range and mod != 'main' and (mod, addr) not in rows:
                lo, hi = ovl_range[mod]
                if not lo <= int(hexa, 16) < hi:
                    mod = 'main'      # an EXE symbol (code, data or bss) seen from overlay code
            if mod == 'main' and kindp == 'func' and int(hexa, 16) >= 0x8008CC90 and ('main', addr) not in rows:
                oc = [m for m in by_addr.get(addr, []) if m != 'main']      # EXE code naming an overlay function
                mod = oc[0] if len(oc) == 1 else 'ovl?'
            r = row(mod, addr, a.group(0))
            if not r['kind']:
                r['kind'] = {'func': 'func', 'D': 'data', 'jtbl': 'jtbl'}[kindp]
            r['refs'] += 1
            if kindp == 'D' or kindp == 'jtbl':
                if not r['defined_in'] and rel.startswith('include/'):
                    r['defined_in'] = rel

    # named symbols (not placeholders) referenced in C: count mentions
    name_refs = defaultdict(int)
    named = set()
    for r in rows.values():
        for nm in r['names']:
            if not PLACEHOLDER.match(nm):
                named.add(nm)
    if named:
        big = re.compile(r'\b(' + '|'.join(re.escape(x) for x in sorted(named, key=len, reverse=True)) + r')\b')
        for path in sorted(files):
            for a in big.finditer(read(path)):
                name_refs[a.group(1)] += 1

    # 4. types from the headers
    types = {}
    for path in sorted(glob.glob(os.path.join(ROOT, 'include', '*.h'))):
        rel = os.path.relpath(path, ROOT).replace('\\', '/')
        txt = read(path)
        for m in TYPEDEF_CLOSE.finditer(txt):
            types.setdefault(m.group(1), rel)
        for m in re.finditer(r'^typedef\s+[^;{()]*?\b(\w+)\s*;', txt, re.M):
            types.setdefault(m.group(1), rel)
        for m in re.finditer(r'^typedef\s+[^;{]*?\(\s*\*\s*(\w+)\s*\)', txt, re.M):
            types.setdefault(m.group(1), rel)
    type_refs = defaultdict(int)
    if types:
        big = re.compile(r'\b(' + '|'.join(re.escape(x) for x in sorted(types, key=len, reverse=True)) + r')\b')
        for path in sorted(files):
            for a in big.finditer(read(path)):
                type_refs[a.group(1)] += 1

    # 5. flatten to output rows
    out = []
    for (mod, addr), r in rows.items():
        names = r['names']
        # preferred old name: the C definition, else the symbol_addrs name, else the first placeholder
        old = r.get('cname') or r.get('sym') or next((x for x in names if PLACEHOLDER.match(x)), names[0])
        aliases = [x for x in names if x != old]
        status = 'unnamed' if PLACEHOLDER.match(old) else 'legacy'
        refs = r['refs'] + (name_refs.get(old, 0) if status == 'legacy' else 0)
        kind = r['kind'] or ('func' if old.startswith('func_') else 'jtbl' if old.startswith('jtbl_') else 'data')
        if old.startswith('jtbl_'):
            kind = 'jtbl'
        out.append(dict(module=mod, address=addr, kind=kind, old_name=old, new_name='', status=status,
                        size=r['size'], defined_in=r['defined_in'], refs=refs, aliases=' '.join(aliases),
                        evidence='', desc=r['desc']))
    for t, rel in sorted(types.items()):
        out.append(dict(module='types', address='', kind='type', old_name=t, new_name='', status='legacy', size='',
                        defined_in=rel, refs=type_refs.get(t, 0), aliases='', evidence='', desc=''))

    # 6. keep hand-written columns of the previous map
    old_rows = {}
    if os.path.exists(MAP):
        with open(MAP, encoding='utf8', newline='') as f:
            for r in csv.DictReader(f, delimiter='\t'):
                old_rows[(r['module'], r['address'], r['old_name'])] = r
    by_addr_old = {}
    for (m_, a_, o_), pr in old_rows.items():
        if pr.get('new_name') and a_:
            by_addr_old.setdefault((m_, a_), []).append(pr)
    for r in out:
        p = old_rows.get((r['module'], r['address'], r['old_name']))
        if p is None and r['address']:
            # the placeholder picked as old_name changed (func_X <-> D_X): follow the decided row by its address
            for cand in by_addr_old.get((r['module'], r['address']), []):
                names_here = [r['old_name']] + r['aliases'].split()
                if cand['old_name'] in names_here:
                    r['aliases'] = ' '.join([n_ for n_ in names_here if n_ != cand['old_name']])
                    r['old_name'] = cand['old_name']
                    p = cand
                    break
        if p:
            for c in ('new_name', 'evidence'):
                r[c] = p.get(c, '')
            if p.get('new_name') and p.get('kind') in ('data', 'func', 'jtbl'):
                r['kind'] = p['kind']      # a decided row keeps the kind that was set by hand
            if p.get('status') in ('proposed', 'confirmed'):
                r['status'] = p['status']

    order = {m: i for i, m in enumerate(modules.NAMES + ['ovl?', 'types'])}
    out.sort(key=lambda r: (order.get(r['module'], 99), r['address'], r['old_name']))

    # statistics
    st = defaultdict(lambda: defaultdict(int))
    for r in out:
        st[r['module']][r['kind'] + '/' + r['status']] += 1
    print('rows: %d' % len(out))
    for mod in sorted(st, key=lambda x: order.get(x, 99)):
        print('  %-6s %s' % (mod, ', '.join('%s=%d' % kv for kv in sorted(st[mod].items()))))
    dup = defaultdict(list)
    for r in out:
        if r['status'] == 'legacy' and r['kind'] != 'type':
            dup[r['old_name']].append(r['module'] + ':' + r['address'])
    clash = {k: v for k, v in dup.items() if len(v) > 1}
    if clash:
        print('legacy names used for several addresses: %d' % len(clash))
        for k, v in sorted(clash.items())[:10]:
            print('  ', k, v)

    if '--stats' in sys.argv:
        return
    os.makedirs(os.path.dirname(MAP), exist_ok=True)
    with open(MAP, 'w', encoding='utf8', newline='') as f:
        w = csv.DictWriter(f, COLS, delimiter='\t', lineterminator='\n', extrasaction='ignore')
        w.writeheader()
        for r in out:
            w.writerow(r)
    print('written', os.path.relpath(MAP, ROOT))


if __name__ == '__main__':
    main()
