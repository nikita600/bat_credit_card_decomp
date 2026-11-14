"""difftest setups for src/reimpl/text_8004CFC8.c (debug console and friends).

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""


def _flags(ctx):
    ctx.w32(ctx.sym['D_80069F80'], ctx.rng.choice([0, 1, 1, 2, 3, 3, ctx.rng.getrandbits(32)]))


def _hooks(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['D_8006A12C'], rng.choice([0, ctx.cb('ConOutFn'), ctx.cb('ConOutFn')]))
    ctx.w32(ctx.sym['D_8006A130'], rng.choice([0, ctx.cb('HaltHookFn')]))
    ctx.w32(ctx.sym['D_8006A134'], rng.choice([0, ctx.cb('PauseHookFn')]))


def con_flush(ctx):
    """func_8004D0F8(count): the output hook must exist."""
    rng = ctx.rng
    _flags(ctx)
    ctx.w32(ctx.sym['D_8006A12C'], ctx.cb('ConOutFn'))
    ctx.w16(ctx.sym['D_8006A128'], rng.choice([0, 1, 63, 64, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 1, 2, 5, 64, 70, 0x7FFF, 0xFFFF, 0x8000, 0x10003, rng.getrandbits(32)])
    # the argument is a 16 bit value: keep the loop short
    if (ctx.args[0] & 0xFFFF) < 0x8000:
        ctx.args[0] = (ctx.args[0] & 0xFFFF) % 100 | (ctx.args[0] & 0xFFFF0000)


def with_hooks(ctx):
    _flags(ctx)
    _hooks(ctx)
    ctx.w16(ctx.sym['D_80069F94'], ctx.rng.choice([0, 1, 62, 63, 64, ctx.rng.getrandbits(16)]))


def exception_msg(ctx):
    """Debug_Exception(msg): messages around the 0x3C character line limit."""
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
    """func_8004D278 / Debug_Exception_2(fmt, kind, ...): short format strings with integer conversions."""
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


def font_open(ctx):
    _flags(ctx)


SETUPS = {
    'func_8004D0F8': con_flush,
    'func_8004D40C': with_hooks,
    'Core_HaltProgram': with_hooks,
    'Debug_Pause': with_hooks,
    'Asset_Loading_Func': with_hooks,
    'Debug_Exception': exception_msg,
    'func_8004D278': exception_fmt,
    'Debug_Exception_2': exception_fmt,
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


STACK_ARGS = {'Debug_Exception': {0: _line}}
