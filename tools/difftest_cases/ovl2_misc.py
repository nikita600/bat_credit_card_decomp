"""difftest setups for OVERLAY2 functions that random data cannot test (`difftest.py -m ovl2`).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""
# uninitialised out buffers on the caller's stack
STACK_ARGS = {'GetDistance3D': {2: 0}, 'FindObjectByBodyCapsules': {3: 0, 5: 0}, 'TestProbeAtPositionSimple': {0: 0},
              'DrawScreenQuad': {5: 3}, 'SetParticleColour': {0: 4}, 'GetPlayerModelTables': {1: 0, 2: 0, 3: 0},
              'StepBouncingObject': {3: 0},
              # the two input vectors (they may start with a zero byte, so not as C strings) and the uninitialised output
              'GetSVectorDistance': {0: 6, 1: 6, 2: 0}}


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


# ---- enemies and the node graph -----------------------------------------------------------------------------------------

def _enemy_rec(ctx):
    rng = ctx.rng
    r = ctx.hscratch(0x24)
    _words(ctx, r, 0x24)
    ctx.w8(r + 8, rng.randrange(4))
    ctx.w16(r + 0x14, rng.choice([0x2D, 0x35, 0x29, 0x2C, 0, 0x20]))
    ctx.w16(r + 0x16, rng.choice([0, 0x40, 0x41, 0x80, rng.getrandbits(16)]))
    ctx.w16(r + 0x18, rng.choice([0, 1, 5, 0x40, 0x7F, 0x80, 0x3E8, 0x500]))
    ctx.w16(r + 0x1A, rng.choice([0, 1, 5, 0x19, 0x1A, 0x1B, 0x30]))
    return r


def enemy_hit(ctx):
    rng = ctx.rng
    f = ctx.hscratch(0x60)
    _words(ctx, f, 0x60)
    sp = rng.randrange(2, 7)
    ctx.w16(f + 0x30, sp)
    ctx.w16(f + 0x32, rng.choice([3, 6, 7, 0x1A, 0x20]))
    for i in range(9):
        ctx.w16(f + 0xC + 4 * i, rng.choice([0, 1, 5, 0x1F, 0x40, 0x80, 0xFF, 0x1B]))
    o = ctx.hscratch(0xC0)
    _words(ctx, o, 0xC0)
    scene = ctx.hscratch(0x10)
    ctx.w16(scene + 2, rng.choice([0xE5, 0xE0, 0xE1, 5]))
    ctx.w32(o + 0x38, scene)
    ctx.w32(o + 0x58, rng.choice([0, 0x2000, 0x12000000, 0x10000000, 0x40000, 0x100000, 0x12002000, rng.getrandbits(32)]))
    ctx.w8(o + 0x56, rng.choice([0, 1, 2, 3]))
    ctx.w16(o + 0xAC, rng.choice([0, 0x3C, 0x8D, 0x100, 0xFFFF]))
    ctx.w16(o + 0x5C, rng.choice([0, 2, 0x40, 0x80, 0x100]))
    ctx.w16(o + 0x84, rng.choice([-1, 0xEE, 0xFD, 1]))
    rec = _enemy_rec(ctx)
    tab = ctx.hscratch(0x210 * 4)
    ctx.w32(ctx.sym['EnemyRecordTable'], tab)
    ctx.w16(ctx.sym['SharedBossHitPoints'], rng.choice([0, 1, 5, 0x40, 0x100, -3]))
    for i in range(12):
        ctx.w32(ctx.sym['EnemyHudPictureTable'] + 4 * i, rng.getrandbits(32))
    m = ctx.hscratch(0x60)
    _words(ctx, m, 0x60)
    ctx.args[0] = f
    ctx.args[1] = m
    ctx.args[2] = o
    ctx.args[3] = rec
    ctx.args[4] = rng.choice([0, 1, 2, 3])
    ctx.rets['IsBossType'] = lambda m_: m_.rng.choice([0, 1])
    ctx.rets['IsEnemyRecordMarkNot27'] = lambda m_: m_.rng.choice([0, 1])
    ctx.rets['IsOtherObjectFlagged'] = lambda m_: m_.rng.choice([0, 1])
    ctx.rets['GetBossObject'] = lambda m_: m_.rng.choice([0, 0x80070000])
    ctx.rets['GetKindRecordHalfword'] = lambda m_: m_.rng.choice([0, 1, 0x1B, -1 & 0xFFFF])


def enemy_init(ctx):
    rng = ctx.rng
    o = ctx.hscratch(0xC0)
    _words(ctx, o, 0xC0)
    ctx.w32(o + 0x34, _enemy_rec(ctx))
    p = ctx.hscratch(0x40)
    _words(ctx, p, 0x40)
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x10, 0x11, 0x12, 5]))
    ctx.w8(ctx.sym['GlobalByteTable'] + 0x83, rng.choice([0, 1, 50, 0xFF]))
    ctx.args[1] = o
    ctx.args[2] = p
    ctx.rets['GetMessageVerticalOffset'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetKindRecordHalfword'] = lambda m: m.rng.choice([0, 1, 0x1B, 0xFFFF])


def _graph_world(ctx, ncount, ecount):
    rng = ctx.rng
    w = ctx.hscratch(0x260)
    _words(ctx, w, 0x260)
    nodes = ctx.hscratch(16 * 8)
    for i in range(8):
        _words(ctx, nodes + 16 * i, 16)
        for k in range(4):
            ctx.w8(nodes + 16 * i + 0xA + k, rng.choice([0xFF, 0xFF, rng.randrange(8)]))
    ctx.w16(w + 0x210, ncount)
    ctx.w16(w + 0x212, ecount)
    ctx.w32(w + 0x244, nodes)
    return w


def node_graph(ctx):
    ctx.args[0] = _graph_world(ctx, ctx.rng.choice([0, 1, 3, 8]), 0)


def world_after_load(ctx):
    ctx.args[0] = _graph_world(ctx, ctx.rng.choice([0, 2, 8]), ctx.rng.choice([-1, 0, 1, 3, 5]))
    ctx.w32(ctx.sym['ObjectQueue'], ctx.hscratch(16))


# ---- actors and spawners ------------------------------------------------------------------------------------------------

def _actor(ctx, size=0x100):
    a = ctx.hscratch(size)
    _words(ctx, a, size)
    ctx.w32(a + 0x68, _mocap(ctx))
    return a


def reset_motion(ctx):
    ctx.args[0] = _actor(ctx)


def helper_object(ctx):
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x660)
    _words(ctx, slot, 0x40)
    _words(ctx, obj, 0x660)
    ctx.w32(slot + 0x38, obj)
    ctx.args[0] = _actor(ctx)
    ctx.rets['AllocFileSlot'] = lambda m: m.rng.choice([0, slot, slot])
    ctx.w32(ctx.sym['GameSlotQueue'], ctx.hscratch(16))


def boss_projectile(ctx):
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x60)
    proj = ctx.hscratch(0x30)
    ctx.w32(slot + 0x38, obj)
    ctx.w32(obj + 0x44, proj)
    ctx.w16(proj + 0xC, rng.getrandbits(16))
    ctx.args[0] = _actor(ctx)
    ctx.args[1] = rng.choice([0x2A, 0x2C, 0x30, 0x21, 0x12345])
    ctx.rets['SpawnProjectile'] = lambda m: slot
    ctx.rets['GetMessageOffset'] = lambda m: m.rng.getrandbits(16)
    ctx.w32(ctx.sym['GameSlotList'], ctx.hscratch(16))


# ---- cape vertex cache and gadget carousel ---------------------------------------------------------------------------------

def vertex_cache(ctx):
    rng = ctx.rng
    o = ctx.hscratch(0x80)
    _words(ctx, o, 0x80)
    t1 = ctx.hscratch(0x80)
    t2 = ctx.hscratch(0x40)
    idx = ctx.hscratch(0x40)
    _words(ctx, t1, 0x80)
    _words(ctx, t2, 0x40)
    for off in (0x00, 0x02, 0x34, 0x36, 0x38, 0x3A, 0x3C, 0x3E):
        ctx.w16(idx + off, rng.randrange(16))
    player = ctx.hscratch(0x80)
    _words(ctx, player, 0x80)
    ctx.w32(player + 0x58, rng.choice([0, 4, 0x100000, 0x100004, rng.getrandbits(32)]))
    att_obj = ctx.hscratch(0x60)
    sub = ctx.hscratch(0x30)
    _words(ctx, att_obj, 0x60)
    ctx.w32(att_obj + 0x34, sub)
    ctx.w16(sub + 0x20, rng.choice([0, 6, 7, 600, -600 & 0xFFFF, rng.getrandbits(16)]))
    att = ctx.hscratch(0x40)
    ctx.w32(att + 0x38, att_obj)
    ctx.w32(player + 0x4C, att)
    scene = ctx.hscratch(0x40)
    ctx.w32(scene + 0x38, player)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.args[0] = o

    def tables(m):                                          # GetPlayerModelTables(object, &xy, &z, &indices)
        have = m.rng.choice([0, 1, 1, 1])
        for reg, val in ((5, t1), (6, t2), (7, idx if have else 0)):
            _poke(m, m.reg(reg), val.to_bytes(4, 'little'))
        return 0
    ctx.rets['GetPlayerModelTables'] = tables


def carousel(ctx):
    rng = ctx.rng
    pane = ctx.hscratch(0x40)
    _words(ctx, pane, 0x40)
    items = ctx.hscratch(28 * 8)
    _words(ctx, items, 28 * 8)
    for i in range(8):
        ctx.w16(items + 28 * i, rng.choice([0, 1, 1, 3, 0x1001, 0x1003, 0x1000, rng.getrandbits(16)]))
        ctx.w16(items + 28 * i + 4, rng.randrange(8))
    count = rng.choice([0, 1, 2, 5, 8])
    ctx.w32(pane + 4, items)
    ctx.w16(pane + 8, count)
    ctx.w16(pane + 0xA, (rng.randrange(max(count, 1)) << 8) | rng.getrandbits(8))
    ctx.w16(pane + 0x20, rng.choice([0, 1, 3, 5, 8, -2 & 0xFFFF]))
    ctx.w16(pane + 0x22, rng.choice([0, 1, 100, 255, 256, 0xFFFF]))
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, 0x800, 0x1000, -0x800 & 0xFFFF]))
    for i in range(3):
        ctx.w16(ctx.sym['SpinAngle0'] + 2 * i, rng.getrandbits(16))
    for i in range(0x1000):
        ctx.w16(ctx.sym['SineTable'] + 2 * i, rng.choice([0, 0x1000, 0xF000, rng.getrandbits(16) & 0xFFF, rng.getrandbits(16)]))
    ctx.args[0] = pane


# ---- projectiles --------------------------------------------------------------------------------------------------------

def spawn_projectile(ctx):
    rng = ctx.rng
    base = ctx.sym['ProjectileKinds']
    for i in range(37):
        r = base + 40 * i
        _words(ctx, r, 40)
        ctx.w16(r + 0xC, rng.choice([0, 1, 8, 0x10, 0x18, 0x11, 0x19, 0x100, 0x9, rng.getrandbits(16)]))
        for off in (0x10, 0x14, 0x16, 0x18):
            ctx.w16(r + off, rng.choice([0, 1, -1 & 0xFFFF, 100, -100 & 0xFFFF, 999, 1000, 0x7FFF, -999 & 0xFFFF, rng.getrandbits(16)]))
        ctx.w16(r + 0x22, rng.choice([0, 0, 0x30, 0x8003]))
    owner = ctx.hscratch(0x100)
    _words(ctx, owner, 0x100)
    for i in range(3):
        ctx.w32(owner + 4 * i, rng.randrange(-0x8000, 0x8000))
    tgt = ctx.hscratch(0x100)
    _words(ctx, tgt, 0x100)
    ctx.w16(tgt + 0x8C, rng.choice([-1 & 0xFFFF, 0, 1, 5]))
    targ_obj = ctx.hscratch(0x60)
    _words(ctx, targ_obj, 0x60)
    targ = ctx.hscratch(0x40)
    ctx.w32(targ + 0x38, targ_obj)
    ctx.w32(tgt + 0x60, rng.choice([0, targ, targ]))
    ctx.w16(ctx.sym['LastHeldButtons'], rng.choice([0, 1, 4, 8, 9, 12, rng.getrandbits(16)]))
    slot = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x60)
    _words(ctx, obj, 0x60)
    ctx.w32(slot + 0x38, obj)
    pl = ctx.hscratch(0x80)
    _words(ctx, pl, 0x80)
    ctx.w32(pl + 0x58, rng.choice([0, 4, 5]))
    scene = ctx.hscratch(0x40)
    ctx.w32(scene + 0x38, pl)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    cam = ctx.hscratch(0x90)
    _words(ctx, cam, 0x90)
    ctx.w16(cam + 0x86, rng.choice([0x4B, 0, 0x100]))
    pos = ctx.hscratch(16)
    for i in range(3):
        ctx.w32(pos + 4 * i, rng.randrange(-0x8000, 0x8000))
    ctx.args[0] = owner
    ctx.args[1] = rng.choice([0, tgt, tgt])
    ctx.args[2] = pos
    ctx.args[3] = rng.choice([0, 1, 0x10, 0x17, 0x18, 0x19, 0x20, 0x25, rng.randrange(38)])
    ctx.rets['AllocFileSlot'] = lambda m: m.rng.choice([0, slot, slot, slot])
    ctx.rets['GetCameraBlock'] = lambda m: cam
    ctx.rets['InitSlotObject'] = lambda m: 0



# ---- bouncing thrown objects --------------------------------------------------------------------------------------------

def bouncing(ctx):
    rng = ctx.rng
    f = ctx.hscratch(0x60)
    _words(ctx, f, 0x60)
    ctx.w16(f + 0x32, rng.choice([3, 0x1B, 0x1D, 0x1F, 5]))
    ctx.w16(f + 0x36, rng.choice([0x1000, 0x1200, 0x1204, rng.getrandbits(16)]))
    obj = ctx.hscratch(0xC0)
    _words(ctx, obj, 0xC0)
    proj = ctx.hscratch(0x30)
    _words(ctx, proj, 0x30)
    ctx.w16(proj + 0x10, rng.choice([0, 0x30, 0x73, 0x75, rng.getrandbits(16)]))
    ctx.w32(obj + 0x44, proj)
    ctx.w16(obj + 0x3E, rng.choice([-1 & 0xFFFF, 0, 1, 2, 0x14, 0x50]))
    ctx.w32(f + 0x38, obj)
    ctx.args[0] = f
    ctx.rets['StepBouncingObject'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x10001])
    ctx.rets['AllocActorParticle'] = lambda m: 0


def spawn_pickups(ctx):
    """SpawnPiecePickups: a random pickup count of thousands only runs both versions into the instruction limit."""
    piece, level, header = ctx.hscratch(0x240), ctx.hscratch(0x10), ctx.hscratch(0x60)
    ctx.w32(piece + 0x228, level)
    ctx.w32(level + 4, header)
    ctx.w16(header + 0x5A, ctx.rng.choice([0, 1, 2, 5, 40, -1, -0x8000]))
    ctx.args[0] = piece


def activity_add(ctx):
    """ScriptEnemyActivityAdd: aligned records; the original reads the record slot before it knows that it needs it."""
    rng = ctx.rng
    cmd, f, sc = ctx.hscratch(8), ctx.hscratch(0x40), ctx.hscratch(0x20)
    world, enemies, slot = ctx.hscratch(0x240), ctx.hscratch(36 * 8), ctx.hscratch(0x40)
    for i in range(8):
        ctx.w32(enemies + 36 * i, rng.choice([0, slot]))
        ctx.w8(enemies + 36 * i + 9, rng.choice([0, 1, 0x7E, 0x7F, 0x80, 0x81, 0xFF]))
    ctx.w8(cmd + 1, rng.randrange(8))
    ctx.w8(cmd + 2, rng.choice([0, 1, 2, 0x7F, 0x80, 0xFF]))
    ctx.w32(world + 0x238, enemies)
    ctx.w32(sc + 0x10, world)
    ctx.w32(f + 0x38, sc)
    ctx.args[0], ctx.args[1] = cmd, f
    ctx.rets['EnemyRecordExists'] = lambda m: m.rng.choice([0, 1, 1, 1])


SETUPS = {'ovl2:SpawnPiecePickups': spawn_pickups, 'ovl2:ScriptEnemyActivityAdd': activity_add,
          'ovl2:FindByteInBuffer': find_byte, 'ovl2:ComputeDamageFalloff': falloff,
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
          'ovl2:DrawFlareSpiral': flare_spiral,
          'ovl2:EnemyHitState': enemy_hit, 'ovl2:InitEnemyObject': enemy_init,
          'ovl2:MakeNodeGraphSymmetric': node_graph, 'ovl2:InitWorldAfterLoad': world_after_load,
          'ovl2:ResetActorMotion': reset_motion, 'ovl2:CreateHelperObject': helper_object,
          'ovl2:SpawnBossProjectileEffect': boss_projectile,
          'ovl2:FillObjectVertexCache': vertex_cache, 'ovl2:DrawGadgetCarousel': carousel,
          'ovl2:SpawnProjectile': spawn_projectile,
          'ovl2:BouncingThrownObjectState2': bouncing, 'ovl2:BouncingThrownObjectState': bouncing}
