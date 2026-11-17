#!/usr/bin/env python3
"""DRY RUN ONLY: shows what applying docs/rename_map.tsv would change. It never writes to any file of the repository.

There is deliberately no --apply flag. When the real applier is written it will be a separate, reviewed change.

What it does
  1. Reads docs/rename_map.tsv: every row with a new_name different from old_name is a rename (module + old -> new).
  2. Scans, read-only:
       symbol_addrs*.txt      lines that would be renamed / lines that would have to be ADDED (placeholders have none)
       src/**/*.c, include/*.h  identifiers in code, in comments, in string literals, and __asm__("label") strings
       tools/*.py              word matches (setups are keyed by function name strings)
       docs/, README.md        word matches (documentation, port_verified.txt, port_tracker.md): not auto-renamed
  3. Checks for problems: new name equal to another identifier of the code base, to a C keyword or libc name, two
     different renames in one file for the same old name, old names that cannot be resolved to one module.

Resolution of an identifier in a file of module M: (M, name) first, then (main, name), then a unique row of any module,
then the module 'ovl?' (overlay code declared in EXE headers). Anything else is reported as ambiguous.

  python3 tools/apply_rename.py              # summary + problems
  python3 tools/apply_rename.py -v           # per file counts
  python3 tools/apply_rename.py --file src/reimpl/core_map.c   # every occurrence in one file
  python3 tools/apply_rename.py --only ovl1  # restrict the renames to one module
Exit status 1 when problems were found.
"""
import argparse, csv, glob, os, re, sys
from collections import defaultdict, Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAP = os.path.join(ROOT, 'docs', 'rename_map.tsv')
IDENT = re.compile(r'[A-Za-z_]\w*')
C_RESERVED = set('''auto break case char const continue default do double else enum extern float for goto if inline int long
register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while asm
NULL abs atoi atol bsearch calloc exit free getenv labs malloc memchr memcmp memcpy memmove memset printf putchar puts
qsort rand realloc setjmp longjmp sprintf srand strcat strchr strcmp strcpy strlen strncmp strncpy strstr tolower toupper
main start'''.split())


def read(path):
    with open(path, encoding='utf8', errors='replace', newline='') as f:
        return f.read().replace('\r\n', '\n')


def module_of(rel):
    m = re.match(r'src/reimpl/(ovl\d)/', rel)
    if m:
        return m.group(1)
    if rel.startswith('src/reimpl/'):
        return 'main'
    m = re.match(r'include/(ovl\d)\.h$', rel)
    if m:
        return m.group(1)
    if rel.startswith('include/'):
        return 'main'
    return None


def lex_c(text):
    """Yield (kind, start, end) for 'ident' (code), 'comment', 'string' pieces of C source."""
    i, n = 0, len(text)
    out = []
    while i < n:
        c = text[i]
        if c == '/' and text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(('comment', i, j)); i = j
        elif c == '/' and text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            out.append(('comment', i, j)); i = j
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            out.append(('string', i, min(j + 1, n))); i = j + 1
        elif c.isalpha() or c == '_':
            m = IDENT.match(text, i)
            out.append(('ident', m.start(), m.end())); i = m.end()
        else:
            i += 1
    return out


def main():
    ap = argparse.ArgumentParser(description='dry run of the rename map application (never writes)')
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--file', help='show every occurrence in this file')
    ap.add_argument('--only', help='restrict to the renames of one module (main, ovl1..)')
    args = ap.parse_args()
    os.chdir(ROOT)

    rows = list(csv.DictReader(open(MAP, encoding='utf8', newline=''), delimiter='\t'))
    renames = []       # rows that change a name
    for r in rows:
        if r['new_name'] and r['new_name'] != r['old_name'] and r['module'] != 'types':
            if args.only and r['module'] != args.only:
                continue
            renames.append(r)
    type_renames = [r for r in rows if r['module'] == 'types' and r['new_name'] and r['new_name'] != r['old_name']]
    renames += type_renames
    problems = []

    # index: old name (and aliases) -> rows
    index = defaultdict(list)
    for r in renames:
        for nm in [r['old_name']] + r['aliases'].split():
            index[nm].append(r)

    def resolve(name, mod):
        rs = index.get(name)
        if not rs:
            return None
        for want in (mod, 'main', 'types'):
            c = [r for r in rs if r['module'] == want]
            if len(c) == 1:
                return c[0]
        if len(rs) == 1:
            return rs[0]
        c = [r for r in rs if r['module'] == 'ovl?']
        if len(c) == 1:
            return c[0]
        return 'ambiguous'

    print('rename map: %d rows, %d renames (%d types)' % (len(rows), len(renames), len(type_renames)))
    bymod = Counter(r['module'] for r in renames)
    print('  per module: ' + ', '.join('%s=%d' % kv for kv in sorted(bymod.items())))
    print('  by status : ' + ', '.join('%s=%d' % kv for kv in sorted(Counter(r['status'] for r in renames).items())))

    # ---- 1. symbol_addrs files -------------------------------------------------------------------------------
    print('\n[1] symbol_addrs*.txt (the names splat gives to the asm)')
    sym_files = {'main': 'symbol_addrs.txt'}
    for n in ('ovl1', 'ovl2', 'ovl3', 'ovl4', 'ovl5', 'ovl6'):
        sym_files[n] = 'symbol_addrs_%s.txt' % n
    sym_lines = {}
    for mod, f in sym_files.items():
        d = {}
        if os.path.exists(f):
            for ln in read(f).split('\n'):
                m = re.match(r'^\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;', ln)
                if m:
                    d[m.group(1)] = int(m.group(2), 16)
        sym_lines[mod] = d
    for mod in sym_files:
        rs = [r for r in renames if r['module'] == mod]
        ren = [r for r in rs if r['old_name'] in sym_lines[mod]]
        add = [r for r in rs if r['old_name'] not in sym_lines[mod]]
        existing = set(sym_lines[mod])
        clash = [r for r in rs if r['new_name'] in existing and r['new_name'] != r['old_name']]
        for r in clash:
            problems.append('symbol_addrs: new name %s (%s %s) already exists in %s' % (r['new_name'], mod, r['address'], sym_files[mod]))
        if rs:
            print('  %-22s rename %4d existing lines, add %4d new lines' % (sym_files[mod], len(ren), len(add)))

    # ---- 2. C sources and headers ----------------------------------------------------------------------------
    c_files = sorted(glob.glob('src/**/*.c', recursive=True) + glob.glob('include/*.h'))
    all_idents = set()
    occ = defaultdict(lambda: Counter())        # file -> Counter(kind)
    details = defaultdict(list)
    asm_labels = Counter()
    for f in c_files:
        rel = f.replace('\\', '/')
        mod = module_of(rel) or 'main'
        text = read(f)
        pieces = lex_c(text)
        for kind, a, b in pieces:
            if kind == 'ident':
                all_idents.add(text[a:b])
        for kind, a, b in pieces:
            seg = text[a:b]
            names = [seg] if kind == 'ident' else IDENT.findall(seg)
            for nm in names:
                if nm not in index:
                    continue
                r = resolve(nm, mod)
                if r is None:
                    continue
                if r == 'ambiguous':
                    problems.append('%s: "%s" matches several rows and cannot be resolved for module %s' % (rel, nm, mod))
                    continue
                k = kind
                if kind == 'string' and re.search(r'(__asm__|asm)\s*\(\s*$', text[max(0, a - 20):a]):
                    k = 'asm-label'
                    asm_labels[rel] += 1
                occ[rel][k] += 1
                if args.file and rel == args.file.replace('\\', '/'):
                    line = text.count('\n', 0, a) + 1
                    details[rel].append((line, k, nm, r['new_name']))
    print('\n[2] C sources and headers')
    tot = Counter()
    for rel, c in occ.items():
        tot.update(c)
    print('  occurrences: code=%d, comment=%d, string=%d, asm-label=%d in %d files' % (
        tot['ident'], tot['comment'], tot['string'], tot['asm-label'], len(occ)))
    if args.verbose:
        for rel, c in sorted(occ.items(), key=lambda kv: -sum(kv[1].values())):
            print('    %-46s code=%-4d comment=%-4d string=%-3d asm-label=%d' % (
                rel, c['ident'], c['comment'], c['string'], c['asm-label']))
    if args.file:
        rel = args.file.replace('\\', '/')
        for line, k, nm, new in sorted(details[rel]):
            print('    %s:%d  [%s]  %s -> %s' % (rel, line, k, nm, new))

    # ---- 3. name conflicts ------------------------------------------------------------------------------------
    print('\n[3] checks')
    old_set = {r['old_name'] for r in renames}
    for r in renames:
        nn = r['new_name']
        if nn in C_RESERVED and not (nn == 'main' and r['old_name'] == 'main'):
            problems.append('%s %s: new name "%s" is a C keyword or libc name' % (r['module'], r['address'], nn))
        if nn in all_idents and nn not in old_set:
            problems.append('%s %s: new name "%s" is already an identifier in the C code base' % (r['module'], r['address'], nn))
        if nn in old_set and nn != r['old_name']:
            problems.append('%s %s: new name "%s" is the current name of another row (rename chain)' % (r['module'], r['address'], nn))
    seen = defaultdict(list)
    for r in renames:
        seen[r['new_name']].append(r)
    for nn, rs in seen.items():
        if len(rs) > 1:
            problems.append('new name "%s" is used by %d rows: %s' % (nn, len(rs), ', '.join('%s %s' % (x['module'], x['address']) for x in rs[:4])))
    # a name that is kept (new == old) must not be reused either
    kept = {r['old_name'] for r in rows if r['new_name'] and r['new_name'] == r['old_name']}
    for r in renames:
        if r['new_name'] in kept:
            problems.append('%s %s: new name "%s" equals a kept name of another row' % (r['module'], r['address'], r['new_name']))

    # ---- 4. tools and docs ------------------------------------------------------------------------------------
    names_re = re.compile(r'(?<![A-Za-z0-9_])(' + '|'.join(re.escape(x) for x in sorted(index, key=len, reverse=True)) + r')(?![A-Za-z0-9_])') if index else None
    print('\n[4] files that mention old names but are NOT part of the C scan (would need separate handling)')
    extra = sorted(glob.glob('tools/*.py') + glob.glob('tools/*.sh') + glob.glob('docs/**/*.md', recursive=True) +
                   glob.glob('docs/*.txt') + ['README.md', 'CLAUDE.md', 'Makefile'])
    rows_x = []
    for f in extra:
        if not os.path.exists(f) or os.path.basename(f) == 'rename_map.tsv':
            continue
        n = len(names_re.findall(read(f))) if names_re else 0
        if n:
            rows_x.append((n, f.replace('\\', '/')))
    for n, f in sorted(rows_x, reverse=True)[:25 if not args.verbose else 999]:
        kind = 'setups keyed by name' if 'difftest' in f else 'generated docs' if f.endswith(('port_tracker.md', 'port_verified.txt')) else 'documentation / tooling'
        print('    %5d  %-48s %s' % (n, f, kind))
    if len(rows_x) > 25 and not args.verbose:
        print('    ... %d more files (use -v)' % (len(rows_x) - 25))

    # ---- verdict -----------------------------------------------------------------------------------------------
    print('\n[5] problems: %d' % len(problems))
    for p in problems[:60]:
        print('  - ' + p)
    if len(problems) > 60:
        print('  ... %d more' % (len(problems) - 60))
    print('\nDRY RUN: nothing was written.')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
