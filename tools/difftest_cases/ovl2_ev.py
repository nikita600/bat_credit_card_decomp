"""difftest setups for src/reimpl/ovl2/ovl2_text_800BED5C.c (OVERLAY2 event / trigger records), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
STACK_ARGS = {'CollectFiredEvents': {0: 0}, 'CollectUnfiredEvents': {0: 0}, 'CollectEvents': {0: 0}, 'LookupLevelPair': {1: 0, 2: 0}, 'CountGroupMatches': {2: 0}, 'WasTileSeen': {0: 12}}

REC = 14
GRP = 12


def _recs(ctx):
    """Fills the 200 event records, the 50 groups and the small tables with structured random data."""
    rng = ctx.rng
    base = ctx.sym['EventRecords']
    for i in range(200):
        o = base + i * REC
        kind = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, rng.randrange(8)])
        fl = (kind << 9) | (rng.randrange(8) << 3) | rng.getrandbits(3)
        fl |= rng.choice([0, 0x1000, 0x1000, 0x2000, 0x8000, 0x3000]) | rng.choice([0, 0, 0x4000, 0x100])
        if rng.random() < 0.08:
            fl = 0
        ctx.w16(o, fl)
        ctx.w8(o + 2, rng.choice([0, 1, 2, 3, 4, 5, 0xD, 0x10, 0x1B, 0x1E, 0xFE, 0xFF, rng.getrandbits(8)]))
        ctx.w8(o + 3, rng.choice([0, 1, 2, 3, 0x1F, 0xFF, rng.getrandbits(8)]))
        ctx.w8(o + 4, rng.getrandbits(8))
        ctx.w8(o + 5, rng.choice([0, 1, 2, 3, 49, 0xFF, rng.randrange(0, 50)]))
        for k in range(6, 10):
            ctx.w8(o + k, rng.getrandbits(8))
        ctx.w8(o + 10, rng.choice([0, 1, 5, 199, rng.randrange(0, 200)]))
        ctx.w8(o + 11, rng.getrandbits(8))
        ctx.w8(o + 12, rng.choice([0, 1, 0xFF, 0xFF, rng.getrandbits(8)]))
        ctx.w8(o + 13, rng.getrandbits(8))
    gb = ctx.sym['EventGroups']
    for i in range(50):
        o = gb + i * GRP
        ctx.w16(o, rng.choice([0, 1, 0xFF, 0x2000, 0x4001, 0x6000, 0x6005, rng.getrandbits(16)]))
        for j in range(4):
            e = rng.choice([0xFF, 0xFF, rng.randrange(0, 200), rng.randrange(0, 6)])
            e |= rng.choice([0, 0, 0x1000, 0x1000, 0x2000, rng.getrandbits(8) << 8])
            ctx.w16(o + 2 + 2 * j, e)
        ctx.w16(o + 10, rng.getrandbits(3) | rng.choice([0, 0x10, 0x20, 0x40, 0x30, 0x50]) | rng.choice([0, 0, 0x100]))
    tb = ctx.sym['EventPositions']
    for i in range(0x100):
        ctx.w16(tb + 4 * i, rng.getrandbits(16))
        ctx.w16(tb + 4 * i + 2, rng.getrandbits(16))
    for sym, n in (('EventOrder', 8), ('EventKind0Index', 5), ('GlobalByteTable', 0x100)):
        for k in range(n):
            ctx.w8(ctx.sym[sym] + k, rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['FiredEventCount'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_800D291B'], rng.choice([0, 1, 5, 0xFF]))
    for k in range(4):
        ctx.w8(ctx.sym['EventShuffleFlags'] + k, rng.choice([0, 1, 1]))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x1F, 0x20, m.rng.getrandbits(16), m.rng.getrandbits(32)])
    ctx.rets['FireEvent'] = lambda m: m.rng.choice([0, 1, 1, m.rng.getrandbits(16)])
    ctx.rets['ChangeEventRecordCounter'] = lambda m: m.rng.choice([0, 1, 2, 0xFFFF, m.rng.getrandbits(16)])
    ctx.rets['MapEventIdToIndex'] = lambda m: m.rng.choice([0, 5, 0xFF, 0xFF, 0x100, 0x101, m.rng.getrandbits(16)])
    ctx.rets['ChangeEventCounter'] = lambda m: m.rng.choice([0, 1, 2, m.rng.getrandbits(8), m.rng.getrandbits(16)])
    ctx.rets['GetCurrentMissionLevel'] = lambda m: m.rng.choice([0xFF, 0xFF, 0, 1, 7, 0x1F, m.rng.getrandbits(16)])
    ctx.rets['LookupLevelPair'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(16)])
    ctx.rets['FireRandomUnfiredEvent'] = lambda m: m.rng.choice([0, 0, 1, 1, 2, 3, m.rng.getrandbits(16)])
    ctx.rets['FireFirstUnfiredEvent'] = lambda m: m.rng.choice([0, 1, m.rng.getrandbits(16)])
    ctx.rets['FireKind7Event'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['WasTileSeen'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(16)])
    ctx.rets['IsEventReadyToArm'] = lambda m: m.rng.choice([0, 1, 2, 0x10000])
    ctx.rets['GetEventRecord'] = lambda m, b=base: b + REC * (m.reg(4) & 0xFFFF) if (m.reg(4) & 0xFFFF) < 200 else b
    ctx.rets['MarkCompletedGroups'] = lambda m: 0


def _id(ctx, extra=()):
    rng = ctx.rng
    return rng.choice([0, 1, 7, 199, 0xFF, rng.randrange(0, 200), rng.randrange(0, 200)] + list(extra))


def lookup(ctx):
    _recs(ctx)
    ctx.args[0] = _id(ctx, [0xFFFF, 0x1FF])


def lookup_ok(ctx):
    """Record lookups: ids below 200 and 0xFF (a lookup past the table is never done by the game)."""
    _recs(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 49, 0xFF, ctx.rng.randrange(0, 50), ctx.rng.randrange(0, 50)])


def point(ctx):
    _recs(ctx)
    ctx.args[0] = _id(ctx)
    ctx.args[1] = ctx.hscratch(4)
    ctx.args[2] = ctx.hscratch(4)
    ctx.w32(ctx.args[1], ctx.rng.getrandbits(32))
    ctx.w32(ctx.args[2], ctx.rng.getrandbits(32))


def shuffle(ctx):
    _recs(ctx)


def rec_arg(ctx):
    _recs(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 7, 199, ctx.rng.randrange(0, 200), ctx.rng.randrange(0, 200)])


def fire_rec(ctx):
    """FireEvent / ResetEvent / IsEventReadyToArm / ArmEvent: records of kind 6 (sub types 0xD / 0x10) and of kind 1
    (sub types 1..5, the flag bytes EventShuffleFlags)."""
    _recs(ctx)
    rng = ctx.rng
    r = rng.randrange(0, 200)
    o = ctx.sym['EventRecords'] + r * REC
    fl = ctx.r32(o) & 0xFFFF
    c = rng.random()
    if c < 0.3:
        ctx.w16(o, (fl & ~0xE00) | (6 << 9))
        ctx.w8(o + 2, rng.choice([0xD, 0x10, 0xC, 0xE, 0x11, 0xF]))
    elif c < 0.6:
        ctx.w16(o, (fl & ~0xE00 & ~0x3000) | (1 << 9) | rng.choice([0x1000, 0x1000, 0x3000, 0]) | (rng.randrange(8) << 3))
        ctx.w8(o + 2, rng.choice([0, 1, 2, 3, 4, 5, 6]))
    ctx.args[0] = r


def cond_rec(ctx):
    _recs(ctx)
    ctx.args[0] = ctx.rng.randrange(0, 200)


def group_mark(ctx):
    """MarkCompletedGroups: all entries of a group fired in many of the groups."""
    _recs(ctx)
    rng = ctx.rng
    base = ctx.sym['EventRecords']
    gb = ctx.sym['EventGroups']
    for i in range(50):
        if rng.random() < 0.6:
            ids = [rng.randrange(0, 200) for _ in range(4)]
            for j in range(4):
                ctx.w8(gb + i * GRP + 2 + 2 * j, ids[j] if rng.random() > 0.2 else 0xFF)
                if rng.random() < 0.9:
                    o = base + ids[j] * REC
                    ctx.w16(o, ctx.r32(o) & 0xFFFF | 0x1000)


def _arr(ctx, ids=None):
    rng = ctx.rng
    arr = ctx.hscratch(8)
    for j in range(4):
        v = rng.choice([0xFF, 0xFF, rng.randrange(0, 50), rng.randrange(0, 200)]) if ids is None else ids[j]
        ctx.w16(arr + 2 * j, v)
    return arr


def group_count(ctx):
    """CountGroupMatches(rec, arr, out): the list repeats entries of the group of the record."""
    _recs(ctx)
    rng = ctx.rng
    rb = ctx.sym['EventRecords']
    gb = ctx.sym['EventGroups']
    g = rng.randrange(0, 50)
    r = rng.randrange(0, 200)
    ctx.w8(rb + r * REC + 5, rng.choice([g, g, g, 0xFF]))
    ents = [rng.choice([0xFF, rng.randrange(0, 6), rng.randrange(0, 6), rng.randrange(0, 200)]) for _ in range(4)]
    for j in range(4):
        ctx.w16(gb + g * GRP + 2 + 2 * j, ents[j] | rng.choice([0, 0x1000]))
    arr_ids = [rng.choice([e, e, 0xFF, rng.randrange(0, 6)]) for e in ents]
    hits = sum(1 for a in arr_ids for e in ents if a != 0xFF and e != 0xFF and a == e)
    fl = ctx.r32(gb + g * GRP + 10) & 0xFFFF
    ctx.w16(gb + g * GRP + 10, (fl & ~7 & ~0x40) | rng.choice([hits & 7, hits & 7, (hits + 1) & 7, rng.getrandbits(3)]) | rng.choice([0, 0, 0, 0x40]))
    out = ctx.hscratch(4)
    ctx.w16(out, rng.getrandbits(16))
    ctx.args[0] = rb + r * REC
    ctx.args[1] = _arr(ctx, arr_ids)
    ctx.args[2] = out


def close_group(ctx):
    _recs(ctx)
    ctx.args[0] = ctx.sym['EventRecords'] + REC * ctx.rng.randrange(0, 200)


def best_group(ctx):
    """PickBestMatchingGroup(arr, out): CountGroupMatches reports a count through *out (NATIVE)."""
    _recs(ctx)
    ctx.args[0] = _arr(ctx)
    out = ctx.hscratch(4)
    ctx.w16(out, ctx.rng.getrandbits(16))
    ctx.args[1] = out


def collect(ctx):
    """CollectEvents(list, max, b03, b02, kind, mode)."""
    _recs(ctx)
    rng = ctx.rng
    lst = ctx.hscratch(0x420)
    for k in range(0, 0x420, 4):
        ctx.w32(lst + k, rng.getrandbits(32))
    ctx.args[0] = lst
    ctx.args[1] = rng.choice([0, 1, 2, 5, 0x20, 200, 300, rng.randrange(0, 60)])
    ctx.args[2] = rng.choice([0xFF, rng.randrange(0, 4), rng.randrange(0, 4)])
    ctx.args[3] = rng.choice([-1, rng.randrange(0, 6), 0x1B, 0xD]) & 0xFFFFFFFF
    ctx.args[4] = rng.choice([rng.randrange(0, 8), rng.randrange(0, 4)])
    ctx.args[5] = rng.choice([0, 1, 2, 3])


def collect5(ctx):
    """CollectUnfiredEvents / CollectFiredEvents(list, max, b03, b02, kind): they pass the arguments on to CollectEvents."""
    _recs(ctx)
    rng = ctx.rng
    ctx.args[0] = ctx.hscratch(0x40)
    ctx.args[1] = rng.choice([0, 1, 0x20])
    ctx.args[2] = rng.choice([0xFF, rng.randrange(0, 4)])
    ctx.args[3] = rng.choice([-1, 0, 3, 0x1B]) & 0xFFFFFFFF
    ctx.args[4] = rng.randrange(0, 8)


def pick3(ctx):
    """FireRandomUnfiredEvent(b03, b02, kind)."""
    _recs(ctx)
    rng = ctx.rng
    ctx.args[0] = rng.choice([0xFF, 0, 1, 2, 7, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 1, 0x1E, 0xFFFF, rng.getrandbits(16)])
    ctx.args[2] = rng.choice([1, 2, 4, 5, 6, rng.randrange(0, 8)])


def kind_b02(ctx):
    """FireFirstUnfiredEvent(kind, b02) / FireKind7Event(b02)."""
    _recs(ctx)
    rng = ctx.rng
    ctx.args[0] = rng.choice([2, 3, 6, 7, rng.randrange(0, 8), rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 1, 5, 0x1B, 0xFFFF, rng.randrange(0, 0x20)])


def one_b02(ctx):
    _recs(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 5, 0x1B, 0xFFFF, ctx.rng.randrange(0, 0x20)])


def id16(ctx):
    _recs(ctx)
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 0x1B, 0xFF, 0x1FF, rng.getrandbits(16), rng.randrange(0, 0x100)])


def obj_scan(ctx):
    """TestCluePickup(unused, obj): obj + 0x2C -> map record with a 64 x 6 byte list behind its pointer at 0x258."""
    _recs(ctx)
    rng = ctx.rng
    obj = ctx.hscratch(0x40)
    mp = ctx.hscratch(0x270)
    lst = ctx.hscratch(0x40 * 6 + 0x90)
    for k in range(0, 0x40, 4):
        ctx.w32(obj + k, rng.getrandbits(32))
    for k in range(0, 0x270, 4):
        ctx.w32(mp + k, rng.getrandbits(32))
    for k in range(0, 0x40 * 6 + 0x90, 4):
        ctx.w32(lst + k, rng.getrandbits(32))
    for i in range(0x40):
        o = lst + 0x80 + 6 * i
        ctx.w8(o + 4, rng.choice([0x20, 0, 0x2F, rng.getrandbits(8)]))
    ctx.w16(mp + 2, rng.choice([0, 1, 0x7F, 0x80, -1, -0x80, -0x81, rng.randrange(-5000, 5000)]) & 0xFFFF)
    ctx.w32(mp + 0x258, lst)
    ctx.w32(obj + 0x2C, rng.choice([mp, mp, 0]))
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = obj


def save_buf(ctx):
    _recs(ctx)
    buf = ctx.hscratch(0xE20)
    ctx.args[0] = buf
    ctx.w8(ctx.sym['EventKind2Index'], ctx.rng.getrandbits(8))
    ctx.w8(ctx.sym['EventKind3Index'], ctx.rng.getrandbits(8))
    ctx.w8(ctx.sym['EventOrderCursor'], ctx.rng.getrandbits(8))


def load_buf(ctx):
    _recs(ctx)
    rng = ctx.rng
    buf = ctx.hscratch(0xE20)
    for k in range(0xE20 // 4 * 4 - 4, -1, -4):
        ctx.w32(buf + k, rng.getrandbits(32))
    ctx.w8(ctx.sym['AreaVariant'], rng.getrandbits(8))
    ctx.args[0] = buf


def none(ctx):
    _recs(ctx)


def order_walk(ctx):
    """FireKind1EventForSlot / FireNextKind2Event / FireNextKind0Event: the counters in EventKind0Index..B99."""
    _recs(ctx)
    rng = ctx.rng
    for k in range(4):
        ctx.w8(ctx.sym['EventKind0Index'] + k, rng.choice([0, 1, 2, 3, 0x3E, 0x3F, 0x40, 0xFF, rng.getrandbits(8)]))


SETUPS = {
    'GetEventRecord': lookup_ok,
    'GetEventGroup': lookup_ok,
    'GetEventMapPosition': point,
    'GetEventPositionHalfword': lookup_ok,
    'ShuffleEventOrder': shuffle,
    'FireEvent': fire_rec,
    'ResetEvent': fire_rec,
    'CanStartEvent': cond_rec,
    'IsEventReadyToArm': fire_rec,
    'ArmEvent': fire_rec,
    'MarkCompletedGroups': group_mark,
    'CountGroupMatches': group_count,
    'CloseEventGroup': close_group,
    'PickBestMatchingGroup': best_group,
    'CollectEvents': collect,
    'CollectUnfiredEvents': collect5,
    'CollectFiredEvents': collect5,
    'FireRandomUnfiredEvent': pick3,
    'FireKind1EventForSlot': order_walk,
    'FireKind1EventMarker': none,
    'FireFirstUnfiredEvent': kind_b02,
    'FireNextKind2Event': order_walk,
    'CheckKind2Kind3Events': none,
    'CheckKind6Event': id16,
    'FireKind7Event': one_b02,
    'FireRandomKind4Event': none,
    'FireRandomKind5Event': none,
    'FireRandomKind0Event': none,
    'FireNextKind0Event': order_walk,
    'TestCluePickup': obj_scan,
    'ResetKind6Event1B': none,
    'SaveEventState': save_buf,
    'LoadEventState': load_buf,
}
