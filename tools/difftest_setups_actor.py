"""difftest setups for src/reimpl/text_80026DAC.c (mocap actor helpers).

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""


def _s16(rng):
    return rng.choice([0, 1, 5, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])


def timers(ctx):
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800D28AE'], rng.choice([0, 0, 1, 0x20, rng.getrandbits(8)]))
    for s in ('D_8006A03A', 'D_8006A03C', 'D_8006A048', 'D_8006A04A'):
        ctx.w16(ctx.sym[s], _s16(rng))


def find_c(ctx):
    rng = ctx.rng
    obj = ctx.hscratch(0x1300)
    table = ctx.scratch(0x100)
    n = rng.choice([0, 1, 2, 5, 20, 0x8000, 0xFFFF]) if rng.random() < 0.1 else rng.randrange(0, 20)
    n = min(n, 30)
    ctx.w16(table + 2, n)
    for i in range(30):
        for j in range(4):
            ctx.w8(table + 8 + 4 * i + j, rng.choice([0x43, 0x43, 0x41, rng.getrandbits(8)]) if j else rng.getrandbits(8))
    ctx.w32(obj + 0x8CC, rng.choice([0, table, table]))
    ctx.args[0] = obj


def release(ctx):
    rng = ctx.rng
    e = ctx.scratch(0x28)
    ctx.w8(e + 6, rng.choice([0xFF, 0, 3, 9]))
    ctx.w8(e + 7, rng.choice([0xFF, 0, 4, 9]))
    for i in range(10):
        ctx.w32(ctx.sym['D_80070CF0'] + 4 * i, rng.getrandbits(32))
        ctx.w32(ctx.sym['D_80070CC0'] + 4 * i, rng.getrandbits(32))
    ctx.args[0] = e


def _register(ctx, table):
    rng = ctx.rng
    e = ctx.scratch(0x28)
    for i in range(10):
        ctx.w32(ctx.sym[table] + 4 * i, rng.choice([0, 0, 0, rng.getrandbits(32)]))
    ctx.rets['Core_NumStrToInt'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['Models_GetEntry'] = lambda m: m.rng.choice([0, e, e])
    ctx.args[0] = rng.getrandbits(32) | 1
    ctx.args[1] = ctx.scratch(0x10)


def register_wei(ctx):
    _register(ctx, 'D_80070CC0')


def register_skel(ctx):
    _register(ctx, 'D_80070CF0')


def register_n(ctx):
    ctx.rets['Core_NumStrToInt'] = lambda m: m.rng.choice([0, 1, 7, 0x3F, 0x10003])
    ctx.args[0] = ctx.scratch(0x10)
    ctx.args[1] = ctx.scratch(0x10)


def actor_reset(ctx):
    ctx.args[0] = ctx.hscratch(0x1300)
    ctx.w16(ctx.args[0], ctx.rng.getrandbits(16))


def clear_recs(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 3, 10, 40, rng.getrandbits(16) % 60])
    ctx.args[1] = rng.choice([0, 1, 2, 9, rng.randrange(0, 20)])


def split_pos(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    for off in (0x10E8, 0x10F0):
        ctx.w32(a + off, rng.choice([0, 0xFF, 0x100, 0x1FF, 0xFFFFFF01, 0xFFFFFF00, 0xFFFFFE00, rng.getrandbits(32)]))
    ctx.args[0] = a
    ctx.args[1] = ctx.scratch(8)


def asset_get(ctx):
    rng = ctx.rng
    p = ctx.scratch(8)
    idx = rng.randrange(0, 16)
    ctx.w16(p + 2, idx)
    rec = ctx.scratch(8)
    ctx.w16(rec + 4, rng.getrandbits(16))
    ctx.w32(ctx.sym['D_80070D20'] + 8 * idx, rng.choice([0, rec, rec]))
    ctx.args[0] = p


def scale_chain(ctx):
    ctx.args[0] = ctx.rng.choice([0, 1, -1, 100, 12345, -12345, 0x7FFFFFFF, 0x80000000, 0x10000,
                                  ctx.rng.getrandbits(32), ctx.rng.getrandbits(16)])


def start_move(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    t = ctx.scratch(0x10)
    ctx.w16(t, rng.getrandbits(16))
    ctx.w16(a, rng.choice([0, 0x20, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(a + 0x8CC, rng.choice([0, t, t]))
    ctx.w16(a + 0x11C4, rng.getrandbits(16))
    ctx.w32(a + 0x10D4, rng.getrandbits(32))
    ctx.args[0] = a


def follow(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    ctx.w16(ctx.sym['D_80069D76'], rng.choice([0, 1, 1, 2]))
    ctx.w32(ctx.sym['D_8006A040'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_8006A044'], rng.getrandbits(32))
    for off in (0xC, 0x10, 0x10E8, 0x10F0):
        ctx.w32(a + off, rng.getrandbits(32))
    ctx.args[0] = a


def actor_set(ctx):
    ctx.args[0] = ctx.hscratch(0x1300)
    ctx.w16(ctx.args[0], ctx.rng.getrandbits(16))


def _s16v(v):
    return ((v & 0xFFFF) ^ 0x8000) - 0x8000


def _tdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a < 0) == (b < 0) else -q


def view_setup(ctx):
    rng = ctx.rng
    sel = rng.randrange(0, 16)
    ctx.args[0] = sel
    for sym in ('D_800721E8', 'D_800721F0'):
        ctx.w32(ctx.sym[sym], rng.choice([0, 0x7FFF, 0x8000, 0xFFFF8000, rng.getrandbits(32)]))
    for i in range(16):
        ctx.w32(ctx.sym['D_80010000'] + 4 * i, rng.getrandbits(32))
    ctx.rets['SetSp'] = lambda m: m.rng.getrandbits(32)


def angle_table(ctx):
    rng = ctx.rng
    base = ctx.sym['D_8007C7F8']
    n = rng.randrange(0, 5)
    off = 0
    for _ in range(n):
        ctx.w16(base + off, rng.randrange(1, 0x1000))
        ctx.w16(base + off + 2, rng.choice([0, 5, 0x7FFF, 0x8000, rng.getrandbits(16)]))
        off += 4
    last = rng.choice([0, 0, 0xFF00, 0xF000, 0x8000, rng.getrandbits(16) | 0x8000])
    ctx.w16(base + off, last)
    ctx.w16(base + off + 2, rng.getrandbits(16))
    idx = ((_s16v(-last & 0xFFFF) >> 1) + 0x400) & 0xFFF
    ctx.w16(ctx.sym['D_80062C50'] + 2 * idx, rng.choice([1, 0x1000, 0x4000, 0xF000, rng.randrange(1, 0x10000)]))
    for sym in ('D_8007C7F0', 'D_8007C7F2', 'D_8007C7F4'):
        ctx.w16(ctx.sym[sym], rng.getrandbits(16))
    for i in range(9 * 0x28 // 4):
        ctx.w32(ctx.sym['D_80061A1C'] + 4 * i, rng.getrandbits(32))


def actors_select(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0xFE, 0xFE, rng.getrandbits(16), rng.getrandbits(16) & 0xFF])
    for i in range(6):
        ctx.w16(ctx.sym['D_8006A1F0'] + i * 0x11CC, rng.choice([0, 4, 5, rng.getrandbits(16)]))


def _anim_model(rng, a):
    """Choose a record and actor values for func_800279EC without a division by zero. Returns the record."""
    rec = a['rec']
    for _ in range(200):
        c = rng.choice([0, 10, 100, 1000, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])
        a4 = rng.choice([ONE, 0x800, 0, 0xFFFF, rng.getrandbits(16)])
        spd = rng.choice([ONE, 0x800, 0x2000, 0xFFFF, rng.getrandbits(16)])
        r8 = rng.getrandbits(16)
        d = _s16v(_tdiv(_s16v(c), 20))
        step = _s16v(_tdiv(d * a4, 4096))
        ln = _tdiv(step * spd, 4096)
        if a['flag2000']:
            if _s16v(ln) == 0:
                continue
            q = _s16v(_tdiv(((r8 + 1) << 8), _s16v(ln)))
            if q + 1 == 0:
                continue
        return c, a4, spd, r8
    return 100, ONE, ONE, 3


ONE = 4096


def anim_speed(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    rec = ctx.scratch(0x20)
    idx = rng.randrange(0, 16)
    flags = rng.getrandbits(16) & ~0x2800 | rng.choice([0, 0x2000, 0x800, 0x2800])
    c, a4, spd, r8 = _anim_model(rng, dict(rec=rec, flag2000=bool(flags & 0x2000)))
    ctx.w16(rec + 0xC, c)
    ctx.w16(rec + 8, r8)
    ctx.w16(rec, rng.getrandbits(16))
    ctx.w16(rec + 2, rng.getrandbits(16))
    ctx.w16(a, flags)
    ctx.w16(a + 2, rng.choice([1, 2, rng.getrandbits(16)]))
    ctx.w16(a + 4, a4)
    ctx.w32(ctx.sym['D_80070D20'] + 8 * idx, rec)
    ctx.args[0] = a
    ctx.args[1] = idx | rng.choice([0, 0, 0x10000])
    ctx.args[2] = spd | rng.choice([0, 0, 0x10000])
    ctx.rets['func_8002796C'] = lambda m: m.rng.getrandbits(32)


def anim_switch(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    t = ctx.scratch(0x10)
    idx = rng.randrange(0, 16)
    ctx.w16(t, rng.choice([0, 1, 5, 0x100, rng.getrandbits(16)]))
    ctx.w32(a + 0x8CC, t)
    ctx.w32(a + 0x10D4, rng.choice([0, 0x100, 0x500, 0xFFFF, rng.getrandbits(32)]))
    ctx.w16(a, rng.getrandbits(16))
    ctx.w8(a + 0x11BF, rng.choice([0xFF, 0xFF, 0, 1, 3]))
    ctx.w16(a + 0x11C2, rng.choice([0, 1, 0x400, 0x7FFF, 0x8000, 0xFFFF]))
    for off in (0x11C0, 0x10D0, 0x10D2, 0x10D4, 0xC, 0x10, 0x10E8, 0x10EC, 0x10F0, 0x11C8, 0x11B8, 0x11BC):
        ctx.w32(a + off, rng.getrandbits(32))
    rec = ctx.scratch(0x20)
    ctx.w32(ctx.sym['D_80070D20'] + 8 * idx, rec)
    ctx.args[0] = a
    ctx.args[1] = rng.choice([idx, idx, 0xFFFF, 0x1FFFF, idx | 0x10000])
    ctx.args[2] = rng.getrandbits(32)
    ctx.rets['nAsset_Exist'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000, 0x10001])
    ctx.rets['func_800279EC'] = lambda m: m.rng.getrandbits(32)


def anim_start(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x1300)
    ident = rng.getrandbits(32)
    ctx.w16(a + 2, rng.choice([ident & 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(a + 0x14, rng.getrandbits(32))
    ctx.w16(a + 8, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = ident
    if len(ctx.args) > 2:
        ctx.args[2] = rng.getrandbits(32)
    ctx.rets['func_80027BE4'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['func_800279EC'] = lambda m: m.rng.getrandbits(32)


def actors_clear(ctx):
    pass



def _dirty_actors(ctx, flag_choices):
    rng = ctx.rng
    base = ctx.sym['D_8006A1F0']
    for i in range(6):
        a = base + i * 0x11CC
        for off in range(0, 0x20, 4):
            ctx.w32(a + off, rng.getrandbits(32))
        for off in range(0x8CC, 0x8D0, 4):
            ctx.w32(a + off, rng.getrandbits(32))
        for off in range(0x10D0, 0x11CC, 4):
            ctx.w32(a + off, rng.getrandbits(32))
        ctx.w16(a, rng.choice(flag_choices) if rng.random() < 0.7 else rng.getrandbits(16))


def actors_all_reset(ctx):
    rng = ctx.rng
    _dirty_actors(ctx, [0, 1, 4, 0xFFFF])
    for i in range(0x164):
        ctx.w32(ctx.sym['D_80070D20'] + 8 * i, rng.getrandbits(32))
        ctx.w32(ctx.sym['D_80070D20'] + 8 * i + 4, rng.getrandbits(32))
    for i in range(10):
        ctx.w32(ctx.sym['D_80070CC0'] + 4 * i, rng.getrandbits(32))
        ctx.w32(ctx.sym['D_80070CF0'] + 4 * i, rng.getrandbits(32))


def actor_release(ctx):
    _dirty_actors(ctx, [0, 1, 2, 3, 0x8001])


SETUPS = {
    'func_80027688': actor_set,
    'func_800276C0': lambda ctx: None,
    'func_80027184': timers,
    'func_800271EC': find_c,
    'func_80027278': release,
    'Actor_WEI_Handler': register_wei,
    'Actor_SkeletonHandler': register_skel,
    'Actor_N_Handler': register_n,
    'func_8002760C': actor_reset,
    'func_8002773C': clear_recs,
    'func_80027898': split_pos,
    'nAsset_GetAsset': asset_get,
    'func_8002796C': scale_chain,
    'func_80027F4C': start_move,
    'func_800287B4': follow,
    'func_80026DAC': view_setup,
    'func_80027000': actors_all_reset,
    'func_8002747C': actor_release,
    'func_80026E80': angle_table,
    'func_800277A8': actors_select,
    'func_8002786C': actors_clear,
    'func_800279EC': anim_speed,
    'func_80027BE4': anim_switch,
    'func_80027D7C': anim_start,
    'func_80027DC4': anim_start,
}

STACK_ARGS = {}
