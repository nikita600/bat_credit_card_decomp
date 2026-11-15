#!/usr/bin/env python3
"""Build the C reimplementation on top of the matching asm build (run in WSL/Linux).

The asm build (make build/main.bin) stays as it is. Every function defined in src/reimpl/*.c is
compiled, linked at the address of the asm function with the same name (symbols come from
build/main.elf) and written over that function in a copy of the binary. All other addresses stay
unchanged, so overlays and pointer tables keep working.

A function that does not fit in the original slot (newer GCC, different code shape) is linked into an overflow
area at OVF_BASE instead, and its slot gets `j <overflow address>; nop` (so a slot needs at least 8 bytes). The
overflow code is written to build/main_reimpl.ovf (raw bytes for OVF_BASE) and described in
build/main_reimpl.ovf.json (function -> slot, overflow address, size); tools/difftest.py loads both. OVF_BASE is
free RAM only as far as the emulator test is concerned, nothing in a real PS-EXE is placed there yet.

Per-file compiler flags: put `/* cflags: -fno-shrink-wrap ... */` in the first 400 bytes of the C file
(used to make a function fit into the size of the original).

Usage: tools/reimpl_build.py
Output: build/main_reimpl.bin (+ build/main_reimpl.ovf, .ovf.json when something overflows)
"""
import glob, json, os, re, struct, subprocess, sys, shutil

CROSS = 'mipsel-linux-gnu-'
CFLAGS = ['-EL', '-march=r3000', '-mabi=32', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic',
          '-G8', '-Os', '-fno-move-loop-invariants', '-ffreestanding', '-fno-builtin', '-fno-stack-protector', '-ffunction-sections',
          '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-mno-check-zero-division',
          '-Wall', '-Wextra', '-Wno-unused-parameter', '-Iinclude']
BASE, HDR = 0x80010000, 0x800
OVF_BASE = 0x80180000          # overflow area for functions larger than their slot (free RAM in the emulator test)
OVF_MAX = 0x40000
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
    for n in funcs:
        if n not in syms:
            sys.exit('function %s is not a symbol of %s (add it to symbol_addrs.txt)' % (n, elf))
    # functions that do not fit their slot go to the overflow area (16 byte aligned, in address order)
    ovf = {}                  # name -> overflow address
    pos = 0
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        slot = syms[n][1]
        if sizes[n] > slot:
            if slot < 8:
                sys.exit('%s: reimplementation is %d bytes, slot is %d (too small for a jump)' % (n, sizes[n], slot))
            ovf[n] = OVF_BASE + pos
            pos += (sizes[n] + 15) & ~15
    if pos > OVF_MAX:
        sys.exit('overflow area is full (%d bytes)' % pos)
    ld = ['SECTIONS {']
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        ld.append('  .text.%s 0xFFFFFFFF%08X : { *(.text.%s) }' % (n, ovf.get(n, syms[n][0]) & 0xffffffff, n))
    # data symbols of symbol_addrs.txt that no asm refers to are missing in main.elf: define them for the link
    for line in open('symbol_addrs.txt', encoding='utf8'):
        m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;', line)
        if m and m[1] not in syms:
            ld.append('  %s = 0xFFFFFFFF%08X;' % (m[1], int(m[2], 16)))
    ld.append('  /DISCARD/ : { *(*) }\n}')
    open('build/reimpl/reimpl.ld', 'w').write('\n'.join(ld))
    run([CROSS + 'ld', '-EL', '-T', 'build/reimpl/reimpl.ld', '--just-symbols=' + elf, '-o', 'build/reimpl/reimpl.elf'] + objs)
    data = bytearray(open(binfile, 'rb').read())
    ovf_data = bytearray(pos)
    ovf_info = {}
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        addr, slot = syms[n]
        out = 'build/reimpl/%s.bin' % n
        run([CROSS + 'objcopy', '-O', 'binary', '--only-section=.text.' + n, 'build/reimpl/reimpl.elf', out])
        code = open(out, 'rb').read()
        off = addr - BASE + HDR
        if n in ovf:
            ovf_data[ovf[n] - OVF_BASE:ovf[n] - OVF_BASE + len(code)] = code
            jump = struct.pack('<II', 0x08000000 | ((ovf[n] & 0x0fffffff) >> 2), 0)
            code = jump
            ovf_info[n] = dict(slot=addr, addr=ovf[n], size=len(open(out, 'rb').read()), slot_size=slot)
            print('%-28s 0x%08X  %4d / %4d bytes -> overflow 0x%08X' % (n, addr, ovf_info[n]['size'], slot, ovf[n]))
        else:
            print('%-28s 0x%08X  %4d / %4d bytes' % (n, addr, len(code), slot))
        data[off:off + slot] = code + b'\x00' * (slot - len(code))
    if ovf:
        open('build/main_reimpl.ovf', 'wb').write(ovf_data)
        json.dump(dict(base=OVF_BASE, funcs=ovf_info), open('build/main_reimpl.ovf.json', 'w'), indent=1)
    else:
        for f in ('build/main_reimpl.ovf', 'build/main_reimpl.ovf.json'):
            if os.path.exists(f): os.remove(f)
    open('build/main_reimpl.bin', 'wb').write(data)
    print('wrote build/main_reimpl.bin')


if __name__ == '__main__':
    main()
