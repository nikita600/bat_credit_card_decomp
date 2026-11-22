"""difftest setups for src/reimpl/text_8004CFC8.c (debug console and friends).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _flags(ctx):
    ctx.w32(ctx.sym['DebugConsoleFlags'], ctx.rng.choice([0, 1, 1, 2, 3, 3, ctx.rng.getrandbits(32)]))


def _hooks(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['ConsoleOutputHook'], rng.choice([0, ctx.cb('ConOutFn'), ctx.cb('ConOutFn')]))
    ctx.w32(ctx.sym['ConsoleHaltHook'], rng.choice([0, ctx.cb('HaltHookFn')]))
    ctx.w32(ctx.sym['ConsolePauseHook'], rng.choice([0, ctx.cb('PauseHookFn')]))


def con_flush(ctx):
    """SendConsoleLinesToHook(count): the output hook must exist."""
    rng = ctx.rng
    _flags(ctx)
    ctx.w32(ctx.sym['ConsoleOutputHook'], ctx.cb('ConOutFn'))
    ctx.w16(ctx.sym['ConsoleLastLine'], rng.choice([0, 1, 63, 64, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 1, 2, 5, 64, 70, 0x7FFF, 0xFFFF, 0x8000, 0x10003, rng.getrandbits(32)])
    # the argument is a 16 bit value: keep the loop short
    if (ctx.args[0] & 0xFFFF) < 0x8000:
        ctx.args[0] = (ctx.args[0] & 0xFFFF) % 100 | (ctx.args[0] & 0xFFFF0000)


def with_hooks(ctx):
    _flags(ctx)
    _hooks(ctx)
    ctx.w16(ctx.sym['ConsoleWriteLine'], ctx.rng.choice([0, 1, 62, 63, 64, ctx.rng.getrandbits(16)]))


def exception_msg(ctx):
    """AddDebugMessage(msg): messages around the 0x3C character line limit."""
    rng = ctx.rng
    with_hooks(ctx)
    n = rng.choice([0, 1, 10, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x50])
    s = ctx.scratch(0x60)
    for i in range(n):
        ctx.w8(s + i, rng.randrange(0x41, 0x5B))
    ctx.w8(s + n, 0)
    ctx.args[0] = s
    ctx.rets['strlen'] = lambda m: m.rng.choice([n, n, 0x3B, 0x3C, 0x3D, 0x3E, 0x100])     # stubbed: decides the branch


def exception_fmt(ctx):
    """AddConsoleMessage / AddDebugMessageByKind(fmt, kind, ...): short format strings with integer conversions."""
    rng = ctx.rng
    with_hooks(ctx)
    s = ctx.scratch(0x20)
    for i, ch in enumerate(rng.choice([b'v=%d w=%d', b'plain', b'%d', b'%x %x %x'])):
        ctx.w8(s + i, ch)
    ctx.w8(s + 12, 0)
    ctx.args[0] = s
    ctx.args[1] = rng.choice([0, 1, 2, 2, 3, 3, 4, 0xFFFF, 0x10001, -1 & 0xFFFFFFFF])
    ctx.args[2] = rng.choice([1, 0x12, 0xABCDEF, rng.getrandbits(32)])
    ctx.args[3] = rng.choice([2, 0x34, rng.getrandbits(32)])


def _vram_rect(ctx):
    rng = ctx.rng
    r = ctx.scratch(8)
    ctx.w16(r, rng.choice([0, 16, 100, 512, 1000, 1008, 1023, 1024, rng.randrange(0, 1100)]))
    ctx.w16(r + 2, rng.choice([0, 16, 240, 496, 500, 511, 512, rng.randrange(0, 560)]))
    ctx.w16(r + 4, rng.choice([0, 1, 15, 16, 17, 32, 64, 256, 1024, 1100, rng.randrange(0, 1100)]))
    ctx.w16(r + 6, rng.choice([0, 1, 15, 16, 17, 32, 240, 512, 600, rng.randrange(0, 600)]))
    return r


def _grid(ctx):
    """The VRAM cell map with some used cells."""
    rng = ctx.rng
    base = ctx.sym['VramCellMap']
    dens = rng.choice([0, 0.02, 0.2])
    for i in range(64 * 32):
        ctx.w8(base + i, rng.randrange(0x80, 0x100) if rng.random() < dens else 0)


def vram_rect(ctx):
    """AreVramCellsFree / MarkVramCells / ReserveVramRect (rect, value)."""
    _grid(ctx)
    ctx.args[0] = _vram_rect(ctx)
    if len(ctx.args) > 1:
        ctx.args[1] = ctx.rng.getrandbits(32)
    ctx.w32(ctx.sym['VramBlockCounter'], ctx.rng.choice([0, 1, 0x7F, 0x80, ctx.rng.getrandbits(32)]))


def cells_out(ctx):
    """PixelRectToCells(in, out)"""
    ctx.args[0] = _vram_rect(ctx)
    ctx.args[1] = ctx.scratch(8)


def align_test(ctx):
    """CheckVramAlignment(rect, cols, rows): the divisors must not be zero (the original traps)."""
    rng = ctx.rng
    ctx.args[0] = _vram_rect(ctx)
    ctx.args[1] = rng.choice([1, 2, 16, 64, 0x3FF, 0x400, 0x401, 0x8000, 0xFFFF, rng.randrange(1, 70000)])
    ctx.args[2] = rng.choice([1, 2, 16, 32, 64, 0xFFFF, rng.randrange(1, 70000)])
    if (ctx.args[1] & 0xFFFF) == 0:
        ctx.args[1] = 1
    if (ctx.args[2] & 0xFFFF) == 0:
        ctx.args[2] = 1


def vram_place(ctx):
    """FindVramPlace(x, y, entry, mode, w, h, alignX, alignY): the search loop with stubbed tests."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 0, 16, 0x3F0, 0x400, 0x500, 0xFFF0, rng.randrange(0, 1100)])
    ctx.args[1] = rng.choice([0, 0, 16, 0x1F0, 0x200, 0x300, 0xFFF0, rng.randrange(0, 560)])
    ctx.args[2] = ctx.scratch(0x24)
    ctx.args[3] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0xFFFFFFFF])
    ctx.args[4] = rng.choice([0, 1, 4, 16, 64, 100, 255, 256, 1000, 0xFFFF, 0x10010, rng.getrandbits(32)])
    ctx.args[5] = rng.choice([0, 1, 16, 64, 240, 256, 511, 512, 0xFFFF, rng.getrandbits(32)])
    ctx.args[6] = rng.getrandbits(32)
    ctx.args[7] = rng.getrandbits(32)
    p_ok = rng.choice([0.05, 0.3, 0.9])
    ctx.rets['CheckVramAlignment'] = lambda m: m.rng.choice([0x10000, 0, 1, 1, 1]) if m.rng.random() < 0.9 else 0
    ctx.rets['AreVramCellsFree'] = lambda m: (m.rng.choice([1, 0x10001]) if m.rng.random() < p_ok else m.rng.choice([0, 0x10000]))


def place_wrap(ctx):
    """AllocVramPicture / E494 / E4EC / E544(entry, w, h)"""
    ctx.rets['FindVramPlace'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(32)])


def slot_table(ctx):
    rng = ctx.rng
    n = rng.choice([0, 1, 4, 8, 64, 0x10001, 0xFFFF, 0x8000])
    ctx.w16(ctx.sym['TextureSlotRows'], n)
    tbl = ctx.scratch(0x200)
    ctx.w32(ctx.sym['TextureSlotTable'], tbl)
    for i in range(0x100):
        ctx.w16(tbl + 2 * i, rng.choice([0xFFFF, 0xFFFF, 0, i, rng.getrandbits(16)]))
    return tbl


def entry_state(ctx):
    """FreeVramEntry / E60C(entry) / E678: entry in a state, with its slot number."""
    rng = ctx.rng
    e = ctx.scratch(0x24)
    for i in range(9):
        ctx.w32(e + 4 * i, rng.getrandbits(32))
    ctx.w32(e + 0x20, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0xFFFFFFFF]))
    ctx.w16(e + 0x1E, rng.randrange(0, 0x100))
    slot_table(ctx)
    ctx.args[0] = e


def asset_entry(ctx):
    rng = ctx.rng
    e = ctx.scratch(0x20)
    ctx.w32(e, rng.getrandbits(32))
    ctx.w32(e + 4, rng.getrandbits(32))
    ctx.w32(e + 8, rng.choice([0, 0x80100000]))
    ctx.w16(e + 0x10, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['AssetDebugFlags'], rng.getrandbits(16))
    ctx.args[0] = e


def slot_init(ctx):
    """CreateVramSlotTable(size)"""
    rng = ctx.rng
    ctx.w32(ctx.sym['TextureSlotTable'], rng.choice([0, ctx.scratch(0x200)]))
    ctx.args[0] = rng.choice([0, 1, 15, 16, 17, 100, 0x100, 0x3FF, 0x10000, 0x10005, 0x1000F, rng.randrange(0, 0x3F0)])
    buf = ctx.hscratch(0x1000)
    ctx.rets['AllocMemory'] = lambda m: m.rng.choice([0, buf, buf])
    ctx.rets['FindVramPlace'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])


def debug_printf(ctx):
    """DebugPrintf(fmt, a, b, c): random formats from the supported conversions and the odd ones."""
    rng = ctx.rng
    ctx.w32(ctx.sym['PrintCharHook'], rng.choice([0, ctx.cb('ConCharFn'), ctx.cb('ConCharFn'), ctx.cb('ConCharFn')]))
    toks = [b'ab', b'x', b'%c', b'%s', b'%d', b'%i', b'%u', b'%x', b'%ld', b'%li', b'%lu', b'%lx', b'%l', b'%lz',
            b'%%', b'%q', b'%', b'%5d', b'!']
    fmt = b''.join(rng.choice(toks) for _ in range(rng.randrange(0, 5)))
    f = ctx.scratch(0x40)
    for i, ch in enumerate(fmt):
        ctx.w8(f + i, ch)
    ctx.w8(f + len(fmt), 0)
    s1, s2 = ctx.scratch(0x20), ctx.scratch(0x20)
    for sp in (s1, s2):
        txt = bytes(rng.randrange(0x20, 0x7F) for _ in range(rng.choice([0, 1, 4, 9])))
        for i, ch in enumerate(txt):
            ctx.w8(sp + i, ch)
        ctx.w8(sp + len(txt), 0)
    nums = [0, 1, 7, 9, 10, 99, 100, 255, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x10000, 12345, 99999, 100000, 0x7FFFFFFF,
            0x80000000, 0xFFFFFFFF, 0xFFFF8000, 1000000000, 999999999]
    ctx.args[0] = f
    for i in (1, 2, 3):
        ctx.args[i] = rng.choice(nums + [s1, s2, rng.getrandbits(32), rng.randrange(0, 0x30000)])
    ctx.rets['ConCharFn'] = lambda m: (m.reg(4) + m.rng.choice([1, 1, 1, 0, 2])) & 0xFFFFFFFF


def grid_dump(ctx):
    _grid(ctx)


SETUPS = {
    'DebugPrintf': debug_printf,
    'FindVramPlace': vram_place,
    'AllocVramPicture': place_wrap,
    'AllocVramPictureAligned': place_wrap,
    'AllocVramRegionMode2': place_wrap,
    'AllocVramRegionMode3': place_wrap,
    'FreeVramEntry': entry_state,
    'ReleaseVramEntry': entry_state,
    'AllocVramSlot': entry_state,
    'UnloadAsset': asset_entry,
    'CreateVramSlotTable': slot_init,
    'PixelRectToCells': cells_out,
    'PrintVramMap': grid_dump,
    'PrintVramMapCompact': grid_dump,
    'AreVramCellsFree': vram_rect,
    'CheckVramAlignment': align_test,
    'MarkVramCells': vram_rect,
    'ReserveVramRect': vram_rect,
    'SendConsoleLinesToHook': con_flush,
    'SendHookCommand': with_hooks,
    'HaltProgram': with_hooks,
    'DebugPause': with_hooks,
    'DebugPutChar': with_hooks,
    'AddDebugMessage': exception_msg,
    'AddConsoleMessage': exception_fmt,
    'AddDebugMessageByKind': exception_fmt,
}

def _line(uc, addr):
    """The whole formatted line (up to 0x40 bytes, to the terminating zero)."""
    out = bytearray()
    for i in range(0x40):
        b = bytes(uc.mem_read((addr + i) & 0x1fffffff, 1))[0]
        out.append(b)
        if b == 0:
            break
    return bytes(out)


STACK_ARGS = {'AddDebugMessage': {0: _line}}
