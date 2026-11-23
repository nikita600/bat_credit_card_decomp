#!/usr/bin/env python3
"""Generate the typed data layout of a module (step 1 of docs/pc_port/pc_port_plan.md): src/data/layout_<module>.c and layout_<module>.ld.

    python tools/codegen/gen_layout.py [module ...]        (default: all modules with data); needs build/data_inventory.tsv

For module M the game variables (extern / GVAR declarations that have a symbol address in the module's symbol file) are laid
out in ONE struct `DataLayout_M` in address order, with explicit `u8 pad_<addr>[n]` between them, so the object has exactly the
offsets of the PS1 image. Consequences: tables that the symbol files split into several names stay contiguous, arrays indexed
past their estimated size keep working, a struct copied over several variables keeps working, and the starting values are one
memcpy of the user's image (variables inside code areas included). The object is an ordinary C object (`DataM`) placed by the
host linker anywhere; nothing is mapped at a fixed address.

Output:
  import_<M>.c   typed objects and a file importer for modules listed in typed_import.py.
  layout_<M>.c   includes the headers that declare the variables, defines the struct and `DataM`, and _Static_assert()s the offset
                 of every field and that its type is the declared one (a wrong size / alignment / type is a compile error).
  layout_<M>.ld  linker script fragment: `_Name = _DataM + offset;` (32 bit mingw prefix) so the code keeps using `extern T Name;`
                 (GVAR stays an extern on every platform: no macro, no name clash with locals or fields).
Variables whose type is local to a .c file (not in a header) become a `u8` blob of the right size and are listed.
"""
import csv, os, re, sys, collections

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(ROOT)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from modules import NAMES, Module  # noqa: E402
from analysis.data_regions import regions_of, NOSCAN  # noqa: E402
from typed_import import STRING_TABLES, emit_importer  # noqa: E402

BS = chr(92)
NL = chr(10)
TAB = chr(9)
STATE_MODULES = ('main', 'ovl1', 'ovl2', 'ovl4', 'ovl5', 'ovl6')
BASIC = {'u8': 1, 's8': 1, 'char': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'int': 4, 'long': 4}


def split_type(t):
    """'Matrix[32]' -> ('Matrix', '[32]'); 'char *' -> ('char *', '')"""
    i = t.find('[')
    return (t, '') if i < 0 else (t[:i].strip(), t[i:])


GCC = os.environ.get('MINGW32_GCC', 'C:/msys64/mingw32/bin/gcc.exe')


def probe(mod, vs, heads):
    """sizeof of the base type of every typed variable, from the compiler (assembly output of a generated file)."""
    import subprocess
    todo = [r for r in vs if r['typed']]
    for _ in range(40):
        src = ['#include <stddef.h>'] + ['#include "%s"' % h.replace('include/', '') for h in heads]
        for i, r in enumerate(todo):
            src.append('const unsigned e_%d = sizeof(%s);' % (i, r['base_t']))
        open('build/layout_probe.c', 'w').write(NL.join(src) + NL)
        p = subprocess.run([GCC, '-S', '-w', '-std=gnu99', '-DPLATFORM_PC', '-Iinclude', 'build/layout_probe.c', '-o', 'build/layout_probe.s'],
                           capture_output=True, text=True, env=dict(os.environ, LC_ALL='C', PATH=os.path.dirname(GCC) + os.pathsep + os.environ.get('PATH', '')))
        if p.returncode == 0:
            break
        bad = {int(m) - len(heads) - 2 for m in re.findall(r'layout_probe\.c:(\d+):', p.stderr)}
        bad = {b for b in bad if 0 <= b < len(todo)}
        if not bad:
            raise SystemExit('probe failed: ' + p.stderr[:2000])
        for b in bad:
            todo[b]['typed'] = False
        todo = [r for r in todo if r['typed']]
    asm = open('build/layout_probe.s').read()
    for i, r in enumerate(todo):
        m = re.search(r'^_?e_%d:\s+\.long\s+(\d+)' % i, asm, re.M)
        r['elem'] = int(m[1]) if m else None
        if not m:
            r['typed'] = False


def known_objects():
    """Read array lengths, aliases, and state layout constraints."""
    sizes, alias, hold, state = {}, {}, set(), set()
    for line in open('src/data/known_objects.txt', encoding='utf-8'):
        t = line.split('#')[0].split()
        if len(t) == 3 and t[0] == 'SIZE':
            sizes[t[1]] = int(t[2])
        elif len(t) == 4 and t[0] == 'ALIAS':
            alias[t[1]] = (t[2], int(t[3], 0))
        elif len(t) == 2 and t[0] == 'HOLD':
            hold.add(t[1])
        elif len(t) == 2 and t[0] == 'STATE':
            state.add(t[1])
    return sizes, alias, hold, state


KNOWN_SIZES, KNOWN_ALIASES, KNOWN_HOLD, KNOWN_STATE = known_objects()


STATE_LIMIT = next((int(a.split('=')[1]) for a in sys.argv if a.startswith('--limit=')), 10 ** 9)   # debugging: only the first N state candidates (bisecting a difference)
STATE_COUNT = [0]
GUARD = '--guard' in sys.argv   # debug flavour: every state object gets its own page-aligned memory ending at an unreadable guard page (see docs/pc_port/native_plan.md)


def main():
    rows = list(csv.DictReader(open('build/data_inventory.tsv'), delimiter='\t'))
    unknown_state = KNOWN_STATE.difference(r['name'] for r in rows)
    if unknown_state:
        raise SystemExit('state groups missing from the data inventory: ' + ', '.join(sorted(unknown_state)))
    mods = [a for a in sys.argv[1:] if not a.startswith('--')] or [n for n in NAMES if any(r['module'] == n for r in rows)]
    report = []
    for mod in mods:
        imported = mod in STRING_TABLES
        vs = [r for r in rows if r['module'] == mod]
        for r in vs:
            r['a'] = int(r['addr'], 16)
            r['s'] = int(r['size'] or 0)
        mo = Module(mod)
        base = mo.base
        # main: the area below 0x80020000 is the overlay load area (the game loads files there: it stays a RAM window, step 2)
        lo_limit = 0x80020000 if mod == 'main' else base
        absvars = [r for r in vs if r['a'] < lo_limit]
        if imported and absvars:
            raise SystemExit(f'{mod}: typed import cannot use views outside the module')
        for r in absvars:
            report.append('%s: %s at 0x%08X is below 0x%08X (load area / view into another module): absolute RAM symbol' % (mod, r['name'], r['a'], lo_limit))
        vs = [r for r in vs if r['a'] >= lo_limit]
        vs.sort(key=lambda r: r['a'])
        if not vs:
            continue
        lo = lo_limit
        with open(mo.orig, 'rb') as f:
            imgdata = f.read()
        filesize = len(imgdata) - mo.hdr
        safe = {'include/game.h', 'include/objstate.h', 'include/pad_types.h', 'include/reimpl_common.h', 'include/sound_types.h'}
        if mod != 'main':
            safe = {'include/game.h', 'include/%s.h' % mod}
        heads = sorted(safe)
        for r in vs:
            r['hdr'] = r['declared_in'].replace(BS, '/')
            b0, d0 = split_type(r['type'])
            r['base_t'], r['dims'] = b0, d0
            symdim = any(c.strip() and not c.strip().isdigit() for c in re.findall(r'\[([^\]]*)\]', d0)) and r['hdr'] not in safe
            scalar_handle = b0.startswith('P32(') and not d0
            r['typed'] = not symdim and (r['hdr'] in safe or scalar_handle or b0.replace('const', '').split()[-1] in BASIC)
        probe(mod, vs, heads)
        statedefs, stateobjs, guards, guard_ld = [], [], [], []
        state_aliases = {}
        hold_chain = False
        chain = False                                 # the previous variable (or a run of adjacent ones) starts at an array of unknown length
        held_back = []
        fields, asserts = [], []
        imports = []
        objrows = []
        cur = lo
        # names below the object: the load area (a host array defined in platform/pc/src/runtime/ram.c) and views into it / into the OVERLAY5 object
        ld = []
        for r in absvars:
            if r['a'] == 0x80010000 and r['name'] == 'OverlayLoadArea':
                continue                                   # defined by the platform
            if mod == 'main' and 0x80010000 <= r['a'] < 0x80020000:
                ld.append('_%s = _Dataovl5 + 0x%X;   /* view into the OVERLAY5 data */' % (r['name'], r['a'] - 0x80010000))
            else:
                ld.append('_%s = _OverlayLoadArea + 0x%X;   /* view into the load area */' % (r['name'], r['a'] - 0x80010000))
        blobs = []
        end_of = None
        for i, r in enumerate(vs):
            base_t, dims = r['base_t'], r['dims']
            nxt = vs[i + 1]['a'] if i + 1 < len(vs) else None
            if r['name'] in state_aliases:
                owner, offset = state_aliases[r['name']]
                ld.append('_%s = _%s + 0x%X;   /* view into state */' % (r['name'], owner, offset))
                objrows.append((r['name'], r['a'], max(r['s'], 1), r['type']))
                continue
            if r['a'] < cur:                               # lies inside the previous field (a view into it): alias, no field
                if imported:
                    raise SystemExit(f"{mod}: overlapping imported object {r['name']}")
                if r['name'] in KNOWN_STATE:
                    raise SystemExit('%s: state group overlaps the previous field' % r['name'])
                ld.append('_%s = _Data%s + 0x%X;   /* view into the previous variable */' % (r['name'], mod, r['a'] - lo))
                objrows.append((r['name'], r['a'], max(r['s'], 1), r['type']))
                report.append('%s: %s at 0x%08X lies inside the previous variable (alias)' % (mod, r['name'], r['a']))
                continue
            padded = r['a'] > cur
            if padded:
                fields.append('    u8 pad_%08X[%d];' % (cur, r['a'] - cur))
            off = r['a'] - lo
            est = r['s']
            if r['typed'] and r.get('elem'):
                el = r['elem']
                counts = re.findall(r'\[([^\]]*)\]', dims)
                if counts and all(c.strip().isdigit() for c in counts):
                    size = el
                    for c in counts:
                        size *= int(c)
                    expr = '%s %s%s' % (base_t, r['name'], dims)
                elif counts:                                # length unknown: the distance to the next symbol
                    inner = 1
                    for c in counts[1:]:
                        inner *= int(c) if c.strip().isdigit() else 1
                    n = KNOWN_SIZES.get(r['name']) or max(1, est // (el * inner))
                    size = n * el * inner
                    expr = '%s %s[%d]%s' % (base_t, r['name'], n, ''.join('[%s]' % c for c in counts[1:]))
                else:
                    size, expr = el, '%s %s' % (base_t, r['name'])
                if nxt is not None and r['a'] + size > nxt:
                    report.append('%s: %s (%s) is %d bytes but the next symbol %s is %d bytes away' % (mod, r['name'], r['type'], size, vs[i + 1]['name'], nxt - r['a']))
                off_in_file = r['a'] - mo.base + mo.hdr
                group = r['name'] in KNOWN_STATE
                zero = not any(imgdata[off_in_file:off_in_file + size])
                if not group and off_in_file + size > len(imgdata):
                    zero = True  # Preserve the existing classification for standalone objects at the end of the file.
                child = nxt is not None and r['a'] + size > nxt          # another variable lies inside: not independent
                est_arr = bool(counts) and not all(c.strip().isdigit() for c in counts)     # length from the next symbol: the code may index past it
                claimed = chain
                held = hold_chain or r['name'] in KNOWN_HOLD
                hold_chain = held and nxt is not None and r['a'] + size >= nxt
                chain = est_arr or (claimed and nxt is not None and r['a'] + size >= nxt - 0 and not (counts and all(c.strip().isdigit() for c in counts)))
                if zero and claimed:
                    held_back.append(r['name'])
                eligible = (zero and (not child or group) and r['name'] not in KNOWN_ALIASES and 'const' not in base_t and mod in STATE_MODULES and
                            not held)   # arrays of unknown length: validated by the guard pages (tools/guard_check.ps1), not assumed
                if group and not eligible:
                    raise SystemExit('%s: state group must have a writable, zero-initialized backing object' % r['name'])
                if group:
                    end = r['a'] + size
                    aliases = {v['name']: (r['name'], v['a'] - r['a']) for v in vs if r['a'] < v['a'] < end}
                    declared = {name: alias for name, alias in KNOWN_ALIASES.items() if alias[0] == r['name']}
                    if not aliases or aliases != declared:
                        raise SystemExit('%s: state group and declared aliases disagree' % r['name'])
                if eligible:
                    STATE_COUNT[0] += 1
                    eligible = imported or STATE_COUNT[0] <= STATE_LIMIT
                if eligible:
                    if group:
                        state_aliases.update(aliases)
                    if padded:
                        fields.pop()                                     # no field: the next variable pads over it
                    n_ = r['name']
                    if GUARD:
                        pre = (4096 - size % 4096) % 4096
                        member = expr.replace(' ' + n_, ' ' + n_ + '_v', 1)
                        statedefs.append('struct { char pre[%d]; %s; char post[4096]; } __attribute__((aligned(4096))) %s_G;' % (pre, member, n_))
                        statedefs.append('_Static_assert(sizeof(%s_G.%s_v) == %d, "%s");' % (n_, n_, size, n_))
                        guard_ld.append('_%s = _%s_G + %d;' % (n_, n_, pre))
                        guards.append((n_, '&%s_G.post' % n_))
                    else:
                        if group:
                            statedefs.append('%s __attribute__((aligned(4)));' % expr)
                            statedefs.append('_Static_assert(sizeof(%s) == %d, "%s");' % (n_, size, n_))
                        else:
                            statedefs.append('%s;' % expr)
                    stateobjs.append((r['name'], r['a'], '%s_G.%s_v' % (n_, n_) if GUARD else n_, size))
                    objrows.append((r['name'], r['a'], size, r['type']))
                    continue
                if imported:
                    imports.append((r['name'], r['a'], size, base_t, expr))
                fields.append('    %s;' % expr)
                asserts.append('_Static_assert(offsetof(DataLayout_%s, %s) == 0x%X, "%s");' % (mod, r['name'], off, r['name']))
                asserts.append('_Static_assert(sizeof(((DataLayout_%s *)0)->%s) == %d, "%s sz");' % (mod, r['name'], size, r['name']))
            else:
                if imported:
                    raise SystemExit(f"{mod}: imported object {r['name']} needs a visible type")
                if r['name'] in KNOWN_STATE:
                    raise SystemExit('%s: state group needs a type visible to the layout generator' % r['name'])
                size = max(est, 1)
                fields.append('    u8 %s[%d];   /* type not available here (%s) */' % (r['name'], size, r['hdr']))
                blobs.append(r['name'])
            ld.append('_%s = _Data%s + 0x%X;' % (r['name'], mod, off))
            objrows.append((r['name'], r['a'], size, r['type']))
            cur = max(cur, r['a'] + size)
        cur = max(cur, lo + filesize)
        total = cur - lo
        # data regions (not code): the host scans their words for PS1 addresses (platform/pc/src/runtime/data_layer.c)
        scan = []
        noscan = NOSCAN.get(mod, [])   # plain data that only looks like addresses (see data_regions.py)
        pieces = [(max(g[0], lo), min(g[1], lo + total)) for g in regions_of(mod)[1]]
        for n0, n1 in noscan:
            cut = []
            for a0, a1 in pieces:
                if n1 <= a0 or n0 >= a1:
                    cut.append((a0, a1))
                    continue
                if a0 < n0:
                    cut.append((a0, n0))
                if n1 < a1:
                    cut.append((n1, a1))
            pieces = cut
        for a0, a1 in pieces:
            if a1 > a0:
                scan.append('    { 0x%X, 0x%X },' % (a0 - lo, a1 - lo))
        out = ['/* GENERATED by tools/codegen/gen_layout.py %s: typed layout of the game variables of module %s (offsets = PS1 addresses - 0x%08X). Do not edit. */' % (mod, mod, lo),
               '#include <stddef.h>', '#include "game.h"'] + ['#include "%s"' % h.replace('include/', '') for h in heads if h != 'include/game.h'] + [
              '', 'typedef struct DataLayout_%s {' % mod] + fields + ['} DataLayout_%s;' % mod, '',
              'DataLayout_%s Data%s __attribute__((aligned(16)));   /* PS1 image offset 0 = address 0x%08X */' % (mod, mod, lo),
              'const unsigned DataBase_%s = 0x%08X;' % (mod, lo), 'const unsigned DataSize_%s = %d;' % (mod, total), 'const unsigned DataScan_%s[][2] = {' % mod] + scan + ['};', 'const int DataScanCount_%s = %d;' % (mod, len(scan)), 'const unsigned DataImageOff_%s = %d;   /* offset of the object inside the module image */' % (mod, lo - mo.base), 'const unsigned DataFileSize_%s = %d;   /* bytes of the module file that are image (the rest is bss) */' % (mod, filesize), ''] + asserts
        if imported:
            emit_importer(mo, imgdata, imports)
        else:
            open('src/data/layout_%s.c' % mod, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
            open('src/data/layout_%s.ld' % mod, 'w', encoding='utf-8', newline='\n').write(
                '/* GENERATED by tools/codegen/gen_layout.py %s. Do not edit. */\n' % mod + '\n'.join(ld) + '\n')
        os.makedirs('src/state', exist_ok=True)
        st = ['/* GENERATED by tools/codegen/gen_layout.py %s: the state variables of module %s (zero in the game file) as ordinary C globals. Do not edit. */' % (mod, mod),
              '#include "game.h"'] + ['#include "%s"' % h.replace('include/', '') for h in heads if h != 'include/game.h'] + [''] + statedefs + [
              '', '/* PS1 address -> object, for the address words of the game data (platform/pc/src/runtime/data_layer.c) */',
              'typedef struct {', '    unsigned addr;', '    unsigned size;', '    void *host;', '} StateObj_;',
              'const StateObj_ StateObjs_%s[] = {' % mod] + ['    { 0x%08X, %d, (void *)&%s },' % (a_, sz_, ref_) for n_, a_, ref_, sz_ in sorted(stateobjs, key=lambda x: x[1])] + [
              '    { 0, 0, 0 }', '};', 'const int StateObjCount_%s = %d;' % (mod, len(stateobjs)), '',
              '/* debug flavour (gen_layout.py --guard): the unreadable page behind each state object */',
              'typedef struct {', '    void *page;', '    const char *name;', '} StateGuard_;',
              'const StateGuard_ StateGuards_%s[] = {' % mod] + ['    { (void *)%s, "%s" },' % (g_, n_) for n_, g_ in guards] + ['    { 0, 0 }', '};', 'const int StateGuardCount_%s = %d;' % (mod, len(guards)), '']
        open('src/state/state_%s.c' % mod, 'w', encoding='utf-8', newline=NL).write(NL.join(st))
        gp = 'src/state/state_guard_%s.ld' % mod
        if guard_ld:
            open(gp, 'w', encoding='utf-8', newline=NL).write(NL.join(['/* GENERATED by tools/codegen/gen_layout.py --guard %s. Do not edit. */' % mod] + guard_ld) + NL)
        elif os.path.exists(gp):
            os.remove(gp)
        os.makedirs('build/reloc', exist_ok=True)
        with open('build/reloc/objects_%s.tsv' % mod, 'w', encoding='utf-8', newline=NL) as f:   # for tools/codegen/gen_reloc.py
            for n_, a_, sz_, t_ in objrows:
                f.write(TAB.join([n_, '0x%08X' % a_, str(sz_), t_]) + NL)
        if imported:
            print(f'{mod}: {len(imports)} named data imports, {len(stateobjs)} state globals')
        else:
            print('%s: %d variables, %d bytes, %d blobs, base 0x%08X, %d state globals (%d zero variables kept in the image (held together with a block, const or typeless))' % (mod, len(vs), total, len(blobs), lo, len(stateobjs), len(held_back)))
    for l in report:
        print(l)


if __name__ == '__main__':
    main()
