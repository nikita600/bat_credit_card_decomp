"""difftest setups for src/reimpl/ovl2/ovl2_text_800C0530.c (OVERLAY2: info screen cursor, overlay-5 hooks, path node graph),
run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
STACK_ARGS = {'func_800328C0': {2: 8}, 'func_800C34E4': {2: 0, 3: 0}}


def _rnd(ctx, addr, n):
    for off in range(0, n, 4):
        ctx.w32(addr + off, ctx.rng.getrandbits(32))


def _s16(v):
    return v & 0xFFFF


def _cursor(ctx, xs=None, ys=None):
    """A MenuCursor: x at 0x1A, y at 0x1C, the picked entry at 0x22."""
    rng = ctx.rng
    c = ctx.hscratch(0x40)
    _rnd(ctx, c, 0x40)
    edge = [8, 9, 10, 0xCF, 0xD0, 0xD1, 0x60, 0x61, 0x62, 0xF5, 0xF6, 0xF7, 0, 1, -1, 0x7FFF, -0x8000]
    ctx.w16(c + 0x1A, _s16(rng.choice(xs or edge + [rng.randrange(-0x8000, 0x8000)])))
    ctx.w16(c + 0x1C, _s16(rng.choice(ys or edge + [rng.randrange(-0x8000, 0x8000)])))
    return c


def _kind(ctx, extra=()):
    ctx.w8(ctx.sym['D_800D28C7'], ctx.rng.choice([0x1A, 0x1D, 0x1E, 0x1B, 0x1C, 0x19, 0, 2, 9, 0x18, 0x10, 0x11, 3,
                                                 ctx.rng.getrandbits(8)] + list(extra)))


def hint_rec(ctx):
    """func_800C0530(id): records of D_800D1BAC with sprite entries (id 0 = none) and a text index into D_80071DB8."""
    rng = ctx.rng
    base = ctx.sym['D_800D1BAC']
    for i in range(8):
        o = base + i * 54
        _rnd(ctx, o, 54 - 2)
        ctx.w16(o, rng.choice([0, 0, 1, 2, 5, rng.randrange(0, 0x40)]))
        for e in range(2):
            ctx.w16(o + 0x16 + 8 * e, rng.choice([0, 0, 1, 0x1F9, rng.getrandbits(16)]))
            ctx.w16(o + 0x18 + 8 * e, _s16(rng.choice([0, 5, -5, 0x7FF0, 0x7FFF, -0x8000, rng.getrandbits(16)])))
            ctx.w16(o + 0x1A + 8 * e, _s16(rng.choice([0, 5, -5, 0x7FFC, 0x7FFF, -0x8000, rng.getrandbits(16)])))
    _rnd(ctx, ctx.sym['D_80071DB8'], 0x100)
    ctx.args[0] = rng.randrange(0, 8)


def _scene(ctx, graph):
    """D_800D26F8[0] -> scene (+0x38 -> object, +0x2C graph, words 0 and 8 = position)."""
    rng = ctx.rng
    scene = ctx.hscratch(0x80)
    obj = ctx.hscratch(0x100)
    _rnd(ctx, scene, 0x80)
    _rnd(ctx, obj, 0x100)
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x2C, graph)
    ctx.w32(obj, rng.choice([0, 0x7FFF, 0x8000, 0xFFFFFFFF, 0x80000000, rng.getrandbits(32)]))
    ctx.w32(obj + 8, rng.choice([0, 0x7FFF, 0x8000, 0xFFFFFFFF, 0x80000000, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    return scene, obj


def cursor_place(ctx):
    """func_800C0640(unused, c) / func_800C075C(unused, c): the screen kind picks the position source."""
    rng = ctx.rng
    _kind(ctx)
    _scene(ctx, 0)
    ctx.w32(ctx.sym['D_8007C878'], rng.choice([0, 0, 0x40, 0x1234, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_8007C87C'], rng.choice([0, 0, 0x40, 0x4321, rng.getrandbits(32)]))
    for k in range(3):
        ctx.w32(0x80077FF0 + 4 * k, rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    ctx.args[1] = _cursor(ctx)


def cursor_pick(ctx):
    """func_800C0814(unused, c): the picked entry is 0xFF (nothing) or something else."""
    c = _cursor(ctx)
    ctx.w16(c + 0x22, ctx.rng.choice([0xFF, 0xFF, 0, 5, 0xFFFF, 0x100, ctx.rng.getrandbits(16)]))
    ctx.args[1] = c


def cursor_open(ctx):
    """func_800C0844(a, b): the cursor is placed only when its x is 0."""
    rng = ctx.rng
    _cursor(ctx)
    ctx.w16(ctx.sym['D_800D1DE6'], rng.choice([0, 0, 0, 5, 0xFFFF]))
    _kind(ctx)
    _scene(ctx, 0)


def cursor_move(ctx):
    """func_800C0894 / 08C0 / 08EC / 0918(unused, c)."""
    ctx.args[1] = _cursor(ctx)


def _cbs(ctx):
    vt = ctx.hscratch(0x20)
    for off, name in ((0, 'Ovl5Fn00'), (4, 'Ovl5Fn04'), (8, 'Ovl5Fn08'), (0xC, 'Ovl5Fn0C'), (0x10, 'Ovl5Fn10')):
        ctx.w32(vt + off, ctx.cb(name))
    ctx.w32(ctx.sym['D_800D3DC0'], vt)
    ctx.rets['Ovl5Fn0C'] = lambda m: m.rng.choice([0x80100000, 0x80100400, 0])
    return vt


def info_text(ctx):
    """func_800C0944(): the four coordinate lines (strings behind D_80071EA8..) or the hint record 6."""
    rng = ctx.rng
    _cbs(ctx)
    _kind(ctx)
    ctx.w16(ctx.sym['D_800D275E'], _s16(rng.choice([0, 884, 885, 886, 900, 901, 902, -885, -1, 1, 4000, -4000, 0x7FFF, -0x8000,
                                                     rng.randrange(-3000, 3000)])))
    for i, sym in enumerate(('D_80071EA8', 'D_80071EAC', 'D_80071EB0', 'D_80071EB4')):
        s = ctx.hscratch(16)
        txt = bytes(rng.choice(b'ABCXYZ019') for _ in range(rng.randrange(0, 7))) + b'\0'
        ctx.wbytes(s, txt)
        ctx.w32(ctx.sym[sym], s)
    base = ctx.sym['D_800D1BAC']
    _rnd(ctx, base + 6 * 54, 54)
    ctx.w16(base + 6 * 54, rng.choice([0, 1, 3]))


def info_pick(ctx):
    """func_800C0AB8(a0, a1, a2, c): hit test of the cursor against the map rectangles."""
    rng = ctx.rng
    _cbs(ctx)
    _kind(ctx)
    ctx.w16(ctx.sym['D_800D275E'], _s16(rng.choice([0, 884, 885, 886, 900, 901, 902, -885, -1, 1, 4000, -4000, 0x7FFF, -0x8000,
                                                     rng.randrange(-3000, 3000)])))
    ctx.w16(ctx.sym['D_800D1D16'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_800D1D18'], rng.getrandbits(16))
    ctx.rets['func_800328C0'] = lambda m: m.rng.choice([0xFF, 0xFF, 0, 3, 0x1FF, 0xFFFF, m.rng.getrandbits(16)])
    ctx.rets['Level_GetDataWord'] = lambda m: m.rng.getrandbits(32)
    ctx.args[3] = _cursor(ctx)


def cursor_step(ctx):
    """func_800C0C80(a, b): the pad masks D_80082B7A / 78 / 76 / 74 against the held buttons D_80082B46[0]."""
    rng = ctx.rng
    pad = rng.getrandbits(16)
    ctx.w16(ctx.sym['D_80082B46'], pad)
    for sym in ('D_80082B7A', 'D_80082B78', 'D_80082B76', 'D_80082B74'):
        ctx.w16(ctx.sym[sym], rng.choice([0, pad, pad, 1 << rng.randrange(16), rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 1, -1, 5, -5, 0x7FFFFFF, -0x8000000, rng.randrange(-300, 300)]) & 0xFFFFFFFF
    ctx.args[1] = rng.choice([0, 1, 0xFE, 0xFF, 0x100, 0xFEFF, 0xFF00, 0xFF01, 0xFFFF, 0x20, 0x40, 0x3F, 0x1F, 0x80,
                              rng.getrandbits(16) & ~0x3F, rng.getrandbits(16), rng.getrandbits(16) & ~0x1F])


def ovl5_run(ctx):
    """OVERLAY5_Run(level): func_8002DDAC returns the function table or 0."""
    rng = ctx.rng
    vt = _cbs(ctx)
    ctx.rets['func_8002DDAC'] = lambda m: rng_choice(m, vt)
    ctx.args[0] = rng.choice([0, 1, 5, 0xFFFF, 0x10000, 0x12345, rng.getrandbits(32)])


def rng_choice(m, vt):
    return m.rng.choice([0, vt, vt])


def ovl5_clear(ctx):
    """OVERLAY5_Clear(): the entry's buffer is cleared, bit 9 of Core_Flags too."""
    _cbs(ctx)
    ctx.w32(ctx.sym['D_8006230C'], ctx.rng.getrandbits(32))
    ctx.w32(ctx.sym['Core_Flags'], ctx.rng.getrandbits(32))


def ovl5_timed(ctx):
    """func_800C0E30(): two GetRCnt reads around overlay-5 function 2."""
    _cbs(ctx)
    ctx.rets['GetRCnt'] = lambda m: m.rng.choice([0, 5, 0xFFFFFFFF, m.rng.getrandbits(32)])
    ctx.w32(ctx.sym['D_800D3DB0'], ctx.rng.getrandbits(8))


def cmd_code(ctx):
    """func_800C0ED0(a): command codes around 0x29..0x30."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x28, 0x31, 0, 0xFFFF, rng.getrandbits(16)])


def kind_obj(ctx):
    """func_800C0F28 / func_800C0F6C(obj): flags at 0x58, the kind record behind +0x34 selects a 12 byte record of D_800D1FB8."""
    rng = ctx.rng
    base = ctx.sym['D_800D1FB8']
    _rnd(ctx, base, 12 * 8)
    obj = ctx.hscratch(0x80)
    k = ctx.hscratch(0x10)
    _rnd(ctx, obj, 0x80)
    _rnd(ctx, k, 0x10)
    ctx.w8(k + 8, rng.randrange(0, 8))
    ctx.w32(obj + 0x34, k)
    ctx.w32(obj + 0x58, rng.choice([0, 0x2000, 0x2000, 0xFFFFDFFF, rng.getrandbits(32)]))
    ctx.args[0] = obj


def _graph(ctx, n=None, cur=None):
    """A path graph: count at 0x210, node array behind 0x244; D_800D3DE5 holds the current step number."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 3, 5, 8]) if n is None else n
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    nodes = ctx.hscratch(16 * 256)
    cur = rng.choice([0x20, 0x21, 0x1F, 0x9F, 0xA0, 0x7F, 0xFF, 0x00, 0x05, 0x85, rng.getrandbits(8)]) if cur is None else cur
    ctx.w8(ctx.sym['D_800D3DE5'], cur)
    pool = [cur, cur, cur ^ 0x80, (cur + 1) & 0xFF, 0x20, 0xA0, rng.getrandbits(8)]
    for i in range(max(n, 1) + 2):
        o = nodes + 16 * i
        _rnd(ctx, o, 16)
        for k in range(4):
            ctx.w8(o + 0xA + k, rng.choice([0xFF, 0xFF, rng.randrange(0, max(n, 1)), rng.randrange(0, max(n, 1))]))
        ctx.w8(o + 0xE, rng.choice([0xFF, 0xFF, 0, 5, 0xFE, rng.getrandbits(8)]))
        ctx.w8(o + 0xF, rng.choice(pool))
    ctx.w16(g + 0x210, n)
    ctx.w32(g + 0x244, nodes)
    return g


def graph_arg(ctx):
    """func_800C0F9C(g) / func_800C13D4(g): one graph."""
    g = _graph(ctx)
    ctx.rets['func_800C0FEC'] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001])
    ctx.rets['@graphs'] = [_graph(ctx), _graph(ctx)]
    ctx.args[0] = g


def graph_known(ctx):
    """func_800C0FEC(g) / func_800C1070(g): the scene's graph and the registered list D_800D3DE8 (count D_800D3E04)."""
    rng = ctx.rng
    g0 = _graph(ctx, 1)
    _scene(ctx, g0)
    k = rng.choice([0, 0, 1, 2, 3, 6])
    ctx.w8(ctx.sym['D_800D3E04'], k)
    lst = [rng.choice([g0, 0x80100000 + 0x100 * rng.randrange(0, 8)]) for _ in range(7)]
    for i in range(7):
        ctx.w32(ctx.sym['D_800D3DE8'] + 4 * i, lst[i])
    ctx.args[0] = rng.choice([g0, lst[rng.randrange(0, 7)], lst[0], 0x80100000 + 0x100 * rng.randrange(0, 8), 0x80101000])


def graph_rebuild(ctx):
    """func_800C1110(g): the nodes in use register their graphs (func_800C34E4, real func_800C1070), unused ones are cleared."""
    rng = ctx.rng
    g = _graph(ctx)
    _kind(ctx, [0, 0x10, 0x11, 0x12, 0xF, 0x10, 0x11])
    ctx.w8(ctx.sym['D_800D3E04'], rng.choice([0, 3, 7]))
    ctx.rets['@graphs'] = [0x80100000 + 0x100 * i for i in range(4)]
    ctx.args[0] = g


def node_mark(ctx):
    """func_800C1238(n, mask)."""
    rng = ctx.rng
    n = ctx.hscratch(0x10)
    _rnd(ctx, n, 0x10)
    b = rng.getrandbits(8)
    ctx.w8(n + 0xF, b)
    ctx.w8(ctx.sym['D_800D3DE5'], rng.choice([0, 0x20, 0x7F, 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = n
    ctx.args[1] = rng.choice([b, b ^ 0x80, b ^ 0x7F, rng.getrandbits(32)])


def graph_step(ctx):
    """func_800C126C(g, start)."""
    rng = ctx.rng
    ctx.args[0] = _graph(ctx)
    ctx.args[1] = rng.choice([0, 1, 2, 3, 7, 0xFF, 0x100, 0x105, rng.getrandbits(32)])


def graph_obj(ctx):
    """func_800C1548(s): the slot's object holds the graph (+0x2C) and a counter (+0xAC)."""
    rng = ctx.rng
    g = _graph(ctx)
    n = ctx.r32(g + 0x210) & 0xFFFF
    s = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x100)
    _rnd(ctx, obj, 0x100)
    ctx.w32(s + 0x38, obj)
    ctx.w32(obj + 0x2C, g)
    ctx.w16(obj + 0xAC, rng.choice([0, 0xC8, 0xC9, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['func_800C0FEC'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000])
    ctx.rets['func_800C26F0'] = lambda m: m.rng.choice([0, 1, max(n - 1, 0), n, n + 1, 0x101, 0x100 + n, m.rng.getrandbits(32)])
    ctx.args[0] = s


def slot_pair(ctx):
    """func_800C1628(): the slot of func_800C15E8 (or none) and the word 0x4C of its object."""
    rng = ctx.rng
    s = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x100)
    _rnd(ctx, obj, 0x100)
    ctx.w32(s + 0x38, obj)
    ctx.w32(obj + 0x4C, rng.choice([0x5FF, 0x600, 0x601, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, rng.getrandbits(32)]))
    ctx.rets['func_800C15E8'] = lambda m: m.rng.choice([0, s, s])


def word_store(ctx):
    """func_800C15E8 / 15F8 / 1608 / 1618: a word of D_800D2108 / D_800D210C."""
    ctx.w32(ctx.sym['D_800D2108'], ctx.rng.getrandbits(32))
    ctx.w32(ctx.sym['D_800D210C'], ctx.rng.getrandbits(32))


def queue_walk(ctx, rets_limit):
    """The object queue D_800D2AAC for func_800C166C / func_800C17EC: slots (flags at 0x36, object at 0x38, next at 0)."""
    rng = ctx.rng
    q = ctx.hscratch(0x10)
    _rnd(ctx, q, 0x10)
    a = ctx.hscratch(0x100)
    _rnd(ctx, a, 0x100)
    n = rng.choice([0, 1, 2, 3, 4])
    slots = [ctx.hscratch(0x40) for _ in range(n)]
    for i, s in enumerate(slots):
        _rnd(ctx, s, 0x40)
        obj = a if rng.random() < 0.25 else ctx.hscratch(0x100)
        if obj != a:
            _rnd(ctx, obj, 0x100)
        ctx.w32(s, slots[i + 1] if i + 1 < n else 0)
        ctx.w16(s + 0x36, rng.choice([0x500, 0x500, 0x500, 0x501, 0x5FF, 0x400, 0x600, 0, rng.getrandbits(16)]))
        ctx.w32(s + 0x38, obj)
        ctx.w32(obj + 0x58, rng.choice([0, 0x20000, 0xFFFFFFFF, 0xFFFDFFFF, rng.getrandbits(32)]))
    ctx.w32(q, slots[0] if n else 0)
    ctx.w32(q + 8, rng.getrandbits(32))
    ctx.w32(ctx.sym['D_800D2AAC'], q)
    ctx.rets['func_800C85B4'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x10000, 0x10001])
    ctx.rets['func_800C8604'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000])
    ctx.rets['func_800C2D54'] = rets_limit
    return a


def near_mark(ctx):
    """func_800C166C(limit, a): the distance of func_800C2D54 is compared (unsigned) with the limit."""
    rng = ctx.rng
    limit = rng.choice([0xE00, 0xE00, 5, 0, 0xFFFFFFFF, rng.getrandbits(32)])
    a = queue_walk(ctx, lambda m: m.rng.choice([0, 5, limit - 1, limit, limit + 1, 0xDFF, 0xE00, 0xFFFFFFFF, 0x80000000,
                                                m.rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.args[0] = limit
    ctx.args[1] = a


def near_set(ctx):
    """func_800C17EC(a): objects closer than 0x1400 (signed) get a."""
    a = queue_walk(ctx, lambda m: m.rng.choice([0, 0x13FF, 0x1400, 0x1401, -1, -0x1400, 0x7FFFFFFF, 0x80000000, m.rng.getrandbits(32)])
                   & 0xFFFFFFFF)
    ctx.args[0] = a


def actor_setup(ctx):
    """func_800C1798(a)."""
    ctx.args[0] = ctx.hscratch(0x40)


def table_add(ctx):
    """func_800C18D8(v): the table D_800D3E08 takes at most 10 entries."""
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800D2122'], rng.choice([0, 1, 5, 9, 10, 11, 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = rng.getrandbits(32)


SETUPS = {
    'func_800C0530': hint_rec,
    'func_800C0640': cursor_place,
    'func_800C075C': cursor_place,
    'func_800C0814': cursor_pick,
    'func_800C0844': cursor_open,
    'func_800C0894': cursor_move,
    'func_800C08C0': cursor_move,
    'func_800C08EC': cursor_move,
    'func_800C0918': cursor_move,
    'func_800C0944': info_text,
    'func_800C0AB8': info_pick,
    'func_800C0C80': cursor_step,
    'OVERLAY5_Run': ovl5_run,
    'OVERLAY5_Clear': ovl5_clear,
    'func_800C0E30': ovl5_timed,
    'func_800C0ED0': cmd_code,
    'func_800C0F28': kind_obj,
    'func_800C0F6C': kind_obj,
    'func_800C0F9C': graph_arg,
    'func_800C0FEC': graph_known,
    'func_800C1070': graph_known,
    'func_800C1110': graph_rebuild,
    'func_800C1238': node_mark,
    'func_800C126C': graph_step,
    'func_800C13D4': graph_arg,
    'func_800C1548': graph_obj,
    'func_800C15E8': word_store,
    'func_800C15F8': word_store,
    'func_800C1608': word_store,
    'func_800C1618': word_store,
    'func_800C1628': slot_pair,
    'func_800C166C': near_mark,
    'func_800C1798': actor_setup,
    'func_800C17EC': near_set,
    'func_800C18D8': table_add,
}
