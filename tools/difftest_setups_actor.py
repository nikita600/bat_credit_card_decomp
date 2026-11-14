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
}

STACK_ARGS = {}
