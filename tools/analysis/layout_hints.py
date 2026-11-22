#!/usr/bin/env python3
"""Boundary finder for the hypothetical source layout (docs/source_layout_plan.md, phase 2).

For a code range of a module it lists every gap between two neighbouring functions with evidence for a source file boundary:

  cross   number of PRIVATE data symbols (referenced by few functions) whose references span the gap
          (a global used by functions on both sides of the gap argues against a boundary)
  shared  same for symbols with MANY references (header globals): ignored in the score, shown for information
  ro      last rodata symbol referenced before the gap / first one after it (string and jump table pools are per file and
          contiguous, so a boundary shows as a jump of the pool address)
  call    1 if a function from before calls a function after (or the reverse) only through a direct jal: small callers are common
          inside one file, so this is weak

A gap with cross == 0 is a strong candidate; the output marks them with '<<<'. Needs the local splat output (asm/<module>).

  python tools/analysis/layout_hints.py ovl2 0x8009B620 0x800A4404 [--max-refs 8] [--all]
"""
import argparse, glob, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import port_status as ps


def load_data_syms(mod):
    """name -> address for every dlabel/jlabel of the module's data files."""
    syms = {}
    for f in glob.glob('asm/%s/data/*.s' % mod):
        lab = None
        for l in open(f, encoding='utf8'):
            m = re.match(r'(?:dlabel|jlabel)\s+(\w+)', l)
            if m:
                lab = m[1]
                continue
            if lab:
                a = re.search(r'/\*\s*[0-9A-F]+\s+([0-9A-F]{8})\s', l)
                if a:
                    syms[lab] = int(a[1], 16)
                    lab = None
    # names that only live in the symbol files (renamed data); data type symbols only, functions are skipped
    for f in sorted(glob.glob('config/symbols/symbol_addrs*.txt')):
        if not os.path.exists(f):
            continue
        for l in open(f, encoding='utf8'):
            m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+);(.*)', l)
            if m and 'type:func' not in m[3]:
                syms.setdefault(m[1], int(m[2], 16))
    return _AutoSyms(syms)


class _AutoSyms(dict):
    """Unnamed D_/jtbl_ symbols carry their address in the name."""
    def __missing__(self, k):
        m = re.match(r'(?:D|jtbl)_([0-9A-F]{8})$', k)
        if not m:
            raise KeyError(k)
        return int(m[1], 16)
    def __contains__(self, k):
        return dict.__contains__(self, k) or bool(re.match(r'(?:D|jtbl)_[0-9A-F]{8}$', k))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('mod')
    ap.add_argument('lo', type=lambda x: int(x, 16))
    ap.add_argument('hi', type=lambda x: int(x, 16))
    ap.add_argument('--max-refs', type=int, default=8, help='symbols with more referencing functions count as shared')
    ap.add_argument('--window', type=int, default=6, help='max distance (in functions) between two references that still bridge a gap')
    ap.add_argument('--thresh', type=int, default=0, help='report gaps with cross <= thresh')
    ap.add_argument('--pool', action='store_true', help='list the rodata (string / jump table) range of every function and exit')
    ap.add_argument('--all', action='store_true', help='print every gap, not only candidates')
    a = ap.parse_args()

    allf = ps.load_functions()
    funcs = sorted((f for f in allf.values() if f['mod'] == a.mod and a.lo <= f['addr'] < a.hi),
                   key=lambda f: f['addr'])
    syms = load_data_syms(a.mod)
    # body text per function for %hi references
    refs = {}
    bodies = {}
    for fn in {f['file'] for f in funcs}:
        t = open('asm/%s/%s.s' % (a.mod, fn), encoding='utf8').read()
        for m in re.finditer(r'nonmatching (\w+), 0x[0-9A-F]+\n\nglabel \1\n(.*?)endlabel \1', t, re.S):
            bodies[m[1]] = m[2]
    users = {}
    for i, f in enumerate(funcs):
        s = set(re.findall(r'%(?:hi|lo|gp_rel)\((\w+)', bodies.get(f['name'], '')))
        s |= set(re.findall(r'\b(jtbl_[0-9A-F]{8})\b', bodies.get(f['name'], '')))
        s = {x for x in s if x in syms}
        refs[i] = s
        for x in s:
            users.setdefault(x, []).append(i)

    # a symbol bridges gap i when two CONSECUTIVE references of it, at most --window functions apart, enclose the gap
    def bridges(u):
        u = sorted(u)
        return [(p, q) for p, q in zip(u, u[1:]) if q - p <= a.window]
    private = {x: bridges(u) for x, u in users.items() if len(u) <= a.max_refs}
    shared = {x: bridges(u) for x, u in users.items() if len(u) > a.max_refs}
    # rodata = symbol below the first code address of the module
    code_lo = min(f['addr'] for f in allf.values() if f['mod'] == a.mod)
    ro_addrs = []
    for path in glob.glob('asm/%s/data/*.rodata.s' % a.mod):
        with open(path, encoding='utf8') as f:
            for match in re.finditer(r'/\*\s*[0-9A-F]+\s+([0-9A-F]{8})\s', f.read()):
                addr = int(match[1], 16)
                if addr < code_lo:
                    ro_addrs.append(addr)
    head_lo = min(ro_addrs, default=code_lo)
    head_hi = max(ro_addrs, default=code_lo - 1)
    idx = {f['name']: i for i, f in enumerate(funcs)}
    edges = [(min(i, idx[c]), max(i, idx[c])) for i, f in enumerate(funcs) for c in f['calls']
             if c in idx and idx[c] != i and abs(idx[c] - i) <= a.window]

    def ro_of(i):
        r = [syms[x] for x in refs[i] if head_lo <= syms[x] <= head_hi]
        return (min(r), max(r)) if r else None

    print('%d functions, %d private, %d shared symbols' % (len(funcs), len(private), len(shared)))
    if a.pool:
        for i, f in enumerate(funcs):
            r = ro_of(i)
            if r:
                print('%-3d %08X %-34s ro %08X..%08X' % (i, f['addr'], f['name'][:34], r[0], r[1]))
        return
    print('%-3s %-9s %-5s %-5s %-5s %-28s %-28s %s' % ('#', 'gap', 'cross', 'shrd', 'calls', 'before', 'after', 'ro before -> after'))
    last_ro = None
    for i in range(len(funcs) - 1):
        cross = sum(1 for b in private.values() if any(p <= i < q for p, q in b))
        callx = sum(1 for p, q in edges if p <= i < q)
        shr = sum(1 for b in shared.values() if any(p <= i < q for p, q in b))
        r = ro_of(i + 1)
        rb = ro_of(i) or last_ro
        if ro_of(i):
            last_ro = ro_of(i)
        ro = ''
        if rb and r:
            ro = '%08X -> %08X (%+d)' % (rb[1], r[0], r[0] - rb[1])
        mark = '<<<' if cross + callx <= a.thresh else ''
        if cross + callx <= a.thresh or a.all:
            print('%-3d %08X  %-5d %-5d %-5d %-28s %-28s %s %s' % (
                i, funcs[i + 1]['addr'], cross, shr, callx, funcs[i]['name'][:28], funcs[i + 1]['name'][:28], ro, mark))


if __name__ == '__main__':
    main()
