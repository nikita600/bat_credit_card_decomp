"""difftest setups for src/reimpl/ovl5/ovl5_batcomp2.c, part 4 (drawing helpers, the list line / detail views, entry
points and the driver glue); merged by difftest_setups_ovl5.py."""
from difftest_setups_ovl5 import _state
from difftest_setups_ovl5_c import _rec, _page

STACK_ARGS = {'DrawPrim': {0: 0x18}, 'func_8002B0A0': {0: 0}, 'func_8002AE54': {0: 0}, 'func_8002B258': {0: 0, 1: 8, 2: 3}}

STACK_TOP = 0x801F0000


def _zstack(ctx):
    """Zeroes the stack area below the initial sp: uninitialised locals (primitive tags) are 0 in both machines."""
    ctx.wbytes(STACK_TOP - 0x100 - 0x400, bytes(0x500))


def _strings(ctx, n=6):
    rng = ctx.rng
    out = []
    for _ in range(n):
        a = ctx.hscratch(0x60)
        ctx.wbytes(a, rng.choice([b'', b'A', b'HELLO', b'WORLD OF BATS', b'A\\nB', b'x\nz', b'\\n', b'Q\\']) + b'\0')
        out.append(a)
    return out


def _big(ctx, strs=None):
    """The state with its tables: picture pointers (0x24), sub pictures (0x554), texts (0x8DD4), the driver table."""
    rng = ctx.rng
    st = _state(ctx, 0x9430)
    strs = strs or _strings(ctx)
    blocks = [ctx.hscratch(0x40) for _ in range(3)]
    for i in range(300):
        ctx.w32(st + 0x24 + 4 * i, rng.choice([0] + blocks))
    for i in range(256):
        ctx.w32(st + 0x554 + 4 * i, rng.choice([0, 0] + blocks))
    for i in range(0x400):
        ctx.w32(st + 0x8DD4 + 4 * i, rng.choice(strs))
    ctx.w32(st + 0x20, ctx.hscratch(0x40))
    ctx.w16(st + 0x4D8, rng.choice([0xFFFF, 0xFFFF, 0, 5, 0x1234]))
    ctx.w16(st + 0x4DC, rng.choice([0, 0, 1]))
    ctx.w16(st + 0x4DE, rng.choice([0xFFFF, 0, 1, 2, 7]))
    ctx.w16(st + 0x4E0, rng.getrandbits(16))
    ctx.w32(st + 0x4D4, rng.choice([0, 0, blocks[0]]))
    ctx.w32(st + 0x550, rng.choice([0, 0, 5]))
    for off in (0x4F8, 0x4FA, 0x508, 0x50A, 0x512, 0x51C, 0x51E, 0x538):
        ctx.w16(st + off, rng.choice([0, 1, 0x40, 0x100, 0x1FF, rng.getrandbits(16)]))
    vt = ctx.hscratch(0x40)
    for off, name in ((0, 'BcFn00'), (4, 'BcFn04'), (8, 'BcFn08'), (0xC, 'BcFn0C'), (0x14, 'BcFn14'), (0x18, 'BcFn18'),
                      (0x1C, 'BcFn1C'), (0x20, 'BcFn20'), (0x24, 'BcFn24'), (0x28, 'BcFn28')):
        ctx.w32(vt + off, ctx.cb(name))
    ctx.w32(ctx.sym['D_8001544C'], vt)
    for n in ('BcFn0C', 'BcFn14', 'BcFn18', 'BcFn1C', 'BcFn20', 'BcFn24', 'BcFn28'):
        ctx.rets[n] = (lambda m: m.rng.choice([0, 1, 5, 0x10, 0x11, 0x10000, m.rng.getrandbits(16)]))
    ctx.rets['BcFn08'] = lambda m: m.rng.choice(strs)
    tbl = ctx.hscratch(0x60)
    for name_off, nm in ((0x40, 'func_80043390'), (0x44, 'func_8003E814'), (0x48, 'func_8004A720')):
        ctx.w32(tbl + name_off, ctx.sym[nm])
    ctx.w32(st + 0x9414, tbl)
    ctx.w16(ctx.sym['D_800158AA'], rng.getrandbits(16))
    return st


def _draw_state(ctx):
    """Ordering table with room on both sides, the primitive buffer, the draw buffer and the texture record."""
    rng = ctx.rng
    ot = ctx.hscratch(0x1200)
    ctx.w32(ctx.sym['D_8006A08C'], ot + 0x900 if rng.random() < 0.9 else 0)
    ctx.w32(ctx.sym['D_800D1BA4'], 0 if rng.random() < 0.9 else ot)
    ctx.w32(ctx.sym['D_8006A098'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['D_80069FC8'], rng.choice([0, 1, 255]))
    b = ctx.hscratch(0xC0)
    for off in range(0, 0xC0, 4):
        ctx.w32(b + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['D_8006A090'], b)
    tex = ctx.hscratch(0x800)
    for off in range(0, 0x800, 4):
        ctx.w32(tex + off, rng.getrandbits(32))
    ctx.rets['Texture_GetUnkOffset'] = lambda m: tex
    tbl = ctx.sym['D_800D1BAC']
    for off in range(0, 8 * 54, 2):
        ctx.w16(tbl + off, rng.choice([0, 1, 0x10, 0x20, 0x40, 0x60, 0x80, 0xE0, rng.randrange(0, 0x100)]))
    return tex


def small_btn(ctx):
    """func_800123B4 / func_80012474 / func_80012534(a, b) with the cursor limits."""
    rng = ctx.rng
    st = _state(ctx)
    for off in (0x540, 0x542, 0x544, 0x546):
        ctx.w16(st + off, rng.choice([0, 0x20, 0x40, 0x100, 0x7FE0, 0x8000, 0xFFE0, rng.getrandbits(16)]))
    a = ctx.hscratch(0x30)
    ctx.w16(a + 0x14, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = ctx.hscratch(0x30)
    _rec(ctx, 4)


def button(ctx):
    """func_800125E8(x, y, state, unused, text, flag)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    tex = _draw_state(ctx)
    x, y, s = ctx.hscratch(4), ctx.hscratch(4), ctx.hscratch(4)
    ctx.w16(x, rng.choice([0, 8, 0x100, rng.getrandbits(16)]))
    ctx.w16(y, rng.choice([0, 8, 0x80, 0xFFF0, rng.getrandbits(16)]))
    ctx.w16(s, rng.choice([0, 4, 5, 0xFFFF, rng.getrandbits(16)]))
    ctx.args[0], ctx.args[1], ctx.args[2] = x, y, s
    ctx.args[3] = rng.getrandbits(32)
    ctx.args[4] = _strings(ctx, 1)[0]
    ctx.args[5] = rng.choice([0, 1, 0x10000, 0x10001, rng.getrandbits(16)])


def button_c(ctx):
    """func_80012874(x, y, c): c->h4 indexes the name table."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    _draw_state(ctx)
    x, y, c = ctx.hscratch(4), ctx.hscratch(4), ctx.hscratch(0x10)
    ctx.w16(x, rng.getrandbits(16))
    ctx.w16(y, rng.getrandbits(16))
    ctx.w16(c, rng.choice([0, 4, 5]))
    ctx.w16(c + 4, rng.choice([0, 1, 2, 7, 0x10, 0x20]))
    ctx.args[0], ctx.args[1], ctx.args[2] = x, y, c
    ctx.rets['func_800125E8'] = lambda m: 0


def button_rec(ctx):
    """func_800128B0 / func_8001292C(x, y, rec, unused)."""
    rng = ctx.rng
    _zstack(ctx)
    _big(ctx)
    _draw_state(ctx)
    x, y, c = ctx.hscratch(4), ctx.hscratch(4), ctx.hscratch(0x20)
    ctx.w16(x, rng.getrandbits(16))
    ctx.w16(y, rng.getrandbits(16))
    ctx.w16(c, rng.choice([0, 4]))
    ctx.w16(c + 2, rng.choice([0, 1, 2, 5, 0x10]))
    ctx.w16(c + 0x14, rng.choice([0, 1, 0xFFFF, 5]))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = x, y, c, rng.getrandbits(32)
    ctx.rets['func_800125E8'] = lambda m: 0


def toggle_rec(ctx):
    """func_800129E0(rec): rec->f14 sometimes already in the list of four."""
    rng = ctx.rng
    st = _state(ctx)
    r = ctx.hscratch(0x20)
    v = rng.choice([0, 1, 5, 0xFF, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(r + 0x14, v)
    for i in range(4):
        ctx.w16(st + 0x4E8 + 2 * i, rng.choice([0xFF, 0xFF, v, 1, 2, rng.getrandbits(16)]))
    ctx.args[0] = r


def pic_slot(ctx):
    """func_80012A94(data, name) / func_800140CC(data, name)."""
    rng = ctx.rng
    _state(ctx, 0x9430)
    name = ctx.hscratch(0x20)
    ctx.wbytes(name, rng.choice([b'0', b'7', b'299', b'300', b'12', b'x255', b'x0', b'1', b'#17', b'299x', b'x']) + b'\0')
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = name
    ctx.rets['Core_NumStrToInt'] = lambda m: m.rng.choice([0, 1, 5, 255, 256, 299, 300, 0x10000 + 7, m.rng.getrandbits(8)])


def upload(ctx):
    """func_80012B28(x, y, src)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx, 0x9430)
    ctx.args[0] = rng.choice([0, 0x20, 0xFFE0, 0x7FF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x20, 0xFFE0, rng.getrandbits(16)])
    ctx.args[2] = rng.choice([0, ctx.hscratch(0x40)])


def grid(ctx):
    """func_80012C80(x0, y0, pos): pos points at two s16."""
    rng = ctx.rng
    _big(ctx)
    p = ctx.hscratch(8)
    ctx.w16(p, rng.choice([0, 1, 31, 32, 33, 0x1F0, 0x280, 0x27F, 0xFFE0, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(p + 2, rng.choice([0, 1, 31, 32, 0x1D0, 0x1E0, 0xFFE0, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[2] = p
    ctx.rets['func_80012B28'] = lambda m: 0


def big_pic(ctx):
    """func_80012DE4(cx, cy, w, h, which)."""
    rng = ctx.rng
    _zstack(ctx)
    st = _big(ctx)
    ctx.args[0] = rng.choice([0, 0x80, 0xA0, 0xFFF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x78, 0xFFF0, rng.getrandbits(16)])
    ctx.args[2] = rng.choice([0, ONE_, 0x1666, 0x2000, 0xFFFF, rng.randrange(0, 0x3000)])
    ctx.args[3] = rng.choice([0, ONE_, 0x1666, 0x2000, rng.randrange(0, 0x3000)])
    ctx.args[4] = rng.choice([0, 1, 5, 0xFF, 0x10000, 0x10001, rng.getrandbits(8)])
    ctx.w32(st + 0x4D4, rng.choice([0, ctx.r32(st + 0x554 + 4 * (ctx.args[4] & 0xFFFF))]))


ONE_ = 4096


def sprite_or_model(ctx):
    """func_80013050(x, y, rec, obj)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    _draw_state(ctx)
    rec = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(rec + off, rng.getrandbits(32))
    ctx.w16(rec, (ctx.r32(rec) & ~7) | rng.choice([0, 1, 2, 2, 3, 4, 5, 6, 7]))
    ctx.args[0] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[2] = rec
    ctx.args[3] = ctx.hscratch(0x30)
    ctx.rets['Texture_GetUnkOffset'] = lambda m: ctx.sym['D_800D1BAC']
    ctx.w32(ctx.sym['D_800D3DB8'], rng.getrandbits(32))


def has_picture(ctx):
    rng = ctx.rng
    for i in range(0x100):
        ctx.w8(ctx.sym['D_800D28A0'] + i, rng.choice([0, 0, 1, 2]))
    ctx.args[0] = rng.choice([0, 1, 2, 5, 6, 11, 12, 13, 16, 17, 23, 24, 25, 26, 0x1A, 0x10001, rng.getrandbits(5)])
    ctx.rets['func_800BE5E0'] = lambda m: m.rng.choice([0, 1, 5, 0xFF, 0x100, 0x10003, m.rng.getrandbits(8)])


def line(ctx):
    """func_80013200(yp, unused, item, page)."""
    rng = ctx.rng
    _zstack(ctx)
    _big(ctx)
    _draw_state(ctx)
    recs = _rec(ctx, 4)
    for r in recs:
        ctx.w8(r + 0xB, rng.choice([0, 0x80, 0xFF, rng.getrandbits(8)]))
        ctx.w16(r, rng.choice([0x0C00, 0x0C00 | 6 << 9, 6 << 9, 0, 0x5555, rng.getrandbits(16)]))
    yp = ctx.hscratch(4)
    ctx.w16(yp, rng.choice([0, 0x40, 0x80, 0xC0, 0x100, 0x140, 0x1C0, 0xFFC0, rng.getrandbits(16)]))
    item = ctx.hscratch(0x30)
    ctx.w16(item, rng.choice([0, 4, 4, 4, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(item + 0x14, rng.getrandbits(16))
    page = _page(ctx)
    ctx.w16(page + 0x14, rng.getrandbits(16))
    ctx.w8(page + 0xA, rng.choice([0, 0, 0, 1, rng.getrandbits(8)]))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = yp, rng.getrandbits(32), item, page
    ctx.rets['func_80013180'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['func_800BE5E0'] = lambda m: m.rng.choice([0, 1, 5, 0xFF, 0x100, m.rng.getrandbits(8)])
    ctx.rets['func_80013050'] = lambda m: 0
    for i in range(0x100):
        ctx.w8(ctx.sym['D_800D28A0'] + i, rng.getrandbits(8))
    ctx.w32(ctx.sym['D_80071FC4'], rng.choice(_strings(ctx, 2)))


def group(ctx):
    """func_8001372C(rec): rec[5] is the group record."""
    rng = ctx.rng
    _big(ctx)
    rec = ctx.hscratch(0x20)
    ctx.w8(rec + 5, rng.getrandbits(8))
    ctx.args[0] = rec
    g = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(g + off, rng.getrandbits(32))
    ctx.w16(g, rng.choice([0x2000, 0x2005, 0x4000, 0, 0x23FF, 0x2400, rng.getrandbits(16)]))
    ctx.w16(g + 0xA, rng.choice([0x40, 0, 0x41, 0xFF, rng.getrandbits(16)]))
    ctx.rets['func_800BED90'] = lambda m: 0 if m.rng.random() < 0.2 else g


def detail(ctx):
    """func_800137FC(pidx, a1, a2, rec, mode, arg, sel, extra)."""
    rng = ctx.rng
    _zstack(ctx)
    st = _big(ctx)
    _draw_state(ctx)
    rec = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(rec + off, rng.getrandbits(32))
    ctx.w16(rec, rng.choice([0, 0x2000, 0x2008, 0x8000, 0xA008, 0x2000 | (1 << 3), 0x8000 | (1 << 3), rng.getrandbits(16)]))
    ctx.rets['func_800A2930'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['func_800BEE14'] = lambda m: m.rng.choice([0, 1, 5, 0x3FF, 0x10005])
    ctx.w32(ctx.sym['D_80069D7C'], rng.choice([0, 4, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(st + 0x1E, rng.choice([0, 1, 2]))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 5, 7, 0x10001])
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = rng.getrandbits(32)
    ctx.args[3] = rec
    ctx.args[4] = rng.choice([2, 2, 5, 6, 7, 0, 1, 3, 4, 8, 0x10005, 0x10002])
    ctx.args[5] = rng.choice([0, 1, 0x40, 0x3F, 0xFF, 0x10001, rng.getrandbits(8)])
    ctx.args[6] = rng.choice([0xFF, 0xFF, 0, 5, 0x100, 0x3FF, 0x10005])
    ctx.args[7] = rng.getrandbits(32)
    ctx.rets['func_80012C80'] = lambda m: 0
    ctx.rets['func_80012DE4'] = lambda m: 0


def dispatch(ctx):
    """func_80013F1C(a0, a1, item, page)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    recs = _rec(ctx, 3)
    for r in recs:
        ctx.w8(r + 0xB, rng.getrandbits(8))
    item = ctx.hscratch(0x30)
    ctx.w16(item, rng.choice([0, 4, 4, 5, rng.getrandbits(16)]))
    ctx.w16(item + 0x14, rng.getrandbits(16))
    page = ctx.hscratch(0x30)
    ctx.w16(page + 0x20, rng.choice([0, 1, 2, 3, 4, 0xFFFF]))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = ctx.hscratch(8), rng.getrandbits(32), item, page
    for f in ('func_80013200', 'func_800137FC', 'func_80010264'):
        ctx.rets[f] = lambda m: 0


def init_ovl(ctx):
    """func_80014114(a0): the entry point that loads everything."""
    rng = ctx.rng
    _zstack(ctx)
    ctx.w16(ctx.sym['D_800D1BA8'], rng.choice([0xFF, 0xFF, 0, 5]))
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2]))
    state = ctx.hscratch(0x9430)
    for off in range(0, 0x9430, 4):
        ctx.w32(state + off, rng.getrandbits(32))
    big = [ctx.hscratch(0x100)]
    allocs = [state, ctx.hscratch(0x100), ctx.hscratch(0x100), ctx.hscratch(0x100)]
    seq = iter(allocs)
    def alloc(m):
        n = getattr(m, '_nalloc', 0)
        m._nalloc = n + 1
        if m.rng.random() < 0.02:
            return 0
        return state if n == 0 else m.rng.choice(allocs[1:])
    ctx.rets['Memory_Alloc'] = alloc
    ctx.rets['func_8004E4EC'] = lambda m: m.rng.choice([1] * 12 + [0, 0x10000])
    ctx.rets['func_8004E678'] = lambda m: m.rng.choice([1] * 12 + [0, 0x10000])
    ctx.rets['func_8002CC0C'] = lambda m: m.rng.choice([0] * 14 + [1])
    ctx.rets['Mcd_GetSubFileSize'] = lambda m: m.rng.choice([0, 1, 0x100, 0x1000] + [0x100] * 10)
    ctx.rets['Asset_Setup_2'] = lambda m: m.rng.choice([0] * 14 + [1])
    vt = ctx.hscratch(0x40)
    for off, name in ((0, 'BcFn00'), (4, 'BcFn04')):
        ctx.w32(vt + off, ctx.cb(name))
    ctx.rets['func_8002DDAC'] = lambda m: vt
    ctx.w32(ctx.sym['D_80069D7C'], rng.choice([0, 0x200, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_800155D0'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80082B46'], rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 1, 0x10, rng.getrandbits(16)])
    ctx.rets['func_80011100'] = lambda m: 0
    ctx.rets['func_8002C59C'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['func_8004F854'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['func_8003ABC4'] = lambda m: m.rng.getrandbits(8)


def exit_ovl(ctx):
    rng = ctx.rng
    _big(ctx)
    ctx.w32(ctx.r32(ctx.sym['D_800159A0']), rng.getrandbits(32))
    ctx.w16(ctx.r32(ctx.sym['D_800159A0']) + 4, rng.getrandbits(16))
    ctx.w16(ctx.r32(ctx.sym['D_800159A0']) + 6, rng.getrandbits(16))


def frame(ctx):
    """func_8001474C(): the per frame update."""
    rng = ctx.rng
    st = _big(ctx)
    ctx.w16(st + 0x4DC, rng.choice([0, 1]))
    ctx.w16(st + 0x10, rng.getrandbits(16))
    ctx.w16(st + 0x12, rng.getrandbits(16))
    ctx.w16(st + 0x1C, rng.choice([0xFFFF, 5, 0]))
    ctx.w8(st + 0x1A, rng.getrandbits(8))
    ctx.w8(st + 0x1B, rng.getrandbits(8))
    for n in ('D_800D28C4', 'D_800D28C5', 'D_800D28C6', 'D_800D28C2', 'D_800D28AE'):
        ctx.w8(ctx.sym[n], rng.choice([0, 1, 5, 0x20, 0x21, 0x3B, 0xFF, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['D_80082B46'], rng.choice([0xFFFF, 0xFFFF, 5, 0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_800159B2'], rng.choice([0, 0, 1, 3]))
    ctx.w16(ctx.sym['D_800159B0'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_8001661C'], rng.getrandbits(16))
    ctx.rets['func_8003EC9C'] = lambda m: m.rng.choice([ctx.sym['D_800157DC'], 0x80100000, 0])


def ovl4_call(ctx):
    """func_80014A18(a, b) / func_80014AAC() / func_80014AEC(a, b): the table of the minigame overlay."""
    rng = ctx.rng
    _big(ctx)
    tbl = ctx.hscratch(0x60)
    for off, nm in ((0x40, 'func_80043390'), (0x44, 'func_8003E814'), (0x48, 'func_8004A720')):
        ctx.w32(tbl + off, ctx.sym[nm])
    ctx.rets['func_8002DDAC'] = lambda m: 0 if m.rng.random() < 0.3 else tbl
    if len(ctx.args) >= 2:
        ctx.args[0] = rng.getrandbits(32)
        ctx.args[1] = rng.getrandbits(32)


def message(ctx):
    """func_80014B48() / func_80014BA4(a) / func_80014C5C(a)."""
    rng = ctx.rng
    st = _big(ctx)
    ctx.w16(st + 0x4DE, rng.choice([0xFFFF, 0, 1, 7]))
    ctx.w32(ctx.sym['D_80071DEC'], _fmt(ctx))
    if ctx.args:
        ctx.args[0] = rng.choice([0, 1, 0x11, 0x10, 5, rng.getrandbits(16)])
    ctx.w16(ctx.sym['D_80082B46'], rng.getrandbits(16))
    ctx.rets['func_80010EE0'] = lambda m: 0


def _fmt(ctx):
    a = ctx.hscratch(0x20)
    ctx.wbytes(a, ctx.rng.choice([b'LINE %d', b'N%d', b'%d']) + b'\0')
    return a


def clear_flag(ctx):
    _big(ctx)


def page_fn(ctx):
    """func_80014CE8(page)."""
    rng = ctx.rng
    st = _big(ctx)
    _zstack(ctx)
    _draw_state(ctx)
    page = rng.choice([ctx.sym['D_8001568C'], ctx.hscratch(0x40)])
    if page != ctx.sym['D_8001568C']:
        for off in range(0, 0x40, 4):
            ctx.w32(page + off, rng.getrandbits(32))
    ctx.w16(page + 0x20, rng.choice([0, 1, 2, 3, 0xFFFF]))
    ctx.w16(page + 0x22, rng.getrandbits(16))
    ctx.w16(page + 0x14, rng.choice([0, 0x20, 0x40, 1, 0x1F, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80015784'], rng.choice([1, 1, 0, 2]))
    ctx.w16(ctx.sym['D_80015654'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80015670'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_80071E24'], _fmt(ctx))
    ctx.w16(ctx.sym['D_80082B46'], rng.getrandbits(16))
    ctx.args[0] = page
    for n in ('BcFn18', 'BcFn1C'):
        ctx.rets[n] = (lambda m: m.rng.choice([0, 0, 1, 0x10000, 5]))


def choice_fn(ctx):
    """func_80014FBC(item, page) / func_80015148(item)."""
    rng = ctx.rng
    st = _big(ctx)
    _zstack(ctx)
    item = ctx.hscratch(0x30)
    ctx.w16(item + 0x14, rng.getrandbits(16))
    ctx.args[0] = item
    if len(ctx.args) > 1:
        ctx.args[1] = ctx.hscratch(0x40)
    ctx.w16(ctx.sym['D_80082B46'], 0xFFFF if rng.random() < 0.7 else rng.getrandbits(16))
    ctx.rets['@held_free_after'] = rng.choice([1, 2, 3, 5])
    ctx.rets['VSync'] = lambda m: 0
    ctx.rets['func_80014C5C'] = lambda m: 0
    ctx.rets['func_80014BA4'] = lambda m: 0


def pads(ctx):
    """func_80015250()."""
    rng = ctx.rng
    _big(ctx)
    ctx.w16(ctx.sym['D_80015654'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80015670'], rng.getrandbits(16))
    ctx.rets['BcFn1C'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 5])


def load_menu(ctx):
    """func_80015370()."""
    rng = ctx.rng
    st = _big(ctx)
    ctx.w32(st + 0x550, rng.choice([0, 0, 0x80123456]))
    ctx.rets['Asset_Setup_2'] = lambda m: m.rng.choice([0, 0, 0, 1])


SETUPS = {
    'func_800123B4': small_btn,
    'func_80012474': small_btn,
    'func_80012534': small_btn,
    'func_800125E8': button,
    'func_80012874': button_c,
    'func_800128B0': button_rec,
    'func_8001292C': button_rec,
    'func_800129E0': toggle_rec,
    'func_80012A94': pic_slot,
    'func_800140CC': pic_slot,
    'func_80012B28': upload,
    'func_80012C80': grid,
    'func_80012DE4': big_pic,
    'func_80013050': sprite_or_model,
    'func_80013180': has_picture,
    'func_80013200': line,
    'func_8001372C': group,
    'func_800137FC': detail,
    'func_80013F1C': dispatch,
    'func_80014114': init_ovl,
    'func_8001464C': exit_ovl,
    'func_8001474C': frame,
    'func_800149DC': lambda ctx: ctx.w16(ctx.sym['D_800D1BA8'], ctx.rng.getrandbits(16)),
    'func_80014A18': ovl4_call,
    'func_80014AAC': ovl4_call,
    'func_80014AEC': ovl4_call,
    'func_80014B48': message,
    'func_80014BA4': message,
    'func_80014C4C': clear_flag,
    'func_80014C5C': message,
    'func_80014CE8': page_fn,
    'func_80014FBC': choice_fn,
    'func_80015148': choice_fn,
    'func_80015250': pads,
    'func_80015348': lambda ctx: None,
    'func_80015370': load_menu,
}
