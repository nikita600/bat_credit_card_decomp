#!/usr/bin/env python3
"""Phase 6 of docs/source_layout_plan.md: which hypothetical source file owns which data (rodata, .data, .sdata)?

Reads the splat asm of a module (asm/<module>/*.s: one file per hypothetical source file after phase 4, asm/<module>/data/*.s)
and finds, for every data label, the code files that reference it (%hi / %lo / %gp_rel / jtbl_ names). A label used by exactly one
file is PRIVATE to it. In the original build the data of one source file is contiguous (same link order as the code), so the
private labels of the files, ordered by address, must follow the code order; this tool prints the owner runs and the breaks.

  python tools/layout_data.py ovl2 asm/ovl2/data/ovl2_head.rodata.s            owner runs
  python tools/layout_data.py ovl2 asm/ovl2/data/ovl2_head.rodata.s --cuts     proposed cut points (file -> first private label)

A data file is monotone when the first-to-last private span of no file overlaps the span of another one; --cuts refuses
non-monotone files (their data is shared by too many files to be cut safely).
"""
import argparse, collections, glob, os, re, sys


def labels(path):
    labs, cur = [], None
    for l in open(path, encoding='utf8'):
        m = re.match(r'(?:dlabel|jlabel) (\w+)', l)
        if m:
            cur = m[1]
            continue
        a = re.search(r'/\*\s*([0-9A-F]+)\s+([0-9A-F]{8})\s', l)
        if cur and a:
            labs.append((int(a[2], 16), cur, int(a[1], 16)))
            cur = None
    return labs


def owners(mod, names):
    refs = collections.defaultdict(set)
    for f in glob.glob('asm/%s/*.s' % mod):
        fn = os.path.basename(f)[:-2]
        t = open(f, encoding='utf8').read()
        for n in set(re.findall(r'%(?:hi|lo|gp_rel)\((\w+)', t)) | set(re.findall(r'\b(jtbl_[0-9A-F]{8})\b', t)):
            if n in names:
                refs[n].add(fn)
    return refs


def cuts_of(mod, path):
    """-> (cuts, outliers, nlabels): cuts = [(address, file stem)] sorted by address, one per file that owns private labels
    (start of its biggest run of private labels); outliers = [(address, file stem)] private labels outside that run."""
    labs = sorted(labels(path))
    refs = owners(mod, {n for _, n, _ in labs})
    runs = []                                      # (file, [addresses]) consecutive private labels of one file
    for addr, n, off in labs:
        r = refs.get(n, set())
        if len(r) != 1:
            continue
        f = next(iter(r))
        if runs and runs[-1][0] == f:
            runs[-1][1].append(addr)
        else:
            runs.append((f, [addr]))
    best = {}
    for f, addrs in runs:
        if f not in best or len(addrs) > len(best[f]):
            best[f] = addrs
    cuts = sorted((addrs[0], f) for f, addrs in best.items())
    outl = [(a, f) for f, addrs in runs if addrs is not best[f] for a in addrs]
    return cuts, outl, len(labs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('mod')
    ap.add_argument('data')
    ap.add_argument('--cuts', action='store_true')
    ap.add_argument('--runs', action='store_true', help='tolerant version of --cuts: biggest run of private labels per file')
    a = ap.parse_args()
    if a.runs:
        cuts, outl, n = cuts_of(a.mod, a.data)
        for ad, f in cuts:
            print('  %08X %s' % (ad, f))
        for ad, f in outl:
            print('  outlier %08X (%s) lies outside its main run' % (ad, f))
        return 0
    labs = sorted(labels(a.data))
    refs = owners(a.mod, {n for _, n, _ in labs})
    order = {}                                     # code order of the files = address of their first function
    for f in glob.glob('asm/%s/*.s' % a.mod):
        t = open(f, encoding='utf8').read()
        m = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', t)
        if m:
            order[os.path.basename(f)[:-2]] = int(m[1], 16)
    span = {}
    for addr, n, off in labs:
        r = refs.get(n, set())
        if len(r) == 1:
            f = next(iter(r))
            lo, hi = span.get(f, (addr, addr))
            span[f] = (min(lo, addr), max(hi, addr))
    files = sorted(span, key=lambda f: span[f][0])
    print('private spans of %s (%d labels, %d files):' % (a.data, len(labs), len(files)))
    bad = []
    prev = None
    for f in files:
        lo, hi = span[f]
        flag = ''
        if prev and lo < span[prev][1]:
            flag = '  <-- overlaps %s' % prev
            bad.append(f)
        if prev and order.get(f, 0) < order.get(prev, 0):
            flag += '  (code order differs)'
        print('  %08X-%08X %-28s%s' % (lo, hi, f, flag))
        prev = f if not flag or prev is None or span[f][1] > span[prev][1] else prev
    if a.cuts:
        if bad:
            print('NOT MONOTONE: %d files overlap, no cuts proposed' % len(bad))
            return 1
        print('cuts (first private label of each file; earlier labels join the previous file):')
        for f in files:
            print('  %08X %s' % (span[f][0], f))
    return 0


if __name__ == '__main__':
    sys.exit(main())
