#!/usr/bin/env python3
"""Type-aware struct field rename. Run in WSL from the repo root:
   python3 renamefields.py spec.txt
spec.txt lines: `Struct old new` (# comments allowed).
1) renames the declaration in include/**/*.h inside the struct body (code part of each line only),
2) syntax-checks every src/reimpl/**/*.c with the MIPS gcc and fixes each "has no member named" error in place,
   until no such error is left.
"""
import re, sys, glob, subprocess, os
from concurrent.futures import ThreadPoolExecutor

CF = ['-EL', '-march=r3000', '-mabi=32', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G8', '-Os',
      '-ffreestanding', '-fno-builtin', '-fsyntax-only', '-w', '-Iinclude', '-fmax-errors=0']

spec = {}
for ln in open(sys.argv[1]):
    ln = ln.split('#')[0].split()
    if len(ln) == 3:
        spec[(ln[0], ln[1])] = ln[2]


def rd(p):
    return open(p, 'rb').read().decode('utf-8', 'replace')


def wr(p, t):
    open(p, 'wb').write(t.encode('utf-8'))


# 1) headers
hdrs = glob.glob('include/**/*.h', recursive=True)
done = set()
for h in hdrs:
    t = rd(h)
    orig = t
    for (st, old) in spec:
        new = spec[(st, old)]
        pat = re.compile(r'(typedef\s+struct\s+%s\b\s*\{|\bstruct\s+%s\s*\{)' % (st, st))
        # also `typedef struct { ... } St;`
        spans = []
        for m in pat.finditer(t):
            i = m.end(); d = 1
            while d and i < len(t):
                d += (t[i] == '{') - (t[i] == '}')
                i += 1
            spans.append((m.end(), i - 1))
        for m in re.finditer(r'typedef\s+struct\s*\{', t):
            i = m.end(); d = 1
            while d and i < len(t):
                d += (t[i] == '{') - (t[i] == '}')
                i += 1
            nm = re.match(r'\s*(\w+)\s*;', t[i:])
            if nm and nm.group(1) == st:
                spans.append((m.end(), i - 1))
        for (a, b) in reversed(spans):
            body = t[a:b]
            out = []
            for line in body.split('\n'):
                k = line.find('/*')
                code, cm = (line, '') if k < 0 else (line[:k], line[k:])
                n2 = re.sub(r'\b%s\b' % re.escape(old), new, code)
                if n2 != code:
                    done.add((st, old))
                out.append(n2 + cm)
            t = t[:a] + '\n'.join(out) + t[b:]
    if t != orig:
        wr(h, t)
missing = set(spec) - done
if missing:
    print('NOT FOUND in headers:', sorted(missing))

# 2) iterate compiler errors
files = sorted(glob.glob('src/**/*.c', recursive=True))
ERR = re.compile(r"^(?P<f>[^:\s][^:]*):(?P<l>\d+):(?P<c>\d+): error: '(?P<ty>[^']*)'(?: \{aka '(?P<aka>[^']*)'\})? has no member named '(?P<m>\w+)'")


def check(f):
    r = subprocess.run(['mipsel-linux-gnu-gcc'] + CF + [f], capture_output=True, text=True, env=dict(os.environ, LC_ALL='C'))
    return f, r.stderr


def tyname(s):
    return re.sub(r'^(struct|union)\s+', '', s.strip().replace('const ', '').strip())


for rnd in range(12):
    with ThreadPoolExecutor(3) as ex:
        res = list(ex.map(check, files))
    fixes = {}
    other = []
    for f, err in res:
        for ln in err.splitlines():
            m = ERR.match(ln)
            if m:
                names = [tyname(m.group('ty'))] + ([tyname(m.group('aka'))] if m.group('aka') else [])
                new = None
                for n in names:
                    if (n, m.group('m')) in spec:
                        new = spec[(n, m.group('m'))]
                if new is None:
                    other.append(ln)
                    continue
                fixes.setdefault(m.group('f'), set()).add((int(m.group('l')), int(m.group('c')), m.group('m'), new))
            elif ': error:' in ln:
                other.append(ln)
    if not fixes:
        print('round', rnd, 'no more fixes; other errors:', len(other))
        for o in other[:30]:
            print(o)
        break
    nfix = 0
    for f, items in fixes.items():
        lines = rd(f).split('\n')
        for (l, c, old, new) in sorted(items, reverse=True, key=lambda x: (x[0], x[1])):
            s = lines[l - 1]
            occ = [mm.start() for mm in re.finditer(r'\b%s\b' % old, s)]
            if not occ:
                continue
            pos = min(occ, key=lambda p: abs(p - (c - 1)))
            lines[l - 1] = s[:pos] + new + s[pos + len(old):]
            nfix += 1
        wr(f, '\n'.join(lines))
    print('round', rnd, 'fixed', nfix)
