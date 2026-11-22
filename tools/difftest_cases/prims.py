"""difftest setups for src/reimpl/text_8002A160.c (primitive builders, ground shadows, memory card events).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _pool(ctx):
    """The primitive pool PrimitiveBufferCursor..PrimitiveBufferEnd (with sizes at the room checks' boundaries), the ordering table
    CurrentOrderingTable and the primitive counter."""
    rng = ctx.rng
    pool, ot = ctx.hscratch(0x600), ctx.hscratch(0x1010)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], pool)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], pool + rng.choice([0x80, 0x98, 0x99, 0x9C, 0x9D, 0xA0, 0xA4, 0xA5, 0xA8, 0xA9, 0xAC, 0xAD, 0x500, 0x500]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ot, rng.getrandbits(32))
    ctx.w32(ot + 0xFFC, rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 1, 7, rng.getrandbits(32)]))
    return pool, ot


def _tex(ctx):
    """A texture rectangle: u/v corners (the right/lower ones mostly larger), clut and texture page."""
    rng = ctx.rng
    t = ctx.hscratch(0x10)
    for off in range(0x10):
        ctx.w8(t + off, rng.getrandbits(8))
    if rng.random() < 0.8:
        u0, v0 = rng.randrange(0, 0x80), rng.randrange(0, 0x80)
        ctx.w8(t, u0)
        ctx.w8(t + 1, v0)
        ctx.w8(t + 4, u0 + rng.randrange(1, 0x7F))
        ctx.w8(t + 5, v0)
        ctx.w8(t + 8, u0)
        ctx.w8(t + 9, v0 + rng.randrange(1, 0x7F))
        ctx.w8(t + 0xC, u0 + rng.randrange(1, 0x7F))
        ctx.w8(t + 0xD, v0 + rng.randrange(1, 0x7F))
    return t


def _rgb(ctx, n=3):
    p = ctx.hscratch(0x10)
    for k in range(0x10):
        ctx.w8(p + k, ctx.rng.getrandbits(8))
    return p


def _xy(ctx):
    rng = ctx.rng
    return rng.choice([0, 1, -1, 100, 0x7FFF, -0x8000, 0x12345, rng.randrange(-300, 300), rng.getrandbits(32)]) & 0xffffffff


def _rect(ctx):
    rng = ctx.rng
    r = ctx.hscratch(8)
    for off in (0, 2, 4, 6):
        ctx.w16(r + off, rng.choice([0, 1, 0x20, 0x100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    return r


FLAGS = [0, 1, 0x800, 0x2000, 0x4000, 0x6000, 0x6800, 0x4801, 0x2801, 0x6801]


def sprite_now(ctx):
    """DrawTexturedSprite(x, y, t, rgb, now)."""
    rng = ctx.rng
    _pool(ctx)
    ctx.args[0], ctx.args[1] = _xy(ctx), _xy(ctx)
    ctx.args[2], ctx.args[3] = _tex(ctx), _rgb(ctx)
    ctx.args[4] = rng.choice([0, 0, 1, 0x10000, rng.getrandbits(16)])


def sprite_call(ctx):
    """DrawTexturedSpriteFlagged / ACA4 / ACD8: wrappers around DrawTexturedSprite (a stub)."""
    ctx.args[0], ctx.args[1] = _xy(ctx), _xy(ctx)
    ctx.rets['DrawTexturedSprite'] = lambda m: m.rng.getrandbits(32)


def sprite_out(ctx):
    """QueueSpriteQuad(out, x, y, t, rgb)."""
    _pool(ctx)
    ctx.args[0] = ctx.hscratch(8)
    ctx.args[1], ctx.args[2] = _xy(ctx), _xy(ctx)
    ctx.args[3], ctx.args[4] = _tex(ctx), _rgb(ctx)


def quad_flags(ctx):
    """QueueTexturedQuad(out, r, t, rgb, flags)."""
    rng = ctx.rng
    _pool(ctx)
    ctx.args[0], ctx.args[1] = ctx.hscratch(8), _rect(ctx)
    ctx.args[2], ctx.args[3] = _tex(ctx), _rgb(ctx)
    ctx.args[4] = rng.choice(FLAGS + [rng.getrandbits(32)])


def sprite_tpage(ctx):
    """QueueSpriteWithPageChange(out, x, y, t, rgb)."""
    _pool(ctx)
    ctx.args[0] = ctx.hscratch(8)
    ctx.args[1], ctx.args[2] = _xy(ctx), _xy(ctx)
    ctx.args[3], ctx.args[4] = _tex(ctx), _rgb(ctx)


def flat_quad(ctx):
    """QueueFlatQuad(out, r, rgb, flags)."""
    rng = ctx.rng
    _pool(ctx)
    ctx.args[0], ctx.args[1], ctx.args[2] = ctx.hscratch(8), _rect(ctx), _rgb(ctx)
    ctx.args[3] = rng.choice(FLAGS + [rng.getrandbits(32)])


def tex_flip(ctx):
    """QueueTexturedQuadAt(out, x, y, t, rgb, flags)."""
    rng = ctx.rng
    _pool(ctx)
    ctx.args[0] = ctx.hscratch(8)
    ctx.args[1], ctx.args[2] = _xy(ctx), _xy(ctx)
    ctx.args[3], ctx.args[4] = _tex(ctx), _rgb(ctx)
    ctx.args[5] = rng.choice(FLAGS + [rng.getrandbits(32)])


def tex_scaled(ctx):
    """QueueScaledTexturedQuad(x, y, t, shade, scale): no room check, so the pool must be roomy."""
    rng = ctx.rng
    _pool(ctx)
    ctx.args[0], ctx.args[1] = _xy(ctx), _xy(ctx)
    ctx.args[2] = _tex(ctx)
    ctx.args[3] = rng.getrandbits(32)
    ctx.args[4] = rng.choice([0x1000, 0x800, 0, 1, -1, 0x8000, 0x18000, rng.getrandbits(32)]) & 0xffffffff


def gouraud(ctx):
    """QueueGouraudQuadColours(r, rgb4) / QueueGouraudQuad(r, rgb4, flags)."""
    rng = ctx.rng
    _pool(ctx)
    ctx.args[0], ctx.args[1] = _rect(ctx), _rgb(ctx)
    if len(ctx.args) > 2:
        ctx.args[2] = rng.choice(FLAGS + [rng.getrandbits(32)])
    slot = ctx.hscratch(0x20)
    ctx.w16(slot + 6, rng.getrandbits(16))
    ctx.rets['GetTextureOffset'] = lambda m: slot


def memcard(ctx):
    rng = ctx.rng
    for s in ('CardHwEvent0', 'CardHwEvent1', 'CardHwEvent2', 'CardHwEvent3', 'CardSwEvent0', 'CardSwEvent1', 'CardSwEvent2', 'CardSwEvent3'):
        ctx.w32(ctx.sym[s], rng.getrandbits(32))
    ctx.rets['OpenEvent'] = lambda m: m.rng.getrandbits(32)


KINDS = [0x86, 0x2A, 0x0A, 0x11, 0x51, 0x4A, 0x6A, 0xAA, 0x8C, 0x8A, 0x91, 0xD1, 0xCA, 0xEA,
         0x00, 0x01, 0x09, 0x0B, 0x10, 0x12, 0x29, 0x2B, 0x49, 0x4B, 0x50, 0x52, 0x69, 0x6B, 0x85, 0x87, 0x89, 0x8B, 0x8D, 0x90, 0x92,
         0xA9, 0xAB, 0xC9, 0xCB, 0xD0, 0xD2, 0xE9, 0xEB, 0xFF]


def _object(ctx):
    """An object with the pointers at 0x2C / 0x30 (a table and a record with a byte at 6), position and angle."""
    rng = ctx.rng
    o, rec, tab = ctx.hscratch(0x40), ctx.hscratch(0x20), ctx.hscratch(0x200)
    for off in range(0, 0x40, 4):
        ctx.w32(o + off, rng.choice([0, rng.getrandbits(32), rng.randrange(0, 0x2000)]))
    ctx.w32(o + 0x30, rng.choice([0, rec, rec, rec]))
    ctx.w32(o + 0x2C, rng.choice([0, tab, tab, tab]))
    ctx.w16(o + 0x12, rng.getrandbits(16))
    ctx.w8(rec + 6, rng.randrange(0, 8))
    for off in range(0x20, 0x40):
        ctx.w8(tab + off, rng.choice([0, 1, 0x40, 0x7F, 0xFF, rng.getrandbits(8)]))
    slot = ctx.hscratch(0x200)
    ctx.w16(slot + 0x16A, rng.getrandbits(16))
    ctx.rets['GetTextureOffset'] = lambda m: slot
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.choice([0, 100, -100, 0x1000, m.rng.getrandbits(32)])
    return o


def shadow(ctx):
    """DrawObjectShadow(who, shape)."""
    rng = ctx.rng
    o = _object(ctx)
    shape = ctx.hscratch(0x1140)
    for off in (0x1118, 0x1120, 0x1128, 0x1130):
        ctx.w32(shape + off, rng.choice([0, 100, 0x1000, 0xFFFFFF00, rng.getrandbits(32)]))
    ctx.args[0], ctx.args[1] = o, shape
    if rng.random() < 0.5:        # the size clamp: 0x100 - ((y - height) >> 3) right at 0x10
        height = rng.choice([0, 100, 0x1000, 0xFFFFFF00])
        ctx.w32(o + 4, (height + 0xF0 * 8 + rng.randrange(-9, 9)) & 0xffffffff)
        ctx.rets['GetMessageVerticalOffset'] = lambda m: height
    ctx.rets['GetObjectTableByteForMessage'] = lambda m: m.rng.choice(KINDS)


def shadow_pos(ctx):
    """DrawShadowQuad(who, pos, size, rgb)."""
    rng = ctx.rng
    o = _object(ctx)
    pos = ctx.hscratch(0x10)
    for off in (0, 4, 8):
        ctx.w32(pos + off, rng.choice([0, 100, 0xFFFFFF00, rng.getrandbits(32)]))
    ctx.args[0], ctx.args[1] = o, pos
    ctx.args[2] = rng.choice([0, 0x10, 0x8000, 0x10000, rng.getrandbits(32)])
    ctx.args[3] = _rgb(ctx)
    ctx.rets['GetObjectTableByteForMessage'] = lambda m: m.rng.choice(KINDS)


SETUPS = {
    'DrawTexturedSprite': sprite_now,
    'DrawTexturedSpriteFlagged': sprite_call,
    'DrawTexturedSpritePlain': sprite_call,
    'DrawTexturedSpriteDefaultColour': sprite_call,
    'QueueSpriteQuad': sprite_out,
    'QueueTexturedQuad': quad_flags,
    'QueueSpriteWithPageChange': sprite_tpage,
    'QueueFlatQuad': flat_quad,
    'QueueTexturedQuadAt': tex_flip,
    'QueueScaledTexturedQuad': tex_scaled,
    'QueueGouraudQuadColours': gouraud,
    'QueueGouraudQuad': gouraud,
    'OpenMemoryCardEvents': memcard,
    'DrawObjectShadow': shadow,
    'DrawShadowQuad': shadow_pos,
}

STACK_ARGS = {'DrawPerspectiveSprite': {0: 0, 1: 12, 2: 3, 7: 6}, 'QueueSpriteWithPageChange': {0: 0}, 'QueueTexturedQuadAt': {0: 0}}
