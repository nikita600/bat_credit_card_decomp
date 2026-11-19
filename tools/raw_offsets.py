#!/usr/bin/env python3
"""Find raw-offset memory accesses in src/ (candidates for named struct fields).

Patterns:  *(T *)(base + 0xN)   base[0xN]   *(T *)((u8 *)base + 0xN)
Usage: python tools/raw_offsets.py [--md out.md] [--file SUBSTR]
Groups hits by file -> function -> base expression -> offset (with width/type).
"""
import re, sys, os, collections, argparse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAST = re.compile(
    r'\*\s*\(\s*(?:const\s+)?(\w+)\s*\*+\s*\)\s*\(\s*(?:\(\s*(?:const\s+)?u8\s*\*\s*\)\s*)?'
    r'([A-Za-z_][\w\.\->]*(?:\[[^\]]*\])?)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)')
CAST_DEREF = re.compile(  # *(T *)(*(u8 **)(base + N) + M): nested pointer chain
    r'\*\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*\*\s*\(\s*u8\s*\*\*\s*\)\s*\(\s*(\w+)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)')
FLDM = re.compile(r'FLD(8|16|32|P)\(\s*([^,()]+(?:\([^()]*\))?[^,()]*?)\s*,\s*(0x[0-9A-Fa-f]+|\d+)(?:\s*\+\s*(?:[^()]|\([^()]*\))*?)?\s*\)')
FLDT = re.compile(r'FLD\(\s*([^,()]+?)\s*,\s*(0x[0-9A-Fa-f]+|\d+)(?:\s*\+\s*(?:[^(),]|\([^()]*\))*?)?\s*,\s*(\w+)\s*\)')
IDX = re.compile(r'\b([A-Za-z_]\w*)\s*\[\s*(0x[0-9A-Fa-f]{3,})\s*\]')
# word / halfword index through a cast: ((u32 *)base)[0x34 / 4], ((s16 *)base)[5]
SCALAR = r'(?:u8|s8|u16|s16|u32|s32|int|short|char|void)'
WIDX = re.compile(
    r'\(\s*\(\s*(?:const\s+)?(' + SCALAR + r')\s*(\*+)\s*\)\s*([A-Za-z_][\w\.\->]*(?:\[[^\]]*\])?|\([^()]*\))\s*\)'
    r'\s*\[\s*(0x[0-9A-Fa-f]+|\d+)\s*(?:/\s*(\d+))?\s*\]')
# pointer arithmetic without a dereference: (u8 *)base + 0xN
PADD = re.compile(r'\(\s*(?:const\s+)?(?:u8|char)\s*\*\s*\)\s*(&?[A-Za-z_][\w\.\->]*(?:\[[^\]]*\])?)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)')
IDX2 = re.compile(r'([A-Za-z_]\w*)\s*\[\s*(0x[0-9A-Fa-f]{2})\s*\]')
# plain variable indexed in bytes of a wider type: obj[0x34 / 4]  (the divisor says it is a byte offset)
DIVIDX = re.compile(r'\b([A-Za-z_][\w\.\->]*)\s*\[\s*(0x[0-9A-Fa-f]+|\d+)\s*/\s*([24])\s*\]')
# a dereferenced cast of a nested expression: *(T *)(<expr> + 0xN)
DEEP = re.compile(r'\*\s*\(\s*(?:const\s+)?(\w+)\s*\*+\s*\)\s*\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))+?)\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)')
# --loose only: byte index with a short hex literal (rec[0xA]) and plain `ptr + 0xNN` arithmetic
IDX3 = re.compile(r'\b([A-Za-z_]\w*)\s*\[\s*(0x[0-9A-Fa-f]{1,2})\s*\]')
PLAIN = re.compile(r'\b([a-z_]\w*)\s*\+\s*(0x[0-9A-Fa-f]{2,})\b')
LOOSE = False
SIZES = {'u8': 1, 's8': 1, 'char': 1, 'u16': 2, 's16': 2, 'short': 2, 'u32': 4, 's32': 4, 'int': 4, 'void': 1}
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
            if line.lstrip().startswith(('*', '/*', '//')):
                continue
            used = []

            def add(m, base, off, typ):
                if any(s < m.end() and m.start() < e for s, e in used):
                    return
                used.append((m.start(), m.end()))
                hits.append((n, func, base, off, typ, line.strip()))

            for m in CAST.finditer(line):
                add(m, m.group(2), int(m.group(3), 0), m.group(1))
            for m in CAST_DEREF.finditer(line):
                add(m, '*(%s+0x%X)' % (m.group(2), int(m.group(3), 0)), int(m.group(4), 0), m.group(1))
            for m in FLDM.finditer(line):
                add(m, m.group(2).strip(), int(m.group(3), 0), 'FLD' + m.group(1))
            for m in FLDT.finditer(line):
                add(m, m.group(1).strip(), int(m.group(2), 0), m.group(3))
            for m in WIDX.finditer(line):
                idx = int(m.group(4), 0)
                off = idx if m.group(5) else idx * (4 if len(m.group(2)) > 1 else SIZES[m.group(1)])
                add(m, m.group(3), off, m.group(1) + '*' * len(m.group(2)) + '[]')
            for m in PADD.finditer(line):
                add(m, m.group(1), int(m.group(2), 0), 'ptr+')
            for m in IDX.finditer(line):
                if m.group(1) in ('buf', 'list', 'pal'):
                    continue
                add(m, m.group(1), int(m.group(2), 0), 'u8[]')
            for m in DEEP.finditer(line):
                if '+' in m.group(2) or '*' in m.group(2):
                    add(m, m.group(2).strip(), int(m.group(3), 0), m.group(1) + '*')
            for m in DIVIDX.finditer(line):
                add(m, m.group(1), int(m.group(2), 0), 'idx/' + m.group(3))
            if LOOSE:
                for m in IDX3.finditer(line):
                    if int(m.group(2), 0) >= 4 and m.group(1) not in ('buf', 'list', 'pal'):
                        add(m, m.group(1), int(m.group(2), 0), 'u8[]?')
                for m in PLAIN.finditer(line):
                    add(m, m.group(1), int(m.group(2), 0), 'ptr+?')
            for m in IDX2.finditer(line):
                if int(m.group(2), 0) >= 0x10 and m.group(1) not in ('buf', 'list', 'pal'):
                    add(m, m.group(1), int(m.group(2), 0), 'u8[]')
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--md')
    ap.add_argument('--file', default='')
    ap.add_argument('--loose', action='store_true', help='also count rec[0xA] and ptr + 0xNN (may be real arrays / integers)')
    a = ap.parse_args()
    global LOOSE
    LOOSE = a.loose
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
