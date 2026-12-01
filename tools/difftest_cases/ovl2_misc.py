"""difftest setups for OVERLAY2 functions that random data cannot test (`difftest.py -m ovl2`).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
# uninitialised out buffers on the caller's stack
STACK_ARGS = {'GetDistance3D': {2: 0}, 'FindObjectByBodyCapsules': {3: 0, 5: 0}, 'TestProbeAtPositionSimple': {0: 0},
              'DrawScreenQuad': {5: 3}}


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
        _list_head(ctx, ctx.sym['WorldObjects'] + 0x6A8 * i + 0x670, _chain(ctx, rng.choice([0x300, 0x1900, 0x1A00])))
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


# ---- overlay2/triggers_lights.c ---------------------------------------------------------------------------------------

def _light(ctx, p):
    """One MapLight record (20 bytes) with small timers, so that every branch of the modes is reached."""
    rng = ctx.rng
    _words(ctx, p, 8)
    small = [-2, -1, 0, 1, 2, 3, 4, 8, 9]
    mode = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8])
    vals = [rng.choice(small) for _ in range(4)]             # timer, repeats, phase, period
    if mode == 0:                                            # timer / repeats are divisors
        vals[0] = rng.choice([-2, -1, 1, 2, 3, 8])
        vals[1] = rng.choice([-2, -1, 1, 2, 3, 8])
    for i, v in enumerate(vals):
        ctx.w16(p + 8 + 2 * i, v)
    ctx.w8(p + 0x10, mode | rng.choice([0, 0x80]))
    ctx.w8(p + 0x11, rng.choice([0, 1, 1, 2, 0x40, 0x80, 0xC0]))
    ctx.w16(p + 0x12, rng.choice([0, 0x7F, 0x80, 0x81, 0x200]))


def _lights(ctx, n=8):
    base = ctx.hscratch(20 * n)
    for i in range(n):
        _light(ctx, base + 20 * i)
    ctx.w8(ctx.sym['GlobalByteTable'], ctx.rng.choice([0, 1, 2, 5, 0xFF]))
    ctx.w8(ctx.sym['GlobalByteTable'] + 1, ctx.rng.choice([0, 1, 2, 5, 0xFF]))
    return base


def step_lights(ctx):
    ctx.args[0] = _lights(ctx)
    ctx.args[1] = ctx.hscratch(0x20)
    ctx.args[2] = ctx.rng.choice([0, 1, 4, 8, -1])


def _piece(ctx, p, count):
    _words(ctx, p, 0x6A8)
    ctx.w16(p + 4, ctx.rng.choice([0, 0, 0, 1]))
    ctx.w16(p + 6, ctx.rng.choice([0, 0, 0, 1]))
    ctx.w16(p + 0x224, count)
    ctx.w32(p + 0x20C, ctx.hscratch(4))
    ctx.w32(p + 0x664, _lights(ctx))


def switch_off(ctx):
    p = ctx.hscratch(0x6A8)
    _piece(ctx, p, 8)
    ctx.args[0] = ctx.rng.randrange(8) | ctx.rng.choice([0, 0x10000])
    ctx.args[1] = p


def piece_lights(ctx):
    p = ctx.hscratch(0x6A8)
    _piece(ctx, p, ctx.rng.choice([0, 1, 4, 8]))
    ctx.args[0] = p
    ctx.rets['ResolveAnimPower'] = lambda m: m.rng.choice([0, 0x7F, 0x80, 0x81, 0x200])


def map_lights(ctx):
    n = ctx.rng.randrange(4)
    ctx.w16(ctx.sym['WorldObjectCount'], n)
    for i in range(n):
        _piece(ctx, ctx.sym['WorldObjects'] + 0x6A8 * i, ctx.rng.randrange(9))


def cell_flashes(ctx):
    """The map piece with one cell word, its model records (the last one marked) and the vertex / height tables."""
    rng = ctx.rng
    piece = ctx.hscratch(0x6A8)
    cells = ctx.hscratch(0x1000)
    models = ctx.hscratch(0x200)
    verts = ctx.hscratch(0x40)
    heights = ctx.hscratch(0x20)
    for k, v in ((0x230, cells), (0x234, models), (0x23C, verts), (0x240, heights)):
        ctx.w32(piece + k, v)
    first = rng.randrange(4)
    for i in range(0, 0x1000, 4):
        ctx.w32(cells + i, first << 4 | rng.getrandbits(4) | rng.getrandbits(15) << 17)
    count = rng.randrange(1, 5)
    for i in range(8):
        r = models + 12 * first + 0x18 * i
        _words(ctx, r, 0x18)
        ctx.w16(r, rng.randrange(8))
        ctx.w16(r + 4, rng.randrange(8))
        ctx.w16(r + 6, rng.choice([0, 1, 0x7FFF, 0x8000]))
        ctx.w8(r + 0x16, 0x80 if i >= count - 1 else 0)
    for i in range(32):
        ctx.w16(verts + 2 * i, rng.getrandbits(16))
    for i in range(16):
        ctx.w16(heights + 2 * i, rng.getrandbits(16))
    pos = ctx.hscratch(16)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.randrange(-0x40000, 0x40000))
    ctx.args[0] = pos
    ctx.args[1] = rng.choice([0, 100, 0x7FFF, 0xFFFF])
    ctx.rets['GetMapObjectAtPos'] = lambda m: m.rng.choice([0, piece, piece, piece])
    ctx.rets['ApproxDistance3D'] = lambda m: m.rng.choice([-1, 0, 99, 100, 101, 0x7FFE])
    ctx.rets['AllocLightFlash'] = lambda m: m.rng.choice([-1, 0, 1, 5, 63, 0x40]) & 0xFFFFFFFF


# ---- particles ---------------------------------------------------------------------------------------------------------

def _particle(ctx):
    p = ctx.hscratch(0x30)
    _words(ctx, p, 0x30)
    return p


def _alloc_particle(ctx):
    pool = [_particle(ctx) for _ in range(8)]
    ctx.rets['AllocParticle'] = lambda m: m.rng.choice([0] + pool)


def alloc_actor_particle(ctx):
    _alloc_particle(ctx)


def ring(ctx):
    p = _particle(ctx)
    ctx.w8(p + 0x28, ctx.rng.choice([0, 1, 0xF, 0x11, 0xFF]))      # 0x10 divides by zero
    ctx.args[0] = p


def emitter_particle(ctx):
    rng = ctx.rng
    e = ctx.hscratch(0x24)
    _words(ctx, e, 0x24)
    ctx.w16(e, rng.randrange(4))
    ctx.w16(e + 2, rng.choice([0, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0xFF, rng.getrandbits(8)]))
    for off in (0x1C, 0x20):
        ctx.w16(e + off, rng.choice([0, 1, -1, 2, -3, 100, -100, 0x7FFF]))
    ctx.w16(e + 8, rng.choice([0, 1, 0x1F, 0x7F, -1, rng.getrandbits(16)]))
    tex = ctx.hscratch(0x40)
    _words(ctx, tex, 0x40)
    ctx.args[0] = _particle(ctx)
    ctx.args[1] = e
    ctx.args[2] = tex
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)


def _rot_matrix_result(m):                                  # ApplyRotMatrix(vector, out): fills the three result words
    _poke(m, m.reg(5), m.rng.getrandbits(96).to_bytes(12, 'little'))
    return 0


def _faces(ctx, n):
    f = ctx.hscratch(12 * (n + 1))
    for i in range(n + 1):
        for k in range(4):
            ctx.w16(f + 12 * i + 2 * k, ctx.rng.randrange(16))
        ctx.w16(f + 12 * i + 8, ctx.rng.getrandbits(16))
        ctx.w8(f + 12 * i + 0xA, 0x80 if i == n else ctx.rng.randrange(0x80))
        ctx.w8(f + 12 * i + 0xB, ctx.rng.getrandbits(8))
    return f


def _verts(ctx):
    xy = ctx.hscratch(0x40)
    zs = ctx.hscratch(0x20)
    _words(ctx, xy, 0x40)
    _words(ctx, zs, 0x20)
    return xy, zs


def debris_particle(ctx):
    ctx.args[2] = _faces(ctx, 0)
    ctx.args[3], ctx.args[4] = _verts(ctx)
    _alloc_particle(ctx)
    ctx.rets['ApplyRotMatrix'] = _rot_matrix_result


def debris_cloud(ctx):
    rng = ctx.rng
    a = ctx.hscratch(0x40)
    _words(ctx, a, 0x40)
    owner = ctx.hscratch(0x230)
    _words(ctx, owner, 0x230)
    ctx.w32(a + 0x2C, rng.choice([0, owner]))
    model = ctx.hscratch(0x30)
    _words(ctx, model, 0x30)
    ctx.w32(model + 8, _faces(ctx, rng.randrange(6)))
    ctx.w32(model + 0xC, rng.choice([0, 0x80070000]))
    slot = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x60)
    _words(ctx, obj, 0x60)
    ctx.w32(slot + 0x38, obj)
    ctx.args[0] = a
    ctx.args[1] = rng.choice([0, model, model, model])
    ctx.args[2], ctx.args[3] = _verts(ctx)
    ctx.rets['AllocFileSlot'] = lambda m: m.rng.choice([0, slot, slot, slot])


def smoke_emitter(ctx):
    rng = ctx.rng
    f = ctx.hscratch(0x40)
    o = ctx.hscratch(0x60)
    _words(ctx, o, 0x60)
    desc = rng.choice([0x40, 0x4B] + list(range(0x4C, 0x56)))
    ctx.w16(o + 0x34, desc)
    ctx.w32(o + 0x3C, rng.choice([0, 1, 2, 5]))
    ctx.w32(o + 0x40, rng.choice([0, 1, 2, 5]))
    ctx.w32(o + 0x4C, rng.choice([0, 1]))
    ctx.w32(o + 0x58, rng.choice([0, 0x80070000]))
    e = ctx.sym['SmokeEmitterDescriptors'] + 8 * (desc - 0x40)
    ctx.w32(e, rng.getrandbits(32))
    ctx.w8(e + 4, rng.choice([1, 2, 9]))
    ctx.w8(e + 5, rng.choice([1, 2, 9]))
    ctx.w16(e + 6, rng.choice([0, 5, 0x105]))
    ctx.w16(f + 0x32, rng.choice([3, 0x19, 0x1A, 0x1A, 0]))
    ctx.w32(f + 0x38, o)
    ctx.args[0] = f
    ctx.rets['ApproxDistance2D'] = lambda m: m.rng.choice([0, 0x25FF, 0x2600, 0x2800, 0x2801, 0x5000])
    _alloc_particle(ctx)


def flare_spiral(ctx):
    rng = ctx.rng
    v = ctx.hscratch(8)
    ctx.w16(v, rng.choice([-0x21, -0x20, 0, 0xA0, 0x160, 0x161, rng.randrange(-0x20, 0x160)]))
    ctx.w16(v + 2, rng.choice([0, 0x78, 0xF0, rng.randrange(-0x40, 0x140)]))
    for i in range(6):
        ctx.w16(ctx.sym['FlarePhaseTable'] - 2 * i, rng.getrandbits(12))
    for i in range(6):
        ctx.w16(ctx.sym['FlareRingIndexTable'] + 2 * i, rng.randrange(8))
    for i in range(0x1000):
        ctx.w16(ctx.sym['SineTable'] + 2 * i, rng.choice([0, rng.getrandbits(16)]))
    ctx.args[0] = v
    ctx.rets['SquareRoot0'] = lambda m: m.rng.choice([0, 1, 100, 0xC8, 0x200])


SETUPS = {'ovl2:FindByteInBuffer': find_byte, 'ovl2:ComputeDamageFalloff': falloff,
          'ovl2:GetShotDamageIndex': shot_index,
          'ovl2:ApplyHit': apply_hit, 'ovl2:FindObjectByBodyCapsules': body_capsules,
          'ovl2:TestEnemyAttackOnPlayer': attack_test, 'ovl2:TestPlayerAttackOnEnemies': attack_test,
          'ovl2:TestWeaponSwingHit': swing_test, 'ovl2:ApplyAreaDamage': area_damage,
          'ovl2:StepLightRecords': step_lights, 'ovl2:SwitchOffMapLight': switch_off,
          'ovl2:UpdatePieceLights': piece_lights, 'ovl2:UpdateMapLights': map_lights,
          'ovl2:StartCellLightFlashes': cell_flashes,
          'ovl2:AllocActorParticle': alloc_actor_particle, 'ovl2:ParticleExpandingRing': ring,
          'ovl2:InitParticleFromEmitter': emitter_particle, 'ovl2:CreateDebrisParticle': debris_particle,
          'ovl2:SpawnDebrisCloud': debris_cloud, 'ovl2:SmokeEmitterState': smoke_emitter,
          'ovl2:DrawFlareSpiral': flare_spiral}
