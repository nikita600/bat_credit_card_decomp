"""difftest setups for src/reimpl/ovl2/*.c (OVERLAY2, the game overlay), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""

STACK_ARGS = {'MoveActorSimpleNonRotNonCollide': {0: 0x24}}


def cell_lookup(ctx):
    """func_80090448(actor): the actor stands in a cell of the map table at D_80010000 (words, low nibble = world object)."""
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    for off in range(0, 0x98, 4):
        ctx.w32(a + off, rng.getrandbits(32))
    cx, cz = rng.randrange(0, 6), rng.randrange(0, 4)
    x = (cx << 15) | rng.choice([0, 0x1FF, 0x200, 0x7FFF, rng.getrandbits(15)])
    z = (cz << 15) | rng.choice([0, 0x1FF, 0x200, 0x7FFF, rng.getrandbits(15)])
    idx = cx + (cz << 7)
    ctx.w32(a, x)
    ctx.w32(a + 8, z)
    ctx.w16(a + 0x28, rng.choice([idx, idx, 0xFFFF, rng.getrandbits(16)]))
    word = rng.choice([0, 1, 5, 7, 8, 0xE, 0xF]) | (rng.getrandbits(28) << 4)
    ctx.w32(0x80010000 + 4 * idx, word)
    base = ctx.sym['D_800791D8']
    for i in range(8):
        o = base + i * 0x6A8
        ctx.w16(o + 0x218, rng.choice([0, 1, 3, 8, 0x40, rng.getrandbits(16)]))
        ctx.w32(o + 0x22C, rng.choice([0x80100000, 0x80120000, rng.getrandbits(32) & 0x801FFFF8]))
    ctx.w32(a + 0x2C, rng.choice([0, base + rng.randrange(0, 8) * 0x6A8]))
    ctx.args[0] = a


def edge_push(ctx):
    """func_80091E60(out, pos): blocks of 512 units near the edge columns 0x1D..0x22 (also negative / wrapped coordinates)."""
    rng = ctx.rng
    out = ctx.hscratch(8)
    pos = ctx.hscratch(16)
    for i in range(2):
        blk = rng.choice([0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, rng.randrange(0, 64)]) | (rng.randrange(-3, 4) << 6)
        v = ((blk << 9) | rng.choice([0, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF
        ctx.w32(pos + 8 * i, v)
    ctx.w32(pos + 4, rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = out, pos


def actor_kind(ctx):
    """func_800926A0(actor, kind): kind indexes the 0x60 byte table D_800CF4E8; byte 0x26 of the entry may exceed 100."""
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    for off in range(0, 0x98, 4):
        ctx.w32(a + off, rng.getrandbits(32))
    kind = rng.randrange(0, 12)
    base = ctx.sym['D_800CF4E8'] + kind * 0x60
    for off in range(0, 0x60, 4):
        ctx.w32(base + off, rng.getrandbits(32))
    ctx.w8(base + 0x26, rng.choice([0, 99, 100, 101, 255, rng.getrandbits(8)]))
    ctx.args[0] = a
    ctx.args[1] = kind | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def model_height(ctx):
    """func_80090994(value): Models_GetEntry(6) returns a record whose halfword 0x1E is the height; mode bits in D_800D28C8."""
    rng = ctx.rng
    e = ctx.hscratch(0x28)
    ctx.w16(e + 0x1E, rng.choice([0, 1, 100, 0x7FFF, 0x8000, 0xFF00, rng.getrandbits(16)]))
    ctx.rets['Models_GetEntry'] = lambda m: e
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.args[0] = rng.choice([0, 100, 5000, -5000 & 0xFFFFFFFF, rng.getrandbits(32)])


def same_cell(ctx):
    """func_80091A40(unused, src, dst): positions often in the same block (x >> 15, z >> 15), sometimes differing by one."""
    rng = ctx.rng
    src, dst = ctx.hscratch(12), ctx.hscratch(12)
    for off in (0, 4, 8):
        ctx.w32(src + off, rng.getrandbits(32))
    for off in (0, 8):
        v = ctx.r32(src + off)
        d = rng.choice([0, 0, 0, 1, -1, 0x10000])
        v = ((v & 0xFFFF8000) + (d << 15) & 0xFFFFFFFF) | rng.getrandbits(15)
        ctx.w32(dst + off, v)
    ctx.w32(dst + 4, rng.getrandbits(32))
    ctx.args[1], ctx.args[2] = src, dst


SETUPS = {
    'func_800926A0': actor_kind,
    'func_80090994': model_height,
    'func_80091A40': same_cell,
    'func_80090448': cell_lookup,
    'func_80091E60': edge_push,
}
