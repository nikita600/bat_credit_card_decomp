"""difftest setups for src/reimpl/ovl2/ovl2_text_800A73C8.c (OVERLAY2 camera code), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
STACK_ARGS = {'CellPositionToCameraPos': {3: 12}, 'DrawFormattedText': {3: 0}, 'RotateVectorByAnglesAdd': {3: 0}, 'CanCameraStayAt': {1: 12}, 'MoveCameraBySpeed': {1: 8}, 'PlaceCameraBehindActor': {3: 6}, 'GetDirectionAngleXZ': {0: [(0, 4), (8, 4)], 1: [(0, 4), (8, 4)]}, 'GetGroundDistance': {0: [(0, 4), (8, 4)], 2: 0}, 'ApproxDistanceXZ': {1: [(0, 4), (8, 4)]}, 'GetWantedCameraPosition': {0: 0}, 'GetCameraModeOffset': {0: 0}}


def _rnd(ctx, addr, n):
    for off in range(0, n, 4):
        ctx.w32(addr + off, ctx.rng.getrandbits(32))


def _blk(ctx, pos=0x4000):
    """A random camera block (0x90 bytes) with moderate positions."""
    rng = ctx.rng
    b = ctx.hscratch(0x90)
    _rnd(ctx, b, 0x90)
    for off in (0x0, 0x4, 0x8, 0x44, 0x48, 0x4C):
        ctx.w32(b + off, rng.randrange(-pos, pos))
    return b


def cam_store(ctx):
    ctx.args[0] = ctx.rng.choice([0, ctx.hscratch(0x90), ctx.rng.getrandbits(32)])


def cam_get(ctx):
    pass


def cam_apply(ctx):
    """CopyCameraToRender(cam): NULL takes the current camera (GetCameraBlock), which may be NULL too."""
    rng = ctx.rng
    b = _blk(ctx)
    ctx.w16(b + 0x82, rng.choice([0, 0, 1, 5, rng.getrandbits(16)]))
    for off in (0x7A, 0x7C, 0x7E):
        ctx.w16(b + off, rng.choice([0, 1, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(b, rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    ctx.w32(b + 8, rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    if rng.random() < 0.3:
        ctx.args[0] = 0
        ctx.rets['GetCameraBlock'] = lambda m, v=b: 0 if m.rng.random() < 0.25 else v
    else:
        ctx.args[0] = b


def _actor(ctx):
    a = ctx.hscratch(0xA0)
    _rnd(ctx, a, 0xA0)
    mp = ctx.hscratch(0x20)
    _rnd(ctx, mp, 0x20)
    ctx.w16(mp + 2, ctx.rng.choice([0, 1, 127, 128, 129, 0xFFFF, 0xFF80, 0xFF7F, 0x7FFF, 0x8000, ctx.rng.getrandbits(16)]))
    ctx.w32(a + 0x2C, mp)
    return a


def cam_pos(ctx):
    """CellPositionToCameraPos(out, cam, actor, pos, yawStep, pitchStep, set)"""
    rng = ctx.rng
    out = ctx.hscratch(0x10)
    pos = ctx.hscratch(0x10)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.choice([0, 1, -1, 0x7F, 0x80, rng.randrange(-0x4000, 0x4000)]))
    ctx.args[0] = out
    ctx.args[1] = _blk(ctx)
    ctx.args[2] = _actor(ctx)
    ctx.args[3] = pos
    ctx.args[4] = rng.choice([0, 1, 0x1F, 0x20, 0x30, rng.getrandbits(32)])
    ctx.args[5] = rng.choice([0, 1, 0x10, 0x7FFF, 0x8000, 0xFFFF, 0x10000 | rng.getrandbits(16), rng.getrandbits(32)])
    ctx.args[6] = rng.choice([0, 1, 1, 2, 0x100, 0xFFFF])


def cam_debug(ctx):
    """DebugViewActorOnMap(cam, actor)"""
    rng = ctx.rng
    ctx.args[0] = _blk(ctx)
    a = _actor(ctx)
    ctx.w32(a, rng.choice([0, 0x7FFF, 0x8000, 0x12345678, rng.getrandbits(32)]))
    ctx.w32(a + 8, rng.choice([0, 0x7FFF, 0x8000, 0x12345678, rng.getrandbits(32)]))
    ctx.args[1] = a


def _cam_src(ctx):
    ctx.args[1] = _actor(ctx)
    rot = ctx.hscratch(8)
    _rnd(ctx, rot, 8)
    ctx.args[2] = rot
    m = ctx.hscratch(0x20)
    _rnd(ctx, m, 0x20)
    ctx.args[3] = m


def cam_setup(ctx):
    """SetupCameraFromActor(cam, src, rot, m) / SetupCameraFromActorAndJump: cam may be NULL (current camera)."""
    rng = ctx.rng
    b = _blk(ctx)
    _cam_src(ctx)
    if rng.random() < 0.3:
        ctx.args[0] = 0
        ctx.rets['GetCameraBlock'] = lambda m, v=b: 0 if m.rng.random() < 0.3 else v
    else:
        ctx.args[0] = b


def cam_step(ctx):
    """StepCameraAxis(a, b): differences around +-0x400."""
    rng = ctx.rng
    b = rng.choice([0, rng.randrange(-0x10000, 0x10000), rng.getrandbits(32) >> 2])
    d = rng.choice([0, 1, -1, 7, -7, 8, 0x3FF, 0x400, 0x401, -0x3FF, -0x400, -0x401, 0x1000, -0x1000, rng.randrange(-0x2000, 0x2000)])
    ctx.args[0] = (b + d) & 0xFFFFFFFF
    ctx.args[1] = b & 0xFFFFFFFF


def cam_follow(ctx):
    """CameraTask(slot): state 3 / 0x1B / 0x1C / other, target around +-0x2000 from the position."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    b = _blk(ctx, 0x2000)
    ctx.w16(slot + 0x32, rng.choice([0x1B, 0x1B, 0x1B, 0x1C, 3, 0, 1, 0x1A, 0x1D, rng.getrandbits(16)]))
    ctx.w32(slot + 0x38, b)
    x = rng.randrange(-0x4000, 0x4000)
    ctx.w32(b, x)
    d = rng.choice([0, 0x2000, 0x2001, -0x2000, -0x2001, 0x1FFF, -0x1FFF, 0x400, -0x401, rng.randrange(-0x3000, 0x3000)])
    ctx.w32(b + 0x44, x + d)
    for off in (0x4, 0x8):
        base = rng.randrange(-0x4000, 0x4000)
        ctx.w32(b + off, base)
        ctx.w32(b + off + 0x44, base + rng.choice([0, 1, -1, 0x400, 0x401, -0x400, -0x401, rng.randrange(-0x1000, 0x1000)]))
    ctx.args[0] = slot


def cam_ray(ctx):
    """WalkCameraRay(cam): ray steps; CanCameraStayAt blocks at the k-th step (or never)."""
    rng = ctx.rng
    b = _blk(ctx, 0x4000)
    ctx.w16(b + 0x6A, rng.choice([0, 0x400, 0x800, 0xC00, 0x200, 0x1000 + 5, rng.getrandbits(16)]))
    ctx.w32(b + 0x64, rng.choice([0, 1, 100, 360, 500, 1000, rng.randrange(0, 3000)]))
    ctx.args[0] = b
    k = rng.choice([0, 0, 1, 2, 3, 5])

    def blocked(m):
        m.n = getattr(m, 'n', 0) + 1
        return 1 if m.n == k else 0

    ctx.rets['CanCameraStayAt'] = blocked
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040


def cam_frames(ctx):
    """GetCameraTransitionFrames(cam): the mode at 0x86, the scene objects behind CurrentScene[0]."""
    rng = ctx.rng
    b = _blk(ctx)
    ctx.w16(b + 0x86, rng.choice([0, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x52, 0x53, 0x54, 0x55, 0x3F, 0xFF, 0x8000,
                                  rng.getrandbits(16)]))
    ctx.args[0] = b
    scene = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x80)
    f = ctx.hscratch(0x40)
    f2 = ctx.hscratch(0x140)
    _rnd(ctx, scene, 0x40)
    _rnd(ctx, obj, 0x80)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x58, rng.choice([0, 4, 0xFFFFFFFB, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(obj + 0x4C, f)
    ctx.w32(f + 0x38, f2)
    ctx.w16(f2 + 0x116, rng.choice([0, 0x4000, 0xBFFF, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['WalkCameraRay'] = lambda m: m.rng.choice([0, 1, 0x10000, 0xFFFF])


def cam_target(ctx):
    """CameraFollowStep(c, d): moderate positions and speeds, the frame count from GetCameraTransitionFrames is never 0."""
    rng = ctx.rng
    c = _blk(ctx, 0x4000)
    d = _blk(ctx, 0x4000)
    ctx.args[0] = c
    ctx.args[1] = rng.choice([d, d, c])
    for blk in (c, d):
        for off in (0x18, 0x1A, 0x1C):
            ctx.w16(blk + off, rng.choice([0, 1, -1, 2, -2, 3, rng.randrange(-300, 300), rng.getrandbits(16)]))
    ctx.rets['GetCameraTransitionFrames'] = lambda m: m.rng.choice([1, 2, 3, 4, 7, -1, -2, 0x7FFF, -0x7FFF, 15])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, -1, 2, -2, 3, -3, m.rng.randrange(-0x800, 0x800)])


def cam_state(ctx):
    """PlayerCameraTask(slot): state 3 / 0x1B / 0x1C / other; shake counter and tilt around their limits."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    b = _blk(ctx, 0x4000)
    ctx.w16(slot + 0x32, rng.choice([0x1B, 0x1B, 0x1B, 0x1B, 0x1C, 3, 0, 1, 0x1A, 0x1D, rng.getrandbits(16)]))
    ctx.w32(slot + 0x38, b)
    ctx.w32(b + 0x34, rng.choice([0, 0, 1, rng.getrandbits(32)]))
    ctx.w16(b + 0x82, rng.choice([0, 1, 1, 2, 3, 7, 0x10, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(b + 0x80, rng.choice([0, 1, -1, 7, 8, 9, -7, -8, -9, 0x10, -0x10, 0x7FF0, -0x7FF0, rng.getrandbits(16)]))
    ctx.args[0] = slot


def cam_kind(ctx):
    """GetBlockKindAtPosition(rec, pos): kinds around 0x64 .. 0x83."""
    rng = ctx.rng
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec, rng.choice([0x63, 0x64, 0x65, 0x80, 0x83, 0x84, 0, 0x40, 0xFF, rng.getrandbits(8), rng.randrange(0x64, 0x84)]))
    pos = ctx.hscratch(0x10)
    _rnd(ctx, pos, 0x10)
    buf = ctx.hscratch(0x700)
    _rnd(ctx, buf, 0x700)
    ctx.args[0] = 0 if rng.random() < 0.15 else rec
    ctx.args[1] = pos
    ctx.rets['GetMapObjectAtPos'] = lambda m: 0 if m.rng.random() < 0.3 else buf


def cam_free(ctx):
    """CanCameraStayAt(rec, pos): height byte at 4 against pos->y."""
    rng = ctx.rng
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 3, rng.choice([0x20, 0x20, 0, 0x21, rng.getrandbits(8)]))
    pos = ctx.hscratch(0x10)
    _rnd(ctx, pos, 0x10)
    h = rng.getrandbits(8)
    ctx.w8(rec + 4, h)
    ctx.w32(pos + 4, h * 32 + rng.choice([0, 1, -1, 2, -2, 0xE00, 0xE01, -0xE00, rng.randrange(-0x2000, 0x2000)]))
    ctx.args[0] = 0 if rng.random() < 0.1 else rec
    ctx.args[1] = pos
    ctx.rets['GetBlockKindAtPosition'] = lambda m: m.rng.choice([0xFF, 0xFF, 0, 0x40, 0x64, m.rng.getrandbits(8)])



def _scene(ctx, flags=None):
    """CurrentScene[0] -> scene -> player file P (flags 0x58, 0x4C -> object -> 0x38 -> block, 0x68 -> record area)."""
    rng = ctx.rng
    scene = ctx.hscratch(0x40)
    p = ctx.hscratch(0x80)
    f = ctx.hscratch(0x40)
    f2 = ctx.hscratch(0x140)
    q = ctx.hscratch(0x1180)
    _rnd(ctx, p, 0x80)
    _rnd(ctx, f2, 0x140)
    _rnd(ctx, q + 0x1150, 0x20)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, p)
    ctx.w32(p + 0x4C, f)
    ctx.w32(f + 0x38, f2)
    ctx.w32(p + 0x68, q)
    if flags is None:
        flags = rng.choice([0, 4, 2, 1, 0x20, 0x2000, 0x2020, 0x800000, 0x800004, 0x6, rng.getrandbits(32)])
    ctx.w32(p + 0x58, flags)
    ctx.w16(f2 + 0x116, rng.choice([0, 0x800, 0x4000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(f2 + 0x124, rng.choice([0, 0x1000, 0x7FFFF, 0xFFFFF000, rng.getrandbits(32)]))
    ctx.w16(f2 + 0x11A, rng.choice([0, 1, 0xFFFF, 100, rng.getrandbits(16)]))
    return p, q


def _plain_actor(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0xA0)
    _rnd(ctx, a, 0xA0)
    for off in (0x0, 0x4, 0x8):
        ctx.w32(a + off, rng.randrange(-0x20000, 0x20000))
    return a


def cam_move(ctx):
    """MoveCameraBySpeed(pos, v): speeds and flags; CanCameraStayAt blocks some of the steps."""
    rng = ctx.rng
    pos = ctx.hscratch(0x10)
    v = ctx.hscratch(0x10)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.choice([0, 0x1FF, 0x200, -1, rng.randrange(-0x4000, 0x4000)]))
    for off in (0, 4):
        ctx.w16(v + off, rng.choice([0, 0, 1, -1, 5, -5, 0x180, -0x180, rng.getrandbits(16)]))
    ctx.w16(v + 2, rng.getrandbits(16))
    ctx.w16(v + 6, rng.choice([0, 0x10, 0x1000, 0x1010, 1, 0x100, rng.getrandbits(16)]))
    ctx.args[0] = pos
    ctx.args[1] = v
    ctx.rets['CanCameraStayAt'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001])
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040


def cam_push(ctx):
    """PushCameraOutOfWalls(pos)"""
    rng = ctx.rng
    pos = ctx.hscratch(0x10)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.choice([0, 0x1FF, 0x200, 0x7F, -1, rng.randrange(-0x4000, 0x4000)]))
    ctx.args[0] = pos
    ctx.rets['CanCameraStayAt'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001])
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040


def cam_fit(ctx):
    """FitCameraHeight(pos, lo, hi): floor and ceiling of the block relative to the camera height."""
    rng = ctx.rng
    pos = ctx.hscratch(0x10)
    y = rng.randrange(-0x4000, 0x4000)
    for i, v in enumerate((rng.randrange(-0x4000, 0x4000), y, rng.randrange(-0x4000, 0x4000))):
        ctx.w32(pos + 4 * i, v)
    lo = rng.choice([0, 0x200, 0x100, rng.randrange(0, 0x400)])
    hi = rng.choice([0, 0x200, 0x100, 0x80, rng.randrange(0, 0x400)])
    floor = y - lo + rng.choice([0, 1, -1, 5, -5, 0x100, -0x100])
    gap = rng.choice([0, 0x400, 0x401, 0x3FF, 0x800, 1, 0x10000, rng.randrange(0, 0x3000)])
    ceil = floor + gap
    if rng.random() < 0.4:
        ceil = y + hi + rng.choice([0, 1, -1, 0x100, -0x100])
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 2, rng.choice([0, 8, 4, 0xC, rng.getrandbits(8)]))
    ctx.args[0] = pos
    ctx.args[1] = lo
    ctx.args[2] = hi
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.15 else rec
    ctx.rets['GetMessageVerticalOffset'] = lambda m: floor & 0xFFFFFFFF
    ctx.rets['GetMessageOffset'] = lambda m: ceil & 0xFFFFFFFF


def cam_mode_pick(ctx):
    """GetCameraModeForActor(actor, cam): the global mode, the override, the player's flags."""
    rng = ctx.rng
    ctx.w16(ctx.sym['RequestedCameraMode'], rng.choice([0x40, 0x40, 0x40, 0x41, 0, rng.getrandbits(16)]))
    _scene(ctx)
    a = _plain_actor(ctx)
    rec = ctx.hscratch(8)
    ctx.w32(a + 0x30, rec)
    b = _blk(ctx)
    ctx.w16(b + 0x88, rng.choice([0, 0, 0x4B, 0x100, 0xFF, 0x45, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 1, 3, 4, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 2, 0x40, 3, rng.getrandbits(32)]))
    ctx.args[0] = a
    ctx.args[1] = b
    ctx.rets['GetBlockKindAtPosition'] = lambda m: m.rng.choice([0, 0xFF, 0x40, 0x4C, 0x45, m.rng.getrandbits(8)])


def cam_place(ctx):
    """PlaceCameraBehindActor(actor, pos, n, dir)"""
    rng = ctx.rng
    ctx.args[0] = _plain_actor(ctx)
    ctx.args[1] = ctx.hscratch(0x10)
    ctx.args[2] = rng.choice([0, 1, 2, 3, 5, 6, 0xA, 0xFFFFFFFF, 0x10003, 0x8000, 20])
    if rng.random() < 0.5:
        ctx.args[3] = 0
    else:
        d = ctx.hscratch(8)
        _rnd(ctx, d, 8)
        ctx.args[3] = d
    k = rng.choice([0, 0, 1, 2, 3, 5])

    def hit(m):
        m.n = getattr(m, 'n', 0) + 1
        return 1 if m.n == k else 0

    ctx.rets['MoveCameraBySpeed'] = hit


def _map_obj(ctx, rng):
    """A map object with the tables behind 0x244 / 0x250 / 0x258 (random bytes) and the height halfword at 2."""
    mo = ctx.hscratch(0x270)
    _rnd(ctx, mo, 0x270)
    ctx.w16(mo + 2, rng.choice([0, 1, 127, 128, 129, 0xFFFF, 0xFF80, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    t244 = ctx.hscratch(0x1100)
    _rnd(ctx, t244, 0x1100)
    t258 = ctx.hscratch(0x1400)
    _rnd(ctx, t258, 0x1400)
    ctx.w32(mo + 0x244, t244)
    ctx.w32(mo + 0x258, t258)
    return mo, t244, t258


MODES = [0, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51,
         0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0xFF, 0x3F, 0x59, 0x5A, 0x100, 0x1FF, 1, 2, 0x20, 0x10, 0x30]


def cam_wanted(ctx):
    """GetWantedCameraPosition(pos, actor, cur, cam, mode)"""
    rng = ctx.rng
    p, q = _scene(ctx)
    a = _plain_actor(ctx)
    mo, t244, t258 = _map_obj(ctx, rng)
    ctx.w32(a + 0x2C, mo)
    ctx.w16(a + 0x12, rng.choice([0, 0x100, 0x400, 0x401, 0x800, 0xBFF, 0xC00, 0x200, 0x700, 0x8FF, rng.getrandbits(16)]))
    b = _blk(ctx)
    ctx.w32(b + 0x38, rng.choice([0, 0, t258 + 0x80 + 6 * rng.randrange(0, 20)]))
    ctx.w32(b + 0x60, rng.choice([0, 1, 0, 1, 2, 3, rng.getrandbits(32)]))
    cur = ctx.hscratch(0x10)
    _rnd(ctx, cur, 0x10)
    ctx.args[0] = ctx.hscratch(0x10)
    ctx.args[1] = a
    ctx.args[2] = cur
    ctx.args[3] = b
    ctx.args[4] = rng.choice(MODES)
    for off in (0x1158, 0x115C, 0x1160):
        ctx.w32(q + off, rng.choice([rng.randrange(-0x20000, 0x20000), 0, 0xA00, -0xA00, 0xA01, -0xA01]))
    if rng.random() < 0.5:
        ctx.w32(q + 0x1158, (ctx.r32(a) + rng.choice([0, 0xA00, 0xA01, -0xA00, -0xA01, 5])) & 0xFFFFFFFF)
        ctx.w32(q + 0x1160, (ctx.r32(a + 8) + rng.choice([0, 0xA00, 0xA01, -0xA00, -0xA01, 5])) & 0xFFFFFFFF)
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 0x40, 0x41, rng.getrandbits(32)]))
    for sym in ('MoveStepX', 'MoveStepZ'):
        ctx.w32(ctx.sym[sym], rng.randrange(-0x400, 0x400))
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.2 else 0x80100040
    ctx.rets['GetMapObjectAtPos'] = lambda m, o=mo: 0 if m.rng.random() < 0.2 else o
    ctx.rets['CanCameraStayAt'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['PushCameraOutOfWalls'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['ClampFloorHeight'] = lambda m: m.rng.choice([0, 0x10, 0x100, 0x1000, 0xE00])
    ctx.rets['GetDirectionAngleXZ'] = lambda m: m.rng.choice([0, 0x100, 0x800, 0xFFF, 0x1234, 0xFFFFFF00, m.rng.getrandbits(15)])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, 0xFFFFFFFF, 0x7F, 0xFF, 0x100, 0xFFFFFF00, m.rng.getrandbits(15)])
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x23F, 0x400, 0x1000])



def _s15(m):
    """A value that is valid as an s16 return (sign extended)."""
    return m.rng.choice([0, 1, 0x100, 0x800, 0xFFF, 0xFFFFFF00, 0xFFFFFFFF, m.rng.getrandbits(15)])


def cam_offset(ctx):
    """GetCameraModeOffset(pos, len, actor, unused, cam, mode)"""
    rng = ctx.rng
    _scene(ctx)
    a = _plain_actor(ctx)
    ctx.w16(a + 0x12, rng.choice([0, 0x400, 0x800, 0xFFF, 0x1000, 0x7FF, 0xC01, rng.getrandbits(16)]))
    ctx.w16(a + 0x10, rng.getrandbits(16))
    b = _blk(ctx)
    ctx.w16(b + 0x84, rng.choice([0x4B, 0x4A, 0x40, 0x100, 0x47, rng.getrandbits(8)]))
    ctx.w16(b + 0x86, rng.choice([0x4C, 0x4C, 0x45, rng.getrandbits(16)]))
    ctx.args[0] = ctx.hscratch(0x10)
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = a
    ctx.args[3] = rng.getrandbits(32)
    ctx.args[4] = b
    ctx.args[5] = rng.choice(MODES + [0x4C, 0x4C, 0x4B, 0x4B])
    ctx.w32(ctx.sym['MoveStepX'], rng.randrange(-0x400, 0x400))
    ctx.w32(ctx.sym['MoveStepZ'], rng.randrange(-0x400, 0x400))
    tgt = ctx.hscratch(0x40)
    _rnd(ctx, tgt, 0x40)
    obj = ctx.hscratch(0x40)
    ctx.w32(obj + 0x38, tgt)
    ctx.rets['FindNearestEnemy'] = lambda m: 0 if m.rng.random() < 0.3 else obj
    ctx.rets['ClampFloorHeight'] = lambda m: m.rng.choice([0, 0x10, 0x100, 0x1000, 0xE00])


def cam_target_set(ctx):
    ctx.w32(ctx.sym['CameraObjects'], ctx.hscratch(0x90))
    ctx.args[0] = ctx.rng.getrandbits(32)


def cam_cut(ctx):
    """ShouldCameraCut(cam, from, to)"""
    rng = ctx.rng
    modes = [0x40, 0x4B, 0x4D, 0x4E, 0x54, 0x55, 0x56, 0x57, 0x100, 0x45, 0, rng.getrandbits(16)]
    b = _blk(ctx)
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w32(b + 0x38, rng.choice([0, rec, rec]))
    ctx.args[0] = b
    ctx.args[1] = rng.choice(modes) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    ctx.args[2] = rng.choice(modes) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)


def cam_follow_target(ctx):
    """UpdateCameraTowardsTarget(cam): the target actor at 0x34."""
    rng = ctx.rng
    _scene(ctx)
    t = _plain_actor(ctx)
    b = _blk(ctx, 0x4000)
    ctx.w32(b + 0x34, rng.choice([0, t, t, t, t]))
    ctx.w16(b + 0x86, rng.choice(MODES))
    ctx.w16(b + 0x84, rng.choice(MODES))
    ctx.w32(b + 0x60, rng.choice([0, 1, 2, 3, rng.getrandbits(32)]))
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w32(b + 0x38, rng.choice([0, rec]))
    ctx.args[0] = b
    mode = rng.choice(MODES)
    ctx.rets['GetCameraModeForActor'] = lambda m, v=mode: v if m.rng.random() < 0.7 else (m.rng.choice([0x40, 0x54, 0x4C, 0x4B, 0x55, 0x56, 0x42, 0x100]))
    ctx.rets['GetWantedCameraPosition'] = lambda m: 0
    ctx.rets['SquareRoot0'] = lambda m: m.rng.choice([0, 0x400, 0x401, 0x3FF, 0x2000, 0x100, 0x1FF, m.rng.getrandbits(14)])
    ctx.rets['ShouldCameraCut'] = lambda m: m.rng.choice([0, 0, 1, 1, 0x10000, 2])
    ctx.rets['GetDirectionAngleXZ'] = _s15
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 0xFF, 0x100, 0xFFFFFF01, 0xFFFFFF00, 0xFFFFFEFF, 0x101, m.rng.getrandbits(15)])
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x23F, 0x300, 0x2FF, 0x400, 0x1000, 0xFFFFFF00, 0xFFFFFE00])
    ctx.rets['GetDistanceXZ'] = lambda m: m.rng.getrandbits(14)


def cam_override(ctx):
    """SetCameraOverrideMode(cam, mode)"""
    rng = ctx.rng
    ctx.w16(ctx.sym['RequestedCameraMode'], rng.choice([0x40, 0x40, 0x40, 0x41, rng.getrandbits(16)]))
    b = _blk(ctx)
    ctx.w16(b + 0x88, rng.choice([0, 0x4B, 0x4B, 0x4C, rng.getrandbits(16)]))
    ctx.w32(b + 0x54, rng.choice([0, 1, rng.getrandbits(32)]))
    ctx.w32(b + 0x5C, rng.choice([0, 1, rng.getrandbits(32)]))
    ctx.args[0] = b
    ctx.args[1] = rng.choice([0x4B, 0x4B, 0x4C, 0x40, rng.getrandbits(16)])


def cam_clear(ctx):
    ctx.args[0] = ctx.rng.choice([0, ctx.hscratch(0x90)])
    if ctx.args[0]:
        _rnd(ctx, ctx.args[0], 0x90)


def cam_event(ctx):
    """HandleSetMapObjectByteEvent(rec, obj): rec[1] < 0x84 stores rec[2] into the table behind obj->0x38->0x10."""
    rng = ctx.rng
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 1, rng.choice([0, 1, 0x83, 0x84, 0x85, 0xFF, rng.getrandbits(8)]))
    obj = ctx.hscratch(0x40)
    mid = ctx.hscratch(0x40)
    tab = ctx.hscratch(0x700)
    _rnd(ctx, tab, 0x700)
    ctx.w32(obj + 0x38, mid)
    ctx.w32(mid + 0x10, rng.choice([0, tab, tab]))
    ctx.args[0] = rec
    ctx.args[1] = obj


def cam_speed(ctx):
    """GetCameraYawSpeed(): GetCameraBlock gives the camera block."""
    rng = ctx.rng
    b = _blk(ctx)
    ctx.w32(b + 0x34, rng.choice([0, 1]))
    for off in (0x10, 0x3C):
        ctx.w16(b + off, rng.choice([0, 0x800, 0x801, 0x7FF, 0xFFF, 0x1000, 0xF000, 0x8000, rng.getrandbits(16)]))
    ctx.rets['GetCameraBlock'] = lambda m, v=b: v


def cam_mark(ctx):
    """MarkMapCellBlock(val, base, cnt, rows, flag)"""
    rng = ctx.rng
    base = ctx.hscratch(0x800)
    _rnd(ctx, base, 0x800)
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = base
    ctx.args[2] = rng.choice([0, 1, 3, 5, 8]) | (rng.getrandbits(24) << 8)
    ctx.args[3] = rng.choice([0, 1, 2, 3]) | (rng.getrandbits(24) << 8)
    ctx.args[4] = rng.choice([0, 1, 0x100, 0xFFFF, rng.getrandbits(16)])


def _platform_map(ctx, rng):
    """map object whose table behind 0x250 holds 20 byte entries (pointer first)."""
    mo = ctx.hscratch(0x260)
    _rnd(ctx, mo, 0x260)
    tab = ctx.hscratch(256 * 20)
    ents = {}
    for k in range(256):
        e = tab + 20 * k
        _rnd(ctx, e, 20)
        if rng.random() < 0.7:
            plat = ctx.hscratch(0x40)
            defn = ctx.hscratch(0x50)
            _rnd(ctx, defn, 0x50)
            ctx.w32(plat + 0x38, defn)
            ctx.w32(e, plat)
            ctx.w16(plat + 0x32, rng.choice([0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0, rng.getrandbits(16)]))
            ctx.w16(defn + 0x1A, rng.choice([0, 1, -1, -8, 8, rng.getrandbits(16)]))
        else:
            ctx.w32(e, 0)
    ctx.w32(mo + 0x250, tab)
    return mo, tab


def cam_floor(ctx):
    """GetBlockFloorHeight / GetBlockCeilingHeight(rec, x, z)"""
    rng = ctx.rng
    mo, tab = _platform_map(ctx, rng)
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 2, rng.choice([0, 4, 8, 0xC, rng.getrandbits(8)]))
    ctx.args[0] = rec
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = rng.getrandbits(32)
    ctx.rets['GetMapObjectAtPos'] = lambda m: 0 if m.rng.random() < 0.2 else mo


def cam_lift_state(ctx):
    """PlatformState(slot): lift state machine; request = platform, 0x34 = definition, player = CurrentScene[0]->0x38."""
    rng = ctx.rng
    p, q = _scene(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    o = ctx.hscratch(0x60)
    _rnd(ctx, o, 0x60)
    defn = ctx.hscratch(0x20)
    _rnd(ctx, defn, 0x20)
    ctx.w16(slot + 0x32, rng.choice([3, 0x1B, 0x1C, 0x1D, 0x1B, 0x1C, 0, 0x1E, rng.getrandbits(16)]))
    ctx.w32(slot + 0x38, o)
    ctx.w32(o + 0x34, defn)
    ctx.w8(defn + 0x11, rng.choice([0xFF, 0, 5, 0x20, rng.getrandbits(8)]))
    ctx.w8(defn + 0xF, rng.choice([0, 1, 0x40, 0x41, 0xBE, 0xFF, rng.getrandbits(8)]))
    y = rng.randrange(-0x2000, 0x2000)
    tgt = y + rng.choice([0, 1, -1, 5, -5, 0x20, -0x20, 0x100, -0x100])
    ctx.w32(o + 4, y)
    ctx.w32(o + 0x40, tgt)
    ctx.w16(o + 0x1A, rng.choice([0, 1, -1, 5, -5, 0x10, -0x10, 0x30, -0x30, 0x100, -0x100]))
    ctx.w32(p + 4, rng.choice([y, y + 0x27, y - 0x27, y + 0x28, y - 0x28, rng.randrange(-0x2000, 0x2000)]))
    ent = ctx.hscratch(0x40)
    _rnd(ctx, ent, 0x40)
    ctx.w8(ent, rng.choice([0, 1, 2, 3, 0x20, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = slot
    ctx.rets['GetModelEntry'] = lambda m, e=ent: e


def cam_lift_up(ctx):
    """LiftPlatformUnderActor(p, actor): the block under the actor refers to a platform that moves up."""
    rng = ctx.rng
    p, q = _scene(ctx)
    mo, tab = _platform_map(ctx, rng)
    a = _plain_actor(ctx)
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 2, rng.choice([0, 4, 8, 0xC, rng.getrandbits(8)]))
    ctx.w32(a + 0x30, rng.choice([0, rec, rec, rec]))
    ctx.w32(a + 0x2C, mo)
    ctx.args[0] = p
    ctx.args[1] = a
    # make the first entries valid platforms in the running state with a rising speed
    for k in (ctx.r32(rec + 0) & 0xFF, rec and 0):
        pass
    for kk in range(256):
        pl = ctx.r32(tab + 20 * kk)
        if pl:
            defn = ctx.r32(pl + 0x38)
            ctx.w16(pl + 0x32, rng.choice([0x1C, 0x1D, 0x1C, 0x1B, 0x1E]))
            ctx.w16(defn + 0x1A, rng.choice([-1, -8, -0x30, 0, 5]))
            ctx.w32(defn + 4, ctx.r32(a + 4) + rng.choice([0x280, 0x480, 0x27F, 0x481, 0x32, 0, -0x100, 0x2B0, 0x4B2]))



def _level_obj(ctx, rng, n=None):
    """A level object: halfword 0x60 of the block behind 0x228 -> 4 = platform count, table of 20 byte entries at 0x250."""
    L = ctx.hscratch(0x260)
    _rnd(ctx, L, 0x260)
    b1 = ctx.hscratch(0x10)
    b2 = ctx.hscratch(0x70)
    if n is None:
        n = rng.choice([0, 1, 3, 5, 8])
    ctx.w32(L + 0x228, b1)
    ctx.w32(b1 + 4, b2)
    ctx.w16(b2 + 0x60, n)
    tab = ctx.hscratch(20 * 12)
    _rnd(ctx, tab, 20 * 12)
    ctx.w32(L + 0x250, tab)
    for k in range(12):
        e = tab + 20 * k
        if rng.random() < 0.7:
            plat = ctx.hscratch(0x40)
            defn = ctx.hscratch(0x50)
            _rnd(ctx, plat, 0x40)
            _rnd(ctx, defn, 0x50)
            ctx.w32(plat + 0x38, defn)
            ctx.w32(e, plat)
            ctx.w16(plat + 0x32, rng.choice([0x1B, 0x1C, 0x1D, 3, rng.getrandbits(16)]))
        else:
            ctx.w32(e, 0)
        for off in (8, 0xA):
            ctx.w16(e + off, rng.choice([0, 0x100, 0x400, 0x1000, 0xFFFF, rng.getrandbits(16)]))
    return L, tab, n


def _handler_env(ctx, n=None):
    """Event handler arguments (rec, obj): obj->0x38->0x10 is the level object."""
    rng = ctx.rng
    L, tab, n = _level_obj(ctx, rng, n)
    obj = ctx.hscratch(0x40)
    mid = ctx.hscratch(0x40)
    ctx.w32(obj + 0x38, mid)
    ctx.w32(mid + 0x10, L)
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 1, rng.choice([0, 1, 2, n, n - 1 if n else 0, 0xFF, rng.getrandbits(8), rng.randrange(0, 6)]))
    ctx.args[0] = rec
    ctx.args[1] = obj
    return rec, tab, L


def plat_make(ctx):
    """CreateLift(L, idx)"""
    rng = ctx.rng
    L, tab, n = _level_obj(ctx, rng)
    ent_rec = ctx.hscratch(8)
    _rnd(ctx, ent_rec, 8)
    for k in range(12):
        e = tab + 20 * k
        ctx.w8(e + 0xF, rng.getrandbits(8))
        ctx.w8(e + 0x11, rng.choice([0xFF, 0, 7, rng.getrandbits(8)]))
        ctx.w8(e + 0x13, rng.getrandbits(8))
    ctx.args[0] = L
    ctx.args[1] = rng.choice([0, 1, n - 1, n, n + 1, 0x10000 | rng.randrange(0, 4), rng.getrandbits(32)]) if n else 0
    req = ctx.hscratch(0xA0)
    _rnd(ctx, req, 0xA0)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(slot + 0x38, req)
    ctx.rets['AllocFileSlot'] = lambda m, s=slot: 0 if m.rng.random() < 0.2 else s
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.25 else 0x80100040


def plat_all(ctx):
    """CreatePlatforms(L)"""
    rng = ctx.rng
    L, tab, n = _level_obj(ctx, rng)
    ctx.args[0] = L
    ctx.rets['CreateLift'] = lambda m: 0 if m.rng.random() < 0.4 else 0x80100100 + 0x10 * m.rng.randrange(8)


def plat_event(ctx):
    """HandleAddPlatformCounterEvent / 88 / ACEC / AD44 / ADAC and the other event handlers"""
    rec, tab, L = _handler_env(ctx)
    rng = ctx.rng
    for k in range(12):
        ctx.w8(tab + 20 * k + 0x10, rng.choice([0, 1, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w8(rec + 2, rng.choice([0, 1, 5, 0x80, 0xFF, rng.getrandbits(8)]))


def plat_event2(ctx):
    """HandleMovePlatformEvent / HandleMovePlatformFractionEvent / HandleSetPlatformModelEvent"""
    rec, tab, L = _handler_env(ctx)
    rng = ctx.rng
    ctx.w8(rec + 2, rng.choice([0, 1, 0xFF, 2, 0x80, rng.getrandbits(8)]))
    ctx.w8(rec + 3, rng.choice([0, 1, 5, 0xFF, 0x10, rng.getrandbits(8)]))
    for k in range(12):
        e = tab + 20 * k
        p = ctx.r32(e)
        if p:
            d = ctx.r32(p + 0x38)
            ctx.w32(d + 0x40, rng.choice([ctx.r32(e + 8) & 0xFFFF, ctx.r32(e + 8) & 0xFFFF, ctx.r32(e + 0xA) & 0xFFFF, rng.getrandbits(32)]))
            ctx.w32(d + 4, rng.choice([0, 0x100, 0x400, 0x1000, rng.randrange(-0x2000, 0x2000)]))
        ctx.w8(e + 0x12, rng.getrandbits(4))
    ctx.rets['StartPlatformMove'] = lambda m: m.rng.choice([0, 0, 1, -1, 0x10, -0x10])


def plat_speed(ctx):
    """StartPlatformMove(kind, ent, plat, def)"""
    rng = ctx.rng
    ent = ctx.hscratch(0x20)
    _rnd(ctx, ent, 0x20)
    d = ctx.hscratch(0x50)
    _rnd(ctx, d, 0x50)
    y = rng.randrange(-0x1000, 0x1000)
    ctx.w32(d + 4, y)
    ctx.w32(d + 0x40, y + rng.choice([0, 0, 1, -1, 0x100, -0x100, rng.randrange(-0x2000, 0x2000)]))
    ctx.w16(d + 0x1A, rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 1, 2, 0xF, 0x10, 0x11, 0xFF, rng.getrandbits(8), rng.getrandbits(32)])
    ctx.args[1] = ent
    ctx.args[2] = rng.getrandbits(32)
    ctx.args[3] = d


def save_block(ctx):
    """LoadStartPositionFromSave / StoreStartPositionToSave(a)"""
    a = ctx.hscratch(0x12E0)
    _rnd(ctx, a + 0x12C0, 0x20)
    ctx.args[0] = a


def step_towards(ctx):
    """MoveValueTowards / MoveValueDownTowards(a, b, step)"""
    rng = ctx.rng
    a = rng.choice([0, 1, -1, 0x7FFF, -0x8000, rng.randrange(-0x9000, 0x9000), rng.getrandbits(32)])
    b = a + rng.choice([0, 1, -1, 5, -5, 0x100, -0x100, rng.randrange(-0x400, 0x400)])
    ctx.args[0] = a & 0xFFFFFFFF
    ctx.args[1] = b & 0xFFFFFFFF
    ctx.args[2] = rng.choice([0, 1, 2, 5, 0x10, 0x100, -3 & 0xFFFFFFFF, rng.getrandbits(8)])


def player_rel(ctx):
    """UpdatePlayerRelativeInfo(actor)"""
    rng = ctx.rng
    _scene(ctx)
    ctx.args[0] = _plain_actor(ctx)
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetDirectionAngleXZ'] = _s15
    ctx.rets['GetAngleDifference'] = _s15
    ctx.rets['AngleToDirectionNumber'] = lambda m: m.rng.getrandbits(8)


def rand_row(ctx):
    """PickRandomResultByRow(row): the random number from GetRandomNumber decides the column."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 2, 3, 5, rng.getrandbits(32)]) & 0xFFFFFFFF
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 5, 50, 99, 100, 101, 0x7FFF, 0xFFFF, 0x10000 | m.rng.getrandbits(16), m.rng.getrandbits(32)])
    base = ctx.sym['CumulativeChanceRows']
    # a cumulative table: every row ends at 100 so the search stops
    for row in range(4):
        vals = sorted(rng.randrange(0, 101) for _ in range(6)) + [100]
        for i, v in enumerate(vals):
            ctx.w8(base + 14 * row + i, v)
    ctx.args[0] = rng.randrange(0, 4)


def rec_table(ctx):
    """GetObjectRecordHalfword(obj): record index at 0xDD."""
    o = ctx.hscratch(0x100)
    _rnd(ctx, o, 0x100)
    ctx.args[0] = o


def start_pos_clear(ctx):
    pass


def player_place(ctx):
    """PlacePlayerForLevel(level)"""
    rng = ctx.rng
    p, q = _scene(ctx, 0)
    scene = ctx.r32(ctx.sym['CurrentScene'])
    ctx.w32(p, rng.choice([0x204223 - 0x100, 0x20 * 0x8000 + 5, 0x40 * 0x8000 + 7, rng.randrange(0, 0x400000)]))
    ctx.w32(p + 8, rng.choice([0x42 * 0x8000 + 3, 0x219CE4, rng.randrange(0, 0x400000)]))
    ctx.w32(p + 4, rng.randrange(0, 0x2000))
    ctx.w16(p + 0x12, rng.getrandbits(16))
    ctx.w32(p + 0x4C, rng.choice([0, 0, 0x80100000]))
    ctx.w32(ctx.sym['SavedStartPositionX'], rng.choice([0, 0, 0x1234, 5 * 0x8000 + 3]))
    ctx.w32(ctx.sym['SavedStartPositionY'], rng.randrange(0, 0x1000))
    ctx.w32(ctx.sym['SavedStartPositionZ'], rng.choice([0, 0x8000 + 9, rng.randrange(0, 0x40000)]))
    ctx.w16(ctx.sym['SavedStartYaw'], rng.getrandbits(12))
    ctx.w32(ctx.sym['D_800D29B4'], rng.choice([0, 0x10, 0x10, rng.getrandbits(32)]))
    obj = ctx.hscratch(0x140)
    _rnd(ctx, obj, 0x140)
    defn = ctx.hscratch(0x10)
    _rnd(ctx, defn, 0x10)
    ctx.w32(obj + 0x34, defn)
    slot = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, obj)
    ctx.args[0] = rng.choice([0, 0x10, 0x11, 0x12, 0xFF, 1, 5, 0x10000, 0x100010, rng.getrandbits(32)])
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.4 else 0x80100040
    ctx.rets['CreateNewVehicle'] = lambda m, s=slot: 0 if m.rng.random() < 0.25 else s
    ctx.rets['GetStartVariant'] = lambda m: m.rng.choice([0, 1, 2, 4, 5, 0x105])
    ctx.rets['CreateVehicleSpawner'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100200


def player_state(ctx):
    """PlayerObjectSlotState(slot): the player's object (P + 0x4C) is the slot or not."""
    rng = ctx.rng
    p, q = _scene(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(slot + 0x38, ctx.hscratch(0x40))
    ctx.w32(p + 0x4C, rng.choice([slot, slot, 0, 0x1234]))
    ctx.args[0] = slot


def two_pos(ctx):
    """GetApproxDistanceXZ(a, b)"""
    a = ctx.hscratch(0x10)
    b = ctx.hscratch(0x10)
    _rnd(ctx, a, 0x10)
    _rnd(ctx, b, 0x10)
    ctx.args[0] = a
    ctx.args[1] = b


def fwd_args(ctx):
    """ForwardRotatingPartEffect(who, obj, kind, unused, arg5): the upper halves of the narrow arguments are garbage."""
    rng = ctx.rng
    ctx.args[2] = rng.getrandbits(32)
    ctx.args[3] = rng.getrandbits(32)
    ctx.args[4] = rng.getrandbits(32)


def row_addr(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 7, -1 & 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.args[1] = rng.getrandbits(32)


def base_angle(ctx):
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x100 | ctx.rng.randrange(0, 8)])


def turn_step(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 5, 7, 8, 0x3FF, 0x400, 0x401, 0x800, 0x7FFF, 0x8000, 0x10005, 0xFFFFFFF0, rng.getrandbits(32)])


def turn_yaw(ctx):
    """TurnObjectYaw(kind, obj)"""
    rng = ctx.rng
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    for off in (0, 8):
        ctx.w32(o + off, rng.choice([0, 0x8000 * rng.randrange(0, 8) + rng.choice([0, 0x7FFF, 0x4000, 5, 0x2000, 0x7000]), rng.getrandbits(20)]))
    ctx.w16(o + 0x116, rng.choice([0, 0x200, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['ObjectFlickerRow'], rng.randrange(0, 0x40))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x100, 0x102, rng.getrandbits(32)])
    ctx.args[1] = o
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0xC, 0xC, 0, 1, 0x10C, m.rng.getrandbits(8)])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0xC, 0xC, 0, 1, 0x10C, m.rng.getrandbits(8)])
    ctx.rets['GetDirectionBaseAngle'] = lambda m: m.rng.choice([0, 0x400, 0x800, 0xC00, 0xFFFFFC00, m.rng.getrandbits(15)])
    ctx.rets['GetTurnStep'] = lambda m: m.rng.choice([1, 2, 0x10, 0x80, 0xFF])


def cell_codes(ctx):
    """StoreGridCellCodes(a, b, obj, t1, t2, unused)"""
    rng = ctx.rng
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x103]) | (rng.getrandbits(24) << 8 if rng.random() < 0.3 else 0)
    ctx.args[1] = rng.randrange(0, 8) | (rng.getrandbits(24) << 8 if rng.random() < 0.3 else 0)
    ctx.args[2] = o
    ctx.args[3] = rng.choice([0, 64, -64 & 0xFFFFFFFF, rng.getrandbits(10)])
    ctx.args[4] = rng.choice([0, 64, 3, rng.getrandbits(10)])
    ctx.args[5] = rng.getrandbits(32)
    base = ctx.sym['CellCodeTableA']
    for i in range(4):
        ctx.w32(base + 4 * i, rng.choice([-1 & 0xFFFFFFFF, 0, 8, 0x40, rng.getrandbits(7)]))
    base = ctx.sym['CellCodeTableB']
    for i in range(4):
        ctx.w32(base + 4 * i, rng.choice([-1 & 0xFFFFFFFF, 0, 8, 0x40, rng.getrandbits(7)]))


def cell_pos(ctx):
    """ComputeCellNumbers(a, b, obj, pos, w)"""
    rng = ctx.rng
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    pos = ctx.hscratch(0x40)
    _rnd(ctx, pos, 0x40)
    for off in (0, 8):
        ctx.w32(pos + off, rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, 0xFFFF0000, 0x40000, rng.getrandbits(32)]))
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = o
    ctx.args[3] = pos
    ctx.args[4] = rng.getrandbits(32)


def turn_state(ctx):
    """SetObjectDirectionState(kind, unused, obj, src, w)"""
    rng = ctx.rng
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    s = ctx.hscratch(0x40)
    _rnd(ctx, s, 0x40)
    ctx.w16(s + 0x12, rng.choice([0, 0x400, 0x800, 0xBFF, 0xC00, 0xFFF, 0x7FF, 0x1000 - 1, 0xFC00, 0x8000, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 0x100, rng.getrandbits(32)])
    ctx.args[2] = o
    ctx.args[3] = s
    ctx.args[4] = rng.getrandbits(32)
    ctx.rets['AngleToDirectionNumber'] = lambda m: m.rng.getrandbits(8)


def start_variant(ctx):
    rng = ctx.rng
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 3, 2]))


def detach(ctx):
    """DetachCarriedObject(slot)"""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    carrier = ctx.hscratch(0x40)
    cobj = ctx.hscratch(0x100)
    _rnd(ctx, cobj, 0x100)
    ctx.w32(carrier + 0x38, cobj)
    ctx.w32(o + 0xD8, rng.choice([0, carrier, carrier]))
    ctx.w32(slot + 0x38, o)
    ctx.args[0] = slot


def hit_scan(ctx):
    """TestObjectCollisions(slot, stop) / FindFarVisibleObject(): the list iterator gives a few objects."""
    rng = ctx.rng
    _scene(ctx)
    slot = ctx.hscratch(0x40)
    objs = []
    slots = []
    for i in range(4):
        s = ctx.hscratch(0x40)
        o = ctx.hscratch(0x140)
        _rnd(ctx, o, 0x140)
        d = ctx.hscratch(0x40)
        _rnd(ctx, d, 0x40)
        ctx.w32(o + 0x34, d)
        ctx.w16(d + 0x1C, rng.choice([0, 0x100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
        ctx.w16(o + 0x120, rng.choice([0x12C, 0x12D, 0x12E, 0, 0xFFFF, rng.getrandbits(16)]))
        ctx.w32(s + 0x38, o)
        objs.append(o)
        slots.append(s)
    cobj = ctx.hscratch(0x140)
    _rnd(ctx, cobj, 0x140)
    d = ctx.hscratch(0x40)
    _rnd(ctx, d, 0x40)
    ctx.w32(cobj + 0x34, d)
    ctx.w16(d + 0x1C, rng.choice([0, 0x100, 0x400, rng.getrandbits(16)]))
    ctx.w32(slot + 0x38, cobj)
    seq = [slots[0], slot, slots[1], slots[2], slots[3]]
    if len(ctx.args) >= 2:
        ctx.args[0] = slot
        ctx.args[1] = rng.choice([0, 1, 0x100, rng.getrandbits(32)])
    ctx.rets['RewindListCursor'] = lambda m: seq[0]

    def nxt(m):
        m.k = getattr(m, 'k', 0) + 1
        return seq[m.k] if m.k < len(seq) else 0

    ctx.rets['AdvanceListCursor'] = nxt
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x27FF, 0x2800, 0x2801, 0x100, 0x7FFFFFFF, 0xFFFFFF00])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([1, 1, 0, 0x101])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([1, 1, 0, 0x101])
    ctx.rets['DetachCarriedObject'] = lambda m: 0



def spawn_obj(ctx):
    """CreateNewVehicle(kind, P, mode, x, z, yaw)"""
    rng = ctx.rng
    P = ctx.hscratch(0x40)
    _rnd(ctx, P, 0x40)
    for off in (0, 4, 8):
        ctx.w32(P + off, rng.choice([0, 0x7FFF, 0x8000, 0x4000, 0xFFFF8000, rng.randrange(0, 0x100000)]))
    tab = ctx.sym['VehicleKindRecords']
    for k in range(4):
        _rnd(ctx, tab + 32 * k, 32)
        ctx.w16(tab + 32 * k + 0xE, rng.choice([0, 0x28, 0x29, 0x2A, 0x2B, 0x27, 5, rng.getrandbits(16)]))
        ctx.w16(tab + 32 * k + 0x12, rng.choice([0, 1, 0x7FFF, 0x8000, 100, rng.getrandbits(16)]))
    for i in range(64):
        ctx.w8(ctx.sym['CellDirectionCodes'] + i, rng.choice([0, 2, 4, 6, 8, 0xFE, rng.getrandbits(8)]))
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    req = ctx.hscratch(0x140)
    _rnd(ctx, req, 0x140)
    ctx.w32(slot + 0x38, req)
    ent = ctx.hscratch(0x20)
    _rnd(ctx, ent, 0x20)
    ctx.w32(ent + 0xC, rng.choice([0, 0, 5]))
    rec1 = ctx.hscratch(8)
    _rnd(ctx, rec1, 8)
    ctx.w8(rec1 + 3, rng.choice([0xD3, 0xD3, 0xD2, 0]))
    ctx.args[0] = rng.choice([0, 0, 1, 2, 3, 0x10000 | rng.randrange(0, 4)])
    ctx.args[1] = P
    ctx.args[2] = rng.choice([0, 1, 1, 2, 5, 7, 9, 0x101])
    ctx.args[3] = rng.choice([0, 0, rng.randrange(0, 0x100000)])
    ctx.args[4] = rng.choice([0, 0, rng.randrange(0, 0x100000)])
    ctx.args[5] = rng.choice([0, 0x400, 0x800, 0xC00, 0x10001, rng.getrandbits(32)])
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    ctx.rets['AllocFileSlot'] = lambda m, s=slot: 0 if m.rng.random() < 0.12 else s
    ctx.rets['GetStartVariant'] = lambda m: m.rng.choice([0, 1, 2, 3])
    ctx.rets['GetModelEntry'] = lambda m, e=ent: e
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetSceneDirectionCode'] = lambda m: m.rng.choice([0, 2, 4, 6, 8, 0x102, m.rng.getrandbits(8)])
    ctx.rets['AngleToDirectionNumber'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['GetObjectRecordAtPos'] = lambda m, r=rec1: 0 if m.rng.random() < 0.25 else r
    ctx.rets['TestObjectCollisions'] = lambda m: m.rng.choice([0, 0, 1, 0x101, 2])
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.getrandbits(14)
    ctx.rets['@c2dd0_len'] = lambda m: m.rng.choice([0, 0x3BFF, 0x3C00, 0x3C01, 0x10000, 0xFFFFC000])


SETUPS = {
    'SetCurrentCameraBlock': cam_store,
    'GetCameraBlock': cam_get,
    'CopyCameraToRender': cam_apply,
    'CellPositionToCameraPos': cam_pos,
    'DebugViewActorOnMap': cam_debug,
    'SetupCameraFromActor': cam_setup,
    'SetupCameraFromActorAndJump': cam_setup,
    'StepCameraAxis': cam_step,
    'CameraTask': cam_follow,
    'WalkCameraRay': cam_ray,
    'GetCameraTransitionFrames': cam_frames,
    'CameraFollowStep': cam_target,
    'PlayerCameraTask': cam_state,
    'GetBlockKindAtPosition': cam_kind,
    'CanCameraStayAt': cam_free,
    'MoveCameraBySpeed': cam_move,
    'PushCameraOutOfWalls': cam_push,
    'FitCameraHeight': cam_fit,
    'GetCameraModeForActor': cam_mode_pick,
    'PlaceCameraBehindActor': cam_place,
    'GetWantedCameraPosition': cam_wanted,
    'GetCameraModeOffset': cam_offset,
    'SetCameraTargetActor': cam_target_set,
    'ShouldCameraCut': cam_cut,
    'UpdateCameraTowardsTarget': cam_follow_target,
    'SetCameraOverrideMode': cam_override,
    'ResetCameraModes': cam_clear,
    'HandleSetMapObjectByteEvent': cam_event,
    'GetCameraYawSpeed': cam_speed,
    'MarkMapCellBlock': cam_mark,
    'GetBlockFloorHeight': cam_floor,
    'GetBlockCeilingHeight': cam_floor,
    'PlatformState': cam_lift_state,
    'LiftPlatformUnderActor': cam_lift_up,
    'CreateLift': plat_make,
    'CreatePlatforms': plat_all,
    'HandleAddPlatformCounterEvent': plat_event,
    'HandleSubPlatformCounterEvent': plat_event,
    'HandleSetPlatformCounterEvent': plat_event,
    'CheckPlatformCounterEvent': plat_event,
    'CheckPlatformAtRestEvent': plat_event,
    'StartPlatformMove': plat_speed,
    'HandleMovePlatformEvent': plat_event2,
    'HandleMovePlatformFractionEvent': plat_event2,
    'HandleSetPlatformModelEvent': plat_event2,
    'LoadStartPositionFromSave': save_block,
    'StoreStartPositionToSave': save_block,
    'MoveValueTowards': step_towards,
    'MoveValueDownTowards': step_towards,
    'UpdatePlayerRelativeInfo': player_rel,
    'PickRandomResultByRow': rand_row,
    'GetObjectRecordHalfword': rec_table,
    'ClearSavedStartPosition': start_pos_clear,
    'PlacePlayerForLevel': player_place,
    'PlayerObjectSlotState': player_state,
    'GetApproxDistanceXZ': two_pos,
    'ForwardRotatingPartEffect': fwd_args,
    'GetTableRowAddress': row_addr,
    'GetDirectionBaseAngle': base_angle,
    'GetTurnStep': turn_step,
    'TurnObjectYaw': turn_yaw,
    'StoreGridCellCodes': cell_codes,
    'ComputeCellNumbers': cell_pos,
    'SetObjectDirectionState': turn_state,
    'GetStartVariant': start_variant,
    'DetachCarriedObject': detach,
    'TestObjectCollisions': hit_scan,
    'FindFarVisibleObject': hit_scan,
    'CreateNewVehicle': spawn_obj,
}
