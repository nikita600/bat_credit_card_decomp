#!/usr/bin/env python3
"""Compile the reimplementation with the original compiler (PsyQ 4.0) and compare every function with the original.

Pipeline: modern `gcc -E` (the old cpp has no variadic macros) -> CC1PSX -> ASPSX -> PsyQ object. Addresses the linker
fills in are masked, so "match" means the same instructions, not necessarily the same data symbols.

Run from the repository root with Windows Python, after `make` (build/<module>.elf gives the function slots; `nm` runs
through WSL). The SDK is not part of the repository: set PSYQ_SDK to the folder that holds COMPILER/ and PSYQ/.
PSYQ_CPP overrides the preprocessor (default: the MSYS2 mingw32 gcc).

Usage: python tools/analysis/match_sdk.py [--errors] [--list CLASS] [source substring ...]
Output: a summary and build/match_sdk.json (source -> flags -> function -> [class, similarity]).
"""
import argparse
import collections
import concurrent.futures
import difflib
import json
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from anon_members import name_members
from modules import NAMES, Module
from psyq_objs import linear, parse_obj

WORK = os.path.abspath(os.path.join('build', 'ms'))          # short on purpose: ASPSX fails on long paths
CPP = os.environ.get('PSYQ_CPP', r'C:\msys64\mingw32\bin\gcc.exe')
CONFIGS = [('-O2', '0'), ('-O2', '8'), ('-O1', '0'), ('-O1', '8'), ('-O3', '0')]
DEFINES = ['-D__GNUC__=2', '-D__GNUC_MINOR__=7', '-D__mips__', '-D__OPTIMIZE__', '-DPLATFORM_PS1',
           '-D__UINTPTR_TYPE__=unsigned int', '-D_Static_assert(a,b)=', '-D__builtin_offsetof(t,m)=((unsigned int)&((t *)0)->m)',
           # GCC 2.7 has no __builtin_va_*: the o32 integer argument walk
           '-D__builtin_va_list=char *', '-D__builtin_va_start(ap,last)=((ap)=(char *)__builtin_next_arg(last))',
           '-D__builtin_va_arg(ap,t)=(*(t *)(((ap)+=(sizeof(t)+3)&~3)-((sizeof(t)+3)&~3)))', '-D__builtin_va_end(ap)=']
ENV = dict(os.environ, PATH=os.path.dirname(CPP) + os.pathsep + os.environ['PATH'], TMPDIR=WORK, TMP=WORK, TEMP=WORK)


def slots(module):
    """{function: (address, slot size)} of a module, from the ELF of the asm build."""
    elf = module.elf
    out = subprocess.run(['wsl', '-e', 'mipsel-linux-gnu-nm', '-S', elf], capture_output=True, text=True, check=True).stdout
    found = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) == 4:
            found.setdefault(p[3], (int(p[0], 16) & 0xFFFFFFFF, int(p[1], 16)))
    return found


def originals(module):
    """{function: original bytes} for every symbol with a size inside the module image."""
    name = 'SLUS_003.93' if module.is_main else os.path.join('MISC', 'OVERLAY%s.OVL' % module.name[3:])
    with open(os.path.join('disc', 'file_system', name), 'rb') as f:
        image = f.read()
    result = {}
    for func, (address, size) in slots(module).items():
        offset = module.offset(address)
        if module.hdr <= offset < len(image):
            result[func] = image[offset:offset + size]
    return result


def tool(args, cwd=None):
    return subprocess.run(args, cwd=cwd, capture_output=True, text=True, errors='replace', env=ENV, timeout=300)


def errors_of(result):
    lines = (result.stderr + result.stdout).splitlines()
    return [l for l in lines if l.strip() and 'warning' not in l and 'In file' not in l
            and not l.strip().startswith('from ') and 'In function' not in l] or ['exit %d' % result.returncode]


def preprocess(index, source):
    """(True, None) or (False, errors)."""
    out = os.path.join(WORK, '%d.i' % index)
    r = tool([CPP, '-E', '-undef', '-nostdinc'] + DEFINES + ['-Iinclude', source, '-o', out])
    if r.returncode:
        return False, ['cpp: ' + e for e in errors_of(r)]
    errors = name_members(out)
    return not errors, ['anonymous members: ' + e for e in errors] or None


def build(index, opt, g):
    """({function: (code, relocations, offset)}, None) or (None, errors)."""
    stem = '%d%s%s' % (index, opt[2], g)
    asm, obj = stem + '.s', stem + '.o'
    for name in (asm, obj):
        if os.path.exists(os.path.join(WORK, name)):
            os.remove(os.path.join(WORK, name))
    r = tool([os.path.join(SDK, 'COMPILER', 'CC1PSX.EXE'), '%d.i' % index, '-quiet', opt, '-G' + g, '-o', asm], WORK)
    if r.returncode:
        return None, ['cc1: ' + e for e in errors_of(r)]
    r = tool([os.path.join(SDK, 'PSYQ', 'ASPSX.EXE'), '-q', '-G' + g, asm, '-o', obj], WORK)
    if not os.path.exists(os.path.join(WORK, obj)) or 'Error :' in r.stdout + r.stderr:
        return None, ['aspsx: ' + e for e in errors_of(r)]
    with open(os.path.join(WORK, obj), 'rb') as f:
        o = parse_obj(f.read(), 0)
    text_id = next(i for i, n in o['names'].items() if n == '.text')
    text = bytes(o['code'].get(text_id, b''))
    labels = {s[2]: s[3] for s in o['syms'].values() if s[0] == 'def' and s[1] == text_id and s[2] >= 0}
    labels.update({off: name for sec, off, name in o['locals'] if sec == text_id and not name.startswith(('$', '.', 'gcc2', '__gnu'))})
    starts = sorted(labels)
    funcs = {}
    for i, start in enumerate(starts):
        end = starts[i + 1] if i + 1 < len(starts) else len(text)
        relocs = [(off, ty, target(o, e)) for off, ty, e in o['relocs'][text_id] if start <= off < end]
        funcs[labels[start]] = (text[start:end], relocs, start)
    return funcs, None


def target(obj, expression):
    """The symbol (+ offset) a relocation of a PsyQ object points at, for the diff listing."""
    term, addend = linear(expression)
    if not term:
        return '?'
    name = obj['syms'][term[1]][3] if term[0] == 'sym' else obj['names'][term[1]]
    return name + ('%+d' % addend if addend else '')


def masked(words, kinds):
    return [w if i not in kinds else w & 0xFC000000 if kinds[i] == 74 else 0 if kinds[i] == 16 else w & 0xFFFF0000
            for i, w in enumerate(words)]


def mnemonic(word):
    op = word >> 26
    return (op, word & 0x3F) if op == 0 else (op, (word >> 16) & 0x1F) if op == 1 else (op, 0)


def shape(word):
    op = word >> 26
    if op == 0:
        return op, word & 0x3F, (word >> 6) & 0x1F
    return (op,) if op in (2, 3) else (op, word & 0xFFFF)


def compare(code, relocs, start, orig):
    kinds = {(off - start) // 4: ty for off, ty, _ in relocs}
    mine = list(struct.unpack('<%dI' % (len(code) // 4), code[:len(code) // 4 * 4]))
    theirs = list(struct.unpack('<%dI' % (len(orig) // 4), orig[:len(orig) // 4 * 4]))
    while len(mine) > len(theirs) and mine[-1] == 0:
        mine.pop()
    ratio = difflib.SequenceMatcher(None, [mnemonic(w) for w in mine], [mnemonic(w) for w in theirs], autojunk=False).ratio()
    a, b = masked(mine, kinds), masked(theirs, kinds)
    fits = len(a) <= len(b) and not any(b[len(a):])
    if fits and a == b[:len(a)]:
        return 'match', 1.0
    if fits and [shape(w) for w in a] == [shape(w) for w in b[:len(a)]]:
        return 'registers', ratio
    return ('close' if ratio >= 0.85 else 'different'), ratio


def disassemble(code):
    path = os.path.join('build', 'ms', 'diff.bin')
    with open(path, 'wb') as f:
        f.write(code)
    out = subprocess.run(['wsl', '-e', 'mipsel-linux-gnu-objdump', '-D', '-z', '-b', 'binary', '-m', 'mips:3000', '-EL',
                          path.replace(os.sep, '/')], capture_output=True, text=True, check=True).stdout
    return [' '.join(l.split('	')[2:]) for l in out.splitlines() if re.match(r'\s*[0-9a-f]+:	', l)]


def annotate_original(words, names):
    """Names behind jal targets and lui / low part pairs of the original (linear register tracking, for reading only)."""
    high, notes = {}, {}
    for i, w in enumerate(words):
        op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        signed = imm - 0x10000 if imm & 0x8000 else imm
        if op in (2, 3):
            address = 0x80000000 | (w & 0x3FFFFFF) << 2
            notes[i] = names.get(address, '%08X' % address)
        elif op == 15:
            high[rt] = imm << 16
        elif (op == 9 or 32 <= op < 48) and (rs in high or rs == 28):
            address = ((high[rs] if rs in high else 0x80069D58) + signed) & 0xFFFFFFFF
            notes[i] = names.get(address, '%08X' % address)
            if op == 9 or op < 40:
                high.pop(rt, None)
    return notes


def show_diff(func, module, code, relocs, start, orig):
    words = lambda b: list(struct.unpack('<%dI' % (len(b) // 4), b[:len(b) // 4 * 4]))
    mine, theirs = words(code), words(orig)
    while len(mine) > len(theirs) and mine[-1] == 0:
        mine.pop()
    kinds = {(off - start) // 4: ty for off, ty, _ in relocs}
    mine_notes = {(off - start) // 4: name for off, _, name in relocs}
    names = {}
    for m in {module.name, 'main'}:
        for name, (address, _) in slots(Module(m)).items():
            names.setdefault(address, name)
    for path in module.symbol_files:
        for line in open(path, encoding='utf8'):
            found = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;', line)
            if found:
                names[int(found[2], 16)] = found[1]
    their_notes = annotate_original(theirs, names)
    # branch offsets are kept: they are part of the code; only linked addresses are masked
    a = masked(mine, kinds)
    b = masked(theirs, {i: kinds[j] for tag, i1, i2, j1, j2 in
                        difflib.SequenceMatcher(None, [mnemonic(w) for w in theirs], [mnemonic(w) for w in mine],
                                                autojunk=False).get_opcodes()
                        if tag == 'equal' for i, j in zip(range(i1, i2), range(j1, j2)) if j in kinds})
    left, right = disassemble(code[:len(mine) * 4]), disassemble(orig[:len(theirs) * 4])
    cell = lambda text, notes, i: (text[i] + ('  <%s>' % notes[i] if i in notes else '')) if i is not None else ''
    print('%s: mine %d instructions, original %d' % (func, len(mine), len(theirs)))
    print('    %-52s  %s' % ('mine', 'original'))
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            i = i1 + k if i1 + k < i2 else None
            j = j1 + k if j1 + k < j2 else None
            print('%3s %s %-52s  %s' % (i if i is not None else '', ' ' if tag == 'equal' else '|',
                                       cell(left, mine_notes, i), cell(right, their_notes, j)))


def counts(rows):
    c = collections.Counter(v[0] for v in rows)
    return 'functions %4d  match %4d  registers %3d  close %4d  different %4d' % (
        len(rows), c['match'], c['registers'], c['close'], c['different'])


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--errors', action='store_true', help='print the first errors of every file that does not compile')
    parser.add_argument('--list', metavar='CLASS', help='print the functions of one class with the best flags of their file')
    parser.add_argument('--diff', metavar='FUNC', help='print mine and the original side by side (-O2 -G0), nothing else')
    parser.add_argument('filters', nargs='*', help='only source files whose path contains one of these')
    args = parser.parse_args()
    os.makedirs(WORK, exist_ok=True)

    modules = {name: Module(name) for name in NAMES}
    sources = []                                               # (module, source)
    for name, module in modules.items():
        for path in module.sources():
            path = path.replace(os.sep, '/')
            if not args.filters or any(f in path for f in args.filters):
                sources.append((name, path))
    orig = {name: originals(modules[name]) for name in {n for n, _ in sources}}

    if args.diff:
        for index, (name, source) in enumerate(sources):
            if not re.search(r'\b%s\b' % args.diff, open(source, encoding='utf8').read()):
                continue
            ok, errors = preprocess(index, source)
            funcs, errors = build(index, '-O2', '0') if ok else (None, errors)
            if funcs is None:
                print(source, errors[:5])
            elif args.diff in funcs and args.diff in orig[name]:
                show_diff(args.diff, modules[name], *funcs[args.diff], orig[name][args.diff])
                return
        sys.exit('%s: not found' % args.diff)

    failed = {}
    results = collections.defaultdict(dict)                    # source -> config -> {function: (class, ratio)}
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        ready = list(pool.map(lambda p: preprocess(p[0], p[1][1]), enumerate(sources)))
        for (_, source), (ok, errors) in zip(sources, ready):
            if not ok:
                failed[source] = errors
        jobs = [(i, c) for i in range(len(sources)) if ready[i][0] for c in CONFIGS]
        built = list(pool.map(lambda j: build(j[0], *j[1]), jobs))
    for (index, config), (funcs, errors) in zip(jobs, built):
        name, source = sources[index]
        if funcs is None:
            failed.setdefault(source, errors)
            continue
        results[source][config] = {n: compare(c, r, s, orig[name][n]) for n, (c, r, s) in funcs.items() if n in orig[name]}

    print('%d source files, %d compiled, %d failed' % (len(sources), len(results), len(sources) - len(results)))
    for config in CONFIGS:
        print('%s -G%s  %s' % (config[0], config[1], counts([v for r in results.values() for v in r.get(config, {}).values()])))
    best = {s: max(r, key=lambda c: (sum(v[0] == 'match' for v in r[c].values()), sum(v[1] for v in r[c].values())))
            for s, r in results.items()}
    print('best flags per file  ' + counts([v for s, c in best.items() for v in results[s][c].values()]))
    print('flags chosen:', collections.Counter('%s -G%s' % c for c in best.values()).most_common())
    broken = {s: e for s, e in failed.items() if s not in results}
    kinds = collections.Counter(re.sub(r'[`\'][^\']*\'', 'X', re.sub(r'^(\w+: ).*?:\d+: ', r'\1', e[0])) for e in broken.values())
    for message, count in kinds.most_common(15):
        print('  %3d files: %s' % (count, message[:100]))
    if args.errors:
        for source, errors in sorted(broken.items()):
            print(source)
            for e in errors[:6]:
                print('    ' + e[:160])
    if args.list:
        for source, config in sorted(best.items()):
            for func, (cls, ratio) in results[source][config].items():
                if cls == args.list:
                    print('%-40s %-32s %.2f  %s -G%s' % (source, func, ratio, *config))
    if not args.filters:                                       # a partial run must not replace the full picture
        with open(os.path.join('build', 'match_sdk.json'), 'w') as f:
            json.dump({s: {'%s -G%s' % c: r for c, r in v.items()} for s, v in results.items()}, f)


SDK = os.environ.get('PSYQ_SDK')
if __name__ == '__main__':
    if not SDK:
        sys.exit('set PSYQ_SDK to the folder of the PsyQ 4.0 SDK (the one with COMPILER and PSYQ inside)')
    main()
