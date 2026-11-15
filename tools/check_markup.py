#!/usr/bin/env python3
"""Read-only audit of the function/data markup in asm/<module>/*.s (nothing is written, build/ is not touched).

Looks for the class of mistakes that made `__builtin_vec_delete` start 4 bytes late: a symbol boundary that is not the
real function boundary, and data that the splitter shows as code. Checks (per function of the module):

  FALLTHROUGH   the function does not end with `jr/j/b/break` + delay slot, so it runs into the next symbol
  CALL_MIDDLE   a `jal`/`j` (from any module) targets an address inside the module's text that is not a function start
  BRANCH_OUT    a branch leaves [start, end) of its function
  DATA_AS_CODE  a run of words that cannot be real code (invalid opcodes, loads/stores based on $zero)
  MERGED        code after `jr/j/b` + delay slot that nothing in the function jumps to (a missing function start)
  TINY          function of 4..8 bytes (usually a fragment or a data word)

Usage: python tools/check_markup.py [--module main] [--check NAME,...] [--all-calls] [--list-ok]
`--module` is the module whose symbols are audited (default main); calls from every other module into its address range
are included in CALL_MIDDLE.
"""
import argparse, collections, glob, os, re

LINE = re.compile(r'\s*/\*\s*([0-9A-F]+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s*\*/\s+(\S.*)$')
NONMATCH = re.compile(r'^nonmatching (\w+), (0x[0-9A-Fa-f]+)')


def le(h):
    return int.from_bytes(bytes.fromhex(h), 'little')


def load_module(mod):
    """-> list of functions: dict(name, file, start, end, words[(addr, word, text)])."""
    funcs = []
    for f in sorted(glob.glob('asm/%s/*.s' % mod)):
        cur = None
        for line in open(f, encoding='utf8'):
            line = line.rstrip('\n')
            if line.startswith('glabel '):
                cur = dict(name=line.split()[1], file=os.path.basename(f)[:-2], words=[], labels=set())
            elif line.startswith('endlabel '):
                if cur and cur['words']:
                    cur['start'] = cur['words'][0][0]
                    cur['end'] = cur['words'][-1][0] + 4
                    funcs.append(cur)
                cur = None
            elif cur is not None:
                lm = re.match(r'\s*\.L([0-9A-Fa-f]{8}):', line)
                if lm:
                    cur['labels'].add(int(lm[1], 16))
                    continue
                m = LINE.match(line)
                if m:
                    cur['words'].append((int(m[2], 16), le(m[3]), m[4].strip()))
    return funcs


def op(w): return w >> 26
def rs(w): return (w >> 21) & 31
def rt(w): return (w >> 16) & 31
def funct(w): return w & 63
def simm(w): return w - 0x10000 if w & 0x8000 else w


def is_terminator(w):
    o = op(w)
    if o == 0 and funct(w) in (8, 0xD):                 # jr, break
        return True
    if o == 2:                                          # j
        return True
    if o == 4 and rs(w) == 0 and rt(w) == 0:            # b (beq $0,$0)
        return True
    if o == 1 and rt(w) == 1 and rs(w) == 0:            # bgez $0 = unconditional
        return True
    return False


def branch_target(pc, w):
    o = op(w)
    if o in (4, 5, 6, 7) or (o == 1 and rt(w) in (0, 1, 0x10, 0x11)):
        return pc + 4 + (simm(w & 0xFFFF) << 2)
    return None


def jump_target(pc, w):
    if op(w) in (2, 3):
        return ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
    return None


VALID_SPECIAL = {0, 2, 3, 4, 6, 7, 8, 9, 0xC, 0xD, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B,
                 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x2A, 0x2B}


def suspicious(w):
    """True when the word is unlikely to be MIPS-I code compiled by GCC."""
    o = op(w)
    if w == 0:
        return False
    if o == 0:
        return funct(w) not in VALID_SPECIAL
    if o in (0x11, 0x13) or 0x14 <= o <= 0x1F or o in (0x27, 0x2C, 0x2D, 0x2F, 0x30, 0x31, 0x33, 0x34, 0x35, 0x37, 0x38, 0x39, 0x3B, 0x3C, 0x3D, 0x3F):
        return True
    if o in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E) and rs(w) == 0:
        return True                                    # load/store with $zero base: a small absolute address, i.e. data
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', default='main')
    ap.add_argument('--check', default='')
    ap.add_argument('--all-calls', action='store_true', help='report every CALL_MIDDLE, also into psyq_* functions')
    ap.add_argument('--list-ok', action='store_true')
    a = ap.parse_args()
    want = set(a.check.split(',')) if a.check else None

    funcs = load_module(a.module)
    if not funcs:
        raise SystemExit('no asm/%s' % a.module)
    lo, hi = min(f['start'] for f in funcs), max(f['end'] for f in funcs)
    starts = {f['start']: f for f in funcs}
    order = sorted(funcs, key=lambda f: f['start'])

    def owner(addr):
        import bisect
        i = bisect.bisect_right([f['start'] for f in order], addr) - 1
        return order[i] if i >= 0 and addr < order[i]['end'] else None

    findings = collections.defaultdict(list)

    for f in order:
        w = f['words']
        n = len(w)
        size = f['end'] - f['start']
        # FALLTHROUGH
        if n < 2 or not (is_terminator(w[-2][1]) or w[-1][1] >> 26 == 0 and funct(w[-1][1]) == 0xD):
            tail = ' / '.join(t for _, _, t in w[-2:])
            findings['FALLTHROUGH'].append('%08X %-30s %4d B  ends with: %s' % (f['start'], f['name'], size, tail))
        # TINY
        if size <= 8:
            findings['TINY'].append('%08X %-30s %d B  %s' % (f['start'], f['name'], size, ' / '.join(t for _, _, t in w)))
        # BRANCH_OUT / local jumps
        for addr, word, text in w:
            t = branch_target(addr, word)
            if t is not None and not (f['start'] <= t < f['end']):
                findings['BRANCH_OUT'].append('%08X %-30s at %08X: %s -> %08X' % (f['start'], f['name'], addr, text, t))
        # MERGED: after an unconditional jump and its delay slot the next word must be a jump target
        switch = any(op(x[1]) == 0 and funct(x[1]) == 8 and rs(x[1]) != 31 for x in w)      # jump table: case targets are not labelled
        for i in range(0 if not switch else n, n - 3):
            if is_terminator(w[i][1]) and not (op(w[i][1]) == 0 and funct(w[i][1]) == 0xD):
                nxt = w[i + 2]
                if nxt[0] not in f['labels'] and nxt[1] != 0 and not suspicious(nxt[1]):
                    findings['MERGED'].append('%08X %-30s +0x%X: code at %08X after `%s` is not a jump target: %s' % (
                        f['start'], f['name'], nxt[0] - f['start'], nxt[0], w[i][2], nxt[2]))
        # DATA_AS_CODE: runs of suspicious words
        run = []
        runs = []
        for item in w:
            if suspicious(item[1]):
                run.append(item)
            else:
                if len(run) >= 3: runs.append(run)
                run = []
        if len(run) >= 3: runs.append(run)
        if runs:
            tot = sum(len(r) for r in runs)
            findings['DATA_AS_CODE'].append('%08X %-30s %d of %d words in %d run(s), first at %08X: %s' % (
                f['start'], f['name'], tot, n, len(runs), runs[0][0][0], runs[0][0][2]))

    # CALL_MIDDLE: from every module
    mods = sorted(d for d in os.listdir('asm') if os.path.isdir('asm/' + d) and d != 'data')
    for m in mods:
        if m != a.module and a.module != 'main':
            continue                                    # overlays share addresses, only main is called from everywhere
        src = funcs if m == a.module else load_module(m)
        for f in src:
            for addr, word, text in f['words']:
                t = jump_target(addr, word)
                if t is None or not (lo <= t < hi):
                    continue
                if m == a.module and f['start'] <= t < f['end'] and op(word) == 2:
                    continue                            # a jump inside the function itself
                if t in starts:
                    continue
                if m != a.module and a.module == 'main' and t >= 0x80100000 and False:
                    continue
                o = owner(t)
                if o is None:
                    findings['CALL_MIDDLE'].append('%s %s at %08X -> %08X (no function there)' % (m, f['name'], addr, t))
                elif a.all_calls or not o['file'].startswith('psyq_'):
                    findings['CALL_MIDDLE'].append('%s:%s at %08X %s -> %08X = %s+0x%X' % (
                        m, f['name'], addr, text.split()[0], t, o['name'], t - o['start']))

    order_of_checks = ['FALLTHROUGH', 'MERGED', 'CALL_MIDDLE', 'BRANCH_OUT', 'DATA_AS_CODE', 'TINY']
    for k in order_of_checks:
        if want and k not in want:
            continue
        items = findings.get(k, [])
        print('== %s: %d' % (k, len(items)))
        for s in items:
            print('  ' + s)
    print('\n%d functions in %s, range %08X-%08X' % (len(funcs), a.module, lo, hi))


if __name__ == '__main__':
    main()
