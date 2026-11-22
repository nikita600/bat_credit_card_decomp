"""difftest setups for src/reimpl/text_80026DAC.c (mocap actor helpers).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _s16(rng):
    return rng.choice([0, 1, 5, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])


def timers(ctx):
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800D28AE'], rng.choice([0, 0, 1, 0x20, rng.getrandbits(8)]))
    for s in ('TimeCounterA', 'TimeCounterB', 'MaxTimeCounterB', 'MaxTimeCounterA'):
        ctx.w16(ctx.sym[s], _s16(rng))


def find_c(ctx):
    rng = ctx.rng
    obj = ctx.hscratch(0x1300)
    table = ctx.scratch(0x100)
    n = rng.choice([0, 1, 2, 5, 20, 0x8000, 0xFFFF]) if rng.random() < 0.1 else rng.randrange(0, 20)
    n = min(n, 30)
    ctx.w16(table + 2, n)
    for i in range(30):
        for j in range(4):
            ctx.w8(table + 8 + 4 * i + j, rng.choice([0x43, 0x43, 0x41, rng.getrandbits(8)]) if j else rng.getrandbits(8))
    ctx.w32(obj + 0x8CC, rng.choice([0, table, table]))
    ctx.args[0] = obj


def release(ctx):
    rng = ctx.rng
    e = ctx.scratch(0x28)
    ctx.w8(e + 6, rng.choice([0xFF, 0, 3, 9]))
    ctx.w8(e + 7, rng.choice([0xFF, 0, 4, 9]))
    for i in range(10):
        ctx.w32(ctx.sym['SkeletonTable'] + 4 * i, rng.getrandbits(32))
        ctx.w32(ctx.sym['WeiTable'] + 4 * i, rng.getrandbits(32))
    ctx.args[0] = e


def _register(ctx, table):
    rng = ctx.rng
    e = ctx.scratch(0x28)
    for i in range(10):
        ctx.w32(ctx.sym[table] + 4 * i, rng.choice([0, 0, 0, rng.getrandbits(32)]))
    ctx.rets['ParseDecimal'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['GetModelEntry'] = lambda m: m.rng.choice([0, e, e])
    ctx.args[0] = rng.getrandbits(32) | 1
    ctx.args[1] = ctx.scratch(0x10)


def register_wei(ctx):
    _register(ctx, 'WeiTable')


def register_skel(ctx):
    _register(ctx, 'SkeletonTable')


def register_n(ctx):
    ctx.rets['ParseDecimal'] = lambda m: m.rng.choice([0, 1, 7, 0x3F, 0x10003])
    ctx.args[0] = ctx.scratch(0x10)
    ctx.args[1] = ctx.scratch(0x10)


def actor_reset(ctx):
    ctx.args[0] = ctx.hscratch(0x1300)
    ctx.w16(ctx.args[0], ctx.rng.getrandbits(16))


def clear_recs(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 3, 10, 40, rng.getrandbits(16) % 60])
    ctx.args[1] = rng.choice([0, 1, 2, 9, rng.randrange(0, 20)])


def split_pos(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    for off in (0x10E8, 0x10F0):
        ctx.w32(a + off, rng.choice([0, 0xFF, 0x100, 0x1FF, 0xFFFFFF01, 0xFFFFFF00, 0xFFFFFE00, rng.getrandbits(32)]))
    ctx.args[0] = a
    ctx.args[1] = ctx.scratch(8)


def asset_get(ctx):
    rng = ctx.rng
    p = ctx.scratch(8)
    idx = rng.randrange(0, 16)
    ctx.w16(p + 2, idx)
    rec = ctx.scratch(8)
    ctx.w16(rec + 4, rng.getrandbits(16))
    ctx.w32(ctx.sym['NChunkTable'] + 8 * idx, rng.choice([0, rec, rec]))
    ctx.args[0] = p


def scale_chain(ctx):
    ctx.args[0] = ctx.rng.choice([0, 1, -1, 100, 12345, -12345, 0x7FFFFFFF, 0x80000000, 0x10000,
                                  ctx.rng.getrandbits(32), ctx.rng.getrandbits(16)])


def start_move(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    t = ctx.scratch(0x10)
    ctx.w16(t, rng.getrandbits(16))
    ctx.w16(a, rng.choice([0, 0x20, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(a + 0x8CC, rng.choice([0, t, t]))
    ctx.w16(a + 0x11C4, rng.getrandbits(16))
    ctx.w32(a + 0x10D4, rng.getrandbits(32))
    ctx.args[0] = a


def follow(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    ctx.w16(ctx.sym['FollowGlobalMotion'], rng.choice([0, 1, 1, 2]))
    ctx.w32(ctx.sym['LastGlobalPosX'], rng.getrandbits(32))
    ctx.w32(ctx.sym['LastGlobalPosY'], rng.getrandbits(32))
    for off in (0xC, 0x10, 0x10E8, 0x10F0):
        ctx.w32(a + off, rng.getrandbits(32))
    ctx.args[0] = a


def actor_set(ctx):
    ctx.args[0] = ctx.hscratch(0x1300)
    ctx.w16(ctx.args[0], ctx.rng.getrandbits(16))


def _s16v(v):
    return ((v & 0xFFFF) ^ 0x8000) - 0x8000


def _tdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


def view_setup(ctx):
    rng = ctx.rng
    sel = rng.randrange(0, 16)
    ctx.args[0] = sel
    for sym in ('RenderCameraPosition', 'RenderCameraPositionZ'):
        ctx.w32(ctx.sym[sym], rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    for i in range(16):
        ctx.w32(ctx.sym['OverlayLoadArea'] + 4 * i, rng.getrandbits(32))
    ctx.rets['SetSp'] = lambda m: m.rng.getrandbits(32)


def angle_table(ctx):
    rng = ctx.rng
    base = ctx.sym['AngleScaleTable']
    n = rng.randrange(0, 5)
    off = 0
    for _ in range(n):
        ctx.w16(base + off, rng.randrange(1, 0x1000))
        ctx.w16(base + off + 2, rng.choice([0, 5, 0x7FFF, 0x8000, rng.getrandbits(16)]))
        off += 4
    last = rng.choice([0, 0, 0xFF00, 0xF000, 0x8000, rng.getrandbits(16) | 0x8000])
    ctx.w16(base + off, last)
    ctx.w16(base + off + 2, rng.getrandbits(16))
    idx = ((_s16v(-last & 0xFFFF) >> 1) + 0x400) & 0xFFF
    ctx.w16(ctx.sym['SineTable'] + 2 * idx, rng.choice([1, 0x1000, 0x4000, 0xF000, rng.randrange(1, 0x10000)]))
    for sym in ('FogNear', 'FogFar', 'DefaultRayLengthScale'):
        ctx.w16(ctx.sym[sym], rng.getrandbits(16))
    for i in range(9 * 0x28 // 4):
        ctx.w32(ctx.sym['MocapSlotRecords'] + 4 * i, rng.getrandbits(32))


def actors_select(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0xFE, 0xFE, rng.getrandbits(16), rng.getrandbits(16) & 0xFF])
    for i in range(6):
        ctx.w16(ctx.sym['ActorTable'] + i * 0x11CC, rng.choice([0, 4, 5, rng.getrandbits(16)]))


def _anim_model(rng, a):
    """Choose a record and actor values for SetActorAnimationMovement without a division by zero. Returns the record."""
    rec = a['rec']
    for _ in range(200):
        c = rng.choice([0, 10, 100, 1000, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])
        a4 = rng.choice([ONE, 0x800, 0, 0xFFFF, rng.getrandbits(16)])
        spd = rng.choice([ONE, 0x800, 0x2000, 0xFFFF, rng.getrandbits(16)])
        r8 = rng.getrandbits(16)
        d = _s16v(_tdiv(_s16v(c), 20))
        step = _s16v(_tdiv(d * a4, 4096))
        ln = _tdiv(step * spd, 4096)
        if a['flag2000']:
            if _s16v(ln) == 0:
                continue
            q = _s16v(_tdiv(((r8 + 1) << 8), _s16v(ln)))
            if q + 1 == 0:
                continue
        return c, a4, spd, r8
    return 100, ONE, ONE, 3


ONE = 4096


def anim_speed(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    rec = ctx.scratch(0x20)
    idx = rng.randrange(0, 16)
    flags = rng.getrandbits(16) & ~0x2800 | rng.choice([0, 0x2000, 0x800, 0x2800])
    c, a4, spd, r8 = _anim_model(rng, dict(rec=rec, flag2000=bool(flags & 0x2000)))
    ctx.w16(rec + 0xC, c)
    ctx.w16(rec + 8, r8)
    ctx.w16(rec, rng.getrandbits(16))
    ctx.w16(rec + 2, rng.getrandbits(16))
    ctx.w16(a, flags)
    ctx.w16(a + 2, rng.choice([1, 2, rng.getrandbits(16)]))
    ctx.w16(a + 4, a4)
    ctx.w32(ctx.sym['NChunkTable'] + 8 * idx, rec)
    ctx.args[0] = a
    ctx.args[1] = idx | rng.choice([0, 0, 0x10000])
    ctx.args[2] = spd | rng.choice([0, 0, 0x10000])
    ctx.rets['ScaleSpeedValue'] = lambda m: m.rng.getrandbits(32)


def anim_switch(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    t = ctx.scratch(0x10)
    idx = rng.randrange(0, 16)
    ctx.w16(t, rng.choice([0, 1, 5, 0x100, rng.getrandbits(16)]))
    ctx.w32(a + 0x8CC, t)
    ctx.w32(a + 0x10D4, rng.choice([0, 0x100, 0x500, 0xFFFF, rng.getrandbits(32)]))
    ctx.w16(a, rng.getrandbits(16))
    ctx.w8(a + 0x11BF, rng.choice([0xFF, 0xFF, 0, 1, 3]))
    ctx.w16(a + 0x11C2, rng.choice([0, 1, 0x400, 0x7FFF, 0x8000, 0xFFFF]))
    for off in (0x11C0, 0x10D0, 0x10D2, 0x10D4, 0xC, 0x10, 0x10E8, 0x10EC, 0x10F0, 0x11C8, 0x11B8, 0x11BC):
        ctx.w32(a + off, rng.getrandbits(32))
    rec = ctx.scratch(0x20)
    ctx.w32(ctx.sym['NChunkTable'] + 8 * idx, rec)
    ctx.args[0] = a
    ctx.args[1] = rng.choice([idx, idx, 0xFFFF, 0x1FFFF, idx | 0x10000])
    ctx.args[2] = rng.getrandbits(32)
    ctx.rets['NChunkExists'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000, 0x10001])
    ctx.rets['SetActorAnimationMovement'] = lambda m: m.rng.getrandbits(32)


def anim_start(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    ident = rng.getrandbits(32)
    ctx.w16(a + 2, rng.choice([ident & 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(a + 0x14, rng.getrandbits(32))
    ctx.w16(a + 8, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = ident
    if len(ctx.args) > 2:
        ctx.args[2] = rng.getrandbits(32)
    ctx.rets['SwitchActorAnimation'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['SetActorAnimationMovement'] = lambda m: m.rng.getrandbits(32)


def actors_clear(ctx):
    pass



def _dirty_actors(ctx, flag_choices):
    rng = ctx.rng
    base = ctx.sym['ActorTable']
    for i in range(6):
        a = base + i * 0x11CC
        for off in range(0, 0x20, 4):
            ctx.w32(a + off, rng.getrandbits(32))
        for off in range(0x8CC, 0x8D0, 4):
            ctx.w32(a + off, rng.getrandbits(32))
        for off in range(0x10D0, 0x11CC, 4):
            ctx.w32(a + off, rng.getrandbits(32))
        ctx.w16(a, rng.choice(flag_choices) if rng.random() < 0.7 else rng.getrandbits(16))


def actors_all_reset(ctx):
    rng = ctx.rng
    _dirty_actors(ctx, [0, 1, 4, 0xFFFF])
    for i in range(0x164):
        ctx.w32(ctx.sym['NChunkTable'] + 8 * i, rng.getrandbits(32))
        ctx.w32(ctx.sym['NChunkTable'] + 8 * i + 4, rng.getrandbits(32))
    for i in range(10):
        ctx.w32(ctx.sym['WeiTable'] + 4 * i, rng.getrandbits(32))
        ctx.w32(ctx.sym['SkeletonTable'] + 4 * i, rng.getrandbits(32))


def actor_release(ctx):
    _dirty_actors(ctx, [0, 1, 2, 3, 0x8001])



def _list(ctx, ids, end=True):
    """A list of (id, speed) pairs ended by 0xFFFF; returns its address."""
    rng = ctx.rng
    p = ctx.scratch(4 * (len(ids) + 2))
    for i, v in enumerate(ids):
        ctx.w16(p + 4 * i, v)
        ctx.w16(p + 4 * i + 2, rng.getrandbits(16))
    if end:
        ctx.w16(p + 4 * len(ids), 0xFFFF)
        ctx.w16(p + 4 * len(ids) + 2, rng.getrandbits(16))
    return p


def anim_list(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    n = rng.randrange(0, 5)
    ids = [rng.choice([1, 2, 3, 4, 5]) for _ in range(n)]
    new = _list(ctx, ids)
    cur_ids = ids[:] if rng.random() < 0.7 else [rng.choice([1, 2, 3, 4, 5]) for _ in range(rng.randrange(0, 5))]
    if rng.random() < 0.3 and cur_ids:
        cur_ids[rng.randrange(len(cur_ids))] = 9
    cur = _list(ctx, cur_ids)
    ctx.w32(a + 0x14, cur)
    ctx.w16(a + 8, rng.choice([0, 1, 2, 3, 4, 7]))
    ctx.w16(a + 2, rng.choice([ids[0] if ids else 1, 1, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(a, rng.choice([0, 0x200, 0x300, 0x100, rng.getrandbits(16)]))
    ctx.args[0] = a
    ctx.args[1] = rng.choice([new, new, new, 0])
    ctx.rets['SwitchActorAnimation'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001, m.rng.getrandbits(32)])


def anim_step(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    rec = ctx.scratch(0x20)
    total = rng.choice([0, 1, 5, 0x10, 0x40, 0x100])
    ctx.w16(rec, total)
    ctx.w16(rec + 4, rng.choice([100, 200, 0x400, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    cur_ids = [rng.choice([1, 2, 3]) for _ in range(rng.randrange(0, 4))]
    lst = _list(ctx, cur_ids)
    flags = rng.getrandbits(16) & ~0x0A3E
    for bit in (0x20, 0x20, 0x100, 0x2, 0x10, 0x2000, 0x40, 0x800, 0x8, 0x4, 0x10):
        if rng.random() < 0.5:
            flags |= bit
    ctx.w16(a, flags)
    ctx.w16(a + 2, rng.choice([1, 1, 2, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(a + 4, rng.choice([ONE, ONE, 0x800, rng.getrandbits(16)]))
    ctx.w16(a + 6, rng.choice([ONE, ONE, 0x800, rng.getrandbits(16)]))
    ctx.w32(a + 0x8CC, rng.choice([rec, rec, rec, 0]))
    ctx.w32(a + 0x14, rng.choice([lst, lst, 0]))
    ctx.w16(a + 8, rng.choice([0, 1, 2, 3, 4, 5]))
    ctx.w16(a + 0x11C4, rng.choice([0, 1, 2, 5, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(a + 0x11C0, rng.choice([0, 0, 1, 300, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(a + 0x10D4, rng.choice([0, 0x100, 0x1000, total << 8, (total << 8) - 1, rng.getrandbits(20)]))
    for off in (0x10D0, 0x10D2):
        ctx.w16(a + off, rng.choice([0xFFFE, 0xFFFF, 0, 1]))
    for off in (0x10D8, 0x10DC, 0x10E0, 0x10E8, 0x10EC, 0x10F0, 0x11C8):
        ctx.w32(a + off, rng.getrandbits(32))
    scene = ctx.scratch(0x60)
    buf = ctx.scratch(0x20)
    ctx.w32(scene + 0x38, buf)
    ctx.w16(buf + 0x12, rng.getrandbits(16))
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.args[0] = a
    ctx.rets['SwitchActorAnimation'] = lambda m: m.rng.choice([0, 1, 0x10000, m.rng.getrandbits(32)])
    ctx.rets['FindCEntryInMocapTable'] = lambda m: m.rng.getrandbits(32)


def anim_events(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    ev = [0x90 | rng.randrange(16), 0xB0 | rng.randrange(16), 0x41, 0x42, 0x1D, 0x15, 0x1E, 0xFC, 0xFD, 0xFE,
          rng.getrandbits(8), 0x00]
    cmds = 0
    for i in range(3):
        cmds |= rng.choice(ev) << (8 * i)
    ctx.args[0] = a
    ctx.args[1] = cmds
    ctx.w16(a, rng.getrandbits(16))
    ctx.w16(a + 2, rng.choice([0xE5, 0xE5, rng.getrandbits(16)]))
    ctx.w16(a + 0x11B8, rng.getrandbits(16))
    ctx.w16(a + 0x11C4, rng.getrandbits(16))
    ctx.w32(a + 0x11BC, rng.getrandbits(32))
    ctx.w8(ctx.sym['MocapComboState'], rng.getrandbits(8))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)


def anim_keys(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    rec = ctx.scratch(0x60)
    nkeys = rng.randrange(1, 8)
    times = sorted(rng.randrange(0, 0xFE) for _ in range(nkeys))
    times[-1] = 0xFF
    ctx.w16(rec, rng.choice([0, 5, 9]))
    ctx.w16(rec + 2, rng.choice([5, 9, 9, 0]) if rng.random() < 0.2 else rng.randrange(10, 20))
    for i, t in enumerate(times):
        ctx.w8(rec + 8 + 4 * i, t)
        for j in range(1, 4):
            ctx.w8(rec + 8 + 4 * i + j, rng.getrandbits(8))
    ctx.w32(a + 0x8CC, rec)
    ctx.w32(a + 0x10D4, rng.choice([0, 0x100, 0x7FF, rng.randrange(0, 0xFD) << 8 | rng.getrandbits(8)]))
    ctx.w16(a + 0x11C0, rng.choice([0, 0, 0, 1, 0x7FFF, 0x8000, 0xFFFF]))
    outs = ctx.scratch(0x20)
    for i in range(4):
        ctx.w16(outs + 2 * i, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = outs
    ctx.args[2] = outs + 2
    ctx.args[3] = outs + 4
    ctx.args[4] = outs + 6


def anim_pose(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    rec = ctx.scratch(0x20)
    total = rng.choice([0x10, 0x40, 0x100])
    ctx.w16(rec, total)
    ctx.w32(a + 0x8CC, rec)
    ctx.w32(a + 0x18, rng.getrandbits(32))
    ctx.w32(a + 0x10D4, rng.choice([0, 0x100, total << 8, rng.randrange(0, total + 20) << 8 | rng.getrandbits(8)]))
    ctx.w16(a + 0x11C0, rng.choice([0, 0, 0, 1, 0x40, 0x7F, 0xC0, 0xFF, 0x100, 0x300, 0x7FFF, 0xFFFF, 0x8000]))
    ctx.w16(a + 0x11C2, rng.choice([0, 0x400, 0x2000, 0x7FFF, 0xF000, 0xFC00, rng.randrange(0, 0x3000)]))
    ctx.w16(a + 0x11BA, rng.getrandbits(16))
    ctx.w16(a + 0x10D0, rng.choice([0xFFFE, 0xFFFF, 0, 1, 2, rng.getrandbits(16)]))
    ctx.w16(a + 0x10D2, rng.choice([0xFFFE, 0xFFFF, 0, 1, 2, rng.getrandbits(16)]))
    ctx.w8(a + 0x11BF, rng.getrandbits(8))
    ctx.args[0] = a
    ctx.args[1] = ctx.scratch(0x20)
    ctx.rets['ExecuteActorEventBytes'] = lambda m: 0

SETUPS = {
    'ResetAndActivateActor': actor_set,
    'ResetActorSet': lambda ctx: None,
    'KeepMaxTimeCounters': timers,
    'FindCEntryInMocapTable': find_c,
    'ReleaseModelSelectorSlots': release,
    'WEIChunkHandler': register_wei,
    'SkeletonChunkHandler': register_skel,
    'NChunkHandler': register_n,
    'ResetActor': actor_reset,
    'ClearActorRecords': clear_recs,
    'SplitActorPositionAccumulators': split_pos,
    'GetNChunkValue': asset_get,
    'ScaleSpeedValue': scale_chain,
    'StartActorMovement': start_move,
    'AddGlobalPositionDelta': follow,
    'SetupMapView': view_setup,
    'StartActorAnimationList': anim_list,
    'StepActorAnimation': anim_step,
    'ExecuteActorEventBytes': anim_events,
    'FindAnimationKeySegment': anim_keys,
    'BuildActorPose': anim_pose,
    'ResetAllActors': actors_all_reset,
    'ReleaseFirstActiveActor': actor_release,
    'SetupViewAngleTable': angle_table,
    'SelectActors': actors_select,
    'ResetActorsAndRecords': actors_clear,
    'SetActorAnimationMovement': anim_speed,
    'SwitchActorAnimation': anim_switch,
    'StartActorAnimation': anim_start,
    'StartActorAnimationAtSpeed': anim_start,
}

# the four output halfwords of FindAnimationKeySegment lie on the caller's stack: no content to compare before the call
STACK_ARGS = {'FindAnimationKeySegment': {1: 0, 2: 0, 3: 0, 4: 0}}
