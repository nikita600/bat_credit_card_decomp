#!/usr/bin/env python3
"""Check config/layout/source_layout_map.tsv and show how the code moves into the hypothetical original source files.

  python tools/layout_map.py                 validate + summary per hypothetical file
  python tools/layout_map.py --moves         for every current C file: into which hypothetical files it splits
  python tools/layout_map.py --asm           same for the current splat asm segments (config/*.yaml names)
  python tools/layout_map.py --uncovered     functions that no row covers
  python tools/layout_map.py --tsv OUT       write the per-function map (module, addr, name, current C file, asm segment, file, conf)

Needs the local splat output (asm/<module>/*.s, not in git), like tools/port_status.py.
"""
import argparse, collections, os, sys
sys.path.insert(0, os.path.dirname(__file__))
import port_status as ps


def load_map(path='config/layout/source_layout_map.tsv'):
    rows = []
    for n, l in enumerate(open(path, encoding='utf8'), 1):
        if l.startswith('#') or not l.strip():
            continue
        p = l.rstrip('\n').split('\t')
        if len(p) < 5:
            raise SystemExit('%s:%d: need at least 5 columns' % (path, n))
        rows.append(dict(mod=p[0], lo=int(p[1], 16), hi=int(p[2], 16), file=p[3], conf=p[4],
                         note=p[5] if len(p) > 5 else '', c_path=p[6] if len(p) > 6 and p[6] else p[3], line=n))
    return rows


def validate(rows):
    bad = 0
    last = {}
    for r in rows:
        if r['hi'] <= r['lo'] or r['conf'] not in 'ALG' or len(r['conf']) != 1:
            print('row %d: bad range or confidence' % r['line']); bad += 1
        if r['mod'] in last and r['lo'] < last[r['mod']]['hi']:
            print('row %d: overlaps or is out of order (row %d)' % (r['line'], last[r['mod']]['line'])); bad += 1
        last[r['mod']] = r
    return bad


def find_row(rows, mod, addr):
    for r in rows:
        if r['mod'] == mod and r['lo'] <= addr < r['hi']:
            return r
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--moves', action='store_true')
    ap.add_argument('--asm', action='store_true')
    ap.add_argument('--uncovered', action='store_true')
    ap.add_argument('--tsv')
    a = ap.parse_args()
    rows = load_map()
    bad = validate(rows)
    funcs = ps.load_functions()
    cmap = ps.ported_map()
    per = collections.OrderedDict()
    unc = []
    recs = []
    for (m, n), f in sorted(funcs.items(), key=lambda kv: (kv[0][0], kv[1]['addr'])):
        if not f['addr']:
            continue
        r = find_row(rows, m, f['addr'])
        cur = cmap.get(n, '(asm)')
        recs.append((m, f['addr'], n, cur, f['file'], r))
        if r is None:
            unc.append((m, f['addr'], n, f['file'], f['size']))
            continue
        k = (m, r['c_path'])
        e = per.setdefault(k, dict(n=0, size=0, conf=collections.Counter(), cur=collections.Counter(), lo=r['lo'], hi=r['hi']))
        e['n'] += 1; e['size'] += f['size']; e['conf'][r['conf']] += 1; e['cur'][cur] += 1
        e['lo'] = min(e['lo'], r['lo']); e['hi'] = max(e['hi'], r['hi'])
    if a.uncovered:
        for m, ad, n, seg, sz in unc:
            if seg.startswith('psyq') or ad >= 0x8005030C and m == 'main' and ad < 0x80050AF4 and False:
                continue
            print('%s %08x %-30s %-18s %#x' % (m, ad, n, seg, sz))
        return
    if a.tsv:
        with open(a.tsv, 'w', encoding='utf8') as o:
            o.write('module\taddress\tname\tcurrent_c_file\tasm_segment\tproposed_file\tconf\n')
            for m, ad, n, cur, seg, r in recs:
                o.write('%s\t0x%08X\t%s\t%s\t%s\t%s\t%s\n' % (m, ad, n, cur, seg, r['c_path'] if r else '', r['conf'] if r else ''))
        print('wrote', a.tsv); return
    if a.moves or a.asm:
        by = collections.defaultdict(collections.Counter)
        for m, ad, n, cur, seg, r in recs:
            key = seg if a.asm else cur
            by[(m, key)][r['c_path'] if r else '(no row)'] += 1
        for (m, key), c in sorted(by.items()):
            if sum(c.values()) < 2 and not a.asm:
                continue
            print('%-5s %-26s -> %s' % (m, key, ', '.join('%s x%d' % kv for kv in c.most_common())))
        return
    print('%-5s %-26s %-17s %5s %8s  %s' % ('mod', 'file', 'range', 'funcs', 'bytes', 'conf / current C files'))
    for (m, f), e in per.items():
        cur = ', '.join('%s x%d' % kv for kv in e['cur'].most_common(4))
        print('%-5s %-26s %08x-%08x %5d %8d  %s / %s' % (m, f, e['lo'], e['hi'], e['n'], e['size'],
              ''.join(sorted(e['conf'])), cur))
    print('\n%d rows, %d problems, %d functions without a row (see --uncovered)' % (len(rows), bad, len(unc)))


if __name__ == '__main__':
    main()
