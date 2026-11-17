"""difftest setups for the path graph walkers and distance helpers of src/reimpl/ovl2/ovl2_enemies.c
(func_800C1F28 .. func_800C3688), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
from difftest_setups_ovl5_d import _zstack

STACK_ARGS = {'func_8002E73C': {0: 12}}

MAPOBJ = 0x6A8


def _rnd(ctx, addr, n):
    for off in range(0, n, 4):
        ctx.w32(addr + off, ctx.rng.getrandbits(32))


def _nodes(ctx, n=8):
    """A node array (256 nodes of 16 bytes): positions near the column borders, links, extra link, step numbers."""
    rng = ctx.rng
    nodes = ctx.hscratch(16 * 256)
    for i in range(256):
        o = nodes + 16 * i
        _rnd(ctx, o, 16)
        for off in (0, 4):
            col = rng.choice([0, 0x3F, 1, 0x3E, rng.randrange(0, 64), 5])
            ctx.w32(o + off, ((col << 9) | rng.choice([0, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF)
        for k in range(4):
            ctx.w8(o + 0xA + k, rng.choice([0xFF, 0xFF, 0xFE, rng.randrange(0, n), rng.randrange(0, n), rng.getrandbits(8)]))
        ctx.w8(o + 0xE, rng.choice([0xFF, 0xFF, rng.randrange(0, n), rng.getrandbits(8)]))
        ctx.w8(o + 0xF, rng.choice([0xFF, rng.randrange(0, 6), rng.randrange(0, 6) | 0x80, rng.getrandbits(8)]))
    return nodes


def _world_cell(ctx, mapidx, cell, n=8):
    """Map table word `mapidx` names the world object `cell` (D_800791D8), which gets its node array and cell index."""
    rng = ctx.rng
    ctx.w32(0x80010000 + 4 * mapidx, (rng.getrandbits(28) << 4) | cell)
    if cell != 0xF:
        g = ctx.sym['D_800791D8'] + MAPOBJ * cell
        ctx.w32(g + 0x244, _nodes(ctx, n))
        ctx.w16(g + 0x210, n)
        ctx.w16(g + 2, mapidx)
        return g
    return 0


def _walker(ctx, mapidx=None):
    """A walker object: cell index at 0x60, node bytes 0x54 / 0x55; its map cell has a graph."""
    rng = ctx.rng
    o = ctx.hscratch(0xC0)
    _rnd(ctx, o, 0xC0)
    idx = rng.randrange(0, 0x100) if mapidx is None else mapidx
    cell = rng.choice([0, 1, 2, 7, rng.randrange(0, 8), 0xF])
    g = _world_cell(ctx, idx, cell)
    ctx.w16(o + 0x60, idx)
    ctx.w8(o + 0x55, rng.choice([0, 1, 2, 3, 7, 8, rng.randrange(0, 8), 0xFF]))
    ctx.w8(o + 0x54, rng.choice([0, 1, 2, 3, 0xFF, rng.getrandbits(8)]))
    return o, g


def path_next(ctx):
    """func_800C1F28(obj, &out, mode): mode 0 / 1 (and out of range 2, 3)."""
    rng = ctx.rng
    o, g = _walker(ctx)
    out = ctx.hscratch(4)
    ctx.w16(out, rng.getrandbits(16))
    ctx.rets['@graphs'] = [ctx.sym['D_800791D8'] + MAPOBJ * rng.randrange(0, 8)]
    ctx.args[:3] = [o, out, rng.choice([0, 1, 0, 1, 2, 3, 0xFF])]


def path_random(ctx):
    """func_800C2204(obj, noBack, &out): the random pick comes from func_8004F924."""
    rng = ctx.rng
    o, g = _walker(ctx)
    out = ctx.hscratch(4)
    ctx.w16(out, rng.getrandbits(16))
    ctx.rets['func_8004F924'] = lambda m: m.rng.getrandbits(16) | (m.rng.getrandbits(15) << 16 if m.rng.random() < 0.3 else 0)
    ctx.args[:3] = [o, rng.choice([0, 1, 1, 0x10, 0xFFFF]), out]


def cell_off(ctx):
    """func_800C24F8(&x, &z, a, b): cells next to each other, the same, or unrelated."""
    rng = ctx.rng
    x = ctx.hscratch(8)
    ctx.w32(x, rng.getrandbits(32))
    ctx.w32(x + 4, rng.getrandbits(32))
    b = rng.randrange(-0x6000, 0x6000)
    a = b + rng.choice([0, 0, 1, -1, 0x80, -0x80, 2, -2, 0x81, 0x7F, rng.randrange(-0x1000, 0x1000)])
    ctx.args[:4] = [x, x + 4, a & 0xFFFFFFFF, b & 0xFFFFFFFF]


def node_dist(ctx):
    """func_800C256C(obj, idx, &a, &b, other): obj stands on a graph (+0x2C); `other` is in the same or a neighbouring cell."""
    rng = ctx.rng
    _zstack(ctx)
    obj = ctx.hscratch(0x40)
    _rnd(ctx, obj, 0x40)
    for off in (0, 8):
        ctx.w32(obj + off, rng.choice([0, 0x7FFF, 0x8000, 0xFFFFFFFF, 0x80000000, rng.getrandbits(32), rng.getrandbits(15) | (rng.getrandbits(3) << 15)]))
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    mc = rng.randrange(0x10, 0x200)
    ctx.w16(g + 2, mc)
    ctx.w32(g + 0x244, _nodes(ctx))
    ctx.w32(obj + 0x2C, g)
    other = ctx.hscratch(0x80)
    _rnd(ctx, other, 0x80)
    oc = mc + rng.choice([0, 0, 1, -1, 0x80, -0x80, 5, rng.randrange(-100, 100)])
    ctx.w16(other + 0x60, oc & 0xFFFF)
    _world_cell(ctx, oc & 0xFFFF if oc >= 0 else 0, rng.choice([0, 3, 7, 0xF, rng.randrange(0, 8)]))
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 0x0F, 3, 0x1A, rng.getrandbits(8)]))
    oa = ctx.hscratch(8)
    ctx.args[:5] = [obj, rng.choice([0, 1, 5, 0xFF, 0xF0, rng.getrandbits(8)]), oa, oa + 4, other]


def block_byte(ctx):
    """func_800C26F0(obj): func_800337C8(x, z) gives the block record; byte 1 comes back."""
    o = ctx.hscratch(0x10)
    _rnd(ctx, o, 0x10)
    rec = ctx.hscratch(8)
    _rnd(ctx, rec, 8)
    ctx.rets['func_800337C8'] = lambda m: rec
    ctx.args[0] = o


def _vec(ctx, n=16):
    v = ctx.hscratch(n)
    for off in (0, 4, 8):
        ctx.w32(v + off, ctx.rng.choice([0, 1, -1, 0x7FFFFFFF, 0x80000000, 0x10000, ctx.rng.getrandbits(32), ctx.rng.randrange(-0x4000, 0x4000) & 0xFFFFFFFF]) & 0xFFFFFFFF)
    ctx.w32(v + 12, ctx.rng.getrandbits(32))
    return v


def vec_dist(ctx):
    """func_800C2D54 / func_800C2DD0(a, b, out): two points and an optional output vector."""
    rng = ctx.rng
    a, b = _vec(ctx), _vec(ctx)
    out = ctx.hscratch(16)
    _rnd(ctx, out, 16)
    ctx.rets['SquareRoot0'] = lambda m: m.rng.getrandbits(16)
    ctx.args[:3] = [a, b, rng.choice([0, out, out])]


def vec_dist2(ctx):
    """func_800C2E30(a, b): no output vector."""
    a, b = _vec(ctx), _vec(ctx)
    ctx.rets['SquareRoot0'] = lambda m: m.rng.getrandbits(16)
    ctx.args[:2] = [a, b]


def edge_near(ctx):
    """func_800C2E84(p): x / z near the cell borders."""
    rng = ctx.rng
    p = ctx.hscratch(12)
    for off in (0, 8):
        ctx.w32(p + off, rng.choice([0, 0x9FF, 0xA00, 0xA01, 0x4000, 0x4001, 0x7600, 0x75FF, 0x7601, 0x7FFF, 0x8000, 0x8001, rng.getrandbits(32)]) | (rng.getrandbits(3) << 15 if rng.random() < 0.5 else 0))
    ctx.args[0] = p


def facing_cos(ctx):
    """func_800C2EDC(a, b): the stubs fill the rotation matrix and the vectors."""
    a = ctx.hscratch(0x20)
    _rnd(ctx, a, 0x20)
    b = _vec(ctx, 12)
    for off in (0, 4, 8):
        ctx.w32(a + off, ctx.rng.randrange(-0x4000, 0x4000) & 0xFFFFFFFF)
    ctx.rets['func_8002E494'] = lambda m: (m.uc.mem_write(m.reg(5) & 0x1fffffff, m.rng.randbytes(18)), 0)[1]
    ctx.rets['ApplyMatrix'] = lambda m: (m.uc.mem_write(m.reg(6) & 0x1fffffff, m.rng.randbytes(12)), 0)[1]
    ctx.args[:2] = [a, b]


def facing_lim(ctx):
    """func_800C3010(a, b, limit): compares limit with the (stubbed) cosine."""
    rng = ctx.rng
    vals = [-1, 0, 1, 0x800, -0x800, 0x1000, -0x1000, 0x7FFFFFFF, -0x80000000]
    a = ctx.hscratch(0x20)
    ctx.rets['func_800C2EDC'] = lambda m: (m.rng.choice(vals) + m.rng.choice([0, 0, 1, -1])) & 0xFFFFFFFF
    ctx.args[:3] = [a, a + 0x10, (rng.choice(vals) + rng.choice([0, 0, 1, -1])) & 0xFFFFFFFF]


def angle_to(ctx):
    """func_800C2FD8(obj): (func_8002E3B4(obj) - halfword 0x12) & 0xFFF."""
    o = ctx.hscratch(0x40)
    _rnd(ctx, o, 0x40)
    ctx.rets['func_8002E3B4'] = lambda m: m.rng.choice([0, 0xFFF, 0x1000, 0x8000, m.rng.getrandbits(16)])
    ctx.args[:2] = [o, ctx.hscratch(16)]


def weighted_pick(ctx):
    """func_800C303C(slot, id, mode): the 210 byte record table D_800D2114 with ascending thresholds."""
    rng = ctx.rng
    base = ctx.hscratch(210 * 4 + 0x400)
    _rnd(ctx, base, 210 * 4 + 0x400)
    for rec in range(4):
        for off in (0x4, 0xC, 0x1E, 0x2E, 0x3E, 0x4C, 0x58, 0x60, 0x6C, 0x78, 0x7E, 0x84):
            t = 0
            for k in range(6):
                t = min(0xFF, t + rng.choice([0, 1, 10, 60, 100]))
                ctx.w8(base + 210 * rec + off + 1 + 2 * k, t if k < 5 else 0xFF)
    ctx.w32(ctx.sym['D_800D2114'], base)
    s = ctx.hscratch(0x40)
    o = ctx.hscratch(0x100)
    _rnd(ctx, s, 0x40)
    _rnd(ctx, o, 0x100)
    d = ctx.hscratch(0x40)
    ctx.w16(d + 0x1A, rng.randrange(0, 4))
    ctx.w32(o + 0x34, d)
    ctx.w32(s + 0x38, o)
    ctx.rets['func_8004F924'] = lambda m: m.rng.choice([0, 1, 254, 255, 256, 509, 510, 0xFFFF, m.rng.getrandbits(16)])
    ident = rng.choice([0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, -1, 0, 0x7FFF])
    ctx.args[:3] = [s, ident & 0xFFFFFFFF, rng.choice([0, 1, 1, 2, 3])]


def node_set(ctx):
    """func_800C33A4(idx, val, g): node `idx` exists when below the count at 0x210."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    n = rng.choice([0, 1, 5, 0x80, 0xFF, 0x100, 0x1FF, 0xFFFF])
    ctx.w16(g + 0x210, n)
    ctx.w32(g + 0x244, _nodes(ctx))
    ctx.args[:3] = [rng.choice([0, 1, 4, 5, 6, 0x7F, 0xFF, 0xFE, rng.getrandbits(8)]), rng.getrandbits(8), g]


def node_marked(ctx):
    """func_800C33D0(node): byte 0xF below 0xFF."""
    n = ctx.hscratch(16)
    _rnd(ctx, n, 16)
    ctx.w8(n + 0xF, ctx.rng.choice([0, 0x7F, 0xFE, 0xFF, ctx.rng.getrandbits(8)]))
    ctx.args[0] = n


def _marked(m):
    m.cn = getattr(m, 'cn', 0) + 1
    return 0 if m.cn < 6 and m.rng.random() < 0.7 else m.rng.choice([1, 0x100, 0x101])


def node_number(ctx):
    """func_800C33DC(id, depth, g): recursive numbering; the helpers are stubs fed by the setup."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    n = rng.choice([1, 2, 4, 8])
    ctx.w16(g + 0x210, n)
    ctx.w32(g + 0x244, _nodes(ctx, n))
    ctx.rets['func_800C33D0'] = lambda m: _marked(m)
    ctx.args[:3] = [rng.choice([0, 1, 3, 0xFF, 0xFE, rng.randrange(0, n + 2)]), rng.choice([0x0F, 0x10, 0x12, 0x13, 0x14, 0x14, 0x11]), g]


def walker_move(ctx):
    """func_800C34B4(obj, cell, node)."""
    rng = ctx.rng
    o = ctx.hscratch(0xC0)
    _rnd(ctx, o, 0xC0)
    cell = rng.randrange(-0x8000, 0x8000)
    ctx.args[:3] = [o, cell & 0xFFFFFFFF, rng.getrandbits(8)]


def walker_clear(ctx):
    """func_800C34D0(obj)."""
    o = ctx.hscratch(0xC0)
    _rnd(ctx, o, 0xC0)
    ctx.args[0] = o


def link_cell(ctx):
    """func_800C34E4(idx, g, &outG, &outN): the node on a border leads to the neighbour cell named in the map table."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    mc = rng.randrange(0x100, 0x200)
    ctx.w16(g + 2, mc)
    ctx.w16(g + 0x210, 8)
    ctx.w32(g + 0x244, _nodes(ctx))
    for dc in (0, 1, -1, 0x80, -0x80):
        _world_cell(ctx, mc + dc, rng.choice([0, 1, 4, 6, 7, 7, 7, 2]) if rng.random() > 0.05 else 0xF)
    oo = ctx.hscratch(8)
    ctx.args[:4] = [rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x103, rng.randrange(0, 256)]), g, oo, oo + 4]


def rebuild(ctx):
    """func_800C3688(): the scene object's graph, the cached graph D_800D2124 and the registered graphs."""
    rng = ctx.rng
    scene = ctx.hscratch(0x80)
    obj = ctx.hscratch(0x100)
    _rnd(ctx, obj, 0x100)
    g = ctx.hscratch(0x40)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x2C, rng.choice([0, g, g]))
    ctx.w32(ctx.sym['D_800D2124'], rng.choice([g, 0, rng.getrandbits(32)]))
    n = rng.choice([0, 1, 3, 5, 0xFF, rng.getrandbits(8)]) if rng.random() < 0.2 else rng.randrange(0, 6)
    ctx.w8(ctx.sym['D_800D3E04'], n)
    for i in range(6):
        ctx.w32(ctx.sym['D_800D3DE8'] + 4 * i, rng.getrandbits(32))
    ctx.rets['func_800C26F0'] = lambda m: m.rng.choice([0, 1, 0xFF, 0x1FF, 0x80, m.rng.getrandbits(32)])


SETUPS = {
    'func_800C1F28': path_next,
    'func_800C2204': path_random,
    'func_800C24F8': cell_off,
    'func_800C256C': node_dist,
    'func_800C26F0': block_byte,
    'func_800C2D54': vec_dist,
    'func_800C2DD0': vec_dist,
    'func_800C2E30': vec_dist2,
    'func_800C2E84': edge_near,
    'func_800C2EDC': facing_cos,
    'func_800C2FD8': angle_to,
    'func_800C3010': facing_lim,
    'func_800C303C': weighted_pick,
    'func_800C33A4': node_set,
    'func_800C33D0': node_marked,
    'func_800C33DC': node_number,
    'func_800C34B4': walker_move,
    'func_800C34D0': walker_clear,
    'func_800C34E4': link_cell,
    'func_800C3688': rebuild,
}
