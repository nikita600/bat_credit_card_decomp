#!/usr/bin/env python3
"""Generate src/data/defs_<module>.c: the real definitions of the game variables a module owns.

    python tools/gen_defs.py ovl6 [--check]

The game code declares its fixed-address data with `GVAR(type, name[, [dims]])` (include/types.h), always as `extern`.
On the PS1 image build the variable is in the original image; on a hosted platform something has to DEFINE it. This tool
writes that file: for every GVAR variable whose symbol is in the module's symbol file (symbol_addrs.txt = `main`,
symbol_addrs_ovlN.txt = overlay N: the owner is the symbol file, not the header that happens to declare it) it emits
`type name[dims];` with the type copied from the declaration. The generated file first includes the headers that declare
the variables, so a mismatching type is a compile error, not a silent difference.

Arrays declared without a length (`[]`) need one: src/data/sizes.txt (`Name count`, in elements). Missing ones are
listed and the generated line is a comment. The file defines NO starting values: bss stays zero and the initialised
data is filled from the user's own copy of the game at start-up (step 3c of docs/porting_plan.md).
The generated files are not part of the PS1 build (Makefile builds src/reimpl only).
"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from data_inventory import GVARDECL, SYM, read, load_symbols  # noqa: E402
from modules import Module  # noqa: E402
import glob

MAX_GAP = 0x4000     # a bigger distance to the next symbol is not believed (unnamed data in between): size stays missing


def load_sizes():
    sizes = {}
    if os.path.exists('src/data/sizes.txt'):
        for line in read('src/data/sizes.txt').splitlines():
            line = line.split('#')[0].strip()
            if line:
                n, c = line.split()
                sizes[n] = int(c, 0)
    return sizes


def load_aliases():
    out = {}
    if os.path.exists('src/data/aliases.txt'):
        for line in read('src/data/aliases.txt').splitlines():
            line = line.split('#')[0].strip()
            if line:
                n, base, off = line.split()
                out[n] = (base, int(off, 0))
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) != 1:
        raise SystemExit(__doc__)
    mod = args[0]
    syms, _ = load_symbols()
    sizes = load_sizes()
    alldecls = {}                   # name -> [(type, dims, far, file)]
    files = sorted(f.replace(chr(92), '/') for f in glob.glob('include/**/*.h', recursive=True) + glob.glob('src/**/*.c', recursive=True))
    for p in files:
        txt = read(p)
        for m in re.finditer(r'(?:^|(?<=;))[ 	]*(GVAR(?:_FAR)?)\(\s*([^,]+?)\s*,\s*(\w+)\s*(?:,\s*((?:\[[^\]]*\]\s*)*))?\)\s*;',
                             txt, re.M):
            alldecls.setdefault(m[3], []).append((re.sub(r'\s+', ' ', m[2]), (m[4] or '').strip(), m[1] == 'GVAR_FAR',
                                                 p.replace(chr(92), '/')))

    def eligible(f):
        """May the generated file of `mod` use a declaration found in file f? Only shared and own files: the
        headers / sources of another overlay declare the same names with their own types."""
        if f.startswith('include/'):
            h = os.path.basename(f)
            m = re.match(r'ovl(\d)\.h$', h)
            return not m or ('ovl' + m[1]) == mod
        if f.startswith('src/reimpl/'):
            d = f.split('/')[2]
            return d == 'overlay' + mod[3:] if mod != 'main' else not d.startswith('overlay')
        return False

    known = set('void char short int long unsigned signed const volatile struct union enum float double'.split())
    known |= set(re.findall(r'typedef\s+(?:struct|union|enum)\s+(\w+)', ' '.join(read(f) for f in files if f.startswith('include/'))))
    for f in files:
        if f.startswith('include/') and eligible(f.replace(chr(92), '/')):
            t_ = read(f)
            known |= set(re.findall(r'}\s*(\w+)\s*;', t_))
            known |= set(re.findall(r'typedef\s+[^;{]*?(\w+)\s*(?:\[[^\]]*\])?\s*;', t_))
            known |= set(re.findall(r'typedef\s+[^;{]*?\(\s*\*\s*(\w+)\s*\)', t_))
            known |= set(re.findall(r'\bstruct\s+(\w+)', t_))

    macros = set()
    for f in files:
        if f.startswith('include/') and eligible(f):
            macros |= set(re.findall(r'^[ 	]*#[ 	]*define[ 	]+(\w+)', read(f), re.M))

    def dims_known(d):
        return all(w in macros for w in re.findall(r'[A-Za-z_]\w*', d))

    def type_known(t):
        return all(w in known for w in re.findall(r'[A-Za-z_]\w*', t))

    decls, unresolved, foreign = {}, [], {}
    own_text = ' '.join(read(f) for f in files if f.startswith('include/') and eligible(f))
    for n, lst in alldecls.items():
        if n in syms and syms[n][1] == mod:
            ok = [x for x in lst if eligible(x[3]) and type_known(x[0]) and dims_known(x[1])]
            ok.sort(key=lambda x: (not x[3].startswith('include/'),))     # headers first
            if ok:
                decls[n] = ok[0]
            else:
                # declared only by code of other modules (the EXE data an overlay reads): take the first such declaration whose
                # types are known here; it is not checked by the compiler (that header is not included), the others are listed
                alt = [x for x in lst if type_known(x[0]) and dims_known(x[1]) and not re.search(r'\b%s\b' % n, own_text)]
                if alt:
                    decls[n] = alt[0]
                    foreign[n] = [x for x in lst if (x[0], x[1]) != (alt[0][0], alt[0][1])]
                else:
                    unresolved.append(n)
    owned = sorted((n for n in decls if n in syms and syms[n][1] == mod), key=lambda n: syms[n][0])
    lines, headers, missing = [], [], []
    img = None
    m_ = Module(mod)
    if os.path.exists(m_.orig):
        img = open(m_.orig, 'rb').read()
    addrs = sorted(a for a, o in syms.values() if o == mod)
    est = 0
    exact_str = 0
    aliases = load_aliases()
    for n in owned:
        t, d, far, p = decls[n]
        if n in aliases:
            lines.append('/* ALIAS (src/data/aliases.txt): %s is %s + 0x%X, defined by the linker */' % (n, aliases[n][0], aliases[n][1]))
            continue
        if p.startswith('include/') and eligible(p) and p[len('include/'):] not in headers:
            headers.append(p[len('include/'):])
        addr = syms[n][0]
        dim, note = d, ''
        if d.startswith('[]'):         # first dimension missing (rest, e.g. [][4], is kept)
            if n in sizes:
                dim = '[%d]' % sizes[n] + d[2:]
            else:
                nxt = next((a for a in addrs if a > addr), None)
                gap = (nxt - addr) if nxt else None
                strlen = None
                if d == '[]' and t in ('char', 'const char') and img is not None:
                    off = m_.offset(addr)
                    if 0 <= off < len(img):
                        e = img.find(bytes([0]), off)
                        if e >= 0 and e - off < 0x400 and all(32 <= c < 127 or c in (9, 10, 13) for c in img[off:e]):
                            strlen = e - off + 1
                if strlen:
                    dim, note = '[%d]' % strlen, '   /* string: exact length incl. NUL */'
                    exact_str += 1
                elif gap and gap <= MAX_GAP:
                    dim = '[GAP_ELEMS(0x%X, %s)]' % (gap, t + d[2:]) + d[2:]
                    note = '   /* size ESTIMATED from the next symbol: review */'
                    est += 1
                else:
                    missing.append(n)
                    lines.append('/* MISSING SIZE (add to src/data/sizes.txt): %s %s%s; */' % (t, n, d))
                    continue
        sep = '' if t.endswith('*') else ' '
        if n in foreign:
            note += '   /* declared only in %s%s */' % (os.path.basename(p), ('; differs elsewhere: ' + ', '.join(sorted({'%s%s in %s' % (a, b, os.path.basename(c)) for a, b, f_, c in foreign[n]}))) if foreign[n] else '')
        rw = ' GAME_RW' if (t.startswith('const ') and '*' not in t) else ''      # a const OBJECT would land in read-only memory: the loader must write it
        lines.append('%s%s%s%s%s;   /* 0x%08X */%s' % (t, sep, n, dim, rw, addr, note))
    out = ['/* GENERATED by tools/gen_defs.py %s: the definitions of the game variables owned by module %s' % (mod, mod),
           ' * (symbols of %s). Do not edit by hand; no starting values here, see tools/gen_defs.py. */' %
           ('symbol_addrs.txt' if mod == 'main' else 'symbol_addrs_%s.txt' % mod), '#include "game.h"', '#include "data_init.h"', '#include "reloc.h"']
    for h in headers:
        if h != 'game.h':
            out.append('#include "%s"' % h)
    for n in sorted(unresolved, key=lambda x: syms[x][0]):
        lines.append('/* NOT DEFINED: %s (0x%08X) is declared only in code of another module; move its declaration (or its type, now defined in a .c file) to a shared header */' % (n, syms[n][0]))
    out.append('')
    out.append('#define GAP_ELEMS(bytes, type) (((bytes) + sizeof(type) - 1) / sizeof(type))   /* elements that fill `bytes` */')
    out.append('#define GAME_RW __attribute__((section(".data.gamevar")))   /* writable although the object is const */')
    out.append('')
    out += lines
    out.append('')
    out.append("/* where the starting values lie in the user's file (tools/gen_init.py) */")
    out.append('#include "init_%s.inc"' % mod)
    out.append("/* the address words of that data and the registry of the objects (tools/gen_reloc.py) */")
    out.append('#include "reloc_%s.inc"' % mod)
    text = '\n'.join(out) + '\n'
    path = 'src/data/defs_%s.c' % mod
    if '--check' in sys.argv:
        same = os.path.exists(path) and read(path).replace('\r\n', '\n') == text
        print('%s: %s' % (path, 'up to date' if same else 'DIFFERS'))
        sys.exit(0 if same and not missing else 1)
    os.makedirs('src/data', exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('%s: %d definitions (%d exact strings, %d estimated sizes), %d without a size' % (path, len(owned) - len(missing), exact_str, est, len(missing)))
    for n in missing:
        print('  missing size:', n)


if __name__ == '__main__':
    main()
