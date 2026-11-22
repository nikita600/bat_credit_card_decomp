"""difftest setups for src/reimpl/text_8005030C.c (slot pools, slot lists, slot state functions).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""

SIZES = [0, 0x28, 0x38, 0x5C, 0x8C, 0xC0, 0x128, 0x40, 4, 0x13]


def _slot(ctx, nxt=0, pool=None, state=None):
    rng = ctx.rng
    s = ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(s + off, rng.getrandbits(32))
    ctx.w32(s, nxt)
    ctx.w16(s + 0x32, rng.choice([0, 1, 2, 3, 4, 5, 0xFFFF]) if state is None else state)
    ctx.w16(s + 0x34, rng.choice([0, 0x10, 0x11, 0x12, 0x15, 0x17, 0x18, 0x7, 0x1]) if pool is None else pool)
    ctx.w32(s + 0x38, rng.choice([0, 0x01010101, s + 0x3C, rng.getrandbits(32)]))
    return s


def _pools(ctx, used=None):
    """The eight free lists with random lengths and block sizes (entry 0 stays 0, entry 1 is the default size)."""
    rng = ctx.rng
    base = ctx.sym['FreeSlotLists']
    ctx.w32(ctx.sym['SlotHeaderSize'], rng.choice([0x3C, 0x3C, 0x3C, 0x40, 0]))
    n = rng.randrange(0, 4) if used is None else used
    sizes = [0, rng.choice(SIZES)] + [rng.choice(SIZES) if i < n + 2 else 0 for i in range(2, 8)]
    for i in range(8):
        chain = [_slot(ctx) for _ in range(rng.choice([0, 0, 1, 2, 3]))]
        for k, s in enumerate(chain):
            ctx.w32(s, chain[k + 1] if k + 1 < len(chain) else 0)
        ctx.w32(base + 8 * i, chain[0] if chain else 0)
        ctx.w32(base + 8 * i + 4, sizes[i])
    return sizes


def _alloc(ctx):
    blocks = [ctx.hscratch(0x100) for _ in range(3)]
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice(blocks)


def reserve(ctx):
    _pools(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 3, 4, 0x28, 0x39, 0x5C, ctx.rng.randrange(0, 0x200), ctx.rng.getrandbits(32)])


def take(ctx):
    rng = ctx.rng
    sizes = _pools(ctx)
    _alloc(ctx)
    ctx.args[0] = rng.choice([0, 0x80070000, rng.getrandbits(32)])
    pick = rng.choice(sizes)
    ctx.args[1] = rng.choice([-1, -1, 0, pick, pick - rng.randrange(0, 4), rng.randrange(0, 0x200), rng.getrandbits(32)]) & 0xFFFFFFFF


def give(ctx):
    _pools(ctx)
    ctx.args[0] = 0 if ctx.rng.random() < 0.1 else _slot(ctx)


def pools_only(ctx):
    _pools(ctx)


def free_size(ctx):
    rng = ctx.rng
    sizes = _pools(ctx)
    ctx.args[0] = rng.choice([-1, -1, 0, rng.choice(sizes), rng.choice(sizes), rng.randrange(0, 0x200), rng.getrandbits(32)]) & 0xFFFFFFFF


def new_list(ctx):
    ctx.hscratch(0x10)
    _alloc(ctx)


def _list(ctx, n=None):
    rng = ctx.rng
    n = rng.randrange(0, 5) if n is None else n
    nodes = [_slot(ctx) for _ in range(n)]
    for i, s in enumerate(nodes):
        ctx.w32(s, nodes[i + 1] if i + 1 < n else 0)
        ctx.w32(s + 4, nodes[i - 1] if i else 0)
    lst = ctx.hscratch(0x10)
    ctx.w32(lst, nodes[0] if nodes else 0)
    ctx.w32(lst + 4, nodes[-1] if nodes else 0)
    ctx.w32(lst + 8, rng.choice([0, 0] + nodes + [rng.getrandbits(32)]))
    ctx.w32(lst + 0xC, n if rng.random() < 0.8 else rng.getrandbits(32))
    return lst, nodes


def list_free(ctx):
    _pools(ctx)
    ctx.args[0], _ = _list(ctx)


def list_insert(ctx):
    rng = ctx.rng
    _pools(ctx)
    lst, nodes = _list(ctx)
    if rng.random() < 0.2:                       # empty list with a stale tail
        ctx.w32(lst, 0)
        ctx.w32(lst + 4, rng.choice([0, rng.getrandbits(32) & ~3 | 0x80000000]))
    ctx.args[0] = lst
    ctx.args[1] = _slot(ctx)


def list_remove(ctx):
    rng = ctx.rng
    _pools(ctx)
    lst, nodes = _list(ctx, rng.randrange(1, 5))
    ctx.args[0] = lst
    ctx.args[1] = rng.choice(nodes)


def slot_run(ctx):
    rng = ctx.rng
    s = _slot(ctx, nxt=0, pool=0)
    ctx.w32(s + 8, rng.choice([ctx.cb('FileCb')] * 5 + [0, 0x8000FFFC, 0x800EC004, 0x80000000, rng.getrandbits(32) | 0x80000000]))
    ctx.rets['FileCb'] = lambda m: m.rng.choice([0, 1, 2, 2, 3, 0x10002, 0xFFFF, 0x8000, m.rng.getrandbits(32)])
    ctx.args[0] = s


def list_run(ctx):
    rng = ctx.rng
    _pools(ctx)
    lst, nodes = _list(ctx, rng.randrange(0, 6))
    for s in nodes:
        ctx.w32(s + 8, ctx.cb('FileCb'))
        ctx.w16(s + 0x32, rng.choice([0, 1, 1, 2, 3, 4]))
    ctx.rets['FileCb'] = lambda m: m.rng.choice([0, 1, 2, 2, 3, 0x10001, 0x10002])
    ctx.args[0] = lst


def init_pools(ctx):
    _pools(ctx)
    ctx.w32(ctx.sym['SlotHeaderSize'], ctx.rng.getrandbits(32))


SETUPS = {
    'ReserveSlotPool': reserve,
    'AllocFileSlot': take,
    'ReleaseFileSlot': give,
    'FreeFileSlot': give,
    'FreeAllPooledSlots': pools_only,
    'FreePooledSlots': free_size,
    'AllocSlotList': new_list,
    'FreeSlotList': list_free,
    'ClearSlotList': list_free,
    'InsertSlotAtFront': list_insert,
    'AppendSlot': list_insert,
    'UnlinkSlot': list_remove,
    'RunSlotState': slot_run,
    'RunSlotList': list_run,
    'InitSlotPools': init_pools,
}

STACK_ARGS = {}
