"""difftest setups for src/reimpl/ovl2/ovl2_player.c, part 2 (status, set-up, script interpreter), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
STACK_ARGS = {'strcpy': {0: 0}}


def _rnd(ctx, addr, n):
    for off in range(0, n, 4):
        ctx.w32(addr + off, ctx.rng.getrandbits(32))


def _pdef(ctx, size=0x60):
    """An actor kind record with small counters."""
    rng = ctx.rng
    d = ctx.hscratch(size)
    for off in range(0, size, 4):
        ctx.w32(d + off, rng.choice([0, 1, 2, 0x64, 0x65, 0xFF, rng.getrandbits(32)]))
    return d


def _pa(ctx, with_obj=False):
    """An actor block with a kind record (0x64), an animation block (0x68, 0x1200 bytes) and an optional carried object (0x4C)."""
    rng = ctx.rng
    a = ctx.hscratch(0xA0)
    for off in range(0, 0xA0, 4):
        ctx.w32(a + off, rng.choice([0, 1, 2, rng.getrandbits(16), rng.getrandbits(32)]))
    d = _pdef(ctx)
    anim = ctx.hscratch(0x1200)
    ctx.w16(anim, rng.getrandbits(16))
    ctx.w16(anim + 2, rng.choice([0x27, 0x31, 0x52, rng.getrandbits(8)]))
    ctx.w32(a + 0x64, d)
    ctx.w32(a + 0x68, anim)
    ctx.w32(a + 0x4C, 0)
    if with_obj:
        o = ctx.hscratch(0x40)
        m = ctx.hscratch(0x140)
        _rnd(ctx, m, 0x140)
        ctx.w32(o + 0x38, m)
        ctx.w32(a + 0x4C, o)
    return a, d, anim


def status(ctx):
    """UpdatePlayerStatus(actor, fsm, p): the level counter ClockSeconds against its old value LastTickPhase, tick counters at their edges."""
    rng = ctx.rng
    a, d, anim = _pa(ctx, with_obj=rng.random() < 0.6)
    ctx.w32(a + 0x58, rng.choice([0, 2, 4, 0x18, 0x10000000, 0x200000, 0x2020, 0x20, 0x2000, 0x1C, rng.getrandbits(32)]) | rng.choice([0, 0x200000, 2]))
    for off in (0x5C, 0x5D, 0x5E):
        ctx.w8(a + off, rng.choice([0, 1, 2]))
    ctx.w16(a + 0x48, rng.choice([0, 1, 2, 5]))
    ctx.w16(a + 0x94, rng.choice([0, 1, 2, 3, 0xC8, 0xFFFF]))
    ctx.w16(a + 0x46, rng.choice([0, 0xFFFE, 0xFFFF, 5]))
    ctx.w8(d + 0x26, rng.choice([0, 0x63, 0x64, 0x65, 0x66, 0xFF]))
    ctx.w8(d + 0x27, rng.choice([0xE, 9, 10, 11, 12, 13, 15, 18, 0, 20]))
    ctx.w32(d + 0x30, rng.choice([0, 1, 0xC0, 0x40, rng.getrandbits(16), rng.getrandbits(32)]))
    cur = rng.getrandbits(8)
    ctx.w8(ctx.sym['ClockSeconds'], cur)
    ctx.w8(ctx.sym['LastTickPhase'], cur if rng.random() < 0.4 else rng.getrandbits(8))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0x20, 0x20, 0, 5]))
    ctx.w8(ctx.sym['EnergyTickCounter'], rng.choice([19, 39, 0, 255, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['LevelTickCounter'], rng.choice([0, 9, 10, 19, 20, 29, 30, 31, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['LevelTickPhase'], rng.choice([0, 1, 2, 3, 4, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['D_800D291B'], rng.choice([0, 1, 5]))
    ctx.w8(ctx.sym['D_800D292E'], rng.choice([0, 1, 5]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    for i in range(16):
        ctx.w8(ctx.sym['HitSoundKindMasks'] + i, rng.choice([0, 0x10, 0x40, 0x60, 0x20, rng.getrandbits(8)]))
    m0, m6 = ctx.hscratch(0x20), ctx.hscratch(0x20)
    _rnd(ctx, m0, 0x20)
    _rnd(ctx, m6, 0x20)

    def models(m, ms=(m0, m6)):
        n = m.__dict__.get('_mdl', 0)
        m._mdl = n + 1
        return ms[n % 2]

    ctx.rets['GetModelEntry'] = models
    fsm = ctx.hscratch(0x40)
    _rnd(ctx, fsm, 0x40)
    ctx.w16(fsm + 0x30, rng.choice([0, 1, 2, 3, 5]))
    scene = ctx.hscratch(0x40)
    ctx.w32(scene + 0x38, a)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.args[0], ctx.args[1], ctx.args[2] = a, fsm, rng.getrandbits(8)


def player_setup(ctx):
    """SetupPlayer(scene, mode): scene object -> actor with animation block, kind record and model object; load results succeed or fail."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    obj = ctx.hscratch(0x40)
    mdl = ctx.hscratch(0x40)
    _rnd(ctx, mdl, 0x40)
    ctx.w32(obj + 0x38, mdl)
    ctx.w32(a + 0x50, obj)
    if rng.random() < 0.05:
        ctx.w32(a + 0x68, 0)
    scene = ctx.hscratch(0x40)
    ctx.w32(scene + 0x38, a)
    buf = ctx.hscratch(0x100)
    ctx.rets['GetSubFileSize'] = lambda m, v=rng.choice([0, 0x100, 0x100, 0x2000]): v
    ctx.rets['AllocMemory'] = lambda m, v=rng.choice([0, buf, buf, buf]): v
    ctx.rets['LoadSubFile'] = lambda m, v=rng.choice([0, 0, 0, 5]): v
    ctx.rets['SetActorKind'] = lambda m, dd=d: (m.uc.mem_write((dd + 0x38) & 0x1fffffff, bytes([0xAA] * 0x26)), 0)[1]
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([2, 0, 3]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([2, 9, 0, 3]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    for i in range(4):
        p = ctx.sym['PlayerFileNames'] + i * 0x60
        for k in range(5):
            ctx.w8(p + k, rng.choice([0x41, 0x42, 0x31, 0x32]))
        ctx.w8(p + 5, 0)
    ctx.args[0] = scene
    ctx.args[1] = rng.choice([0, 1, 2, 3]) | rng.choice([0, 0, 4]) | rng.choice([0, 0, 0x10000])


def pad_move(ctx):
    """ControlPlayerWithStick(actor, b, c): stick bytes around the dead zone limits 0x50 / 0xB0, camera mode 0x4B or not."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    ctx.w32(a + 0x58, rng.choice([0, 2, 0x20, rng.getrandbits(32)]))
    ctx.w16(a + 0x34, rng.getrandbits(16))
    ctx.w16(a + 0x36, rng.getrandbits(16))
    axis = lambda: rng.choice([0x50, 0x4F, 0x4F, 0xB0, 0xB1, 0xB1, 0xB2, 0x80, 0x80, 0, 0xFF, rng.getrandbits(8), 0x51, 0xAF])
    for name in ('StickYByte', 'StickXByte', 'D_80082B51'):
        ctx.w8(ctx.sym[name], axis())
    ctx.w16(ctx.sym['WalkButtonMask'], rng.choice([0, 0x10, 0x100, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0, 0x10, 0x100, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['StickMoveScaleX'], rng.choice([0, 1, 50, 100, 100, 160, 200, 400, rng.randrange(-300, 300)]))
    ctx.w32(ctx.sym['StickMoveScaleY'], rng.choice([0, 1, 50, 100, 100, 160, 200, 400, rng.randrange(-300, 300)]))
    cam = ctx.hscratch(0xA0)
    _rnd(ctx, cam, 0xA0)
    ctx.w16(cam + 0x86, rng.choice([0x4B, 0x4B, 0, 0x4C]))
    ctx.rets['GetCameraBlock'] = lambda m, v=cam: v
    ctx.args[0], ctx.args[1], ctx.args[2] = a, ctx.hscratch(0x40), rng.getrandbits(8)


def grab_ledge(ctx):
    """TestGrabLedge(actor, b): fall speed around -LedgeFallThreshold, height above the floor around 0x100."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    b, _, _ = _pa(ctx)
    lim = rng.choice([0, 1, 5, 20])
    ctx.w32(ctx.sym['LedgeFallThreshold'], lim)
    ctx.w32(a + 0x58, rng.choice([0, 2, 0x100000, 0x40000, 0x140002, rng.getrandbits(32) & 0xFFFFF]))
    fl = rng.choice([-lim - 1, -lim, -lim + 1, 0, 0x18, 0x19, 0x1A, 0x1B, rng.randrange(-40, 40)])
    ctx.w16(b + 0x1A, fl)
    floor = rng.choice([0, 0x100, 0x101, 0x102, rng.getrandbits(12)])
    ctx.w32(b + 0x4, (floor + rng.choice([0x100, 0x101, 0xFF, 0x102, rng.getrandbits(12)])) & 0xFFFFFFFF)
    ctx.rets['GetMessageTargetHeight'] = lambda m, v=floor: v
    ctx.rets['GetPlayerFlagWord'] = lambda m, v=rng.choice([0, 0, 0, 1]): v
    ctx.args[0], ctx.args[1] = a, b


def script_run(ctx):
    """RunComboScript(actor, a1, a2, base): records of random commands (every record ends in 0x600), pad words and stick bytes at their thresholds."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    n = rng.randrange(1, 5)
    base = ctx.hscratch(0x20 * (n + 1))
    for i in range(n):
        rec = base + i * 0x20
        k = rng.randrange(1, 9)
        for j in range(10):
            ctx.w16(rec + j * 2, 0x600)
        for j in range(k):
            hi = rng.choice([0x100, 0x200, 0x300, 0x400, 0x500, 0x600, 0x700, 0x800, 0x900, 0xA00, 0xB00, 0xC00, 0xD00, 0xE00, 0xF00, 0x1000, 0x1100, 0x1200])
            lo = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 9, 0x10, 0x1F])
            if hi == 0x500:
                lo = rng.randrange(0, 0x2D)
            if hi in (0x100, 0xD00, 0x300, 0xE00, 0x400, 0xA00):
                lo = rng.randrange(0, 0x16)
            if hi == 0x900:
                lo = 0x80 + 1 + rng.randrange(0, n - i)
            if hi == 0xB00:
                lo = i + 1 + rng.randrange(0, n - i)
            if hi in (0xF00, 0x1000, 0x1100, 0x1200):
                lo = rng.randrange(0, 32)
            ctx.w16(rec + j * 2, hi | lo)
        if rng.random() < 0.5:
            ctx.w32(rec + 0x14, 0)
            ctx.w32(rec + 0x18, 0)
        else:
            ctx.w32(rec + 0x14, rec + 2 * rng.randrange(0, k))
            ctx.w32(rec + 0x18, rec + 2 * rng.randrange(0, k))
        ctx.w16(rec + 0x1C, rng.choice([0, 0, 1, 2]))
    ctx.w16(base + n * 0x20, 0x600)
    for i in range(0x20):
        ctx.w16(ctx.sym['PadHeldState'] + 2 * i, rng.choice([0, 0xFFFF, 0xFFFF, rng.getrandbits(16), 1 << rng.randrange(16)]))
    for off in (8, 9):
        ctx.w8(ctx.sym['PadHeldState'] + off, rng.choice([0x4F, 0x50, 0xB0, 0xB1, 0x80, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['StickDpadBits'], rng.choice([0, 0xF, 0xFFFF, 0xFFF0, rng.getrandbits(16)]))
    for i in range(0x2D):
        ctx.w32(ctx.sym['ScriptCommandHandlers'] + 4 * i, ctx.cb('ScriptFn'))
    ctx.w32(a + 0x58, rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = a, rng.getrandbits(8), rng.getrandbits(8), base
    ctx.rets['@insn_limit'] = 30000


SETUPS = {
    'UpdatePlayerStatus': status,
    'SetupPlayer': player_setup,
    'ControlPlayerWithStick': pad_move,
    'TestGrabLedge': grab_ledge,
    'RunComboScript': script_run,
}
