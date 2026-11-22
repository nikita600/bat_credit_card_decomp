#!/usr/bin/env python3
"""Step 3 of docs/pc_port/pc_port_plan.md, mechanical part: make every pointer <-> 32 bit integer cast explicit about the pointer width.

    python tools/ptr_audit.py            (writes build/ptr_audit.txt: the compiler's warnings, mingw64)
    python tools/fix_ptr_casts2.py [--dry]

For each warning the position is the `(` of the cast. The tool inserts, right after the cast's `)`:
    (u32)p        ->  (u32)(uptr)p              pointer -> integer: first to a pointer-sized integer, then narrow
    (T *)x        ->  (T *)(uptr)(u32)x         integer -> pointer: zero-extend (an int must not sign-extend into the pointer)
`uptr` is the pointer-sized unsigned integer (include/types.h; u32 on the PS1, so the PS1 code does not change). On a 64 bit host the game memory
must then lie below 4 GB (the data objects, the arena), which the PC backend guarantees and checks.
Positions come from the compiler, so only real casts of that kind are touched; a warning whose position is not a `(` is listed and skipped.
"""
import collections, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
BS = chr(92)
WARN = re.compile(r'^(\S+?):(\d+):(\d+): warning: cast (from pointer to integer|to pointer from integer) of different size')


def main():
    dry = '--dry' in sys.argv
    locs = {}
    for line in open('build/ptr_audit.txt', encoding='utf-8'):
        m = WARN.match(line.strip())
        if m:
            locs[(m[1].replace(BS, '/'), int(m[2]), int(m[3]))] = m[4].startswith('from pointer')
    byfile = collections.defaultdict(list)
    for (f, ln, col), p2i in locs.items():
        byfile[f].append((ln, col, p2i))
    done = skipped = 0
    for f, items in sorted(byfile.items()):
        raw = open(f, encoding='utf-8', newline='').read()
        crlf = chr(13) + chr(10) in raw
        lines = raw.split(chr(10))
        for ln, col, p2i in sorted(items, reverse=True):
            text = lines[ln - 1]
            c = col - 1
            if c >= len(text) or text[c] != '(':
                print('skip (no cast paren): %s:%d:%d %s' % (f, ln, col, text.strip()[:80]))
                skipped += 1
                continue
            depth, j = 0, c
            while j < len(text):
                if text[j] == '(':
                    depth += 1
                elif text[j] == ')':
                    depth -= 1
                    if depth == 0:
                        break
                j += 1
            if depth != 0:
                print('skip (cast spans lines): %s:%d:%d' % (f, ln, col))
                skipped += 1
                continue
            ins = '(uptr)' if p2i else '(uptr)(u32)'
            if text[j + 1:j + 1 + len(ins)] == ins:
                continue
            lines[ln - 1] = text[:j + 1] + ins + text[j + 1:]
            done += 1
        if not dry:
            open(f, 'w', encoding='utf-8', newline='').write(chr(10).join(lines))
    print('%d casts rewritten, %d skipped, %d files%s' % (done, skipped, len(byfile), ' (dry run)' if dry else ''))


if __name__ == '__main__':
    main()
