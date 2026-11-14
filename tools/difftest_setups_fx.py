"""difftest setups for src/reimpl/text_8004A0C8.c (zoom transition and gradient effect).

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""


def _prims(ctx):
    """Primitive pool (D_8006A098), its counter and a one-entry ordering table (D_8006A08C)."""
    rng = ctx.rng
    pool = ctx.scratch(0x400)
    ot = ctx.scratch(16)
    ctx.w32(ot, rng.getrandbits(32))
    ctx.w32(ctx.sym['D_8006A098'], pool)
    ctx.w32(ctx.sym['D_80069FC8'], rng.choice([0, 1, 7, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_8006A08C'], ot)
    return pool


def black_rect(ctx):
    """func_8004A0C8(x0, y0, x1, y1)."""
    rng = ctx.rng
    _prims(ctx)
    for i in range(4):
        ctx.args[i] = rng.choice([0, 1, 0x9F, 0xF0, 0x140, 0xFFFF, 0xFFFFFFFF, rng.randrange(-50, 400) & 0xFFFFFFFF])


def trans_step(ctx):
    """func_8004A178(): the zoom transition with its draw buffer (eight ordering tables) and texture record."""
    rng = ctx.rng
    _prims(ctx)
    buf = ctx.scratch(0xC0)
    for i in range(8):
        ob = ctx.scratch(0x20)
        ctx.w32(ob, ctx.scratch(16))
        ctx.w32(ob + 4, rng.getrandbits(8))
        ctx.w32(ob + 8, rng.getrandbits(32))
        ctx.w32(ob + 0xC, ctx.scratch(0x400))
        ctx.w32(ob + 0x10, rng.getrandbits(32))
        ctx.w32(buf + 0x94 + 4 * i, ob)
    ctx.w32(ctx.sym['D_8006A0A0'], buf)
    ctx.w32(ctx.sym['D_8006A094'], rng.choice([0, 4, 7, rng.randrange(8)]))
    tex = ctx.scratch(0x40)
    for i in range(0x40):
        ctx.w8(tex + i, rng.getrandbits(8))
    ctx.rets['Texture_GetUnkOffset'] = lambda m: tex
    ctx.w32(ctx.sym['D_80062B48'], rng.choice([0, 1, 29, 30, 100, 511, 512, 1000, 2000, 2001, 2100, 2160, 2161,
                                                -5, 0x7fffffff, rng.randrange(-100, 2300)]) & 0xFFFFFFFF)
    ctx.w32(ctx.sym['D_80062B4C'], rng.choice([-1, -1, 0, 1, 1, 2, -3]) & 0xFFFFFFFF)
    ctx.w32(ctx.sym['D_80062B50'], rng.choice([0, 0, 0, 1, 5, -1, 0x7fffffff]) & 0xFFFFFFFF)
    ctx.w16(ctx.sym['D_80069F3E'], rng.choice([0, 0, 1, 2]))
    ctx.w16(ctx.sym['D_80069F3C'], rng.getrandbits(16))
    if rng.random() < 0.4:
        # land exactly on / next to the end values (2001 growing, 0 shrinking) after the step
        d = rng.choice([1, -1])
        target = rng.choice([2000, 2001, 2002]) if d > 0 else rng.choice([-1, 0, 1])
        cand = [v for v in range(-300, 2300)
                if v + min(max(int(v / 30), 3), 0x46) * 4 * d == target]
        if cand:
            ctx.w32(ctx.sym['D_80062B48'], rng.choice(cand) & 0xFFFFFFFF)
            ctx.w32(ctx.sym['D_80062B4C'], d & 0xFFFFFFFF)
            ctx.w32(ctx.sym['D_80062B50'], 0)
            ctx.w16(ctx.sym['D_80069F3E'], 0)


def trans_full(ctx):
    """func_8004A66C(): the texture quad function writes its result pointer (see difftest.py, _quad_out)."""
    rng = ctx.rng
    tex = ctx.scratch(0x440)
    ctx.rets['Texture_GetUnkOffset'] = lambda m: tex
    ctx.w32(ctx.sym['D_80062B48'], rng.choice([0, 1, 0x32, 0x33, 0x64, 0xFF, 0x100, 0x1234, -7, 2000,
                                                rng.randrange(-100, 300)]) & 0xFFFFFFFF)
    ctx.w16(ctx.sym['D_80069F3C'], rng.getrandbits(16))


def trans_start(ctx):
    """func_8004A740()."""
    rng = ctx.rng
    ctx.w32(ctx.sym['D_80069F38'], rng.choice([0, ctx.cb('FxCallbackFn')]))
    ctx.w32(ctx.sym['D_80062B40'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_80062B44'], rng.getrandbits(32))
    ctx.w16(ctx.sym['D_80069F3E'], rng.getrandbits(16))


def gradient(ctx):
    """func_8004A784(fx)."""
    rng = ctx.rng
    fx, noise = ctx.scratch(0x40), ctx.scratch(16)
    ctx.w32(fx + 0x38, noise)
    for i in range(4):
        ctx.w32(noise + 4 * i, rng.choice([0, 0xFFF, 0xFDF, 0x1000, rng.getrandbits(12), rng.getrandbits(32)]))
    scene, level = ctx.scratch(0x40), ctx.scratch(0x80)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x58, rng.choice([0, 2, 3, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_80069F40'], rng.getrandbits(16))
    ctx.rets['func_800B1D18'] = lambda m: m.rng.choice([0, 0, 0, 1, 5, m.rng.getrandbits(32)])
    ctx.args[0] = fx


SETUPS = {
    'func_8004A0C8': black_rect,
    'func_8004A178': trans_step,
    'func_8004A66C': trans_full,
    'func_8004A740': trans_start,
    'func_8004A784': gradient,
}

STACK_ARGS = {
    'func_8002AE54': {0: 0, 1: 8, 3: 3},     # result pointer (filled by the native stub), RECT, rgb
}
