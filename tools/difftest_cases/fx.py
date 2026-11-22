"""difftest setups for src/reimpl/text_8004A0C8.c (zoom transition and gradient effect).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _prims(ctx):
    """Primitive pool (PrimitiveBufferCursor), its counter and a one-entry ordering table (CurrentOrderingTable)."""
    rng = ctx.rng
    pool = ctx.scratch(0x400)
    ot = ctx.scratch(16)
    ctx.w32(ot, rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], pool)
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 1, 7, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    return pool


def black_rect(ctx):
    """DrawBlackRect(x0, y0, x1, y1)."""
    rng = ctx.rng
    _prims(ctx)
    for i in range(4):
        ctx.args[i] = rng.choice([0, 1, 0x9F, 0xF0, 0x140, 0xFFFF, 0xFFFFFFFF, rng.randrange(-50, 400) & 0xFFFFFFFF])


def trans_step(ctx):
    """StepZoomTransition(): the zoom transition with its draw buffer (eight ordering tables) and texture record."""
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
    ctx.w32(ctx.sym['DrawingBuffer'], buf)
    ctx.w32(ctx.sym['OtBufferSlot'], rng.choice([0, 4, 7, rng.randrange(8)]))
    tex = ctx.scratch(0x40)
    for i in range(0x40):
        ctx.w8(tex + i, rng.getrandbits(8))
    ctx.rets['GetTextureOffset'] = lambda m: tex
    ctx.w32(ctx.sym['ScreenZoom'], rng.choice([0, 1, 29, 30, 100, 511, 512, 1000, 2000, 2001, 2100, 2160, 2161,
                                                -5, 0x7fffffff, rng.randrange(-100, 2300)]) & 0xFFFFFFFF)
    ctx.w32(ctx.sym['ZoomDirection'], rng.choice([-1, -1, 0, 1, 1, 2, -3]) & 0xFFFFFFFF)
    ctx.w32(ctx.sym['TransitionDelay'], rng.choice([0, 0, 0, 1, 5, -1, 0x7fffffff]) & 0xFFFFFFFF)
    ctx.w16(ctx.sym['TransitionStarted'], rng.choice([0, 0, 1, 2]))
    ctx.w16(ctx.sym['TransitionRunning'], rng.getrandbits(16))
    if rng.random() < 0.4:
        # land exactly on / next to the end values (2001 growing, 0 shrinking) after the step
        d = rng.choice([1, -1])
        target = rng.choice([2000, 2001, 2002]) if d > 0 else rng.choice([-1, 0, 1])
        cand = [v for v in range(-300, 2300)
                if v + min(max(int(v / 30), 3), 0x46) * 4 * d == target]
        if cand:
            ctx.w32(ctx.sym['ScreenZoom'], rng.choice(cand) & 0xFFFFFFFF)
            ctx.w32(ctx.sym['ZoomDirection'], d & 0xFFFFFFFF)
            ctx.w32(ctx.sym['TransitionDelay'], 0)
            ctx.w16(ctx.sym['TransitionStarted'], 0)


def trans_full(ctx):
    """DrawZoomTransition(): the texture quad function writes its result pointer (see difftest.py, _quad_out)."""
    rng = ctx.rng
    tex = ctx.scratch(0x440)
    ctx.rets['GetTextureOffset'] = lambda m: tex
    ctx.w32(ctx.sym['ScreenZoom'], rng.choice([0, 1, 0x32, 0x33, 0x64, 0xFF, 0x100, 0x1234, -7, 2000,
                                                rng.randrange(-100, 300)]) & 0xFFFFFFFF)
    ctx.w16(ctx.sym['TransitionRunning'], rng.getrandbits(16))


def trans_start(ctx):
    """StartTransitionCallback()."""
    rng = ctx.rng
    ctx.w32(ctx.sym['TransitionStartCallback'], rng.choice([0, ctx.cb('FxCallbackFn')]))
    ctx.w32(ctx.sym['TransitionArg0'], rng.getrandbits(32))
    ctx.w32(ctx.sym['TransitionArg1'], rng.getrandbits(32))
    ctx.w16(ctx.sym['TransitionStarted'], rng.getrandbits(16))


def gradient(ctx):
    """UpdateGradientEffect(fx)."""
    rng = ctx.rng
    fx, noise = ctx.scratch(0x40), ctx.scratch(16)
    ctx.w32(fx + 0x38, noise)
    for i in range(4):
        ctx.w32(noise + 4 * i, rng.choice([0, 0xFFF, 0xFDF, 0x1000, rng.getrandbits(12), rng.getrandbits(32)]))
    scene, level = ctx.scratch(0x40), ctx.scratch(0x80)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x58, rng.choice([0, 2, 3, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['GradientEffectFlags'], rng.getrandbits(16))
    ctx.rets['GetVehicleMode'] = lambda m: m.rng.choice([0, 0, 0, 1, 5, m.rng.getrandbits(32)])
    ctx.args[0] = fx


def ctl_setup(ctx, wait_loop=False):
    """WaitForControllers(mask) / PollControllers(mask, wait): the four controller callbacks (some missing) and the idle hook."""
    rng = ctx.rng
    table = ctx.sym['SoundControlFunctions']
    ctrl = ctx.cb('SoundCtlFn')
    slots = [rng.choice([0, ctrl, ctrl]) for _ in range(4)]
    for i, v in enumerate(slots):
        ctx.w32(table + 4 * i, v)
    ctx.w32(ctx.sym['IdleHook'], rng.choice([0, ctx.cb('OverlayFn')]))
    ctx.rets['SoundCtlFn'] = lambda m: m.rng.choice([0, 0, 1, 5, 0x10000, 0x10001, m.rng.getrandbits(32)])
    mask = rng.choice([0, 1, 2, 4, 8, 3, 5, 0xF, rng.getrandbits(4), rng.getrandbits(32)])
    if wait_loop:
        live = [i for i in range(4) if slots[i]]
        livemask = sum(1 << i for i in live)      # the function does not check the table for empty entries
        mask &= livemask | ~0xF
        mask &= livemask if live else 0
        if mask == 0 and live and rng.random() < 0.8:
            mask = livemask
    ctx.args[0] = mask
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 0x10000, 0xFFFF, rng.getrandbits(32)])


def pad_word(ctx):
    """DrawMessageSetA / DrawMessageSetB: first word of the pad port table."""
    ctx.w32(ctx.sym['PadPorts'], ctx.rng.choice([0, 1, 2, 3, 0x100, 0xFFFFFFFF, ctx.rng.getrandbits(32)]))


def fx_frame(ctx):
    """UpdateScreenTransition(): transition mode, effect flags, level object and the scene byte."""
    rng = ctx.rng
    ctx.w16(ctx.sym['TransitionRunning'], rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['GradientEffectFlags'], rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x0F, 0x10, 0x11, 0x12, 0x13, rng.getrandbits(8)]))
    scene, level = ctx.scratch(0x40), ctx.scratch(0x80)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x58, rng.choice([0, 2, 3, 1, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(level + 0x28, rng.getrandbits(16))
    ctx.w32(ctx.sym['EffectSlotList'], ctx.scratch(0x20))
    slot = ctx.scratch(0x40)
    ctx.rets['AllocFileSlot'] = lambda m: m.rng.choice([0, slot, slot])
    ctx.rets['StepZoomTransition'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.rets['DrawZoomTransition'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.rets['MapCellTypeToByte'] = lambda m: m.rng.choice([0, 3, 5, 0x103, 0x105, 4, m.rng.getrandbits(32)])


SETUPS = {
    'DrawBlackRect': black_rect,
    'StepZoomTransition': trans_step,
    'DrawZoomTransition': trans_full,
    'StartTransitionCallback': trans_start,
    'UpdateGradientEffect': gradient,
    'DrawMessageSetA': pad_word,
    'DrawMessageSetB': pad_word,
    'UpdateScreenTransition': fx_frame,
    'WaitForControllers': lambda ctx: ctl_setup(ctx, True),
    'PollControllers': ctl_setup,
}

STACK_ARGS = {
    'MeasureText': {2: (0, 0)},                 # the text size record, filled by the native stub
    'QueueTexturedQuad': {0: 0, 1: 8, 3: 3},     # result pointer (filled by the native stub), RECT, rgb
}
