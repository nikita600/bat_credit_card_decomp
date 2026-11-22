"""difftest setups for src/reimpl/ovl2/ovl2_enemies.c (the enemies of OVERLAY2), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
STACK_ARGS = {}


def _rnd(ctx, addr, n):
    for off in range(0, n, 4):
        ctx.w32(addr + off, ctx.rng.getrandbits(32))


def arr_move(ctx):
    """MoveArrayElement(arr, from, to, count): to < from < count (asserts when not), indices below 256."""
    rng = ctx.rng
    arr = ctx.hscratch(0x400)
    _rnd(ctx, arr, 0x400)
    count = rng.choice([2, 3, 5, 10, 40, 255, 256, rng.randrange(1, 256)])
    frm = rng.randrange(0, count)
    to = rng.randrange(0, frm + 1) if rng.random() < 0.8 else rng.randrange(0, count)
    if rng.random() < 0.1:
        count = rng.randrange(1, count + 1)
    if rng.random() < 0.3:
        to = rng.choice([0, max(frm - 1, 0), frm])
    ctx.args[:4] = [arr, frm, to, count]


def arr_sort(ctx):
    """InsertionSortWords(arr, count, cmp): the comparison is a callback stub returning a signed byte."""
    rng = ctx.rng
    arr = ctx.hscratch(0x400)
    _rnd(ctx, arr, 0x400)
    ctx.args[:3] = [arr, rng.choice([0, 1, 2, 3, 6, 12, 40, rng.randrange(0, 60)]), ctx.cb('EnemyCmp')]
    ctx.rets['EnemyCmp'] = lambda m: m.rng.choice([-1, -1, 0, 1, -128, 127, 0x7F])


def slot_cmp(ctx):
    """CompareSceneObjects(a, b): slots whose objects hold the compared word at 0x4C; GetPartnerNodeStep gives the step numbers."""
    rng = ctx.rng
    ss = []
    for i in range(2):
        s = ctx.hscratch(0x40)
        o = ctx.hscratch(0x100)
        _rnd(ctx, o, 0x100)
        ctx.w32(s + 0x38, o)
        ss.append((s, o))
    w = rng.choice([0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, rng.getrandbits(32)])
    for s, o in ss:
        ctx.w32(o + 0x4C, w if rng.random() < 0.4 else rng.choice([w + 1, w - 1, 0, 0xFFFFFFFF, 0x80000000, 1, 0x7FFFFFFF]) & 0xFFFFFFFF)

    def step(m):
        m.k = getattr(m, 'k', 0) + 1
        return m.rng.choice([0, 1, 0x7F, 0x80, 0xFF, 0x1FF, 0x100, 5]) if m.k == 1 or rng_same(m) else m.rng.choice([0, 1, 5, 0x7F, 0xFF])
    ctx.rets['GetPartnerNodeStep'] = lambda m: _step(m)
    ctx.args[:2] = [ss[0][0], ss[1][0]]


def rng_same(m):
    return False


def _step(m):
    m.k = getattr(m, 'k', 0) + 1
    if m.k % 2 == 1:
        m.prev = m.rng.choice([0, 1, 5, 0x7F, 0xFF, 0x105, 0x1FF])
        return m.prev
    return m.prev if m.rng.random() < 0.5 else m.rng.choice([0, 1, 5, 0x7F, 0xFF, 0x105, 0x1FF])


def obj_walk(ctx):
    """ArrangeObjectsByNode(): the list ObjectQueue of slots (flags high byte 5 selects them), stubs decide the rest."""
    rng = ctx.rng
    lst = ctx.hscratch(0x10)
    ctx.w32(ctx.sym['ObjectQueue'], lst)
    n = rng.choice([0, 1, 2, 4, 6])
    slots = []
    for i in range(n):
        s = ctx.hscratch(0x40)
        o = ctx.hscratch(0x100)
        _rnd(ctx, o, 0x100)
        ctx.w32(s + 0x38, o)
        ctx.w16(s + 0x36, rng.choice([0x500, 0x500, 0x5FF, 0x501, 0x400, 0x600, rng.getrandbits(16)]))
        slots.append(s)
    for i, s in enumerate(slots):
        ctx.w32(s, slots[i + 1] if i + 1 < n else 0)
    ctx.w32(lst, slots[0] if slots else 0)
    ctx.w32(lst + 4, slots[-1] if slots else 0)
    ctx.w32(lst + 8, rng.getrandbits(32))
    ctx.w8(ctx.sym['EncounterCount'], rng.getrandbits(8))
    ctx.rets['IsEnemyDeadOrMissing'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x10000, 0x10001])
    ctx.rets['GetEnemyActivityFlag'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000, 0x10001])
    ctx.rets['IsKnownGraph'] = lambda m: m.rng.choice([0, 1, 1, 1, 2, 0x10001, 0x10000])
    ctx.rets['GetPartnerNodeStep'] = lambda m: m.rng.choice([0, 1, 2])


def word_in_tbl(ctx):
    """IsNotInEncounterTable(v): v is one of the two words of EncounterTable, or not."""
    rng = ctx.rng
    b = ctx.sym['EncounterTable']
    a, c = rng.getrandbits(32), rng.getrandbits(32)
    ctx.w32(b, a)
    ctx.w32(b + 4, c)
    ctx.args[0] = rng.choice([a, c, c, a, rng.getrandbits(32), 0])


def clear_obj(ctx):
    """ClearObjectHalfwords(obj)."""
    o = ctx.hscratch(0x100)
    _rnd(ctx, o, 0x100)
    ctx.args[0] = o


def rec_half(ctx):
    """GetKindRecordHalfword(a, b): halfword a of record b of EnemyRecordTable; -1 selects the default table DefaultEnemyValues."""
    rng = ctx.rng
    base = ctx.hscratch(210 * 8)
    _rnd(ctx, base, 210 * 8)
    ctx.w32(ctx.sym['EnemyRecordTable'], base)
    for i in range(8):
        for j in range(0, 100, 2):
            if rng.random() < 0.35:
                ctx.w16(base + 210 * i + 0x8C + j, 0xFFFF)
    _rnd(ctx, ctx.sym['DefaultEnemyValues'], 0x40)
    ctx.args[:2] = [rng.randrange(0, 8) | (rng.choice([0, 0x100]) if False else 0), rng.randrange(0, 8)]


def pos_class(ctx):
    """ClassifyEdgeColumn(p): two words around the column boundaries (units of 512)."""
    rng = ctx.rng
    p = ctx.hscratch(8)
    for i in range(2):
        col = rng.choice([0, 0x3F, 1, 0x3E, 0x40, -1, rng.randrange(0, 64)])
        ctx.w32(p + 4 * i, ((col << 9) | rng.choice([0, 0x1FF, 0x100, rng.getrandbits(9)])) & 0xFFFFFFFF)
    ctx.args[0] = p


SETUPS = {
    'MoveArrayElement': arr_move,
    'InsertionSortWords': arr_sort,
    'CompareSceneObjects': slot_cmp,
    'ArrangeObjectsByNode': obj_walk,
    'IsNotInEncounterTable': word_in_tbl,
    'ClearObjectHalfwords': clear_obj,
    'GetKindRecordHalfword': rec_half,
    'ClassifyEdgeColumn': pos_class,
}
