#!/usr/bin/env python3
"""Convert Ghidra function-table CSV exports into splat symbol_addrs.txt entries.

Only functions inside the main EXE image are imported (overlays are handled separately).
Earlier CSVs fill gaps left by the primary one; disagreements are listed in the report.

Usage: python tools/import_ghidra_funcs.py PRIMARY.csv [FALLBACK.csv ...] > out.txt
"""
import csv
import re
import sys

EXE_LO, EXE_HI = 0x80020000, 0x8006A800
PLAIN = re.compile(r'^(thunk_)?FUN_[0-9a-fA-F]+$')
ADDR_SUFFIX = re.compile(r'_{1,2}(OVERLAY\w*?_{1,2})?8[0-9a-f]{7}$')


def clean(name):
    name = ADDR_SUFFIX.sub('', name)
    name = re.sub(r'_FUN_OVERLAY\w*$', '', name)
    return name.rstrip('_')


def load(path):
    out = {}
    with open(path, encoding='utf-8') as f:
        for r in csv.DictReader(f):
            loc = r['Location']
            if '::' in loc or not re.fullmatch(r'8[0-9a-fA-F]{7}', loc):
                continue
            addr = int(loc, 16)
            if EXE_LO <= addr < EXE_HI and not PLAIN.match(r['Name']):
                out[addr] = (clean(r['Name']), int(r['Function Size']))
    return out


def main():
    tables = [load(p) for p in sys.argv[1:]]
    merged, used, report = {}, set(), []
    for t in tables:
        for addr, (name, size) in sorted(t.items()):
            if addr in merged:
                if merged[addr][0] != name:
                    report.append(f'# conflict {addr:08X}: kept {merged[addr][0]!r}, ignored {name!r}')
                continue
            base, n = name, 2
            while name in used:
                name = f'{base}_{n}'
                n += 1
            used.add(name)
            merged[addr] = (name, size)
    print('// Imported from Ghidra exports by tools/import_ghidra_funcs.py (EXE only).')
    for addr, (name, size) in sorted(merged.items()):
        print(f'{name} = 0x{addr:08X}; // type:func size:0x{size:X}')
    print(f'imported {len(merged)} symbols', file=sys.stderr)
    print('\n'.join(report), file=sys.stderr)


if __name__ == '__main__':
    main()
