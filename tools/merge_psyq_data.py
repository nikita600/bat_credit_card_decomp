#!/usr/bin/env python3
"""Append SDK data symbols found by tools/psyq_objs.py (build/psyq_data_syms.txt) to config/symbols/symbol_addrs.txt.

Skips names or addresses that config/symbols/symbol_addrs.txt already has, and anything below the SDK data area."""
import re
DATA_LO = 0x800619F4
names, addrs = set(), set()
for l in open('config/symbols/symbol_addrs.txt', encoding='utf8'):
    m = re.match(r'(\w+)\s*=\s*(0x[0-9A-Fa-f]+)', l)
    if m: names.add(m[1]); addrs.add(int(m[2], 16))
add = []
lines = [(l, False) for l in open('build/psyq_data_syms.txt')] + [(l, True) for l in open('build/psyq_local_syms.txt')]
for l, local in lines:
    m = re.match(r'([A-Za-z_]\w*) = (0x[0-9A-F]+);', l)
    if not m: continue   # e.g. names with dots from static data
    n, a = m[1], int(m[2], 16)
    if (a < DATA_LO and 'type:func' not in l) or n in names or a in addrs: continue
    add.append(l.rstrip()); names.add(n); addrs.add(a)
with open('config/symbols/symbol_addrs.txt', 'a', encoding='utf8') as f:
    f.write('\n// SDK data (PsyQ), from tools/merge_psyq_data.py\n' + '\n'.join(add) + '\n')
print(len(add), 'symbols added')
