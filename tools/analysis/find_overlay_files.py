#!/usr/bin/env python3
"""Locate per-source-file code extents inside an overlay via its "source/*.c" assert strings.

Usage: find_overlay_files.py N BASE CODE_LO CODE_HI GHIDRA_MODULE
  e.g. find_overlay_files.py 2 0x8008CC90 0x8008FEA4 0x800CF09C OVERLAY2

Prints each source string (address, name), the lui/addiu reference sites in the code range, and the
minimal whole-function extent per file (function boundaries from docs/ghidra_exports/*.csv).
"""
import sys, re, struct, csv, bisect, collections

n, base, lo, hi, mod = int(sys.argv[1]), int(sys.argv[2], 0), int(sys.argv[3], 0), int(sys.argv[4], 0), sys.argv[5]
d = open('disc/file_system/MISC/OVERLAY%d.OVL' % n, 'rb').read()
W = lambda a: struct.unpack_from('<I', d, a - base)[0]
strs = {base + m.start(): m.group()[:-1].decode()
        for m in re.finditer(rb'source/[\x20-\x7e]*\x00', d)}
refs = collections.defaultdict(list)
for a in range(lo, hi, 4):
    w = W(a)
    if w >> 26 == 0x0f:
        rt = (w >> 16) & 31; h = w & 0xffff
        for k in range(a + 4, min(a + 68, hi), 4):
            x = W(k)
            if x >> 26 == 0x09 and ((x >> 21) & 31) == rt:
                lw = struct.unpack_from('<h', d, k - base)[0]
                A = ((h << 16) + lw) & 0xffffffff
                if A in strs:
                    refs[A].append(k)
fs = {}
for f in ['docs/ghidra_exports/bat_and_rob_funcs.csv', 'docs/ghidra_exports/bat_and_rob_funcs_old.csv']:
    for r in csv.DictReader(open(f, encoding='utf-8')):
        m = re.fullmatch(r'%s::([0-9a-fA-F]{8})' % re.escape(mod), r['Location'])
        if m:
            a = int(m[1], 16); fs[a] = max(fs.get(a, 0), int(r['Function Size']))
starts = sorted(fs)
def func_of(a):
    i = bisect.bisect_right(starts, a) - 1
    s = starts[i]; return s, s + fs[s]
print('functions known:', len(starts))
rng = []
for A, p in sorted(strs.items()):
    r = refs.get(A, [])
    print('%08x %-34s refs=%s' % (A, p, ' '.join('%08x' % x for x in r[:4])))
    if r and starts:
        s = func_of(min(r))[0]; e = func_of(max(r))[1]
        rng.append((s, e, p))
print('---- extents')
for s, e, p in sorted(rng):
    print('%08x-%08x %6d  %s' % (s, e, e - s, p))
