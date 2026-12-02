"""difftest setups for OVERLAY2 functions whose random runs mostly faulted (`difftest.py -m ovl2`).

Random data gives these functions broken pointer chains (slot -> object -> player -> model), so most runs stopped in the
original before the interesting code. Every setup builds the chain the function walks and picks values on both sides of
its branches. Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py (after the older setups).
"""
STACK_TOP = 0x801F0000

# stack vectors: compare the meaningful input, skip uninitialised outputs and matrices that only a stub would fill
STACK_ARGS = {'StepRopeVertex': {1: 6}, 'ovl2:ApplyMatrixSV': {0: 0, 1: 6, 2: 0}}


def _zstack(ctx):
    lo = STACK_TOP - 0x100 - 0x400
    ctx.wbytes(lo, bytes(0x400))


def _blk(ctx, n):
    """n bytes of random data."""
    p = ctx.hscratch(n)
    ctx.wbytes(p, ctx.rng.randbytes(n))
    return p


def _vec(ctx, p):
    """A position near the origin, so that distances and heights land on both sides of the thresholds."""
    for i in range(3):
        ctx.w32(p + 4 * i, ctx.rng.randrange(-0x400, 0x400))


def _slot(ctx, obj=None, flags=None, state=None):
    s = _blk(ctx, 0x40)
    ctx.w32(s + 0x38, _blk(ctx, 0x130) if obj is None else obj)
    if flags is not None:
        ctx.w16(s + 0x36, flags)
    if state is not None:
        ctx.w16(s + 0x32, state)
    return s


def _effect_list(ctx):
    """Distinct values in EffectSlotList[0] and the word after it, so a wrong index shows up in the call arguments."""
    ctx.w32(ctx.sym['EffectSlotList'], ctx.hscratch(0x10))
    ctx.w32(ctx.sym['EffectSlotList'] + 4, ctx.hscratch(0x10))


def _walk(ctx, nodes):
    """RewindListCursor / AdvanceListCursor over `nodes`, with a position per machine."""
    def rewind(m):
        m._pos = 0
        return nodes[0] if nodes else 0

    def advance(m):
        m._pos = getattr(m, '_pos', 0) + 1
        return nodes[m._pos] if m._pos < len(nodes) else 0
    ctx.rets['RewindListCursor'] = rewind
    ctx.rets['AdvanceListCursor'] = advance


def _chain(ctx, base=None):
    """A particle chain of 0..3 records (next at +0x24)."""
    n = ctx.rng.choice([0, 1, 1, 2, 3])
    ps = [_blk(ctx, 0x2C) if base is None else base + 0x2C * i for i in range(n)]
    for i, p in enumerate(ps):
        ctx.w32(p + 0x24, ps[i + 1] if i + 1 < n else 0)
    return ps[0] if ps else 0


def _particles(ctx):
    """AllocParticle hands out one of four records, or nothing."""
    ps = [_blk(ctx, 0x2C) for _ in range(4)]
    for p in ps:
        ctx.w32(p + 0x24, 0)
    ctx.rets['AllocParticle'] = lambda m: m.rng.choice([0] + ps + ps)


def _model(ctx):
    """ModelEntry with vertex tables and an index list of small vertex numbers."""
    m = _blk(ctx, 0x28)
    idx = ctx.hscratch(0x60)
    for i in range(0x30):
        ctx.w16(idx + 2 * i, ctx.rng.randrange(64))
    ctx.w32(m + 0x10, _blk(ctx, 0x100))
    ctx.w32(m + 0x14, _blk(ctx, 0x80))
    ctx.w32(m + 0x18, idx)
    ctx.w16(m + 0x20, ctx.rng.choice([0, 5, 6, -6, 0x7FFF, -0x8000, ctx.rng.getrandbits(16)]))
    return m


def _scene(ctx, player):
    ctx.w32(ctx.sym['CurrentScene'], _slot(ctx, player))


def _player(ctx):
    rng = ctx.rng
    a = _blk(ctx, 0xF8)
    _vec(ctx, a)
    mocap = _blk(ctx, 0x11CC)
    ctx.w32(a + 0x68, mocap)
    return a, mocap


def muzzle_flash(ctx):
    rng = ctx.rng
    _zstack(ctx)
    fx, owner = _blk(ctx, 0x80), _blk(ctx, 0xF8)
    model = _blk(ctx, 0x28)
    ctx.w32(owner + 0x38, model)
    ctx.w32(fx + 0x4C, owner)
    ctx.w32(fx + 0x3C, rng.choice([0, 0, 1]))
    ctx.w32(fx + 0x58, _chain(ctx))
    veh = _blk(ctx, 0x128)
    ctx.w16(veh + 0x116, rng.choice([0, 0x4000, rng.getrandbits(16)]))
    player, _ = _player(ctx)
    ctx.w32(player + 0x58, rng.choice([0, 4, 4, rng.getrandbits(32)]))
    ctx.w32(player + 0x4C, _slot(ctx, veh))
    ctx.w16(player + 0x56, rng.choice([0, 1, -1, 0x7FFF, 0x8000]))
    _scene(ctx, player)
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 0, 1, 2, 3]) | (rng.getrandbits(6) << 2))
    ctx.args[0] = _slot(ctx, fx, state=rng.choice([3, 0x19, 0x1A, 0x1A, 0]))
    _particles(ctx)


def orbiting_sparks(ctx):
    rng = ctx.rng
    fx = _blk(ctx, 0x80)
    ctx.w32(fx + 0x4C, _blk(ctx, 0xF8))
    pool = ctx.sym['ParticlePool']
    ctx.w32(fx + 0x58, rng.choice([0, pool, pool + 0x2C * 0x7F, pool + 0x2C * 0x80, pool - 0x2C, pool + 0x2C * 5]))
    ctx.args[0] = _slot(ctx, fx, state=rng.choice([3, 0x19, 0x19, 0x1A, 0x1A]))
    _particles(ctx)


def player_glow(ctx):
    rng = ctx.rng
    _zstack(ctx)
    player, _ = _player(ctx)
    ctx.w32(player + 0x90, rng.choice([0, 0, 1, rng.getrandbits(32)]))
    _scene(ctx, player)
    fx = _blk(ctx, 0x80)
    ctx.w32(fx + 0x58, rng.choice([0, 1, rng.getrandbits(32)]))
    ctx.args[0] = _slot(ctx, fx, state=rng.choice([3, 0x19, 0x1A, 0x1A, 0]))
    _particles(ctx)


def end_effect(ctx):
    rng = ctx.rng
    owner = _blk(ctx, 0x10)
    nodes = []
    for _ in range(rng.choice([0, 1, 2, 3, 4])):
        fx = _blk(ctx, 0x80)
        ctx.w32(fx + 0x4C, rng.choice([owner, owner, owner + 4]))
        nodes.append(_slot(ctx, fx, flags=rng.choice([0x1100, 0x1300, 0x1142, 0x1305, 0x1200, 0x3100, rng.getrandbits(16)])))
    _walk(ctx, nodes)
    _effect_list(ctx)
    ctx.args[0] = owner


def _alloc_slot(ctx):
    _effect_list(ctx)
    s = _slot(ctx, _blk(ctx, 0x80))
    ctx.rets['AllocFileSlot'] = lambda m: m.rng.choice([0, s, s, s])


def create_muzzle(ctx):
    _alloc_slot(ctx)
    ctx.w32(ctx.sym['GameFlags'], ctx.rng.choice([0, 0, 0x40, ctx.rng.getrandbits(32)]))
    ctx.args[1] = ctx.rng.choice([0, 1, 0xFFFF, 0x10000, ctx.rng.getrandbits(32)])


def create_effect(ctx):
    _alloc_slot(ctx)


def create_emitter(ctx):
    rng = ctx.rng
    _alloc_slot(ctx)
    pos = ctx.hscratch(0x10)
    _vec(ctx, pos)
    ctx.args[0] = pos
    ctx.args[1] = rng.choice([0, 0x16, 0x17, 0x18, 0x3F, 0x40, 0x7E, 0x7F, 0x80, rng.getrandbits(8)]) | rng.choice([0, 0, 0x10000])
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))


def hit_timer(ctx):
    rng = ctx.rng
    obj = _blk(ctx, 0x10)
    for off in (6, 7):
        ctx.w8(obj + off, rng.choice([0, 1, 2, 0xFF]))
    for off in (0x5F, 0x60):
        ctx.w8(ctx.sym['GlobalByteTable'] + off, rng.choice([0, 1, 2, 0xFF]))
    s = _slot(ctx, obj)
    ctx.rets['RewindListCursor'] = lambda m: m.rng.choice([0, s, s, s, s])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 1, 1, 2, 6, 8, 0x101, 0x106])


def difficulty_flag(ctx):
    rng = ctx.rng
    s = _slot(ctx, _blk(ctx, 0x128))
    ctx.rets['RewindListCursor'] = lambda m: m.rng.choice([0, s, s, s, s])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 1, 2, 6, 8, 0x102, 5])
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 1, 2, 3]) | (rng.getrandbits(6) << 2))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))


def nearest_visible(ctx):
    rng = ctx.rng
    me = _blk(ctx, 0xF8)
    _vec(ctx, me)
    nodes = []
    for _ in range(rng.choice([0, 1, 2, 3, 4])):
        other = _blk(ctx, 0xF8)
        _vec(ctx, other)
        nodes.append(_slot(ctx, rng.choice([other, other, other, me])))
    _walk(ctx, nodes)
    dist = [0, 0x15FF, 0x1600, 0x1601, 0x27FF, 0x2800, 0x100]
    ctx.rets['GetApproxDistanceXZ'] = lambda m: m.rng.choice(dist)
    ctx.rets['GetSVectorDistance'] = lambda m: m.rng.choice([0, 0x15FF, 0x1600, 0x100, 0x100, -1])
    ctx.rets['IsFacingWithinLimit'] = lambda m: m.rng.choice([0, 1, 1, 0x10000])
    ctx.args[0] = _slot(ctx, me)
    ctx.args[1] = ctx.hscratch(4)


def drag_rope_body(ctx):
    _zstack(ctx)
    player, mocap = _player(ctx)
    model = _model(ctx)
    ctx.rets['GetModelEntry'] = lambda m: model
    ctx.args[0] = _blk(ctx, 0x20)
    ctx.args[1] = player


def drag_rope_entry0(ctx):
    _zstack(ctx)
    model = _model(ctx)
    ctx.rets['GetModelEntry'] = lambda m: model
    ctx.args[0] = _blk(ctx, 0x20)


def model_tables(ctx):
    rng = ctx.rng
    player, _ = _player(ctx)
    ctx.w32(player + 0x58, rng.choice([0, 4, rng.getrandbits(32)]))
    _scene(ctx, player)
    obj = _blk(ctx, 0x10)
    helper = _slot(ctx, obj)
    ctx.w32(ctx.sym['HelperObject'], rng.choice([0, helper]))
    model = _model(ctx)
    ctx.rets['GetModelEntry'] = lambda m: model
    ctx.args[0] = rng.choice([obj, obj + 4])
    out = ctx.hscratch(0x10)
    ctx.args[1], ctx.args[2], ctx.args[3] = out, out + 4, out + 8


def _camera(ctx):
    cam, tex = _blk(ctx, 0xF8), _blk(ctx, 0x900)
    ctx.w16(cam + 0x10, ctx.rng.choice([0, 1, 0x7FF, 0x800, 0x801, 0xC00, 0xFFF, -1]))
    ctx.w16(cam + 0x12, ctx.rng.choice([0, 0x400, 0x401, 0x402, 0xBFF, 0xC00, 0x1000, ctx.rng.randrange(0x1000), ctx.rng.getrandbits(16)]))
    ctx.rets['GetCameraBlock'] = lambda m: cam
    ctx.rets['GetTextureOffset'] = lambda m: tex
    ctx.rets['GetCameraYawSpeed'] = lambda m: m.rng.randrange(-0x40, 0x40)
    return tex


def scrolling_background(ctx):
    _camera(ctx)


def sky_scenery(ctx):
    rng = ctx.rng
    _camera(ctx)
    unit, mapobj = _blk(ctx, 0x4C), _blk(ctx, 0x240)
    ctx.w32(unit + 0x2C, _blk(ctx, 0x900))          # ctx2[1]
    ctx.w32(mapobj + 0x228, unit)
    player, _ = _player(ctx)
    ctx.w32(player + 0x2C, mapobj)
    _scene(ctx, player)
    ctx.w32(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x10, 0x11, 0x12, 5]))


def landing_push(ctx):
    rng = ctx.rng
    a, _ = _player(ctx)
    b = _blk(ctx, 0xF8)
    tile = _blk(ctx, 0x10)
    lim = rng.choice([0, 1, 0x10, 0x80, 0xFF])
    ctx.w8(tile + 5, lim)
    ctx.w32(b + 0x30, tile)
    ctx.w32(b + 4, rng.choice([(lim << 5) - 0x200 + d for d in (-32, -1, 0, 1, 32)]))
    ctx.w16(b + 0x1A, rng.choice([0, 8, 9, 0x1E, 0x1F, -0x30, 0x7FFF]))
    ctx.args[0], ctx.args[1], ctx.args[2] = a, b, _slot(ctx)


def release_carried(ctx):
    rng = ctx.rng
    a, _ = _player(ctx)
    veh = _blk(ctx, 0x128)
    ctx.w32(veh + 0x34, _blk(ctx, 0x40))
    held = _slot(ctx, veh)
    ctx.w32(a + 0x4C, rng.choice([0, held, held, held, held]))
    ctx.w32(a + 0x64, _blk(ctx, 0x40))
    ctx.w32(a + 0x50, _slot(ctx))
    pos = ctx.hscratch(0x10)
    _vec(ctx, pos)
    ctx.args[0], ctx.args[1], ctx.args[2] = a, _blk(ctx, 0xF8), _slot(ctx)
    ctx.args[3] = rng.choice([0, pos])
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 1, 4, 5]))
    ctx.rets['GetEffectMode'] = lambda m: m.rng.choice([0, 1, 2, 0x10001])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 1, 0x100])


def player_slot(ctx):
    rng = ctx.rng
    a, mocap = _player(ctx)
    ctx.w32(a + 0x50, _slot(ctx))
    d = _blk(ctx, 0x40)
    ctx.w8(d + 0x26, rng.choice([0xFE, 0, 1, 0xFF]))
    ctx.w32(a + 0x64, d)
    ctx.w32(a + 0x30, _blk(ctx, 0x10))
    ctx.w32(a + 0x58, rng.choice([0, 2, 0x10000, 0x10002, 0x100000, rng.getrandbits(32)]))
    y = rng.randrange(-0x400, 0x400)
    ctx.w32(a + 4, y)
    ctx.rets['GetMessageTargetHeight'] = lambda m: y + m.rng.choice([-1, 0, 1, 0x100])
    ctx.w16(mocap + 2, rng.choice([0x1C, 0x1B, 0]))
    model = _model(ctx)
    ctx.rets['GetModelEntry'] = lambda m: model
    ctx.w16(ctx.sym['PlayerHurtTimer'], rng.choice([0, 1, 2, 0x50, 0x51, 0x80]))
    ctx.w16(ctx.sym['GameState'], rng.choice([0xB, 0xC, 0xD, 0xE, 7]))
    ctx.args[0] = _slot(ctx, a, state=rng.choice([0xF, 0x11, 0x11, 0]))


SETUPS = {'ovl2:MuzzleFlashState': muzzle_flash, 'ovl2:OrbitingSparksState': orbiting_sparks,
          'ovl2:PlayerGlowState': player_glow, 'ovl2:PlayerSlotState': player_slot,
          'ovl2:EndMuzzleFlash': end_effect, 'ovl2:EndOrbitingSparks': end_effect,
          'ovl2:CreateMuzzleFlash': create_muzzle, 'ovl2:CreateOrbitingSparks': create_effect,
          'ovl2:CreatePlayerGlow': create_effect, 'ovl2:CreateEffectEmitter': create_emitter,
          'ovl2:DecrementObjectHitTimer': hit_timer, 'ovl2:IncrementObjectHitTimer': hit_timer,
          'ovl2:UpdateObjectDifficultyFlag': difficulty_flag, 'ovl2:FindNearestVisibleObject': nearest_visible,
          'ovl2:DragRopeToBodyModel': drag_rope_body, 'ovl2:DragRopeToModelEntry0': drag_rope_entry0,
          'ovl2:GetPlayerModelTables': model_tables, 'ovl2:DrawScrollingBackground': scrolling_background,
          'ovl2:DrawSkyScenery': sky_scenery, 'ovl2:LandingPush': landing_push,
          'ovl2:ReleaseCarriedObject': release_carried}
