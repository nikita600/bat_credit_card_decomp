#!/usr/bin/env python3
"""Pointer audit for the 64 bit goal (step 3 of docs/pc_port/pc_port_plan.md): where does the game code put a pointer into 32 bits?

    python tools/ptr_audit.py [--files]

Compiles every src/reimpl/**/*.c with the MSYS2 mingw64 compiler (-fsyntax-only, LP64-like pointers = 8 bytes, u32 stays 4) and counts
the warnings `cast from pointer to integer of different size` and `cast to pointer from integer of different size`. Each one is a place that
must go through a pointer-sized type / handle before a 64 bit host build can work. Writes build/ptr_audit.txt (all warnings).
"""
import collections, glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
GCC = os.environ.get('MINGW64_GCC', 'C:/msys64/mingw64/bin/gcc.exe')
ENV = dict(os.environ, LC_ALL='C', PATH=os.path.dirname(GCC) + os.pathsep + os.environ.get('PATH', ''))
PAT = re.compile(r'^(\S+?):(\d+):\d+: warning: (cast from pointer to integer|cast to pointer from integer|.*pointer.*integer.*different size)')


def run(f):
    p = subprocess.run([GCC, '-fsyntax-only', '-Wpointer-to-int-cast', '-Wint-to-pointer-cast', '-std=gnu99', '-DPLATFORM_PC', '-Iinclude', f],
                       capture_output=True, text=True, env=ENV)
    return f, [l for l in p.stderr.splitlines() if 'different size' in l]


def main():
    files = sorted(glob.glob('src/reimpl/**/*.c', recursive=True))
    per, allw = collections.Counter(), []
    with ThreadPoolExecutor(4) as ex:
        for f, w in ex.map(run, files):
            per[f] += len(w)
            allw += w
    os.makedirs('build', exist_ok=True)
    open('build/ptr_audit.txt', 'w').write(chr(10).join(allw) + chr(10))
    print('%d warnings in %d of %d files' % (len(allw), sum(1 for v in per.values() if v), len(files)))
    kinds = collections.Counter('ptr->int' if 'pointer to integer' in w else 'int->ptr' for w in allw)
    print(dict(kinds))
    if '--files' in sys.argv:
        for f, n in per.most_common(25):
            print('%5d %s' % (n, f))


if __name__ == '__main__':
    main()
