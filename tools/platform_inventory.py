#!/usr/bin/env python3
"""Inventory of the platform-dependent surface of the ported C code (step 1 of the platform layer plan).

Scans src/reimpl/**/*.c and include/*.h and reports
  * which PsyQ SDK functions the C code uses, grouped by library (library = the psyq_<lib>_<addr> run of
    config/main.yaml that contains the symbol), with the files that use them and the prototypes found;
  * PS1 types (primitives, GTE vectors, SPU / CD structs) and where they are used;
  * GTE inline asm, global register variables and other inline asm;
  * hard-coded hardware addresses (scratchpad 0x1F80xxxx, I/O) and explicit BIOS entry points.
Writes docs/reports/platform_inventory.md. With --header it also writes include/platform.h (prototypes only,
grouped by subsystem; NOT included by anything yet, it is the planning interface).

Usage: python tools/platform_inventory.py [--header] [--stdout]
Nothing from the SDK or the game is read: only our own sources, config/symbols/symbol_addrs.txt and config/main.yaml.
"""
import collections, glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PSYQ_LO, PSYQ_HI = 0x8005030C, 0x800619F4

# Subsystem of the platform layer for each PsyQ library.
SUBSYS = {
    'libgpu': 'Gfx', 'libgs': 'Gfx', 'libgte': 'Gte', 'libgs_gte': 'Gte', 'libcd': 'Cd', 'libds': 'Cd',
    'libspu': 'Snd', 'libsnd': 'Snd', 'libpad': 'Pad', 'libcard': 'Card', 'libapi': 'Sys',
    'libetc': 'Sys', 'libc': 'Libc', 'libc2': 'Libc', 'libpress': 'Mdec', 'libmcrd': 'Card',
    'libcomb': 'Sys', 'libtap': 'Pad', 'libsio': 'Sys',
}

# PS1 types (names from the PsyQ headers; only names, no definitions).
PS1_TYPES = r'''POLY_F3 POLY_F4 POLY_FT3 POLY_FT4 POLY_G3 POLY_G4 POLY_GT3 POLY_GT4 SPRT SPRT_8 SPRT_16 TILE TILE_1
TILE_8 TILE_16 LINE_F2 LINE_F3 LINE_F4 LINE_G2 LINE_G3 LINE_G4 DR_MODE DR_TPAGE DR_ENV DR_AREA DR_OFFSET
DR_MOVE DR_LOAD DR_STP DISPENV DRAWENV SVECTOR VECTOR CVECTOR DVECTOR MATRIX LMATRIX GsOT GsOT_TAG
CdlFILE CdlLOC CdlATV CdlCB SpuVoiceAttr SpuCommonAttr SpuReverbAttr SpuExtAttr SpuStVoiceAttr
DECDCTENV EvDesc RECT Rect u_long'''.split()

HW_ADDR = re.compile(r'\b0x(1F80[0-9A-Fa-f]{4}|1F00[0-9A-Fa-f]{4}|BFC0[0-9A-Fa-f]{4})\b|\b0xA0[0-9A-Fa-f]{6}\b')
ASM_RE = re.compile(r'\b(asm|__asm__)\b')
REGVAR_RE = re.compile(r'\bregister\b[^;]*\b(asm|__asm__)\s*\(\s*"\$')
GTE_MACRO_RE = re.compile(r'\bGTE_[A-Z0-9_]+\b')


def rel(p):
    return os.path.relpath(p, ROOT).replace('\\', '/')


def read(p):
    with open(p, encoding='utf-8', errors='replace') as f:
        return f.read()


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    return s


def psyq_libs():
    """[(addr, lib)] from the psyq_<lib>_<addr> subsegments of config/main.yaml."""
    runs = []
    for m in re.finditer(r'psyq_(\w+?)_([0-9A-Fa-f]{8})\b', read(os.path.join(ROOT, 'config/main.yaml'))):
        if m.group(1).endswith(('rodata', 'data')):
            continue
        runs.append((int(m.group(2), 16), 'lib' + m.group(1)[3:] if m.group(1).startswith('lib') else m.group(1)))
    return sorted(set(runs))


def lib_of(addr, runs):
    lib = None
    for a, l in runs:
        if a <= addr:
            lib = l
        else:
            break
    return lib


def sdk_symbols():
    """name -> (addr, lib) for every function symbol inside the PsyQ range of the main EXE."""
    runs = psyq_libs()
    out = {}
    for line in read(os.path.join(ROOT, 'config/symbols/symbol_addrs.txt')).splitlines():
        m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+);(.*)', line)
        if not m or 'type:func' not in m.group(3):
            continue
        a = int(m.group(2), 16)
        if PSYQ_LO <= a < PSYQ_HI:
            out[m.group(1)] = (a, lib_of(a, runs) or '?')
    return out


def sources():
    cs = sorted(glob.glob(os.path.join(ROOT, 'src/reimpl/**/*.c'), recursive=True))
    hs = sorted(glob.glob(os.path.join(ROOT, 'include/*.h')))
    return cs, hs


def main():
    want_header = '--header' in sys.argv
    to_stdout = '--stdout' in sys.argv
    sdk = sdk_symbols()
    cs, hs = sources()

    # Public SDK names only: no leading underscore, and no local helpers named like plain words that the
    # game also defines itself (those are defined in our C and would be false positives).
    defined = set()
    texts = {}
    for p in cs + hs:
        texts[p] = strip_comments(read(p))
    def_re = re.compile(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{)]*\)\s*\{', re.M)
    for p in cs:
        for m in def_re.finditer(texts[p]):
            defined.add(m.group(1))
    generic = {'start', 'callback', 'timeout', 'play', 'mem2mem', 'catan', 'format', 'erase', 'close'}
    names = {n for n in sdk if not n.startswith('_') and n not in defined and len(n) > 3 and n not in generic}

    # ---- calls / references of SDK functions
    use = collections.defaultdict(lambda: collections.Counter())   # name -> file -> count
    tok = re.compile(r'\b[A-Za-z_]\w*\b')
    for p in cs:
        for t in tok.findall(texts[p]):
            if t in names:
                use[t][rel(p)] += 1

    # ---- prototypes (declarations without body) in headers and C files
    protos = collections.defaultdict(set)
    decl_re = re.compile(r'^[ \t]*((?:extern\s+)?(?:const\s+)?[A-Za-z_][\w \t\*]*?[\s\*])(\w+)\s*\(([^;{}()]*(?:\([^)]*\)[^;{}()]*)*)\)\s*;', re.M)
    for p in hs + cs:
        for m in decl_re.finditer(texts[p]):
            if m.group(2) in names:
                ret = re.sub(r'\s+', ' ', m.group(1)).strip()
                if ret.split(' ')[0] in ('return', 'else', 'case', 'goto'):
                    continue
                ret = re.sub(r'^extern\s+', '', ret)
                args = re.sub(r'\s+', ' ', m.group(3)).strip() or 'void'
                protos[m.group(2)].add((f'{ret} {m.group(2)}({args});', rel(p)))

    # ---- types
    tuse = collections.defaultdict(collections.Counter)
    tre = re.compile(r'\b(' + '|'.join(map(re.escape, PS1_TYPES)) + r')\b')
    for p in cs + hs:
        for t in tre.findall(texts[p]):
            tuse[t][rel(p)] += 1

    # ---- asm / register variables / GTE macros / hardware addresses
    asm_files = collections.Counter(); reg_files = collections.Counter()
    gte_files = collections.Counter(); hw = collections.defaultdict(list)
    for p in cs + hs:
        t = texts[p]
        n = len(ASM_RE.findall(t))
        if n:
            asm_files[rel(p)] = n
        n = len(REGVAR_RE.findall(t))
        if n:
            reg_files[rel(p)] = n
        n = len(GTE_MACRO_RE.findall(t))
        if n:
            gte_files[rel(p)] = n
        for m in HW_ADDR.finditer(t):
            hw[m.group(0)].append(rel(p))

    # ---- group by subsystem
    by_sub = collections.defaultdict(list)
    for n in sorted(use):
        by_sub[SUBSYS.get(sdk[n][1], '?')].append(n)

    cfiles_total = len(cs)
    files_using = {f for n in use for f in use[n]}
    out = []
    w = out.append
    w('# Platform inventory (generated)\n')
    w('Generated by `python tools/platform_inventory.py`; do not edit by hand. Step 1 of the platform layer plan in '
      '`docs/porting_plan.md`.\n')
    w(f'* C files scanned: {cfiles_total}; files calling SDK functions: {len(files_using)}')
    w(f'* distinct SDK functions used: {len(use)} of {len(names)} public SDK symbols')
    w(f'* files with inline asm: {len(asm_files)}; with global register variables: {len(reg_files)}; '
      f'with GTE macros: {len(gte_files)}')
    w(f'* PS1 types used: {len(tuse)}\n')

    w('## SDK functions by subsystem\n')
    for sub in sorted(by_sub):
        fs = by_sub[sub]
        w(f'### {sub} ({len(fs)} functions)\n')
        w('| function | lib | uses | files | prototype |')
        w('|---|---|---:|---:|---|')
        for n in fs:
            total = sum(use[n].values())
            pr = sorted({s for s, _ in protos.get(n, ())})
            ptxt = '<br>'.join(f'`{s}`' for s in pr) if pr else '(none found)'
            w(f'| {n} | {sdk[n][1]} | {total} | {len(use[n])} | {ptxt} |')
        w('')

    conflicts = [n for n in protos if len({s for s, _ in protos[n]}) > 1]
    w('## Prototype conflicts (same function declared differently)\n')
    if conflicts:
        for n in sorted(conflicts):
            w(f'* {n}')
            for s, f in sorted(protos[n]):
                w(f'  * `{s}` ({f})')
    else:
        w('none')
    w('')
    missing = [n for n in sorted(use) if n not in protos]
    w('## Used but without any prototype in the sources\n')
    w(', '.join(missing) if missing else 'none')
    w('')

    w('## PS1 types\n')
    w('| type | uses | files |')
    w('|---|---:|---:|')
    for t in sorted(tuse):
        w(f'| {t} | {sum(tuse[t].values())} | {len(tuse[t])} |')
    w('')

    w('## Inline asm\n')
    w('| file | asm | register vars | GTE macros |')
    w('|---|---:|---:|---:|')
    for f in sorted(set(asm_files) | set(reg_files) | set(gte_files)):
        w(f'| {f} | {asm_files.get(f, 0)} | {reg_files.get(f, 0)} | {gte_files.get(f, 0)} |')
    w('')

    w('## Hard-coded hardware addresses\n')
    if hw:
        for a in sorted(hw):
            w(f'* {a}: ' + ', '.join(sorted(set(hw[a]))))
    else:
        w('none')
    w('')

    w('## Files by number of distinct SDK functions\n')
    per_file = collections.Counter()
    for n in use:
        for f in use[n]:
            per_file[f] += 1
    w('| file | distinct SDK functions |')
    w('|---|---:|')
    for f, c in per_file.most_common():
        w(f'| {f} | {c} |')
    w('')

    text = '\n'.join(out)
    if to_stdout:
        print(text)
    else:
        with open(os.path.join(ROOT, 'docs/reports/platform_inventory.md'), 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        print(f'docs/reports/platform_inventory.md written: {len(use)} SDK functions, {len(tuse)} types, '
              f'{len(asm_files)} files with asm')

    if want_header:
        write_header(by_sub, protos, sdk)


def write_header(by_sub, protos, sdk):
    h = []
    h.append('/* platform.h: the interface between the game logic and the machine (GENERATED, planning stage).')
    h.append(' *')
    h.append(' * Generated by tools/platform_inventory.py --header from the SDK calls that src/reimpl uses.')
    h.append(' * Prototypes only; names are still the PsyQ names. Nothing includes this file yet: the')
    h.append(' * declarations live in include/*.h, and the conflicts listed in docs/reports/platform_inventory.md')
    h.append(' * must be resolved before the game code can switch to this header.')
    h.append(' */')
    h.append('#ifndef PLATFORM_H')
    h.append('#define PLATFORM_H')
    h.append('#include "types.h"')
    for sub in sorted(by_sub):
        h.append('')
        h.append(f'/* ---- {sub} ---- */')
        for n in by_sub[sub]:
            ps = sorted({s for s, _ in protos.get(n, ())})
            if not ps:
                h.append(f'/* TODO prototype: {n} (lib {sdk[n][1]}) */')
            elif len(ps) == 1:
                h.append(ps[0])
            else:
                h.append(f'/* CONFLICT: {n} */')
                for s in ps:
                    h.append('/* ' + s + ' */')
    h.append('')
    h.append('#endif')
    # include/platform.h is hand-maintained since the prototypes live in it: never overwrite it.
    print('include/platform.h is hand-edited now; --header writes nothing')


if __name__ == '__main__':
    main()
