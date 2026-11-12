#!/usr/bin/env python3
"""Porting progress and the next batch of functions to reimplement in C.

Reads the local splat output (asm/<module>/*.s, not in git) and src/reimpl/*.c (functions with a
`// 0xADDR` comment above them count as ported).

  python tools/port_status.py                 progress per module / source file
  python tools/port_status.py --next 8        suggest the next batch (all modules)
  python tools/port_status.py --next 8 --module main --file core_map
"""
import argparse, collections, glob, os, re

PSYQ = re.compile(r'^(psyq_|text_8005|text_8006)')


def load_functions():
    funcs = {}
    for f in sorted(x.replace('\\', '/') for x in glob.glob('asm/*/*.s')):
        mod, fn = f.split('/')[1], os.path.basename(f)[:-2]
        if fn.startswith('psyq_'):
            continue
        t = open(f, encoding='utf8').read()
        for m in re.finditer(r'nonmatching (\w+), (0x[0-9A-F]+)\n\nglabel \1\n(.*?)endlabel \1', t, re.S):
            name, size, body = m[1], int(m[2], 16), m[3]
            ins = re.findall(r'\*/\s+(\w+)', body)
            addr = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ', body)
            funcs[(mod, name)] = dict(
                mod=mod, file=fn, name=name, size=size, addr=int(addr[1], 16) if addr else 0,
                calls=sorted(set(re.findall(r'\bjal\s+(\w+)', body))), indirect=len(re.findall(r'\bjalr\s', body)),
                gte=any(re.match(r'(mtc2|mfc2|ctc2|cfc2|cop2|lwc2|swc2)', i) for i in ins),
                switch='jtbl_' in body)
    return funcs


def ported_names():
    names = set()
    for c in glob.glob('src/reimpl/*.c'):
        t = open(c, encoding='utf8').read()
        for m in re.finditer(r'//\s*0x[0-9A-Fa-f]+[^\n]*\n[^\n(]*?\b(\w+)\s*\(', t):
            names.add(m[1])
        for m in re.finditer(r'/\*\s*0x[0-9A-Fa-f]+[^*]*\*/\s*\n[^\n(]*?\b(\w+)\s*\(', t):
            names.add(m[1])
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--next', type=int, default=0)
    ap.add_argument('--module')
    ap.add_argument('--file')
    a = ap.parse_args()
    funcs = load_functions()
    done = ported_names()
    if not a.next:
        by = collections.defaultdict(lambda: [0, 0, 0, 0])
        for (mod, name), f in funcs.items():
            k = (mod, f['file'] if not f['file'].startswith('text_') else 'text_*')
            by[k][0] += 1; by[k][1] += f['size']
            if name in done:
                by[k][2] += 1; by[k][3] += f['size']
        tf = sum(v[0] for v in by.values()); td = sum(v[2] for v in by.values())
        tb = sum(v[1] for v in by.values()); tdb = sum(v[3] for v in by.values())
        for k, v in sorted(by.items()):
            print('%-5s %-20s %4d/%-4d funcs  %6d/%-6d bytes' % (k[0], k[1], v[2], v[0], v[3], v[1]))
        print('TOTAL %d/%d functions, %d/%d bytes (%.1f%%)' % (td, tf, tdb, tb, 100.0 * tdb / tb))
        return

    def unknown_callees(f):
        n = 0
        for c in f['calls']:
            if re.match(r'func_[0-9A-F]{8}$', c) and c not in done:
                n += 1
        return n

    cand = []
    for (mod, name), f in funcs.items():
        if name in done or (a.module and mod != a.module) or (a.file and f['file'] != a.file):
            continue
        if f['gte']:
            continue    # needs inline asm support first
        cand.append(f)
    # prefer: few not-yet-understood callees, no indirect calls / switches, then small
    cand.sort(key=lambda f: (unknown_callees(f), f['indirect'] + f['switch'], f['size']))
    for f in cand[:a.next]:
        print('%-5s %-18s %-30s 0x%08X %5d bytes  calls=%d unknown=%d%s%s' % (
            f['mod'], f['file'], f['name'], f['addr'], f['size'], len(f['calls']), unknown_callees(f),
            ' switch' if f['switch'] else '', ' jalr' if f['indirect'] else ''))


if __name__ == '__main__':
    main()
