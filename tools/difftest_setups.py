"""Per-function test setup for tools/difftest.py.

A setup receives a Ctx (see difftest.py) after the random memory and the arguments have been made and
may overwrite them, to reach states that purely random data practically never produces (valid structures,
small counters, function pointers). Use symbol names from symbol_addrs.txt via ctx.sym[name].
"""


def menus_depth(ctx):
    """Menu stack depth near the limits: -2..8 (valid range is 0..5)."""
    ctx.w16(ctx.sym['Menus_Depth'], ctx.rng.choice([-2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8]))


def overlay_load(ctx):
    """OverlayDesc objects for Overlay_Load: the argument, and the currently active overlay (or none)."""
    rng = ctx.rng

    def make_desc(ident, request):
        d = ctx.scratch(0x14)
        ctx.w32(d + 0, rng.getrandbits(32))      # load address
        ctx.w32(d + 4, request)
        ctx.w32(d + 8, ctx.cb('OverlayFn'))      # init
        ctx.w32(d + 12, ctx.cb('OverlayFn'))     # exit
        ctx.w16(d + 16, ident)
        return d

    def make_request():
        r = ctx.scratch(0x14)
        ctx.w16(r + 16, rng.getrandbits(16))
        return r

    ident = rng.choice([0, 1, 2, 5, 0x7fff, -1])
    new = make_desc(ident, make_request())
    ctx.args[0] = new
    if rng.random() < 0.3:
        ctx.w32(ctx.sym['Overlay_Current'], 0)
    else:
        same = rng.random() < 0.4
        cur = make_desc(ident if same else rng.choice([3, 4, 6, 9, 0x1234]), make_request())
        ctx.w32(ctx.sym['Overlay_Current'], cur)


def fileio_handler(ctx):
    """A slot object with a request record behind it; the slot allocator sometimes fails."""
    slot = ctx.scratch(0x40)
    req = ctx.scratch(0x20)
    ctx.w32(slot + 0x38, req)
    ctx.rets['func_80050364'] = lambda m: 0 if m.rng.random() < 0.2 else slot


def iff_setup(ctx):
    """An IFF stream in memory, a table of chunk definitions and handler results."""
    rng = ctx.rng
    ids = [b'ABCD', b'ABXD', b'XYZW', b'QRST', b'FOOO', b'BARZ']
    names = [b'ABCD', b'A??D', b'XYZW', b'FOOO', b'BAR?', b'????']
    chosen = rng.sample(names, rng.randrange(0, 5))
    table = ctx.scratch(8 * (len(chosen) + 1))
    for i, n in enumerate(chosen):
        sa = ctx.scratch(8)
        ctx.wbytes(sa, n + bytes([0]))
        ctx.w32(table + 8 * i, sa)
        ctx.w32(table + 8 * i + 4, ctx.cb('IffHandler'))
    ctx.w32(table + 8 * len(chosen), 0)
    ctx.w32(table + 8 * len(chosen) + 4, 0)

    chunks = b''
    for _ in range(rng.randrange(0, 6)):
        data = bytes(rng.getrandbits(8) for _ in range(rng.randrange(0, 10)))
        chunks += rng.choice(ids) + len(data).to_bytes(4, 'big') + data + (bytes([0]) if len(data) & 1 else b'')
    form_size = 4 + len(chunks)
    if rng.random() < 0.25:
        form_size += rng.randrange(-6, 7)
    magic = b'FORM' if rng.random() > 0.15 else b'FORX'
    stream = magic + (form_size & 0xffffffff).to_bytes(4, 'big') + b'ILBM' + chunks + bytes(16)
    base = ctx.scratch(len(stream))
    ctx.wbytes(base, stream)
    ctx.args[0] = base
    ctx.args[1] = table
    ctx.rets['IffHandler'] = lambda m: m.rng.choice([0, 0, 0, 0, 0x10000, 1, 0xffff, 0x7fff0000])


def strings_func(ctx):
    """Globals of strings.c that live in the initialised data area."""
    rng = ctx.rng
    ctx.w16(ctx.sym['D_8006A080'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_8006A082'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_8006A084'], rng.getrandbits(32))


def mcd_setup_entry(ctx):
    ctx.w16(ctx.sym['D_80069FAA'], ctx.rng.getrandbits(16))


def sfx_handler(ctx):
    rng = ctx.rng
    s = ctx.scratch(8)
    ctx.wbytes(s, b'S' + str(rng.randrange(0, 1000)).encode() + bytes([0]))
    ctx.args[1] = s
    idx = ctx.scratch(4)
    ctx.w16(idx, rng.choice([0, 1, 2, 3, 5, 9, 15]))
    ctx.args[3] = idx
    ctx.rets['func_8003F7D4'] = lambda m: m.rng.choice([0xffffffff, 0, 1, 7, 0x1234, 0x7fffffff])


def sfx_alloc(ctx):
    ctx.w32(ctx.sym['Sfx_Handles'] + 8, ctx.rng.choice([0xffffffff, 0xffffffff, 0, 5]))
    ctx.rets['SpuMalloc'] = lambda m: m.rng.choice([0xffffffff, 0, 0x1000, 0x12345678])


def sfx_setup(ctx):
    rng = ctx.rng
    ctx.args[2] = rng.choice([0, 1, 2, 3, 4, 7, 0xffff, 0x10002, 0x20003])
    ctx.args[0] = rng.choice([0, 1, 5, 17, 100, 255])
    for i in range(8):
        ctx.w32(ctx.sym['Sfx_Handles'] + 4 * i, rng.choice([0xffffffff, 0xffffffff, 0, 7, 0x1234]))
    ctx.w16(ctx.sym['Sfx_Flags'], rng.getrandbits(16))


SETUPS = {
    'Menus_Push': menus_depth,
    'Menus_Pop': menus_depth,
    'Overlay_Load': overlay_load,
    'FileIoHandler': fileio_handler,
    'IFF_Setup': iff_setup,
    'Strings_Func': strings_func,
    'Mcd_SetupEntry': mcd_setup_entry,
    'SFX_Handler': sfx_handler,
    'SFX_AllocSpuMemory': sfx_alloc,
    'SFX_Setup': sfx_setup,
}


# Number of bytes at a stack address passed to a stubbed function that are meaningful (instead of a string).
# {callee: {argument index: byte count}}
STACK_ARGS = {
    'IFF_Setup': {2: 2},
}
