#!/usr/bin/env python3
"""Add explicit pointer casts where a retyped variable meets a pointer of another type.

  python3 tools/fix_ptr_casts.py src/reimpl/overlay2/actorfx.c      (run in WSL: needs the MIPS compiler)

Compiles the file and reads the "incompatible pointer type" warnings:
  * passing argument N of 'F'  -> writes `(T)` in front of the argument (T from the "expected" note),
  * assignment to / initialization of 'T *' -> writes `(T *)` in front of the right hand side.
It only makes the conversion explicit (the code that was there before a variable got a struct type); the better fix is
to give the callee's parameter / the source variable the struct type. `return` warnings are not handled.
"""
import re, subprocess, sys, os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLAGS = ['-EL', '-march=r3000', '-mabi=32', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G8', '-Os',
         '-ffreestanding', '-fno-builtin', '-Wall', '-Wno-unused', '-I' + os.path.join(ROOT, 'include'), '-fsyntax-only']
Q1, Q2 = chr(0x2018), chr(0x2019)
QUOTE = '[' + Q1 + "'](.+?)[" + Q2 + "'](?: \\{aka [^}]*\\})?"
RX_ARG = re.compile(r'^[^:]+:(\d+):(\d+): warning: passing argument \d+ of .+ from incompatible pointer type')
RX_NOTE = re.compile(r'note: expected ' + QUOTE + r' but argument is of type')
RX_ASSIGN = re.compile(r'^[^:]+:(\d+):(\d+): warning: (?:assignment to|initialization of) ' + QUOTE +
                       r' from incompatible pointer type')


def main():
    for path in sys.argv[1:]:
        for _ in range(4):
            r = subprocess.run(['mipsel-linux-gnu-gcc'] + FLAGS + [path], capture_output=True, text=True, cwd=ROOT)
            lines = r.stderr.split('\n')
            edits = []
            for k, ln in enumerate(lines):
                am = RX_ASSIGN.match(ln)
                if am:
                    edits.append((int(am.group(1)), int(am.group(2)), am.group(3), 'assign'))
                    continue
                m = RX_ARG.match(ln)
                if not m:
                    continue
                for j in range(k + 1, min(k + 8, len(lines))):
                    n = RX_NOTE.search(lines[j])
                    if n:
                        edits.append((int(m.group(1)), int(m.group(2)), n.group(1), 'arg'))
                        break
            if not edits:
                break
            src = open(os.path.join(ROOT, path), newline='').read().replace('\r\n', '\n').split('\n')
            done = set()
            for ln, col, typ, kind in sorted(edits, reverse=True):
                if (ln, col) in done or not typ.strip().endswith('*'):
                    continue
                s = src[ln - 1]
                if kind == 'assign':
                    eq = s.find('=', col - 1)
                    rest = s[col - 1:]
                    cm = re.match(r'\(\s*(?:const\s+)?\w+(?:\s+\w+)?\s*\*+\s*\)', rest)
                    if eq < 0 and cm:                    # declaration: the column is the initializer, replace its cast
                        src[ln - 1] = s[:col - 1] + '(%s)' % typ + rest[cm.end():]
                    elif eq < 0:
                        src[ln - 1] = s[:col - 1] + '(%s)' % typ + rest
                    else:
                        pos = eq + 1
                        while pos < len(s) and s[pos] == ' ':
                            pos += 1
                        src[ln - 1] = s[:pos] + '(%s)' % typ + s[pos:]
                else:
                    src[ln - 1] = s[:col - 1] + '(%s)' % typ + s[col - 1:]
                done.add((ln, col))
            if not done:
                break
            open(os.path.join(ROOT, path), 'w', newline='').write('\r\n'.join(src))
            print('%s: %d casts added' % (path, len(done)))


if __name__ == '__main__':
    main()
