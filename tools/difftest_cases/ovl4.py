"""difftest setups for src/reimpl/ovl4/ovl4_nostalga.c (OVERLAY4, the Galaxian clone), run with `difftest.py -m ovl4`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
The overlay keeps its game in NostalgiaGame (NostGame: two slot lists, flags, score, lives); every object is a slot
(next, prev, state at 0x32, flags at 0x36, data block at 0x38) whose data block is a NostObj.
"""

STACK_ARGS = {}
ONE_ = 4096

STATES = [3, 5, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0, 1, 2, 4]


def _coord(rng):
    """A position or speed in 1/16 pixel: mostly on screen (320 x 240 pixels), sometimes at an edge or outside."""
    return rng.choice([0, 0x10, 0xA00, 0xC80, 0xF00, 0xF10, 0x1400, 0x13F0, -1, -0x10, -0x400,
                       rng.randrange(0, 0x1400), rng.randrange(0, 0xF40), rng.getrandbits(32)])


def _obj(ctx):
    rng = ctx.rng
    o = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(o + off, rng.choice([0, 1, 2, 3, 0x20, 0x78, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.w32(o, _coord(rng))
    ctx.w32(o + 4, _coord(rng))
    ctx.w16(o + 0x18, rng.choice([0, 1, 0xFFFF, 0x20, 0xFFE0, rng.getrandbits(16)]))
    ctx.w16(o + 0x1A, rng.choice([0, 6, 8, 0x20, 0xFFFD, 0xFFF0, rng.getrandbits(16)]))
    for off in (0x3C, 0x40, 0x44):                  # a, b, c: counters, colours, message index
        ctx.w32(o + off, rng.choice([0, 1, 2, 3, 5, 6, 0x28, 0x29, 0x1D, 0x78, 0x100, 0xFFFFFFFF, rng.randrange(0, 0x120)]))
    return o


def _slot(ctx, kind=None, state=None):
    rng = ctx.rng
    s = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(s + off, 0)
    for i in range(9):                              # saved states
        ctx.w16(s + 0x0C + 2 * i, rng.choice(STATES))
    ctx.w16(s + 0x30, rng.choice([0, 0, 1, 2, 3, 8]))                      # sp: the stack of 9 entries stays in range
    ctx.w16(s + 0x32, rng.choice(STATES) if state is None else state)
    ctx.w16(s + 0x36, rng.choice([0, 1, 2, 3, 4, 5, 0x100 | rng.randrange(0, 6)]) if kind is None else kind)
    ctx.w32(s + 0x38, _obj(ctx))
    return s


def _list(ctx, slots):
    """A NostList with the given slots chained (head, tail, cursor, count)."""
    rng = ctx.rng
    lst = ctx.hscratch(0x10)
    for k, s in enumerate(slots):
        ctx.w32(s, slots[k + 1] if k + 1 < len(slots) else 0)
        ctx.w32(s + 4, slots[k - 1] if k else 0)
    ctx.w32(lst, slots[0] if slots else 0)
    ctx.w32(lst + 4, slots[-1] if slots else 0)
    ctx.w32(lst + 8, rng.choice(slots + [0]) if slots else 0)
    ctx.w32(lst + 12, len(slots))
    return lst


def _env(ctx):
    """The game, its lists, the primitive buffer and the allocation of new slots."""
    rng = ctx.rng
    g = ctx.hscratch(0x20)
    objs = _list(ctx, [_slot(ctx) for _ in range(rng.choice([0, 1, 2, 3, 5]))])
    stars = _list(ctx, [_slot(ctx, 0) for _ in range(rng.choice([0, 1, 3]))])
    ctx.w32(g, objs)
    ctx.w32(g + 4, stars)
    ctx.w32(g + 8, rng.choice([0, 1, 1, 0xFFFFFFFE]))                      # flags (bit 0 = messages freeze the game)
    ctx.w32(g + 0xC, rng.choice([0, 1, 19, 20, 39, 40, rng.randrange(0, 1000)]))
    ctx.w32(g + 0x10, rng.choice([0, 0, 1]))
    ctx.w32(g + 0x14, rng.choice([0, 100, 9900, 99999, rng.getrandbits(20)]))
    ctx.w32(g + 0x18, rng.choice([0, 100, 99999, rng.getrandbits(20)]))
    ctx.w32(g + 0x1C, rng.choice([-1, 0, 1, 2, 3]) & 0xFFFFFFFF)
    ctx.w32(ctx.sym['NostalgiaGame'], g)
    buf = ctx.hscratch(0x400)                      # primitive buffer; sometimes (nearly) full
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], buf)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], buf + rng.choice([0x20, 0x98, 0xA0, 0x300, 0x400, 0x400, 0x400]))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 1, 7, 255]))
    fresh = [_slot(ctx) for _ in range(3)]
    ctx.rets['AllocFileSlot'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice(fresh)
    blocks = [ctx.hscratch(0x40) for _ in range(3)]
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice(blocks)
    lists = [_list(ctx, []) for _ in range(2)]
    ctx.rets['AllocSlotList'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice(lists)
    tex = ctx.hscratch(0x40)                        # texture record read by the sprite drawer
    for off in range(0, 0x40, 4):
        ctx.w32(tex + off, rng.choice([0, 0x10, 0x40, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.rets['GetTextureOffset'] = lambda m: tex
    return g


def slot_fn(ctx):
    """func(slot): a state function of one object."""
    _env(ctx)
    ctx.args[0] = _slot(ctx)


def collide(ctx):
    """CheckSlotCollisions(slot, pos): `pos` is the slot's data block."""
    _env(ctx)
    s = _slot(ctx, ctx.rng.choice([1, 2, 3]))
    ctx.args[0] = s
    ctx.args[1] = ctx.r32(s + 0x38)


def hit(ctx):
    _env(ctx)
    ctx.args[0] = _slot(ctx)
    ctx.args[1] = _slot(ctx)


def box(ctx):
    """IsWithinBox(a, b, w, h): w and h are u16 (the caller passes them extended)."""
    rng = ctx.rng
    a, b = _obj(ctx), _obj(ctx)
    if rng.random() < 0.6:                          # close objects, so that the limits are reached
        ctx.w32(b, (ctx.r32(a) + rng.choice([0, 0x9F, 0xA0, 0xA1, -0xA0, -0x9F, 0x7F, 0x80, rng.randrange(-0x120, 0x120)])) & 0xFFFFFFFF)
        ctx.w32(b + 4, (ctx.r32(a + 4) + rng.choice([0, 0x7F, 0x80, 0x81, -0x80, -0x7F, rng.randrange(-0x120, 0x120)])) & 0xFFFFFFFF)
    ctx.args[0], ctx.args[1] = a, b
    ctx.args[2] = rng.choice([8, 10, 0x10, 0x11, 0, 1, rng.getrandbits(16)])
    ctx.args[3] = rng.choice([8, 10, 0x10, 0x11, 0, 1, rng.getrandbits(16)])


def sprite(ctx):
    """DrawNostalgiaSprite(pos, frame, scaleX, scaleY): frame and the scales are u16."""
    rng = ctx.rng
    _env(ctx)
    ctx.args[0] = _obj(ctx)
    ctx.args[1] = rng.choice([0, 1, 0x19, 0x37, 0x38, 0x3F, rng.getrandbits(8)])
    ctx.args[2] = rng.choice([0, ONE_, ONE_ * 2 // 3, ONE_ * 3 // 2, ONE_ * 2, rng.getrandbits(16)])
    ctx.args[3] = rng.choice([0, ONE_, ONE_ * 2 // 3, ONE_ * 3 // 2, ONE_ * 2, rng.getrandbits(16)])


def text(ctx):
    ctx.args[0] = ctx.scratch(32)
    ctx.wbytes(ctx.args[0], b'READY !!\0')


SETUPS = {
    'IsWithinBox': box,
    'ResolveHit': hit,
    'CheckSlotCollisions': collide,
    'StarState': slot_fn,
    'BulletState': slot_fn,
    'ExplosionState': slot_fn,
    'EnemyUfoState': slot_fn,
    'PlayerShipState': slot_fn,
    'DrawNostalgiaHud': lambda ctx: _env(ctx),
    'InitNostalgia': lambda ctx: _env(ctx),
    'ExitNostalgia': lambda ctx: _env(ctx),
    'UpdateNostalgia': lambda ctx: _env(ctx),
    'DrawCentredLine': text,
    'DrawNostalgiaSprite': sprite,
}
