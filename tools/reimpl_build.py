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

Usage: tools/reimpl_build.py [module]      module = main (default), ovl1 ... ovl6 (see tools/modules.py)
Output: build/<module>_reimpl.bin (+ .ovf, .ovf.json when something overflows)

Overlays: the C files of an overlay live in src/reimpl/<module>/*.c and are linked at the addresses of the overlay's
own asm functions (symbols of build/<module>.elf, which also knows the EXE functions the overlay calls). An overlay
image has no file header and is loaded at the base given in config/<module>.yaml. Names that only the EXE
(config/symbols/symbol_addrs.txt) or the overlay (config/symbols/symbol_addrs_<module>.txt) define without any asm reference are added to the link.
"""
import glob, json, os, re, struct, subprocess, sys, shutil

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from modules import Module

CROSS = 'mipsel-linux-gnu-'
# -G0: no $gp relative addressing. The C code also runs inside interrupt callbacks, where $gp belongs to whatever was
# interrupted (with -G8 the pad read as all buttons held); difftest cannot see that, it always sets $gp correctly.
CFLAGS = ['-EL', '-march=r3000', '-mabi=32', '-mfp32', '-msoft-float', '-mno-abicalls', '-fno-pic',
          '-G0', '-Os', '-fno-move-loop-invariants', '-DPLATFORM_PS1', '-ffreestanding', '-fno-builtin', '-fno-stack-protector', '-ffunction-sections',
          '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-mno-check-zero-division',
          '-Wall', '-Wextra', '-Wno-unused-parameter', '-Iinclude']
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


def prepare(mod, *, hardware=False):
    os.makedirs(mod.objdir, exist_ok=True)
    elf, binfile = mod.elf, mod.orig
    # stale per-function files of removed functions would be picked up by difftest
    for f in glob.glob(mod.objdir + '/*.bin'):
        os.remove(f)
    syms = {}
    for line in run([CROSS + 'nm', '-S', elf]).splitlines():
        p = line.split()
        if len(p) == 4:
            syms.setdefault(p[3], (int(p[0], 16) & 0xffffffff, int(p[1], 16)))
    if hardware and mod.name == 'ovl3':
        # Its first word is a header. The resident descriptor enters at byte 4.
        name = 'EmptyOverlay3Handler'
        if syms.get(name) == (mod.base, 12):
            with open(binfile, 'rb') as f:
                if f.read(4) != struct.pack('<I', 6):
                    sys.exit('unexpected OVERLAY3 header')
            syms[name] = (mod.base + 4, 8)
    objs = []
    funcs = {}   # name -> source object
    sizes = {}
    for c in mod.sources():
        o = mod.objdir + '/' + os.path.basename(c)[:-2] + '.o'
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
        sys.exit('no functions found in C sources for ' + mod.name)
    lo, hi = mod.base, mod.base + len(open(binfile, 'rb').read()) - mod.hdr
    for n in funcs:
        if n in syms and not lo <= syms[n][0] < hi:
            sys.exit('function %s is at 0x%08X, outside the image of %s (0x%08X-0x%08X): it belongs to another module' % (n, syms[n][0], mod.name, lo, hi))
        if n not in syms:
            sys.exit('function %s is not a symbol of %s (add it to config/symbols/symbol_addrs.txt)' % (n, elf))
    return syms, objs, funcs, sizes


def overflow_plan(prepared):
    syms, _, funcs, sizes = prepared
    # functions that do not fit their slot go to the overflow area (16 byte aligned, in address order)
    ovf = {}                  # name -> overflow address
    pos = 0
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        slot = syms[n][1]
        if sizes[n] > slot:
            if slot < 8:
                sys.exit('%s: reimplementation is %d bytes, slot is %d (too small for a jump)' % (n, sizes[n], slot))
            ovf[n] = pos
            pos += (sizes[n] + 15) & ~15
    if pos > OVF_MAX:
        sys.exit('overflow area is full (%d bytes)' % pos)
    return ovf, pos


def check_stack_switches(elf):
    """Code between the two SetSp calls of PLAT_STACK_ENTER / LEAVE runs on the scratchpad stack, which the compiler does
    not know: it must not read back anything from its frame there (a sibling call restoring ra before the second SetSp
    crashed the game; difftest cannot see it, SetSp is a stub there)."""
    name, inside, pending, bad = None, False, 0, []
    for line in run([CROSS + 'objdump', '-d', '--no-show-raw-insn', elf]).splitlines():
        label = re.match(r'[0-9a-f]+ <\.text\.(\w+)>:', line)
        if label:
            if inside:
                bad.append(name + ': the stack is not switched back')
            name, inside, pending = label[1], False, 0
            continue
        parts = line.split('\t')
        if len(parts) < 2:
            continue
        op, args = parts[1].strip(), parts[2] if len(parts) > 2 else ''
        if inside and op.startswith('l') and args.endswith('(sp)'):
            bad.append('%s: %s %s on the switched stack' % (name, op, args))
        if pending:                         # the delay slot of SetSp still runs on the old stack pointer
            inside, pending = not inside, 0
        if op in ('jal', 'j') and args.endswith('<SetSp>'):
            if op == 'j':
                bad.append(name + ': SetSp as a sibling call')
            pending = 1
    if bad:
        sys.exit('stack switch check failed (use -fno-optimize-sibling-calls): ' + '; '.join(bad))


def build(mod, prepared, overflow_base=OVF_BASE):
    syms, objs, funcs, _ = prepared
    elf, binfile = mod.elf, mod.orig
    offsets, pos = overflow_plan(prepared)
    ovf = {name: overflow_base + offset for name, offset in offsets.items()}
    ld = ['SECTIONS {']
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        ld.append('  .text.%s 0xFFFFFFFF%08X : { *(.text.%s) }' % (n, ovf.get(n, syms[n][0]) & 0xffffffff, n))
    # data symbols of config/symbols/symbol_addrs.txt that no asm refers to are missing in main.elf: define them for the link
    defined = set(syms)
    # (names of the other modules too: the code calls functions of another module by name, splat only knows addresses)
    all_sym = list(mod.symbol_files) + [f for f in sorted(glob.glob('config/symbols/symbol_addrs*.txt')) if f not in mod.symbol_files]
    for sf in all_sym:
        for line in open(sf, encoding='utf8'):
            m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;', line)
            if m and m[1] not in defined:
                defined.add(m[1])
                ld.append('  %s = 0xFFFFFFFF%08X;' % (m[1], int(m[2], 16)))
    ld.append('  /DISCARD/ : { *(*) }\n}')
    open(mod.objdir + '/reimpl.ld', 'w').write('\n'.join(ld))
    run([CROSS + 'ld', '-EL', '-T', mod.objdir + '/reimpl.ld', '--just-symbols=' + elf, '-o', mod.objdir + '/reimpl.elf'] + objs)
    check_stack_switches(mod.objdir + '/reimpl.elf')
    data = bytearray(open(binfile, 'rb').read())
    ovf_data = bytearray(pos)
    ovf_info = {}
    for n in sorted(funcs, key=lambda n: syms[n][0]):
        addr, slot = syms[n]
        out = '%s/%s.bin' % (mod.objdir, n)
        run([CROSS + 'objcopy', '-O', 'binary', '--only-section=.text.' + n, mod.objdir + '/reimpl.elf', out])
        code = open(out, 'rb').read()
        off = mod.offset(addr)
        if n in ovf:
            ovf_data[offsets[n]:offsets[n] + len(code)] = code
            jump = struct.pack('<II', 0x08000000 | ((ovf[n] & 0x0fffffff) >> 2), 0)
            code = jump
            ovf_info[n] = dict(slot=addr, addr=ovf[n], size=len(open(out, 'rb').read()), slot_size=slot)
            print('%-28s 0x%08X  %4d / %4d bytes -> overflow 0x%08X' % (n, addr, ovf_info[n]['size'], slot, ovf[n]))
        else:
            print('%-28s 0x%08X  %4d / %4d bytes' % (n, addr, len(code), slot))
        data[off:off + slot] = code + b'\x00' * (slot - len(code))
    if ovf:
        open(mod.out + '.ovf', 'wb').write(ovf_data)
        json.dump(dict(base=overflow_base, funcs=ovf_info), open(mod.out + '.ovf.json', 'w'), indent=1)
    else:
        for f in (mod.out + '.ovf', mod.out + '.ovf.json'):
            if os.path.exists(f): os.remove(f)
    open(mod.out + '.bin', 'wb').write(data)
    print('wrote ' + mod.out + '.bin')


if __name__ == '__main__':
    module = Module(sys.argv[1] if len(sys.argv) > 1 else 'main')
    build(module, prepare(module))
