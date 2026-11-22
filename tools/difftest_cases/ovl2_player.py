"""difftest setups for src/reimpl/ovl2/ovl2_player.c (OVERLAY2 player actor), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
STACK_ARGS = {}


def _rnd(ctx, addr, n):
    for off in range(0, n, 4):
        ctx.w32(addr + off, ctx.rng.getrandbits(32))


def _pactor(ctx, size=0xA0):
    """A random actor block with an animation flag halfword (word 0x68) and an actor kind record (word 0x64)."""
    a = ctx.hscratch(size)
    _rnd(ctx, a, size)
    anim = ctx.hscratch(0x20)
    _rnd(ctx, anim, 0x20)
    ctx.w32(a + 0x68, anim)
    return a, anim


def _slots(ctx, fill):
    """The 8 player slots PlayerSlots: each empty with probability `fill` of being used."""
    rng = ctx.rng
    base = ctx.sym['PlayerSlots']
    out = []
    for i in range(8):
        if rng.random() < fill:
            a, anim = _pactor(ctx)
            sl = ctx.hscratch(0x40)
            _rnd(ctx, sl, 0x40)
            ctx.w32(sl + 0x38, a)
            ctx.w16(sl + 0x32, rng.choice([0, 3, 4, 5, 6, 0x1D, rng.getrandbits(16)]))
            ctx.w32(base + i * 4, sl)
            out.append((sl, a))
        else:
            ctx.w32(base + i * 4, 0)
            out.append(None)
    return out


def player_handler(ctx):
    rng = ctx.rng
    base = ctx.sym['PlayerSlots']
    for i in range(8):
        ctx.w32(base + i * 4, rng.getrandbits(32))
    sizes = [rng.choice([0, 0x100, 0x1000, rng.getrandbits(16)]) for _ in range(16)]
    ctx.rets['GetSubFileSize'] = lambda m, s=sizes: s[m.__dict__.setdefault('_n', [0]).__setitem__(0, m._n[0] + 1) or (m._n[0] - 1) % 16]
    buf = ctx.hscratch(0x40)
    ctx.rets['AllocMemory'] = lambda m, v=rng.choice([0, buf, buf, buf]): v
    # the file name table: short text strings
    for i in range(3):
        p = ctx.sym['PlayerFileNames'] + i * 0x60
        for k in range(5):
            ctx.w8(p + k, rng.choice([0x41, 0x42, 0x31, 0x32]))
        ctx.w8(p + 5, 0)


def slot_new(ctx):
    """CreatePlayerSlot(cb, slot): the wanted slot busy / free / 0xFFFF, the allocator giving slots or NULL, no animation record."""
    rng = ctx.rng
    _slots(ctx, rng.choice([0.0, 0.3, 0.7, 1.0]))
    sl1, a1 = ctx.hscratch(0x40), ctx.hscratch(0xA0)
    sl2, a2 = ctx.hscratch(0x40), ctx.hscratch(0xA0)
    for sl, a in ((sl1, a1), (sl2, a2)):
        _rnd(ctx, sl, 0x40)
        _rnd(ctx, a, 0xA0)
        ctx.w32(sl + 0x38, a)
    anim = ctx.hscratch(0x20)
    _rnd(ctx, anim, 0x20)
    first = rng.choice([0, sl1, sl1, sl1])

    def alloc(m, s=(first, sl2)):
        n = m.__dict__.get('_alloc', 0)
        m._alloc = n + 1
        return s[n % 2]

    ctx.rets['AllocFileSlot'] = alloc
    ctx.rets['ReleaseFirstActiveActor'] = lambda m, v=rng.choice([0, anim, anim, anim]): v
    ctx.rets['CreateHelperObject'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['CountPlayerSlots'] = lambda m, v=rng.choice([0, 1, 1, 2]): v
    ctx.w32(ctx.sym['GameSlotQueue'], ctx.hscratch(0x10))
    ctx.args[0] = rng.choice([0x80100100, 0x80100200])
    ctx.args[1] = rng.choice([0xFFFF, 0xFFFF, 0, 1, 3, 7, 0xFFFF, rng.getrandbits(3)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def slot_count(ctx):
    _slots(ctx, ctx.rng.choice([0.0, 0.3, 0.5, 1.0]))


def actor_start(ctx):
    """SetPlayerStartPoint(actor, pos)."""
    a, _ = _pactor(ctx)
    o = ctx.hscratch(0x10)
    ctx.w32(a + 0x50, o)
    ctx.w32(o + 0x38, ctx.rng.getrandbits(32))
    pos = ctx.hscratch(0x10)
    _rnd(ctx, pos, 0x10)
    ctx.args[0], ctx.args[1] = a, pos


def slots_start(ctx):
    """MovePlayersToStart(level, pos): levels 0, 0x10, 0x11 and others, slots with states below / above 5."""
    rng = ctx.rng
    for ent in _slots(ctx, rng.choice([0.3, 0.7, 1.0])):
        if ent:
            ctx.w32(ent[1] + 0x50, ctx.hscratch(0x40))
            ctx.w32(ctx.r32(ent[1] + 0x50) + 0x38, rng.getrandbits(32))
    for i in range(3):
        ctx.w32(ctx.sym['ActorKindTable'] + i * 0x60 + 0x2C, rng.getrandbits(32))
    pos = ctx.hscratch(0x10)
    _rnd(ctx, pos, 0x10)
    ctx.args[0] = rng.choice([0, 0, 1, 0x10, 0x11, 0x12, 0x0F, 5, rng.getrandbits(16)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)
    ctx.args[1] = pos


def floor_info(ctx):
    """UpdatePlayerHeightInfo(player, _, actor): a tile (or none) with floor and ceiling distances on both sides of 0x800."""
    rng = ctx.rng
    p, _ = _pactor(ctx)
    a, _ = _pactor(ctx)
    ctx.w32(p + 0x58, rng.getrandbits(32))
    ctx.w32(a + 0x30, rng.choice([0, 0, ctx.hscratch(0x10)]))
    ctx.w32(a + 0x4, rng.choice([0, 0x100, 0x800, 0x801, rng.getrandbits(14)]))
    ctx.w32(a + 0x0, rng.getrandbits(16))
    ctx.w16(a + 0x12, rng.choice([rng.getrandbits(16), (rng.randrange(0, 4) * 0x400 - 0x200 - rng.choice([0, 1, 2])) & 0xFFFF]))
    ceil = rng.choice([0xFA, 0x100, 0x7FF, 0x800, 0x801, 0x900, 0x1000, rng.getrandbits(13)])
    floor = rng.choice([0, 0x100, 0x800, 0x801, rng.getrandbits(13), ceil - 0x800, ceil - 0x801, ceil - 0x7FF])
    ctx.rets['GetMessageOffset'] = lambda m, v=ceil: v
    ctx.rets['GetMessageVerticalOffset'] = lambda m, v=floor: v
    ctx.w32(ctx.sym['MapFlags'], rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2] = p, 0, a


def timer_down(ctx):
    """CountDownActorTimer(actor): flag 0x10000 set or not, the timer byte 0, 1, 2."""
    rng = ctx.rng
    a, _ = _pactor(ctx)
    ctx.w32(a + 0x58, rng.choice([0x10000, 0x10080, 0x1FFFF, 0, rng.getrandbits(32)]))
    ctx.w8(a + 0x8A, rng.choice([0, 1, 1, 2, 0xFF]))
    ctx.w16(ctx.r32(a + 0x68), rng.getrandbits(16))
    ctx.args[0] = a


def hit_points(ctx):
    """ApplyPlayerDamageOrHeal(amount): counters f8C and def->f24 around the amount."""
    rng = ctx.rng
    scene = ctx.hscratch(0x40)
    p, _ = _pactor(ctx)
    d = ctx.hscratch(0x60)
    _rnd(ctx, d, 0x60)
    cur = rng.choice([0, 1, 5, 100, -3, rng.getrandbits(16)])
    ctx.w16(p + 0x8C, cur)
    ctx.w32(p + 0x64, d)
    ctx.w16(d + 0x24, rng.choice([0, 0, 1, 2, 5, 100, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(scene + 0x38, p)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    amount = rng.choice([0, 1, 2, 5, 100, cur, cur + 1, cur - 1, cur + 5, 0xFFFF8000 & 0xFFFFFFFF, rng.randrange(0, 300)]) & 0xFFFFFFFF
    ctx.args[0] = amount


SETUPS = {
    'PlayerHandler': player_handler,
    'CreatePlayerSlot': slot_new,
    'CountPlayerSlots': slot_count,
    'SetPlayerStartPoint': actor_start,
    'MovePlayersToStart': slots_start,
    'UpdatePlayerHeightInfo': floor_info,
    'CountDownActorTimer': timer_down,
    'ApplyPlayerDamageOrHeal': hit_points,
}
