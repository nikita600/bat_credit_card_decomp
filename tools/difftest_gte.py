"""GTE (COP2) support for tools/difftest.py. Unicorn has no COP2, so every COP2 instruction of the code under test is
replaced by an access to a word of a magic area, an MMIO region whose callbacks carry the instruction out on the software
GTE of the PC port (platform/pc/src/graphics/gte.c, built for the host). A load / store replaces an instruction one for one,
so it also works in a branch delay slot (a memory hook
would not: from a delay slot it makes Unicorn run the first instruction of the branch target twice; MMIO does not).

    mfc2 / cfc2 rt      ->  lw rt, magic      the read callback returns the value
    mtc2 / ctc2 rt      ->  sw rt, magic      the write callback gets the value
    command             ->  sw $0, magic
    lwc2 / swc2 r, i(b) ->  sw b, magic       the write callback gets the base address and moves the word itself
"""
import ctypes, os, random, struct, subprocess

MAGIC_LO, MAGIC_HI = 0x6000, 0x8000          # physical; below the EXE, nothing else uses it
SOURCES = ['tools/gte_host.c', 'platform/pc/src/graphics/gte.c', 'include/gte.h']
LIB = 'build/gte_host.so'
_lib = None


def lib():
    global _lib
    if _lib is None:
        if not os.path.exists(LIB) or any(os.path.getmtime(s) > os.path.getmtime(LIB) for s in SOURCES):
            tmp = '%s.%d' % (LIB, os.getpid())      # several workers may build it at once: replace atomically
            subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-DPLATFORM_PC', '-Iinclude', '-o', tmp, 'tools/gte_host.c', '-lm'], check=True)
            os.replace(tmp, LIB)
        _lib = ctypes.CDLL(os.path.abspath(LIB))
        for name in ('Gte_Mfc2', 'Host_Cfc2'):
            getattr(_lib, name).restype = ctypes.c_uint32
        _lib.Gte_Mtc2.argtypes = _lib.Gte_Ctc2.argtypes = [ctypes.c_int, ctypes.c_uint32]
        _lib.Gte_Command.argtypes = [ctypes.c_uint32]
    return _lib


def source_hash_parts():
    return [open(s, 'rb').read() for s in SOURCES + ['tools/difftest_gte.py']]


def is_cop2(w):
    op = w >> 26
    if op in (0x32, 0x3A): return True
    return op == 0x12 and (w & 0x02000000 != 0 or ((w >> 21) & 31) in (0, 2, 4, 6) and w & 0x7FF == 0)


def patch(ram, ranges):
    """Replaces the COP2 instructions in the code ranges [(physical start, end)] of `ram`; returns {magic address: word}."""
    sites = {}
    for st, en in ranges:
        for off in range(st & ~3, min(en, len(ram)) - 3, 4):
            w = struct.unpack_from('<I', ram, off)[0]
            if not is_cop2(w): continue
            a = MAGIC_LO + 4 * len(sites)
            assert a < MAGIC_HI, 'too many COP2 instructions'
            op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
            if op in (0x32, 0x3A): new = 0xAC000000 | (rs << 16) | a            # sw base, a
            elif w & 0x02000000: new = 0xAC000000 | a                           # command: sw $0, a
            elif rs in (0, 2): new = 0x8C000000 | (rt << 16) | a                # mfc2 / cfc2: lw rt, a
            else: new = 0xAC000000 | (rt << 16) | a                             # mtc2 / ctc2: sw rt, a
            struct.pack_into('<I', ram, off, new)
            sites[a] = w
    return sites


def initial_state(seed):
    """Random but usable registers: a rotation near the identity, a camera in front of the origin."""
    rng = random.Random(seed ^ 0x67E)
    regs = [rng.getrandbits(32) for _ in range(32)] + [0] * 32
    c = regs
    pair = lambda lo, hi: (lo & 0xFFFF) | ((hi & 0xFFFF) << 16)
    small = lambda: rng.randrange(-0x300, 0x300)
    one = lambda: 0x1000 + small()
    for base in (32, 40, 48):                               # rotation, light and colour matrix
        c[base + 0] = pair(one(), small())
        c[base + 1] = pair(small(), small())
        c[base + 2] = pair(one(), small())
        c[base + 3] = pair(small(), small())
        c[base + 4] = one()
    c[32 + 5] = rng.randrange(-0x100, 0x100) & 0xFFFFFFFF   # TRX, TRY, TRZ
    c[32 + 6] = rng.randrange(-0x100, 0x100) & 0xFFFFFFFF
    c[32 + 7] = rng.choice([0x80, 0x180, 0x280, 0x380, 0x500, 0x700, 0x1000])
    for n in (13, 14, 15, 21, 22, 23):                      # background and far colour
        c[32 + n] = rng.randrange(0x1000)
    c[32 + 24], c[32 + 25] = 160 << 16, 120 << 16           # OFX, OFY
    c[32 + 26] = 0x200                                      # H
    c[32 + 27], c[32 + 28] = rng.randrange(-0x2000, 0x2000) & 0xFFFFFFFF, rng.randrange(0x2000000)
    c[32 + 29], c[32 + 30] = 0x555, 0x400
    return regs


class Gte:
    """The GTE of one emulated run."""

    def __init__(self, machine, sites, seed):
        self.m, self.sites = machine, sites
        self.lib = lib()
        # a setup may give the registers itself (rets['@gte'])
        self.lib.Host_SetState((ctypes.c_uint32 * 64)(*(machine.rets.get('@gte') or initial_state(seed))))

    def state(self):
        regs = (ctypes.c_uint32 * 64)()
        self.lib.Host_GetState(regs)
        return tuple(regs)

    def read(self, uc, offset, size, _):
        w = self.sites.get(MAGIC_LO + offset)
        if w is None: return 0
        rs, rd = (w >> 21) & 31, (w >> 11) & 31
        return (self.lib.Gte_Mfc2(rd) if rs == 0 else self.lib.Host_Cfc2(rd)) & 0xFFFFFFFF

    def write(self, uc, offset, size, value, _):
        w = self.sites.get(MAGIC_LO + offset)
        if w is None: return
        L = self.lib
        op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        value &= 0xFFFFFFFF
        if op in (0x32, 0x3A):
            ea = (value + ((w & 0xFFFF) - ((w & 0x8000) << 1))) & 0xFFFFFFFF
            phys = ea & 0x1FFFFFFF
            if 0x1F800000 <= phys <= 0x1F800FFC: buf, off = self.m.scratch, phys - 0x1F800000
            elif phys <= 0x1FFFFC: buf, off = self.m.ram, phys
            else: buf = None
            if buf is None or ea & 3:
                self.m.fault = 'bad COP2 address'
                uc.emu_stop(); return
            if op == 0x32: L.Gte_Mtc2(rt, struct.unpack_from('<I', buf, off)[0])
            else: struct.pack_into('<I', buf, off, L.Gte_Mfc2(rt))
        elif w & 0x02000000:
            self.m.trace.append(('cop2', (w & 0x1FFFFFF,)))
            L.Gte_Command(w)
        elif rs == 4:
            L.Gte_Mtc2(rd, value)
        else:
            L.Gte_Ctc2(rd, value)
