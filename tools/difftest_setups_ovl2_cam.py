"""difftest setups for src/reimpl/ovl2/ovl2_text_800A73C8.c (OVERLAY2 camera code), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
STACK_ARGS = {'func_800A751C': {3: 12}, 'func_8003DE98': {3: 0}, 'func_8002DFE4': {3: 0}, 'func_800A8330': {1: 12}, 'func_800A83B4': {1: 8}, 'func_800A895C': {3: 6}, 'func_8002E3B4': {0: [(0, 4), (8, 4)], 1: [(0, 4), (8, 4)]}, 'func_800C2DD0': {0: [(0, 4), (8, 4)], 2: 0}, 'func_8002DE2C': {1: [(0, 4), (8, 4)]}, 'func_800A8A4C': {0: 0}, 'func_800A9684': {0: 0}}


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
    """func_800A73E8(cam): NULL takes the current camera (GsGetWorkBase_ovl2), which may be NULL too."""
    rng = ctx.rng
    b = _blk(ctx)
    ctx.w16(b + 0x82, rng.choice([0, 0, 1, 5, rng.getrandbits(16)]))
    for off in (0x7A, 0x7C, 0x7E):
        ctx.w16(b + off, rng.choice([0, 1, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(b, rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    ctx.w32(b + 8, rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    if rng.random() < 0.3:
        ctx.args[0] = 0
        ctx.rets['GsGetWorkBase_ovl2'] = lambda m, v=b: 0 if m.rng.random() < 0.25 else v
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
    """func_800A751C(out, cam, actor, pos, yawStep, pitchStep, set)"""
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
    """func_800A75D8(cam, actor)"""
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
    """func_800A7740(cam, src, rot, m) / func_800A7834: cam may be NULL (current camera)."""
    rng = ctx.rng
    b = _blk(ctx)
    _cam_src(ctx)
    if rng.random() < 0.3:
        ctx.args[0] = 0
        ctx.rets['GsGetWorkBase_ovl2'] = lambda m, v=b: 0 if m.rng.random() < 0.3 else v
    else:
        ctx.args[0] = b


def cam_step(ctx):
    """func_800A78C0(a, b): differences around +-0x400."""
    rng = ctx.rng
    b = rng.choice([0, rng.randrange(-0x10000, 0x10000), rng.getrandbits(32) >> 2])
    d = rng.choice([0, 1, -1, 7, -7, 8, 0x3FF, 0x400, 0x401, -0x3FF, -0x400, -0x401, 0x1000, -0x1000, rng.randrange(-0x2000, 0x2000)])
    ctx.args[0] = (b + d) & 0xFFFFFFFF
    ctx.args[1] = b & 0xFFFFFFFF


def cam_follow(ctx):
    """func_800A7918(slot): state 3 / 0x1B / 0x1C / other, target around +-0x2000 from the position."""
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
    """func_800A7A94(cam): ray steps; func_800A8330 blocks at the k-th step (or never)."""
    rng = ctx.rng
    b = _blk(ctx, 0x4000)
    ctx.w16(b + 0x6A, rng.choice([0, 0x400, 0x800, 0xC00, 0x200, 0x1000 + 5, rng.getrandbits(16)]))
    ctx.w32(b + 0x64, rng.choice([0, 1, 100, 360, 500, 1000, rng.randrange(0, 3000)]))
    ctx.args[0] = b
    k = rng.choice([0, 0, 1, 2, 3, 5])

    def blocked(m):
        m.n = getattr(m, 'n', 0) + 1
        return 1 if m.n == k else 0

    ctx.rets['func_800A8330'] = blocked
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040


def cam_frames(ctx):
    """func_800A7C84(cam): the mode at 0x86, the scene objects behind D_800D26F8[0]."""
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
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x58, rng.choice([0, 4, 0xFFFFFFFB, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(obj + 0x4C, f)
    ctx.w32(f + 0x38, f2)
    ctx.w16(f2 + 0x116, rng.choice([0, 0x4000, 0xBFFF, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['func_800A7A94'] = lambda m: m.rng.choice([0, 1, 0x10000, 0xFFFF])


def cam_target(ctx):
    """func_800A7D5C(c, d): moderate positions and speeds, the frame count from func_800A7C84 is never 0."""
    rng = ctx.rng
    c = _blk(ctx, 0x4000)
    d = _blk(ctx, 0x4000)
    ctx.args[0] = c
    ctx.args[1] = rng.choice([d, d, c])
    for blk in (c, d):
        for off in (0x18, 0x1A, 0x1C):
            ctx.w16(blk + off, rng.choice([0, 1, -1, 2, -2, 3, rng.randrange(-300, 300), rng.getrandbits(16)]))
    ctx.rets['func_800A7C84'] = lambda m: m.rng.choice([1, 2, 3, 4, 7, -1, -2, 0x7FFF, -0x7FFF, 15])
    ctx.rets['func_8002E3EC'] = lambda m: m.rng.choice([0, 1, -1, 2, -2, 3, -3, m.rng.randrange(-0x800, 0x800)])


def cam_state(ctx):
    """func_800A7FC0(slot): state 3 / 0x1B / 0x1C / other; shake counter and tilt around their limits."""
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
    """func_800A82CC(rec, pos): kinds around 0x64 .. 0x83."""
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
    ctx.rets['func_80033758'] = lambda m: 0 if m.rng.random() < 0.3 else buf


def cam_free(ctx):
    """func_800A8330(rec, pos): height byte at 4 against pos->y."""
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
    ctx.rets['func_800A82CC'] = lambda m: m.rng.choice([0xFF, 0xFF, 0, 0x40, 0x64, m.rng.getrandbits(8)])



def _scene(ctx, flags=None):
    """D_800D26F8[0] -> scene -> player file P (flags 0x58, 0x4C -> object -> 0x38 -> block, 0x68 -> record area)."""
    rng = ctx.rng
    scene = ctx.hscratch(0x40)
    p = ctx.hscratch(0x80)
    f = ctx.hscratch(0x40)
    f2 = ctx.hscratch(0x140)
    q = ctx.hscratch(0x1180)
    _rnd(ctx, p, 0x80)
    _rnd(ctx, f2, 0x140)
    _rnd(ctx, q + 0x1150, 0x20)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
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
    """func_800A83B4(pos, v): speeds and flags; func_800A8330 blocks some of the steps."""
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
    ctx.rets['func_800A8330'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001])
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040


def cam_push(ctx):
    """func_800A860C(pos)"""
    rng = ctx.rng
    pos = ctx.hscratch(0x10)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.choice([0, 0x1FF, 0x200, 0x7F, -1, rng.randrange(-0x4000, 0x4000)]))
    ctx.args[0] = pos
    ctx.rets['func_800A8330'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001])
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040


def cam_fit(ctx):
    """func_800A877C(pos, lo, hi): floor and ceiling of the block relative to the camera height."""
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
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.15 else rec
    ctx.rets['func_800338DC'] = lambda m: floor & 0xFFFFFFFF
    ctx.rets['func_80033B94'] = lambda m: ceil & 0xFFFFFFFF


def cam_mode_pick(ctx):
    """func_800A886C(actor, cam): the global mode, the override, the player's flags."""
    rng = ctx.rng
    ctx.w16(ctx.sym['D_800D12E0'], rng.choice([0x40, 0x40, 0x40, 0x41, 0, rng.getrandbits(16)]))
    _scene(ctx)
    a = _plain_actor(ctx)
    rec = ctx.hscratch(8)
    ctx.w32(a + 0x30, rec)
    b = _blk(ctx)
    ctx.w16(b + 0x88, rng.choice([0, 0, 0x4B, 0x100, 0xFF, 0x45, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['D_800D28C8'], rng.choice([0, 1, 3, 4, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['Core_Flags'], rng.choice([0, 2, 0x40, 3, rng.getrandbits(32)]))
    ctx.args[0] = a
    ctx.args[1] = b
    ctx.rets['func_800A82CC'] = lambda m: m.rng.choice([0, 0xFF, 0x40, 0x4C, 0x45, m.rng.getrandbits(8)])


def cam_place(ctx):
    """func_800A895C(actor, pos, n, dir)"""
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

    ctx.rets['func_800A83B4'] = hit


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
    """func_800A8A4C(pos, actor, cur, cam, mode)"""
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
    ctx.w32(ctx.sym['Core_Flags'], rng.choice([0, 0x40, 0x41, rng.getrandbits(32)]))
    for sym in ('D_800D26A0', 'D_800D26A8'):
        ctx.w32(ctx.sym[sym], rng.randrange(-0x400, 0x400))
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.2 else 0x80100040
    ctx.rets['func_80033758'] = lambda m, o=mo: 0 if m.rng.random() < 0.2 else o
    ctx.rets['func_800A8330'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['func_800A860C'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['func_80090994'] = lambda m: m.rng.choice([0, 0x10, 0x100, 0x1000, 0xE00])
    ctx.rets['func_8002E3B4'] = lambda m: m.rng.choice([0, 0x100, 0x800, 0xFFF, 0x1234, 0xFFFFFF00, m.rng.getrandbits(15)])
    ctx.rets['func_8002E3EC'] = lambda m: m.rng.choice([0, 1, 0xFFFFFFFF, 0x7F, 0xFF, 0x100, 0xFFFFFF00, m.rng.getrandbits(15)])
    ctx.rets['func_8002DE2C'] = lambda m: m.rng.choice([0, 0x23F, 0x400, 0x1000])



def _s15(m):
    """A value that is valid as an s16 return (sign extended)."""
    return m.rng.choice([0, 1, 0x100, 0x800, 0xFFF, 0xFFFFFF00, 0xFFFFFFFF, m.rng.getrandbits(15)])


def cam_offset(ctx):
    """func_800A9684(pos, len, actor, unused, cam, mode)"""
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
    ctx.w32(ctx.sym['D_800D26A0'], rng.randrange(-0x400, 0x400))
    ctx.w32(ctx.sym['D_800D26A8'], rng.randrange(-0x400, 0x400))
    tgt = ctx.hscratch(0x40)
    _rnd(ctx, tgt, 0x40)
    obj = ctx.hscratch(0x40)
    ctx.w32(obj + 0x38, tgt)
    ctx.rets['func_800C82C8'] = lambda m: 0 if m.rng.random() < 0.3 else obj
    ctx.rets['func_80090994'] = lambda m: m.rng.choice([0, 0x10, 0x100, 0x1000, 0xE00])


def cam_target_set(ctx):
    ctx.w32(ctx.sym['D_800D2AD4'], ctx.hscratch(0x90))
    ctx.args[0] = ctx.rng.getrandbits(32)


def cam_cut(ctx):
    """func_800A9DA8(cam, from, to)"""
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
    """func_800A9E60(cam): the target actor at 0x34."""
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
    ctx.rets['func_800A886C'] = lambda m, v=mode: v if m.rng.random() < 0.7 else (m.rng.choice([0x40, 0x54, 0x4C, 0x4B, 0x55, 0x56, 0x42, 0x100]))
    ctx.rets['func_800A8A4C'] = lambda m: 0
    ctx.rets['SquareRoot0'] = lambda m: m.rng.choice([0, 0x400, 0x401, 0x3FF, 0x2000, 0x100, 0x1FF, m.rng.getrandbits(14)])
    ctx.rets['func_800A9DA8'] = lambda m: m.rng.choice([0, 0, 1, 1, 0x10000, 2])
    ctx.rets['func_8002E3B4'] = _s15
    ctx.rets['func_8002E3EC'] = lambda m: m.rng.choice([0, 0xFF, 0x100, 0xFFFFFF01, 0xFFFFFF00, 0xFFFFFEFF, 0x101, m.rng.getrandbits(15)])
    ctx.rets['func_8002DE2C'] = lambda m: m.rng.choice([0, 0x23F, 0x300, 0x2FF, 0x400, 0x1000, 0xFFFFFF00, 0xFFFFFE00])
    ctx.rets['func_8002E080'] = lambda m: m.rng.getrandbits(14)


def cam_override(ctx):
    """func_800AA250(cam, mode)"""
    rng = ctx.rng
    ctx.w16(ctx.sym['D_800D12E0'], rng.choice([0x40, 0x40, 0x40, 0x41, rng.getrandbits(16)]))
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
    """func_800AA308(rec, obj): rec[1] < 0x84 stores rec[2] into the table behind obj->0x38->0x10."""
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
    """func_800AA348(): GsGetWorkBase_ovl2 gives the camera block."""
    rng = ctx.rng
    b = _blk(ctx)
    ctx.w32(b + 0x34, rng.choice([0, 1]))
    for off in (0x10, 0x3C):
        ctx.w16(b + off, rng.choice([0, 0x800, 0x801, 0x7FF, 0xFFF, 0x1000, 0xF000, 0x8000, rng.getrandbits(16)]))
    ctx.rets['GsGetWorkBase_ovl2'] = lambda m, v=b: v


def cam_mark(ctx):
    """func_800AA3D0(val, base, cnt, rows, flag)"""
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
    """func_800AA468 / func_800AA4FC(rec, x, z)"""
    rng = ctx.rng
    mo, tab = _platform_map(ctx, rng)
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.w8(rec + 2, rng.choice([0, 4, 8, 0xC, rng.getrandbits(8)]))
    ctx.args[0] = rec
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = rng.getrandbits(32)
    ctx.rets['func_80033758'] = lambda m: 0 if m.rng.random() < 0.2 else mo


def cam_lift_state(ctx):
    """func_800AA59C(slot): lift state machine; request = platform, 0x34 = definition, player = D_800D26F8[0]->0x38."""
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
    ctx.rets['Models_GetEntry'] = lambda m, e=ent: e


def cam_lift_up(ctx):
    """func_800AA86C(p, actor): the block under the actor refers to a platform that moves up."""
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
    """func_800AA9A8(L, idx)"""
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
    ctx.rets['func_80050364'] = lambda m, s=slot: 0 if m.rng.random() < 0.2 else s
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.25 else 0x80100040


def plat_all(ctx):
    """func_800AABA4(L)"""
    rng = ctx.rng
    L, tab, n = _level_obj(ctx, rng)
    ctx.args[0] = L
    ctx.rets['func_800AA9A8'] = lambda m: 0 if m.rng.random() < 0.4 else 0x80100100 + 0x10 * m.rng.randrange(8)


def plat_event(ctx):
    """func_800AAC24 / 88 / ACEC / AD44 / ADAC and the other event handlers"""
    rec, tab, L = _handler_env(ctx)
    rng = ctx.rng
    for k in range(12):
        ctx.w8(tab + 20 * k + 0x10, rng.choice([0, 1, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w8(rec + 2, rng.choice([0, 1, 5, 0x80, 0xFF, rng.getrandbits(8)]))


def plat_event2(ctx):
    """func_800AAEB4 / func_800AAFB8 / func_800AB088"""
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
    ctx.rets['func_800AAE2C'] = lambda m: m.rng.choice([0, 0, 1, -1, 0x10, -0x10])


def plat_speed(ctx):
    """func_800AAE2C(kind, ent, plat, def)"""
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
    """func_800AB118 / func_800AB150(a)"""
    a = ctx.hscratch(0x12E0)
    _rnd(ctx, a + 0x12C0, 0x20)
    ctx.args[0] = a


def step_towards(ctx):
    """func_800AB18C / func_800AB1EC(a, b, step)"""
    rng = ctx.rng
    a = rng.choice([0, 1, -1, 0x7FFF, -0x8000, rng.randrange(-0x9000, 0x9000), rng.getrandbits(32)])
    b = a + rng.choice([0, 1, -1, 5, -5, 0x100, -0x100, rng.randrange(-0x400, 0x400)])
    ctx.args[0] = a & 0xFFFFFFFF
    ctx.args[1] = b & 0xFFFFFFFF
    ctx.args[2] = rng.choice([0, 1, 2, 5, 0x10, 0x100, -3 & 0xFFFFFFFF, rng.getrandbits(8)])


def player_rel(ctx):
    """func_800AB214(actor)"""
    rng = ctx.rng
    _scene(ctx)
    ctx.args[0] = _plain_actor(ctx)
    ctx.rets['func_8002DE2C'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['func_8002E3B4'] = _s15
    ctx.rets['func_8002E3EC'] = _s15
    ctx.rets['func_8002E6AC'] = lambda m: m.rng.getrandbits(8)


def rand_row(ctx):
    """func_800AB2C8(row): the random number from func_8004F924 decides the column."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 2, 3, 5, rng.getrandbits(32)]) & 0xFFFFFFFF
    ctx.rets['func_8004F924'] = lambda m: m.rng.choice([0, 1, 5, 50, 99, 100, 101, 0x7FFF, 0xFFFF, 0x10000 | m.rng.getrandbits(16), m.rng.getrandbits(32)])
    base = ctx.sym['D_8008EA50']
    # a cumulative table: every row ends at 100 so the search stops
    for row in range(4):
        vals = sorted(rng.randrange(0, 101) for _ in range(6)) + [100]
        for i, v in enumerate(vals):
            ctx.w8(base + 14 * row + i, v)
    ctx.args[0] = rng.randrange(0, 4)


def rec_table(ctx):
    """func_800AB384(obj): record index at 0xDD."""
    o = ctx.hscratch(0x100)
    _rnd(ctx, o, 0x100)
    ctx.args[0] = o


def start_pos_clear(ctx):
    pass


def player_place(ctx):
    """func_800AB3D0(level)"""
    rng = ctx.rng
    p, q = _scene(ctx, 0)
    scene = ctx.r32(ctx.sym['D_800D26F8'])
    ctx.w32(p, rng.choice([0x204223 - 0x100, 0x20 * 0x8000 + 5, 0x40 * 0x8000 + 7, rng.randrange(0, 0x400000)]))
    ctx.w32(p + 8, rng.choice([0x42 * 0x8000 + 3, 0x219CE4, rng.randrange(0, 0x400000)]))
    ctx.w32(p + 4, rng.randrange(0, 0x2000))
    ctx.w16(p + 0x12, rng.getrandbits(16))
    ctx.w32(p + 0x4C, rng.choice([0, 0, 0x80100000]))
    ctx.w32(ctx.sym['D_800D12F0'], rng.choice([0, 0, 0x1234, 5 * 0x8000 + 3]))
    ctx.w32(ctx.sym['D_800D12F4'], rng.randrange(0, 0x1000))
    ctx.w32(ctx.sym['D_800D12F8'], rng.choice([0, 0x8000 + 9, rng.randrange(0, 0x40000)]))
    ctx.w16(ctx.sym['D_800D12FC'], rng.getrandbits(12))
    ctx.w32(ctx.sym['D_800D29B4'], rng.choice([0, 0x10, 0x10, rng.getrandbits(32)]))
    obj = ctx.hscratch(0x140)
    _rnd(ctx, obj, 0x140)
    defn = ctx.hscratch(0x10)
    _rnd(ctx, defn, 0x10)
    ctx.w32(obj + 0x34, defn)
    slot = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, obj)
    ctx.args[0] = rng.choice([0, 0x10, 0x11, 0x12, 0xFF, 1, 5, 0x10000, 0x100010, rng.getrandbits(32)])
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.4 else 0x80100040
    ctx.rets['func_800AC034'] = lambda m, s=slot: 0 if m.rng.random() < 0.25 else s
    ctx.rets['func_800ABD58'] = lambda m: m.rng.choice([0, 1, 2, 4, 5, 0x105])
    ctx.rets['func_800B2898'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100200


def player_state(ctx):
    """func_800AB75C(slot): the player's object (P + 0x4C) is the slot or not."""
    rng = ctx.rng
    p, q = _scene(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(slot + 0x38, ctx.hscratch(0x40))
    ctx.w32(p + 0x4C, rng.choice([slot, slot, 0, 0x1234]))
    ctx.args[0] = slot


def two_pos(ctx):
    """func_800AB7E0(a, b)"""
    a = ctx.hscratch(0x10)
    b = ctx.hscratch(0x10)
    _rnd(ctx, a, 0x10)
    _rnd(ctx, b, 0x10)
    ctx.args[0] = a
    ctx.args[1] = b


def fwd_args(ctx):
    """func_800AB814(who, obj, kind, unused, arg5): the upper halves of the narrow arguments are garbage."""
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
    """func_800AB8FC(kind, obj)"""
    rng = ctx.rng
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    for off in (0, 8):
        ctx.w32(o + off, rng.choice([0, 0x8000 * rng.randrange(0, 8) + rng.choice([0, 0x7FFF, 0x4000, 5, 0x2000, 0x7000]), rng.getrandbits(20)]))
    ctx.w16(o + 0x116, rng.choice([0, 0x200, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_800D12E8'], rng.randrange(0, 0x40))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x100, 0x102, rng.getrandbits(32)])
    ctx.args[1] = o
    ctx.rets['ObjVisible'] = lambda m: m.rng.choice([0xC, 0xC, 0, 1, 0x10C, m.rng.getrandbits(8)])
    ctx.rets['func_800B282C'] = lambda m: m.rng.choice([0xC, 0xC, 0, 1, 0x10C, m.rng.getrandbits(8)])
    ctx.rets['func_800AB850'] = lambda m: m.rng.choice([0, 0x400, 0x800, 0xC00, 0xFFFFFC00, m.rng.getrandbits(15)])
    ctx.rets['func_800AB8BC'] = lambda m: m.rng.choice([1, 2, 0x10, 0x80, 0xFF])


def cell_codes(ctx):
    """func_800ABA94(a, b, obj, t1, t2, unused)"""
    rng = ctx.rng
    o = ctx.hscratch(0x140)
    _rnd(ctx, o, 0x140)
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x103]) | (rng.getrandbits(24) << 8 if rng.random() < 0.3 else 0)
    ctx.args[1] = rng.randrange(0, 8) | (rng.getrandbits(24) << 8 if rng.random() < 0.3 else 0)
    ctx.args[2] = o
    ctx.args[3] = rng.choice([0, 64, -64 & 0xFFFFFFFF, rng.getrandbits(10)])
    ctx.args[4] = rng.choice([0, 64, 3, rng.getrandbits(10)])
    ctx.args[5] = rng.getrandbits(32)
    base = ctx.sym['D_8008EAC4']
    for i in range(4):
        ctx.w32(base + 4 * i, rng.choice([-1 & 0xFFFFFFFF, 0, 8, 0x40, rng.getrandbits(7)]))
    base = ctx.sym['D_8008EAD4']
    for i in range(4):
        ctx.w32(base + 4 * i, rng.choice([-1 & 0xFFFFFFFF, 0, 8, 0x40, rng.getrandbits(7)]))


def cell_pos(ctx):
    """func_800ABBCC(a, b, obj, pos, w)"""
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
    """func_800ABC50(kind, unused, obj, src, w)"""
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
    ctx.rets['func_8002E6AC'] = lambda m: m.rng.getrandbits(8)


def start_variant(ctx):
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2, 3, 2]))


def detach(ctx):
    """func_800ABDB4(slot)"""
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
    """func_800ABDEC(slot, stop) / func_800ABF60(): the list iterator gives a few objects."""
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
    ctx.rets['func_80050740'] = lambda m: seq[0]

    def nxt(m):
        m.k = getattr(m, 'k', 0) + 1
        return seq[m.k] if m.k < len(seq) else 0

    ctx.rets['func_80050758'] = nxt
    ctx.rets['func_8002DE2C'] = lambda m: m.rng.choice([0, 0x27FF, 0x2800, 0x2801, 0x100, 0x7FFFFFFF, 0xFFFFFF00])
    ctx.rets['ObjVisible'] = lambda m: m.rng.choice([1, 1, 0, 0x101])
    ctx.rets['func_800B282C'] = lambda m: m.rng.choice([1, 1, 0, 0x101])
    ctx.rets['func_800ABDB4'] = lambda m: 0



def spawn_obj(ctx):
    """func_800AC034(kind, P, mode, x, z, yaw)"""
    rng = ctx.rng
    P = ctx.hscratch(0x40)
    _rnd(ctx, P, 0x40)
    for off in (0, 4, 8):
        ctx.w32(P + off, rng.choice([0, 0x7FFF, 0x8000, 0x4000, 0xFFFF8000, rng.randrange(0, 0x100000)]))
    tab = ctx.sym['D_800D2B28']
    for k in range(4):
        _rnd(ctx, tab + 32 * k, 32)
        ctx.w16(tab + 32 * k + 0xE, rng.choice([0, 0x28, 0x29, 0x2A, 0x2B, 0x27, 5, rng.getrandbits(16)]))
        ctx.w16(tab + 32 * k + 0x12, rng.choice([0, 1, 0x7FFF, 0x8000, 100, rng.getrandbits(16)]))
    for i in range(64):
        ctx.w8(ctx.sym['D_800D1300'] + i, rng.choice([0, 2, 4, 6, 8, 0xFE, rng.getrandbits(8)]))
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
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2, 2, 3]))
    ctx.rets['func_80050364'] = lambda m, s=slot: 0 if m.rng.random() < 0.12 else s
    ctx.rets['func_800ABD58'] = lambda m: m.rng.choice([0, 1, 2, 3])
    ctx.rets['Models_GetEntry'] = lambda m, e=ent: e
    ctx.rets['func_8004F924'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['func_800B1B08'] = lambda m: m.rng.choice([0, 2, 4, 6, 8, 0x102, m.rng.getrandbits(8)])
    ctx.rets['func_8002E6AC'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['func_800337C8'] = lambda m, r=rec1: 0 if m.rng.random() < 0.25 else r
    ctx.rets['func_800ABDEC'] = lambda m: m.rng.choice([0, 0, 1, 0x101, 2])
    ctx.rets['func_800338DC'] = lambda m: m.rng.getrandbits(14)
    ctx.rets['@c2dd0_len'] = lambda m: m.rng.choice([0, 0x3BFF, 0x3C00, 0x3C01, 0x10000, 0xFFFFC000])


SETUPS = {
    'func_800A73C8': cam_store,
    'GsGetWorkBase_ovl2': cam_get,
    'func_800A73E8': cam_apply,
    'func_800A751C': cam_pos,
    'func_800A75D8': cam_debug,
    'func_800A7740': cam_setup,
    'func_800A7834': cam_setup,
    'func_800A78C0': cam_step,
    'func_800A7918': cam_follow,
    'func_800A7A94': cam_ray,
    'func_800A7C84': cam_frames,
    'func_800A7D5C': cam_target,
    'func_800A7FC0': cam_state,
    'func_800A82CC': cam_kind,
    'func_800A8330': cam_free,
    'func_800A83B4': cam_move,
    'func_800A860C': cam_push,
    'func_800A877C': cam_fit,
    'func_800A886C': cam_mode_pick,
    'func_800A895C': cam_place,
    'func_800A8A4C': cam_wanted,
    'func_800A9684': cam_offset,
    'func_800A9D98': cam_target_set,
    'func_800A9DA8': cam_cut,
    'func_800A9E60': cam_follow_target,
    'func_800AA250': cam_override,
    'func_800AA2EC': cam_clear,
    'func_800AA308': cam_event,
    'func_800AA348': cam_speed,
    'func_800AA3D0': cam_mark,
    'func_800AA468': cam_floor,
    'func_800AA4FC': cam_floor,
    'func_800AA59C': cam_lift_state,
    'func_800AA86C': cam_lift_up,
    'func_800AA9A8': plat_make,
    'func_800AABA4': plat_all,
    'func_800AAC24': plat_event,
    'func_800AAC88': plat_event,
    'func_800AACEC': plat_event,
    'func_800AAD44': plat_event,
    'func_800AADAC': plat_event,
    'func_800AAE2C': plat_speed,
    'func_800AAEB4': plat_event2,
    'func_800AAFB8': plat_event2,
    'func_800AB088': plat_event2,
    'func_800AB118': save_block,
    'func_800AB150': save_block,
    'func_800AB18C': step_towards,
    'func_800AB1EC': step_towards,
    'func_800AB214': player_rel,
    'func_800AB2C8': rand_row,
    'func_800AB384': rec_table,
    'func_800AB3A4': start_pos_clear,
    'func_800AB3D0': player_place,
    'func_800AB75C': player_state,
    'func_800AB7E0': two_pos,
    'func_800AB814': fwd_args,
    'func_800AB840': row_addr,
    'func_800AB850': base_angle,
    'func_800AB8BC': turn_step,
    'func_800AB8FC': turn_yaw,
    'func_800ABA94': cell_codes,
    'func_800ABBCC': cell_pos,
    'func_800ABC50': turn_state,
    'func_800ABD58': start_variant,
    'func_800ABDB4': detach,
    'func_800ABDEC': hit_scan,
    'func_800ABF60': hit_scan,
    'func_800AC034': spawn_obj,
}
