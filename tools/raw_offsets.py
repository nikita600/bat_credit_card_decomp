#!/usr/bin/env python3
"""Find raw-offset memory accesses in src/ (candidates for named struct fields).

Patterns:  *(T *)(base + 0xN)   base[0xN]   *(T *)((u8 *)base + 0xN)
Usage: python tools/raw_offsets.py [--md out.md] [--file SUBSTR]
Groups hits by file -> function -> base expression -> offset (with width/type).
"""
import re, sys, os, collections, argparse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAST = re.compile(
    r'\*\s*\(\s*(?:const\s+)?(\w+)\s*\*\s*\)\s*\(\s*(?:\(\s*(?:const\s+)?u8\s*\*\s*\)\s*)?'
    r'([A-Za-z_][\w\.\->]*(?:\[[^\]]*\])?)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)')
CAST_DEREF = re.compile(  # *(T *)(*(u8 **)(base + N) + M): nested pointer chain
    r'\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*\*\s*\(\s*u8\s*\*\*\s*\)\s*\(\s*(\w+)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)')
FLDM = re.compile(r'FLD(8|16|32|P)\(\s*([^,()]+(?:\([^()]*\))?[^,()]*?)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\)')
FLDT = re.compile(r'FLD\(\s*([^,()]+?)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*,\s*(\w+)\s*\)')
IDX = re.compile(r'\b([A-Za-z_]\w*)\s*\[\s*(0x[0-9A-Fa-f]{3,})\s*\]')
FUNC = re.compile(r'^(?:[A-Za-z_][\w \*]*?)\b([A-Za-z_]\w*)\s*\([^;]*$')
DECL_ARR = re.compile(r'^\s*(?:u8|s8|char|u16|s16|u32|s32|int)\s+\w+\[0x')


def scan(path):
    hits = []
    func = '?'
    with open(path, encoding='utf-8', errors='replace') as f:
        for n, line in enumerate(f, 1):
            if line and not line[0].isspace() and not line.startswith(('//', '/*', '#', '}', '{', '*')):
                m = FUNC.match(line)
                if m:
                    func = m.group(1)
            if DECL_ARR.match(line) or 'pad' in line and '[0x' in line:
                continue
            for m in CAST.finditer(line):
                hits.append((n, func, m.group(2), int(m.group(3), 0), m.group(1), line.strip()))
            for m in CAST_DEREF.finditer(line):
                hits.append((n, func, '*(%s+0x%X)' % (m.group(2), int(m.group(3), 0)),
                             int(m.group(4), 0), m.group(1), line.strip()))
            for m in FLDM.finditer(line):
                hits.append((n, func, m.group(2).strip(), int(m.group(3), 0), 'FLD' + m.group(1), line.strip()))
            for m in FLDT.finditer(line):
                hits.append((n, func, m.group(1).strip(), int(m.group(2), 0), m.group(3), line.strip()))
            for m in IDX.finditer(line):
                if m.group(1) in ('buf', 'list', 'pal'):
                    continue
                hits.append((n, func, m.group(1), int(m.group(2), 0), 'u8[]', line.strip()))
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--md')
    ap.add_argument('--file', default='')
    a = ap.parse_args()
    out = []
    total = 0
    for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
        for fn in sorted(fs):
            if not fn.endswith('.c') or a.file not in fn:
                continue
            p = os.path.join(dp, fn)
            hits = scan(p)
            if not hits:
                continue
            total += len(hits)
            rel = os.path.relpath(p, ROOT).replace('\\', '/')
            out.append('## %s (%d)\n' % (rel, len(hits)))
            byf = collections.OrderedDict()
            for h in hits:
                byf.setdefault(h[1], []).append(h)
            for func, hs in byf.items():
                out.append('### %s' % func)
                byb = collections.OrderedDict()
                for h in hs:
                    byb.setdefault(h[2], []).append(h)
                for base, bh in byb.items():
                    offs = collections.OrderedDict()
                    for h in bh:
                        offs.setdefault((h[3], h[4]), []).append(h[0])
                    items = ', '.join('0x%X:%s x%d' % (o, t, len(l))
                                      for (o, t), l in sorted(offs.items()))
                    out.append('- `%s`: %s' % (base, items))
                out.append('')
    out.append('\nTotal hits: %d' % total)
    text = '\n'.join(out)
    if a.md:
        with open(a.md, 'w', encoding='utf-8') as f:
            f.write(text)
    else:
        print(text)


if __name__ == '__main__':
    main()
