#!/usr/bin/env python3
"""Build the C reimplementation on top of the matching asm build (run in WSL/Linux).

The asm build (make build/main.bin) stays as it is. Every function defined in src/reimpl/*.c is
compiled, linked at the address of the asm function with the same name (symbols come from
build/main.elf) and written over that function in a copy of the binary. All other addresses stay
unchanged, so overlays and pointer tables keep working. A function must fit in the original slot.

Per-file compiler flags: put `/* cflags: -fno-shrink-wrap ... */` in the first 400 bytes of the C file
(used to make a function fit into the size of the original).

Usage: tools/reimpl_build.py
Output: build/main_reimpl.bin
"""
import glob, os, re, subprocess, sys, shutil

CROSS = 'mipsel-linux-gnu-'
CFLAGS = ['-EL', '-march=r3000', '-mabi=32', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic',
          '-G8', '-Os', '-fno-move-loop-invariants', '-ffreestanding', '-fno-builtin', '-fno-stack-protector', '-ffunction-sections',
          '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-mno-check-zero-division',
          '-Wall', '-Wextra', '-Wno-unused-parameter', '-Iinclude']
BASE, HDR = 0x80010000, 0x800
OK_SECTIONS = ('.text.', '.reginfo', '.MIPS.abiflags', '.pdr', '.mdebug', '.comment', '.gnu.attributes',
               '.note', '.symtab', '.strtab', '.shstrtab', '.rel', '.text', '.data', '.bss', '.rodata')


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        sys.exit('failed: ' + ' '.join(cmd))
    return r.stdout


def main():
    os.makedirs('build/reimpl', exist_ok=True)
    elf, binfile = 'build/main.elf', 'build/main.bin'
    syms = {}
    for line in run([CROSS + 'nm', '-S', elf]).splitlines():
        p = line.split()
        if len(p) == 4:
            syms.setdefault(p[3], (int(p[0], 16) & 0xffffffff, int(p[1], 16)))
    objs = []
    funcs = {}   # name -> source object
    sizes = {}
    for c in sorted(glob.glob('src/reimpl/*.c')):
        o = 'build/reimpl/' + os.path.basename(c)[:-2] + '.o'
        extra = re.search(r'cflags:\s*([^*\n]*)', open(c, encoding='utf8').read(400))
        run([CROSS + 'gcc'] + CFLAGS + (extra[1].split() if extra else []) + ['-c', '-o', o, c])
        objs.append(o)
        for line in run([CROSS + 'objdump', '-h', o]).splitlines():
            m = re.match(r'\s*\d+\s+(\.\S+)\s+([0-9a-f]+)', line)
            if not m: continue
            sec, size = m[1], int(m[2], 16)
            if sec.startswith('.text.'):
                funcs[sec[6:]] = o
                sizes[sec[6:]] = size
            elif sec in ('.data', '.bss', '.rodata') or sec.startswith(('.rodata.', '.data.', '.bss.', '.sdata', '.sbss')):
                if size:
                    sys.exit('%s: section %s (%d bytes): reimplemented code may not own data yet; '
                             'use extern symbols for existing data' % (o, sec, size))
    if not funcs:
        sys.exit('no functions found in src/reimpl/*.c')
    too_big = [(n, sizes[n], syms[n][1]) for n in funcs if n in syms and sizes[n] > syms[n][1]]
    if too_big:
        for n, sz, slot in too_big:
            sys.stderr.write('%s: reimplementation is %d bytes, original slot is %d\n' % (n, sz, slot))
        sys.exit(1)
    ld = ['SECTIONS {']
    for n in sorted(funcs, key=lambda n: syms.get(n, (0,))[0]):
        if n not in syms:
            sys.exit('function %s is not a symbol of %s (add it to symbol_addrs.txt)' % (n, elf))
        ld.append('  .text.%s 0xFFFFFFFF%08X : { *(.text.%s) }' % (n, syms[n][0], n))
    ld.append('  /DISCARD/ : { *(*) }\n}')
    open('build/reimpl/reimpl.ld', 'w').write('\n'.join(ld))
    run([CROSS + 'ld', '-EL', '-T', 'build/reimpl/reimpl.ld', '--just-symbols=' + elf, '-o', 'build/reimpl/reimpl.elf'] + objs)
    data = bytearray(open(binfile, 'rb').read())
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        addr, slot = syms[n]
        out = 'build/reimpl/%s.bin' % n
        run([CROSS + 'objcopy', '-O', 'binary', '--only-section=.text.' + n, 'build/reimpl/reimpl.elf', out])
        code = open(out, 'rb').read()
        if len(code) > slot:
            sys.exit('%s: reimplementation is %d bytes, original slot is %d' % (n, len(code), slot))
        off = addr - BASE + HDR
        data[off:off + slot] = code + b'\0' * (slot - len(code))
        print('%-28s 0x%08X  %4d / %4d bytes' % (n, addr, len(code), slot))
    open('build/main_reimpl.bin', 'wb').write(data)
    print('wrote build/main_reimpl.bin')


if __name__ == '__main__':
    main()
