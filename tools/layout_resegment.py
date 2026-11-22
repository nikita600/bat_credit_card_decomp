#!/usr/bin/env python3
"""Phase 4 of docs/source_layout_plan.md: cut the splat code segments of config/*.yaml along config/layout/source_layout_map.tsv,
so that the asm files (asm/<module>/<name>.s) are the same hypothetical source files as the C files in src/reimpl.

  python tools/layout_resegment.py              dry run: print the new subsegment lists
  python tools/layout_resegment.py --apply      rewrite config/<module>.yaml (CRLF kept); then delete asm/<module>, re-run splat
                                                from Windows (tools/split_all.sh) and `make check`

Rules
  * only segments of type `code` whose subsegments are all `asm` are touched; contiguous ones (segment end = start of the next
    segment, same file offset delta) are merged into one segment, then cut at every map row boundary;
  * asm name = <dir>_<file> without `?` (main: core_map, mocap_mocap; overlay N: ovlN_hud); a part of the code that no row
    covers becomes text_<ADDR>;
  * the first subsegment of the main segment `psyq_libs` (text_8005030C = game code in front of the SDK) is renamed to its row;
  * segments with rodata / data subsegments (rodata_a, data_b, data_c, *_head, *_tail) stay as they are.
"""
import argparse, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import layout_map as lm

MODS = ['main', 'ovl1', 'ovl2', 'ovl3', 'ovl4', 'ovl5', 'ovl6']


def asm_name(mod, row):
    d, _, f = row['file'].partition('/')
    f = f.rstrip('?')
    if f.endswith('.c'):
        f = f[:-2]
    d = 'ovl' + d[len('overlay'):] if d.startswith('overlay') else d
    return '%s_%s' % (d, f)


def parse(text):
    """-> (head, blocks, tail); each block = dict(text, name, type, start, vram, subs)."""
    m = re.search(r'^segments:[ \t]*\r?\n', text, re.M)
    head, body = text[:m.end()], text[m.end():]
    parts = re.split(r'(?m)^(?=  - name: )', body)
    pre = parts[0]
    blocks = []
    for p in parts[1:]:
        g = lambda k: re.search(r'^    %s:\s*(\S+)' % k, p, re.M)
        subs = re.findall(r'^      - \[(0x[0-9A-Fa-f]+), (\w+), (\w+)\]', p, re.M)
        blocks.append(dict(text=p, name=re.match(r'  - name: (\S+)', p)[1], type=g('type')[1] if g('type') else None,
                           start=int(g('start')[1], 16) if g('start') else None,
                           vram=int(g('vram')[1], 16) if g('vram') else None, subs=subs))
    return head + pre, blocks


def split_rodata(mod, block, eol):
    """Cut the rodata subsegment of a block (`<mod>_head`, `rodata_game`) into one piece per hypothetical file that owns
    private labels of it (tools/analysis/layout_data.py: the pool of a file is contiguous and follows the code order)."""
    import layout_data as ld
    text = block['text']
    for off, kind, name in block['subs']:
        if kind != 'rodata' or name not in (mod + '_head', 'rodata_game'):
            continue
        path = 'asm/%s/data/%s.rodata.s' % (mod, name)
        if not os.path.exists(path):
            continue
        cuts, outl, n = ld.cuts_of(mod, path)
        if len(cuts) < 2:
            continue
        sub_off = int(off, 16)
        sub_vram = block['vram'] + (sub_off - block['start'])
        lines = []
        for k, (addr, stem) in enumerate(cuts):
            o = sub_off if k == 0 else sub_off + (addr - sub_vram)       # labels before the first private one join the first file
            lines.append('      - [0x%X, rodata, %s_rodata]' % (o, stem))
        old = re.search(r'^      - \[%s, rodata, %s\][^\r\n]*' % (re.escape(off), name), text, re.M)
        text = text[:old.start()] + eol.join(lines) + text[old.end():]
        print('  %s: rodata cut into %d pieces (%d outlier labels stay where they are)' % (name, len(cuts), len(outl)))
    return text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('modules', nargs='*', default=MODS)
    a = ap.parse_args()
    rows = lm.load_map()
    bad = 0
    for mod in a.modules:
        path = 'config/%s.yaml' % mod
        text = open(path, encoding='utf8', newline='').read()
        eol = '\r\n' if '\r\n' in text else '\n'
        head, blocks = parse(text)
        mrows = [r for r in rows if r['mod'] == mod]
        # a block is cuttable when it is code made of asm subsegments only
        cut = [b['type'] == 'code' and b['subs'] and all(s[1] == 'asm' for s in b['subs']) and b['vram'] is not None
               and not b['name'].startswith('psyq') for b in blocks]
        ends = [blocks[i + 1]['vram'] if i + 1 < len(blocks) else None for i in range(len(blocks))]
        out = []
        used = {s[2] for b in blocks for s in b['subs'] if s[1] != 'asm'}
        i = 0
        print('== %s' % mod)
        while i < len(blocks):
            b = blocks[i]
            if any(s[1] == 'rodata' for s in b['subs']):
                b = dict(b, text=split_rodata(mod, b, eol))
            if not cut[i] or ends[i] is None:
                if mod == 'main' and b['name'] == 'psyq_libs':     # game code in front of the SDK: rename the first piece
                    first = b['subs'][0]
                    r = next((r for r in mrows if r['lo'] == b['vram']), None)
                    if r:
                        nm = asm_name(mod, r)
                        b = dict(b, text=b['text'].replace(', asm, %s]' % first[2], ', asm, %s]' % nm, 1))
                        print('  psyq_libs: %s -> %s' % (first[2], nm))
                out.append(b['text'])
                i += 1
                continue
            j = i
            delta = b['start'] - b['vram']
            while j + 1 < len(blocks) and cut[j + 1] and ends[j] == blocks[j + 1]['vram'] and blocks[j + 1]['start'] - blocks[j + 1]['vram'] == delta \
                    and ends[j + 1] is not None:
                j += 1
            lo, hi = b['vram'], ends[j]
            pieces = []
            pos = lo
            for r in sorted((r for r in mrows if r['hi'] > lo and r['lo'] < hi), key=lambda r: r['lo']):
                s, e = max(r['lo'], lo), min(r['hi'], hi)
                if s > pos:
                    pieces.append(('text_%08X' % pos, pos, s, None))
                pieces.append((asm_name(mod, r), s, e, r))
                pos = e
            if pos < hi:
                pieces.append(('text_%08X' % pos, pos, hi, None))
            merged = []
            for p in pieces:                                   # two map rows of one file (e.g. A and G part) = one piece
                if merged and merged[-1][0] == p[0] and merged[-1][2] == p[1] and p[3] is not None:
                    merged[-1] = (p[0], merged[-1][1], p[2], merged[-1][3])
                else:
                    merged.append(p)
            pieces = merged
            names = [p[0] for p in pieces]
            for n in names:
                if names.count(n) > 1 or n in used:
                    print('  NAME CLASH %s' % n); bad += 1
            used |= set(names)
            print('  segment %s..%s (old: %s)' % (hex(lo), hex(hi), ', '.join(blocks[k]['name'] for k in range(i, j + 1))))
            for n, s, e, r in pieces:
                print('    %-26s %08X-%08X%s' % (n, s, e, '' if r else '   (no map row)'))
            lines = ['  - name: %s' % b['name'], '    type: code', '    start: 0x%X' % b['start'], '    vram: 0x%X' % b['vram'], '    subsegments:']
            for n, s, e, r in pieces:
                lines.append('      - [0x%X, asm, %s]%s' % (s + delta, n, '  # %s (%s)' % (r['file'], r['conf']) if r else ''))
            out.append(eol.join(lines) + eol + eol)
            i = j + 1
        new = head + ''.join(out)
        new = re.sub(r'(\r?\n){3,}', eol * 2, new)
        if a.apply:
            open(path, 'w', encoding='utf8', newline='').write(new.rstrip('\r\n') + eol)
            print('  written', path)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
