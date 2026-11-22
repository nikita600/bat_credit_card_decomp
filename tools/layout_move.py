#!/usr/bin/env python3
"""Phase 3 of docs/source_layout_plan.md: move the ported C functions into the hypothetical source files of
config/layout/source_layout_map.tsv.

  python tools/layout_move.py            dry run: table of the new files, conflicts, nothing is written
  python tools/layout_move.py --apply    write files under src/reimpl/, delete the old files, expand/compress config/verification/port_verified.txt

What it does
  * every C file under src/reimpl is cut into top-level pieces: function chunks (from the `// 0xADDRESS` line to the closing
    brace, so the description comment goes along), preprocessor blocks, declarations (extern, typedef, asm label prototypes,
    register variables) and free comments;
  * a chunk goes to the map row that contains its address (config/layout/source_layout_map.tsv, same lookup as tools/layout_map.py);
  * a new file holds its chunks in address order, the union of the `cflags:` of all source files that gave it a chunk, the
    includes, and the preamble pieces (macros, externs, typedefs ...) that its chunks use (identifier match, transitive);
  * file name = map name without the `?` (a guess is marked in the file's first comment line instead);
  * config/verification/port_verified.txt: `@<cfile>` lines are expanded to function names first, then every new file whose functions are
    all verified gets its `@<newfile>` line back.

The binary must not change: build the modules before and after and compare build/*_reimpl.* (see the commit notes).
"""
import argparse, collections, glob, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import layout_map as lm

C_KEYWORDS = set('''auto break case char const continue default do double else enum extern float for goto if inline int long
register return short signed sizeof static struct switch typedef union unsigned void volatile while asm __asm__ __volatile__
__attribute__ FAR_DATA'''.split())


def strip_code(line, st):
    """Remove comments, strings and char literals of one line; st = [in_block_comment]."""
    out = []
    i = 0
    n = len(line)
    while i < n:
        if st[0]:
            j = line.find('*/', i)
            if j < 0:
                return ''.join(out)
            st[0] = False
            i = j + 2
            continue
        c = line[i]
        if line.startswith('/*', i):
            st[0] = True
            i += 2
        elif line.startswith('//', i):
            break
        elif c in '"\'':
            j = i + 1
            while j < n and line[j] != c:
                j += 2 if line[j] == '\\' else 1
            i = j + 1
            out.append(' ')
        else:
            out.append(c)
            i += 1
    return ''.join(out)


class Piece:
    def __init__(self, kind, text, src, pos, addr=None, name=None):
        self.kind, self.text, self.src, self.pos, self.addr, self.name = kind, text, src, pos, addr, name


ADDR_RE = re.compile(r'^\s*(?://|/\*)\s*0x([0-9A-Fa-f]{8})\b')


def parse_source(path, mod):
    text = open(path, encoding='utf8', newline='').read().replace('\r\n', '\n')
    lines = text.split('\n')
    cf = re.search(r'cflags:\s*([^*\n]*)', text[:400])
    src = dict(path=path, mod=mod, cflags=cf[1].split() if cf else [], includes=[], pieces=[])
    pending = []
    i, n = 0, len(lines)
    seen_first = False
    pos = 0

    def flush_prefix():
        nonlocal pending
        p = '\n'.join(pending)
        pending = []
        return p + '\n' if p else ''

    while i < n:
        l = lines[i]
        s = l.strip()
        if not s:
            i += 1
            continue
        if s.startswith('#include'):
            if s not in src['includes']:
                src['includes'].append(s)
            i += 1
            continue
        if ADDR_RE.match(l):                      # function chunk (or an address-tagged declaration)
            block = []
            st = [False]
            depth = 0
            seen_brace = False
            while i < n:
                block.append(lines[i])
                code = strip_code(lines[i], st)
                depth += code.count('{') - code.count('}')
                if '{' in code:
                    seen_brace = True
                i += 1
                cs = code.strip()
                if seen_brace and depth == 0:
                    break
                if not seen_brace and cs.endswith(';') and depth == 0 and not ADDR_RE.match(block[-1]):
                    break
            body = '\n'.join(block)
            m = ADDR_RE.match(block[0])
            addr = int(m[1], 16)
            kind = 'func' if seen_brace else 'decl'
            nm = None
            if kind == 'func':
                code = []
                st = [False]
                for b in block:
                    code.append(strip_code(b, st))
                mm = re.search(r'(\w+)\s*\(', '\n'.join(code))
                nm = mm[1] if mm else None
            src['pieces'].append(Piece(kind, flush_prefix() + body, src, pos, addr, nm))
            pos += 1
            seen_first = True
            continue
        if s.startswith('/*') or s.startswith('//'):
            block = [l]
            st = [False]
            strip_code(l, st)
            i += 1
            while st[0] and i < n:
                block.append(lines[i])
                strip_code(lines[i], st)
                i += 1
            t = '\n'.join(block)
            if 'cflags:' in t:
                continue
            if not seen_first and not src['pieces'] and not src['includes'] and not pending:
                seen_first = True                # file header comment: replaced by the new header
                continue
            pending.append(t)
            continue
        if s.startswith('#'):                     # preprocessor block (conditional groups stay together)
            block = []
            nest = 0
            while i < n:
                t = lines[i]
                ts = t.strip()
                block.append(t)
                if re.match(r'#\s*if', ts):
                    nest += 1
                elif re.match(r'#\s*endif', ts):
                    nest -= 1
                i += 1
                if nest <= 0 and not t.rstrip().endswith('\\'):
                    break
            src['pieces'].append(Piece('pp', flush_prefix() + '\n'.join(block), src, pos))
            pos += 1
            continue
        # declaration / typedef / unknown top-level code
        block = []
        st = [False]
        depth = 0
        while i < n:
            block.append(lines[i])
            code = strip_code(lines[i], st)
            depth += code.count('{') - code.count('}')
            i += 1
            cs = code.strip()
            if depth == 0 and (cs.endswith(';') or cs.endswith('}')):
                break
        kind = 'decl'
        body = '\n'.join(block)
        if re.search(r'\)\s*\n?\s*\{', strip_code_all(body)) and not re.search(r'\btypedef\b', body):
            kind = 'func_noaddr'
        src['pieces'].append(Piece(kind, flush_prefix() + body, src, pos))
        pos += 1
    # trailing comments after the last piece are dropped (nothing follows them)
    return src


def strip_code_all(text):
    st = [False]
    return '\n'.join(strip_code(l, st) for l in text.split('\n'))


def idents(text):
    return set(re.findall(r'[A-Za-z_]\w*', strip_code_all(text)))


def header_types():
    t = set()
    for f in glob.glob('include/*.h'):
        s = strip_code_all(open(f, encoding='utf8', errors='replace').read())
        t |= set(re.findall(r'\btypedef\b[^;{]*?(\w+)\s*;', s))
        t |= set(re.findall(r'\}\s*(\w+)\s*;', s))
        t |= set(re.findall(r'\b(?:struct|union|enum)\s+(\w+)', s))
    return t


def declared(piece, known_types):
    if piece.kind == 'func_noaddr':                   # static helper: it declares its own name only
        m = [x for x in re.findall(r'(\w+)\s*\(', strip_code_all(piece.text)) if x not in ('__attribute__', '__asm__')]
        return {m[0]} if m else set()
    if piece.kind == 'pp':
        s = strip_code_all(piece.text)
        names = set(re.findall(r'#\s*define\s+(\w+)', s))
        return names
    ids = idents(piece.text)
    return {x for x in ids if x not in C_KEYWORDS and x not in known_types and not re.match(r'^(0x)?[0-9]', x)}


HEADER_FUNCS = set()
for _f in glob.glob('include/*.h'):
    HEADER_FUNCS |= set(re.findall(r'\b(\w+)\s*\(', strip_code_all(open(_f, encoding='utf8', errors='replace').read())))


def out_path(row):
    f = row['c_path'].rstrip('?')
    if not f.endswith('.c'):
        f += '.c'
    return 'src/reimpl/' + f


CONF = {'A': 'anchored by an assert string', 'L': 'likely', 'G': 'guess'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args()
    rows = lm.load_map()
    known = header_types()

    srcs = []
    for mod, path in __import__('modules').all_sources():
        srcs.append(parse_source(path, mod))

    # assign chunks to rows
    targets = collections.OrderedDict()                               # path -> dict(row, chunks, srcs)
    problems = 0
    for sx in srcs:
        for p in sx['pieces']:
            if p.kind not in ('func', 'decl') or p.addr is None:
                continue
            row = lm.find_row(rows, sx['mod'], p.addr)
            if row is None:
                print('NO ROW: %s 0x%08X %s' % (sx['path'], p.addr, p.name)); problems += 1
                continue
            t = targets.setdefault(out_path(row), dict(row=row, chunks=[], srcs=[]))
            t['chunks'].append(p)
            if sx not in t['srcs']:
                t['srcs'].append(sx)
    base = collections.Counter(os.path.basename(k) for k in targets)
    for k, v in base.items():
        if v > 1:
            print('DUPLICATE BASENAME %s' % k); problems += 1

    out = {}
    for path, t in targets.items():
        chunks = sorted(t['chunks'], key=lambda c: (c.addr, c.pos))
        srcs_ = sorted(t['srcs'], key=lambda s: s['path'])
        flags = []
        for sx in srcs_:
            for f in sx['cflags']:
                if f not in flags:
                    flags.append(f)
        incl = []
        for sx in srcs_:
            for x in sx['includes']:
                if x not in incl:
                    incl.append(x)
        cand = [p for sx in srcs_ for p in sx['pieces'] if p.kind in ('pp', 'decl', 'func_noaddr') and p.addr is None]
        body_ids = set()
        for c in chunks:
            body_ids |= idents(c.text)
        keep = []
        changed = True
        decl = {id(p): declared(p, known) for p in cand}
        while changed:
            changed = False
            for p in cand:
                if p in keep:
                    continue
                if decl[id(p)] & body_ids:
                    keep.append(p)
                    body_ids |= idents(p.text)
                    changed = True
        keep.sort(key=lambda p: (srcs_.index(p.src), p.pos))
        seen = {}
        items = []
        for p in keep:
            txt = re.sub(r'\s+', ' ', strip_code_all(p.text)).strip()   # same code, other comments = same item
            if txt in seen:
                continue
            seen[txt] = p
            items.append(p)
        macros = collections.defaultdict(set)
        for p in items:
            if p.kind == 'pp':
                for nm in re.findall(r'#\s*define\s+(\w+)', strip_code_all(p.text)):
                    macros[nm].add(re.sub(r'\s+', ' ', strip_code_all(p.text)).strip())
        for nm, v in macros.items():
            if len(v) > 1:
                print('CONFLICT %s: macro %s defined differently: %s' % (path, nm, ' | '.join(sorted(v))[:150])); problems += 1
        lo = min(c.addr for c in chunks)
        row = t['row']
        head = '/* cflags: %s */\n' % ' '.join(flags) if flags else ''
        guess = row['file'].endswith('?')
        head += '/* %s 0x%08X-0x%08X: hypothetical source file %s (%s; extent and name are ours)%s */\n' % (
            row['mod'].upper(), row['lo'], row['hi'], row['file'].rstrip('?') + ('.c' if not row['file'].rstrip('?').endswith('.c') else ''),
            CONF[row['conf']], ' - name is a guess' if guess else '')
        parts = [head.rstrip('\n'), '\n'.join(incl)]
        decl_items = [p for p in items if p.kind != 'func_noaddr']
        helper_items = [p for p in items if p.kind == 'func_noaddr']
        if decl_items:
            parts.append('\n\n'.join(p.text.strip('\n') for p in decl_items))
        # functions are in address order now: a function used before its definition needs a forward prototype
        # (unless a kept declaration or a header already provides one)
        have = set()
        for p in items:
            have |= declared(p, known)
        users = [idents(p.text) for p in items if p.kind == 'func_noaddr']
        fwd = []
        for k, c in enumerate(chunks):
            if c.kind != 'func' or not c.name or c.name in have or c.name in HEADER_FUNCS:
                continue
            early = any(c.name in u for u in users) or any(c.name in idents(e.text) for e in chunks[:k] if e is not c)
            if early:
                code = strip_code_all(c.text)
                sig = re.sub(r'\s+', ' ', code[:code.index('{')]).strip()
                fwd.append(sig + ';')
        if fwd:
            parts.append('/* forward declarations: the functions are in address order */\n' + '\n'.join(fwd))
        if helper_items:
            parts.append('\n\n'.join(p.text.strip('\n') for p in helper_items))
        parts += [c.text.strip('\n') for c in chunks]
        out[path] = ('\n\n'.join(x for x in parts if x) + '\n', chunks, srcs_)

    # report
    print('%d source files -> %d new files, %d functions' % (len(srcs), len(out), sum(len(v[1]) for v in out.values())))
    for path, (txt, chunks, srcs_) in out.items():
        print('%-44s %4d funcs %6d lines  from %s' % (path, len(chunks), txt.count('\n'), ', '.join(os.path.basename(s['path'])[:-2] for s in srcs_)))
    if problems:
        print('%d problems, nothing written' % problems)
        return 1
    if not a.apply:
        return 0

    # port_verified.txt: expand @cfile, compress per new file
    names_of = {os.path.basename(s['path'])[:-2]: [p.name for p in s['pieces'] if p.kind == 'func' and p.name] for s in srcs}
    vlines = open('config/verification/port_verified.txt', encoding='utf8').read().split('\n')
    verified = set()
    comments = []
    for l in vlines:
        s = l.strip()
        if not s:
            continue
        if s.startswith('#'):
            comments.append(l)
        elif s.startswith('@'):
            verified |= set(names_of.get(s[1:], []))
            if s[1:] not in names_of:
                print('warning: @%s names no C file' % s[1:])
        else:
            verified.add(s)
    newv = []
    rest = set(verified)
    for path, (txt, chunks, srcs_) in sorted(out.items()):
        ns = [c.name for c in chunks if c.kind == 'func' and c.name]
        if ns and all(x in verified for x in ns):
            newv.append('@' + os.path.basename(path)[:-2])
            rest -= set(ns)
    # old files go, new ones are written (CRLF like the rest of the repository)
    for sx in srcs:
        os.remove(sx['path'])
    for d in sorted({os.path.dirname(p) for p in out}):
        os.makedirs(d, exist_ok=True)
    for path, (txt, chunks, srcs_) in out.items():
        open(path, 'w', encoding='utf8', newline='').write(txt.replace('\n', '\r\n'))
    for d in glob.glob('src/reimpl/ovl*'):
        if os.path.isdir(d) and not os.listdir(d):
            os.rmdir(d)
    hdr = [c for c in comments if c.startswith('# Functions whose C passes')]
    open('config/verification/port_verified.txt', 'w', encoding='utf8', newline='').write(
        '\r\n'.join(hdr + ['# regenerated by tools/layout_move.py: @<file> = every function of that C file'] + sorted(newv) +
                    ['# functions of files that are not verified completely'] + sorted(rest)) + '\r\n')
    print('written')
    return 0


if __name__ == '__main__':
    sys.exit(main())
