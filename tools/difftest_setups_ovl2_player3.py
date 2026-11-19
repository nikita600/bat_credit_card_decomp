"""difftest setups for src/reimpl/ovl2/ovl2_player.c, part 3 (movement, steering, grab, camera), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
from difftest_setups_ovl2_player2 import _pa, _rnd, _pdef

STACK_ARGS = {'GetDistance3DExact': {2: 0}, 'MovePlayerActor': {3: 0}, 'TestProbeAtPosition': {0: 0}, 'TestHalvedDistance': {2: 0, 3: 0, 4: 0}}


def _stick(ctx):
    rng = ctx.rng
    axis = lambda: rng.choice([0x50, 0x4F, 0xB0, 0xB1, 0x80, 0x80, 0, 0xFF, rng.getrandbits(8), 0x51, 0xAF])
    for name in ('StickYByte', 'StickXByte', 'D_80082B51'):
        ctx.w8(ctx.sym[name], axis())


def _model_obj(ctx):
    """An object block with the halfword flags at 0x116 and the words at 0x124 / 0x20 / 0x24 / 0x38."""
    rng = ctx.rng
    o = ctx.hscratch(0x40)
    m = ctx.hscratch(0x140)
    _rnd(ctx, m, 0x140)
    ctx.w32(o + 0x38, m)
    ctx.w16(m + 0x116, rng.choice([0, 0x800, 0x4000, 0x4800, rng.getrandbits(16)]))
    return o, m


def steer(ctx):
    """TurnWithStick(a, b): a held key, the stick byte outside / inside the dead zone, animations 0x27 / 0x4C / 0x1C / others."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    b, _, _ = _pa(ctx)
    ctx.w16(anim + 2, rng.choice([0x27, 0x27, 0x4C, 0x1C, rng.getrandbits(8)]))
    ctx.w32(a + 0x58, rng.choice([0, 0x40, rng.getrandbits(32)]))
    ctx.w16(a + 0x3C, rng.choice([0, 1, -1, 5, -5, 30, -30, 100, -100, rng.getrandbits(16)]))
    ctx.w16(b + 0x12, rng.getrandbits(16))
    for i in range(0x20):
        pass
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0, 0xFFFF, 0xFFFF]))
    ctx.w16(ctx.sym['WalkButtonMask'], rng.choice([0, 0x10, 0xFFFF]))
    ctx.w8(ctx.sym['StickYByte'], rng.choice([0x50, 0x4F, 0xB0, 0xB1, 0x80, 0, 0xFF, rng.getrandbits(8), 0x30, 0xC0]))
    ctx.w32(ctx.sym['TurnLimit'], rng.choice([60, 100, 5, 400, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['TurnSpeedStep'], rng.choice([0, 1, 3, 10, 50]))
    ctx.args[0], ctx.args[1] = a, b


def stick_values(ctx):
    """SetPlayerH54H56FromStick(a): carried object with the model flag 0x800 or not, the stick byte near its limits, the rate from GetStickAxis."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    o, m = _model_obj(ctx)
    ctx.w32(a + 0x4C, o)
    _stick(ctx)
    ctx.rets['GetStickAxis'] = lambda m, v=rng.choice([0, 1, -1, 5, -5, 40, -40, rng.randrange(-200, 200)]): v & 0xFFFFFFFF
    ctx.args[0] = a


def jump_start(ctx):
    """PlayerJumpStart(a, b): flag 0x800000 (steps forward over a tile) or the jump speed formula."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    b, _, _ = _pa(ctx)
    ctx.w32(a + 0x58, rng.choice([0, 0x800000, 0x800000, rng.getrandbits(32)]))
    ctx.w16(b + 0x12, rng.getrandbits(16))
    ctx.w8(d + 0x20, rng.choice([0, 1, 50, 100, 255]))
    ctx.w32(ctx.sym['JumpPower'], rng.choice([0, 1, 7, 100, 1000, rng.getrandbits(12)]))
    ctx.w32(ctx.sym['LedgeStepLimit'], rng.choice([0, 100, 400, 0x1000]))
    tile = ctx.hscratch(0x10)
    ctx.rets['GetObjectRecordAtPos'] = lambda m, v=rng.choice([0, tile, tile]): v
    ctx.rets['GetObjectTableByteForMessage'] = lambda m, v=rng.choice([0x0A, 0x11, 0x20, 0x6A, 0x2A, 0x40, 0x41, 0x50, 0x70, 0x99, 0xB0, 0xEA, 0xFF, 0]): v
    fl = rng.choice([0, 100, -100, rng.randrange(-300, 300)])
    ctx.rets['GetMessageVerticalOffset'] = lambda m, v=fl, bb=b: (ctx.r32(bb + 4) + v) & 0xFFFFFFFF
    ctx.rets['ResetCameraModes'] = lambda m: 0
    ctx.args[0], ctx.args[1] = a, b


def landing(ctx):
    """PlayerLandingDecision(a, b, c): the floor 0x1FF / 0x200 below, states 0x20 / 0x2000, b88 around 0x5A, f1C zero or not."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    b, _, _ = _pa(ctx)
    ctx.w32(a + 0x58, rng.choice([0, 0x100000, 0x20, 0x2000, 0x200, 0x100A00, rng.getrandbits(32) & 0x3FFFF]))
    ctx.w8(a + 0x88, rng.choice([0, 0x59, 0x5A, 0x5B, 0xFF]))
    ctx.w16(b + 0x1C, rng.choice([0, 0, 1, 5]))
    fl = ctx.r32(b + 4)
    floor = (fl - rng.choice([0, 0x1FF, 0x200, 0x201, 0x10, -5, 0x7FFF, 0x8000])) & 0xFFFFFFFF
    ctx.rets['GetMessageTargetHeight'] = lambda m, v=floor: v
    ctx.rets['GetStickAxis'] = lambda m, v=rng.choice([0, 7, 0x1000]): v
    ctx.w32(ctx.sym['JumpAnimSpeed'], rng.choice([0, 1, 3, 0x40]))
    ctx.rets['GetPlayerFlagWord'] = lambda m: 0
    ctx.rets['GetMessageTargetHeight'] = lambda m, v=floor: v
    ctx.args[0], ctx.args[1], ctx.args[2] = a, b, rng.getrandbits(8)


def physics(ctx):
    """UpdatePlayerPhysics(slot, a): the floor around the actor, the movement result, flags 0x8000 / 0x100000 / 0x200 / 0x800000 / 0x40000, fall speed f8E."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w16(slot + 0x30, rng.choice([0, 1, 2, 3]))
    ctx.w16(slot + 0x32, rng.choice([0, 3, 0x1D, 5]))
    tile = ctx.hscratch(0x10)
    _rnd(ctx, tile, 0x10)
    ctx.w8(tile + 5, rng.choice([0, 0, 1, 3, 0x40]))
    ctx.w32(a + 0x30, rng.choice([tile, tile, 0]))
    ctx.w32(a + 0x2C, ctx.hscratch(0x20))
    y = rng.choice([0, 0x100, 0x2500, 0x2501, 0x2502, 0x1200, 0x1201, 0x3000, rng.getrandbits(15)])
    ctx.w32(a + 4, y)
    ctx.w32(a + 0x58, rng.choice([0, 0x8000, 0x8000, 0x100000, 0x200, 0x800000, 0x40000, 2, 0x1000, rng.getrandbits(32) & 0x9FFFFF]))
    ctx.w16(a + 0x8E, rng.choice([0, 0x7530, -0x10E, -0x10F, -0x12C, -0x12D, -0x14A, -0x159, -0x177, -0x186, -0x187, -0x66, -0x67, -0x65, 0x100, rng.randrange(-0x200, 0x200)]))
    for off in (0x18, 0x1A, 0x1C, 0x20, 0x22, 0x24):
        ctx.w16(a + off, rng.choice([0, 1, -1, 0x4D, -0x4D, 0x4E, -0x4E, 0x80, -0x80, 3, -3, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x10, 0x11, 5]))
    ctx.w16(anim + 2, rng.choice([0x1C, 0x27, 0x31]))
    flo = (y - rng.choice([0, 1, 0x27, 0x28, 0x29, 0x100, -3, -0x100])) & 0xFFFFFFFF
    ctx.rets['GetMessageTargetHeight'] = lambda m, v=flo: v
    ctx.rets['ClampFloorHeight'] = lambda m, v=rng.choice([0, 0x80]): (flo + v) & 0xFFFFFFFF
    ctx.rets['GetObjectTableByteForMessage'] = lambda m, v=rng.choice([6, 6, 0, 0x10, 0x20]): v
    ctx.rets['MovePlayerActor'] = lambda m, v=rng.choice([0, 1, 3, 3, 4]): v
    ctx.rets['IsOnSlopeCellKindB'] = lambda m, v=rng.choice([0, 0, 1]): v
    ctx.rets['IsActorIdListed'] = lambda m, v=rng.choice([0, 0, 1]): v
    ctx.rets['StartActorAnimationAtSpeed'] = lambda m, v=rng.choice([0, 1]): v
    ctx.w16(ctx.sym['CameraModeTimer'], rng.choice([0, 1, 5]))
    ctx.w16(ctx.sym['PlayerActionDelay'], 0)
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0, 0xFFFF]))
    ctx.w16(ctx.sym['D_80082B66'], rng.choice([0, 0xFFFF, 0x10]))
    ctx.w8(ctx.sym['StickXByte'], rng.choice([0x80, 0xB0, 0xB1, 0xFF]))
    d_def = ctx.r32(a + 0x64)
    ctx.w32(d_def + 0x30, rng.choice([0, 0x10, 0xFFFF, rng.getrandbits(32)]))
    ctx.w8(d_def + 0x5C, 0)
    o, m = _model_obj(ctx)
    ctx.w32(a + 0x4C, 0)
    ctx.args[0], ctx.args[1] = slot, a


def particle(ctx):
    """UpdateParticle(p): a fresh particle (flag 4 clear) or a running one, the player's animation tables, the map lookup result."""
    rng = ctx.rng
    p = ctx.hscratch(0x2C)
    _rnd(ctx, p, 0x2C)
    ctx.w16(p + 0x2A, rng.choice([0, 4, 6, 2, rng.getrandbits(16)]))
    for off in (0x1C, 0x20):
        ctx.w16(p + off, rng.choice([0, 1, -1, 7, -7, rng.getrandbits(16)]))
    a, d, anim = _pa(ctx)
    scene = ctx.hscratch(0x40)
    ctx.w32(scene + 0x38, a)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ent = ctx.hscratch(0x20)
    arr6 = ctx.hscratch(0x20)
    ctx.w16(arr6 + 0xC, rng.choice([0, 1, 2, 5, 0x10]))
    ctx.w32(ent + 0x18, arr6)
    ctx.rets['GetModelEntry'] = lambda m, v=ent: v
    tile = ctx.hscratch(0x10)
    ctx.w8(tile + 5, rng.choice([0, 1, 3, 0x40, 0x80]))
    ctx.rets['GetObjectRecordAtPos'] = lambda m, v=rng.choice([0, tile, tile]): v
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)
    for n in ('MoveStepX', 'MoveStepY', 'MoveStepZ'):
        ctx.w32(ctx.sym[n], rng.choice([0, 1, -3, 8, 100]) & 0xFFFFFFFF)
    ctx.w32(a + 0x4, rng.choice([0, 0x1000, 0x8000, rng.getrandbits(14)]))
    ctx.args[0] = p


def slide(ctx):
    """PlayerSlideFrame(slot, a): particle timers ParticleSpawnDelay / ParticleSequenceCounter, the kind flags, the particle list word 0x6C."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(a + 0x58, rng.choice([0, 0x8000, 2, rng.getrandbits(32)]))
    ctx.w16(a + 0x20, rng.choice([0, 1, -1, 9, -9, rng.getrandbits(16)]))
    ctx.w16(a + 0x24, rng.choice([0, 1, -1, 9, -9, rng.getrandbits(16)]))
    for off in (0x18, 0x1A, 0x1C):
        ctx.w16(a + off, rng.choice([0, 1, -1, 30, -30, rng.getrandbits(16)]))
    ctx.w32(a + 0x6C, rng.choice([0, 0, ctx.hscratch(0x20)]))
    ctx.w8(d + 0x26, rng.choice([0, 1, 5]))
    ctx.w32(d + 0x30, rng.choice([0, 1, 0x10, 0x11, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['ParticleSpawnDelay'], rng.choice([0, 1, 2, 5, -1]))
    ctx.w8(ctx.sym['ParticleSequenceCounter'], rng.choice([0, 1, 0xFF, 7]))
    ctx.rets['MovePlayerActor'] = lambda m, v=rng.choice([0, 1]): v
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetTextureOffset'] = lambda m: 0x80100000
    ctx.args[0], ctx.args[1] = slot, a


def grab(ctx):
    """TryGrabObject(a, b, slot, flag): an entry in the list VisibleObjectList, its distance around 0x3C00, state 0x1F, the hit-point tests."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    b, _, _ = _pa(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ent = ctx.hscratch(0x40)
    _rnd(ctx, ent, 0x40)
    obj = ctx.hscratch(0x200)
    _rnd(ctx, obj, 0x200)
    t = ctx.hscratch(0x20)
    ctx.w32(obj + 0x34, t)
    ctx.w32(ent + 0x38, obj)
    ctx.w16(ent + 0x32, rng.choice([0x1F, 0x1D, 5]))
    ctx.w32(a + 0x58, rng.choice([0, 0x100000, rng.getrandbits(32) & 0xFFFFF]))
    ctx.w32(a + 0x50, ctx.hscratch(0x40))
    ctx.w32(ctx.r32(a + 0x50) + 0x38, ctx.hscratch(0x40))
    ctx.rets['RewindListCursor'] = lambda m, v=rng.choice([0, ent, ent, ent]): v
    ctx.rets['ApproxDistanceXZ'] = lambda m, v=rng.choice([0, 0x3BFF, 0x3C00, 0x3C01, 0x7000]): v
    lim_small = rng.random() < 0.5
    ctx.rets['TestHalvedDistance'] = lambda m: 1
    ctx.rets['GetObjectVisibility'] = lambda m, v=rng.choice([0, 1, 2]): v
    ctx.rets['PlaceObjectOnSpawnPoint'] = lambda m: 0
    ctx.w16(ctx.sym['PlayerActionDelay'], rng.choice([0, 0, 1, 3]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = a, b, slot, rng.choice([0, 0, 1, 0x10001])


def drop_check(ctx):
    """TestDropCarriedObject(a, b, c): a carried object at rest around the limits, the probe results."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    b, _, _ = _pa(ctx)
    c = ctx.hscratch(0x40)
    _rnd(ctx, c, 0x40)
    o = ctx.hscratch(0x40)
    m = ctx.hscratch(0x140)
    _rnd(ctx, m, 0x140)
    ctx.w32(o + 0x38, m)
    ctx.w32(a + 0x4C, rng.choice([0, o, o, o]))
    ctx.w16(ctx.sym['PickupDelay'], rng.choice([0, 0, 1, -1]))
    ctx.w32(m + 0x124, rng.choice([0, 1, 0xBFFF, 0xC000, -1, 100]))
    ctx.w16(m + 0x20, rng.choice([0, 9, 10, -9, -10, 5]))
    ctx.w16(m + 0x24, rng.choice([0, 9, 10, -9, -10, 5]))
    ctx.w16(m + 0x38, rng.choice([0, 0x31, 0x32, 0x800, 0x801, 0xFCE, 0xFCF, 0xFFF, 0x1000]))
    res = [rng.choice([0, 1]) for _ in range(4)]

    def probe(mm, r=res):
        n = mm.__dict__.get('_pr', 0)
        mm._pr = n + 1
        return r[n % 4]

    ctx.rets['TestProbeAtPosition'] = probe
    ctx.rets['ReleaseCarriedObject'] = lambda mm: 0
    ctx.rets['SetPlayerH56Minus101'] = lambda mm: 0
    ctx.w32(ctx.sym['CameraObjects'], ctx.hscratch(0x90))
    ctx.args[0], ctx.args[1], ctx.args[2] = a, b, c


def kind_reset(ctx):
    """ResetActorKindRecord(a): the character 0..3, the item list loader is a stub."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.args[0] = a


def main_state(ctx):
    """PlayerMainState(slot): the state numbers 3..0x20 (and others), flags of the body, stubbed helpers."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    own = ctx.hscratch(0x40)
    mdl = ctx.hscratch(0x40)
    _rnd(ctx, mdl, 0x40)
    ctx.w32(own + 0x38, rng.choice([mdl, mdl, mdl, 0]))
    ctx.w32(a + 0x50, rng.choice([own, own, own, 0]))
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(slot + 0x38, a)
    ctx.w16(slot + 0x30, rng.choice([0, 1, 2]))
    state = rng.choice([3, 5, 6, 11, 12, 14, 0x1B, 0x1B, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 4, 0x15, 0x30, 0])
    ctx.w16(slot + 0x32, state)
    ctx.w32(a + 0x58, rng.choice([0, 0x10000, 2, 0x40, 0x80, 0x40000, 0x8000, 0x100000, 0x200, 0x41, rng.getrandbits(32) & 0x9FFFFF]))
    ctx.w16(a + 0x90, rng.choice([0, 1, 2]))
    ctx.w16(a + 0x92, rng.choice([0, 1, 2]))
    ctx.w8(a + 0x8B, rng.choice([0, 1, 0xFF]))
    ctx.w8(a + 0x89, rng.choice([0xFF, 0, 5]))
    ctx.w16(ctx.sym['DeathSequenceState'], rng.choice([0, 1, 2, 0x3C]))
    ctx.w16(ctx.sym['PickupDelay'], rng.choice([0, 1, -1, 5]))
    ctx.w16(ctx.sym['PlayerActionDelay'], rng.choice([0, 1, -1, 5]))
    ctx.w16(ctx.sym['DeathSequenceFlag'], rng.choice([0, 1]))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w16(ctx.sym['PendingCommand'], rng.choice([0, 0x1E, 5, 0x13]))
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0, 0xFFFF]))
    ctx.w32(a + 0x68, anim)
    ctx.w32(anim + 0x11C8, rng.choice([0, 0x20000, 0x30000, -0x30000, rng.getrandbits(32)]))
    ctx.w16(anim + 2, rng.choice([0x27, 0x31, 0x1A, 0x1C, 5]))
    ctx.w32(anim + 0x10E0, rng.getrandbits(32))
    ctx.w32(ctx.sym['CameraObjects'], ctx.hscratch(0x90))
    ctx.w32(ctx.sym['MapUpdateQueue'], ctx.hscratch(0x10))
    ctx.w32(ctx.sym['ScriptSlotList'], ctx.hscratch(0x10))
    ctx.w16(a + 0x28, rng.choice([1, 2]))
    m6 = ctx.hscratch(0x20)
    _rnd(ctx, m6, 0x20)
    ctx.rets['GetModelEntry'] = lambda m, v=m6: v
    ctx.rets['GetScreenFxState'] = lambda m, v=rng.choice([0, 1, 2, 3]): v
    ctx.rets['GetVehicleMode'] = lambda m, v=rng.choice([0, 0x80100000]): v
    ctx.rets['GetPlayerFlagWord'] = lambda m, v=rng.choice([0, 1, 1]): v
    ctx.rets['StepActorAnimation'] = lambda m, v=rng.choice([0, 0, 1]): v
    ctx.rets['ReactToPadCommand'] = lambda m, v=rng.choice([0, 1]): v
    ctx.rets['ConsumeScriptFlag'] = lambda m: 0x12
    ctx.rets['FindSpecialModelObject'] = lambda m, v=rng.choice([0, mdl]): v
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)
    ctx.args[0] = slot
    ctx.rets['@insn_limit'] = 60000


SETUPS = {
    'TurnWithStick': steer,
    'SetPlayerH54H56FromStick': stick_values,
    'PlayerJumpStart': jump_start,
    'PlayerLandingDecision': landing,
    'UpdatePlayerPhysics': physics,
    'UpdateParticle': particle,
    'PlayerSlideFrame': slide,
    'TryGrabObject': grab,
    'TestDropCarriedObject': drop_check,
    'ResetActorKindRecord': kind_reset,
    'PlayerMainState': main_state,
}
