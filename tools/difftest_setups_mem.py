"""difftest setups for src/reimpl/text_8004ED40.c (heap statistics, sub file loading, small timer functions).

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""


def _ring(ctx, count=None):
    """Circular list of heap blocks that starts at the sentinel D_80084880."""
    rng = ctx.rng
    head = ctx.sym['D_80084880']
    n = rng.randrange(0, 8) if count is None else count
    blocks = [ctx.hscratch(0x20) for _ in range(n)]
    chain = [head] + blocks
    for i, b in enumerate(chain):
        nxt = chain[(i + 1) % len(chain)]
        ctx.w32(b, rng.choice([rng.getrandbits(20) & ~1, rng.getrandbits(8) & ~1, 0]) | rng.getrandbits(1))
        ctx.w16(b + 4, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
        ctx.w32(b + 8, nxt)
        ctx.w8(b + 0xC, rng.getrandbits(8))
    return head, blocks


def _outs(ctx):
    for i in range(4):
        ctx.args[i] = ctx.scratch(8)
        ctx.w32(ctx.args[i], ctx.rng.getrandbits(32))


def mem_stats(ctx):
    _ring(ctx)
    _outs(ctx)


def mem_stats_nostack(ctx):
    _ring(ctx)


def age_scan(ctx):
    _ring(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 3, 0x10000, 0x10002, ctx.rng.getrandbits(16), ctx.rng.getrandbits(32)])
    ctx.w16(ctx.sym['D_8006A154'], ctx.rng.getrandbits(16))
    ctx.w32(ctx.sym['D_8006A150'], ctx.rng.getrandbits(32))


def heap_init(ctx):
    rng = ctx.rng
    ctx.args[0] = ctx.hscratch(0x400)
    ctx.args[1] = rng.choice([0, 1, 11, 12, 13, 16, 17, 0x20, 0x41, 0x100, 0x1FF, 0x200, 0x7FFFFFFF * 0, rng.randrange(0, 0x300)])
    for sym in ('D_80084880', 'D_8006A150'):
        ctx.w32(ctx.sym[sym], rng.getrandbits(32))
    ctx.w16(ctx.sym['D_8006A154'], rng.getrandbits(16))


def block_sum(ctx):
    rng = ctx.rng
    b = ctx.scratch(0x20)
    ctx.w32(b, rng.choice([0, 1, 2, 3, 4, 5, 40, 41, 100, 0x201, rng.randrange(0, 0x400)]))
    ctx.w8(b + 0xC, rng.getrandbits(8))
    ctx.args[0] = b


def checksum(ctx):
    for i in range(6):
        ctx.w32(ctx.sym['D_80084890'] + 4 * i, ctx.rng.choice([0, 0xFFFFFFFF, 0x80000000, ctx.rng.getrandbits(32)]))


def _entry(ctx):
    rng = ctx.rng
    e = ctx.scratch(8)
    ctx.w16(e, rng.choice([0, 1, 2, 0x7FFF, 0xFFFF, 0x8000, rng.getrandbits(16)]))
    ctx.w16(e + 2, rng.choice([0, 1, 5, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['Mcd_GetSubFileEntry'] = lambda m: m.rng.choice([0, e, e])


def sub_size(ctx):
    _entry(ctx)
    ctx.args[0] = ctx.rng.getrandbits(32)
    ctx.args[1] = ctx.scratch(8)


def sub_load(ctx):
    rng = ctx.rng
    _entry(ctx)
    ctx.rets['LoadMdtFile'] = lambda m: m.rng.choice([0, 1, 5, 0x10000])
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = ctx.scratch(8)
    ctx.args[3] = rng.choice([0, 0, 1, 7, 0x7FFF, 0xFFFF, rng.getrandbits(32)])
    ctx.w32(ctx.sym['D_80069FC0'], rng.getrandbits(32))


def sub_drop(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['D_80069FC0'], rng.choice([0, 5, 0x1000, rng.getrandbits(32)]))
    ctx.args[1] = rng.choice([0, 0, 1, 77, rng.getrandbits(32)])


def timer_cb(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['D_80069FD4'], rng.choice([0, 100, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_80069FD0'], rng.getrandbits(32))
    ctx.rets['GetRCnt'] = lambda m: m.rng.choice([0, 100, 0x7FFFFFFF, 0x80000000, m.rng.getrandbits(32)])


def read_header(ctx):
    rng = ctx.rng
    ctx.rets['LoadMdtFile'] = lambda m: m.rng.choice([0, 0, 1, 4])

    def busy(m):
        m.nbusy = getattr(m, 'nbusy', 0) + 1
        return 0 if m.nbusy > 3 else m.rng.choice([1, 0x10000, 0x10001])
    ctx.rets['Asset_LoadFromCD'] = busy
    for i in range(4):
        ctx.args[i] = rng.getrandbits(32)


def merge_free(ctx):
    _ring(ctx, ctx.rng.randrange(0, 10))
    ctx.w32(ctx.sym['D_8006A150'], ctx.rng.getrandbits(32))


SETUPS = {
    'func_8004F558': merge_free,
    'Memory_GetStats': mem_stats,
    'Debug_ShowDebugInfo': mem_stats_nostack,
    'Debug_PrintMemoryStats': mem_stats_nostack,
    'func_8004F86C': age_scan,
    'func_8004F208': heap_init,
    'func_8004F29C': block_sum,
    'func_8004F924': checksum,
    'Mcd_GetSubFileSize': sub_size,
    'func_8004F05C': sub_load,
    'func_8004F0D4': sub_drop,
    'func_8004F10C': timer_cb,
    'Asset_ReadHeader': read_header,
}

STACK_ARGS = {}
