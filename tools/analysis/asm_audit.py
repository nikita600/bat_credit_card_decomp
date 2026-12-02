#!/usr/bin/env python3
"""Static behaviour audit: C -> original compiler -> asm, compared with the original asm by what has an effect.

Instruction order and register allocation differ between the two, so each function is reduced to a fingerprint:

    calls      which functions are called, and how often
    stores     width + target (global address, or offset from a pointer), and how often; stack accesses are left out
    loads      width + signedness + target (as a set: compilers share or repeat loads)
    constants  immediates of compares / logic / arithmetic and 32 bit constants (so a division by 3 and by 6 differ)
    ops        the signed / unsigned flavours that appear (slt / sltu, sra / srl, mult / multu, div / divu, ...)

Only the differences are printed. A difference is a place to READ, not a proven bug; no difference means that nothing
of the above differs, which does not prove the control flow. Nothing is executed.

Needs what tools/analysis/match_sdk.py needs (PSYQ_SDK, `make` for build/<module>.elf).
Usage: python tools/analysis/asm_audit.py [--only FUNC ...] [source substring ...]
Output: build/asm_audit.txt (all differences, most suspicious first) and a summary.
"""
import argparse
import collections
import concurrent.futures
import glob
import json
import os
import re
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import match_sdk as M
from modules import NAMES, Module

LOADS = {32: 'lb', 33: 'lh', 34: 'lwl', 35: 'lw', 36: 'lbu', 37: 'lhu', 38: 'lwr', 50: 'lwc2'}
STORES = {40: 'sb', 41: 'sh', 42: 'swl', 43: 'sw', 46: 'swr', 58: 'swc2'}
GP = 0x80069D58
SP, GPR = 29, 28
CATEGORIES = ('calls', 'stores', 'consts', 'ops', 'loads')
WEIGHT = {'calls': 100, 'stores': 40, 'consts': 20, 'ops': 8, 'loads': 4}


def words_of(code):
    return list(struct.unpack('<%dI' % (len(code) // 4), code[:len(code) // 4 * 4]))


def signed16(v):
    return v - 0x10000 if v & 0x8000 else v


def is_address(v):
    return 0x80010000 <= v < 0x80200000 or 0x1F800000 <= v < 0x1F801000


def fingerprint(words, reloc_at):
    """reloc_at: {instruction index: address the linker would put there, or None if unknown} (empty for the original)."""
    fp = {k: collections.Counter() for k in CATEGORIES}
    high = {}             # register -> upper address half it holds (after lui, possibly with an index added)
    full = {}             # register -> whole address of a global it holds (stores through it count as that global)
    mine = reloc_at is not None
    for i, w in enumerate(words):
        op, rs, rt, rd, sh, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
        imm, simm = w & 0xFFFF, signed16(w & 0xFFFF)
        rel = reloc_at.get(i) if mine else None
        has_rel = mine and i in reloc_at
        base_address = full.get(rs)
        if op == 0:
            if rd and not (fn == 33 and (rt == 0 or rs == 0)):
                full.pop(rd, None)
            elif rd:                                                       # move
                src = rs if rt == 0 else rt
                if src in full:
                    full[rd] = full[src]
                else:
                    full.pop(rd, None)
        elif 8 <= op <= 15 or 32 <= op < 40:
            full.pop(rt, None)
        elif op == 3:
            for r in list(full):
                if not 16 <= r <= 23 and r != 30:                          # a call keeps only the saved registers
                    del full[r]
        if op == 3 or (op == 2 and has_rel):                              # jal (and tail jumps to another function)
            target = rel if has_rel else 0x80000000 | (w & 0x3FFFFFF) << 2
            if op == 3 or not mine:
                fp['calls'][target] += 1
            continue
        if op in LOADS or op in STORES:
            kind = LOADS.get(op) or STORES[op]
            if rs == SP:
                where = None
            elif has_rel:
                where = ('G', rel)
            elif rs == GPR:
                where = ('G', GP + simm)
            elif rs in high and not mine:
                where = ('G', (high[rs] + simm) & 0xFFFFFFFF)
            elif isinstance(base_address, int):
                where = ('G', (base_address + simm) & 0xFFFFFFFF)
            else:
                where = ('+', simm)
            if where is not None:
                fp['stores' if op in STORES else 'loads'][(kind,) + where] += 1
            if op in LOADS:
                high.pop(rt, None)
            continue
        if op == 15:                                                       # lui
            high.pop(rt, None)
            value = imm << 16
            if has_rel:
                continue
            nxt = next((x for x in words[i + 1:i + 6] if x >> 26 in (9, 13) and (x >> 21) & 31 == rt), None)
            if not mine and (0x8001 <= imm < 0x8020 or imm == 0x1F80):
                high[rt] = value
            elif nxt is None:
                fp['consts'][value] += 1
            continue
        if op in (9, 13, 12, 14, 10, 11, 8):
            prev = [x for x in words[max(0, i - 5):i] if x >> 26 == 15 and (x >> 16) & 31 == rs]
            if has_rel:                                                    # address of a global / function
                fp['consts'][('G', rel)] += 1
                if op == 9 and isinstance(rel, int):
                    full[rt] = rel
            elif not mine and op == 9 and rs in high:
                full[rt] = (high[rs] + simm) & 0xFFFFFFFF
                fp['consts'][('G', full[rt])] += 1
            elif op in (9, 13) and prev:                                   # a 32 bit constant
                fp['consts'][((prev[-1] & 0xFFFF) << 16) + (simm if op == 9 else imm) & 0xFFFFFFFF] += 1
            elif op == 9 and rs == GPR:
                fp['consts'][('G', GP + simm)] += 1
            elif rs == SP or rt == SP:
                pass                                                       # frame addresses and the frame itself
            elif op in (12, 13, 14, 10, 11):
                fp['consts'][imm if op in (12, 13, 14) else simm] += 1
            elif rs == 0:
                fp['consts'][simm] += 1
            elif abs(simm) > 1:                                            # loop steps of 1 differ freely
                fp['consts'][abs(simm)] += 1                               # x - 5 and x == 5 compile either way
            if op in (10, 11):
                fp['ops']['slt' if op == 10 else 'sltu'] += 1
            high.pop(rt, None)
            continue
        if op == 0:
            if fn in (0, 2, 3) and w != 0 and sh:
                if sh != 16 and sh != 24:                                  # sign / zero extension pairs
                    fp['consts'][('shift', sh)] += 1
                if fn != 0:
                    fp['ops']['sra' if fn == 3 else 'srl'] += 1
            elif fn in (6, 7):
                fp['ops']['sra' if fn == 7 else 'srl'] += 1
            elif fn in (24, 25, 26, 27, 42, 43):
                fp['ops'][{24: 'mult', 25: 'multu', 26: 'div', 27: 'divu', 42: 'slt', 43: 'sltu'}[fn]] += 1
            elif fn == 33 and rd:                                          # addu: an index added to an address half
                if rs in high and not mine:
                    high[rd] = high[rs]
                elif rt in high and not mine:
                    high[rd] = high[rt]
                else:
                    high.pop(rd, None)
                continue
            if rd:
                high.pop(rd, None)
    return fp


class Names:
    def __init__(self, modules):
        self.addr, self.name = {}, {}
        self.other = {}                  # names of the modules that are not loaded: calls from one module into another
        for module in modules:
            for n, (a, _) in M.slots(module).items():
                self.add(n, a)
            for path in module.symbol_files:
                for line in open(path, encoding='utf8'):
                    m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;', line)
                    if m:
                        self.add(m[1], int(m[2], 16))

        for path in sorted(glob.glob('config/symbols/symbol_addrs*.txt')):
            for line in open(path, encoding='utf8'):
                m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;', line)
                if m:
                    self.other.setdefault(m[1], int(m[2], 16))
                    self.name.setdefault(int(m[2], 16), m[1])

    def add(self, n, a):
        self.addr.setdefault(n, a)
        if a not in self.name or self.name[a].startswith(('func_', 'D_', '.')):
            self.name[a] = n

    def resolve(self, text, funcs):
        """Address of a relocation target "name+n" of the compiled object."""
        m = re.match(r'(.*?)([+-]\d+)?$', text)
        base, add = m[1], int(m[2] or 0)
        if base == '.text':                                     # a function of the same file, by its offset
            base, add = next((n for n, (_, _, start) in funcs.items() if start == add), None), 0
            if base is None:
                return None
        if base in self.addr:
            return self.addr[base] + add
        if base in self.other:
            return self.other[base] + add
        m = re.search(r'_([0-9A-F]{8})$', base)
        return int(m[1], 16) + add if m else '?' + text

    def show(self, v):
        if isinstance(v, int):
            return self.name.get(v, '0x%08X' % v if v > 0xFFFF else '%d (0x%X)' % (v, v & 0xFFFFFFFF))
        return str(v)

    def item(self, cat, key):
        if cat == 'calls':
            return self.show(key)
        if cat in ('stores', 'loads'):
            kind, space, where = key
            return '%s %s' % (kind, self.show(where) if space == 'G' else '+0x%X' % where)
        if cat == 'consts':
            if isinstance(key, tuple):
                return 'shift %d' % key[1] if key[0] == 'shift' else '&%s' % self.show(key[1])
            return '%d (0x%X)' % (key, key & 0xFFFFFFFF)
        return key


def differences(mine, orig, names):
    """{category: (only in the C, only in the original)} as printable lists."""
    out = {}
    for cat in CATEGORIES:
        a, b = mine[cat], orig[cat]
        if cat in ('calls', 'stores'):                          # counts matter: an extra store is a finding
            extra, missing = a - b, b - a
        else:
            extra = collections.Counter({k: 1 for k in a if k not in b})
            missing = collections.Counter({k: 1 for k in b if k not in a})
        if cat == 'ops':                                        # only a flavour that one side never uses
            extra = collections.Counter({k: 1 for k in a if not b[k]})
            missing = collections.Counter({k: 1 for k in b if not a[k]})
        if extra or missing:
            fmt = lambda c: sorted(names.item(cat, k) + (' x%d' % n if n > 1 else '') for k, n in c.items())
            out[cat] = (fmt(extra), fmt(missing))
    return out


def score(diff):
    s = 0
    for cat, (extra, missing) in diff.items():
        n = len(extra) + len(missing)
        s += WEIGHT[cat] * min(n, 3)
    # a small difference in an otherwise equal function is the most telling
    total = sum(len(e) + len(m) for e, m in diff.values())
    return s * 1000 // (total + 3)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--only', nargs='+', help='print the report of these functions')
    parser.add_argument('filters', nargs='*', help='only source files whose path contains one of these')
    args = parser.parse_args()
    if not M.SDK:
        sys.exit('set PSYQ_SDK to the folder of the PsyQ 4.0 SDK')
    os.makedirs(M.WORK, exist_ok=True)
    modules = {name: Module(name) for name in NAMES}
    sources = []
    for name, module in modules.items():
        for path in module.sources():
            path = path.replace(os.sep, '/')
            if not args.filters or any(f in path for f in args.filters):
                sources.append((name, path))
    used = {n for n, _ in sources}
    orig = {n: M.originals(modules[n]) for n in used}
    names = {n: Names([modules[n]] + ([modules['main']] if n != 'main' else [])) for n in used}

    def one(job):
        index, (name, source) = job
        for attempt in range(5):                               # a scanner may hold a fresh file for a moment (Windows)
            try:
                ok, errors = M.preprocess(index, source)
                break
            except PermissionError:
                if attempt == 4:
                    raise
                time.sleep(1)
        funcs, errors = M.build(index, '-O2', '0') if ok else (None, errors)
        return name, source, funcs, errors
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        built = list(pool.map(one, enumerate(sources)))

    report, stats, failed = [], collections.Counter(), []
    for name, source, funcs, errors in built:
        if funcs is None:
            failed.append(source)
            continue
        N = names[name]
        for func, (code, relocs, start) in funcs.items():
            if func not in orig[name]:
                continue
            theirs = words_of(orig[name][func])
            mine = words_of(code)
            while len(mine) > len(theirs) and mine[-1] == 0:
                mine.pop()
            reloc_at = {}
            for off, ty, text in relocs:
                i = (off - start) // 4
                if i < len(mine) and mine[i] >> 26 != 15:             # the low half carries the whole address
                    if text == '.text' and mine[i] >> 26 in (2, 3):     # a jal inside the file: the offset is in the word
                        text = '.text+%d' % ((mine[i] & 0x3FFFFFF) << 2)
                    reloc_at[i] = N.resolve(text, funcs)
            fm = fingerprint(mine, _Reloc(reloc_at, {(off - start) // 4 for off, _, _ in relocs}))
            diff = differences(fm, fingerprint(theirs, None), N)
            stats['functions'] += 1
            same_code = M.compare(code, relocs, start, orig[name][func])[0] == 'match'
            if not diff:
                stats['same instructions' if same_code else 'same fingerprint'] += 1
                continue
            stats['differ'] += 1
            if same_code:
                stats['  of them: same instructions, other address'] += 1
            for cat in diff:
                stats['  with ' + cat] += 1
            report.append((score(diff), len(theirs), name, source, func, diff, same_code))

    report.sort(key=lambda r: (-r[0], r[1]))
    lines = []
    for s, size, name, source, func, diff, same in report:
        lines.append('%s  [%s %s, %d instructions, score %d%s]' % (func, name, source, size, s, ', SAME INSTRUCTIONS' if same else ''))
        for cat in CATEGORIES:
            if cat in diff:
                extra, missing = diff[cat]
                if extra:
                    lines.append('    %-6s only C:        %s' % (cat, ', '.join(extra[:12])))
                if missing:
                    lines.append('    %-6s only original: %s' % (cat, ', '.join(missing[:12])))
    if args.only:
        keep = False
        for l in lines:
            if not l.startswith(' '):
                keep = l.split()[0] in args.only
            if keep:
                print(l)
        return
    if not args.filters:
        with open('build/asm_audit.txt', 'w', encoding='utf8') as f:
            f.write('\n'.join(lines) + '\n')
    else:
        print('\n'.join(lines))
    for k, v in stats.items():
        print('%-48s %5d' % (k, v))
    print('not compiled:', ', '.join(failed))


class _Reloc(dict):
    """Relocation addresses by instruction index; `in` is true for every relocated instruction, the lui halves too."""

    def __init__(self, addresses, all_sites):
        super().__init__(addresses)
        self.sites = all_sites

    def __contains__(self, i):
        return i in self.sites

    def get(self, i, default=None):
        return super().get(i, default)


if __name__ == '__main__':
    main()
