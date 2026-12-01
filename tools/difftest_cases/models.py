"""difftest setups for src/reimpl/text_8003B1C0.c (model records, effect spawn helpers, model file slot function).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _models(ctx, ids, nent=6, flags=None, unk=None):
    """The model list: slots maps each id to an index of the entry table; some entries are empty.
    Returns the list of entry record addresses (0 = none) by index."""
    rng = ctx.rng
    slots = ctx.hscratch(0x10000)
    table = ctx.hscratch(4 * nent)
    ents = []
    for i in range(nent):
        if rng.random() < 0.2:
            ents.append(0)
            continue
        e = ctx.hscratch(0x40)
        for off in range(0, 0x28, 4):
            ctx.w32(e + off, rng.choice([0, rng.getrandbits(32), 0x80062000 + (rng.getrandbits(14) << 2)]))
        ctx.w8(e, rng.choice([0, 1, 2, 3, 0x40, rng.getrandbits(8)]) if flags is None else flags)
        ctx.w32(e + 8, rng.choice([0, ctx.hscratch(0x80), ctx.hscratch(0x80)]))
        ctx.w32(e + 0xC, rng.choice([0, 0, ctx.hscratch(0x40)]) if unk is None else unk)
        ents.append(e)
    for i, e in enumerate(ents):
        ctx.w32(table + 4 * i, e)
    for i in ids:
        ctx.w8(slots + (i & 0xFFFF), rng.randrange(0, nent))
    ctx.w32(ctx.sym['ModelList'] + 4, slots)
    ctx.w32(ctx.sym['ModelEntryTable'], table)
    return ents


def _id(ctx):
    rng = ctx.rng
    return rng.choice([rng.randrange(0, 0x70), rng.randrange(0, 0x70), 0x20, 0x21, 0x3F, 0x40, 0x5F, rng.getrandbits(16)])


def load_mcd(ctx):
    rng = ctx.rng
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 1, 2, rng.getrandbits(8)]))
    ctx.args[0] = rng.choice([0, 1, 0x10, 0x11, 0x12, 0xF, 2, 0x10000, 0x10010, rng.getrandbits(16), rng.getrandbits(32)])
    ctx.rets['NextModelGeneration'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['LoadModelsSubFile'] = lambda m: m.rng.getrandbits(32)


def release(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0xFF, 0xFE, 0, 1, 0x12, 0x100FE, 0x100FF, rng.getrandbits(16), rng.getrandbits(32)])
    for s in ('ModelFileA', 'ModelFileB'):
        ctx.w32(ctx.sym[s], rng.choice([0, 0, ctx.hscratch(16)]))
    ctx.w32(ctx.sym['LevelModelGeneration'], rng.getrandbits(32))


def entry_arg(ctx):
    """GetModelData(id) / ModifyModelFlags(id, clear, set)."""
    rng = ctx.rng
    i = _id(ctx)
    _models(ctx, [i])
    ctx.args[0] = i | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)
    if len(ctx.args) > 2:
        ctx.args[1] = rng.choice([0, 0xFFFF, 0xFFFFFFFF, rng.getrandbits(32), 0x10000, 1 << rng.randrange(0, 16)])
        ctx.args[2] = rng.choice([0, 0xFFFF, rng.getrandbits(32), 0x10000, 1 << rng.randrange(0, 16)])


def _rec(ctx):
    rec = ctx.hscratch(0x40)
    ctx.rets['StartEffect'] = lambda m: 0 if m.rng.random() < 0.2 else rec
    return rec


def _obj(ctx, size=0x100):
    rng = ctx.rng
    o = ctx.hscratch(size)
    for off in range(0, size, 4):
        ctx.w32(o + off, rng.choice([0, rng.getrandbits(32), rng.randrange(0, 0x400)]))
    return o


def spawn_plain(ctx):
    """StartModelEffect / StartModelEffectThunk: just pass the kind on."""
    _rec(ctx)


def offset_rec(ctx):
    """SetEffectOffset(rec, obj): obj->0x34 is a record with a halfword at 0x20."""
    rng = ctx.rng
    rec, obj, r = ctx.hscratch(0x40), _obj(ctx), ctx.hscratch(0x40)
    ctx.w32(obj + 0x34, r)
    ctx.w16(r + 0x20, rng.choice([0, 1, 5, 6, 7, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.args[0], ctx.args[1] = rec, obj


def spawn_obj(ctx):
    """StartRotatingPartEffect(who, obj, kind, unused, arg5)."""
    rng = ctx.rng
    rec, obj, r = _rec(ctx), _obj(ctx), ctx.hscratch(0x40)
    ctx.w32(obj + 0x34, r)
    ctx.w16(r + 0x20, rng.choice([0, 7, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.args[1] = obj
    ctx.args[2] = rng.choice([5, 5, 5, 4, 0x10005, rng.getrandbits(16), rng.getrandbits(32)])
    ctx.args[4] = rng.getrandbits(32)
    ctx.rets['GetStartVariant'] = lambda m: m.rng.getrandbits(32)
    for off in range(0, 0x30, 4):
        ctx.w32(rec + off, rng.getrandbits(32))


def draw_model(ctx):
    """DrawModelAtScreenPos(x, y, id, matrix, buf, flag)."""
    rng = ctx.rng
    i = _id(ctx)
    _models(ctx, [i], unk=rng.choice([0, 0, ctx.hscratch(0x40)]))
    # the scene object chain CurrentScene -> +0x38 -> +0x2C -> +0x228 -> words at 0x28
    scene, lvl, area, arr = ctx.hscratch(0x40), ctx.hscratch(0x40), ctx.hscratch(0x240), ctx.hscratch(0x60)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, lvl)
    ctx.w32(lvl + 0x2C, rng.choice([0, area, area]))
    ctx.w32(area + 0x228, arr)
    for k in range(0, 0x50, 4):
        ctx.w32(arr + k, rng.getrandbits(32))
    ctx.args[0] = rng.choice([0, 0x50, 0xFFFF8000, 0x12345678, rng.getrandbits(32)])
    ctx.args[1] = rng.choice([0, 0x60, 0x7FFF, 0x12348000, rng.getrandbits(32)])
    ctx.args[2] = i
    ctx.args[4] = rng.choice([0, 0, ctx.hscratch(0x40)])
    ctx.args[5] = rng.choice([0x40, 0x40, 0, 0x10, rng.getrandbits(32)])
    ctx.rets['BlendGlobalLights'] = lambda m: m.rng.getrandbits(32)
    # no stack garbage: the two builds put the request at different places
    sp = 0x801F0000 - 0x100
    ctx.wbytes(sp - 0x200, bytes(0x200))


def spawn_who(ctx):
    """StartShapeEffect(who, arg)."""
    rng = ctx.rng
    who = _obj(ctx, 0x700)
    ctx.w16(who + 0x658, rng.choice([0, 0, 1, 0x100, rng.getrandbits(16)]))
    ctx.args[0] = who
    _rec(ctx)


def spawn_far(ctx):
    """SpawnMovingShapeEffect(mo, pos, kind, a3, a4, a5)."""
    rng = ctx.rng
    kinds = [0x20, 0x21, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x30, 0x31, 0x3F, 0x1F, 0x40, 0x41, 0x4A, 0x49, 0x4C, 0x50, 0x2F]
    k = rng.choice(kinds + [rng.getrandbits(16)])
    _models(ctx, [k, k & 0xFFFF], nent=4)
    for j in (0x20, 0x21, 0x29, 0x2C, 0x30, 0x40, 0x49, 0x4C, 0x50):
        if rng.random() < 0.3:
            ctx.w8(ctx.r32(ctx.sym['ModelList'] + 4) + j, rng.randrange(0, 4))
    pos = ctx.hscratch(0x10)
    for off in (0, 4, 8):
        ctx.w32(pos + off, rng.choice([0, 0x100, 0xFFFFFF00, rng.getrandbits(20), rng.getrandbits(32)]))
    ctx.args[1] = pos
    ctx.args[2] = k | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    _rec(ctx)


def spawn_fsm(ctx):
    """StartObjectModelEffect(f, obj, obj2, pos)."""
    rng = ctx.rng
    f, obj, r, pos = _obj(ctx, 0x40), _obj(ctx, 0x60), ctx.hscratch(0x20), ctx.hscratch(8)
    ctx.w16(f + 0x32, rng.choice([0x10, 0x10, 0x11, 0, rng.getrandbits(16)]))
    ctx.w32(obj + 0x34, rng.choice([0, r, r, r]))
    ctx.w8(r + 8, rng.choice([0x58, 0x59, 0x5A, 0x5B, 0x63, 0x64, 0, 0x57, rng.getrandbits(8)]))
    ctx.w8(r + 9, rng.choice([0x10, 0, 0xEF, rng.getrandbits(8)]))
    ctx.w8(r + 0x11, rng.choice([0xFF, 0xFE, 0, 3, 0x80, rng.getrandbits(8)]))
    ctx.w16(obj + 0x3E, rng.choice([0, 0x800, 0x1001, 0xFFFF, rng.getrandbits(16)]))
    ctx.args[0], ctx.args[1] = f, obj
    ctx.args[3] = rng.choice([0, pos, pos])
    _rec(ctx)


def footprint(ctx, big=True):
    """A model record `a` with the footprint size/offset halfwords and an object `obj` with a position and angle."""
    rng = ctx.rng
    a, obj = ctx.hscratch(0x40), ctx.hscratch(0x20)
    sizes = [0, 0x100, 0x200, 0x201, 0x300, 0x400, 0x7FF, rng.randrange(0, 0x1000), -0x100, -0x1FF, rng.randrange(-0x800, 0x800)]
    for off in (0x1C, 0x20, 0x22, 0x26):
        ctx.w16(a + off, rng.choice(sizes) if big else rng.choice([0, 0x100, 0x200, 0x300, 0x400, 0x500]))
    ctx.w32(obj, rng.choice([0, 0x1234, 0xFFFFF000, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.w32(obj + 8, rng.choice([0, 0x4321, 0xFFFFF000, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.w16(obj + 0x12, rng.choice([0, 0x200, 0x400, 0x600, 0x800, 0xA00, 0xC00, 0xE00, 0x1FF, 0x3FF, 0x7FFF, 0x8000, 0xFE00, rng.getrandbits(16)]))
    return a, obj


def rotate(ctx):
    """RotateModelRect(a, obj, out16, out32)."""
    a, obj = footprint(ctx)
    ctx.args[0], ctx.args[1] = a, obj
    ctx.args[2], ctx.args[3] = ctx.hscratch(8), ctx.hscratch(0x10)


def mark_cells(ctx):
    """MarkModelCells(model, cell, obj, a): the footprint of the model's record is walked cell by cell."""
    rng = ctx.rng
    i = _id(ctx)
    ents = _models(ctx, [i])
    _, obj = footprint(ctx, big=False)
    for e in ents:
        if e:
            for off in (0x1C, 0x20, 0x22, 0x26):
                ctx.w16(e + off, rng.choice([0, 0x100, 0x200, 0x300, 0x400, 0x500, 0x1FF, 0x401]))
    cell = ctx.hscratch(8)
    cells = [ctx.hscratch(8) for _ in range(4)]
    ctx.rets['GetObjectRecordAtPos'] = lambda m: 0 if m.rng.random() < 0.3 else m.rng.choice(cells)
    ctx.args[0] = i
    ctx.args[1] = rng.choice([0, cell, cell])
    ctx.args[2] = obj
    ctx.args[3] = rng.choice([0, 0, 0, 1, 0x10000, 0x10001, rng.getrandbits(32)])


def remap(ctx):
    """PackModelHalfwords(entry, obj): the table of the entry's data is rewritten against the size table of the object's model."""
    rng = ctx.rng
    ent, obj, tab, data = ctx.hscratch(0x40), ctx.hscratch(0x20), ctx.hscratch(0x100), ctx.hscratch(0x80)
    ctx.w8(ent, rng.choice([0, 0, 0, 1, 2, rng.getrandbits(8)]))
    ctx.w32(ent + 8, data)
    n = rng.randrange(1, 5)
    for k in range(n):
        ctx.w16(data + 8 + 12 * k, rng.choice([0, 5, 0x100, 0x1FFF, 0xFFFF, rng.getrandbits(16)]))
        ctx.w8(data + 0xA + 12 * k, 0x80 | rng.getrandbits(7) if k == n - 1 else rng.getrandbits(7))
    sizes = sorted(rng.randrange(1, 0x2000) for _ in range(6))
    for k in range(24):
        ctx.w16(tab + 0x6E + 4 * k, sizes[k] if k < 6 and rng.random() < 0.9 else 0xFFFF)
    ctx.w32(obj + 4, tab)
    ctx.args[0], ctx.args[1] = ent, rng.choice([0, obj, obj, obj])


def load_entry(ctx):
    """SetupModelPlacement(model, obj): GetModelEntry / GetModelData are stubs, so the setup decides what they return."""
    rng = ctx.rng
    ent = ctx.hscratch(0x40)
    ctx.w8(ent, rng.choice([0, 0, 1, 2, rng.getrandbits(8)]))
    ctx.rets['GetModelEntry'] = lambda m: 0 if m.rng.random() < 0.15 else ent
    ctx.rets['GetModelData'] = lambda m: 0 if m.rng.random() < 0.5 else 0x80070000
    obj, w = ctx.hscratch(0x40), ctx.hscratch(0x240)
    ctx.w32(obj + 0x2C, rng.choice([0, w, w]))
    ctx.w32(w + 0x228, rng.getrandbits(32))
    ctx.args[0] = rng.choice([rng.getrandbits(16), 0x10000 | rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, obj, obj, obj])


def slot_fn(ctx):
    """ModelLoadTask(slot): states 3 and 5 of the model file slot."""
    rng = ctx.rng
    slot, req = ctx.hscratch(0x40), ctx.hscratch(0x40)
    ctx.w16(slot + 0x32, rng.choice([3, 3, 5, 5, 0, 1, 4, rng.getrandbits(16)]))
    ctx.w32(slot + 8, rng.getrandbits(32))
    ctx.w32(slot + 0x38, req)
    ctx.w32(req + 4, rng.getrandbits(32))
    ctx.w32(req + 8, rng.choice([0, 0x01, 0x80, 0xFF, 0x7F, rng.getrandbits(32)]))
    ctx.w32(req + 0x14, rng.choice([0, 0, ctx.cb('FileSlotFn'), rng.getrandbits(32)]))
    ctx.w32(req + 0x18, rng.getrandbits(32))
    ctx.w32(req + 0x1C, rng.choice([0, ctx.cb('FileSlotFn'), ctx.cb('FileSlotFn')]))
    ctx.args[0] = slot
    ctx.rets['FileReqFn'] = lambda m: m.rng.choice([2, 2, 0, 1, 0x10002, 0xFFFF, 0x8002, m.rng.getrandbits(32)])
    ctx.rets['LoadAssetFromCd'] = lambda m: m.rng.choice([0, 0, 1, 0xFFFF, m.rng.getrandbits(16)])


SETUPS = {
    'LoadMcdModels': load_mcd,
    'ReleaseSceneModels': release,
    'GetModelData': entry_arg,
    'ModifyModelFlags': entry_arg,
    'StartModelEffect': spawn_plain,
    'SetEffectOffset': offset_rec,
    'StartRotatingPartEffect': spawn_obj,
    'StartModelEffectThunk': spawn_plain,
    'DrawModelAtScreenPos': draw_model,
    'StartShapeEffect': spawn_who,
    'SpawnMovingShapeEffect': spawn_far,
    'StartObjectModelEffect': spawn_fsm,
    'RotateModelRect': rotate,
    'MarkModelCells': mark_cells,
    'PackModelHalfwords': remap,
    'SetupModelPlacement': load_entry,
    'ModelLoadTask': slot_fn,
}

STACK_ARGS = {}
