#!/usr/bin/env python3
"""Differential test: original asm function vs. its C reimplementation, both run in Unicorn.

For every function in src/reimpl (the files build/reimpl/<name>.bin written by tools/reimpl_build.py)
the same random inputs (arguments, stack, data memory) are fed to the function from build/main.bin
(original asm) and from build/main_reimpl.bin. Every other function of the game is replaced by a stub
that records its call (name and arguments, using the prototypes from include/*.h and src/reimpl/*.c)
and returns a scripted random value, so only the body of the function under test is compared.

Compared: return value, sequence of calls with arguments, bytes written to memory (outside the stack),
callee-saved registers, and whether the run halted / faulted.

Usage (WSL, after `make reimpl`):  python3 tools/difftest.py [-m MODULE] [-n 3000] [-s SEED] [-j JOBS] [function ...]
Needs: pip3 install unicorn

Overlays (-m ovl1 ... ovl6, after `make reimpl-ovlN`): the RAM holds the original EXE with the overlay loaded at its
base on top; the function under test comes from the overlay image (build/ovlN.bin or build/ovlN_reimpl.bin), every
other function (EXE and overlay) is stubbed. The random data area stops below an overlay that is loaded inside it.
"""
import argparse, ctypes, glob, hashlib, inspect, json, multiprocessing, os, random, re, struct, subprocess, sys
from unicorn import *
from unicorn.mips_const import *

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from difftest_cases.registry import SETUPS, STACK_ARGS, DEEP_ARGS, DEEP_STACK, REAL_FOR
import difftest_gte
from modules import Module, MAIN_BASE, MAIN_HDR

BASE, HDR = MAIN_BASE, MAIN_HDR                # of the module under test, see set_module()
MOD = None
RAM_BASE, RAM_SIZE = 0x80000000, 0x200000
SCRATCH = 0x1F800000                            # the 1 KB scratchpad (mapped as one page)
SENTINEL = 0x80010000
GP = 0x80069D58
STACK_TOP = 0x801F0000
STACK_LO = STACK_TOP - 0x2000
TRAMP = 0x801FC000                              # stub trampolines (see Stubs); free RAM above the stack
DATA_LO, DATA_HI = 0x8006A800, 0x80090000     # randomised each test: .bss only; globals in the initialised data are set by the function's setup
DATA_HI_MAIN = DATA_HI
NORETURN = {'HaltProgram', 'HaltHookFn'}
MASK = {'u8': 0xff, 's8': 0xff, 'u16': 0xffff, 's16': 0xffff}
REG = lambda n: getattr(sys.modules['unicorn.mips_const'], 'UC_MIPS_REG_%d' % n)


VARIADIC = {}                 # name -> index of the format string argument


def load_protos():
    protos = {}
    files = glob.glob('include/**/*.h', recursive=True) + glob.glob('src/reimpl/**/*.c', recursive=True)
    pat = re.compile(r'^(?:extern\s+)?([A-Za-z_][\w \t\*]*?[ \t\*])([A-Za-z_]\w*)\s*\(([^;{)]*)\)\s*[;{]', re.M)     # group 1 keeps the stars of a pointer return type
    fnparam = re.compile(r'\b\w+[ \t\*]*\(\s*\*\s*(\w+)\s*\)\s*\([^()]*\)(?=\s*[,)])')   # a function pointer parameter, as 'void *name'
    for f in files:
        for m in pat.finditer(fnparam.sub(r'void *\1', open(f, encoding='utf8').read())):
            ret, name, params = m[1].strip(), m[2], m[3].strip()
            if ret in ('return', 'else', 'if', 'while', 'for', 'define'): continue
            ps = [] if params in ('', 'void') else [p.strip() for p in params.split(',')]
            types = []
            for p in ps:
                t = re.sub(r'\b\w+\s*(\[\])?$', '', p).strip() if re.search(r'\w+\s*(\[\])?$', p) and ' ' in p.strip() or '*' in p else p
                types.append(t.replace(' ', ''))
            if types and types[-1] == '...':          # variadic: the format string decides how many arguments count
                VARIADIC[name] = len(types) - 2
                types = types[:-1] + ['int'] * (4 - len(types) + 1)
            protos[name] = (ret.replace(' ', ''), types)
    for f in files:
        for m in re.finditer(r'typedef\s+([\w\s\*]+?)\(\s*\*\s*(\w+)\s*\)\s*\(([^)]*)\)\s*;', open(f, encoding='utf8').read()):
            ps = [] if m[3].strip() in ('', 'void') else [x.strip() for x in m[3].split(',')]
            types = [re.sub(r'\w+$', '', x).strip().replace(' ', '') if ' ' in x or '*' in x else x for x in ps]
            protos['@' + m[2]] = (m[1].strip().replace(' ', ''), types)
    return protos


LINKER_LABEL = re.compile(r'_(RODATA|TEXT|DATA|BSS|ROM)_(START|END)$|_VRAM(_END)?$|_SIZE$')


def nm_functions(elf):
    syms = {}
    out = subprocess.run(['mipsel-linux-gnu-nm', '-S', elf], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3: p = [p[0], '0', p[1], p[2]]       # symbols from SDK objects have no size
        if len(p) == 4 and LINKER_LABEL.search(p[3]): continue
        if len(p) == 4 and (p[2] in 'Tt' or (p[2] == 'A' and int(p[0], 16) >= MAIN_BASE)):   # 'A': overlay functions known only by address
            a = int(p[0], 16) & 0xffffffff
            if '.' in p[3] and a in syms: continue
            if a not in syms or '.' in syms[a][0]: syms[a] = (p[3], int(p[1], 16))
    return syms


def _apply_foreign_names(syms):
    """splat names the overlay functions that EXE asm calls by address only (func_<addr>); the C code uses the names of the
    symbol_addrs file of the overlay, so give those addresses their real names."""
    for sf in sorted(glob.glob('config/symbols/symbol_addrs*.txt')):
        for line in open(sf, encoding='utf8'):
            m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;.*type:func', line)
            if m and int(m[2], 16) in syms and syms[int(m[2], 16)][0] != m[1] and syms[int(m[2], 16)][0].startswith(('func_', 'D_')):
                syms[int(m[2], 16)] = (m[1], syms[int(m[2], 16)][1])
    return syms


# Overlays call into the overlay loaded next to them (the original through the function table at its head, the C by name):
# those functions replace whatever the EXE has at their addresses, so both sides reach the same stub.
NEIGHBOURS = {'ovl1': ['ovl6'], 'ovl2': ['ovl5'], 'ovl5': ['ovl6', 'ovl4']}


def load_symbols():
    syms = _apply_foreign_names(_load_symbols())
    for other in NEIGHBOURS.get(MOD.name, []):
        path = 'config/symbols/symbol_addrs_%s.txt' % other
        for m in re.finditer(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;.*type:func', open(path, encoding='utf8').read(), re.M):
            syms[int(m[2], 16)] = (m[1], 0)
    return syms


def _load_symbols():
    """address -> (name, size) of every function the emulation can call. For an overlay: the EXE functions outside
    the overlay image (the overlay replaces whatever the EXE has there) plus the overlay's own functions."""
    syms = nm_functions('build/main.elf')
    if MOD.is_main:
        return syms
    lo, hi = MOD.base, MOD.base + os.path.getsize(MOD.orig) - MOD.hdr
    syms = {a: v for a, v in syms.items() if not lo <= a < hi}
    for a, v in nm_functions(MOD.elf).items():       # also knows the EXE names the overlay refers to
        if lo <= a < hi or a not in syms: syms[a] = v
    return syms


def load_all_symbols():
    sym = {}
    for elf in ['build/main.elf'] + ([] if MOD.is_main else [MOD.elf]):
        out = subprocess.run(['mipsel-linux-gnu-nm', elf], capture_output=True, text=True, check=True).stdout
        for line in out.splitlines():
            p = line.split()
            if len(p) == 3 and '.' not in p[2]:
                sym.setdefault(p[2], int(p[0], 16) & 0xffffffff)
    # names of other modules (EXE code uses overlay data / functions by name; splat only knows their addresses)
    for sf in sorted(glob.glob('config/symbols/symbol_addrs*.txt')):
        for line in open(sf, encoding='utf8'):
            m = re.match(r'(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;', line)
            if m:
                sym.setdefault(m[1], int(m[2], 16))
    # old names of the rename map (setups may build keys like 'D_800D' + suffix)
    try:
        import csv
        with open('config/layout/rename_map.tsv', encoding='utf8', newline='') as fh:
            for r in csv.DictReader(fh, delimiter='	'):
                if r['kind'] in ('data', 'func') and r['address'].startswith('0x'):
                    sym.setdefault(r['old_name'], int(r['address'], 16))
    except OSError:
        pass
    return sym


def set_module(name):
    """Select the module under test (main / ovlN): load address, header size and the free RAM spots around it."""
    global MOD, BASE, HDR, CB_BASE, DATA_HI
    MOD = Module(name)
    BASE, HDR = MOD.base, MOD.hdr
    if not MOD.is_main:
        CB_BASE = 0x801F8000                        # the overlay area is not free any more (below the trampolines at TRAMP)
        if DATA_LO < BASE < DATA_HI_MAIN:           # an overlay inside the random data area: keep its image intact
            DATA_HI = BASE
    return MOD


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


def _strlen(m, a):
    m.uc.reg_write(REG(2), len(cstr(m.uc, a[0], 0x400)))


def _sprintf(m, a):
    fmt, vals = cstr(m.uc, a[1], 80), list(a[2:])
    def one(mt):
        v = vals.pop(0) if vals else 0
        conv = mt[2]
        if conv == b'c': return bytes([v & 0xff])
        if conv == b's': return cstr(m.uc, v, 40)
        v = v - (1 << 32) if conv == b'd' and v & 0x80000000 else v
        return (b'%' + mt[1] + b'd') % v
    out = re.sub(rb'%([-0-9]*)([cdsu])', one, fmt) + bytes([0])
    m.uc.mem_write(a[0] & 0x1fffffff, out)
    m.uc.reg_write(REG(2), len(out) - 1)


# libc functions that the game reaches through BIOS calls cannot run in the emulator: done natively.
def _tolower(m, a):
    c = a[0] if a[0] < 0x80000000 else a[0] - (1 << 32)
    m.uc.reg_write(REG(2), (c + 32 if 65 <= c <= 90 else c) & 0xffffffff)


def _quad_out(m, a):
    """QueueTexturedQuad(&out, ...): stores a primitive pointer (or NULL) into *out, as the real function does."""
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<I', m.rng.choice([0, 0x800F0000])))


def _text_size(m, a):
    """MeasureText(font, str, &rect): fills the size record the caller reads."""
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<4h', *[m.rng.choice([0, 1, 8, 100, 320, 321, -3, m.rng.randrange(-400, 400)]) for _ in range(4)]))


def _st_get_next(m, a):
    """StGetNext(&data, &header): on success (usually) hands out a stream frame whose header matches the movie
    parameters most of the time."""
    rng = m.rng
    rd = lambda ad, n: int.from_bytes(bytes(m.uc.mem_read(ad & 0x1fffffff, n)), 'little')
    if rng.random() < 0.25:
        m.uc.reg_write(REG(2), rng.choice([1, 0xFFFFFFFF]))
        return
    hdr = 0x80079000
    last, frame = rd(0x80083034, 4), rd(0x8008303C, 4)
    num = rng.choice([frame, frame + 1, frame - 1, last, last + 1, last - 1, rng.getrandbits(32)]) & 0xffffffff
    w = rd(0x80083030, 2) if rng.random() < 0.8 else rng.getrandbits(16)
    h = rd(0x80083032, 2) if rng.random() < 0.8 else rng.getrandbits(16)
    m.uc.mem_write(hdr & 0x1fffffff, struct.pack('<IIIIHH', rng.getrandbits(32), rng.getrandbits(32), num, rng.getrandbits(32), w, h))
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<I', 0x80078400 + 4 * rng.randrange(8)))
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<I', hdr))
    m.uc.reg_write(REG(2), 0)


def _slot_find(m, a):
    """FindQueuedSlotForUnit(key, class, &out): finds a queued slot (at most 5 per run, as the callers' key array holds)
    and stores the object index into *out."""
    n = getattr(m, 'n_slot_find', 0)
    hit = n < 5 and m.rng.random() < 0.5
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<I', m.rng.randrange(8) if hit else 0xF))
    if hit:
        m.n_slot_find = n + 1
    m.uc.reg_write(REG(2), (0x80078000 + 0x40 * n) if hit else 0)


def _frontend_step(m, a):
    """UpdateFrontEnd() (front end screen step): finishes the screen (state 0xE) most of the time, so RunFrontEnd ends."""
    m.uc.mem_write(0x80096574 & 0x1fffffff, struct.pack('<I', m.rng.choice([0xE, 0xE, 0xE, 5, 0])))


def _dev_info(m, a):
    """DevInfoFn(a, &buf): the device writes a text (spaces, newlines, a literal backslash-n) into buf and returns non-zero."""
    texts = [b'', b'HELLO WORLD', b'A VERY LONG LINE OF TEXT THAT WRAPS ' * 4, b'LINE ONE' + bytes([92]) + b'nLINE TWO', b'A B C D E F G H I J K L M N O P',
             b'X' + bytes([10]) + b'Y' + bytes([10]) * 3 + b'Z', bytes([92]) + b'n' * 3, b' ' * 20 + b'END', b'NO' + bytes([92]) + b'x' + bytes([92])]
    t = m.rng.choice(texts)[:0x7F] + bytes([0])         # the callers' buffers are 0x80 bytes
    m.uc.mem_write(a[1] & 0x1fffffff, t)
    m.uc.reg_write(REG(2), m.rng.choice([0, 1, 1, 1, 1, 0x10000, 0x10001]))


def _pad_poll(m, a):
    """UpdatePadPorts() (read the pads): does nothing, unless a setup asks for '@pad_exit_after' = N: then the N-th call presses every
    button of pad word PadButtons[0] (so loops that wait for a button end)."""
    n = m.rets.get('@pad_exit_after')
    if n:
        m.polls = getattr(m, 'polls', 0) + 1
        if m.polls >= n:
            m.uc.mem_write(0x80082B48 & 0x1fffffff, struct.pack('<H', m.rets.get('@pad_exit_value', 0)))
    n = m.rets.get('@held_free_after')                  # PadHeldState (held buttons, 0xFFFF = none) becomes 0xFFFF at the N-th poll
    if n:
        m.hpolls = getattr(m, 'hpolls', 0) + 1
        if m.hpolls >= n:
            m.uc.mem_write(0x80082B46 & 0x1fffffff, struct.pack('<H', 0xFFFF))


def _atol(m, a):
    """atol(str): leading blanks, an optional sign and decimal digits (the BIOS routine runs natively)."""
    t = cstr(m.uc, a[0], 64)
    mt = re.match(rb'[ \t\n]*([-+]?[0-9]*)', t)
    try:
        v = int(mt.group(1) or b'0')
    except ValueError:
        v = 0
    m.uc.reg_write(REG(2), v & 0xffffffff)


def _core_load_config(m, a):
    """LoadConfigFile(name, buf): copies the text a setup put in rets['@cfg_text'] (default empty) into buf."""
    m.uc.mem_write(a[1] & 0x1fffffff, m.rets.get('@cfg_text', b'') + bytes([0]))
    m.uc.reg_write(REG(2), 1)


def _list_update(m, a):
    """RunSlotList(list): runs the slots of a list; a setup may ask ('@list_done_after' = N) that the list becomes empty at the N-th call."""
    poke = m.rets.get('@list_poke')                     # (n, addr, bytes): at the n-th call the bytes are written to addr
    if poke:
        m.pcalls = getattr(m, 'pcalls', 0) + 1
        if m.pcalls == poke[0]:
            m.uc.mem_write(poke[1] & 0x1fffffff, poke[2])
    n = m.rets.get('@list_done_after')
    if n:
        m.lcalls = getattr(m, 'lcalls', 0) + 1
        if m.lcalls >= n:
            m.uc.mem_write((a[0] + 0xC) & 0x1fffffff, struct.pack('<I', 0))


def _vram_entry_init(m, a):
    """MarkVramRecord(&entry): initialises a VRAM area record; its RECT (x, y, w, h) gets defined contents."""
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<4H', *[m.rng.choice([0, 0x140, 0x200, m.rng.getrandbits(10)]) for _ in range(4)]))


def _stack_arg(m, a, i):
    """Argument i (>= 4) of the current call: it lies on the caller's stack at sp + 16 + 4 * (i - 4)."""
    return struct.unpack('<I', m.uc.mem_read((m.reg(29) + 16 + 4 * (i - 4)) & 0x1fffffff, 4))[0]


def _gte_rot_trans_sv(m, a):
    """RotTransSV(&sv_in, &sv_out, &flag): the camera space vector (a random short vector) and the GTE flag."""
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<3h', *[m.rng.randrange(-0x600, 0x600) for _ in range(3)]))
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<I', m.rng.choice([0, 0, 0x80000000, m.rng.getrandbits(32)])))
    m.uc.reg_write(REG(2), m.rng.randrange(0, 0x1000))


def _gte_nclip(n):
    def f(m, a):
        """RotNclip3 / 4: the screen coordinates of the vertices (words sxy0..), p, otz and the flag; returns the nclip value (> 0 = visible)."""
        regs = [a[0], a[1], a[2], a[3]]
        args = regs + [_stack_arg(m, a, i) for i in range(4, 2 * n + 3)]
        for ptr in args[n:2 * n]:
            m.uc.mem_write(ptr & 0x1fffffff, struct.pack('<hh', m.rng.randrange(-200, 520), m.rng.randrange(-200, 440)))
        p, otz, flag = args[2 * n:2 * n + 3]
        m.uc.mem_write(p & 0x1fffffff, struct.pack('<I', m.rng.getrandbits(32)))
        m.uc.mem_write(otz & 0x1fffffff, struct.pack('<i', m.rng.choice([0, 7, 8, 9, 100, 0x3FF * 8, 0x400 * 8 + 5, -1, -9, m.rng.randrange(-100, 0x2000)])))
        m.uc.mem_write(flag & 0x1fffffff, struct.pack('<I', m.rng.getrandbits(32)))
        m.uc.reg_write(REG(2), m.rng.choice([-3, -1, 0, 1, 1, 2, 5, 100]) & 0xffffffff)
    return f


def _gte_outer(m, a):
    """OuterProduct0(&a, &b, &out): out = a x b (word vectors)."""
    u = struct.unpack('<3i', m.uc.mem_read(a[0] & 0x1fffffff, 12))
    v = struct.unpack('<3i', m.uc.mem_read(a[1] & 0x1fffffff, 12))
    c = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<3I', *[x & 0xffffffff for x in c]))


def _gte_normal(m, a):
    """VectorNormal(&v, &out): out = v scaled to length ONE (random vector of about that length when v is zero)."""
    v = struct.unpack('<3i', m.uc.mem_read(a[0] & 0x1fffffff, 12))
    ln = (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) ** 0.5
    if ln == 0:
        o = [m.rng.choice([-4096, 0, 4096]), 0, 0]
    else:
        o = [int(x * 4096 / ln) for x in v]
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<3I', *[x & 0xffffffff for x in o]))
    m.uc.reg_write(REG(2), int(ln) & 0xffffffff)


def _sprite_out(m, a):
    """DrawSprite3D / DrawFlatSprite(&out, ...): the sprite drawers store the primitive they built in *out (a valid primitive address)."""
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<I', 0x800F0000 + 0x40 * m.rng.randrange(0, 4)))
    m.uc.reg_write(REG(2), a[0])


def _apply_matrix_sv(m, a):
    """ApplyMatrixSV(&matrix, &in, &out): out is the rotated short vector (three halfwords the callers add to a position)."""
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<3h', *[m.rng.choice([0, 1, -1, 0x30, -0x30, m.rng.randrange(-300, 300)]) for _ in range(3)]))


def _gte_rot_trans_pers(m, a):
    """RotTransPers(&sv, &sxy, &p, &flag): the screen position (two halfwords), p and the flag word."""
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<2h', m.rng.randrange(-200, 520), m.rng.randrange(-200, 440)))
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<I', m.rng.getrandbits(32)))
    m.uc.reg_write(REG(2), m.rng.randrange(0, 0x1000))


def _stack5(m):
    return struct.unpack('<I', m.uc.mem_read((m.reg(29) + 16) & 0x1fffffff, 4))[0]


def _load_average_col(m, a):
    """LoadAverageCol(&c0, &c1, p0, p1, &out): out[i] = (c0[i] * p0 + c1[i] * p1) >> 12 (bytes)."""
    c0, c1 = bytes(m.uc.mem_read(a[0] & 0x1fffffff, 3)), bytes(m.uc.mem_read(a[1] & 0x1fffffff, 3))
    sg = lambda v: v - (1 << 32) if v & 0x80000000 else v
    out = bytes(((c0[i] * sg(a[2]) + c1[i] * sg(a[3])) >> 12) & 0xff for i in range(3))
    m.uc.mem_write(_stack5(m) & 0x1fffffff, out)


def _load_average_12(m, a):
    """LoadAverage12(&v0, &v1, p0, p1, &out): out[i] = (v0[i] * p0 + v1[i] * p1) >> 12 (words)."""
    v0 = struct.unpack('<3i', m.uc.mem_read(a[0] & 0x1fffffff, 12))
    v1 = struct.unpack('<3i', m.uc.mem_read(a[1] & 0x1fffffff, 12))
    sg = lambda v: v - (1 << 32) if v & 0x80000000 else v
    out = struct.pack('<3I', *[((v0[i] * sg(a[2]) + v1[i] * sg(a[3])) >> 12) & 0xffffffff for i in range(3)])
    m.uc.mem_write(_stack5(m) & 0x1fffffff, out)


def _fill_u16(m, a):
    """MoveActorWithoutCollision / MoveActorWithCollision(f, obj, obj2, &out): the overlay reports a halfword through *out."""
    m.uc.mem_write(a[3] & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 0, 0, 1, 2, 2, 0x8000, m.rng.getrandbits(16)])))


def _apply_matrix_lv(m, a):
    """ApplyMatrixLV(&matrix, &in, &out): the GTE result is a vector that the callers branch on (z in front of the camera)."""
    vals = [m.rng.choice([0, 1, -1, 0x100, 0x7FFF, -0x8000, 0x1500, 0x1501, 0x14FF, 0x2A00, 0x2A01, 0x29FF, m.rng.randrange(-3000, 3000), m.rng.getrandbits(32)]) & 0xffffffff for _ in range(3)]
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<III', *vals))


def _fill_matrix(m, a):
    """BuildRotationMatrix(&angles, &matrix): builds a matrix the callers pass on (defined contents instead of stack garbage)."""
    m.uc.mem_write(a[1] & 0x1fffffff, bytes(m.rng.getrandbits(8) for _ in range(0x20)))


def _fill_s16x3(m, a):
    """RotateVectorByAngles(&rot, &in, &out): out is a vector of three halfwords the callers add to a position."""
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<3h', *[m.rng.choice([0, 1, -1, 50, -50, m.rng.randrange(-300, 300)]) for _ in range(3)]))


def _unit_s16x3(m, a):
    """VectorNormalSS(&in, &out): out is a vector of three halfwords with unit length 4096 or a mix (callers take dot products)."""
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<3h', *[m.rng.choice([0, 0x1000, -0x1000, 0xB50, -0xB50, m.rng.randrange(-0x1000, 0x1000)]) for _ in range(3)]))


def _fill_points(m, a):
    """BuildVehiclePoints(&veh, &out, count): out receives count records of 16 bytes (random words) that the callers copy / transform."""
    n = a[2] & 0xFFFF
    if n in (2, 4):
        m.uc.mem_write(a[1] & 0x1fffffff, bytes(m.rng.getrandbits(8) for _ in range(16 * n)))


def _probe_step(m, a):
    """StepSideProbe(&flag, &code, &pos, &vec, &o1, &o2): the six output words of a probe step (flag, direction code, two
    offset pairs); the result comes from the setup (`rets`), by default 1 (hit) or not about half of the time."""
    o1, o2 = _stack_arg(m, a, 4), _stack_arg(m, a, 5)
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 0, 1, 7, m.rng.getrandbits(16)])))
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<B', m.rng.choice([0, 1, 2, 3, 8, 8, 4, 5, 0x103 & 0xFF, m.rng.getrandbits(8)])))
    for p in (o1, o2):
        m.uc.mem_write(p & 0x1fffffff, struct.pack('<3h', *[m.rng.choice([0, 1, -1, 5, -5, 0x1FF, m.rng.randrange(-1000, 1000)]) for _ in range(3)]))
    r = m.rets['StepSideProbe'](m) if 'StepSideProbe' in m.rets else (1 if m.rng.random() < 0.5 else m.rng.choice([0, 2]))
    m.uc.reg_write(REG(2), r & 0xFFFFFFFF)


def _pick_spawn(m, a):
    """PickVehicleSpawnPoint(&pos, &aux, mode): the spawn point (x, y, z words) and an angle word, written for the callers."""
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<3i', *[m.rng.choice([0, 1, -1, 0x4000, -0x4000, m.rng.randrange(-100000, 100000)]) for _ in range(3)]))
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<h', m.rng.choice([0, 0x400, 0x800, 0xC00, 0x1000, -0x400, m.rng.randrange(-0x8000, 0x8000)])))


def _neighbours(m, a):
    """FindNearestVisibleObject(slot, &other): writes the pointer of the object the vehicle bumps into (setup: rets['@other']) to *other and
    returns the one in front of it (setup: rets['FindNearestVisibleObject'])."""
    o = m.rets['@other'](m) if '@other' in m.rets else 0
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<I', o & 0xffffffff))
    r = m.rets['FindNearestVisibleObject'](m) if 'FindNearestVisibleObject' in m.rets else 0
    m.uc.reg_write(REG(2), r & 0xffffffff)


def _veh_move(m, a):
    """FillVehicleRotationVectors(veh, x, &rot, &vec): two halfword triples (angle, move vector) for the callers."""
    for p in (a[2], a[3]):
        m.uc.mem_write(p & 0x1fffffff, struct.pack('<3H', *[m.rng.choice([0, 1, 0xFFFF, 100, 0x400, m.rng.getrandbits(16)]) for _ in range(3)]))


def _veh_dirs(m, a):
    """TryVehicleDirections(obj, b, &rot, &vec, &dir): the direction halfword goes to *dir; the result comes from the setup."""
    d = _stack_arg(m, a, 4)
    m.uc.mem_write(d & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 2, 3, 0xFFFF, m.rng.getrandbits(16)])))
    r = m.rets['TryVehicleDirections'](m) if 'TryVehicleDirections' in m.rets else m.rng.choice([0, 1, 2])
    m.uc.reg_write(REG(2), r & 0xFFFFFFFF)


def _veh_hit(m, a):
    """TestHitPointsAgainstMap(veh, act, slot, &out): out = {flag halfword, ..., target pointer at +8}."""
    o = a[3]
    m.uc.mem_write(o & 0x1fffffff, struct.pack('<HHII', m.rng.choice([0, 0, 1, 5]), 0, m.rng.getrandbits(32), m.rets['@target'](m) if '@target' in m.rets else 0))


def _normalize3(m, a):
    """NormalizeVectorExact(&v): the vector is normalised in place (x, z within +-0x1000), the length comes from the setup."""
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<3i', m.rng.choice([0, 0x1000, -0x1000, m.rng.randrange(-0x1000, 0x1000)]), 0, m.rng.choice([0, 0x1000, -0x1000, m.rng.randrange(-0x1000, 0x1000)])))
    m.uc.reg_write(REG(2), m.rets['NormalizeVectorExact'](m) & 0xffffffff if 'NormalizeVectorExact' in m.rets else 100)


def _fill_s32x3(m, a):
    """RotateVectorByAnglesAdd(&rot, &in, &pos, &out): out is a position vector of three words (the camera target)."""
    m.uc.mem_write(a[3] & 0x1fffffff, struct.pack('<3i', *[m.rng.choice([0, 1, -1, 0x1000, -0x1000, m.rng.randrange(-0x8000, 0x8000)]) for _ in range(3)]))


def _fill_pos0(m, a):
    """GetWantedCameraPosition / GetCameraModeOffset(&pos, ...): the camera position vector (three words) is written through the first argument."""
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<3i', *[m.rng.choice([0, 1, -1, 0x400, -0x400, m.rng.randrange(-0x20000, 0x20000)]) for _ in range(3)]))


def _start_pos(m, a):
    """GetCurrentLevelStartWorldPos(&out): the level start position (x, 0, z); the setup leaves the wanted words at 0x80077FF0."""
    m.uc.mem_write(a[0] & 0x1fffffff, bytes(m.uc.mem_read(0x80077FF0 & 0x1fffffff, 12)))


def _start_pos_b(m, a):
    """GetLevelStartPos(type, &out): same, the out pointer is the second argument."""
    m.uc.mem_write(a[1] & 0x1fffffff, bytes(m.uc.mem_read(0x80077FF0 & 0x1fffffff, 12)))


def _prim_out(m, a):
    """DrawPerspectiveSprite(&out, ...): the perspective sprite builder stores the address of its primitive (or 0) in *out."""
    prim = 0 if m.rng.random() < 0.3 else 0x80100000
    m.uc.mem_write(a[0] & 0x1fffffff, struct.pack('<I', prim))


def _cd_search_file(m, a):
    """CdSearchFile(&file, name): fills the CdlFILE (position bytes, size) and returns what the setup's rets say
    (default: found most of the time)."""
    m.uc.mem_write(a[0] & 0x1fffffff, bytes(m.rng.getrandbits(8) for _ in range(8)))
    r = m.rets['CdSearchFile'](m) if 'CdSearchFile' in m.rets else (0 if m.rng.random() < 0.3 else 1)
    m.uc.reg_write(REG(2), r & 0xffffffff)


NATIVE = {'RotTransPers': _gte_rot_trans_pers, 'ApplyMatrixSV': _apply_matrix_sv, 'DrawSprite3D': _sprite_out, 'DrawFlatSprite': _sprite_out, 'RotTransSV': _gte_rot_trans_sv, 'RotNclip4': _gte_nclip(4), 'RotNclip3': _gte_nclip(3), 'OuterProduct0': _gte_outer, 'VectorNormal': _gte_normal, 'MarkVramRecord': _vram_entry_init, 'RunSlotList': _list_update, 'UpdatePadPorts': _pad_poll, 'FormatSaveResultMessage': _dev_info, 'UpdateFrontEnd': _frontend_step, 'LoadAverageCol': _load_average_col, 'LoadAverage12': _load_average_12, 'DrawPerspectiveSprite': _prim_out, 'GetCurrentLevelStartWorldPos': _start_pos, 'GetLevelStartPos': _start_pos_b, 'RotateVectorByAngles': _fill_s16x3, 'VectorNormalSS': _unit_s16x3, 'BuildVehiclePoints': _fill_points, 'StepSideProbe': _probe_step, 'PickVehicleSpawnPoint': _pick_spawn, 'FindNearestVisibleObject': _neighbours, 'FillVehicleRotationVectors': _veh_move, 'NormalizeVectorExact': _normalize3, 'TryVehicleDirections': _veh_dirs, 'TestHitPointsAgainstMap': _veh_hit, 'RotateVectorByAnglesAdd': _fill_s32x3, 'GetWantedCameraPosition': _fill_pos0, 'GetCameraModeOffset': _fill_pos0, 'BuildRotationMatrix': _fill_matrix, 'ApplyMatrixLV': _apply_matrix_lv, 'MoveActorWithoutCollision': _fill_u16, 'MoveActorWithCollision': _fill_u16, 'FindQueuedSlotForUnit': _slot_find,'StGetNext': _st_get_next, 'MeasureText': _text_size, 'QueueTexturedQuad': _quad_out, 'tolower': _tolower, 'sprintf': _sprintf, 'strcmp': _strcmp, 'strncmp': lambda m, a: _strcmp(m, a, a[2]), 'strcpy': _strcpy, 'strlen': _strlen, 'atol': _atol, 'LoadConfigFile': _core_load_config}
# small pure game functions that are executed for real instead of being stubbed
def _anim_keys(m, a):
    """FindAnimationKeySegment(actor, &o1, &o2, &o3, &o4 on the stack): reports a keyframe segment; the values are drawn so that
    the callers find the cached pose slots (+0x10D0 / +0x10D2 of the actor) often and never divide by zero."""
    rd32 = lambda ad: struct.unpack('<I', bytes(m.uc.mem_read(ad & 0x1fffffff, 4)))[0]
    o4 = rd32(m.reg(29) + 16)
    act = a[0]
    held = [struct.unpack('<H', bytes(m.uc.mem_read((act + 0x10D0 + 2 * i) & 0x1fffffff, 2)))[0] for i in range(2)]
    pick = lambda: m.rng.choice([0xFFFE, 0xFFFF, held[0], held[1], held[0], held[1], m.rng.randrange(0, 4), m.rng.getrandbits(16)])
    r3 = pick()
    r4 = pick()
    for _ in range(50):
        if (r4 - r3 + 1) != 0:
            break
        r4 = pick()
    if m.rng.random() < 0.2:      # blend exactly half way: 0x1000 / 4 * 2 == 0x800
        t = (rd32(act + 0x10D4) >> 8) & 0xFFFF
        r3 = (t - 2) & 0xFFFF
        r4 = (r3 + 3) & 0xFFFF
        if m.rng.random() < 0.5:
            r3 = (t - 1) & 0xFFFF
            r4 = (r3 + 1) & 0xFFFF
    vals = [m.rng.choice([0, 1, 3, 0x100, m.rng.getrandbits(16)]), m.rng.choice([0, 2, m.rng.getrandbits(16)]), r3, r4]
    for ad, v in zip((a[1], a[2], a[3], o4), vals):
        m.uc.mem_write(ad & 0x1fffffff, struct.pack('<H', v))
    m.uc.reg_write(REG(2), m.rng.choice([0, 0, 0x41, m.rng.getrandbits(24)]))


def _pose_cache(m, a):
    """BuildBoneMatrices(hdr, track, chan, out, &cache on the stack): only the fifth argument needs a trace entry."""
    m.trace.append(('BuildBoneMatrices.arg5', (rd32_stack(m),)))


def rd32_stack(m):
    return struct.unpack('<I', bytes(m.uc.mem_read((m.reg(29) + 16) & 0x1fffffff, 4)))[0]


NATIVE['CdSearchFile'] = _cd_search_file
NATIVE['FindAnimationKeySegment'] = _anim_keys
NATIVE['BuildBoneMatrices'] = _pose_cache
NATIVE['DrawRotatedTexturedQuad'] = _quad_out


# OVERLAY6 (memory card save / load): the file level SDK calls and the helpers whose results land in the caller's buffers.
_CARD_NAMES = [b'BASLUS-00393', b'BASLUS-00393A', b'XYZ', b'BASLUS-00393B', b'A']


def _card_entry(m, ad):
    """One DIRENTRY at ad: a name from a small pool, the size in bytes."""
    name = m.rng.choice(_CARD_NAMES)
    size = m.rng.choice([0, 1, 0x1FFF, 0x2000, 0x2001, 0x4000, 0x3900 + 0x300, 0x8000, m.rng.randrange(0, 0x10000)])
    m.uc.mem_write(ad & 0x1fffffff, name.ljust(20, b'\0') + struct.pack('<ii', 0, size))


def _first_file(m, a):
    """firstfile(pattern, &dir): fills the first entry (or finds none); at most 14 entries follow in total."""
    m.fmax = m.rng.choice([0, 1, 2, 3, 5, 14])
    m.fcount = 0
    if m.fmax == 0:
        m.uc.reg_write(REG(2), 0); return
    _card_entry(m, a[1])
    m.uc.reg_write(REG(2), a[1])


def _next_file(m, a):
    m.fcount = getattr(m, 'fcount', 0) + 1
    if m.fcount >= getattr(m, 'fmax', 0):
        m.uc.reg_write(REG(2), 0); return
    _card_entry(m, a[0])
    m.uc.reg_write(REG(2), a[0])


def _card_write(m, a):
    """write(fd, buf, n): usually writes everything."""
    n = a[2]
    m.uc.reg_write(REG(2), m.rng.choice([n, n, n, n, n, 0, (n - 1) & 0xffffffff, 0xffffffff]) & 0xffffffff)


def _checksums(data, n):
    out = []
    for i in range(0, n, 0x400):
        s = 5
        for b in data[i:min(i + 0x400, n)]:
            s = (s + b + 1) & 0xff
        out.append(s)
    return out


def _card_read(m, a):
    """read(fd, buf, n): fills the buffer. The 0x100 byte info block (on the stack) gets a size, the next read (the data)
    fills the checksums of the info block with the right values most of the time."""
    buf, n = a[1], a[2]
    ok = m.rng.random() < 0.9
    if n == 0x100 and STACK_LO <= buf < STACK_TOP:
        size = m.rng.choice([0x3900, 0x3900, 0x400, 0x401, 0x1000, 0, 0x7FF, 0x800, 0x3000])
        m.uc.mem_write(buf & 0x1fffffff, struct.pack('<I', size) + m.rng.randbytes(0xFC))
        m.info_ptr = buf
    elif 0 < n <= 0x4000:
        data = m.rng.randbytes(n)
        m.uc.mem_write(buf & 0x1fffffff, data)
        ip = getattr(m, 'info_ptr', None)
        if ip is not None:
            sums = _checksums(data, n)
            if m.rng.random() < 0.3 and sums:
                k = m.rng.randrange(len(sums)); sums[k] = (sums[k] + 1) & 0xff
            m.uc.mem_write((ip + 4) & 0x1fffffff, bytes(sums))
            m.info_ptr = None
    m.uc.reg_write(REG(2), n if ok else m.rng.choice([0, (n - 1) & 0xffffffff, 0xffffffff]))


def _card_path(m, a):
    """BuildCardPath(card, name, out): out = device name of the card + name."""
    dev = bytes(m.uc.mem_read((0x80018AF0 + 16 * (a[0] & 0xffff)) & 0x1fffffff, 8)).split(b'\0')[0]
    s = dev + cstr(m.uc, a[1], 0x40)
    m.uc.mem_write(a[2] & 0x1fffffff, s + b'\0')
    m.uc.reg_write(REG(2), len(s))


def _card_list(m, a):
    """ListCardFiles(out, name, card, &blocks): up to 15 entries of 0x28 bytes and the block count."""
    n = m.rng.choice([0, 1, 2, 3, 3, 7, 15])
    for i in range(n):
        name = m.rng.choice(_CARD_NAMES)
        size = m.rng.choice([0x2000, 0x4000, 0x2001, 0x6000])
        m.uc.mem_write((a[0] + 0x28 * i) & 0x1fffffff, name.ljust(0x18, b'\0') + struct.pack('<i', size))
    m.uc.mem_write(a[3] & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 2, 5, 0xF, 0x10, 0xFFFF])))
    m.uc.reg_write(REG(2), n)


def _card_sums(m, a):
    """WriteBlockChecksums(data, n, out): the real checksum bytes, returns their number."""
    n = a[1] if a[1] < 0x80000000 else 0
    data = bytes(m.uc.mem_read(a[0] & 0x1fffffff, min(n, 0x4000)))
    sums = _checksums(data, len(data)) if n <= 0x4000 else []
    m.uc.mem_write(a[2] & 0x1fffffff, bytes(sums))
    m.uc.reg_write(REG(2), len(sums))


NATIVE.update({'firstfile': _first_file, 'nextfile': _next_file, 'write': _card_write, 'read': _card_read,
               'BuildCardPath': _card_path, 'ListCardFiles': _card_list, 'WriteBlockChecksums': _card_sums})

def _ovl5_point(m, a):
    """GetEventMapPosition(id, &x, &y): reports a point through two halfwords."""
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<h', m.rng.choice([0, 0x60, 0x90, 0x91, 0x5F, -0x60, m.rng.randrange(-300, 300)])))
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<h', m.rng.choice([0, 0x30, 0x60, 0x61, 0x2F, -0x30, m.rng.randrange(-300, 300)])))


def _ovl5_out_u16(m, a):
    """PickBestMatchingGroup(&list, &out): reports a halfword through *out."""
    m.uc.mem_write(a[1] & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 0xFF, 0xFF, 5, m.rng.getrandbits(16)])))


NATIVE.update({'GetEventMapPosition': _ovl5_point, 'PickBestMatchingGroup': _ovl5_out_u16})

def _ovl2_ev_list(m, a):
    """CollectEvents / CollectUnfiredEvents / CollectFiredEvents(list, max, ...): fills the list with up to `max` record indices, returns their number."""
    mx = a[1] & 0xFFFF
    n = min(mx, m.rng.choice([0, 0, 1, 1, 2, 3, 5, 0x20, m.rng.randrange(0, 40)]))
    m.uc.mem_write(a[0] & 0x1fffffff, b''.join(struct.pack('<H', m.rng.randrange(0, 200)) for _ in range(n)))
    m.uc.reg_write(REG(2), n)


def _ovl2_ev_group(m, a):
    """CountGroupMatches(rec, arr, &out): *out = a match count, returns 0xFF or a group result."""
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 1, 2, 3, 4, 5, m.rng.getrandbits(16)])))
    m.uc.reg_write(REG(2), m.rng.choice([0xFF, 0xFF, 0, 1, 0x6001, 0x2000, m.rng.getrandbits(16)]))


NATIVE_OVL2_EV = {'CollectEvents': _ovl2_ev_list, 'CollectUnfiredEvents': _ovl2_ev_list, 'CollectFiredEvents': _ovl2_ev_list, 'CountGroupMatches': _ovl2_ev_group}
NATIVE.update(NATIVE_OVL2_EV)


def _ovl2_hit_point(m, a):
    """TestHalvedDistance(point, pos, &o1, &o2, &lim): reports a hit (1) or not and lowers the limit *lim of the stack argument sometimes."""
    lim = _stack_arg(m, a, 4)
    if m.rng.random() < 0.5:
        old = struct.unpack('<i', bytes(m.uc.mem_read(lim & 0x1fffffff, 4)))[0]
        m.uc.mem_write(lim & 0x1fffffff, struct.pack('<i', m.rng.choice([old // 2, max(0, old - m.rng.choice([1, 0x100, 0x1000, m.rng.randrange(0, 0x10000)]))])))
    if m.rng.random() < 0.5:        # a closer pair: the two points are reported through the out pointers
        m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<I', a[0] & 0xffffffff))
        m.uc.mem_write(a[3] & 0x1fffffff, struct.pack('<I', a[1] & 0xffffffff))
    m.uc.reg_write(REG(2), 1 if m.rng.random() < 0.4 else m.rng.choice([0, 0, 2, 0x10001]))


def _ovl2_hit_out(m, a):
    """TestBallHit(..., &out on the stack as the 7th argument): the hit position goes to *out, the depth to v0."""
    out = _stack_arg(m, a, 6)
    pos = _stack_arg(m, a, 5)
    v = [m.rng.choice([0, 1, 0x100, -0x100, m.rng.randrange(-5000, 5000)]) for _ in range(3)]
    mode = m.rng.random()
    if mode < 0.4:                                        # the hit position equals the ball position (both, or only x or z)
        pv = struct.unpack('<3i', bytes(m.uc.mem_read(pos & 0x1fffffff, 12)))
        keep = m.rng.choice([(0, 1, 2), (0, 1), (1, 2)])
        for k in keep:
            v[k] = pv[k]
    m.uc.mem_write(out & 0x1fffffff, struct.pack('<3i', *v))
    m.uc.reg_write(REG(2), m.rng.choice([0, -5, 1, 0x40, 0x300, m.rng.randrange(-100, 1000)]) & 0xFFFFFFFF)


def _ovl2_dir_out(m, a):
    """GetGroundDistance(a, b, &dir): a direction vector goes to *dir, a length to v0."""
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<3i', *[m.rng.choice([0, 1, 0x100, -0x100, m.rng.randrange(-5000, 5000)]) for _ in range(3)]))
    m.uc.reg_write(REG(2), m.rng.choice([0, 0x40, 0x300, m.rng.randrange(0, 2000)]))
    if '@c2dd0_len' in m.rets:                      # a setup can force the returned length
        m.uc.reg_write(REG(2), m.rets['@c2dd0_len'](m) & 0xffffffff)

def _fill_s32x3_a2(m, a):
    """GetDistance3DExact(&from, obj, &out): out (third argument) is a direction vector of three words."""
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<3i', *[m.rng.choice([0, 1, -1, 0x1000, -0x1000, m.rng.randrange(-0x1000, 0x1000)]) for _ in range(3)]))
    r = m.rets.get('GetDistance3DExact')                 # the distance in v0 comes from the setup when it gives one
    m.uc.reg_write(REG(2), (r(m) if r else m.rng.choice([0, 5, 100, 1000, m.rng.randrange(0, 3000)])) & 0xffffffff)


NATIVE.update({'TestHalvedDistance': _ovl2_hit_point, 'TestBallHit': _ovl2_hit_out, 'GetGroundDistance': _ovl2_dir_out, 'GetDistance3DExact': _fill_s32x3_a2})


def _ovl2_two_step(m, a):
    """MovePointInHalfSteps(req, from, to, ref, &out): the move walker stores req->f04 = ref->y (the callers read it back)."""
    ry = bytes(m.uc.mem_read((a[3] + 4) & 0x1fffffff, 4))
    m.uc.mem_write((a[0] + 4) & 0x1fffffff, ry)
    m.uc.reg_write(REG(2), m.rng.choice([0, 0, 2, 3, 7]))


def _ovl2_move_actor(m, a):
    """MoveActor(req, actor, &out, flag): req->f04 = actor y, out->h0 = a result block type (also returned)."""
    ry = bytes(m.uc.mem_read((a[1] + 4) & 0x1fffffff, 4))
    m.uc.mem_write((a[0] + 4) & 0x1fffffff, ry)
    h0 = m.rng.choice([0, 0, 0, 2, 3, 0xA, 7, 6])
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<H', h0))
    m.uc.reg_write(REG(2), h0)

NATIVE.update({'MovePointInHalfSteps': _ovl2_two_step, 'MoveActor': _ovl2_move_actor})

def _ovl2_node_of(m, a):
    """FindExtraLinkTarget(index, graph, &outGraph, &outNode): reports a graph (the argument, or one of the setup's '@graphs') and a node of it."""
    gs = m.rets.get('@graphs') or [a[1]]
    g = m.rng.choice([a[1], a[1]] + list(gs))
    cnt = struct.unpack('<H', bytes(m.uc.mem_read((g + 0x210) & 0x1fffffff, 2)))[0]
    nodes = struct.unpack('<I', bytes(m.uc.mem_read((g + 0x244) & 0x1fffffff, 4)))[0]
    node = nodes + 16 * m.rng.randrange(0, max(min(cnt, 64), 1))   # garbage counts must not walk into replaced code
    m.uc.mem_write(a[2] & 0x1fffffff, struct.pack('<I', g))
    m.uc.mem_write(a[3] & 0x1fffffff, struct.pack('<I', node))


NATIVE.update({'FindExtraLinkTarget': _ovl2_node_of, 'GetLevelStartWorldPos': _start_pos_b})


REAL_FUNCS = {'ReadBigEndianU32', 'CopyFourBytes', 'PixelRectToCells', 'GetMemoryStats', 'RotateModelRect', 'AppendNextWord', 'PollCardPorts', 'ToUpperCase'}      # AppendNextWord: pure word copy that WrapText loops on; the last two (GetMemoryStats, RotateModelRect): the asm of FreeModelLists / ClearPlayerStartPoint falls through into them
REAL_FUNCS.update({'AddToByteList', 'FindInByteList'})      # LoadEnemyData reads the list they build
REAL_FUNCS.add('AddHudTexturedQuad')      # DrawHudBar reads the primitive that it hands out
REAL_FUNCS.add('RegisterGraph')      # RebuildGraphList reads the list that RegisterGraph builds
REAL_FUNCS.update({'SetColourBlue', 'EmptyPlayerFunc'})      # CopyParticleColour / EmptyDebugFunc3 of the asm fall through into them


def fit_ret(ret, val):
    """A real callee returns a value that fits its return type (the caller may rely on it being extended)."""
    val &= 0xffffffff
    if ret == 's16': val = val & 0xffff; return (val - 0x10000 if val & 0x8000 else val) & 0xffffffff
    if ret == 's8': val = val & 0xff; return (val - 0x100 if val & 0x80 else val) & 0xffffffff
    if ret in ('u16', 'u8'): return val & MASK[ret]
    return val


class Ctx:
    """What a per-function setup (tools/difftest_cases/registry.py) can use to prepare the test state."""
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

    def hscratch(self, n):
        """Like scratch(), but in free RAM above every symbol (0x800E0000...): for big structures that must not
        overlap the game tables that lie in the scratch area (the map objects and contexts)."""
        a = 0x800E0000 + getattr(self, '_hnext', 0)
        self._hnext = getattr(self, '_hnext', 0) + ((n + 15) & ~15)
        return a


class Stubs(dict):
    """address -> name of the functions that are replaced by a stub.

    Unicorn checks every registered code hook on every executed instruction, so hundreds of single-address hooks make
    emulation ~70x slower. Instead each stub is `j <trampoline>; nop` and all trampolines (`jr ra; nop`) lie in one
    contiguous block, which needs only one hook."""
    def finish(self):
        self.slot = {a: TRAMP + 8 * i for i, a in enumerate(sorted(self))}
        self.byslot = {sl: self[a] for a, sl in self.slot.items()}
        return self

    def install(self, ram, a):
        """Write the stub for address `a` into `ram`."""
        struct.pack_into('<II', ram, a & 0x1fffffff, 0x08000000 | ((self.slot[a] & 0x0fffffff) >> 2), 0)
        struct.pack_into('<II', ram, self.slot[a] & 0x1fffffff, 0x03e00008, 0)


class Machine:
    def __init__(self, ram_init, stubs, protos, seed, rets=None, cop2=None):
        """ram_init must already contain the stubs (see build_base)."""
        self.rets = rets or {}
        self.uc = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 + UC_MODE_LITTLE_ENDIAN)
        self.gte = difftest_gte.Gte(self, cop2, seed) if cop2 else None
        if self.gte:
            # memory of our own, so the GTE can write it without the Unicorn API, with a hole for its MMIO region
            self.ram = (ctypes.c_ubyte * RAM_SIZE).from_buffer_copy(ram_init)
            self.scratch = (ctypes.c_ubyte * 0x1000)()
            lo, hi = difftest_gte.MAGIC_LO, difftest_gte.MAGIC_HI
            self.uc.mem_map_ptr(0, lo, UC_PROT_ALL, ctypes.addressof(self.ram))
            self.uc.mem_map_ptr(hi, RAM_SIZE - hi, UC_PROT_ALL, ctypes.addressof(self.ram) + hi)
            self.uc.mem_map_ptr(SCRATCH, 0x1000, UC_PROT_ALL, ctypes.addressof(self.scratch))
            self.uc.mmio_map(lo, hi - lo, self.gte.read, None, self.gte.write, None)
        else:
            self.uc.mem_map(0, RAM_SIZE)
            self.uc.mem_write(0, ram_init)
            self.uc.mem_map(SCRATCH, 0x1000)
        self.trace, self.halted, self.fault = [], False, None
        self.stubs, self.protos = stubs, protos
        self.rng = random.Random(seed ^ 0x5eed)
        # Python callbacks are slow: hook only the stub entry points and the sentinel, not every instruction
        if stubs: self.uc.hook_add(UC_HOOK_CODE, self.on_code, begin=TRAMP, end=TRAMP + 8 * len(stubs) - 1)
        self.uc.hook_add(UC_HOOK_CODE, self.on_code, begin=SENTINEL, end=SENTINEL)

    def reg(self, n): return self.uc.reg_read(REG(n))

    def on_code(self, uc, addr, size, _):
        self.last_pc = addr
        if addr == SENTINEL:
            uc.emu_stop(); return
        name = self.stubs.byslot.get(addr)
        if name is None: return
        ret, types = self.protos[name]
        sp = self.reg(29)
        args = []
        for i, t in enumerate(types):
            v = self.reg(4 + i) if i < 4 else struct.unpack('<I', uc.mem_read((sp + 16 + 4 * (i - 4)) & 0x1fffffff, 4))[0]
            args.append(v & MASK.get(t, 0xffffffff))
        if name in VARIADIC and args:
            fi = VARIADIC[name]
            try:
                f = bytes(uc.mem_read(self.reg(4 + fi) & 0x1fffffff, 80)).split(bytes([0]))[0]
                n = fi + 1 + len(re.findall(rb'%[^%]', f.replace(b'%%', b'')))
                args = args[:max(fi + 1, min(n, 4))]
            except UcError:
                pass
        raw = [self.reg(4 + i) for i in range(4)]
        nbytes = STACK_ARGS.get(MOD.name + ':' + name) or STACK_ARGS.get(name, {})    # '<module>:<name>' overrides
        def stack_arg(i, v):
            n = nbytes.get(i)
            if n is None: return ('stk', cstr(uc, v, 8))
            if callable(n): return ('stk', n(uc, v))      # content decided by a function of the memory
            segs = n if isinstance(n, list) else [n if isinstance(n, tuple) else (0, n)]    # (skip, count) pieces that are meaningful
            return ('stk', b''.join(bytes(uc.mem_read((v + sk) & 0x1fffffff, c)) for sk, c in segs))
        deep = DEEP_ARGS.get(name, {})
        args = [stack_arg(i, v) if STACK_LO <= v < STACK_TOP and not (name in DEEP_STACK and i in deep) else v for i, v in enumerate(args)]
        for i, n in deep.items():      # a block of memory behind a pointer into game data (DEEP_STACK: or a local), compared at the call
            if i < len(args) and isinstance(args[i], int):
                try: args[i] = ('mem', bytes(uc.mem_read(args[i] & 0x1fffffff, n)))
                except UcError: pass
        self.trace.append((name, tuple(args)))
        if self.gte and name in self.rets.get('@gte_calls', ()):      # a stub that would read the GTE: rotation and translation
            self.trace.append(('gte', self.gte.state()[32:40]))
        if name in NATIVE:
            NATIVE[name](self, raw)
            return
        if name in NORETURN:
            self.halted = True; uc.emu_stop(); return
        r = self.rng.random()
        if name in self.rets:
            uc.reg_write(REG(2), fit_ret(ret, self.rets[name](self)))
            return
        uc.reg_write(REG(2), fit_ret(ret, 0 if r < 0.35 else self.rng.choice([1, 2, 0xff, 0x100]) if r < 0.6 else self.rng.getrandbits(32)))


def _lane(zero, small, ptr, rnd):
    """Translation table: class byte (0..255) -> mask byte of one byte lane of a 32-bit word."""
    return bytes([zero if c < 102 else small if c < 153 else ptr if c < 204 else rnd for c in range(256)])


# word classes as in mixed_word(): 40% zero, 20% small (0..255), 20% pointer into the game data, 20% fully random
_LANES = [_lane(0, 0xff, 0xfc, 0xff), _lane(0, 0, 0xff, 0xff), _lane(0, 0, 0x01, 0xff), _lane(0, 0, 0, 0xff)]
_PTR_BASE = [_lane(0, 0, 0x00, 0), _lane(0, 0, 0x10, 0), _lane(0, 0, 0x06, 0), _lane(0, 0, 0x80, 0)]


def mixed_words(rng, n):
    """n random 32-bit words of the mixed_word() distribution, as little-endian bytes (batch version, ~100x faster)."""
    cls = rng.randbytes(n)
    rnd = int.from_bytes(rng.randbytes(4 * n), 'little')
    mask, base = bytearray(4 * n), bytearray(4 * n)
    for lane in range(4):
        mask[lane::4] = cls.translate(_LANES[lane])
        base[lane::4] = cls.translate(_PTR_BASE[lane])
    return ((rnd & int.from_bytes(mask, 'little')) + int.from_bytes(base, 'little')).to_bytes(4 * n, 'little')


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


def load_images(ram, main_image, image):
    """The EXE at its base, then (for an overlay) the overlay image on top of it."""
    ram[MAIN_BASE - RAM_BASE:MAIN_BASE - RAM_BASE + len(main_image) - MAIN_HDR] = main_image[MAIN_HDR:]
    if not MOD.is_main:
        ram[BASE - RAM_BASE:BASE - RAM_BASE + len(image) - HDR] = image[HDR:]


def build_base(image, stubs):
    """RAM with the game image loaded and a `jr ra; nop` stub at every stubbed address."""
    ram = bytearray(RAM_SIZE)
    load_images(ram, G['main_orig'], image)
    for a in stubs:
        stubs.install(ram, a)
    return ram


def refine_ranges(orig, new, ranges, gap=16):
    """Splits the coarse ranges of diff_ranges() into runs of really different bytes (runs closer than `gap` bytes
    are joined): the identical data lying between ported functions must keep what a setup wrote there."""
    base = BASE - RAM_BASE
    out = []
    for st, en in ranges:
        i0, i1 = st - base + HDR, en - base + HDR
        run = None
        for i in range(i0, min(i1, len(orig), len(new))):
            if orig[i] != new[i]:
                if run is None or i - run[1] > gap:
                    if run is not None: out.append(run)
                    run = [i, i + 1]
                else:
                    run[1] = i + 1
        if run is not None: out.append(run)
    return [(base + a - HDR, base + b - HDR) for a, b in out]


def diff_ranges(orig, new):
    """Physical-address ranges where the two images differ (the reimplemented functions)."""
    o, w = orig[HDR:], new[HDR:]
    n = min(len(o), len(w))
    out, i = [], 0
    while i < n:
        if o[i:i + 64] == w[i:i + 64]:
            i += 64
            continue
        j = i
        while o[j] == w[j]: j += 1
        k = min(j + 4, n)
        while k < n and o[k:k + 64] != w[k:k + 64]: k += 4
        out.append((j, k)); i = k
    merged = []
    for st, en in out:
        if merged and st <= merged[-1][1] + 8: merged[-1] = (merged[-1][0], max(en, merged[-1][1]))
        else: merged.append((st, en))
    base = BASE - RAM_BASE
    return [(base + st, base + en) for st, en in merged]


def prepare(base, stubs, seed, proto, name, sym, protos):
    """Random initial state, shared by the original and the C run (the same seed gives the same state)."""
    rng = random.Random(seed)
    ram = bytearray(base)
    n = (DATA_HI - DATA_LO) // 4
    ram[DATA_LO - RAM_BASE:DATA_LO - RAM_BASE + 4 * n] = mixed_words(rng, n)
    for a in stubs:                                 # the random area may cover stubs of overlay functions
        if DATA_LO <= a < DATA_HI: stubs.install(ram, a)
    sp = STACK_TOP - 0x100
    lo = sp - 0x400 - RAM_BASE
    m = (STACK_TOP - RAM_BASE - lo) // 4
    ram[lo:lo + 4 * m] = rng.randbytes(4 * m)
    args = make_args(proto, ram, rng, protos)
    ctx = Ctx(ram, rng, args, sym, protos)
    skey = ('%s:%s' % (MOD.name, name)) if ('%s:%s' % (MOD.name, name)) in SETUPS else name   # 'ovl2:func_x' overrides a same-named function of another overlay
    if skey in SETUPS:
        SETUPS[skey](ctx)
    saved = [rng.getrandbits(32) for _ in range(12)]   # s0-s7, (gp), fp
    saved[8] = GP
    return ram, args, ctx.rets, saved


def differing_runs(a, b, ranges):
    """The exact [start, end) runs of bytes that differ between the two RAM images inside `ranges`."""
    runs = []
    for st, en in ranges:
        i = st
        while i < en:
            if a[i] == b[i]:
                i += 1
                continue
            j = i + 1
            while j < en and a[j] != b[j]: j += 1
            runs.append((i, j))
            i = j
    return runs


def execute(ram, stubs, protos, fn_addr, seed, args, rets, saved, proto, on_data=None, cop2=None):
    sp = STACK_TOP - 0x100
    lo, hi = sp - 0x1000 - RAM_BASE, STACK_TOP - RAM_BASE
    m = Machine(bytes(ram), stubs, protos, seed, rets, cop2)
    uc = m.uc
    if on_data:
        # A memory hook that fires on a store in a branch delay slot makes Unicorn run the first instruction of the branch
        # target twice. So hook only the ranges that differ, and stop the run at the first access (on_data's answer is final).
        spans, fn = on_data

        def hit(u, access, a, size, value, _):
            fn(a & 0x1fffffff, size)
            u.emu_stop()
        for st, en in spans:
            for seg in (0, 0x80000000):
                uc.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, hit, begin=seg + st, end=seg + en - 1)
    for i, v in enumerate(args):
        if i < 4: uc.reg_write(REG(4 + i), v)
        else: uc.mem_write((sp + 16 + 4 * (i - 4)) & 0x1fffffff, struct.pack('<I', v))
    uc.reg_write(REG(29), sp)
    uc.reg_write(REG(31), SENTINEL)
    for i, r in enumerate([16, 17, 18, 19, 20, 21, 22, 23, 28, 30]):
        uc.reg_write(REG(r), saved[i])
    before = ram        # the initial RAM; register setup and stack-argument writes lie in the excluded stack window
    try:
        uc.emu_start(fn_addr, 0, count=rets.get('@insn_limit', 200000))   # a setup may raise the limit for long loops
    except UcError as e:
        m.fault = str(e)
        m.last_pc = uc.reg_read(UC_MIPS_REG_PC)
    after = bytes(m.ram) if m.gte else bytes(uc.mem_read(0, RAM_SIZE))
    diff = {}
    CH = 65536
    for c in range(0, RAM_SIZE, CH):
        if before[c:c + CH] == after[c:c + CH]: continue
        for off in range(c, c + CH, 4096):
            if before[off:off + 4096] != after[off:off + 4096]:
                for i in range(off, off + 4096):
                    if before[i] != after[i] and not (lo <= i < hi): diff[RAM_BASE + i] = after[i]
    for a, n in rets.get('@ignore', []):      # '@ignore': working memory that only one of the two writes
        for i in range(a, a + n):
            diff.pop(i, None)
    # '@stack_words': words that receive the address of a local; the two compilers place it differently in their frames
    for a in rets.get('@stack_words', []):
        if RAM_BASE <= a < RAM_BASE + RAM_SIZE - 4 and lo <= struct.unpack_from('<I', after, a - RAM_BASE)[0] - RAM_BASE < hi:
            for i in range(a, a + 4):
                diff.pop(i, None)
    keep = tuple(m.reg(r) for r in [16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30])
    rmask = MASK.get(proto[0], 0xffffffff)
    result = None if proto[0] == 'void' or m.halted or m.fault else m.reg(2) & rmask
    return dict(faultmsg=m.fault, last_pc=getattr(m, 'last_pc', 0), args=args, ret=result, trace=m.trace, halted=m.halted, fault=bool(m.fault), diff=diff, regs=keep,
                regs_ok=keep == tuple(saved[:8] + [saved[8], sp, saved[9]]) or m.halted or bool(m.fault),
                gte=m.gte.state() if m.gte and not m.fault else None)


G = {}      # shared with the worker processes (set before they are forked)


# Functions that cannot be compared with a plain call: they run on registers the original passes in non-ABI ways
# (the render core of text_a1.c keeps its state in s0..s7 and calls handlers through a table).
_INNER = 'internal helper of the render core with its own register convention: runs for real under RenderPolyCommands'
NOT_TESTABLE = {n: _INNER for n in (
    'AdvancePrimPointer', 'LinkPrimToOt', 'GetMinMaxZ', 'SubdivideClosePrimitive', 'ClassifyScreenPoint', 'IsQuadOffScreen',
    'LoadTriangleVertices', 'GetPolyUv', 'FillPolyTextureCoords', 'SetDrawAreaFromRecord', 'RenderPolyHandler', 'RenderPolyHandlerTextured', 'RenderPolyHandler2',
    'RenderPolyHandlerUvOffset', 'RenderPolyHandlerQuad', 'RenderPolyHandlerColourIndexed', 'RenderPolyHandlerSubdivided',
    'RenderPolyHandlerScrolling')}
NOT_TESTABLE['DispatchSubdivision'] = 'unused, and takes its arguments in its own registers: not covered'


CACHE_FILE = 'build/difftest_cache.json'


def _h(*parts):
    h = hashlib.sha256()
    for p in parts:
        h.update(p if isinstance(p, bytes) else str(p).encode())
        h.update(b'|')
    return h.hexdigest()[:24]


def cache_key(n, addr, fsize):
    """Hash of everything that decides the result of a test of `n` except the callee prototypes (stored as deps):
    original and C bytes of the slot (and the overflow copy), real callees, the setup, difftest.py and the run parameters."""
    off = (addr & 0x1fffffff) + HDR - (BASE - RAM_BASE)
    parts = [G['orig'][off:off + fsize], G['new'][off:off + fsize]]
    info = G['ovf_funcs'].get(n)
    if info:
        o = info['addr'] - G['ovf_base']
        parts.append(G['ovf'][o:o + info['size']])
    for rn in sorted(REAL_FUNCS):                   # real callees run their bytes in both images
        ra_ = G['byname'].get(rn)
        if ra_ is None: continue
        sz = max(G['syms'].get(ra_, (rn, 4))[1], 4)
        o2 = (ra_ & 0x1fffffff) + MAIN_HDR - (MAIN_BASE - RAM_BASE)
        parts += [rn, G['main_orig'][o2:o2 + sz], G['main_orig' if not MOD.is_main else 'new'][o2:o2 + sz]]
    qn = '%s:%s' % (MOD.name, n)
    try: setup = inspect.getsource(SETUPS[qn] if qn in SETUPS else SETUPS[n]) if (n in SETUPS or qn in SETUPS) else ''
    except (OSError, TypeError): setup = '?'
    for rn in sorted(REAL_FOR.get(n, ())):
        ra_ = G['byname'].get(rn)
        if ra_ is None: continue
        o2 = (ra_ & 0x1fffffff) + HDR - (BASE - RAM_BASE)
        sz = max(G['syms'].get(ra_, (rn, 4))[1], 4)
        info = G['ovf_funcs'].get(rn)
        parts += [rn, G['orig'][o2:o2 + sz], G['new'][o2:o2 + sz], G['ovf'][info['addr'] - G['ovf_base']:][:info['size']] if info else b'']
    parts += difftest_gte.source_hash_parts()
    parts += [setup, STACK_ARGS.get(n, ''), repr(G['protos'].get(n)), G['self_hash'], G['s'], MOD.name]
    return _h(*parts)


def try_symbolic(n, addr, fsize):
    """Symbolic equivalence (tools/symeq.py, z3) of the original and the C code. Returns the result tag
    ('proved' / 'bounded' / 'unknown' / None when unavailable) and a text."""
    if not G['symok']: return None, ''
    f = '%s/%s.bin' % (MOD.objdir, n)
    if not os.path.exists(f): return None, ''
    import symeq
    off = (addr & 0x1fffffff) + HDR - (BASE - RAM_BASE)
    info = G['ovf_funcs'].get(n)
    proto = G['protos'][n]
    protos, syms = G['protos'], G['syms']

    def nargs_of(t):
        nm = syms.get(t, (None,))[0]
        return len(protos[nm][1]) if nm in protos else 4
    def word_at(a):                                  # code and rodata of the original images (jump tables)
        o = (a & 0x1fffffff) + HDR - (BASE - RAM_BASE)
        if 0 <= o <= len(G['orig']) - 4 and a & 3 == 0: return int.from_bytes(G['orig'][o:o + 4], 'little')
        o = (a & 0x1fffffff) + MAIN_HDR - (MAIN_BASE - RAM_BASE)
        if 0 <= o <= len(G['main_orig']) - 4 and a & 3 == 0: return int.from_bytes(G['main_orig'][o:o + 4], 'little')
        return None
    try:
        return symeq.prove(n, G['orig'][off:off + fsize], addr, open(f, 'rb').read(), info['addr'] if info else addr,
                           MASK.get(proto[0], 0xffffffff), proto[0] == 'void', nargs_of, False, word_at)
    except Exception as e:                          # a bug of the prover must never hide a real result
        return 'unknown', 'symeq error: %r' % (e,)


def test_function(n):
    """test_one(), where a broken setup is the failure of its function and not the end of the run."""
    try:
        return test_one(n)
    except Exception as e:
        return '%-28s HARNESS %s: %s' % (n, type(e).__name__, e), True, None


def test_one(n):
    """Run the differential test for one function; returns (text, failed)."""
    if n in NOT_TESTABLE:
        return '%-28s SKIP (not testable: %s)' % (n, NOT_TESTABLE[n]), False, None
    protos, syms, sym, ranges, new = G['protos'], G['syms'], G['sym'], G['ranges'], G['new']
    out = []
    if n not in protos:
        return '%-28s no prototype found in include/*.h or src/reimpl/*.c' % n, True, None
    addr = G['byname'][n]
    fsize = max(syms.get(addr, (n, 4))[1], 4)
    lo = addr & 0x1fffffff
    if not any(st < lo + fsize and lo < en for st, en in G['ranges']):      # the whole slot, not only its first byte
        return '%-28s SKIP (not reimplemented: original and C are identical here)' % n, False, None
    key = cache_key(n, addr, fsize)
    hit = G['cache'].get(n)
    if hit and hit['key'] == key and hit['n'] >= G['n']             and (hit.get('how', 'run') == 'run' or (G['symok'] and hit.get('symv') == G['symv']))             and all(repr(protos.get(c)) == d for c, d in hit['deps'].items()):
        return '%-28s OK (cached: %s)' % (n, 'symbolic' if hit.get('how') == 'sym' else '%d runs' % hit['n']), False, None
    tag, info = (None, '') if n in REAL_FOR else try_symbolic(n, addr, fsize)
    if tag == 'proved' or (tag == 'bounded' and G['loose_sym']):
        deps = {}                                    # callee prototypes matter only through the call sites, which symeq compares by address
        return '%-28s OK (symbolic %s: %s)' % (n, tag, info), False, dict(key=key, n=10**9, how='sym', symv=G['symv'], deps=deps)
    callees = set()
    inconclusive = 0
    stubs = Stubs()
    for k in list(protos):
        if k.startswith('@'):
            stubs[cb_addr(protos, k[1:])] = k[1:]
            protos[k[1:]] = protos[k]
    real = set(REAL_FOR.get(n, ()))           # callees that run for real in this test (their COP2 is emulated too)
    for ad, (sn, sz) in syms.items():
        if ad == addr or sn in ('start',) or sn in REAL_FUNCS or sn in real: continue
        if sn not in protos:
            continue
        stubs[ad] = sn
    for sn, info in G['ovf_funcs'].items():         # C functions in the overflow area are also called by their overflow address
        if sn != n and sn in protos and sn not in REAL_FUNCS and sn not in real:
            stubs[info['addr']] = sn
    # a stub must have a prototype; calling an unknown function would be an unstubbed real call
    stubs.finish()
    base = build_base(G['orig'], stubs)
    hdr_off = HDR - (BASE - RAM_BASE)
    ovf = G['ovf']
    ovf_range = [(G['ovf_base'] - RAM_BASE, G['ovf_base'] - RAM_BASE + len(ovf))] if ovf else []
    in_ranges = [ad for ad in stubs if any(st < (ad & 0x1fffffff) + 8 and (ad & 0x1fffffff) < en for st, en in ranges + ovf_range)]     # a stub is 8 bytes
    fails = 0; halted = faults = 0; fault_kinds = {}
    # the code that really runs in each image: the function and its real callees (and their overflow copies)
    code_o, code_n = [], []
    for fn_name in [n] + sorted(REAL_FUNCS | real):
        a_ = G['byname'].get(fn_name)
        if a_ is None: continue
        size = max(syms.get(a_, (fn_name, 4))[1], 4)
        code_o.append((a_ & 0x1fffffff, (a_ & 0x1fffffff) + size))
        code_n.append(code_o[-1])
        info = G['ovf_funcs'].get(fn_name)
        if info: code_n.append((info['addr'] & 0x1fffffff, (info['addr'] & 0x1fffffff) + info['size']))
    for t in range(G['n']):
        seed = G['s'] * 1000003 + t
        ram_o, args, rets, saved = prepare(base, stubs, seed, protos[n], n, sym, protos)
        ram_n = bytearray(ram_o)
        for st, en in ranges:                       # swap in the C code, then restore the stubs inside those ranges
            ram_n[st:en] = new[st + hdr_off:en + hdr_off]
        if ovf:
            ram_n[ovf_range[0][0]:ovf_range[0][1]] = ovf
        for ad in in_ranges:
            stubs.install(ram_n, ad)
        run_o, run_n = bytearray(ram_o), bytearray(ram_n)
        sites_o = difftest_gte.patch(run_o, code_o)
        sites_n = difftest_gte.patch(run_n, code_n)
        ra = execute(run_o, stubs, protos, addr, seed, args, rets, saved, protos[n], cop2=sites_o)
        rb = execute(run_n, stubs, protos, addr, seed, args, rets, saved, protos[n], cop2=sites_n)
        if os.environ.get('DIFFTEST_TRACE') and t < int(os.environ['DIFFTEST_TRACE']):      # what the runs call, to check a setup
            out.append('  trace seed=%d args=%s: %s' % (seed, [hex(x) for x in ra['args']], [c[0] for c in ra['trace']]))
        callees.update(c[0] for c in ra['trace'] if isinstance(c[0], str))
        halted += ra['halted']; faults += ra['fault']
        if ra['fault']:
            kk = '%s @%08X' % (ra['faultmsg'][:40], ra['last_pc'])
            fault_kinds[kk] = fault_kinds.get(kk, 0) + 1
        if rets.get('@no_gte'):          # the C does not use the GTE where the original does: only memory and calls count
            for r in (ra, rb):
                r['gte'] = None
                r['trace'] = [c for c in r['trace'] if c[0] != 'cop2']
        probs = [k for k in ('ret', 'trace', 'halted', 'fault', 'diff', 'regs_ok', 'gte') if ra[k] != rb[k]]
        if rb['regs_ok'] is False and 'regs_ok' not in probs: probs.append('regs_ok(new)')
        if rb['fault'] and probs: out.append('    new fault: %s @%08X' % (rb['faultmsg'], rb['last_pc']))
        if probs:
            # The two images differ in the replaced code. If the original itself reads or writes data there (a random
            # pointer), the two runs did not start from the same state, so the case says nothing about the C.
            # Only until the first real failure: after it the function has failed anyway, and the check is slow.
            touched = []
            if not fails:
                execute(run_o, stubs, protos, addr, seed, args, rets, saved, protos[n], cop2=sites_o,
                        on_data=(differing_runs(ram_o, ram_n, ranges + ovf_range), lambda a, size: touched.append(a) if any(
                            ram_o[b] != ram_n[b] for b in range(a, min(a + size, RAM_SIZE))) else None))
            if touched:
                inconclusive += 1
                continue
            fails += 1
            if fails <= 3:
                out.append('  MISMATCH %s seed=%d fields=%s args=%s' % (n, seed, probs, [hex(x) for x in ra['args']]))
                if os.environ.get('DIFFTEST_DUMP'):         # initial bytes behind pointer arguments, to debug a mismatch
                    for i, av in enumerate(ra['args']):
                        if 0x80000000 <= av < 0x80200000 - 0x80:
                            out.append('    arg%d @%08X: %s' % (i, av, bytes(ram_o[av - RAM_BASE:av - RAM_BASE + 0x60]).hex()))
                for k in probs[:2]:
                    ka = k.split('(')[0]
                    if ka == 'diff':
                        keys = sorted(set(ra['diff']) | set(rb['diff']))
                        bad_keys = [x for x in keys if ra['diff'].get(x) != rb['diff'].get(x)][:12]
                        for x in bad_keys:
                            out.append('    mem 0x%08X: orig %s new %s' % (x, ra['diff'].get(x), rb['diff'].get(x)))
                        continue
                    if ka == 'gte':
                        out += ['    gte %s reg %d: orig %08X new %08X' % ('data' if i < 32 else 'ctrl', i % 32, x, y)
                                for i, (x, y) in enumerate(zip(ra['gte'] or (), rb['gte'] or ())) if x != y][:12]
                        continue
                    out.append('    orig %s: %s' % (k, str(ra.get(ka))[:int(os.environ.get('DIFFTEST_WIDE', 300))]))
                    out.append('    new  %s: %s' % (k, str(rb.get(ka))[:int(os.environ.get('DIFFTEST_WIDE', 300))]))
    out.append('%-28s %s  (%d runs, %d halted, %d faults%s)' % (n, 'OK' if not fails else 'FAIL x%d' % fails, G['n'], halted, faults,
                                                           ', %d inconclusive' % inconclusive if inconclusive else ''))
    if fault_kinds: out.append('    fault kinds (original): %s' % fault_kinds)
    entry = None
    if not fails and not inconclusive:              # only passes are cached: a failure is always re-run
        entry = dict(key=key, n=G['n'], deps={c: repr(protos.get(c)) for c in sorted(callees)})
    return '\n'.join(out), bool(fails), entry


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('functions', nargs='*')
    ap.add_argument('-m', '--module', default='main', help='main (default) or ovl1 ... ovl6')
    ap.add_argument('-n', type=int, default=3000)
    ap.add_argument('-s', type=int, default=1)
    ap.add_argument('-j', type=int, default=os.cpu_count() or 1, help='worker processes (default: all cores)')
    ap.add_argument('--no-sym', action='store_true', help='skip the symbolic equivalence check (tools/symeq.py) and always run the random test')
    ap.add_argument('--loose-sym', action='store_true', help='also accept symbolic results with loops unrolled a few times (weak: mutation tests show they miss changes in the loop body)')
    ap.add_argument('--no-cache', action='store_true', help='ignore and do not update build/difftest_cache.json (passes are cached per function)')
    a = ap.parse_args()
    set_module(a.module)
    protos = load_protos()
    syms = load_symbols()
    G.update(protos=protos, syms=syms, byname={n: ad for ad, (n, sz) in syms.items()}, sym=load_all_symbols(), n=a.n, s=a.s,
             self_hash=_h(open(__file__, 'rb').read()), cache={}, symok=False, loose_sym=a.loose_sym, symv='')
    if not a.no_sym:
        try:
            import symeq
            G['symok'], G['symv'] = True, _h(open(symeq.__file__, 'rb').read())
        except ImportError:
            print('z3 not installed (pip3 install z3-solver): symbolic check disabled')
    if os.path.exists(CACHE_FILE) and not a.no_cache:
        try: G['cache'] = json.load(open(CACHE_FILE))
        except (OSError, ValueError): pass
    names = a.functions or MOD.func_bins()
    G['main_orig'] = open('build/main.bin', 'rb').read()
    G['orig'] = open(MOD.orig, 'rb').read()
    G['new'] = open(MOD.out + '.bin', 'rb').read()
    G['ovf'], G['ovf_base'], G['ovf_funcs'] = b'', 0, {}
    if os.path.exists(MOD.out + '.ovf.json'):               # functions larger than their slot, see reimpl_build.py
        info = json.load(open(MOD.out + '.ovf.json'))
        G['ovf'], G['ovf_base'], G['ovf_funcs'] = open(MOD.out + '.ovf', 'rb').read(), info['base'], info['funcs']
    G['ranges'] = refine_ranges(G['orig'], G['new'], diff_ranges(G['orig'], G['new']))
    bad = 0
    if a.j > 1 and len(names) > 1:
        with multiprocessing.get_context('fork').Pool(min(a.j, len(names))) as pool:
            for nm, (text, failed, entry) in zip(names, pool.imap(test_function, names)):
                print(text, flush=True)
                bad += failed
                if entry: G['cache'][nm] = entry
    else:
        for n in names:
            text, failed, entry = test_function(n)
            print(text, flush=True)
            bad += failed
            if entry: G['cache'][n] = entry
    if not a.no_cache:
        json.dump(G['cache'], open(CACHE_FILE, 'w'), indent=0)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
