"""difftest setups for src/reimpl/ovl2/ovl2_batcomp.c (quad picture drawer DrawModelAsPicture), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
STACK_ARGS = {}


def picture(ctx):
    """A model entry with 1..4 quad records (vertex indices, texture record, flag bytes), a primitive buffer and an ordering
    table with room above and below the slot that the depth value selects."""
    rng = ctx.rng
    nv, nt = 16, 6
    nrec = rng.choice([1, 1, 2, 3, 4])
    ent = ctx.hscratch(0x40)
    recs = ctx.hscratch(12 * nrec)
    tab = ctx.hscratch(16 * nt)
    verts = ctx.hscratch(4 * nv)
    arr5 = ctx.hscratch(2 * nv)
    for k in range(nrec):
        o = recs + 12 * k
        for j in range(4):
            ctx.w16(o + 2 * j, rng.randrange(nv))
        ctx.w16(o + 8, rng.randrange(nt))
        last = 0x80 if k == nrec - 1 else 0
        ctx.w8(o + 0xA, last | rng.getrandbits(7))
        ctx.w8(o + 0xB, rng.choice([0, 0, 1, 2, 2, 3, rng.getrandbits(8)]))
        ctx.w16(o + 6, rng.randrange(nv))
    for k in range(0, 16 * nt, 4):
        ctx.w32(tab + k, rng.choice([0, 0x00FF0000, rng.getrandbits(32), rng.getrandbits(32)]))
    for i in range(nv):
        ctx.w16(verts + 4 * i, rng.getrandbits(16) if rng.random() < 0.2 else rng.randrange(0, 0x800) - 0x400)
        ctx.w16(verts + 4 * i + 2, rng.randrange(0, 0x800) - 0x400)
        ctx.w16(arr5 + 2 * i, rng.randrange(0, 0x1800) - 0x400)
    ctx.w32(ent + 0x08, recs)
    ctx.w32(ent + 0x0C, rng.choice([tab, tab, tab, tab, 0]))
    ctx.w32(ent + 0x10, verts)
    ctx.w32(ent + 0x14, arr5)
    for k in range(6):
        ctx.w16(ent + 0x1C + 2 * k, rng.randrange(0, 0x400) - 0x200)
    ctx.rets['GetModelEntry'] = lambda m, v=rng.choice([ent, ent, ent, ent, 0]): v
    prims = ctx.hscratch(0x28 * 8)
    ot = ctx.hscratch(0x4000) + 0x2000
    for k in range(-0x400, 0x400, 4):
        ctx.w32(ot + k, rng.getrandbits(32))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], prims)
    ctx.w32(ctx.sym['PrimitiveCount'], rng.getrandbits(32))
    ctx.w32(ctx.sym['SavedOrderingTable'], rng.choice([0, 0, 0, 0, 0, 0, 0, 0, 0, ot]))
    ctx.args[0] = rng.choice([0, 0x9F, 0x1F9, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0xF4, rng.randrange(-100, 400)]) & 0xFFFFFFFF
    ctx.args[2] = rng.choice([0, 0x34, rng.randrange(-100, 300)]) & 0xFFFFFFFF
    ctx.args[3] = rng.choice([0, 1, 2, 2, 5, rng.randrange(0, 4)])


SETUPS = {
    'DrawModelAsPicture': picture,
}
