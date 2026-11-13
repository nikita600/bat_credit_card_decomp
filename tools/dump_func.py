#!/usr/bin/env python3
"""Print the asm of functions from the local splat output without the address/encoding columns.
Usage: tools/dump_func.py [-m main] name [name ...]"""
import argparse, glob, re, sys

ap = argparse.ArgumentParser()
ap.add_argument('-m', default='main')
ap.add_argument('names', nargs='+')
a = ap.parse_args()
files = sorted(glob.glob('asm/%s/*.s' % a.m))
text = {f: open(f, encoding='utf8').read() for f in files}
for n in a.names:
    for f, t in text.items():
        m = re.search(r'glabel %s\n(.*?)endlabel' % re.escape(n), t, re.S)
        if not m:
            continue
        print('## %s (%s)' % (n, f))
        for l in m[1].splitlines():
            l = re.sub(r'/\* [0-9A-F]+ [0-9A-F]{8} [0-9A-F]{8} \*/', '', l).rstrip()
            if l.strip():
                print(l)
        break
    else:
        print('## %s: not found' % n)
