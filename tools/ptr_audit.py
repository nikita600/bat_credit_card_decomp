#!/usr/bin/env python3
"""Audit pointer widths in the x64 game code.

    python tools/ptr_audit.py [--files] [--remaining]

Checks the same handle configuration as the x64 PC build and writes pointer-width
diagnostics to build/ptr_audit.txt. --remaining also lists sources that still use
handles, explicit casts through uptr, or raw field access macros.
"""
import argparse, collections, glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
GCC = os.environ.get('MINGW64_GCC', 'C:/msys64/mingw64/bin/gcc.exe')
ENV = dict(os.environ, LC_ALL='C', PATH=os.path.dirname(GCC) + os.pathsep + os.environ.get('PATH', ''))
COMPAT_FLAGS = ['-Wno-error=' + warning for warning in (
    'implicit-function-declaration', 'incompatible-pointer-types', 'int-conversion', 'implicit-int', 'return-mismatch',
)]
TRACKED = (
    ('handle declarations', re.compile(r'\bP32F?\s*\(')),
    ('handle operations', re.compile(r'\bP32_(?:GET|SET|IS_NULL|POSTINC|POSTDEC|PREINC|PREDEC|ADD|RAW|SET_U32)\s*\(')),
    ('uptr casts', re.compile(r'\(\s*uptr\s*\)')),
    ('raw field access', re.compile(r'\bFLD(?:8|16|32|P)\s*\(')),
)


def run(f):
    p = subprocess.run([GCC, '-fsyntax-only', '-Wpointer-to-int-cast', '-Wint-to-pointer-cast', '-std=gnu99',
                        '-DPLATFORM_PC', '-DPTR32_HANDLES', '-Iinclude', *COMPAT_FLAGS, f],
                       capture_output=True, text=True, env=ENV)
    return f, [l for l in p.stderr.splitlines() if 'different size' in l], p.stderr if p.returncode else ''


def report_remaining(show_files):
    paths = sorted((*Path('include').rglob('*.h'), *Path('src/reimpl').rglob('*.c')))
    totals = [0] * len(TRACKED)
    files = []
    for path in paths:
        if path.name in ('types.h', 'p32_types.h'):
            continue
        code = re.sub(r'/\*.*?\*/|//[^\n]*', '', path.read_text(encoding='utf-8'), flags=re.S)
        counts = [len(pattern.findall(code)) for _, pattern in TRACKED]
        totals = [total + count for total, count in zip(totals, counts)]
        if any(counts):
            files.append((path, counts))
    for (label, _), count in zip(TRACKED, totals):
        print(f'{label}: {count}')
    if show_files:
        print('  decls    ops  casts fields  source')
        for path, counts in files:
            print(' '.join(f'{count:6d}' for count in counts), path.as_posix())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--files', action='store_true', help='show counts by source file')
    parser.add_argument('--remaining', action='store_true', help='count remaining compatibility constructs')
    args = parser.parse_args()
    files = sorted(glob.glob('src/reimpl/**/*.c', recursive=True))
    per, allw = collections.Counter(), []
    failed = False
    with ThreadPoolExecutor(4) as ex:
        for f, w, error in ex.map(run, files):
            per[f] += len(w)
            allw += w
            if error:
                print(error, file=sys.stderr, end='')
                failed = True
    os.makedirs('build', exist_ok=True)
    open('build/ptr_audit.txt', 'w').write(chr(10).join(allw) + chr(10))
    print('%d warnings in %d of %d files' % (len(allw), sum(1 for v in per.values() if v), len(files)))
    kinds = collections.Counter('ptr->int' if 'pointer to integer' in w else 'int->ptr' for w in allw)
    print(dict(kinds))
    if args.files:
        for f, n in per.most_common(25):
            if n:
                print('%5d %s' % (n, f))
    if args.remaining:
        report_remaining(args.files)
    return int(failed)


if __name__ == '__main__':
    sys.exit(main())
