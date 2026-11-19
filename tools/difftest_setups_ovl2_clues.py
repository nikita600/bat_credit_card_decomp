"""difftest setups for src/reimpl/ovl2/ovl2_clues.c (OVERLAY2 clue / event data loader), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
from difftest_setups_ovl2_ev import _recs

STACK_ARGS = {}


def _cstring(ctx, text):
    p = ctx.hscratch(16)
    for k, ch in enumerate(text.encode() + b'\0'):
        ctx.w8(p + k, ch)
    return p


def clues_handler(ctx):
    """Sub file with 0..10 records of 0x14 bytes (event / group / position tags, indices in range and just past it),
    ended by the tag -1; the allocation, the size query and the set-up may fail."""
    _recs(ctx)
    rng = ctx.rng
    n = rng.choice([0, 1, 3, 6, 10])
    buf = ctx.hscratch(4 + 0x14 * 12)
    for k in range(n):
        o = buf + k * 0x14
        typ = rng.choice([0, 1, 2])
        if typ == 0:
            idx = rng.choice([0, 1, 199, rng.randrange(200), rng.randrange(200), 200])
            tag = idx
        elif typ == 1:
            idx = rng.choice([0, 1, 0x31, rng.randrange(0x32), rng.randrange(0x32), 0x32])
            tag = 0x10000 | idx
        else:
            idx = rng.choice([0, 1, 0x1F, rng.randrange(0x20), rng.randrange(0x20), 0x20])
            tag = 0x20000 | idx
        tag |= rng.choice([0, 0, 0x8000 if idx >= 0x8000 else 0, rng.getrandbits(2) << 24])
        ctx.w32(o, tag)
        for j in range(4, 0x14, 4):
            ctx.w32(o + j, rng.getrandbits(32))
    ctx.w32(buf + n * 0x14, 0xFFFFFFFF)
    size = rng.choice([0, 0x100, 0x100, 0x2000, rng.getrandbits(16)])
    ctx.rets['GetSubFileSize'] = lambda m, v=size: v
    ctx.rets['AllocMemory'] = lambda m, v=rng.choice([0, buf, buf, buf]): v
    ctx.rets['LoadSubFile'] = lambda m, v=rng.choice([0, 0, 0, 0, 1, 5]): v
    ctx.args[0] = rng.choice([0, 1, 2, 3, rng.randrange(0, 80)])
    ctx.args[1] = _cstring(ctx, rng.choice(['A', 'B1', 'CLUE2']))


def clues_reload(ctx):
    """ReloadClueData: the level changed (or not), keep id 0xFF or not, kind 7 events fired with matching sub types."""
    _recs(ctx)
    rng = ctx.rng
    level = rng.getrandbits(8)
    ctx.w8(ctx.sym['AreaVariant'], level)
    ctx.w16(ctx.sym['LastLoadedClueLevel'], level if rng.random() < 0.15 else rng.choice([0, 1, 0xFF, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['EventOrderCursor'], rng.getrandbits(8))
    if rng.random() < 0.7:
        # many fired kind 7 events, the sub types drawn from a small set so the lists meet
        base = ctx.sym['EventRecords']
        for i in range(200):
            if rng.random() < 0.15:
                o = base + i * 14
                ctx.w16(o, (ctx.r32(o) & 0xF1FF & ~0x1000) | (7 << 9) | rng.choice([0, 0x1000, 0x1000]))
                ctx.w8(o + 2, rng.randrange(6))
    # the list of fired events lives in a 36 entry stack array: keep it within that (the original overflows into its saved registers)
    base = ctx.sym['EventRecords']
    seen = 0
    for i in range(200):
        o = base + i * 14
        fl = ctx.r32(o) & 0xFFFF
        if ((fl >> 9) & 7) == 7 and fl & 0x1000:
            seen += 1
            if seen > 30:
                ctx.w16(o, fl & ~0x1000)
    ctx.rets['CluesHandler'] = lambda m, v=rng.choice([0, 0, 0, 0, 1, 2]): v
    ctx.args[0] = rng.choice([0xFF, 0, 1, 7, rng.randrange(0, 200)])


SETUPS = {
    'CluesHandler': clues_handler,
    'ReloadClueData': clues_reload,
}
