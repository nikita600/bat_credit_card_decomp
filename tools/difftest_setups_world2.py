"""difftest setups for the second part of src/reimpl/text_80031BF0.c (slot queue walkers, cell loading).

Merged into SETUPS / STACK_ARGS by difftest_setups_world.py."""


def _world(ctx):
    from difftest_setups import _map_world
    return _map_world(ctx)


def _queue(ctx, n, classes=(0x1400, 0x1600, 0x1500, 0x1800), states=(0, 3, 1, 5)):
    """A slot queue D_800D2AB0 holding n linked slots with random class/state; returns (queue, slots)."""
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
    ctx.w32(ctx.sym['D_800D2AB0'], q)
    return q, slots


def variant_type(ctx):
    """func_80032CFC(type) / func_80032DB4(type): area variant 0..3."""
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))
    ctx.args[0] = rng.choice([0, 0x1A, 0x10, 0x11, 1, 0x1D, rng.getrandbits(16)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)
    ctx.rets['func_80032CFC'] = lambda m: m.rng.choice([0, 0x10, 0x11, 0x1D, 0x1A, m.rng.getrandbits(16)])


def set_area(ctx):
    """func_80032DDC(type)."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 0x1A, rng.getrandbits(32)])
    ctx.rets['func_8004A734'] = lambda m: m.rng.choice([2, 2, 0, 1, 3, 0x10002])


def msg_store(ctx):
    """func_80032E28(msg, slot): slot request with the object pointer at 0x10."""
    rng = ctx.rng
    msg, obj, req, slot = ctx.scratch(8), ctx.scratch(0x700), ctx.scratch(0x40), ctx.scratch(0x40)
    for i in range(8):
        ctx.w8(msg + i, rng.choice([rng.randrange(0, 12), rng.getrandbits(8)]))
    ctx.w32(slot + 0x38, req)
    ctx.w32(req + 0x10, rng.choice([0, obj, obj]))
    ctx.args[0], ctx.args[1] = msg, slot


def msg_load(ctx):
    """func_80032E68(msg)."""
    rng = ctx.rng
    msg, slot, req = ctx.scratch(8), ctx.scratch(0x40), ctx.scratch(0x40)
    for i in range(4):
        ctx.w8(msg + i, rng.getrandbits(8))
    ctx.w32(slot + 0x38, req)
    _queue(ctx, rng.randrange(0, 3))
    ctx.rets['func_8002F0A8'] = lambda m: 0 if m.rng.random() < 0.3 else slot
    ctx.args[0] = msg


def queue_plain(ctx):
    """func_80032EE0(): queue of 0..7 slots."""
    _queue(ctx, ctx.rng.randrange(0, 8))


def around_player(ctx):
    """func_80032F4C(level) / func_800330EC(level): player position and cell index (negative: low RAM)."""
    rng = ctx.rng
    lv = ctx.scratch(0x60)
    pick = lambda: (rng.choice([0, 1, 4, 5, 0x3B, 0x3C, 0x3F, rng.getrandbits(6)]) << 9) | rng.getrandbits(9) | (rng.getrandbits(8) << 15)
    ctx.w32(lv, pick())
    ctx.w32(lv + 8, pick())
    ctx.w16(lv + 0x28, (-rng.randrange(0x200, 0x600)) & 0xFFFF)
    ctx.w32(ctx.sym['D_800D2A94'], rng.choice([0, 0x400, 0xFFFFFFFF, rng.getrandbits(32)]))
    for i in range(0x700):
        ctx.w32(0x80010000 - 4 * 0x700 + 4 * i, rng.choice([0, 1 << 20, rng.getrandbits(32)]))
    ctx.rets['func_80032EE0'] = lambda m: m.rng.choice([0, 1, 3, 4, 5, 9])
    ctx.args[0] = lv


def scene_ptr(ctx):
    """func_800331D0(): scene kind and scene object."""
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 0xF, rng.getrandbits(8)]))
    scene = ctx.scratch(0x40)
    ctx.w32(scene + 0x38, ctx.scratch(0x60))
    ctx.w32(ctx.sym['D_800D26F8'], rng.choice([0, scene, scene]))


def slot_find(ctx):
    """func_80033224(key, class, &out): queue of slots with key bytes in the request."""
    rng = ctx.rng
    _queue(ctx, rng.randrange(0, 6))
    ctx.args[0] = rng.choice([0, 1, 2, 5, 0xF, 0xFF, -1, rng.getrandbits(32)]) & 0xFFFFFFFF
    ctx.args[1] = rng.choice([0x1400, 0x1600, 0x1500, 0x1400, 0x1600, rng.getrandbits(16)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    ctx.args[2] = ctx.scratch(16)


def slot_cancel(ctx):
    """func_80033300(keep): NULL-terminated array of some of the queued slots."""
    rng = ctx.rng
    q, slots = _queue(ctx, rng.randrange(0, 6), states=(0, 3, 0, 3, 1, 5))
    keep = ctx.scratch(0x30)
    mine = [s for s in slots if rng.random() < 0.4]
    for i, s in enumerate(mine):
        ctx.w32(keep + 4 * i, s)
    ctx.w32(keep + 4 * len(mine), 0)
    ctx.args[0] = keep
    ctx.rets['func_8003027C'] = lambda m: 0


def cell_load(ctx):
    """func_80033454(cell, queue): the map world around a cell with negative index."""
    rng = ctx.rng
    ctxs, slot, req = _world(ctx)
    ctx.args[0] = (-rng.randrange(0x100, 0x300)) & 0xFFFFFFFF
    ctx.args[1] = rng.getrandbits(32)
    ctx.rets['func_8003178C'] = lambda m: m.rng.choice([0, 0, slot])


def pos_lookup(ctx):
    """func_80033758 / func_800337C8 (x, z) and func_80033864 (msg, x, z)."""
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
    objs = ctx.sym['D_800791D8']
    ctx.rets['func_80033758'] = lambda m: m.rng.choice([0, objs, objs + 0x6A8 * 3])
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


SETUPS = {
    'func_80032CFC': variant_type,
    'func_80032DB4': variant_type,
    'func_80032DDC': set_area,
    'func_80032E28': msg_store,
    'func_80032E68': msg_load,
    'func_80032EE0': queue_plain,
    'func_80032F4C': around_player,
    'func_800330EC': around_player,
    'func_800331D0': scene_ptr,
    'func_80033224': slot_find,
    'func_80033300': slot_cancel,
    'func_80033454': cell_load,
    'func_80033758': pos_lookup,
    'func_800337C8': pos_lookup,
    'func_80033864': pos_lookup,
}

STACK_ARGS = {'func_80033300': {0: 20}, 'func_80033224': {2: 0}}
