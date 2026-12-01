"""difftest setups for OVERLAY2 functions that random data cannot test (`difftest.py -m ovl2`).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
# uninitialised out buffers on the caller's stack
STACK_ARGS = {'GetDistance3D': {2: 0}, 'FindObjectByBodyCapsules': {3: 0, 5: 0}, 'TestProbeAtPositionSimple': {0: 0}}


def find_byte(ctx):
    """FindByteInBuffer: with n > 127 the s8 index wraps and the loop never ends (in both versions), so n <= 127."""
    rng = ctx.rng
    buf = ctx.hscratch(0x80)
    for i in range(0x80):
        ctx.w8(buf + i, rng.randrange(8))
    ctx.args[0] = rng.randrange(10) | rng.choice([0, 0x100, 0xFFFFFF00])
    ctx.args[1] = buf
    ctx.args[2] = rng.choice([0, 1, 4, 5, 127, rng.randrange(128)]) | rng.choice([0, 0, 0xFFFFFF00])


def falloff(ctx):
    """ComputeDamageFalloff: a radius of zero (or 2 * radius == 0) traps in the original with break 7."""
    rng = ctx.rng
    ctx.args[1] = rng.choice([1, 0x100, 0x500, rng.randrange(1, 0x7FFFFFFF)])
    ctx.args[2] = rng.choice([0, ctx.args[1], 2 * ctx.args[1] & 0xFFFFF, rng.randrange(0x100000)])


def shot_index(ctx):
    """GetShotDamageIndex: a record of the table; the upper half of the argument is not part of the s16 index."""
    ctx.args[0] = ctx.rng.randrange(37) | (ctx.rng.getrandbits(16) << 16)


# ---- overlay2/damage.c ------------------------------------------------------------------------------------------------

def _words(ctx, p, n):
    for i in range(0, n, 4):
        ctx.w32(p + i, ctx.rng.getrandbits(32))


def _vec(ctx, p):
    """A position near the origin, so that distances land on both sides of the thresholds."""
    for i in range(3):
        ctx.w32(p + 4 * i, ctx.rng.randrange(-0x180, 0x180) & 0xFFFFFFFF)


def _mocap(ctx):
    """Mocap block: weapon points / capsules at +0x10F8 (12 x 16 bytes) and the event bits at +0x11B8."""
    m = ctx.hscratch(0x1200)
    for i in range(12):
        _words(ctx, m + 0x10F8 + 16 * i, 16)
        _vec(ctx, m + 0x10F8 + 16 * i)
    ctx.w16(m + 0x11B8, ctx.rng.choice([0, 0xFFF, ctx.rng.getrandbits(12), 1 << ctx.rng.randrange(12)]))
    ctx.w32(m + 0x14, ctx.rng.choice([0, 1]))
    return m


def _slot(ctx, cls=None):
    """A slot (class, state, state stack) with an object that has the fields the damage code reads."""
    rng = ctx.rng
    s = ctx.hscratch(0x40)
    o = ctx.hscratch(0xB0)
    _words(ctx, o, 0xB0)
    _vec(ctx, o)
    data = ctx.hscratch(0x30)
    _words(ctx, data, 0x30)
    ctx.w8(data + 9, rng.choice([0x40, 0x7F, 0x80, 0xFF]))
    ctx.w32(o + 0x34, data)
    ctx.w32(o + 0x38, _mocap(ctx))
    ctx.w32(o + 0x58, rng.choice([0, 0x100000, 0x400000, 0x2000000, rng.getrandbits(32)]))
    deff = ctx.hscratch(0x40)
    ctx.w32(deff + 0x30, rng.choice([0, 0x20, 0x80, 0xA0]))
    ctx.w32(o + 0x64, deff)
    ctx.w32(o + 0x68, _mocap(ctx))
    if cls is None:
        cls = rng.choice([0x100, 0x300, 0x500, 0x500, 0x900, 0x1900, 0x1A00, 0x400, 0x1200, 0x1000, 0x700])
    for i in range(0, 0x40, 4):
        ctx.w32(s + i, 0)
    for i in range(0x0C, 0x30, 4):
        ctx.w32(s + i, rng.getrandbits(16))
    ctx.w16(s + 0x30, rng.randrange(2, 6))                  # state stack depth (9 entries)
    ctx.w16(s + 0x32, rng.choice([0, 4, 5, 8, 0xE, 0xF, 0x13, 0x14, 0x19, 0x20]))
    ctx.w16(s + 0x36, cls | rng.randrange(4))
    ctx.w32(s + 0x38, o)
    return s


def _chain(ctx, cls, n=None):
    """0..3 linked slots, mostly of the class cls."""
    nodes = [_slot(ctx, cls if ctx.rng.random() < 0.8 else None) for _ in range(ctx.rng.randrange(4) if n is None else n)]
    for a, b in zip(nodes, nodes[1:]):
        ctx.w32(a, b)
    return nodes


def _list_head(ctx, lst, nodes):
    """Slot list header: head at +0, cursor at +8."""
    ctx.w32(lst, nodes[0] if nodes else 0)
    ctx.w32(lst + 4, 0)
    ctx.w32(lst + 8, 0)


def _list(ctx, cls=None):
    nodes = _chain(ctx, cls)
    lst = ctx.hscratch(0x10)
    _list_head(ctx, lst, nodes)
    return lst, nodes


def apply_hit(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, _slot(ctx), _slot(ctx), _slot(ctx, 0x100), _slot(ctx, 0x500), _slot(ctx, 0x500)])
    ctx.args[1] = rng.choice([0, _slot(ctx), _slot(ctx), _slot(ctx)])
    ctx.rets['HasZeroKindLimit'] = lambda m: m.rng.choice([0, 0, 1])
    ctx.rets['IsEnemyDeadOrMissing'] = lambda m: m.rng.choice([0, 0, 1])


def body_capsules(ctx):
    rng = ctx.rng
    cls = rng.choice([0x100, 0x500])
    lst, nodes = _list(ctx, cls)
    pos = ctx.hscratch(16)
    _vec(ctx, pos)
    ctx.args[0] = pos
    ctx.args[1] = lst
    ctx.args[2] = cls
    ctx.args[3] = ctx.hscratch(4)
    ctx.args[4] = rng.choice([0] + nodes)
    ctx.args[5] = ctx.hscratch(4)
    ctx.rets['GetDistance3D'] = lambda m: m.rng.choice([0, 0x40, 0xFF, 0x100, 0x101, m.rng.randrange(0x200)])


def _poke(m, addr, data):
    m.uc.mem_write(addr & 0x1FFFFFFF, data)


def _attack_rets(ctx, nodes):
    def find(m):                                            # also writes the two out parameters, as the real function does
        _poke(m, m.reg(7), bytes([m.rng.randrange(6), 0]))
        out = int.from_bytes(m.uc.mem_read((m.reg(29) + 0x14) & 0x1FFFFFFF, 4), 'little')
        _poke(m, out, bytes([m.rng.randrange(2), 0]))
        return m.rng.choice([0] + nodes)
    ctx.rets['FindObjectByBodyCapsules'] = find
    ctx.rets['HasZeroKindLimit'] = lambda m: m.rng.choice([0, 0, 0, 1])
    ctx.rets['IsEnemyDeadOrMissing'] = lambda m: m.rng.choice([0, 0, 0, 1])
    ctx.rets['GetScaledEnemyHealth'] = lambda m: m.rng.choice([0, 4, 5, 100, m.rng.getrandbits(16)])
    ctx.rets['GetHitStrength'] = lambda m: m.rng.choice([0, 1, 100, 0x9000])
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(15)
    ctx.w32(ctx.sym['GameSlotQueue'], _list(ctx)[0])
    ctx.w32(ctx.sym['ObjectQueue'], _list(ctx)[0])
    for i in range(16):
        ctx.w16(ctx.sym['HitReactionTable'] + 2 * i, ctx.rng.getrandbits(8))


def attack_test(ctx):
    """TestEnemyAttackOnPlayer / TestPlayerAttackOnEnemies(object with the mocap block at +0x38, source slot, sound block)."""
    nodes = [_slot(ctx, 0x500), _slot(ctx, 0x100), _slot(ctx, 0x500)]
    me = _slot(ctx)
    o = ctx.hscratch(0x40)
    ctx.w32(o + 0x38, _mocap(ctx))
    ctx.args[0] = o
    ctx.args[1] = me
    _attack_rets(ctx, nodes)


def swing_test(ctx):
    rng = ctx.rng
    nodes = [_slot(ctx, 0x500), _slot(ctx, 0x300), _slot(ctx, 0x500)]
    a = ctx.hscratch(0x100)
    _words(ctx, a, 0x100)
    for i in range(6):
        _vec(ctx, a + 0x98 + 16 * i)
    ctx.w32(a + 0x58, rng.choice([0, 0x100000, rng.getrandbits(32)]))
    deff = ctx.hscratch(0x40)
    ctx.w32(deff + 0x30, rng.choice([0, 0x20, 0x80, 0xA0]))
    ctx.w32(a + 0x64, deff)
    ctx.w32(a + 0x68, _mocap(ctx))
    wpn = ctx.hscratch(0x40)
    ctx.w32(wpn + 0x2C, rng.choice([0, 1, 1]))
    ctx.args[0] = a
    ctx.args[1] = _slot(ctx, 0x100)
    ctx.args[2] = wpn
    _attack_rets(ctx, nodes)

    def probe(m):                                           # the result block: code and the object that stopped the probe
        _poke(m, m.reg(4), bytes([m.rng.choice([0, 1, 5, 5]), 0]))
        _poke(m, m.reg(4) + 8, m.rng.choice(nodes).to_bytes(4, 'little'))
        return 0
    ctx.rets['TestProbeAtPositionSimple'] = probe


def area_damage(ctx):
    rng = ctx.rng
    ctx.w16(ctx.sym['WorldObjectCount'], rng.randrange(3))
    for i in range(3):                                      # the world object's slot list is embedded at +0x670
        _list_head(ctx, ctx.sym['WorldObjects'] + 0x8D8 * i + 0x670, _chain(ctx, rng.choice([0x300, 0x1900, 0x1A00])))
    ctx.w32(ctx.sym['ObjectQueue'], _list(ctx, 0x500)[0])
    ctx.w32(ctx.sym['VisibleObjectList'], _list(ctx, 0x900)[0])
    ctx.w32(ctx.sym['CurrentScene'], _slot(ctx, 0x100))
    vo = ctx.hscratch(16)
    _vec(ctx, vo)
    ctx.args[1] = vo
    ctx.args[2] = rng.choice([0, 0x100, 0x180, 0x7FFF])
    ctx.args[4] = rng.choice([0, 1, 0x10, 0x100, 0x1000, 0x10000000, 0x20000000, 0x30000000, rng.getrandbits(32) & ~0x1111])
    ctx.rets['ApproxDistance2D'] = lambda m: m.rng.choice([0, 0xFF, 0x100, 0x101, 0x180, 0x181])
    ctx.rets['ComputeDamageFalloff'] = lambda m: m.rng.getrandbits(16)


SETUPS = {'ovl2:FindByteInBuffer': find_byte, 'ovl2:ComputeDamageFalloff': falloff,
          'ovl2:GetShotDamageIndex': shot_index,
          'ovl2:ApplyHit': apply_hit, 'ovl2:FindObjectByBodyCapsules': body_capsules,
          'ovl2:TestEnemyAttackOnPlayer': attack_test, 'ovl2:TestPlayerAttackOnEnemies': attack_test,
          'ovl2:TestWeaponSwingHit': swing_test, 'ovl2:ApplyAreaDamage': area_damage}
