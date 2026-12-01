#!/usr/bin/env python3
"""Prove that a source-level rewrite (raw offsets -> struct fields, retyping ...) kept the meaning of the code.

The optimiser may legitimately change the code for a changed expression shape (store merging, alignment), so the
byte-identical build is too strict for refactorings. At -O1 an expression like FLD16(p, 0x10) and p->f10 compile to the
same instructions, so comparing the -O1 machine code of the HEAD version and of the working tree is an
check (-fno-store-merging, no scheduling) that the rewrite did not change a load / store / offset / width / sign.

  python3 tools/o0_check.py [--base REV] [files...]       (default: every changed src/reimpl/**/*.c, base HEAD)

Needs the MIPS cross compiler (WSL). Prints the functions whose -O0 code differs.
"""
import argparse, glob, os, re, subprocess, sys, tempfile, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CROSS = 'mipsel-linux-gnu-'
CFLAGS = ['-EL', '-march=r3000', '-mabi=32', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic', '-G8', '-O1', '-fno-store-merging',
          '-DPLATFORM_PS1', '-ffreestanding', '-fno-builtin', '-fno-stack-protector', '-ffunction-sections', '-fno-asynchronous-unwind-tables',
          '-fno-unwind-tables', '-mno-check-zero-division', '-w']


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def compile_dump(tree, rel):
    src = os.path.join(tree, rel)
    head = open(src, encoding='utf-8', errors='replace').read(400)
    extra = re.search(r'cflags:\s*([^*\n]*)', head)
    flags = [f for f in (extra[1].split() if extra else []) if not f.startswith('-O')]
    obj = os.path.join(tree, '_o0.o')
    r = sh([CROSS + 'gcc'] + CFLAGS + ['-I' + os.path.join(tree, 'include')] + flags + ['-c', '-o', obj, src])
    if r.returncode:
        return None, r.stderr[-600:]
    d = sh([CROSS + 'objdump', '-dr', '--no-show-raw-insn', obj]).stdout
    funcs, cur = {}, None
    for line in d.split('\n'):
        m = re.match(r'^[0-9a-f]+ <(\S+)>:$', line)
        if m:
            cur = m.group(1)
            funcs[cur] = []
        elif cur and line.strip():
            funcs[cur].append(re.sub(r'^\s*[0-9a-f]+:\s*', '', line).strip())
    return funcs, None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--base', default='HEAD')
    ap.add_argument('--show', help='print the instruction diff of this function')
    ap.add_argument('--show-all', action='store_true', help='print the instruction diff of every differing function')
    ap.add_argument('--norm', action='store_true', help='ignore register names and branch targets when comparing')
    ap.add_argument('files', nargs='*')
    a = ap.parse_args()
    files = a.files
    if not files:
        out = sh(['git', 'diff', '--name-only', a.base, '--', 'src/reimpl'], cwd=ROOT).stdout.split()
        files = [f for f in out if f.endswith('.c')]
    base = tempfile.mkdtemp(prefix='o0base_')
    try:
        tar = subprocess.run('git archive %s include src | tar -x -C "%s"' % (a.base, base), shell=True, cwd=ROOT)
        bad = 0
        for rel in files:
            cur_funcs, e1 = compile_dump(ROOT, rel)
            old_funcs, e2 = compile_dump(base, rel) if os.path.exists(os.path.join(base, rel)) else (None, 'new file')
            if cur_funcs is None or old_funcs is None:
                print('%s: cannot compile (%s)' % (rel, (e1 or e2 or '').strip().split('\n')[-1][:150]))
                bad += 1
                continue
            if a.norm:
                def nz(fs):
                    rg = re.compile(r'\b(zero|at|v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|sp|fp|ra)\b')
                    tg = re.compile(r'\s[0-9a-f]+ <[^>]*>')
                    return {k: [tg.sub(' L', rg.sub('r', x)) for x in v] for k, v in fs.items()}
                cur_funcs, old_funcs = nz(cur_funcs), nz(old_funcs)
            diff = [n for n in cur_funcs if n in old_funcs and cur_funcs[n] != old_funcs[n]]
            diff += ['(missing) ' + n for n in old_funcs if n not in cur_funcs]
            for sn in ([a.show] if a.show else (sorted(diff) if a.show_all else [])):
                if sn not in cur_funcs or sn not in old_funcs or cur_funcs[sn] == old_funcs[sn]:
                    continue
                import difflib
                print('=== ' + sn)
                print(chr(10).join(difflib.unified_diff(old_funcs[sn], cur_funcs[sn], 'HEAD', 'work', lineterm='', n=1)))
            if False:
                import difflib
                print(chr(10).join(difflib.unified_diff(old_funcs[a.show], cur_funcs[a.show], 'HEAD', 'work', lineterm='', n=2)))
            if diff:
                bad += 1
                print('%s: %d functions differ at -O1: %s' % (rel, len(diff), ', '.join(sorted(diff)[:8])))
            else:
                print('%s: -O1 identical (%d functions)' % (rel, len(cur_funcs)))
        sys.exit(1 if bad else 0)
    finally:
        shutil.rmtree(base, ignore_errors=True)


if __name__ == '__main__':
    main()
