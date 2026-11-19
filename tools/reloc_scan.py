#!/usr/bin/env python3
"""Measure the address words in the initialised game data (analysis only, writes nothing but build/reloc/report.txt).

    python tools/reloc_scan.py [module ...]

A PS1 address stored in game data (a string pointer, a handler table entry ...) is no valid pointer on a host. Before writing the
relocation this tool answers: how many words of the initialised variables look like addresses (0x80010000..0x801FFFFF), and what do
they point to?  data-start / data-inside: a variable that has a host definition (src/data/defs_*.c), func: a function symbol,
named-no-object: a symbol of the symbol files that has no host object (data that is not declared with GVAR), unknown: nothing known.

Needs build/reloc/sizes_<module>.txt (name size, from `nm -S` of the compiled defs files) and the module images in build/.
"""
import collections, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from modules import Module, NAMES  # noqa: E402

LO, HI = 0x80010000, 0x80200000
DEF = re.compile(r'^([A-Za-z_][\w ]*?[ \*]+)(\w+)((?:\[[^;]*\])?)(?: GAME_RW)?;   /\* 0x([0-9A-F]{8}) \*/', re.M)
SYMRE = re.compile(r'^\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(.*)$')
SMALL = {'u8', 's8', 'char', 'u16', 's16', 'const char', 'short', 'unsigned char'}


def symbols(mod):
    out = {}
    for f in (['symbol_addrs.txt'] + ([] if mod == 'main' else ['symbol_addrs_%s.txt' % mod])):
        for line in open(f, encoding='utf-8', errors='replace'):
            m = SYMRE.match(line)
            if m:
                sz = re.search(r'size:(0x[0-9A-Fa-f]+)', m[3])
                out[m[1]] = (int(m[2], 16), 'func' if 'type:func' in m[3] else 'data', int(sz[1], 16) if sz else 0)
    return out


def objects(mod):
    """name -> (address, size, type) of the variables that have a host definition."""
    sizes = {}
    p = 'build/reloc/sizes_%s.txt' % mod
    for line in open(p):
        n, s = line.split()
        sizes[n] = int(s)
    res = {}
    for t, name, dims, addr in DEF.findall(open('src/data/defs_%s.c' % mod, encoding='utf-8').read()):
        if name in sizes:
            res[name] = (int(addr, 16), sizes[name], t.strip())
    return res


def main():
    mods = sys.argv[1:] or [n for n in NAMES]
    objs = {n: objects(n) for n in NAMES if os.path.exists('build/reloc/sizes_%s.txt' % n)}
    syms = {n: symbols(n) for n in NAMES}
    report = []
    total = collections.Counter()
    for mod in mods:
        if mod not in objs:
            continue
        m = Module(mod)
        if not os.path.exists(m.orig):
            continue
        img = open(m.orig, 'rb').read()
        end = m.base + len(img) - m.hdr
        visible = list(objs['main'].values()) + (list(objs[mod].values()) if mod != 'main' else [])
        visible.sort()
        starts = {a: n for n, (a, s, t) in ((n, v) for n, v in
                  list(objs['main'].items()) + (list(objs[mod].items()) if mod != 'main' else []))}
        func_at, named_at = {}, {}
        for src in (['main'] if mod == 'main' else ['main', mod]):
            for n, (a, kind, sz) in syms[src].items():
                (func_at if kind == 'func' else named_at)[a] = n
        func_list = sorted((a, sz) for a, n in func_at.items() for sz in [syms['main'].get(n, syms.get(mod, {}).get(n, (0, 0, 0)))[2]])
        cnt = collections.Counter()
        examples = collections.defaultdict(list)
        scanned = 0
        for name, (a, size, t) in objs[mod].items():
            if a >= end:
                continue                                   # bss
            base_t = t.replace('const ', '').strip()
            if base_t in SMALL:
                continue
            scanned += 1
            off = m.offset(a)
            if off < 0 or off + size > len(img):
                continue
            for k in range(0, size - 3, 4):
                v = struct.unpack_from('<I', img, off + k)[0]
                if not (LO <= v < HI):
                    continue
                kind = None
                if v in starts:
                    kind = 'data-start'
                else:
                    for (oa, os_, ot) in visible:
                        if oa <= v < oa + os_:
                            kind = 'data-inside'
                            break
                if kind is None and v in func_at:
                    kind = 'func'
                if kind is None:
                    for fa, fs in func_list:
                        if fs and fa <= v < fa + fs:
                            kind = 'func'
                            break
                if kind is None and v in named_at:
                    kind = 'named-no-object'
                if kind is None:
                    kind = 'unknown'
                cnt[kind] += 1
                if len(examples[kind]) < 6 and kind in ('unknown', 'named-no-object'):
                    examples[kind].append('%s+0x%X -> 0x%08X' % (name, k, v))
        total.update(cnt)
        report.append('%-5s scanned variables %4d, address-like words %5d: %s' % (
            mod, scanned, sum(cnt.values()), ', '.join('%s %d' % kv for kv in sorted(cnt.items()))))
        for kind, ex in examples.items():
            report.append('        %s e.g. %s' % (kind, '; '.join(ex)))
    report.append('TOTAL %s' % ', '.join('%s %d' % kv for kv in sorted(total.items())))
    os.makedirs('build/reloc', exist_ok=True)
    open('build/reloc/report.txt', 'w').write('\n'.join(report) + '\n')
    print('\n'.join(report))


if __name__ == '__main__':
    main()
