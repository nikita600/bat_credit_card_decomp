"""difftest setups for the second part of src/reimpl/text_80031BF0.c (slot queue walkers, cell loading).

Merged into SETUPS / STACK_ARGS by difftest_setups_world.py."""


def _world(ctx):
    from difftest_setups import _map_world
    return _map_world(ctx)


def _queue(ctx, n, classes=(0x1400, 0x1600, 0x1500, 0x1800), states=(0, 3, 1, 5)):
    """A slot queue MapUpdateQueue holding n linked slots with random class/state; returns (queue, slots)."""
    rng = ctx.rng
    q = ctx.hscratch(0x20)
    slots = [ctx.hscratch(0x40) for _ in range(n)]
    for i, sl in enumerate(slots):
        req = ctx.hscratch(0x40)
        ctx.w32(sl, slots[i + 1] if i + 1 < n else 0)
        ctx.w16(sl + 0x32, rng.choice(states))
        ctx.w16(sl + 0x36, rng.choice(classes) | rng.getrandbits(8))
        ctx.w32(sl + 0x38, req)
        for off in range(0, 0x40, 4):
            ctx.w32(req + off, rng.choice([0, 1, 2, 5, 0xF, 0xFF, rng.getrandbits(8), rng.getrandbits(32)]))
    ctx.w32(q, slots[0] if slots else 0)
    ctx.w32(q + 4, rng.getrandbits(32))
    ctx.w32(q + 8, rng.getrandbits(32))
    ctx.w32(q + 0xC, rng.choice([0, 1, 3, 4, 5, 9]))
    ctx.w32(ctx.sym['MapUpdateQueue'], q)
    return q, slots


def variant_type(ctx):
    """GetAreaSpawnKind(type) / SetSceneSpawnKind(type): area variant 0..3."""
    rng = ctx.rng
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))
    ctx.args[0] = rng.choice([0, 0x1A, 0x10, 0x11, 1, 0x1D, rng.getrandbits(16)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)
    ctx.rets['GetAreaSpawnKind'] = lambda m: m.rng.choice([0, 0x10, 0x11, 0x1D, 0x1A, m.rng.getrandbits(16)])


def set_area(ctx):
    """ChangeSpawnKindWithFade(type)."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 0x1A, rng.getrandbits(32)])
    ctx.rets['GetScreenFxState'] = lambda m: m.rng.choice([2, 2, 0, 1, 3, 0x10002])


def msg_store(ctx):
    """HandleSetTableByteMessage(msg, slot): slot request with the object pointer at 0x10."""
    rng = ctx.rng
    msg, obj, req, slot = ctx.scratch(8), ctx.scratch(0x700), ctx.scratch(0x40), ctx.scratch(0x40)
    for i in range(8):
        ctx.w8(msg + i, rng.choice([rng.randrange(0, 12), rng.getrandbits(8)]))
    ctx.w32(slot + 0x38, req)
    ctx.w32(req + 0x10, rng.choice([0, obj, obj]))
    ctx.args[0], ctx.args[1] = msg, slot


def msg_load(ctx):
    """HandleRequestMapSlotMessage(msg)."""
    rng = ctx.rng
    msg, slot, req = ctx.scratch(8), ctx.scratch(0x40), ctx.scratch(0x40)
    for i in range(4):
        ctx.w8(msg + i, rng.getrandbits(8))
    ctx.w32(slot + 0x38, req)
    _queue(ctx, rng.randrange(0, 3))
    ctx.rets['StartMapLoad'] = lambda m: 0 if m.rng.random() < 0.3 else slot
    ctx.args[0] = msg


def queue_plain(ctx):
    """CountQueuedLoadSlots(): queue of 0..7 slots."""
    _queue(ctx, ctx.rng.randrange(0, 8))


def around_player(ctx):
    """DrawLoaderDebugInfo(level) / DrawCellWordDebug(level): player position and cell index (negative: low RAM)."""
    rng = ctx.rng
    lv = ctx.scratch(0x60)
    pick = lambda: (rng.choice([0, 1, 4, 5, 0x3B, 0x3C, 0x3F, rng.getrandbits(6)]) << 9) | rng.getrandbits(9) | (rng.getrandbits(8) << 15)
    ctx.w32(lv, pick())
    ctx.w32(lv + 8, pick())
    ctx.w16(lv + 0x28, (-rng.randrange(0x200, 0x600)) & 0xFFFF)
    ctx.w32(ctx.sym['GameStateFlags'], rng.choice([0, 0x400, 0xFFFFFFFF, rng.getrandbits(32)]))
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, rng.choice([0, 1 << 20, rng.getrandbits(32)]))
    ctx.rets['CountQueuedLoadSlots'] = lambda m: m.rng.choice([0, 1, 3, 4, 5, 9])
    ctx.args[0] = lv


def scene_ptr(ctx):
    """DrawLevelDebugInfo(): scene kind and scene object."""
    rng = ctx.rng
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x10, 0x11, 0x12, 0xF, rng.getrandbits(8)]))
    scene = ctx.scratch(0x40)
    ctx.w32(scene + 0x38, ctx.scratch(0x60))
    ctx.w32(ctx.sym['CurrentScene'], rng.choice([0, scene, scene]))


def slot_find(ctx):
    """FindQueuedSlotForUnit(key, class, &out): queue of slots with key bytes in the request."""
    rng = ctx.rng
    _queue(ctx, rng.randrange(0, 6))
    ctx.args[0] = rng.choice([0, 1, 2, 5, 0xF, 0xFF, -1, rng.getrandbits(32)]) & 0xFFFFFFFF
    ctx.args[1] = rng.choice([0x1400, 0x1600, 0x1500, 0x1400, 0x1600, rng.getrandbits(16)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    ctx.args[2] = ctx.scratch(16)


def slot_cancel(ctx):
    """UnloadUnusedSlots(keep): NULL-terminated array of some of the queued slots."""
    rng = ctx.rng
    q, slots = _queue(ctx, rng.randrange(0, 6), states=(0, 3, 0, 3, 1, 5))
    keep = ctx.scratch(0x30)
    mine = [s for s in slots if rng.random() < 0.4]
    for i, s in enumerate(mine):
        ctx.w32(keep + 4 * i, s)
    ctx.w32(keep + 4 * len(mine), 0)
    ctx.args[0] = keep
    ctx.rets['ReleaseMapObject'] = lambda m: 0


def cell_load(ctx):
    """StartLoadingAroundCell(cell, queue): the map world around a cell with negative index."""
    rng = ctx.rng
    ctxs, slot, req = _world(ctx)
    ctx.args[0] = (-rng.randrange(0x100, 0x300)) & 0xFFFFFFFF
    ctx.args[1] = rng.getrandbits(32)
    ctx.rets['StartCellLoad'] = lambda m: m.rng.choice([0, 0, slot])


def pos_lookup(ctx):
    """GetMapObjectAtPos / GetObjectRecordAtPos (x, z) and GetObjectTableByteForMessage (msg, x, z)."""
    rng = ctx.rng
    _world(ctx)
    n = len(ctx.args)
    # negative positions: the cell index stays below 0x80010000 (unused low RAM), filled here with cells
    x = (rng.randrange(0, 0x8000) | (rng.randrange(1, 9) << 15)) - 0x40000
    z = (rng.randrange(0, 0x8000) | (rng.randrange(1, 9) << 15)) - 0x40000
    x, z = x & 0xFFFFFFFF, z & 0xFFFFFFFF
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, (rng.getrandbits(28) << 4) | rng.choice([0, 1, 2, 7, 0xE, 0xF, 0xF, rng.getrandbits(4)]))
    ctx.args[n - 2], ctx.args[n - 1] = x, z
    objs = ctx.sym['WorldObjects']
    ctx.rets['GetMapObjectAtPos'] = lambda m: m.rng.choice([0, objs, objs + 0x6A8 * 3])
    if n == 3:
        msg = ctx.scratch(8)
        for i in range(4):
            ctx.w8(msg + i, rng.choice([0x15, 0x35, 0xB5, rng.getrandbits(8)]))
        ctx.args[0] = 0 if rng.random() < 0.1 else msg
        for o in range(8):
            for k in range(8):
                ctx.w8(objs + 0x6A8 * o + 0x680 + k, rng.getrandbits(8))
    if n == 2:
        for o in range(8):
            ctx.w16(objs + 0x6A8 * o + 0x218, rng.choice([0, 1, 4, 0x20, rng.getrandbits(16)]))


def _msg(ctx, flags2=None):
    rng = ctx.rng
    msg = ctx.scratch(8)
    for i in range(8):
        ctx.w8(msg + i, rng.getrandbits(8))
    ctx.w8(msg + 2, flags2 if flags2 is not None else rng.choice([0, 1, 4, 8, 9, 5, rng.getrandbits(8)]))
    return msg


KINDS = [0xE, 0x8E, 0x4E, 0xCE, 0xF, 0x8F, 0x4F, 0xCF, 0xD, 0x8D, 0x4D, 0xCD, 0x85, 0x87, 5, 7, 0xC5, 0xC7, 0x45, 0x47,
         0x84, 0x88, 4, 8, 0xC4, 0xC8, 0x44, 0x48, 0xA, 0x10, 0x11, 0x86, 0xEA, 0xF0, 6, 9, 3, 0xF1, 0xFF, 0]


def msg_height(ctx):
    """GetMessageVerticalOffset(msg, x, z): the kind comes from GetObjectTableByteForMessage."""
    rng = ctx.rng
    ctx.args[0] = 0 if rng.random() < 0.05 else _msg(ctx)
    ctx.args[1] = rng.choice([0, 0x100, 0x101, 0x1FF, 0x200, rng.getrandbits(32), rng.getrandbits(9)])
    ctx.args[2] = rng.choice([0, 0x100, 0x101, 0x1FF, 0x200, rng.getrandbits(32), rng.getrandbits(9)])
    ctx.w8(ctx.sym['D_800D28B8'], rng.getrandbits(8))
    ctx.rets['GetObjectTableByteForMessage'] = lambda m: m.rng.choice(KINDS) | (m.rng.getrandbits(24) << 8 if m.rng.random() < 0.3 else 0)
    ctx.rets['GetBlockFloorHeight'] = lambda m: m.rng.getrandbits(32)


def msg_height2(ctx):
    """GetMessageTargetHeight(msg, x, z)."""
    rng = ctx.rng
    msg_height(ctx)
    if len(ctx.args) == 3 and rng.random() < 0.7:
        ctx.args[0] = _msg(ctx, rng.choice([1, 3, 0, 9]))
    slot, req, inner = ctx.scratch(0x40), ctx.scratch(0x40), ctx.scratch(0x40)
    ctx.w32(slot + 0x38, req)
    ctx.w32(req + 0x38, inner)
    ctx.w16(inner + 0x1E, rng.getrandbits(16))
    ctx.w16(slot + 0x36, rng.choice([0x1A00, 0x1A00, 0x1400, 0x1B00]) | rng.getrandbits(8))
    obj = ctx.sym['WorldObjects']
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.choice([0, 5, 0x100, -7 & 0xFFFFFFFF, m.rng.getrandbits(32)])
    ctx.rets['GetMapObjectAtPos'] = lambda m: m.rng.choice([0, obj, obj + 0x6A8])
    ctx.rets['FindObjectInBox'] = lambda m: m.rng.choice([0, slot, slot])


def msg_offset(ctx):
    """GetMessageOffset(msg)."""
    rng = ctx.rng
    ctx.args[0] = 0 if rng.random() < 0.1 else _msg(ctx, rng.choice([0, 8, 1, 9]))
    ctx.w8(ctx.args[0] + 5 if ctx.args[0] else 0x80078000, rng.choice([0, 0, 1, 0xFF, rng.getrandbits(8)]))
    ctx.rets['GetBlockCeilingHeight'] = lambda m: m.rng.getrandbits(32)


SLOPES = [1, 0x41, 0x81, 0xC1, 2, 3, 0x22, 0x23, 0x42, 0x43, 0x62, 0x63, 0xC2, 0xC3, 0xE2, 0xE3, 0x82, 0x83, 0xA2, 0xA3,
          0, 4, 0x21, 0x61, 0xA1, 0xFF, 0xE1]


def slope(ctx):
    """GetCellSlopeByZ(rec, x, z): kinds from GetObjectTableByteForMessage; positions with all kinds of low bits."""
    rng = ctx.rng
    rec = ctx.scratch(8)
    ctx.args[0] = rng.choice([0, rec])
    for k in (1, 2):
        ctx.args[k] = rng.choice([0, 0x1FF, 0x200, 0x100, rng.getrandbits(32), rng.getrandbits(9), rng.getrandbits(9) | (rng.getrandbits(8) << 9)])
    ctx.rets['GetObjectTableByteForMessage'] = lambda m: m.rng.choice(SLOPES) | (m.rng.getrandbits(24) << 8 if m.rng.random() < 0.3 else 0)
    ctx.rets['GetObjectRecordAtPos'] = lambda m: rec


ALLKINDS = [0x0A, 0x2A, 0x4A, 0x6A, 0x8A, 0xAA, 0xCA, 0xEA, 0x10, 0x11, 0x50, 0x51, 0x90, 0x91, 0xD0, 0xD1, 0x30, 0x70, 0xB0,
            0x86, 0x8C, 0x00, 0x20, 0x40, 0x60, 0x80, 0xA0, 0xC0, 0xE0, 0x5A, 0x12]


def _kind(m):
    r = m.rng.random()
    return m.rng.choice(ALLKINDS) if r < 0.8 else m.rng.getrandbits(32)


def slope_step(ctx):
    """GetSlopeStepVector(rec, pos, out)."""
    rng = ctx.rng
    pos, out = ctx.scratch(16), ctx.scratch(8)
    ctx.w32(pos, rng.getrandbits(32))
    ctx.w32(pos + 8, rng.getrandbits(32))
    for i in range(4):
        ctx.w8(out + i, rng.getrandbits(8))
    ctx.args[0], ctx.args[1], ctx.args[2] = rng.choice([0, ctx.scratch(8)]), pos, out
    ctx.rets['GetObjectTableByteForMessage'] = _kind


def edge_hit(ctx):
    """CheckEdgeModelRecords(obj, range): a fake map object with model records, vertices and heights."""
    rng = ctx.rng
    obj, o = ctx.scratch(16), ctx.hscratch(0x6A8)
    ctx.w32(obj, rng.getrandbits(32))
    ctx.w32(obj + 8, rng.getrandbits(32))
    tab = ctx.hscratch(0x1000)
    for off in range(0, 0x1000, 4):
        ctx.w32(tab + off, (rng.randrange(0, 6) << 4) | rng.getrandbits(4) | (rng.getrandbits(15) << 17))
    models = ctx.hscratch(0x300)
    for i in range(0x300 // 12):
        r = models + 12 * i
        ctx.w16(r, rng.randrange(0, 16))
        ctx.w16(r + 4, rng.randrange(0, 16))
        ctx.w16(r + 8, rng.getrandbits(16))
        ctx.w8(r + 0xA, 0x80 if rng.random() < 0.35 else rng.randrange(0, 0x80))
        ctx.w8(r + 0xB, rng.choice([0x38, 0x3A, 0x38, 0x3A, rng.getrandbits(8)]))
    verts, heights = ctx.hscratch(0x100), ctx.hscratch(0x100)
    for i in range(0x40):
        ctx.w16(verts + 2 * i, rng.choice([rng.getrandbits(16), rng.randrange(0, 0x400)]))
        ctx.w16(heights + 2 * i, rng.getrandbits(16))
    ctx.w32(o + 0x230, tab)
    ctx.w32(o + 0x234, models)
    ctx.w32(o + 0x23C, verts)
    ctx.w32(o + 0x240, heights)
    ctx.args[0] = obj
    ctx.args[1] = rng.choice([0, 1, 100, 0x100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16), rng.getrandbits(32)])
    ctx.rets['GetMapObjectAtPos'] = lambda m: 0 if m.rng.random() < 0.1 else o
    ctx.rets['ApproxDistance3D'] = lambda m: m.rng.choice([0, 50, 100, 0xFF, 0x100, 0x7FFF, -5 & 0xFFFFFFFF, m.rng.getrandbits(32)])


def on_slope(ctx):
    """IsOnSlopeCellKindA / IsOnSlopeCellKindB / IsOnSlopeCellKind(obj, flag)."""
    rng = ctx.rng
    obj = ctx.scratch(0x40)
    ctx.w32(obj, rng.getrandbits(32))
    ctx.w32(obj + 4, rng.choice([0, 5, 0x100, -1 & 0xFFFFFFFF, 0x7FFFFFFF, rng.getrandbits(32)]))
    ctx.w32(obj + 8, rng.getrandbits(32))
    ctx.w32(obj + 0x30, rng.choice([0, ctx.scratch(8), ctx.scratch(8)]))
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 2, 0x10001, rng.getrandbits(32)])
    ctx.args[0] = obj
    ctx.rets['GetObjectTableByteForMessage'] = _kind
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.choice([0, 3, 0x100, 0x7FFFFFFF, 0xFFFFFFFF, m.rng.getrandbits(32)])


def play_at(ctx, with_obj=False):
    """PlayEffectAtPosition(pos, a) / PlayObjectRecordSound(pos, obj)."""
    rng = ctx.rng
    pos = ctx.scratch(16)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.getrandbits(32))
    ctx.args[0] = pos
    if len(ctx.args) > 1:
        if with_obj:
            obj, rec = ctx.scratch(0x40), ctx.scratch(8)
            ctx.w8(rec, rng.getrandbits(8))
            ctx.w32(obj + 0x38, rng.choice([0, rec, rec]))
            ctx.args[1] = obj
        else:
            ctx.args[1] = rng.choice([0, 0x52, 0x10052, rng.getrandbits(32)])
    ctx.rets['CreateEffectEmitter'] = lambda m: m.rng.getrandbits(32)


def _fsm(ctx):
    rng = ctx.rng
    f, obj, par = ctx.scratch(0x40), ctx.scratch(0x60), ctx.scratch(0x20)
    ctx.w32(f + 8, rng.getrandbits(32))
    for i in range(9):
        ctx.w16(f + 0xC + 4 * i, rng.choice([0x19, 0x23, 0xD, 0x1, 0x5, rng.getrandbits(16), rng.randrange(0, 0x400)]))
    ctx.w16(f + 0x30, rng.randrange(2, 10))    # the stack holds 9 entries, a deeper one would alias the depth field
    ctx.w16(f + 0x32, rng.choice([0xD, 0xD, 0xF, 0x10, 0x13, 0x14, 0x19, 0x23, 0, 5, rng.getrandbits(16)]))
    ctx.w32(f + 0x38, obj)
    ctx.w32(obj + 0x34, par)
    ctx.w32(obj + 0x4C, rng.choice([0, 0, 7]))
    ctx.w16(obj + 0x50, rng.getrandbits(16))
    for off in range(0, 0x20):
        ctx.w8(par + off, rng.getrandbits(8))
    ctx.w8(par + 9, rng.getrandbits(8))
    for off in (0xC, 0xD, 0xE, 0xF):
        ctx.w8(par + off, rng.choice([0, 0x40, 0x80, 0xC0, 1, 2, 3, 0x41, 0x83, rng.getrandbits(8)]))
    ctx.w16(par + 0x16, rng.choice([0, 1, 100, 1000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(par + 0x18, rng.choice([0, 2, 100, 1000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['MarkedBitSet'], rng.getrandbits(32))
    ctx.w32(ctx.sym['ScriptSlotList'], rng.getrandbits(32))
    return f, obj, par


def fsm_step(ctx):
    """HitReactionState(f, pos, obj, params)."""
    f, obj, par = _fsm(ctx)
    pos = ctx.scratch(16)
    for i in range(3):
        ctx.w32(pos + 4 * i, ctx.rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = f, pos, obj, par


def fsm_hit(ctx):
    """ReactToHit(f, amount, flags)."""
    rng = ctx.rng
    f, obj, par = _fsm(ctx)
    ctx.args[0] = f
    ctx.args[1] = rng.choice([0, 1, 5, 0x10000, 0xFFFF, 100, rng.getrandbits(32)])
    ctx.args[2] = rng.choice([0, 0x80, 0x3F, 1, 2, 0x81, 0xC2, rng.getrandbits(8), rng.getrandbits(32)])


def fsm_only(ctx):
    """EffectDoneState / PlayStoredEffectState / ReleaseObjectEffectDoneState / ClearEffectByteState(f)."""
    rng = ctx.rng
    f, obj, par = _fsm(ctx)
    ctx.w16(f + 0x32, rng.choice([0xF, 0xF, 0xD, 0x10, rng.getrandbits(16)]))
    ctx.w32(obj + 0x38, rng.getrandbits(32))
    ctx.w8(par + 0xC, rng.choice([0, 1, 0x7E, 0x7F, 0x80, 0x81, 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = f
    ctx.rets['CountdownState'] = lambda m: m.rng.choice([0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, m.rng.getrandbits(32)])
    ctx.rets['PlayStoredEffectState'] = ctx.rets['CountdownState']
    ctx.rets['EffectDoneState'] = ctx.rets['CountdownState']


def fsm_effects(ctx):
    """ApplyHeightOffsetEffects(f, y1, id1, y2, id2)."""
    rng = ctx.rng
    f, obj, par = _fsm(ctx)
    ctx.args[0] = f
    for i, k in enumerate((1, 2, 3, 4)):
        ctx.args[k] = rng.choice([0, 1, -1 & 0xFFFFFFFF, 0xFFFF, 0x8000, 0x10052, 0x52, -300 & 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.w32(obj + 4, rng.getrandbits(32))
    ctx.w32(obj + 0x4C, rng.getrandbits(32))
    ctx.rets['PlayEffectAtPosition'] = lambda m: m.rng.getrandbits(32)


def fsm_walk(ctx):
    """MovingObjectProximityState(f): moving object near/far from the player, cell index negative."""
    rng = ctx.rng
    f, obj, par = _fsm(ctx)
    ctx.args[0] = f
    ctx.w32(obj, rng.getrandbits(32))
    ctx.w32(obj + 8, rng.getrandbits(32))
    ctx.w16(obj + 0x2A, (-rng.randrange(0x10, 0x400)) & 0xFFFF)
    ctx.w16(obj + 0x3E, rng.getrandbits(16))
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, (rng.getrandbits(28) << 4) | rng.choice([0xF, 0xF, 0, 1, rng.getrandbits(4)]))
    ctx.w8(par + 0xA, rng.choice([0xB, 0xB, 0, 0xA, rng.getrandbits(8)]))
    ctx.w8(par + 0x13, rng.choice([0, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w16(par + 0x1A, rng.getrandbits(16))
    ctx.w16(f + 0x32, rng.choice([3, 0x19, 0x1A, 0x1B, 0x22, 0x23, 0x1A, 0x1B, 0x22, 0, 4, 0x24, 0x20, 0x21, 0x10, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['RenderCameraPosition'], rng.getrandbits(32))
    ctx.w32(ctx.sym['RenderCameraPositionZ'], rng.getrandbits(32))
    ctx.rets['ApproxDistance2D'] = lambda m: m.rng.choice([0, 0x2BFF, 0x2C00, 0x2C01, 0x7FFF, 0x10000, -5 & 0xFFFFFFFF, m.rng.getrandbits(32)])


def fsm_handler(ctx):
    """ReactionEffectState / 359E4 / 35A54 / 35A9C / 35C04(f)."""
    fsm_only(ctx)
    ctx.rets['PlayEffectAtPosition'] = lambda m: m.rng.getrandbits(32)


def fsm_level(ctx):
    """ReactionLevelDurationState(f): the level object with or without a second object (word 0x4C)."""
    rng = ctx.rng
    fsm_only(ctx)
    scene, level, rec, other, inner = ctx.scratch(0x40), ctx.scratch(0x80), ctx.scratch(0x40), ctx.scratch(0x40), ctx.scratch(0x100)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x4C, rng.choice([0, 0, other]))
    ctx.w32(level + 0x64, rec)
    ctx.w8(rec + 0x26, rng.choice([0, 1, 2, 3, 100, 255, rng.getrandbits(8)]))
    ctx.w32(other + 0x38, inner)
    ctx.w16(inner + 0xF6, rng.choice([0, 1, 2, 3, 1000, 0xFFFF, rng.getrandbits(16)]))


def fsm_timer(ctx):
    """RandomDelayState / LongTimerState(f): timer at obj+0x3E, states 0xF / 0x10 / 0x11."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    ctx.w16(obj + 0x3E, rng.choice([0, 1, 2, 0x40, 0x41, 0x80, 0x1000, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(f + 0x32, rng.choice([0xF, 0x10, 0x11, 0x11, 0x10, 0xD, rng.getrandbits(16)]))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)


def fsm_focus(ctx):
    """NearFocusEffectState(f): distance to the focus from GetGroundDistanceShifted."""
    rng = ctx.rng
    fsm_level(ctx)
    ctx.rets['GetGroundDistanceShifted'] = lambda m: m.rng.choice([0, 0x9FF, 0xA00, 0xA01, 0xFFFFFFFF, m.rng.getrandbits(32)])


def _wide_rets(ctx, *names):
    for n in names:
        ctx.rets[n] = lambda m: m.rng.choice([0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, 0xFFFF8000, m.rng.getrandbits(32)])


def fsm_wrapper(ctx):
    """ShortCountdownState / 36164 / 361D4 / 36208 / 3623C / 36270 / 36A68 / 37068(f): wrappers around other handlers."""
    fsm_only(ctx)
    _wide_rets(ctx, 'CountdownState', 'ApplyHeightOffsetEffects', 'ReleaseObjectEffectDoneState', 'StartRolling')


def fsm_countdown(ctx):
    """CountdownState(f, obj, params, obj2, timer, flag)."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    ctx.args[1], ctx.args[2], ctx.args[3] = obj, ctx.r32(obj + 0x34), rng.choice([obj, ctx.scratch(0x80)])
    ctx.args[4] = rng.choice([0, 1, 2, 5, 0x10005, 0xFFFF, 0x8000, rng.getrandbits(32)])
    ctx.args[5] = rng.choice([0, 1, 0x10000, 0xFFFF, rng.getrandbits(32)])
    ctx.w16(obj + 0x3E, rng.choice([0, 1, 2, 3, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(f + 0x32, rng.choice([0xF, 0x11, 0x11, 0xF, 0x10, rng.getrandbits(16)]))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)


def fsm_wait(ctx):
    """SetRandomWaitTime(f, params)."""
    rng = ctx.rng
    f, obj, par = _fsm(ctx)
    ctx.w8(par + 0x13, rng.choice([0, 1, 2, 3, 0x7F, 0x80, 0xFE, 0xFF, 0xFF, rng.getrandbits(8)]))
    ctx.args[0], ctx.args[1] = f, par
    ctx.w16(f + 0x40, rng.getrandbits(16))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)


def fsm_setup_move(ctx):
    """StartObjectMove(f, v, timer)."""
    rng = ctx.rng
    fsm_only(ctx)
    v = ctx.scratch(8)
    for i in range(3):
        ctx.w16(v + 2 * i, rng.getrandbits(16))
    ctx.args[1] = v
    ctx.args[2] = rng.choice([0, 1, 0x10000, 0xFFFF, rng.getrandbits(32)])
    _wide_rets(ctx, 'TwoPhaseState')


def fsm_roll(ctx):
    """TwoPhaseState / StartRolling / RollingFollowState / RollingFollowStateEntry (f ...)."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    par = ctx.r32(obj + 0x34)
    ctx.w16(obj + 0x3E, rng.choice([0, 1, 2, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(obj + 0x12, rng.getrandbits(16))
    ctx.w8(par + 8, rng.getrandbits(8))
    ctx.w16(f + 0x32, rng.choice([0xF, 0x11, 0x11, 0xF, 0x10, rng.getrandbits(16)]))
    ctx.w32(obj + 0x30, rng.choice([0, ctx.scratch(8)]))
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 0x1000, -0x400 & 0xFFFFFFFF, 0x80012345, rng.getrandbits(32)])
    if len(ctx.args) > 2:
        ctx.args[2] = rng.choice([0, 0x14, -0x3C & 0xFFFFFFFF, 0x10001, rng.getrandbits(32)])
    _wide_rets(ctx, 'RollingObjectState', 'StartRolling', 'IsKindInEffectRange', 'GetMessageVerticalOffset')


def scene_flags(ctx):
    """PlayRollingSound()."""
    rng = ctx.rng
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([2, 9, 2, 9, 0, 1, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['PadButtons'], rng.choice([0, 1, 0x40, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80082B7E'], rng.choice([0, 1, 0x40, 0xFFFF, rng.getrandbits(16)]))


def fsm_turn(ctx):
    """RollingObjectState / FallingObjectState(f): turning and falling objects."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    ctx.w16(obj + 0x3E, rng.choice([0, 1, 2, 7, 0x800, 0xFFF, rng.getrandbits(16)]))
    ctx.w16(obj + 0x40, rng.choice([0, 4, -4 & 0xFFFF, 0x10, -0x10 & 0xFFFF, 0x100, rng.getrandbits(16)]))
    ctx.w16(obj + 0x12, rng.choice([0, 0x7FC, 0x800, 0xFFC, rng.getrandbits(16)]))
    ctx.w16(obj + 0x22, rng.choice([0, 0xC0, -0x180 & 0xFFFF, -0x17F & 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(obj + 4, rng.choice([0, 100, -100 & 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(obj + 0x30, rng.choice([0, 0, ctx.scratch(8)]))
    ctx.w16(f + 0x32, rng.choice([0xF, 0x11, 0x12, 0x11, 0x12, 0xF, 0x10, rng.getrandbits(16)]))
    ctx.w16(f + 0x36, rng.choice([0x1A00, 0x1900, 0x1400, 0x1A00]) | rng.getrandbits(8))
    ctx.w32(ctx.sym['GameSlotQueue'], rng.getrandbits(32))
    ctx.w32(ctx.sym['ObjectQueue'], rng.getrandbits(32))
    _wide_rets(ctx, 'FindObjectNearPoint', 'GetMessageVerticalOffset', 'PlayEffectAtPosition', 'EffectDoneState')
    ctx.rets['FindObjectNearPoint'] = lambda m: m.rng.choice([0, 0, 1, 0xFFFFFFFF])


def fsm_rise(ctx):
    """SinkAndRiseState / RiseAndSinkState(f): height and target of a rising / sinking object."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    ctx.w32(obj + 4, rng.choice([0, 0x100, -0x100 & 0xFFFFFFFF, 0x7FFF, rng.getrandbits(32)]))
    ctx.w16(obj + 0x3E, rng.choice([0, 0x80, -0x80 & 0xFFFF, 0x66, 0x77, rng.getrandbits(16)]))
    ctx.w16(obj + 0x10, rng.choice([0, -0x230 & 0xFFFF, -0x22E & 0xFFFF, -0x238 & 0xFFFF, -0x22A & 0xFFFF, -0x239 & 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(f + 0x32, rng.choice([0xF, 0x11, 0x12, 0x11, 0x12, 0xF, 0x10, rng.getrandbits(16)]))
    ctx.rets['RollingObjectState'] = lambda m: 0


def fsm_move(ctx):
    """StartMoveBy .. StartMoveMinusXSecond(f): wrappers around StartObjectMove with a vector built on the stack."""
    fsm_only(ctx)
    ctx.rets['StartObjectMove'] = lambda m: m.rng.choice([0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, m.rng.getrandbits(32)])


def mode_bits(ctx):
    """IsEffectEnabledByMode()."""
    rng = ctx.rng
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))


def fsm_special(ctx):
    """SpecialMoveState(f, flagA, flagB, next) and its wrappers: the state function of the player's special moves."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    ctx.w32(obj, rng.getrandbits(32))
    ctx.w32(obj + 4, rng.getrandbits(32))
    ctx.w32(obj + 8, rng.getrandbits(32))
    ctx.w16(obj + 0x1C, rng.choice([0, 0x180, 0x199, 0x19A, -0x199 & 0xFFFF, 0x1FF, -0x200 & 0xFFFF, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w16(obj + 0x3E, rng.choice([0, 1, 2, 0x28, 0x3C, -1 & 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(obj + 0x30, rng.choice([0, ctx.scratch(8)]))
    inner = ctx.scratch(0x10)
    ctx.w32(obj + 0x38, inner)
    ctx.w16(inner + 2, rng.getrandbits(16))
    scene, level = ctx.scratch(0x40), ctx.scratch(0x80)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x58, rng.getrandbits(32))
    ctx.w16(f + 0x32, rng.choice([0xF, 0x11, 0x12, 0x11, 0x12, 0xF, 0x10, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 3]))
    ctx.w32(ctx.sym['D_800D29B4'], rng.getrandbits(32))
    slot, req = ctx.scratch(0x40), ctx.scratch(0x20)
    ctx.w32(slot + 0x38, req)
    ctx.rets['RewindListCursor'] = lambda m: 0 if m.rng.random() < 0.3 else slot
    ctx.rets['IsEffectEnabledByMode'] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001])
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.getrandbits(32)
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 0x10000, 0x10001, rng.getrandbits(32)])
        ctx.args[2] = rng.choice([0, 1, 1, 0x10000, 0x10001, 2, rng.getrandbits(32)])
        ctx.args[3] = rng.choice([0x80037AE4, rng.getrandbits(32)])
    ctx.w16(ctx.sym['LastVerticalSpeed'], rng.getrandbits(16))


def fsm_wander(ctx):
    """WanderingState(f): states 5/0xE/0xF/0x15, counter and a state stack."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    ctx.w16(obj + 0x3E, rng.choice([0, 1, -1 & 0xFFFF, 0xFF, 0x100, -0xFF & 0xFFFF, -0x100 & 0xFFFF, 5, rng.getrandbits(16)]))
    ctx.w16(obj + 0x12, rng.getrandbits(16))
    ctx.w16(f + 0x30, rng.randrange(2, 10))
    ctx.w16(f + 0x32, rng.choice([0xE, 5, 0xF, 0x15, 0x15, 0xE, 5, 0x10, rng.getrandbits(16)]))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)


def fsm_stand(ctx):
    """StandingReactionState / StandingReactionStateA / StandingReactionStateB / StandingReactionStateC(f ...)."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    par = ctx.r32(obj + 0x34)
    ctx.w16(obj + 0x2A, (-rng.randrange(0x10, 0x400)) & 0xFFFF)
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, (rng.getrandbits(28) << 4) | rng.choice([0xF, 0, 1, 2, rng.getrandbits(4)]))
    ctx.w8(par + 0x13, rng.choice([0, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w8(par + 9, rng.getrandbits(8))
    ctx.w32(obj + 0x30, rng.choice([0, ctx.scratch(8)]))
    ctx.w16(f + 0x32, rng.choice([3, 0x19, 0x1A, 0x23, 5, 0xD, 0xE, 4, 0x1B, 0x20, rng.getrandbits(16)]))
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 0x10000, 0x10001, rng.getrandbits(32)])
        ctx.args[2] = rng.choice([0, 1, rng.getrandbits(32)])
    ctx.rets['HitReactionState'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['StandingReactionState'] = lambda m: m.rng.choice([0, 1, 2, 0x7FFF, 0x8000, 0xFFFF, m.rng.getrandbits(32)])


def fsm_hit_check(ctx):
    """HitReactionEntryState(f)."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    ctx.w16(f + 0x32, rng.choice([5, 5, 5, 0xF, rng.getrandbits(16)]))
    ctx.rets['HitReactionState'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(32)])
    ctx.rets['StandingReactionStateA'] = lambda m: m.rng.getrandbits(32)


def dead_queue(ctx):
    """SetDeadSlotsToHitState(q): queue of slots of class 0x300 (and others) whose objects carry effect ids 0x66/0x67."""
    rng = ctx.rng
    q = ctx.hscratch(0x20)
    n = rng.randrange(0, 6)
    nodes = [ctx.hscratch(0x80) for _ in range(n)]
    for i, nd in enumerate(nodes):
        req, par = ctx.hscratch(0x80), ctx.hscratch(0x40)
        ctx.w32(nd, nodes[i + 1] if i + 1 < n else 0)
        ctx.w16(nd + 0x30, rng.randrange(0, 8))
        ctx.w16(nd + 0x32, rng.choice([0x1C, 0x1C, 5, 0xF, rng.getrandbits(16)]))
        ctx.w16(nd + 0x36, rng.choice([0x300, 0x300, 0x300, 0x400, 0x2FF]) | rng.getrandbits(8))
        ctx.w32(nd + 0x38, req)
        ctx.w32(req + 0x34, par)
        ctx.w8(par + 8, rng.choice([0x66, 0x67, 0x65, 0x68, 0x66, rng.getrandbits(8)]))
        ctx.w8(par + 0x13, rng.choice([0, 0x7F, 0x80, 0x81, 0xFF]))
    ctx.w32(q, nodes[0] if nodes else 0)
    ctx.w32(q + 8, rng.getrandbits(32))
    ctx.args[0] = q


def dead_all(ctx):
    """SetAllObjectsDeadHitState(): the world objects and two more queues."""
    rng = ctx.rng
    _world(ctx)
    ctx.w32(ctx.sym['GameSlotList'], rng.getrandbits(32))
    ctx.w32(ctx.sym['ActorSlotList'], rng.getrandbits(32))


def delay_loop(ctx):
    """EmptyDebugFunc(a0..a4): small counts (the loops run that many times)."""
    rng = ctx.rng
    for i in range(len(ctx.args)):
        ctx.args[i] = rng.choice([0, 1, 2, 5, 50, 0x10000, 0xFFFF, 0x8000 | 5, -3 & 0xFFFFFFFF, rng.getrandbits(32) if i < 3 else 20])


def record_args(ctx):
    """CallEmptyDebugFunc(obj, a1) / SetDebugObject(who, a1): records with the sizes at 0x5A / 0x5C."""
    rng = ctx.rng
    obj, p1, rec = ctx.hscratch(0x260), ctx.hscratch(0x20), ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(rec + off, rng.getrandbits(32))
    ctx.w32(rec, rng.choice([0, 0x10, 0x40]))
    ctx.w32(obj + 0x228, p1)
    ctx.w32(p1 + 4, rec)
    ctx.w32(obj + 0x248, rng.getrandbits(32))
    ctx.w32(obj + 0x24C, rng.getrandbits(32))
    ctx.w32(ctx.sym['DebugObjectUnit'], rng.choice([0, obj, obj, rng.getrandbits(32)]))
    ctx.args[0] = obj
    ctx.args[1] = rng.getrandbits(32)
    if rng.random() < 0.5:
        ctx.args[0] = 0 if rng.random() < 0.5 else ctx.hscratch(0x20)
        who = ctx.args[0]
        if who:
            ctx.w32(who + 4, rec)
        else:
            ctx.w32(ctx.sym['DebugObjectUnit'], rng.choice([0, obj_who(ctx, rec)]))


def obj_who(ctx, rec):
    who = ctx.hscratch(0x20)
    ctx.w32(who + 4, rec)
    return who


def host_msg(ctx):
    """HandleAddEnergyMessage / 390B8 / 39270(msg, holder): a host with 28 byte records (energy byte at 0x13, actor at 0)."""
    rng = ctx.rng
    msg, holder, obj2, host, table = ctx.scratch(8), ctx.scratch(0x40), ctx.scratch(0x40), ctx.scratch(0x40), ctx.hscratch(0x100)
    for i in range(4):
        ctx.w8(msg + i, rng.getrandbits(8))
    ctx.w8(msg + 1, rng.randrange(0, 4))
    ctx.w8(msg + 2, rng.choice([0, 1, 5, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w32(holder + 0x38, obj2)
    ctx.w32(obj2 + 0x10, host)
    for off in (0x14, 0x18, 0x1C):
        ctx.w32(obj2 + off, rng.getrandbits(32))
    ctx.w32(host + 0x24C, table)
    for i in range(4):
        r = table + 28 * i
        actor = ctx.hscratch(0x40)
        dst = ctx.hscratch(0x10)
        ctx.w32(actor + 0x38, dst)
        ctx.w16(actor + 0x32, rng.choice([0xE, 0xF, 0x10, 0x18, 0x19, 0x1A, rng.getrandbits(16)]))
        ctx.w32(r, rng.choice([0, actor, actor]))
        ctx.w8(r + 9, rng.getrandbits(8))
        ctx.w8(r + 0x13, rng.choice([0, 1, 0x7F, 0x80, 0x81, 0xFE, 0xFF, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['ActorSlotList'], rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = msg, holder
    ctx.rets['IsRecordIndexInRange'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000, 0x10001])


def host_all(ctx):
    """ResetActorRecordState(obj): the record count (halfword 0x5C) as a signed number."""
    rng = ctx.rng
    obj, p1, rec = ctx.scratch(0x260), ctx.scratch(0x20), ctx.scratch(0x80)
    ctx.w32(obj + 0x228, p1)
    ctx.w32(p1 + 4, rec)
    ctx.w16(rec + 0x5C, rng.choice([0, 1, 2, 3, 5, -1 & 0xFFFF, -3 & 0xFFFF, 0x8000]))
    ctx.w32(ctx.sym['ActorSlotList'], rng.getrandbits(32))
    ctx.args[0] = obj


def shape_points(ctx):
    """PlaceShapePoints(pos, obj, rec): up to 12 vertices picked by a halfword list."""
    rng = ctx.rng
    pos, obj, rec, lst = ctx.scratch(16), ctx.hscratch(0x1200), ctx.scratch(0x20), ctx.hscratch(0x40)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.getrandbits(32))
    for off in range(0x20, 0x100, 4):
        ctx.w32(obj + off, rng.getrandbits(32))
    for off in range(0x5E8, 0x700, 2):
        ctx.w16(obj + off, rng.getrandbits(16))
    for off in range(0x10F8, 0x11C0, 4):
        ctx.w32(obj + off, rng.getrandbits(32))
    for i in range(16):
        ctx.w16(lst + 2 * i, rng.randrange(0, 0x30))
    ctx.w8(rec + 5, rng.choice([0, 1, 2, 5, 11, 12, 13, 14, 0xFF, rng.getrandbits(8)]))
    ctx.w32(rec + 0x18, lst)
    ctx.args[0], ctx.args[1], ctx.args[2] = pos, obj, rec


def host_cond(ctx):
    """HandleRecordConditionMessage(msg, holder): the condition kind msg[2] is 0..7."""
    host_msg(ctx)
    msg = ctx.args[0]
    ctx.w8(msg + 2, ctx.rng.randrange(0, 8))
    host = ctx.r32(ctx.r32(ctx.args[1] + 0x38) + 0x10)
    table = ctx.r32(host + 0x24C)
    for i in range(4):
        ctx.w8(table + 28 * i + 0x13, ctx.rng.choice([0, 0x3F, 0x40, 0x7F, 0x80, 0x81, 0xFF]))


def fsm_attacked(ctx):
    """HitByPlayerAttackState(f): state 0x1C with the player (level object) near or far in front of the actor."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    par = ctx.r32(obj + 0x34)
    ctx.w16(obj + 0x2A, (-rng.randrange(0x10, 0x400)) & 0xFFFF)
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, (rng.getrandbits(28) << 4) | rng.choice([0xF, 0, 1, 2, rng.getrandbits(4)]))
    ctx.w16(f + 0x32, rng.choice([0x1C, 0x1C, 0x1C, 0x1B, rng.getrandbits(16)]))
    ctx.w16(f + 0x30, rng.randrange(2, 10))
    ctx.w16(par + 0x1A, rng.choice([0, 0xFF, 0xFFFF, 1, 5, rng.getrandbits(16)]))
    ctx.w8(par + 8, rng.choice([0x66, 0x66, 0x67, 0x00]))
    ctx.w8(par + 0x13, rng.choice([0, 1, 0x7F, 0x80, 0x81, 0xFF, rng.getrandbits(8)]))
    ctx.w8(par + 9, rng.getrandbits(8))
    scene, lvl = ctx.scratch(0x40), ctx.scratch(0x80)
    ctx.w32(ctx.sym['CurrentScene'], rng.choice([0, scene, scene, scene]))
    ctx.w32(scene + 0x38, lvl)
    ctx.w16(lvl + 0x12, rng.getrandbits(16))
    ctx.w16(obj + 0x12, rng.getrandbits(16))
    ctx.w32(ctx.sym['ScriptSlotList'], rng.getrandbits(32))
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x23F, 0x240, 0x3FF, 0x400, 0x1000, -5 & 0xFFFFFFFF])
    ctx.rets['GetDirectionAngleXZ'] = lambda m: m.rng.choice([0, 0x100, 0x800, 0xFFF, 0x1234, m.rng.getrandbits(32)])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 0xA9, 0xAA, 0x1FF, 0x200, -0x50 & 0xFFFF, -0xAA & 0xFFFF, -0x200 & 0xFFFF, m.rng.getrandbits(16)])
    ctx.rets['StandingReactionStateA'] = lambda m: m.rng.getrandbits(32)


def spawn_effect(ctx):
    """StartEffect(who, kind): model table, scene kind and the cost of the object."""
    rng = ctx.rng
    who, w2c, models = ctx.scratch(0x40), ctx.scratch(0x10), ctx.hscratch(0x40)
    slots, table = ctx.sym['ModelList'], ctx.sym['ModelEntryTable']
    ctx.w16(ctx.sym['RunningEffectCount'], rng.choice([0, 1, 0x26, 0x27, 0x28, 0x29, rng.getrandbits(16) & 0x3F]))
    model_list = [ctx.hscratch(0x20) for _ in range(3)] + [0]
    for m in model_list:
        if m:
            for off in range(0, 0x20, 4):
                ctx.w32(m + off, rng.choice([0, rng.getrandbits(32)]))
            ctx.w32(m + 8, rng.choice([0, 0, rng.getrandbits(32)]))
    tbl = ctx.hscratch(0x20)
    for i, m in enumerate(model_list):
        ctx.w32(tbl + 4 * i, m)
    ctx.w32(table, tbl)
    sl = ctx.hscratch(0x40)
    for i in range(0x40):
        ctx.w8(sl + i, rng.randrange(0, 4))
    ctx.w32(slots + 4, sl)
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([2, 9, 2, 0, 1, rng.getrandbits(8)]))
    ctx.w32(who + 0x2C, rng.choice([0, w2c]))
    ctx.w16(w2c + 8, rng.choice([0, 1, 100, rng.getrandbits(16)]))
    ctx.w16(who + 0x10, rng.choice([0, 1, rng.getrandbits(16)]))
    ctx.args[0], ctx.args[1] = who, rng.choice([0, 1, 2, 3, 0x10001, 0x105, 0x203, rng.getrandbits(8)])
    ctx.rets['WasTileSeenThunk'] = lambda m: m.rng.choice([0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x10000, m.rng.getrandbits(32)])


def draw_effect(ctx):
    """DrawEffectModel / DrawEffectModelNoOffset(req, rec): an effect entry whose object is near or far from the camera."""
    rng = ctx.rng
    req, rec, who = ctx.scratch(0x80), ctx.scratch(0x30), ctx.scratch(0x40)
    cam = [rng.choice([0, 0x1000, -0x1000 & 0xFFFFFFFF, rng.getrandbits(32)]) for _ in range(3)]
    for name, v in zip(('RenderCameraPosition', 'RenderCameraPositionY', 'RenderCameraPositionZ'), cam):
        ctx.w32(ctx.sym[name], v)
    near = lambda c: (c + rng.choice([0, 0x100, -0x100, 0x3FFF, 0x4000, -0x3FFF, -0x4000, 0x3FF, 0x400, -0x3FF, -0x400, rng.randrange(-0x5000, 0x5000)])) & 0xFFFFFFFF
    ctx.w32(who, near(cam[0]))
    ctx.w32(who + 4, rng.getrandbits(32))
    ctx.w32(who + 8, near(cam[2]))
    ctx.w16(who + 0x10, rng.getrandbits(16))
    ctx.w16(who + 0x12, rng.getrandbits(16))
    ctx.w32(rec, who)
    ctx.w32(rec + 0xC, rng.getrandbits(32))
    ctx.w32(rec + 0x10, rng.getrandbits(32))
    for off in (0x18, 0x1A, 0x1C):
        ctx.w16(rec + off, rng.choice([0, 0x100, -0x100 & 0xFFFF, 0x40, rng.getrandbits(16)]))
    ctx.args[0], ctx.args[1] = req, rec


def draw_shape(ctx):
    """DrawMovingShapeEffect(req, rec): an effect entry with a shape (word 0x14), optional extra angles (word 0x20)."""
    rng = ctx.rng
    draw_effect(ctx)
    req, rec = ctx.args[0], ctx.args[1]
    shape, extra = ctx.hscratch(0x700), ctx.hscratch(0x100)
    ctx.w16(shape + 2, rng.choice([0, 1, 0xFFFF, 0xFFFE, rng.getrandbits(16)]))
    ctx.w32(rec + 0x14, rng.choice([0, shape, shape, shape]))
    ctx.w32(rec + 0x20, rng.choice([0, extra, extra]))
    ctx.w32(rec + 4, rng.getrandbits(32))
    ctx.w32(req + 0x34, rng.getrandbits(32))
    ctx.w16(req + 0x3E, rng.getrandbits(16))
    ctx.w32(req + 0x48, rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.getrandbits(32))
    ctx.rets['GetPlayerWord'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(16)])


def draw_part(ctx):
    """DrawRotatingPartEffect / DrawShapePolygons(req, rec): an effect entry with the shape in word 0x20."""
    rng = ctx.rng
    draw_effect(ctx)
    req, rec = ctx.args[0], ctx.args[1]
    shape = ctx.hscratch(0x700)
    for off in range(0, 0x700, 4):
        ctx.w32(shape + off, rng.getrandbits(32))
    ctx.w32(rec + 0x20, shape)
    ctx.w32(ctx.sym['CameraAngle'], rng.getrandbits(16))
    ctx.rets['GetObjectFacingAngle'] = lambda m: m.rng.choice([0, 0x100, 0x7FF, 0xFFF, 0x1234, m.rng.getrandbits(32)])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 0x3FF, 0x400, 0x401, -0x3FF & 0xFFFF, -0x400 & 0xFFFF, -0x401 & 0xFFFF, m.rng.getrandbits(16)])


def draw_all(ctx):
    """DrawEffects(): the table of running effects with its draw functions."""
    rng = ctx.rng
    base = ctx.sym['RunningEffects']
    n = rng.choice([0, 1, 2, 3, 5, rng.randrange(0, 8)])
    ctx.w16(ctx.sym['RunningEffectCount'], n)
    fns = [ctx.sym[x] for x in ('DrawEffectModel', 'DrawEffectModelNoOffset', 'DrawMovingShapeEffect', 'DrawRotatingPartEffect', 'DrawShapePolygons')]
    for i in range(n):
        r = base + 0x2C * i
        who, wobj, wparams, a2, model, model_w = ctx.hscratch(0x40), ctx.hscratch(0x700), ctx.hscratch(0x80), ctx.hscratch(0x20), ctx.hscratch(0x20), ctx.hscratch(0x20)
        ctx.w32(who + 0x2C, rng.choice([0, wobj, wobj]))
        ctx.w32(who + 0x30, rng.choice([0, a2]))
        ctx.w8(a2 + 6, rng.getrandbits(8))
        ctx.w32(wobj + 0x228, wparams)
        for off in range(0x28, 0x40, 4):
            ctx.w32(wparams + off, rng.getrandbits(32))
        ctx.w32(wobj + 0x660, rng.getrandbits(32))
        ctx.w32(wobj + 0x668, rng.getrandbits(32))
        ctx.w32(r, who)
        ctx.w32(r + 4, model)
        ctx.w8(model, rng.getrandbits(8))
        ctx.w32(model + 8, model_w)
        ctx.w32(r + 8, rng.choice([0, 0, rng.getrandbits(32)]))
        ctx.w16(r + 0x24, rng.choice([0, 0x8000, 0x7FFF, 0x1234, 0xFFFF, 0x0800, 0x4000, 0xC000, rng.getrandbits(16)]))
        ctx.w16(r + 0x26, rng.getrandbits(16))
        ctx.w32(r + 0x28, rng.choice(fns))
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 5, 0x8000, 0xFFFF, rng.getrandbits(32)]))
    ctx.rets['BlendGlobalLights'] = lambda m: m.rng.choice([0, 0x80078000, m.rng.getrandbits(32)])


def fsm_roll_move(ctx):
    """PlayerRollState(f): the player's roll: level object, parameter bytes, state 3 / 0x1E / 0x20 / 0x22."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    par = ctx.r32(obj + 0x34)
    ctx.w16(obj + 0x2A, (-rng.randrange(0x10, 0x400)) & 0xFFFF)
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, (rng.getrandbits(28) << 4) | rng.choice([0xF, 0, 1, 2, rng.getrandbits(4)]))
    scene, lvl, keep = ctx.scratch(0x40), ctx.scratch(0x80), ctx.scratch(8)
    ctx.w32(ctx.sym['CurrentScene'], rng.choice([0, scene, scene, scene, scene]))
    ctx.w32(scene + 0x38, lvl)
    ctx.w32(lvl + 0x30, rng.choice([0, keep]))
    ctx.w8(keep, rng.choice([0, 1, 0xFF, rng.getrandbits(8)]))
    ctx.w32(lvl + 0x58, rng.getrandbits(32))
    for off in (0xB, 0xC, 0xD, 0x14):
        ctx.w8(par + off, rng.choice([0, 1, 2, 5, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w16(obj + 0x3E, rng.choice([0, 1, 2, 3, 7, 0x10, -1 & 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(obj + 0x3C, rng.getrandbits(16))
    ctx.w16(obj + 0x40, rng.getrandbits(16))
    ctx.w16(obj + 0x12, rng.getrandbits(16))
    state = rng.choice([3, 0x20, 0x1E, 0x22, 0x1E, 0x20, 0x1D, 4, 0x23, rng.getrandbits(16)])
    # the stack holds 9 entries: state 0x20 pushes 6, state 0x22 pops 6 (deeper ones would alias the fields behind it)
    ctx.w16(f + 0x30, rng.randrange(0, 4) if state == 0x20 else rng.randrange(6, 10) if state == 0x22 else rng.randrange(1, 10))
    ctx.w16(f + 0x32, state)
    ctx.w16(ctx.sym['PadButtons'], rng.choice([0, 1, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80082B5E'], rng.choice([0, 1, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['SecondCameraObject'], rng.getrandbits(32))
    ctx.rets['RotateVectorByAngles'] = lambda m: 0


def host_roll_msg(ctx):
    """HandleRollActorMessage(msg, holder): host records whose actors are in the states 0x19..0x23."""
    rng = ctx.rng
    host_msg(ctx)
    msg, holder = ctx.args[0], ctx.args[1]
    host = ctx.r32(ctx.r32(holder + 0x38) + 0x10)
    table = ctx.r32(host + 0x24C)
    for i in range(4):
        r = table + 28 * i
        actor = ctx.r32(r)
        if actor:
            ctx.w16(actor + 0x32, rng.choice([0x1C, 0x1D, 0x19, 0x23, 0x1A, 0x20, 0x22, 0x18, 0x24, rng.getrandbits(16)]))
            obj = ctx.hscratch(0x60)
            ctx.w32(actor + 0x38, obj)
        ctx.w8(r + 0xA, rng.choice([4, 4, 4, 3, rng.getrandbits(8)]))
    scene, level = ctx.scratch(0x40), ctx.scratch(0x80)
    ctx.w32(ctx.sym['CurrentScene'], rng.choice([0, scene, scene, scene]))
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x58, rng.getrandbits(32))
    ctx.w32(ctx.sym['CameraObjects'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.rets['PlayerRollState'] = lambda m: 0


def spawn_actor(ctx):
    """CreateActorFromRecord(queue, host, index): a host with records of the kinds 0x58 / 0x59 / 0x65 / 0x68 and others."""
    rng = ctx.rng
    host, t1, rec2, table, slot, req, cell = ctx.hscratch(0x700), ctx.hscratch(0x20), ctx.hscratch(0x80), ctx.hscratch(0x200), ctx.hscratch(0x40), ctx.hscratch(0x100), ctx.hscratch(0x40)
    ctx.w32(host + 0x228, t1)
    ctx.w32(t1 + 4, rec2)
    n = rng.randrange(1, 5)
    ctx.w16(rec2 + 0x5C, n)
    ctx.w32(host + 0x24C, table)
    ctx.w16(host + 2, rng.choice([0, 1, 127, 128, 129, -1 & 0xFFFF, -129 & 0xFFFF, 0x1234, rng.getrandbits(16)]))
    for i in range(4):
        r = table + 28 * i
        for off in range(0, 28):
            ctx.w8(r + off, rng.getrandbits(8))
        ctx.w8(r + 8, rng.choice([0x65, 0x59, 0x68, 0x58, 0x66, 0x10, 0x65, 0x59, rng.getrandbits(8)]))
        ctx.w8(r + 9, rng.getrandbits(8))
        ctx.w8(r + 0xA, rng.choice([0, 1, 4, 5, 0xB, 0xC, 0xD, 0xFF, rng.randrange(0, 13)]))
        ctx.w8(r + 0x13, rng.choice([0, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x11, 0x12, 0x10, rng.getrandbits(8)]))
    ctx.w32(slot + 0x38, req)
    ctx.args[0] = rng.choice([0, 0, ctx.hscratch(0x20)])
    ctx.args[1] = host
    ctx.args[2] = rng.choice([0, 1, 2, 3, 4, 0x10001, rng.getrandbits(16)])
    ctx.rets['AllocFileSlot'] = lambda m: 0 if m.rng.random() < 0.15 else slot
    ctx.rets['SpawnObjectOfType'] = lambda m: 0 if m.rng.random() < 0.3 else slot
    ctx.rets['IsInMissionProgressWindow'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.rets['IsKindInEffectRange'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.15 else cell
    ctx.rets['GetMessageOffset'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['GetModelEntry'] = lambda m: m.rng.getrandbits(32)


def big_enemy(ctx):
    """BigEnemyState(f): state machine of the big enemy; distances come from the overlay stubs."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    par = ctx.r32(obj + 0x34)
    ctx.w16(obj + 0x2A, (-rng.randrange(0x10, 0x400)) & 0xFFFF)
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, (rng.getrandbits(28) << 4) | rng.choice([0xF, 0, 1, 2, rng.getrandbits(4)]))
    scene, level, lvl64 = ctx.scratch(0x40), ctx.scratch(0x80), ctx.scratch(0x40)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level + 0x64, lvl64)
    ctx.w32(lvl64 + 0x30, rng.getrandbits(32))
    ctx.w32(level + 0x58, rng.getrandbits(32))
    ctx.w8(par + 0xA, rng.choice([9, 0xA, 0xC, 0xC, 9, 8, 0xB, rng.getrandbits(8)]))
    ctx.w8(par + 0x13, rng.choice([0, 0x7F, 0x80, 0xFF, 0xFF, rng.getrandbits(8)]))
    ctx.w8(par + 9, rng.getrandbits(8))
    ctx.w8(par + 0x10, rng.choice([0, 1, 2, 5, rng.getrandbits(8)]))
    ctx.w16(par + 0x1A, rng.choice([0, 1, 5, 100, rng.getrandbits(16)]))
    ctx.w16(obj + 0x40, rng.choice([0, 1, 2, -1 & 0xFFFF, 0x78, 0x7FFF, rng.getrandbits(16)]))
    ctx.w32(obj + 4, rng.getrandbits(32))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))
    ctx.w16(f + 0x32, rng.choice([3, 0x1A, 0x24, 0x25, 0x26, 0x27, 5, 0xD, 0xE, 0x23, 0x19, 4, 0x10, 0x25, 0x26, 0x27, rng.getrandbits(16)]))
    ctx.w16(f + 0x36, rng.getrandbits(16))
    ctx.w32(ctx.sym['GameSlotList'], rng.getrandbits(32))
    slot, req, ptr44 = ctx.scratch(0x40), ctx.scratch(0x40), ctx.scratch(0x40)
    ctx.w32(slot + 0x38, req)
    ctx.w32(req + 0x44, ptr44)
    ctx.w16(ptr44 + 0xC, rng.getrandbits(16))
    ctx.rets['GetGroundDistanceShifted'] = lambda m: m.rng.choice([0, 0x2FF, 0x300, 0x4FFF, 0x5000, 0x10000, m.rng.randrange(0, 0x6000)])
    ctx.rets['GetGroundDistance'] = lambda m: m.rng.choice([0, 0x2FF, 0x300, 0x1FF, 0x200, 0x201, 0x5000, m.rng.randrange(0, 0x6000)])
    ctx.rets['TryIncrementEffectCounter'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001])
    ctx.rets['SpawnProjectile'] = lambda m: 0 if m.rng.random() < 0.3 else slot
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['HitReactionState'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['EffectDoneState'] = lambda m: m.rng.getrandbits(32)


def swing_object(ctx):
    """SwingingObjectState(f): the swinging object, triangle wave state and a model record with the size at 0x20."""
    rng = ctx.rng
    fsm_only(ctx)
    f = ctx.args[0]
    obj = ctx.r32(f + 0x38)
    par = ctx.r32(obj + 0x34)
    model = ctx.scratch(0x40)
    ctx.w32(obj + 0x38, model)
    ctx.w16(model + 0x20, rng.choice([0, 1, 2, 100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(obj + 0x12, rng.getrandbits(16))
    for off in (0, 4, 8):
        ctx.w32(obj + off, rng.getrandbits(32))
    ctx.w8(par + 0x13, rng.choice([0, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.w8(par + 9, rng.getrandbits(8))
    ctx.w16(f + 0x32, rng.choice([3, 0x1A, 0x24, 0x24, 0x24, 5, 0xD, 0xE, 0x23, 0x19, 4, 0x10, 0x25, 2, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['D_800D2924'], rng.randrange(0, 4))
    ctx.w8(ctx.sym['D_800D28B0'], rng.choice([0, 1, 2, 3, 4, 6, 8, 12, 24, 60, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['WaveAccum'], rng.choice([0, 0x90, 0x96, 0x97, -0x96 & 0xFFFF, -0x97 & 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['WaveStep'], rng.choice([0, 1, 5, 0x10, -5 & 0xFFFF, 0x96, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['ProjectileSpawnFlags'], rng.getrandbits(16))
    ctx.w32(ctx.sym['GameSlotList'], rng.getrandbits(32))
    slot = ctx.scratch(0x40)
    ctx.rets['SpawnProjectile'] = lambda m: 0 if m.rng.random() < 0.3 else slot
    ctx.rets['HitReactionState'] = lambda m: m.rng.getrandbits(32)


def minimap_markers(ctx):
    """DrawMapMarkers(rect, px, pz): place the map window over one of the markers of the real table LevelTable, the
    level object and the start position near it."""
    rng = ctx.rng
    r, scene, level = ctx.scratch(8), ctx.scratch(0x40), ctx.scratch(0x80)
    table = ctx.sym['LevelTable']

    def cell(v):
        v -= 0x20
        return (v + 63 if v < 0 else v) >> 6

    t = rng.randrange(0, 0x37)
    cx = cell(ctx.r32(table + 8 * t) & 0xFFFF)
    cz = cell((ctx.r32(table + 8 * t) >> 16) & 0xFFFF)
    px = (2 * cx + rng.randrange(-8, 9)) & 0xFFFF
    pz = (2 * cz + rng.randrange(-8, 9)) & 0xFFFF
    if rng.random() < 0.2:
        px, pz = rng.getrandbits(32), rng.getrandbits(32)
    ctx.w16(r, rng.choice([0, 10, 100, rng.randrange(0, 200)]))
    ctx.w16(r + 2, rng.choice([0, 10, 100, rng.randrange(0, 200)]))
    ctx.w16(r + 4, rng.choice([8, 16, 64, 128, rng.randrange(8, 300)]))
    ctx.w16(r + 6, rng.choice([8, 16, 64, 128, rng.randrange(8, 300)]))
    half = ((px & 0xFFFF) - (0x10000 if px & 0x8000 else 0)) // 2
    half_z = ((pz & 0xFFFF) - (0x10000 if pz & 0x8000 else 0)) // 2
    near = lambda h: ((h + rng.randrange(0, 20)) & 0x1FFFF) << 15 | rng.getrandbits(15)
    ctx.w32(0x80077FF0, near(half))
    ctx.w32(0x80077FF4, 0)
    ctx.w32(0x80077FF8, near(half_z))
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w32(level, near(half))
    ctx.w32(level + 8, near(half_z))
    ctx.w16(level + 0x12, rng.getrandbits(16))
    ctx.w8(ctx.sym['D_800D28AE'], rng.choice([0, 0x1F, 0x20, 0x21, 0x40, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['D_800D28AD'], rng.choice([0, 6, 7, 8, 14, 20, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['MissionProgress'], rng.choice([0, 6, 7, 8, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([2, 9, 0x1A, 0x1D, 0x1E, 0, 3, 0x20, rng.getrandbits(8)]))
    for name in ('StartPosX', 'StartPosZ'):
        ctx.w32(ctx.sym[name], rng.choice([0, 0, 5, 100, (half + rng.randrange(0, 20)) << 6, rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.args[0] = r
    ctx.args[1] = px
    ctx.args[2] = pz
    ctx.rets['GetMissionTableByte'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x37, 0x38, m.rng.randrange(0, 0x3A), m.rng.getrandbits(16)])
    ctx.rets['AngleToDirectionNumber'] = lambda m: m.rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x102])
    ctx.rets['GetTextureOffset'] = lambda m: 0x80078800


def minimap_cells(ctx):
    """DrawOverviewMap(x, z, rect, cells): the draw environment, the ordering table and a block of cells in low RAM."""
    rng = ctx.rng
    r = ctx.scratch(8)
    ctx.w16(r, rng.choice([0, 10, 100, rng.getrandbits(8)]))
    ctx.w16(r + 2, rng.choice([0, 10, 0xEF, 0xF0, 0xF1, 0x100, rng.getrandbits(16)]))
    ctx.w16(r + 4, rng.choice([8, 16, 24, 64, rng.randrange(0, 64)]))
    ctx.w16(r + 6, rng.choice([8, 16, 24, 64, rng.randrange(0, 64)]))
    env, ot = ctx.hscratch(0x100), ctx.hscratch(0x400)
    ctx.w16(env + 0x14, rng.getrandbits(8))
    ctx.w16(env + 0x16, rng.getrandbits(8))
    ctx.w32(ctx.sym['DisplayedBuffer'], env)
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot + 0x100)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.getrandbits(32))
    for off in range(0x100, 0x180, 4):
        ctx.w32(ot + off, rng.getrandbits(32))
    cells = 0x80010000 - 4 * 0x4000
    for i in range(0x4000):
        ctx.w32(cells + 4 * i, rng.choice([0, 0x10, rng.getrandbits(32), (rng.getrandbits(32) & ~0xFFF0) | (rng.randrange(1, 16) << 4)]))
    ctx.args[0] = rng.choice([0, 1, 0x20, 0x7F, 0x80, -1 & 0xFFFFFFFF, 0x10001, rng.getrandbits(8)])
    ctx.args[1] = rng.choice([0, 1, 0x20, 0x7F, 0x80, -1 & 0xFFFFFFFF, 0x10001, rng.getrandbits(8)])
    ctx.args[2] = r
    ctx.args[3] = cells
    ctx.rets['DrawMapMarkers'] = lambda m: m.rng.choice([0, 0x37, 0xFF, 0x1234, m.rng.getrandbits(32)])
    ctx.rets['GetTextureOffset'] = lambda m: 0x80078800


GROUND_TILES = [6, 7, 8, 10, 11, 16, 17, 18, 39, 42, 72, 75, 80, 81, 134, 140, 198, 230, 234, 0x0C, 0x0D, 0x0E, 0x11, 0x2C, 0x4C,
                0x4D, 0x4E, 0x51, 0x6C, 0x8C, 0x8D, 0x8E, 0x91, 0xCD, 0xCE, 0xD1, 0x09, 0x05, 0x5A, 235, 0xFF, 0x00]


def ground(ctx):
    """UpdateActorGroundInteraction(obj, flags, speed, a3): tile kinds from GetObjectTableByteForMessage, height from GetMessageVerticalOffset."""
    rng = ctx.rng
    obj, scene, pl, prec = ctx.scratch(0x50), ctx.scratch(0x40), ctx.scratch(0x80), ctx.scratch(0x40)
    h = rng.choice([0, 5, 0x100, 0x1000, -0x300 & 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.w32(obj, rng.getrandbits(32))
    ctx.w32(obj + 4, (h + rng.choice([0, 0x28, 0x29, 0x2A, 0x100, -5, 0x1FF, 0x200, 0x201, rng.getrandbits(32)])) & 0xFFFFFFFF)
    ctx.w32(obj + 8, rng.getrandbits(32))
    for off in (0x10, 0x12, 0x14, 0x18, 0x1A, 0x1C, 0x20, 0x22, 0x24):
        ctx.w16(obj + off, rng.getrandbits(16))
    ctx.w32(obj + 0x30, rng.choice([ctx.scratch(8), ctx.scratch(8), ctx.scratch(8), 0]))
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, pl)
    ctx.w32(pl + 0x58, rng.choice([0, 2, 0x800000, 0x800002, 0x10, rng.getrandbits(32)]))
    ctx.w32(pl + 0x64, prec)
    ctx.w32(prec + 0x30, rng.choice([0, 2, 8, 0xA, 0x10, 0x1A, rng.getrandbits(32)]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0x11, 0x11, 0x12, 0, rng.getrandbits(8)]))
    ctx.args[0] = obj
    ctx.args[1] = rng.choice([0x100, 0x100, 0x1FF, 0, 1, 0x200, 0x101, rng.getrandbits(16)])
    ctx.args[2] = rng.choice([0, 9, 10, 0x95, 0x96, 0x97, 0xFF, 0x1234, rng.getrandbits(8), rng.getrandbits(32)])
    ctx.args[3] = rng.getrandbits(32)
    ctx.rets['GetObjectTableByteForMessage'] = lambda m: m.rng.choice(GROUND_TILES) if m.rng.random() < 0.85 else m.rng.getrandbits(32)
    ctx.rets['GetMessageVerticalOffset'] = lambda m: h
    ctx.rets['IsEnemyDeadOrMissing'] = lambda m: m.rng.choice([1, 1, 0, 2, 0x10001, m.rng.getrandbits(32)])


SETUPS = {
    'DrawMapMarkers': minimap_markers,
    'DrawOverviewMap': minimap_cells,
    'SwingingObjectState': swing_object,
    'BigEnemyState': big_enemy,
    'CreateActorFromRecord': spawn_actor,
    'HandleRollActorMessage': host_roll_msg,
    'PlayerRollState': fsm_roll_move,
    'DrawEffects': draw_all,
    'DrawRotatingPartEffect': draw_part,
    'DrawShapePolygons': draw_part,
    'DrawMovingShapeEffect': draw_shape,
    'DrawEffectModel': draw_effect,
    'DrawEffectModelNoOffset': draw_effect,
    'StartEffect': spawn_effect,
    'HitByPlayerAttackState': fsm_attacked,
    'HandleRecordConditionMessage': host_cond,
    'HandleSetEnergyMessage': host_msg,
    'PlaceShapePoints': shape_points,
    'HandleCopyPositionMessage': host_msg,
    'HandleHitActorMessage': host_msg,
    'InitEffectTable': lambda ctx: None,
    'ResetActorRecordState': host_all,
    'HandleAddEnergyMessage': host_msg,
    'HandleSubEnergyMessage': host_msg,
    'HandleQueryRecordMessage': host_msg,
    'HitReactionEntryState': fsm_hit_check,
    'SetDeadSlotsToHitState': dead_queue,
    'SetAllObjectsDeadHitState': dead_all,
    'EmptyDebugFunc': delay_loop,
    'CallEmptyDebugFunc': record_args,
    'SetDebugObject': record_args,
    'WanderingState': fsm_wander,
    'StandingReactionState': fsm_stand,
    'StandingReactionStateA': fsm_stand,
    'StandingReactionStateB': fsm_stand,
    'StandingReactionStateC': fsm_stand,
    'SpecialMoveState': fsm_special,
    'SpecialMoveStateA': fsm_special,
    'SpecialMoveStateB': fsm_special,
    'StartMoveBy': fsm_move,
    'StartMovePlusZ': fsm_move,
    'StartMovePlusX': fsm_move,
    'StartMoveMinusX': fsm_move,
    'StartMoveMinusZ': fsm_move,
    'StartMovePlusZSecond': fsm_move,
    'StartMovePlusXSecond': fsm_move,
    'StartMoveMinusXSecond': fsm_move,
    'StartTurnOverTime': fsm_wrapper,
    'StartRollQuarterBackFast': fsm_wrapper,
    'StartRollQuarterFast': fsm_wrapper,
    'StartRollHalfFast': fsm_wrapper,
    'StartRollHalfSlow': fsm_wrapper,
    'StartRollHalfBackFast': fsm_wrapper,
    'StartRollHalfBackSlow': fsm_wrapper,
    'SinkAndRiseState': fsm_rise,
    'RiseAndSinkState': fsm_rise,
    'IsEffectEnabledByMode': mode_bits,
    'RollingObjectState': fsm_turn,
    'FallingObjectState': fsm_turn,
    'TwoPhaseState': fsm_roll,
    'StartRolling': fsm_roll,
    'PlayRollingSound': scene_flags,
    'RollingFollowState': fsm_roll,
    'RollingFollowStateEntry': fsm_roll,
    'CountdownState': fsm_countdown,
    'ShortCountdownState': fsm_wrapper,
    'PlayEffect12State': fsm_wrapper,
    'PlayEffect13State': fsm_wrapper,
    'PlayEffect11State': fsm_wrapper,
    'PlayEffect5State': fsm_wrapper,
    'PlayEffect4CState': fsm_wrapper,
    'PlayEffect1BState': fsm_wrapper,
    'StartRollQuarterBackSlow': fsm_wrapper,
    'SetRandomWaitTime': fsm_wait,
    'StartObjectMove': fsm_setup_move,
    'NearFocusEffectState': fsm_focus,
    'EffectBurstState': fsm_handler,
    'RandomDelayState': fsm_timer,
    'LongTimerState': fsm_timer,
    'ReactionEffectState': fsm_handler,
    'PlayEffect17State': fsm_handler,
    'ReleaseObjectState': fsm_handler,
    'PlayEffects40And42State': fsm_handler,
    'PlayEffect41State': fsm_handler,
    'ReactionLevelDurationState': fsm_level,
    'ApplyHeightOffsetEffects': fsm_effects,
    'MovingObjectProximityState': fsm_walk,
    'EffectDoneState': fsm_only,
    'PlayStoredEffectState': fsm_only,
    'ReleaseObjectEffectDoneState': fsm_only,
    'ClearEffectByteState': fsm_only,
    'HitReactionState': fsm_step,
    'ReactToHit': fsm_hit,
    'GetSlopeStepVector': slope_step,
    'UpdateActorGroundInteraction': ground,
    'CheckEdgeModelRecords': edge_hit,
    'IsOnSlopeCellKindA': on_slope,
    'IsOnSlopeCellKindB': on_slope,
    'IsOnSlopeCellKind': on_slope,
    'PlayEffectAtPosition': play_at,
    'PlayObjectRecordSound': lambda ctx: play_at(ctx, True),
    'GetCellSlopeByZ': slope,
    'GetCellSlopeByX': slope,
    'GetMessageVerticalOffset': msg_height,
    'GetMessageTargetHeight': msg_height2,
    'GetMessageOffset': msg_offset,
    'GetAreaSpawnKind': variant_type,
    'SetSceneSpawnKind': variant_type,
    'ChangeSpawnKindWithFade': set_area,
    'HandleSetTableByteMessage': msg_store,
    'HandleRequestMapSlotMessage': msg_load,
    'CountQueuedLoadSlots': queue_plain,
    'DrawLoaderDebugInfo': around_player,
    'DrawCellWordDebug': around_player,
    'DrawLevelDebugInfo': scene_ptr,
    'FindQueuedSlotForUnit': slot_find,
    'UnloadUnusedSlots': slot_cancel,
    'StartLoadingAroundCell': cell_load,
    'GetMapObjectAtPos': pos_lookup,
    'GetObjectRecordAtPos': pos_lookup,
    'GetObjectTableByteForMessage': pos_lookup,
}

STACK_ARGS = {'QueueTexturedQuad': {0: 0, 1: 8, 3: 3}, 'QueueSpriteQuad': {0: 0}, 'SetDrawArea': {1: 8}, 'SpawnProjectile': {2: 12}, 'GetGroundDistance': {2: 0}, 'MarkModelCells': {1: 0, 2: 8}, 'SetupModelPlacement': {1: 8}, 'LookupActorCell': {0: 0, 1: 8, 2: 0}, 'RegisterActorInCell': {0: 8}, 'PlayerRollState': {0: 8}, 'RotateVectorByAngles': {0: 6, 1: 6, 2: 0}, 'LookupActorCell': {2: 0, 1: 8}, 'SetupCameraFromActorAndJump': {2: 6, 3: 6}, 'DrawEffectModel': {0: [(0, 0x14), (0x1C, 0x0C), (0x30, 0x10), (0x3C, 6), (0x44, 2), (0x48, 4)]}, 'DrawEffectModelNoOffset': {0: [(0, 0x14), (0x1C, 0x0C), (0x30, 0x10), (0x3C, 6), (0x44, 2), (0x48, 4)]}, 'DrawMovingShapeEffect': {0: [(0, 0x14), (0x1C, 0x0C), (0x30, 0x10), (0x3C, 6), (0x44, 2), (0x48, 4)]}, 'DrawRotatingPartEffect': {0: [(0, 0x14), (0x1C, 0x0C), (0x30, 0x10), (0x3C, 6), (0x44, 2), (0x48, 4)]}, 'DrawShapePolygons': {0: [(0, 0x14), (0x1C, 0x0C), (0x30, 0x10), (0x3C, 6), (0x44, 2), (0x48, 4)]}, 'PlaceShapePoints': {0: 12}, 'DrawObjectShadow': {0: 12}, 'ApplyRotMatrix': {0: 6, 1: 0}, 'ReactToHit': {0: 8}, 'SetDeadSlotsToHitState': {0: 12}, 'StartMusic': {1: 0}, 'StartObjectMove': {1: 6}, 'FindObjectNearPoint': {2: 12}, 'MoveActorWithCollision': {3: 0}, 'MoveActorWithoutCollision': {3: 0}, 'StartObjectModelEffect': {3: 6}, 'StopSourceSound': {0: 12}, 'ApplyAreaDamage': {0: 8, 1: 12}, 'ApplyHit': {1: 8}, 'StopSourceSoundInSlot': {2: 2}, 'PlaySoundAtSource': {2: 2}, 'PlayEffectAtPosition': {0: 12}, 'StartObjectScript': {0: 12}, 'PlayObjectRecordSound': {0: 12}, 'CreateEffectEmitter': {0: 12}, 'PlaySoundAtPosition': {0: 12}, 'ApproxDistance3D': {1: 12}, 'FindObjectInBox': {0: 12}, 'UnloadUnusedSlots': {0: 20}, 'FindQueuedSlotForUnit': {2: 0}}
