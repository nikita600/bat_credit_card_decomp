#!/usr/bin/env python3
"""Convert Ghidra function-table CSV exports into splat config/symbols/symbol_addrs.txt entries.

By default only functions of the main EXE image are imported. With --module NAME only
functions whose Location is "NAME::<addr>" are imported (an overlay).
Later CSVs fill gaps left by earlier ones; disagreements are listed on stderr.

Usage:
  python tools/import_ghidra_funcs.py PRIMARY.csv [FALLBACK.csv ...] > exe_symbols.txt
  python tools/import_ghidra_funcs.py --module OVERLAY2 PRIMARY.csv [FALLBACK.csv ...]
"""
import argparse
import csv
import re
import sys

EXE_LO, EXE_HI = 0x80020000, 0x8006A800
PLAIN = re.compile(r'^(thunk_)?FUN_(OVERLAY\w*?_{1,2})?[0-9a-fA-F]{8}$')
ADDR_SUFFIX = re.compile(r'_{1,2}(OVERLAY\w*?_{1,2})?8[0-9a-f]{7}$')


def clean(name):
    name = ADDR_SUFFIX.sub('', name)
    name = re.sub(r'_FUN$', '', name)
    return name.rstrip('_')


def load(path, module):
    out = {}
    with open(path, encoding='utf-8') as f:
        for r in csv.DictReader(f):
            loc = r['Location']
            if module:
                m = re.fullmatch(rf'{re.escape(module)}::([0-9a-fA-F]{{8}})', loc)
                if not m:
                    continue
                addr = int(m.group(1), 16)
            else:
                if '::' in loc or not re.fullmatch(r'8[0-9a-fA-F]{7}', loc):
                    continue
                addr = int(loc, 16)
                if not EXE_LO <= addr < EXE_HI:
                    continue
            if not PLAIN.match(r['Name']):
                out[addr] = (clean(r['Name']), int(r['Function Size']))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', help='overlay name as in the CSV, e.g. OVERLAY2')
    ap.add_argument('--avoid', action='append', default=[],
                    help='existing symbol_addrs file whose names must not be reused (they share one link namespace)')
    ap.add_argument('--suffix', default='', help='suffix added to a name that collides with an --avoid name')
    ap.add_argument('csv', nargs='+')
    args = ap.parse_args()
    tables = [load(p, args.module) for p in args.csv]
    merged, used, report = {}, set(), []
    taken = set()
    for path in args.avoid:
        with open(path, encoding='utf-8') as f:
            taken.update(re.findall(r'^([A-Za-z_]\w*)\s*=', f.read(), re.M))
    for t in tables:
        for addr, (name, size) in sorted(t.items()):
            if addr in merged:
                if merged[addr][0] != name:
                    report.append(f'# conflict {addr:08X}: kept {merged[addr][0]!r}, ignored {name!r}')
                continue
            if name in taken and args.suffix:
                name = name + args.suffix
            base, n = name, 2
            while name in used or name in taken:
                name = f'{base}_{n}'
                n += 1
            used.add(name)
            merged[addr] = (name, size)
    print(f'// Imported from Ghidra exports by tools/import_ghidra_funcs.py ({args.module or "EXE"}).')
    for addr, (name, size) in sorted(merged.items()):
        print(f'{name} = 0x{addr:08X}; // type:func size:0x{size:X}')
    print(f'imported {len(merged)} symbols', file=sys.stderr)
    print('\n'.join(report), file=sys.stderr)


if __name__ == '__main__':
    main()
