#!/usr/bin/env python3
"""Differential test: original asm function vs. its C reimplementation, both run in Unicorn.

For every function in src/reimpl (the files build/reimpl/<name>.bin written by tools/reimpl_build.py)
the same random inputs (arguments, stack, data memory) are fed to the function from build/main.bin
(original asm) and from build/main_reimpl.bin. Every other function of the game is replaced by a stub
that records its call (name and arguments, using the prototypes from include/*.h and src/reimpl/*.c)
and returns a scripted random value, so only the body of the function under test is compared.

Compared: return value, sequence of calls with arguments, bytes written to memory (outside the stack),
callee-saved registers, and whether the run halted / faulted.

Usage (WSL, after `make reimpl`):  python3 tools/difftest.py [-n 3000] [-s SEED] [function ...]
Needs: pip3 install unicorn
"""
import argparse, glob, os, random, re, struct, subprocess, sys
from unicorn import *
from unicorn.mips_const import *

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from difftest_setups import SETUPS, STACK_ARGS

BASE, HDR = 0x80010000, 0x800
RAM_BASE, RAM_SIZE = 0x80000000, 0x200000
SENTINEL = 0x80010000
GP = 0x80069D58
STACK_TOP = 0x801F0000
STACK_LO = STACK_TOP - 0x2000
DATA_LO, DATA_HI = 0x8006A800, 0x80090000     # randomised each test: .bss only; globals in the initialised data are set by the function's setup
NORETURN = {'Core_HaltProgram'}
MASK = {'u8': 0xff, 's8': 0xff, 'u16': 0xffff, 's16': 0xffff}
REG = lambda n: getattr(sys.modules['unicorn.mips_const'], 'UC_MIPS_REG_%d' % n)


VARIADIC = set()


def load_protos():
    protos = {}
    files = glob.glob('include/*.h') + glob.glob('src/reimpl/*.c')
    pat = re.compile(r'^(?:extern\s+)?([A-Za-z_][\w \t\*]*?)[ \t\*]\**\s*([A-Za-z_]\w*)\s*\(([^;{)]*)\)\s*[;{]', re.M)
    for f in files:
        for m in pat.finditer(open(f, encoding='utf8').read()):
            ret, name, params = m[1].strip(), m[2], m[3].strip()
            if ret in ('return', 'else', 'if', 'while', 'for', 'define'): continue
            ps = [] if params in ('', 'void') else [p.strip() for p in params.split(',')]
            types = []
            for p in ps:
                t = re.sub(r'\b\w+\s*(\[\])?$', '', p).strip() if re.search(r'\w+\s*(\[\])?$', p) and ' ' in p.strip() or '*' in p else p
                types.append(t.replace(' ', ''))
            if types and types[-1] == '...':          # variadic: the format string decides how many arguments count
                types = types[:-1] + ['int'] * (4 - len(types) + 1)
                VARIADIC.add(name)
            protos[name] = (ret.replace(' ', ''), types)
    for f in files:
        for m in re.finditer(r'typedef\s+([\w\s\*]+?)\(\s*\*\s*(\w+)\s*\)\s*\(([^)]*)\)\s*;', open(f, encoding='utf8').read()):
            ps = [] if m[3].strip() in ('', 'void') else [x.strip() for x in m[3].split(',')]
            types = [re.sub(r'\w+$', '', x).strip().replace(' ', '') if ' ' in x or '*' in x else x for x in ps]
            protos['@' + m[2]] = (m[1].strip().replace(' ', ''), types)
    return protos


def load_symbols():
    syms = {}
    out = subprocess.run(['mipsel-linux-gnu-nm', '-S', 'build/main.elf'], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3: p = [p[0], '0', p[1], p[2]]       # symbols from SDK objects have no size
        if len(p) == 4 and p[2] in 'Tt':
            a = int(p[0], 16) & 0xffffffff
            if '.' in p[3] and a in syms: continue
            if a not in syms or '.' in syms[a][0]: syms[a] = (p[3], int(p[1], 16))
    return syms


def load_all_symbols():
    out = subprocess.run(['mipsel-linux-gnu-nm', 'build/main.elf'], capture_output=True, text=True, check=True).stdout
    sym = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3 and '.' not in p[2]:
            sym[p[2]] = int(p[0], 16) & 0xffffffff
    return sym


def cstr(uc, addr, limit=256):
    try:
        raw = bytes(uc.mem_read(addr & 0x1fffffff, limit))
    except UcError:
        return b''
    return raw.split(bytes([0]))[0]


def _strcmp(m, a, n=None):
    x, y = cstr(m.uc, a[0]), cstr(m.uc, a[1])
    if n is not None: x, y = x[:n], y[:n]
    m.uc.reg_write(REG(2), (x > y) - (x < y) & 0xffffffff)


def _strcpy(m, a):
    m.uc.mem_write(a[0] & 0x1fffffff, cstr(m.uc, a[1]) + bytes([0]))
    m.uc.reg_write(REG(2), a[0])


# libc functions that the game reaches through BIOS calls cannot run in the emulator: done natively.
NATIVE = {'strcmp': _strcmp, 'strncmp': lambda m, a: _strcmp(m, a, a[2]), 'strcpy': _strcpy}
# small pure game functions that are executed for real instead of being stubbed
REAL_FUNCS = {'Core_SwapUint', 'Core_CopyUint'}


class Ctx:
    """What a per-function setup (tools/difftest_setups.py) can use to prepare the test state."""
    def __init__(self, ram, rng, args, sym, protos):
        self.ram, self.rng, self.args, self.sym, self.protos = ram, rng, args, sym, protos
        self.rets = {}     # stub name -> function(machine) giving its return value

    def w32(self, addr, val): struct.pack_into('<I', self.ram, addr - RAM_BASE, val & 0xffffffff)
    def w16(self, addr, val): struct.pack_into('<H', self.ram, addr - RAM_BASE, val & 0xffff)
    def w32be(self, addr, val): struct.pack_into('>I', self.ram, addr - RAM_BASE, val & 0xffffffff)
    def wbytes(self, addr, data): self.ram[addr - RAM_BASE:addr - RAM_BASE + len(data)] = data
    def w8(self, addr, val): self.ram[addr - RAM_BASE] = val & 0xff
    def r32(self, addr): return struct.unpack_from('<I', self.ram, addr - RAM_BASE)[0]
    def cb(self, typ): return cb_addr(self.protos, typ)
    def scratch(self, n):
        """Return the address of an n-byte area for objects built by the setup (re-used per run)."""
        a = 0x80078000 + getattr(self, '_next', 0)
        self._next = getattr(self, '_next', 0) + ((n + 15) & ~15)
        return a


class Machine:
    def __init__(self, image, stubs, protos, seed, ram_init, rets=None):
        self.rets = rets or {}
        self.uc = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 + UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(0, RAM_SIZE)
        self.uc.mem_write(0, ram_init)
        self.trace, self.halted, self.fault = [], False, None
        self.stubs, self.protos = stubs, protos
        self.rng = random.Random(seed ^ 0x5eed)
        for a in stubs:
            self.uc.mem_write(a & 0x1fffffff, struct.pack('<II', 0x03e00008, 0))   # jr ra ; nop
        self.uc.hook_add(UC_HOOK_CODE, self.on_code)

    def reg(self, n): return self.uc.reg_read(REG(n))

    def on_code(self, uc, addr, size, _):
        self.last_pc = addr
        if addr == SENTINEL:
            uc.emu_stop(); return
        name = self.stubs.get(addr)
        if name is None: return
        ret, types = self.protos[name]
        sp = self.reg(29)
        args = []
        for i, t in enumerate(types):
            v = self.reg(4 + i) if i < 4 else struct.unpack('<I', uc.mem_read((sp + 16 + 4 * (i - 4)) & 0x1fffffff, 4))[0]
            args.append(v & MASK.get(t, 0xffffffff))
        if name in VARIADIC and args:
            try:
                f = bytes(uc.mem_read(self.reg(4) & 0x1fffffff, 80)).split(bytes([0]))[0]
                n = 1 + len(re.findall(rb'%[^%]', f.replace(b'%%', b'')))
                args = args[:max(1, min(n, 4))]
            except UcError:
                pass
        raw = [self.reg(4 + i) for i in range(4)]
        nbytes = STACK_ARGS.get(name, {})
        args = [(('stk', bytes(uc.mem_read(v & 0x1fffffff, nbytes[i])) if i in nbytes else ('stk', cstr(uc, v, 8)))
                 if STACK_LO <= v < STACK_TOP else v) for i, v in enumerate(args)]
        self.trace.append((name, tuple(args)))
        if name in NATIVE:
            NATIVE[name](self, raw)
            return
        if name in NORETURN:
            self.halted = True; uc.emu_stop(); return
        r = self.rng.random()
        if name in self.rets:
            uc.reg_write(REG(2), self.rets[name](self) & 0xffffffff)
            return
        uc.reg_write(REG(2), 0 if r < 0.35 else self.rng.choice([1, 2, 0xff, 0x100]) if r < 0.6 else self.rng.getrandbits(32))


def mixed_word(rng):
    r = rng.random()
    if r < 0.40: return 0
    if r < 0.60: return rng.randrange(0, 256)
    if r < 0.80: return (0x80061000 + rng.randrange(0, 0x28000)) & ~3
    return rng.getrandbits(32)


def arg_value(rng):
    r = rng.random()
    if r < 0.5: return rng.choice([0, 1, 2, 3, 4, 0x7f, 0x80, 0xff, 0x100, 0xffff, 0x10000, 0x7fffffff, 0x80000000, 0xffffffff, 0xffffff80])
    return rng.getrandbits(32)


CB_BASE = 0x80010100            # one stub per function-pointer typedef, in the (zeroed) overlay load area


def cb_addr(protos, typ):
    names = sorted(k for k in protos if k.startswith('@'))
    return CB_BASE + 0x10 * names.index('@' + typ)


def init_ilist(ram, ptr, rng):
    """IList: u8 b0,b1,count,cursor; u8 *slots"""
    o = ptr - RAM_BASE
    count = rng.choice([0, 1, 2, 3, 4, 5, 8, 20, 255])
    ram[o:o + 4] = bytes([rng.getrandbits(8), rng.getrandbits(8), count, rng.choice([0, 1, 2, count, (count + 1) & 0xff, 254, 255, rng.getrandbits(8)])])
    ram[o + 4:o + 8] = struct.pack('<I', 0x80062000 + (rng.randrange(0, 0x1000) & ~3))


POINTEE_INIT = {'IList*': init_ilist}


def make_args(proto, ram, rng, protos):
    args = []
    for t in proto[1]:
        if ('@' + t) in protos:
            args.append(cb_addr(protos, t))
        elif t.endswith('*'):
            ptr = 0 if rng.random() < 0.08 else 0x80062000 + (rng.randrange(0, 0x1c000) & ~3)
            if ptr and t in POINTEE_INIT: POINTEE_INIT[t](ram, ptr, rng)
            args.append(ptr)
        else:
            args.append(arg_value(rng))
    return args


def run_once(image, stubs, protos, fn_addr, seed, proto, name=None, sym=None):
    rng = random.Random(seed)
    ram = bytearray(RAM_SIZE)
    ram[BASE - RAM_BASE:BASE - RAM_BASE + len(image) - HDR] = image[HDR:]
    for a in range(DATA_LO - RAM_BASE, DATA_HI - RAM_BASE, 4):
        ram[a:a + 4] = struct.pack('<I', mixed_word(rng))
    sp = STACK_TOP - 0x100
    for a in range(sp - 0x400 - RAM_BASE, STACK_TOP - RAM_BASE, 4):
        ram[a:a + 4] = struct.pack('<I', rng.getrandbits(32))
    args = make_args(proto, ram, rng, protos)
    ctx = Ctx(ram, rng, args, sym, protos)
    if name in SETUPS:
        SETUPS[name](ctx)
    saved = [rng.getrandbits(32) for _ in range(12)]   # s0-s7, (gp), fp
    saved[8] = GP
    m = Machine(image, stubs, protos, seed, bytes(ram), ctx.rets)
    uc = m.uc
    for i, v in enumerate(args):
        if i < 4: uc.reg_write(REG(4 + i), v)
        else: uc.mem_write((sp + 16 + 4 * (i - 4)) & 0x1fffffff, struct.pack('<I', v))
    uc.reg_write(REG(29), sp)
    uc.reg_write(REG(31), SENTINEL)
    for i, r in enumerate([16, 17, 18, 19, 20, 21, 22, 23, 28, 30]):
        uc.reg_write(REG(r), saved[i])
    before = bytes(uc.mem_read(0, RAM_SIZE))     # after the stubs were written into the code
    try:
        uc.emu_start(fn_addr, 0, count=200000)
    except UcError as e:
        m.fault = str(e)
    after = bytes(uc.mem_read(0, RAM_SIZE))
    lo, hi = sp - 0x1000 - RAM_BASE, STACK_TOP - RAM_BASE
    diff = {}
    for off in range(0, RAM_SIZE, 4096):
        if before[off:off + 4096] != after[off:off + 4096]:
            for i in range(off, off + 4096):
                if before[i] != after[i] and not (lo <= i < hi): diff[RAM_BASE + i] = after[i]
    keep = tuple(m.reg(r) for r in [16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30])
    rmask = MASK.get(proto[0], 0xffffffff)
    result = None if proto[0] == 'void' or m.halted or m.fault else m.reg(2) & rmask
    return dict(faultmsg=m.fault, last_pc=getattr(m, 'last_pc', 0), args=args, ret=result, trace=m.trace, halted=m.halted, fault=bool(m.fault), diff=diff, regs=keep,
                regs_ok=keep == tuple(saved[:8] + [saved[8], sp, saved[9]]) or m.halted or bool(m.fault))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('functions', nargs='*')
    ap.add_argument('-n', type=int, default=3000)
    ap.add_argument('-s', type=int, default=1)
    a = ap.parse_args()
    protos = load_protos()
    syms = load_symbols()
    byname = {n: ad for ad, (n, sz) in syms.items()}
    sym = load_all_symbols()
    names = a.functions or sorted(os.path.basename(f)[:-4] for f in glob.glob('build/reimpl/*.bin') if not f.endswith('main_reimpl.bin'))
    orig = open('build/main.bin', 'rb').read()
    new = open('build/main_reimpl.bin', 'rb').read()
    bad = 0
    for n in names:
        if n not in protos:
            print('%-28s no prototype found in include/*.h or src/reimpl/*.c' % n); bad += 1; continue
        addr = byname[n]
        stubs = {}
        for k in list(protos):
            if k.startswith('@'):
                stubs[cb_addr(protos, k[1:])] = k[1:]
                protos[k[1:]] = protos[k]
        for ad, (sn, sz) in syms.items():
            if ad == addr or sn in ('start',) or sn in REAL_FUNCS: continue
            if sn not in protos:
                continue
            stubs[ad] = sn
        # a stub must have a prototype; calling an unknown function would be an unstubbed real call
        fails = 0; halted = faults = 0; fault_kinds = {}
        for t in range(a.n):
            seed = a.s * 1000003 + t
            ra = run_once(orig, stubs, protos, addr, seed, protos[n], n, sym)
            rb = run_once(new, stubs, protos, addr, seed, protos[n], n, sym)
            halted += ra['halted']; faults += ra['fault']
            if ra['fault']:
                kk = '%s @%08X' % (ra['faultmsg'][:40], ra['last_pc'])
                fault_kinds[kk] = fault_kinds.get(kk, 0) + 1
            probs = [k for k in ('ret', 'trace', 'halted', 'fault', 'diff', 'regs_ok') if ra[k] != rb[k]]
            if rb['regs_ok'] is False and 'regs_ok' not in probs: probs.append('regs_ok(new)')
            if probs:
                fails += 1
                if fails <= 3:
                    print('  MISMATCH %s seed=%d fields=%s args=%s' % (n, seed, probs, [hex(x) for x in ra['args']]))
                    for k in probs[:2]:
                        ka = k.split('(')[0]
                        if ka == 'diff':
                            keys = sorted(set(ra['diff']) | set(rb['diff']))
                            bad_keys = [x for x in keys if ra['diff'].get(x) != rb['diff'].get(x)][:12]
                            for x in bad_keys:
                                print('    mem 0x%08X: orig %s new %s' % (x, ra['diff'].get(x), rb['diff'].get(x)))
                            continue
                        print('    orig %s: %s' % (k, str(ra.get(ka))[:300]))
                        print('    new  %s: %s' % (k, str(rb.get(ka))[:300]))
        print('%-28s %s  (%d runs, %d halted, %d faults)' % (n, 'OK' if not fails else 'FAIL x%d' % fails, a.n, halted, faults))
        if fault_kinds: print('    fault kinds (original):', fault_kinds)
        bad += bool(fails)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
