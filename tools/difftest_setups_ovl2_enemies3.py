"""difftest setups for the enemy state functions of src/reimpl/ovl2/ovl2_enemies.c (func_800C1E74, func_800C3780 ..
func_800C5DE4), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
import struct

from difftest_setups_ovl5_d import _zstack
from difftest_setups_ovl2_enemies2 import _nodes, _world_cell, MAPOBJ, _rnd

# out parameters on the stack of the callers (written by the stubs) and the small vectors they hand over
STACK_ARGS = {'func_800C256C': {2: 0, 3: 0}, 'func_800C1F28': {1: 0}, 'func_800C2204': {2: 0}, 'func_800C890C': {0: 0, 1: 0, 3: 0},
              'func_800C2FD8': {1: 12}, 'sprintf': {0: 0}}

STATE_RET = [0x1C, 0x1C, 0x1B, 0x29, 0x2, 0]


def _w58(rng):
    w = rng.getrandbits(32)
    if rng.random() < 0.5:
        w |= 0x100
    else:
        w &= ~0x100
    for bit in (0x2000, 0x40000, 0x8000, 0x400, 0x800, 0x1000):
        if rng.random() < 0.3:
            w ^= bit
    return w & 0xFFFFFFFF


def _globals(ctx):
    """The scene (D_800D26F8), flags and tables the state functions look at."""
    rng = ctx.rng
    scene = ctx.hscratch(0x80)
    other = ctx.hscratch(0x100)
    _rnd(ctx, other, 0x100)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w32(scene + 0x38, other)
    ctx.w32(other + 0x4C, rng.choice([0, 0, 1, 0x300, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_800D29BC'], rng.choice([0, 0x20, 0x21, rng.getrandbits(32)]))
    ctx.w8(ctx.sym['D_800D3DE4'], rng.choice([0, 1, 1, 2]))
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 3, 0x1A, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['D_800D2110'], rng.getrandbits(8))
    _rnd(ctx, ctx.sym['D_800D15D8'], 40 * 0x30)
    ctx.w16(ctx.sym['D_800D3DD8'], rng.getrandbits(16))
    for i in range(0, 0x40 * 40, 40):
        ctx.w16(ctx.sym['D_800D15D8'] + i, rng.choice([0, 0x100, 0x200, 0x1FF, rng.getrandbits(16)]))


def _obj(ctx):
    """An enemy object: kind data at 0x34, the counter byte 0x64, flags 0x58, node bytes, a graph at 0x2C."""
    rng = ctx.rng
    obj = ctx.hscratch(0x100)
    data = ctx.hscratch(0x40)
    _rnd(ctx, obj, 0x100)
    _rnd(ctx, data, 0x40)
    ctx.w32(obj + 0x34, data)
    ctx.w8(obj + 0x64, rng.choice([0, 0, 1, 2, 0xFF]))
    ctx.w32(obj + 0x58, _w58(rng))
    ctx.w32(obj + 0x4C, rng.choice([0, 0x300, 0x301, 0x1000, 0x19FF, 0x1A00, rng.getrandbits(32), rng.randrange(0, 0x3000)]))
    ctx.w8(obj + 0x65, rng.choice([0, 0, 1]))
    ctx.w16(obj + 0x90, rng.choice([0, 0, 1, rng.getrandbits(16)]))
    ctx.w16(obj + 0x84, rng.choice([0xFFFF, 0xFFFF, 0, rng.getrandbits(16)]))
    ctx.w16(obj + 0x5E, rng.choice([0xE5, 0xE0, rng.getrandbits(16)]))
    ctx.w16(data + 0x14, rng.choice([0x20, 0x31, 0x32, 0x33, 0x30, 0x34, rng.getrandbits(16)]))
    ctx.w16(data + 0x18, rng.choice([0, 0, 1, rng.getrandbits(16)]))
    ctx.w8(data + 0xC, rng.choice([0, 1, 0x7F, 0x80, rng.getrandbits(8)]))
    ctx.w16(obj + 0x66, rng.choice([0, 5, rng.getrandbits(16)]))
    # the table of D_800D2114 (records of 210 bytes, halfwords at 0x8C)
    tbl = ctx.hscratch(210 * 8)
    _rnd(ctx, tbl, 210 * 8)
    ctx.w32(ctx.sym['D_800D2114'], tbl)
    ctx.w8(data + 0x1A, rng.randrange(0, 8))
    return obj, data


def _graph_for(ctx, obj):
    """The object's own graph (+0x2C), its cell (+0x60) and node bytes, plus the map table word of that cell."""
    rng = ctx.rng
    mc = rng.randrange(0x40, 0x100)
    cell = rng.choice([0, 1, 2, 5, 7, 7])
    g = _world_cell(ctx, mc, cell)
    ctx.w16(obj + 0x60, mc)
    ctx.w32(obj + 0x2C, g if g else ctx.sym['D_800791D8'])
    ctx.w8(obj + 0x55, rng.choice([0, 1, 2, 7, 0xFF, rng.randrange(0, 8)]))
    ctx.w8(obj + 0x54, rng.choice([0, 1, 2, 7, 0xFF]))
    return g


def _stubs(ctx, obj=None, extra=None):
    """Callee results used by many state functions."""
    r = ctx.rets
    r['func_800C1D9C'] = lambda m: m.rng.choice([0, 1, 0x20, 0x7FFF, 0xFFFF, m.rng.getrandbits(16)])
    r['func_800C1E74'] = lambda m: m.rng.choice([0, 1, 1, 0x10000])
    for n in ('func_800C3A48', 'func_800C3AB0', 'func_800C3B08', 'func_800C3780', 'func_800C41EC', 'func_800C5000', 'func_800C4FDC',
              'func_800C3C40'):
        r[n] = lambda m: m.rng.choice(STATE_RET + [0x1C | 0x10000, 0x1B | 0x20000])
    r['func_800B1D18'] = lambda m: m.rng.choice([0, 0, 0, 1, 5])
    r['func_80092684'] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001])
    r['func_8004F924'] = lambda m: m.rng.choice([0, 1, 0x3F, 0x40, 0x10, 0x11, 0x800, 0x801, 0xFFF, 0x1000, m.rng.getrandbits(16)])
    for n in ('func_800C8854', 'func_800C8B74', 'func_800C8BB8', 'func_800C2E84'):
        r[n] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001, 0x10000])
    r['func_800C8630'] = lambda m: m.rng.choice([0, 1, 0x17, 0x18, 0x19, 0x1A, 0x30, m.rng.getrandbits(16)])
    r['func_800C26F0'] = lambda m: m.rng.choice([0, 1, 0xFF, 0x1FF, 5, m.rng.getrandbits(32)])
    if extra:
        r.update(extra)


def state_obj(ctx):
    """State functions that take only the object (wrappers included)."""
    _globals(ctx)
    obj, data = _obj(ctx)
    _graph_for(ctx, obj)
    _stubs(ctx)
    ctx.args[0] = obj


def state_obj_anim(ctx):
    """func_800C3A48(obj, anim, a2) / func_800C41EC(obj, anim) / func_800C5000(obj, anim)."""
    state_obj(ctx)
    ctx.args[1] = ctx.rng.choice([0, 1, 4, 5, 0x17, 0x1E, 0xFF, ctx.rng.getrandbits(8)])
    if len(ctx.args) > 2:
        ctx.args[2] = 0


def state_obj_anim16(ctx):
    """func_800C3AB0 / func_800C3B08(obj, anim, flag)."""
    state_obj(ctx)
    ctx.args[1] = ctx.rng.choice([0, 1, 0x154, 0x7FFF, -1, -0x8000, ctx.rng.randrange(-0x8000, 0x8000)]) & 0xFFFFFFFF
    ctx.args[2] = ctx.rng.choice([0, 1, 2, 0xFFFF])


def turn_towards(ctx):
    """func_800C1E74(obj, target, step): angle logic around the boundaries."""
    rng = ctx.rng
    o = ctx.hscratch(0x40)
    _rnd(ctx, o, 0x40)
    t = rng.choice([0, 1, 0x7FF, 0x800, 0x801, 0xFFF, 0x400, rng.getrandbits(12)])
    step = rng.choice([0, 1, -1, 5, t - 1, t, t + 1, 0x1000 - t - 1, 0x1000 - t, 0x1000 - t + 1, 0x7FFF, -0x8000, rng.randrange(-0x8000, 0x8000)])
    step = max(-0x8000, min(0x7FFF, step))
    ctx.args[:3] = [rng.choice([o, o, o, 0]), (t | (rng.getrandbits(20) << 12 if rng.random() < 0.3 else 0)) & 0xFFFFFFFF, step & 0xFFFFFFFF]


def _writer(off_arg, vals):
    def f(m):
        a = m.reg(4 + off_arg) & 0x1fffffff
        m.uc.mem_write(a, struct.pack('<H', m.rng.choice(vals) & 0xFFFF))
        return m.rng.choice([0, 1, 0xFF, 0x105, 5, 3])
    return f


def walk_state(ctx):
    """func_800C3780(obj, dirIn, mode)."""
    rng = ctx.rng
    _globals(ctx)
    obj, data = _obj(ctx)
    _graph_for(ctx, obj)
    _zstack(ctx)

    def dist(m):                    # func_800C256C(obj, idx, &dx, &dz, obj2): writes two halfwords, returns the squared distance
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        m.uc.mem_write(m.reg(7) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        return m.rng.choice([0, 0x10000, 0x10001, 0x20000, 5, 0xFFFFFFFF])

    def step(m):                    # func_800C1F28(obj, &out, dir)
        m.uc.mem_write(m.reg(5) & 0x1fffffff, struct.pack('<h', m.rng.choice([0, 0, 1, 0x80, -1, 0x100])))
        return m.rng.choice([0, 1, 5, 0xFF, 0x1FF])
    _stubs(ctx, extra={'func_800C256C': dist, 'func_800C1F28': step,
                       'func_800C2FD8': lambda m: m.rng.choice([0xBA, 0xBB, 0xBC, 0xF44, 0xF45, 0xF46, 0x7FFF, 0xFFFF, 0, m.rng.getrandbits(16)])})
    w58 = ctx.r32(obj + 0x58)
    cur = (w58 & 0xB0) >> 5
    ctx.args[:3] = [obj, rng.choice([cur, cur, cur + 1, cur - 1, 0, 1, 4, 5, rng.getrandbits(8)]) & 0xFF, rng.choice([0, 1, 0, 1, 2, 3])]


def wander_state(ctx):
    """func_800C3CA0(obj)."""
    rng = ctx.rng
    _globals(ctx)
    obj, data = _obj(ctx)
    _graph_for(ctx, obj)
    _zstack(ctx)

    def dist(m):
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        m.uc.mem_write(m.reg(7) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        return m.rng.choice([0, 0x10000, 0x10001, 0x20000, 5])

    def pick(m):                    # func_800C2204(obj, 1, &out)
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 0x80, 0xFFFF])))
        return m.rng.choice([0, 1, 5, 0xFF, 0x1FF])
    _stubs(ctx, extra={'func_800C256C': dist, 'func_800C2204': pick,
                       'func_800C2FD8': lambda m: m.rng.choice([0xBA, 0xBB, 0xBC, 0xF44, 0xF45, 0xF46, 0x7FFF, 0xFFFF, 0, m.rng.getrandbits(16)])})
    ctx.args[0] = obj


def stalk_state(ctx):
    """func_800C512C(obj): func_800C890C reports the distance, the angle and a flag."""
    state_obj(ctx)

    def report(m):                  # func_800C890C(&dist, &angle, obj, &flag)
        m.uc.mem_write(m.reg(4) & 0x1fffffff, struct.pack('<i', m.rng.choice([0, 0x2FF, 0x300, 0x301, 0xA00, 0xA01, 0x1000, -1, m.rng.randrange(-2000, 3000)])))
        m.uc.mem_write(m.reg(5) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-0x8000, 0x8000)))
        m.uc.mem_write(m.reg(7) & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 1, 2])))
        return 0
    ctx.rets['func_800C890C'] = report


def list_set(ctx):
    """func_800C5644(v, list, count) / func_800C56E0(v, list, count): a byte list with a few values."""
    rng = ctx.rng
    lst = ctx.hscratch(0x120)
    _rnd(ctx, lst, 0x120)
    n = rng.choice([0, 1, 2, 5, 10, 0x20, 0xFF])
    vals = [rng.randrange(0, 12) for _ in range(n)]
    for i, v in enumerate(vals):
        ctx.w8(lst + i, v)
    v = rng.choice(vals + [rng.randrange(0, 12), 0xFF, 0]) if vals else rng.randrange(0, 12)
    ctx.args[:3] = [v, lst, n]


def table_free(ctx):
    """func_800C569C(): D_800D2114 holds a block or 0."""
    ctx.w32(ctx.sym['D_800D2114'], ctx.rng.choice([0, ctx.hscratch(16), 0x80123450]))


def node_find(ctx):
    """func_800C5C54(col, row, g): nodes of g, the wanted block position often exists."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    n = rng.choice([0, 1, 4, 8, 0x80, 0xFF])
    ctx.w16(g + 0x210, n)
    nodes = _nodes(ctx)
    ctx.w32(g + 0x244, nodes)
    node = rng.randrange(0, max(n, 1))
    px, pz = ctx.r32(nodes + 16 * node), ctx.r32(nodes + 16 * node + 4)
    col = (px // 512 if px < 0x80000000 else -(((-px) & 0xFFFFFFFF) // 512)) & 0xFF
    row = (pz // 512 if pz < 0x80000000 else -(((-pz) & 0xFFFFFFFF) // 512)) & 0xFF
    ctx.args[:3] = [rng.choice([col, col, col, rng.getrandbits(8)]), rng.choice([row, row, row, 0x3F, 0]), g]


def node_join(ctx):
    """func_800C5CE0(idx, side, g1, g2, col, row): func_800C5C54 is a stub."""
    rng = ctx.rng
    g1 = ctx.hscratch(0x250)
    g2 = ctx.hscratch(0x250)
    for g in (g1, g2):
        _rnd(ctx, g, 0x250)
        ctx.w32(g + 0x244, _nodes(ctx))
    ctx.rets['func_800C5C54'] = lambda m: m.rng.choice([0xFF, 0x1FF, 0x100, 0, 3, 7, 0xFE])
    ctx.args[:6] = [rng.randrange(0, 8), rng.choice([1, 2, 4, 8, 0, 3, 0x10]), g1, g2, rng.choice([0, 0x3F, 0x3F, 0, 5]), rng.choice([0, 0x3F, 0x3F, 0, 5])]


def border_join(ctx):
    """func_800C5DE4(g): the map table words around the cell, the side flags and the node positions."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    mc = rng.randrange(0x100, 0x180)
    ctx.w16(g + 2, mc)
    ctx.w16(g + 0x210, rng.choice([0, 1, 4, 8, 8, 0x108, 0x20]))
    ctx.w32(g + 0x244, _nodes(ctx))
    offs = [1, 0xFFFF, 0x80, 0xFF80]
    for k in range(4):
        ctx.w16(ctx.sym['D_800D2118'] + 2 * k, offs[k] if rng.random() < 0.8 else rng.getrandbits(16))
    ctx.w32(0x80010000 + 4 * mc, rng.getrandbits(16))
    ctx.w16(0x80010002 + 4 * mc, (rng.getrandbits(12) << 4) | rng.choice([0xF, 0, 5, rng.getrandbits(4)]))
    for d in (1, -1, 0x80, -0x80):
        w = ((rng.getrandbits(12) << 4) | rng.choice([0, 3, 7, 0xF, 1])) if rng.random() > 0.2 else rng.choice([0, 7, 0xF])
        ctx.w32(0x80010000 + 4 * (mc + d), w)
    ctx.args[0] = g


def spawn(ctx):
    """func_800C53B4(list, world, idx): a world object with 0x24 byte enemy records."""
    rng = ctx.rng
    world = ctx.sym['D_800791D8'] + MAPOBJ * rng.randrange(0, 8)
    recs = ctx.hscratch(36 * 8)
    _rnd(ctx, recs, 36 * 8)
    n = rng.choice([0, 1, 3, 8])
    ctx.w16(world + 0x212, n)
    ctx.w32(world + 0x238, recs)
    ctx.w16(world + 2, rng.choice([0, 5, 0x81, -1, 0x7FFF, rng.randrange(-0x8000, 0x8000), 0x100]))
    for i in range(8):
        r = recs + 36 * i
        ctx.w16(r + 0x16, rng.choice([0, 2, 4, 6, 0xFFFF, rng.getrandbits(16)]))
        ctx.w8(r + 9, rng.choice([0, 0x7F, 0x80, 0xFF]))
        ctx.w16(r + 4, rng.getrandbits(16))
        ctx.w16(r + 6, rng.getrandbits(16))
        ctx.w8(r + 0xA, rng.getrandbits(8))
    slot = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x100)
    extra = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    _rnd(ctx, obj, 0x100)
    ctx.w32(slot + 0x38, obj)
    ctx.rets['func_800A31C0'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000])
    ctx.rets['func_80050364'] = lambda m: m.rng.choice([0, slot, slot, slot])
    ctx.rets['func_8002747C'] = lambda m: m.rng.choice([0, extra, extra])
    ctx.rets['func_800C0ED0'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['func_800337C8'] = lambda m: m.rng.choice([0, 0x80100000, 0x80100000])
    ctx.rets['Models_GetEntry'] = lambda m: m.rng.getrandbits(32)
    ctx.args[:3] = [rng.choice([0, ctx.hscratch(16)]), rng.choice([world, world, world, 0]), rng.choice([0, 0, 1, 2, 3, 7, 8, 0xFFFF])]


def load_enemies(ctx):
    """Asset_Load_Enemies(): the sub file, the world objects with their enemy records and the allocator are stubs / data."""
    rng = ctx.rng
    base = ctx.hscratch(0x9800 + 0x2000)
    _rnd(ctx, base + 0x9800, 0x2000)
    ctx.w32(ctx.sym['D_80069E18'], base)
    nw = rng.choice([0, 1, 3, 8])
    ctx.w16(ctx.sym['D_8007C75C'], nw)
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 3, 0x1A, 0x12, 7, 7]))
    for w in range(8):
        m = ctx.sym['D_800791D8'] + MAPOBJ * w
        cnt = rng.choice([0, 1, 2, 5])
        recs = ctx.hscratch(36 * 6)
        _rnd(ctx, recs, 36 * 6)
        for i in range(6):
            ctx.w8(recs + 36 * i + 0x1A, rng.randrange(0, 6))
        ctx.w16(m + 4, rng.choice([0, 0, 0, 1]))
        ctx.w16(m + 0x212, cnt)
        ctx.w32(m + 0x238, recs)
    dst = ctx.hscratch(210 * 40)
    _rnd(ctx, dst, 210 * 40)
    ctx.w32(ctx.sym['D_800D2114'], rng.getrandbits(32))
    ctx.rets['Mcd_GetSubFileSize'] = lambda m: m.rng.choice([0x100, 0x2800, 0x1234, 0x100, 0x2801, 0])
    ctx.rets['Asset_Setup_2'] = lambda m: m.rng.choice([0, 0, 0, 0, 1])
    ctx.rets['Memory_Alloc'] = lambda m: m.rng.choice([dst, dst, dst, dst, 0])


SETUPS = {
    'func_800C1E74': turn_towards,
    'func_800C3780': walk_state,
    'func_800C3A48': state_obj_anim,
    'func_800C3AB0': state_obj_anim16,
    'func_800C3B08': state_obj_anim16,
    'SpuGetNoiseClock_ovl2': state_obj,
    'func_800C3BE0': state_obj,
    'func_800C3C40': state_obj,
    'func_800C3CA0': wander_state,
    'func_800C3EFC': state_obj,
    'func_800C41EC': state_obj_anim,
    'func_800C5000': state_obj_anim,
    'func_800C512C': stalk_state,
    'func_800C5C54': node_find,
    'func_800C5CE0': node_join,
    'func_800C5DE4': border_join,
    'func_800C53B4': spawn,
    'Asset_Load_Enemies': load_enemies,
    'func_800C5644': list_set,
    'func_800C56E0': list_set,
    'func_800C569C': table_free,
}
for _n in ('func_800C3F84', 'func_800C3FAC', 'func_800C3FD4', 'func_800C3FFC', 'func_800C4024', 'func_800C404C', 'func_800C4074',
           'func_800C409C', 'func_800C40C4', 'func_800C456C', 'SsGetNck_ovl2', 'func_800C46B0', 'func_800C47F0', 'func_800C49A8',
           'func_800C49B0', 'func_800C49B8', 'func_800C49C0', 'func_800C49E8', 'func_800C4A10', 'func_800C4A38', 'func_800C4A60',
           'func_800C4A88', 'func_800C4A90', 'func_800C4ADC', 'func_800C4B20', 'func_800C4B38', 'func_800C4C2C', 'func_800C4CC0',
           'func_800C4CEC', 'func_800C4D40', 'func_800C4E2C', 'func_800C4E78', 'func_800C4EC4', 'func_800C4F18', 'func_800C4F40',
           'func_800C4F68', 'func_800C4F90', 'func_800C4FB8', 'func_800C4FDC', 'func_800C50E0', 'func_800C530C', 'func_800C5334',
           'func_800C5374'):
    SETUPS[_n] = state_obj
for _a in range(0x432C, 0x456C, 0x24):
    SETUPS['func_800C%X' % _a] = state_obj


def hit_react(ctx):
    """func_800C2720(from, slot, src, anim, power): the attacker class (flags high byte) picks the branch."""
    rng = ctx.rng
    _globals(ctx)
    obj, data = _obj(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(slot + 0x38, obj)
    from_ = ctx.hscratch(0xA0)
    _rnd(ctx, from_, 0xA0)
    for off in (0x18, 0x1A, 0x1C):
        ctx.w16(from_ + off, rng.choice([0, 0x40, 0x80, 0x81, 0xFF80, 0xFF7F, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    src = ctx.hscratch(0x40)
    so = ctx.hscratch(0x100)
    _rnd(ctx, src, 0x40)
    _rnd(ctx, so, 0x100)
    ctx.w32(src + 0x38, so)
    ctx.w16(src + 0x36, rng.choice([0x500, 0x100, 0x900, 0x300, 0x100, 0x500]) | rng.getrandbits(8))
    ctx.w16(data + 0x18, rng.choice([0, 5, 100, rng.getrandbits(16)]))
    ctx.w16(data + 0x1A, rng.randrange(0, 8))
    _zstack(ctx)
    ctx.rets['func_800C8B50'] = lambda m: m.rng.choice([0, 1, 1, 0x10001])
    ctx.rets['func_800C8BD4'] = lambda m: m.rng.choice([0, 1, 1])
    ctx.rets['func_800C88AC'] = lambda m: m.rng.choice([0, 1, 1])
    ctx.rets['func_800C8854'] = lambda m: m.rng.choice([0, 0, 1])
    ctx.rets['func_8009B224'] = lambda m: m.rng.choice([0, 3, 4, 5, 0x80, 0xFF])
    ctx.rets['func_8004F924'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['func_800C1D9C'] = lambda m: m.rng.getrandbits(16)

    def vecout(m):                  # func_800C2D54(a, b, &v): three differences into v
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<3i', *[m.rng.randrange(-4096, 4096) for _ in range(3)]))
        return 0
    ctx.rets['func_800C2D54'] = vecout

    def rotout(m):                  # func_8002DF6C(rot, in, &out): three halfwords
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<3h', *[m.rng.choice([0, 0x80, -0x80, 0x100, -300, m.rng.randrange(-3000, 3000)]) for _ in range(3)]))
        return 0
    ctx.rets['func_8002DF6C'] = rotout
    ctx.args[:5] = [rng.choice([from_, from_, from_, 0]), slot, rng.choice([src, src, 0]),
                    rng.choice([0xED, 5, 0, 0x1234]), 0]
    ctx.args.extend([0] * (6 - len(ctx.args)))
    ctx.args[4] = rng.choice([0, 9, 10, 50, 100, 200, rng.getrandbits(16)])


SETUPS['func_800C2720'] = hit_react
STACK_ARGS['func_800C2D54'] = {2: 0}
STACK_ARGS['func_8002DF6C'] = {0: 6, 1: 0, 2: 0}
STACK_ARGS['func_8002E73C'] = {0: 12}
