"""difftest setups for src/reimpl/ovl2/ovl2_vehicle.c (the vehicle code of OVERLAY2), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""

from difftest_setups_ovl5_d import _zstack    # noqa: E402
from difftest_setups_ovl2 import cell_lookup as _cell_lookup_setup    # noqa: E402

import struct    # noqa: E402

STACK_ARGS = {'RotateVectorByAngles': {0: 6, 1: 6, 2: 0}, 'SpawnProjectile': {2: 12}, 'VectorNormalSS': {0: 0, 1: 0}, 'SteerFromContact': {3: 12},
              'AddTrailSegment': {1: 16}, 'StepSideProbe': {0: 0, 1: 0, 2: 12, 3: 6, 4: 0, 5: 0}, 'ProbeGroundType': {4: 0}, 'CreateEffectEmitter': {0: 12}, 'PickVehicleSpawnPoint': {0: 0, 1: 0}, 'FindNearestMapEdge': {0: 1}, 'FindNearestVisibleObject': {1: 0}, 'FillVehicleRotationVectors': {2: 0, 3: 0}, 'TryVehicleDirections': {2: 6, 3: 6, 4: 0}, 'RespondToSurfaceContact': {2: 6, 3: 6},
              'TestHitPointsAgainstMap': {3: 0}, 'NormalizeVectorExact': {0: 0}, 'NotifyPlayerOfSlotTarget': {0: [(0, 2), (8, 4)]}, 'SteerFromContact': {3: 12}, 'CopyBytes': {1: 0x40}, 'BuildVehiclePoints': {1: 0}}


def _veh(ctx, state=None):
    """A vehicle block of 0x130 random bytes; f30 points at an 8 byte block record, f34 at a dimension block."""
    rng = ctx.rng
    v = ctx.hscratch(0x130)
    for off in range(0, 0x130, 4):
        ctx.w32(v + off, rng.getrandbits(32))
    blk = ctx.hscratch(8)
    for off in range(0, 8, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    sub = ctx.hscratch(0x28)
    for off in range(0, 0x28, 4):
        ctx.w32(sub + off, rng.getrandbits(32))
    ctx.w32(v + 0x30, blk)
    ctx.w32(v + 0x34, sub)
    if state is not None:
        ctx.w8(v + 0x104, state)
    return v


def _vec(ctx, x, y, z):
    p = ctx.hscratch(16)
    ctx.w32(p, x)
    ctx.w32(p + 4, y)
    ctx.w32(p + 8, z)
    ctx.w32(p + 12, ctx.rng.getrandbits(32))
    return p


def _coord(rng):
    """A world coordinate: block index (0..63, also around the 0x14..0x2C lane limits, sometimes negative) and offset."""
    blk = rng.choice([0, 0x13, 0x14, 0x15, 0x1F, 0x20, 0x2C, 0x2D, 0x3F, rng.randrange(0, 64), rng.randrange(-4, 70)])
    return ((blk << 9) | rng.choice([0, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF


def set_dim(ctx):
    """SetVehicleScaledValue(veh, value)"""
    ctx.args[0] = _veh(ctx)
    ctx.args[1] = ctx.rng.choice([0, 1, -1, 17, -17, 100, -100, 1000, -1000, ctx.rng.randrange(-5000, 5000)]) & 0xFFFFFFFF


def hit_point(ctx):
    """TestHalvedDistance(p, q, &o1, &o2, &limit): offsets that need no / several halvings, a limit at the squared distance +- 1."""
    rng = ctx.rng
    scale = rng.choice([100, 1000, 0x7000, 0x10000, 0x40000, 0x400000])
    px, pz = rng.randrange(-scale, scale), rng.randrange(-scale, scale)
    dx, dz = rng.randrange(-scale, scale), rng.randrange(-scale, scale)
    if rng.random() < 0.3:
        # |dx| + |dz| right at the 16 bit limit
        tot = rng.choice([0xFFFF, 0x10000, 0xFFFE, 0x10001])
        dx = rng.randrange(-tot, tot + 1)
        dz = (tot - abs(dx)) * rng.choice([1, -1])
    p = _vec(ctx, px & 0xFFFFFFFF, rng.getrandbits(32), pz & 0xFFFFFFFF)
    q = _vec(ctx, (px + dx) & 0xFFFFFFFF, rng.getrandbits(32), (pz + dz) & 0xFFFFFFFF)
    while abs(dx) + abs(dz) > 0xFFFF:
        dx = int(dx / 2)
        dz = int(dz / 2)
    sq = dx * dx + dz * dz
    lim = rng.choice([sq - 1, sq, sq + 1, sq + 1, 0, 0x7FFFFFFF, -5, rng.getrandbits(32) - 0x80000000])
    lim = max(min(lim, 0x7FFFFFFF), -0x80000000)
    out = ctx.hscratch(16)
    ctx.w32(out, rng.getrandbits(32))
    ctx.w32(out + 4, rng.getrandbits(32))
    ctx.w32(out + 8, lim & 0xFFFFFFFF)
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3], ctx.args[4] = p, q, out, out + 4, out + 8


def lane_change(ctx):
    """CheckLaneChangeAtEdge(veh, pos): lane difference of +-4 often, positions on both sides of the middle, speed around 0x99999."""
    rng = ctx.rng
    v = _veh(ctx)
    kind = rng.choice([0, 1, 2, 3, 4, 5, 6, 7])
    ctx.w8(v + 0x109, kind)
    lane = rng.getrandbits(8)
    ctx.w8(v + 0x10A, lane)
    ctx.w8(ctx.sym['ActorYawDirection'], (lane + rng.choice([4, -4, 4, -4, 0, 3, 5, -3, -5, rng.getrandbits(8)])) & 0xFF)
    ctx.w32(v, _coord(rng))
    ctx.w32(v + 8, _coord(rng))
    ctx.w16(v + 0xF4, rng.choice([0, 1, 100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(v + 0x124, rng.choice([0x99999, 0x9999A, 0x99998, 0, -1, 0x7FFFFFFF, rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.args[0] = v
    ctx.args[1] = _vec(ctx, _coord(rng), rng.getrandbits(32), _coord(rng))


def spawn_by_block(ctx):
    """PickRandomLaneChoice(obj, veh): block record byte 3 from the known types (and others), a random number from GetRandomNumber."""
    rng = ctx.rng
    v = _veh(ctx)
    blk = ctx.r32(v + 0x30)
    ctx.w8(blk + 3, rng.choice([0x13, 0x33, 0x53, 0x73, 0x93, 0xB3, 0x13, 0x33, 0x53, 0x73, 0x00, 0xFF, rng.getrandbits(8)]))
    r = rng.choice([0, 9, 10, 14, 15, 19, 20, 29, 30, 255, 256 + 7, rng.getrandbits(32)])
    ctx.rets['GetRandomNumber'] = lambda m, r=r: r
    ctx.args[0] = ctx.hscratch(0x40)
    ctx.args[1] = v


def cell_flag(ctx):
    """TestCellDirectionBit(cell, dir): the map table at 0x80010000 holds a flag halfword in the upper half of each word."""
    rng = ctx.rng
    for i in range(0x40):
        ctx.w32(0x80010000 + 4 * i, rng.getrandbits(32))
    ctx.args[0] = rng.choice([0, 1, 2, 0x3F, rng.randrange(0, 0x40), 0x10000 + rng.randrange(0, 0x40)])
    ctx.args[1] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 0x100, 0x102, rng.getrandbits(32)])


def look_ahead(ctx):
    """CheckFrontPointState(veh): state, speed PlayerDistance and turn PlayerAngleDifference around their limits; the scene actor holds a position."""
    rng = ctx.rng
    v = _veh(ctx, rng.choice([0, 4, 7, 4, 1, 2, 3, 5, 6, 8, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0, 0x27FF, 0x2800, 0x2801, -1, 0x7FFFFFFF, rng.getrandbits(32), 0x1000]) & 0xFFFFFFFF)
    ctx.w16(ctx.sym['PlayerAngleDifference'], rng.choice([0, 0x2FF, 0x300, 0x301, -0x2FF, -0x300, -0x301, 0x7FFF, -0x8000, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['SavedStartYaw'], rng.getrandbits(16))
    scene = ctx.hscratch(0x40)
    act = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(act + off, rng.getrandbits(32))
    ctx.w16(act + 0x1C, rng.choice([0, 1, 100, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(scene + 0x38, act)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.rets['GetDirectionAngleXZ'] = lambda m: m.rng.choice([0, 0x100, 0x7FFF, 0xFFFF8000, m.rng.getrandbits(15)])
    ctx.args[0] = v


def ground_probe(ctx):
    """ProbeGroundType(a, pos, b, h, &type): the block type byte from the boundary values of the range tests, the ground
    height around h + 0x200."""
    rng = ctx.rng
    pos = _vec(ctx, rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32))
    blk = ctx.hscratch(8)
    types = [0, 3, 4, 5, 6, 0x43, 0x44, 0x45, 0x46, 0x47, 0x83, 0x84, 0x85, 0x86, 0x87, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xFF]
    ctx.w8(blk + 3, rng.choice(types + [rng.getrandbits(8)]))
    h = rng.choice([0, 100, -100, 0x1000, 0x7FFFFE00, -0x200, -0x201, rng.getrandbits(32)]) & 0xFFFFFFFF
    sh = h if h < 0x80000000 else h - 0x100000000
    y = rng.choice([sh + 0x200, sh + 0x201, sh + 0x1FF, sh, sh - 1, rng.getrandbits(32), 0, 0xFFFFFFFF]) & 0xFFFFFFFF
    ctx.rets['GetObjectRecordAtPos'] = lambda m, b=rng.choice([blk, blk, blk, 0]): b
    ctx.rets['GetMessageVerticalOffset'] = lambda m, y=y: y
    out = ctx.hscratch(4)
    ctx.w32(out, rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3], ctx.args[4] = rng.getrandbits(32), pos, rng.getrandbits(32), h, out


def side_point(ctx):
    """GetVehicleSidePoint(mode, out, veh, base, yaw): modes 0..8 (the original reads stack garbage above), flag 0x80, EffectModeBits / C3."""
    rng = ctx.rng
    v = _veh(ctx)
    sub = ctx.r32(v + 0x34)
    ctx.w16(sub + 0x1C, rng.choice([0, 1, 2, 5, 100, 1001, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(sub + 0x20, rng.choice([0, 1, 6, 7, 100, 1001, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 1, 2, 3, 4, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([2, 2, 0, 1, 3, rng.getrandbits(8)]))
    out = ctx.hscratch(12)
    base = _vec(ctx, rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32))
    ctx.args[0] = rng.choice([rng.randrange(0, 9), rng.randrange(0, 9)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)
    ctx.args[1], ctx.args[2], ctx.args[3] = out, v, base
    ctx.args[4] = rng.getrandbits(32)


def block_attr(ctx):
    """GetBlockTypeByte(veh): GetObjectRecordAtPos finds a block or not; GetObjectTableByteForMessage returns a word with random upper bytes."""
    rng = ctx.rng
    v = _veh(ctx)
    ctx.rets['GetObjectRecordAtPos'] = lambda m, b=rng.choice([ctx.r32(v + 0x30), 0]): b
    ctx.rets['GetObjectTableByteForMessage'] = lambda m, r=rng.getrandbits(32): r
    ctx.args[0] = v


def edge_bit(ctx):
    """FindNearestMapEdge(out, mode, pos): positions all over the map (also negative), mode 0 / 1 / other."""
    rng = ctx.rng
    out = ctx.hscratch(4)
    ctx.w32(out, rng.getrandbits(32))
    ctx.args[0] = out
    ctx.args[1] = rng.choice([0, 1, 2, 0x101, 0x100, rng.getrandbits(32)])
    ctx.args[2] = _vec(ctx, _coord(rng) if rng.random() < 0.5 else rng.getrandbits(32), 0,
                       _coord(rng) if rng.random() < 0.5 else rng.getrandbits(32))


def pick_entry(ctx):
    """PickRandomVehicleTarget(obj, veh): f4C zero or not, speed PlayerDistance around 0x2000, a random table entry index."""
    rng = ctx.rng
    v = _veh(ctx)
    o = ctx.hscratch(0x60)
    ctx.w32(o + 0x4C, rng.choice([0, 0, 1, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0x2000, 0x2001, 0x1FFF, 0, -1, rng.getrandbits(32)]) & 0xFFFFFFFF)
    r = rng.getrandbits(32)
    ctx.rets['GetStartVariant'] = lambda m, r=r & 0xFF: r
    for i in range(256):
        ctx.w16(ctx.sym['VehicleTargetTable'] + 32 * i, rng.getrandbits(16))
    ctx.args[0], ctx.args[1] = o, v


def wheel_step(ctx):
    """StepVehicleAnimation(veh): speed f124 around zero and around 2 * fE6, bDC around its 0..5 range."""
    rng = ctx.rng
    v = _veh(ctx)
    e6 = rng.choice([0, 1, 2, 3, 100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(v + 0xE6, e6)
    half = ((e6 - 0x10000 if e6 >= 0x8000 else e6) >> 1) << 12
    ctx.w32(v + 0x124, rng.choice([0, 1, -1, 0xFFF, 0x1000, -0x1000, -0xFFF, half, half + 0xFFF, half + 0x1000, half - 0x1000,
                                   rng.getrandbits(32), rng.randrange(-0x40000, 0x40000)]) & 0xFFFFFFFF)
    ctx.w8(v + 0xDC, rng.choice([0, 1, 4, 5, 6, 0x7F, 0x80, 0xFF, 0xFE, rng.getrandbits(8)]))
    ctx.args[0] = v


def steer_back(ctx):
    """ReturnSteering(obj, veh): speed, fF4, the steering around the derived limit, driver input f54 of both signs."""
    rng = ctx.rng
    v = _veh(ctx)
    o = ctx.hscratch(0x60)
    ctx.w16(o + 0x54, rng.choice([0, 0, 1, -1, 100, -100, 0x7FFF, -0x8000, rng.getrandbits(16)]))
    f4 = rng.choice([0, 1, 8, 16, 100, 300, 0x7FFF, 0x8000, rng.getrandbits(16)])
    ctx.w16(v + 0xF4, f4)
    sp = rng.choice([0, 1, 5, 0x20, 0x70, 0x70, 0x6F, 0x71, 0x7F, 0x80, 0x81, 0x90, -5, rng.randrange(-0x100, 0x100)])
    ctx.w32(v + 0x124, ((sp << 12) + rng.choice([0, 0, 1, 0xFFF, -1, rng.getrandbits(12)])) & 0xFFFFFFFF)
    ctx.w32(v + 0x114, rng.choice([0x08010000, 0x08010000, 0x08000000, 0x00010000, 0, rng.getrandbits(32)]))
    sf4 = f4 - 0x10000 if f4 >= 0x8000 else f4
    div = max(0x80 - sp, 0x10)
    lim = int(sf4 * 16 / div)
    if ctx.r32(v + 0x114) & 0x08010000 == 0x08010000:
        lim *= 2
    lim16 = ((lim + 0x8000) & 0xFFFF) - 0x8000
    ctx.w16(v + 0x11A, rng.choice([0, 1, -1, lim16, -lim16, lim16 + 1, -lim16 - 1, lim16 - 1, 2 * lim16, f4, -f4, f4 // 2,
                                   rng.randrange(-300, 300), rng.getrandbits(16)]))
    ctx.rets['MoveValueTowards'] = lambda m: m.rng.choice([0, 1, -1, 100, -100, 0x7FFF, 0xFFFF8000, m.rng.getrandbits(15)])
    ctx.args[0], ctx.args[1] = o, v


def put_down(ctx):
    """PlaceVehicleOnGround(veh): block record present or not."""
    rng = ctx.rng
    v = _veh(ctx)
    if rng.random() < 0.3:
        ctx.w32(v + 0x30, 0)
    ctx.rets['GetMessageVerticalOffset'] = lambda m, r=rng.getrandbits(32): r
    ctx.args[0] = v


def state_switch(ctx):
    """SwitchVehicleStateIfIdle(veh): state around 0, 1, 8 and the speed around 0x3200."""
    rng = ctx.rng
    v = _veh(ctx, rng.choice([0, 1, 2, 8, 8, 8, 9, 4, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0x3200, 0x3201, 0x31FF, 0, -1, 0x7FFFFFFF, rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.args[0] = v


def fall(ctx):
    """VehicleFall(veh): vertical speed around -0x7F / -0x80."""
    rng = ctx.rng
    v = _veh(ctx)
    ctx.w16(v + 0x22, rng.choice([0, -0x7E, -0x7F, -0x80, -0x81, -0x82, -0x9C, -0x100, 0x7FFF, -0x8000, 5, rng.getrandbits(16)]))
    ctx.args[0] = v


def mode_get(ctx):
    """GetVehicleMode(): reads CurrentVehicleMode."""
    ctx.w32(ctx.sym['CurrentVehicleMode'], ctx.rng.getrandbits(32))


def mode_set(ctx):
    """SetVehicleMode(value): writes CurrentVehicleMode."""
    ctx.w32(ctx.sym['CurrentVehicleMode'], ctx.rng.getrandbits(32))
    ctx.args[0] = ctx.rng.getrandbits(32)



def _near_middle(rng):
    blk = rng.choice([0x16, 0x17, 0x18, 0x19, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0, 0x3F, rng.randrange(0, 64), rng.randrange(-4, 70)])
    return ((blk << 9) | rng.choice([0, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF


def pick_code(ctx):
    """FindOpenDirectionCode(cell, row): the four codes of a row; TestCellDirectionBit (stub) accepts none / one of them."""
    rng = ctx.rng
    for i in range(0x20):
        ctx.w32(ctx.sym['CellDirectionCodes'] + 4 * i, rng.getrandbits(32))
    ctx.rets['TestCellDirectionBit'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 0x10001, 0xFFFF0000, 0x7FFF])
    ctx.args[0] = rng.choice([0, 5, 0x7F, 0x10000 + 5, rng.getrandbits(32)])
    ctx.args[1] = rng.choice([0, 1, 7, 0x100 + 3, rng.randrange(0, 0x20), rng.getrandbits(32) & 0x1F])


def steer_feedback(ctx):
    """ApplySteeringFeedback(obj, veh, side): the driver input f56 of both signs and -0x65, side around 0, speed zero or not."""
    rng = ctx.rng
    v = _veh(ctx)
    o = ctx.hscratch(0x60)
    ctx.w16(o + 0x56, rng.choice([0, 1, -1, 100, -100, -0x65, -0x65, -0x64, -0x66, 0x7FFF, -0x8000, rng.getrandbits(16)]))
    ctx.w16(v + 0xEE, rng.choice([0, 1, -1, 100, 400, -400, 0x7FFF, -0x8000, rng.getrandbits(16)]))
    ctx.w32(v + 0x124, rng.choice([0, 0, 1, rng.getrandbits(32)]))
    ctx.w16(v + 0x116, rng.choice([0, 0x800, 0x7FF, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['SteeringInputMask'], rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = o, v
    ctx.args[2] = rng.choice([0, 1, -1, 5, -5, rng.getrandbits(32)]) & 0xFFFFFFFF


def model_points(ctx):
    """BuildVehiclePoints(veh, out, count): model 0 with three tables of small halfwords; count 2 / 4 (also others, with garbage in the
    upper half)."""
    rng = ctx.rng
    v = _veh(ctx)
    t4 = ctx.hscratch(0x80)
    s1 = ctx.hscratch(0x80)
    lst = ctx.hscratch(0x40)
    for off in range(0, 0x80, 4):
        ctx.w32(t4 + off, rng.getrandbits(32))
        ctx.w32(s1 + off, rng.getrandbits(32))
    for off in range(0, 0x40, 2):
        ctx.w16(lst + off, rng.randrange(0, 16))
    e = ctx.hscratch(0x40)
    ctx.w32(e + 0x10, t4)
    ctx.w32(e + 0x14, s1)
    ctx.w32(e + 0x18, lst)
    ctx.rets['GetModelEntry'] = lambda m, e=e: e
    ctx.w16(v + 0x12, rng.getrandbits(16))
    sub = ctx.r32(v + 0x34)
    ctx.w16(sub + 0x20, rng.choice([0, 6, -6, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    out = ctx.hscratch(0x50)
    for off in range(0, 0x50, 4):
        ctx.w32(out + off, rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = v, out
    ctx.args[2] = rng.choice([2, 2, 4, 4, 4, 3, 1, 0, 5]) | (rng.getrandbits(16) << 16 if rng.random() < 0.4 else 0)


def move_vec(ctx):
    """FillVehicleRotationVectors(veh, unused, rot, vec): speed of both signs, angles anywhere."""
    rng = ctx.rng
    v = _veh(ctx)
    ctx.w32(v + 0x124, rng.choice([0, 0x1000, -0x1000, rng.getrandbits(32), rng.randrange(-0x80000, 0x80000)]) & 0xFFFFFFFF)
    ctx.args[0] = v
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = ctx.hscratch(8)
    ctx.args[3] = ctx.hscratch(8)
    for a in (ctx.args[2], ctx.args[3]):
        ctx.w32(a, rng.getrandbits(32))
        ctx.w32(a + 4, rng.getrandbits(32))


def middle_area(ctx):
    """ClassifyMapMiddleArea(pos): block indexes at the 0x17 / 0x18 / 0x2E / 0x30 borders."""
    rng = ctx.rng
    ctx.args[0] = _vec(ctx, _near_middle(rng), rng.getrandbits(32), _near_middle(rng))


def place_beside(ctx):
    """PlaceActorRelativeTo(out, src): two actor-like blocks; RotateVectorByAngles (native stub) writes the vector."""
    rng = ctx.rng
    out = ctx.hscratch(0x40)
    src = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(out + off, rng.getrandbits(32))
        ctx.w32(src + off, rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = out, src


def game_mode(ctx):
    """IsObjectVisibleInMode2(obj): AreaVariant is 2 or not; GetObjectVisibility (stub) returns values with and without the low byte 1."""
    rng = ctx.rng
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([2, 2, 2, 0, 1, 3, rng.getrandbits(8)]))
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 1, 1, 0x101, 0x100, 0x201, 2, 0xFFFFFF01, 0xFF])
    ctx.args[0] = ctx.hscratch(0x100)


def obj_visible(ctx):
    """GetObjectVisibility(obj): byte 0xDD from the table limits and beyond."""
    rng = ctx.rng
    o = ctx.hscratch(0x100)
    for off in range(0, 0x100, 4):
        ctx.w32(o + off, rng.getrandbits(32))
    ctx.w8(o + 0xDD, rng.choice([0, 5, 6, 13, 14, 15, 16, 17, 18, 19, 20, 21, 255, rng.randrange(0, 30)]))
    ctx.args[0] = o


def make_slot(ctx):
    """CreateVehicleSpawner(rec): AllocFileSlot (stub) gives a slot whose request block lies at 0x38, or nothing."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    req = ctx.hscratch(0x20)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    for off in range(0, 0x20, 4):
        ctx.w32(req + off, rng.getrandbits(32))
    ctx.w32(slot + 0x38, req)
    ctx.rets['AllocFileSlot'] = lambda m, s=rng.choice([slot, slot, slot, 0]): s
    rec = ctx.hscratch(8)
    ctx.w32(rec, rng.getrandbits(32))
    ctx.w32(rec + 4, rng.getrandbits(32))
    ctx.args[0] = rec


def slot_byte(ctx):
    """GetSpawnerByte(idx): RewindListCursor (stub) finds a slot whose request block has the bytes 6 / 7, or nothing."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    req = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(req + off, rng.getrandbits(32))
    ctx.w32(slot + 0x38, req)
    ctx.rets['RewindListCursor'] = lambda m, s=rng.choice([slot, slot, 0]): s
    ctx.args[0] = rng.choice([0, 1, 0, 1, 2, 3, 255, rng.getrandbits(8)])


def load_vehicle(ctx):
    """VehicleHandler(): sub file size around 0x280, allocation and setup results."""
    rng = ctx.rng
    buf = ctx.hscratch(0x300)
    for off in range(0, 0x300, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.rets['GetSubFileSize'] = lambda m, v=rng.choice([0, 0x27F, 0x280, 0x281, 0x1000, 1]): v
    ctx.rets['AllocMemory'] = lambda m, v=rng.choice([buf, buf, buf, 0]): v
    ctx.rets['LoadSubFile'] = lambda m, v=rng.choice([0, 0, 0, 1, 5]): v


def _scene(ctx):
    """CurrentScene -> a scene block whose word at 0x38 points at an actor block; returns the actor."""
    rng = ctx.rng
    scene = ctx.hscratch(0x40)
    act = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(act + off, rng.getrandbits(32))
    ctx.w32(scene + 0x38, act)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    return act


def _turn_lane(ctx, rng):
    """PlayerAngleDifference around -0x800 +- 0x200, the lanes ObjectYawDirection / 2 equal or not, a random table VehicleTargetTable entry."""
    ctx.w16(ctx.sym['PlayerAngleDifference'], rng.choice([-0x800, -0x800 + 0x1FF, -0x800 - 0x1FF, -0x800 + 0x200, -0x800 - 0x200, -0x800 + 0x201,
                                               -0x800 - 0x201, 0, rng.getrandbits(16), -0x800 + rng.randrange(-0x300, 0x300)]))
    lane = rng.getrandbits(8)
    ctx.w8(ctx.sym['ObjectYawDirection'], lane)
    ctx.w8(ctx.sym['ActorYawDirection'], rng.choice([lane, lane, lane, lane ^ 1, rng.getrandbits(8)]))
    ctx.rets['GetStartVariant'] = lambda m, r=rng.getrandbits(8): r
    for i in range(256):
        ctx.w16(ctx.sym['VehicleTargetTable'] + 32 * i, rng.getrandbits(16))


def state_a(ctx):
    """VehicleIdleState(veh): counter f3E against f120 around 600 * (f3E + 1) and 0x960."""
    rng = ctx.rng
    v = _veh(ctx)
    _scene(ctx)
    f3e = rng.choice([0, 1, 2, 5, -1, 0x7FFF, -0x8000, rng.getrandbits(16)])
    ctx.w16(v + 0x3E, f3e)
    sf = f3e - 0x10000 if f3e >= 0x8000 else f3e
    lim = (sf + 1) * 600
    ctx.w16(v + 0x120, rng.choice([lim, lim + 1, lim - 1, 0x960, 0x961, 0x95F, 0, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['SpawnDeferredPickup'] = lambda m: m.rng.choice([0, 1, 1, 0x10001, 0xFFFF0001, 2])
    ctx.args[0] = v


def state_b(ctx):
    """VehicleDriveStateA(veh): turn, lane and speed PlayerDistance around 0x1400 / 0x1E00."""
    rng = ctx.rng
    v = _veh(ctx)
    _turn_lane(ctx, rng)
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0x1400, 0x1401, 0x13FF, 0x1E00, 0x1E01, 0x1DFF, 0, 0x7FFFFFFF, -1,
                                               rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.args[0] = v


def state_c(ctx):
    """VehicleDriveStateB(veh): same inputs, the speed around 0x1E00 / 0xA00."""
    rng = ctx.rng
    v = _veh(ctx)
    _turn_lane(ctx, rng)
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0xA00, 0x9FF, 0xA01, 0x1E00, 0x1E01, 0x1DFF, 0, 0x7FFFFFFF, -1,
                                               rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.args[0] = v


def vis_class(ctx):
    """MapVisibilityToVehicleState(veh): GetObjectVisibility (GetObjectVisibility, a stub here) returns classes 0..12 (and high bits); flag 0x400 of f116."""
    rng = ctx.rng
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 0x102, 0x10A, 0x1FF, 0xFFFFFF06])
    v = _veh(ctx)
    ctx.w16(v + 0x116, rng.getrandbits(16))
    ctx.args[0] = v


def slot_state(ctx):
    """VehicleObjectVisibleState(slot, obj): GetObjectVisibility gives 0 or non-zero (also with the low byte 0); PlayerObjectSlotState returns a word."""
    rng = ctx.rng
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 0, 1, 0x100, 0x200, 6, 0xFFFFFF00])
    ctx.rets['PlayerObjectSlotState'] = lambda m: m.rng.choice([0, 1, -1 & 0xFFFFFFFF, 0x18000, 0x7FFF, 0x8000, m.rng.getrandbits(32)])
    slot = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    ctx.args[0] = slot
    ctx.args[1] = ctx.hscratch(0x100)


def dir_code(ctx):
    """GetSceneDirectionCode(): ClassifyMapMiddleArea (stub) returns position classes; GetRandomNumber a random number."""
    rng = ctx.rng
    _scene(ctx)
    ctx.rets['ClassifyMapMiddleArea'] = lambda m: m.rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x100, 0x102, 0xFFF4])
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)


def spawn_type(ctx):
    """SpawnObjectOfType(type, x, z, yaw): types 0..12 (the assert above 10), AreaVariant 2 or not, GetSpawnerByte gives bytes
    around 4, CreateNewVehicle (stub) a slot or nothing."""
    rng = ctx.rng
    _scene(ctx)
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([2, 2, 0, 1, 3, rng.getrandbits(8)]))
    for off in range(0, 0x30, 4):
        ctx.w32(ctx.sym['VehicleSpawnRows'] + off, rng.getrandbits(32))
    ctx.rets['GetSpawnerByte'] = lambda m: m.rng.choice([0, 3, 4, 5, 0x103, 0xFF, m.rng.getrandbits(8)])
    slot = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    ctx.rets['CreateNewVehicle'] = lambda m, s=rng.choice([slot, slot, 0]): s
    ctx.w32(ctx.sym['VisibleObjectList'], rng.getrandbits(32))
    ctx.args[0] = rng.choice([rng.randrange(0, 11)] * 8 + [11, 12, 0xFFFF]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)
    ctx.args[1], ctx.args[2], ctx.args[3] = rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32)


def contact_pair(ctx):
    """HandleObjectContact(a, b, unused, d): GetObjectVisibility (stub) returns 10 often; the scene actor f4C equals a, b or neither."""
    rng = ctx.rng
    act = _scene(ctx)
    a = ctx.hscratch(0x40)
    b = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(a + off, rng.getrandbits(32))
        ctx.w32(b + off, rng.getrandbits(32))
    ctx.w32(act + 0x4C, rng.choice([a, b, 0, a, b, rng.getrandbits(32)]))
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0xA, 0xA, 0x10A, 0, 1, 0xA0A, 0xFFFFFF0A, 9, 11])
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = a, b, rng.getrandbits(32), ctx.hscratch(0x40)


def steer_contact(ctx):
    """SteerFromContact(veh, p2, p1, dir, gain): points on both sides, the steering around its clamp +-0x12C."""
    rng = ctx.rng
    v = _veh(ctx)
    sub = ctx.r32(v + 0x34)
    ctx.w16(v + 0xF2, rng.choice([0, 1, 5, 100, -3, rng.getrandbits(16)]))
    ctx.w16(sub + 0x20, rng.choice([0, 1, 8, 100, -7, rng.getrandbits(16)]))
    f2 = ctx.r32(v + 0xF0) >> 16
    f20 = ctx.r32(sub + 0x20) & 0xFFFF
    sf2 = f2 - 0x10000 if f2 >= 0x8000 else f2
    sf20 = f20 - 0x10000 if f20 >= 0x8000 else f20
    if sf2 * sf20 == -1:
        ctx.w16(v + 0xF2, 2)
    ctx.w16(v + 0x11A, rng.choice([0, 0x12C, -0x12C, 0x100, -0x100, 0x7FFF, -0x8000, rng.randrange(-400, 400)]))
    p2 = _vec(ctx, rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF, 0, rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF)
    p1 = _vec(ctx, rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF, 0, rng.randrange(-0x8000, 0x8000) & 0xFFFFFFFF)
    d = _vec(ctx, rng.randrange(-0x1000, 0x1000) & 0xFFFFFFFF, rng.randrange(-0x1000, 0x1000) & 0xFFFFFFFF,
             rng.randrange(-0x1000, 0x1000) & 0xFFFFFFFF)
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 0, 1, 0x100, 6])
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = v, p2, p1, d
    ctx.args[4] = rng.choice([0, 1, -1, 50, 1000, 0x7FFF, 0x8000, rng.getrandbits(32)]) & 0xFFFFFFFF


def lane_choice(ctx):
    """ChooseVehicleLane(veh, actor): TestCellDirectionBit / FindOpenDirectionCode / LookupDirectionByte (stubs) with the lane bytes PlayerAngleDirection..2 equal
    or not, speed around 0x1400."""
    rng = ctx.rng
    v = _veh(ctx)
    act = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(act + off, rng.getrandbits(32))
    ctx.w8(v + 0x109, rng.getrandbits(8))
    l0, l1 = rng.getrandbits(8), rng.getrandbits(8)
    ctx.w8(ctx.sym['PlayerAngleDirection'], l0)
    ctx.w8(ctx.sym['ObjectYawDirection'], l1)
    ctx.w8(ctx.sym['ActorYawDirection'], rng.choice([l0, l1, l1, rng.getrandbits(8), 0xFF]))
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0x1400, 0x1401, 0x13FF, 0, 0x7FFFFFFF, -1, rng.getrandbits(32)]) & 0xFFFFFFFF)
    lane2 = ctx.r32(ctx.sym['PlayerAngleDirection']) & 0xFF
    ctx.rets['TestCellDirectionBit'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 0x10001, 0xFFFF0000])
    ctx.rets['FindOpenDirectionCode'] = lambda m: m.rng.choice([0, 1, 5, 0xFF, 0xFF, lane2, m.rng.getrandbits(8)])
    ctx.rets['LookupDirectionByte'] = lambda m: m.rng.choice([l0, l1, 0xFF, m.rng.getrandbits(8), (ctx.r32(ctx.sym['ActorYawDirection']) & 0xFF)])
    ctx.args[0], ctx.args[1] = v, act


def side_points(ctx):
    """ComputeVehicleSidePoints(veh, base): GetObjectVisibility (stub) zero or not; the stub of GetVehicleSidePoint leaves the records as they are."""
    rng = ctx.rng
    v = _veh(ctx)
    ctx.w16(v + 0x118, rng.getrandbits(16))
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 0, 1, 0x100, 0xFFFFFF00, 5])
    ctx.args[0], ctx.args[1] = v, _vec(ctx, rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32))


def spawn_effect(ctx):
    """SpawnVehicleDust(veh, kind): the frame counter, state 8, speed around 0x2800 / 0x3200, turn around 0x155, kind 0x1B / 0x23."""
    rng = ctx.rng
    v = _veh(ctx, rng.choice([8, 8, 0, 4, rng.getrandbits(8)]))
    ctx.w16(v + 0x120, rng.choice([0, 0x20, 0x40, 1, 0x1F, rng.getrandbits(16) & ~0x1F, rng.getrandbits(16)]))
    ctx.rets['GetVehicleMode'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x100])
    ctx.w32(ctx.sym['PlayerDistance'], rng.choice([0x2800, 0x2801, 0x27FF, 0x3200, 0x31FF, 0x3201, 0, -1, rng.getrandbits(32)]) & 0xFFFFFFFF)
    ctx.w16(ctx.sym['PlayerAngleDifference'], rng.choice([0x154, 0x155, 0x156, -0x154, -0x155, -0x156, 0, -0x8000, 0x7FFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['PlayerAngle'], rng.getrandbits(16))
    ctx.w32(ctx.sym['GameSlotList'], rng.getrandbits(32))
    slot = ctx.hscratch(0x40)
    ctx.rets['SpawnProjectile'] = lambda m, s=rng.choice([slot, 0]): s
    ctx.args[0] = v
    ctx.args[1] = rng.choice([0x1B, 0x23, 0x1B, 0x23, 0, 0x1C, 0x10000 + 0x1B, 0x10023, rng.getrandbits(32)])


def speed_change(ctx):
    """ChangeVehicleSpeed(veh): the target fE8 and the speed f124 within / beyond +-7 whole units of each other, both signs."""
    rng = ctx.rng
    v = _veh(ctx, rng.choice([2, 2, 3, 0]))
    t = rng.choice([0, 0x10000, -0x10000, 0x50000, -0x50000, rng.randrange(-0x100000, 0x100000), rng.getrandbits(32) - 0x80000000])
    d = rng.choice([0x7000, 0x6FFF, 0x7001, 0xFFF, 0x20000, -0x7000, -0x6FFF, -0x7001, rng.randrange(-0x100000, 0x100000)])
    sp = rng.choice([t + d, -t + d, t - d, rng.randrange(-0x100000, 0x100000), rng.getrandbits(32) - 0x80000000]) & 0xFFFFFFFF
    ctx.w32(v + 0xE8, t & 0xFFFFFFFF)
    ctx.w32(v + 0x124, sp)
    ctx.w16(v + 0xEE, rng.choice([0, 1, 400, -400, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w16(v + 0xF0, rng.choice([0, 1, 400, -400, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w16(v + 0x116, rng.getrandbits(16))
    lane = rng.getrandbits(8)
    ctx.w8(v + 0x109, rng.choice([lane, lane, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['ActorYawDirection'], lane)
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x100, 0x101, 0x102, 5])
    ctx.args[0] = v


def shape_points(ctx):
    """PickRandomVehicleShape(veh): GetStartVariant gives 0..7; the flag word 0x114 around 0x80000000 / 0x80080000; the stack is zeroed (the
    stub of BuildVehiclePoints leaves the point buffer as it is)."""
    rng = ctx.rng
    _zstack(ctx)
    v = _veh(ctx)
    ctx.w32(v + 0x114, rng.choice([0x80000000, 0x80000000, 0x80080000, 0x00080000, 0, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.rets['GetStartVariant'] = lambda m, r=rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x100, 0x103, rng.getrandbits(8)]): r
    for off in range(0, 0x40, 4):
        ctx.w32(ctx.sym['CornerPoints'] + off, rng.getrandbits(32))
    ctx.args[0] = v


def try_dirs(ctx):
    """TryVehicleDirections(obj, b, c, vec, &dir): ProbeVehicleSide (stub) succeeds now and then, the vector is zero or not."""
    rng = ctx.rng
    vec = ctx.hscratch(8)
    for off in range(0, 8, 2):
        ctx.w16(vec + off, rng.choice([0, 0, 1, -1, rng.getrandbits(16)]))
    dirp = ctx.hscratch(4)
    ctx.w32(dirp, rng.getrandbits(32))
    pw = rng.choice([0.0, 0.2, 0.5, 0.8, 1.0])
    ctx.rets['ProbeVehicleSide'] = lambda m, pw=pw: m.rng.choice([1, 0x10001, 0xFFFF0001]) if m.rng.random() < pw else m.rng.choice([0, 2, 0x10000])
    ctx.rets['GetObjectVisibility'] = lambda m, r=rng.choice([0, 0, 1, 0x100, 5]): r
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3], ctx.args[4] = ctx.hscratch(0x40), rng.getrandbits(32), rng.getrandbits(32), vec, dirp


def contact_response(ctx):
    """RespondToSurfaceContact(veh, p1, n1, dir, idx): the side code VehicleContactSide 0..4, speed of both signs, corner index around 0."""
    rng = ctx.rng
    v = _veh(ctx)
    ctx.w16(ctx.sym['VehicleContactSide'], rng.choice([0, 1, 2, 3, 4, -1, 0x7FFF]))
    ctx.w32(v + 0x124, rng.choice([0, 0x1000, -0x1000, 0x12345, rng.getrandbits(32), rng.randrange(-0x100000, 0x100000)]) & 0xFFFFFFFF)
    n1 = ctx.hscratch(8)
    d = ctx.hscratch(8)
    for off in range(0, 8, 2):
        ctx.w16(n1 + off, rng.getrandbits(16))
        ctx.w16(d + off, rng.choice([0, 1, -1, 0x1000, -0x1000, rng.getrandbits(16)]))
    ctx.rets['ratan2'] = lambda m: m.rng.choice([0, 0x400, 0x1400, 0x1401, 0x1FFF, 0xFFFFF000, m.rng.getrandbits(32)])
    ctx.args[0] = v
    ctx.args[1] = _vec(ctx, rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32))
    ctx.args[2], ctx.args[3] = n1, d
    ctx.args[4] = rng.choice([0, 1, 2, 3, -1, 0x7FFF, 0x10001, rng.getrandbits(32)]) & 0xFFFFFFFF


def ground_follow(ctx):
    """FollowGround(veh, rec): the ground height (GetMessageVerticalOffset stub) around the record y, four corner heights
    (ProbeGroundType stubs), the pitch and roll inputs; the divisors stay non-zero."""
    rng = ctx.rng
    v = _veh(ctx)
    r = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(r + off, rng.getrandbits(32))
    ctx.w32(r + 0x30, ctx.hscratch(8))
    y = rng.choice([0, 100, -100, 0x7FFFFFFF, 0x80000000, rng.getrandbits(32)]) & 0xFFFFFFFF
    ctx.w32(r + 4, y)
    g = rng.choice([y, (y + 1) & 0xFFFFFFFF, (y - 1) & 0xFFFFFFFF, 0, 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.rets['GetMessageVerticalOffset'] = lambda m, g=g: g
    ctx.rets['GetObjectVisibility'] = lambda m, z=rng.choice([0, 0, 1, 0x100]): z
    ctx.rets['ProbeGroundType'] = lambda m: m.rng.choice([0, 1, -1, 100, 2000, -2000, m.rng.randrange(-30000, 30000)]) & 0xFFFFFFFF
    ctx.rets['catan'] = lambda m: m.rng.choice([0, 0x400, 0x1000, -0x400 & 0xFFFFFFFF, m.rng.getrandbits(32)])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, -1, 0x7FF, 0x800, -0x800, m.rng.getrandbits(16)]) & 0xFFFFFFFF
    ctx.rets['MoveValueTowards'] = lambda m: m.rng.choice([0, 0x1000, 0xFFF, 0x7FFF, 0xFFFF8000, m.rng.getrandbits(32)])
    sub = ctx.r32(v + 0x34)
    ctx.w16(sub + 0x20, rng.choice([1, 2, 7, 100, -3, 0x7FFF, 0x8000, rng.randrange(1, 300)]))
    ctx.w16(v + 0xF4, rng.choice([1, 3, 100, -5, 0x7FFF, 0x8000, rng.randrange(1, 500)]))
    ctx.w16(v + 0xE6, rng.choice([1, 3, 100, -5, 0x7FFF, 0x8000, rng.randrange(1, 500)]))
    ctx.w16(v + 0x116, rng.getrandbits(16))
    ctx.w16(v + 0x11A, rng.choice([0, 1, -1, 300, -300, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(v + 0x124, rng.choice([0, 0x1000, -0x1000, 0x123456, rng.randrange(-0x100000, 0x100000)]) & 0xFFFFFFFF)
    ctx.args[0], ctx.args[1] = v, r


def probe_side(ctx):
    """ProbeVehicleSide(veh, base, c, d, side): StepSideProbe (native stub) hits some steps, the codes 0..3 and 8."""
    rng = ctx.rng
    _zstack(ctx)
    v = _veh(ctx)
    base = _vec(ctx, rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32))
    c = ctx.hscratch(8)
    d = ctx.hscratch(8)
    for off in range(0, 8, 2):
        ctx.w16(c + off, rng.getrandbits(16))
        ctx.w16(d + off, rng.getrandbits(16))
    sub = ctx.r32(v + 0x34)
    ctx.w16(sub + 0x1C, rng.randrange(0, 300))
    ctx.w16(sub + 0x20, rng.randrange(0, 300))
    pw = rng.choice([0.2, 0.5, 0.7, 0.9])
    ctx.rets['StepSideProbe'] = lambda m, pw=pw: 1 if m.rng.random() < pw else m.rng.choice([0, 2, 0x10000, 0x10001])
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = v, base, c, d
    ctx.args[4] = rng.choice([0, 1, 2, 3, 4, 5, 0x10002])


def lane_update(ctx):
    """UpdateLaneChangeAndSteering(veh): the state, counters, headings f106 / f118 / f11C and the speed around their thresholds; the
    helpers (TestCellDirectionBit / AD978 / AB8FC / 8002E3EC / AB18C) are stubs."""
    rng = ctx.rng
    v = _veh(ctx, rng.choice([6, 6, 2, 2, 7, 8, 0, 4, rng.getrandbits(8)]))
    h = rng.choice([0, 0x100, 0x7FFF, 0x8000, rng.getrandbits(16)])
    ctx.w16(v + 0x106, h)
    ctx.w16(v + 0x118, rng.choice([h, h, rng.getrandbits(16)]))
    ctx.w16(v + 0x11C, rng.choice([h, (h + 0x36) & 0xFFFF, (h - 0x36) & 0xFFFF, (h + 0x37) & 0xFFFF, (h - 0x37) & 0xFFFF, rng.getrandbits(16)]))
    ctx.w8(v + 0x10B, rng.choice([0, 3, 4, 5, rng.getrandbits(8)]))
    b = rng.getrandbits(8)
    ctx.w8(v + 0x109, b)
    ctx.w8(v + 0x10A, rng.choice([b, b, rng.getrandbits(8)]))
    ctx.w8(v + 0x105, rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))
    ctx.w8(v + 0xDD, rng.getrandbits(8))
    ctx.w16(v + 0x116, rng.getrandbits(16))
    f4 = rng.choice([0, 1, 4, 100, 400, 0x7FFF, 0x8000, rng.getrandbits(16)])
    ctx.w16(v + 0xF4, f4)
    sf4 = f4 - 0x10000 if f4 >= 0x8000 else f4
    ctx.w32(v + 0x124, rng.choice([0x19000, 0x18FFF, 0x1A000, 0x19FFF, 0x1B000, 0, -0x1000, 0x12345, rng.getrandbits(32), 0x1000 * rng.randrange(0, 40)]) & 0xFFFFFFFF)
    ctx.w16(v + 0x11A, rng.choice([0, sf4 >> 2, (sf4 >> 2) + 1, (sf4 >> 2) - 1, -1, 1, 300, rng.getrandbits(16)]))
    ctx.w32(v + 0xE8, rng.getrandbits(32))
    ctx.w16(v + 0x28, rng.getrandbits(16))
    for i in range(256):
        ctx.w16(ctx.sym['VehicleTargetTable'] + 2 + 32 * i, rng.getrandbits(16))
    ctx.rets['TestCellDirectionBit'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 0x10001])
    ctx.rets['FindOpenDirectionCode'] = lambda m: m.rng.choice([0, 1, 7, 0xFF, m.rng.getrandbits(8)])
    ctx.rets['TurnObjectYaw'] = lambda m: m.rng.choice([0, 0x100, 0xFFFF, 0x12345, m.rng.getrandbits(32)])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, -1, 5, -5, 0x40, -0x40, 0x7FFF, -0x8000, 0x10000, m.rng.getrandbits(16)]) & 0xFFFFFFFF
    ctx.rets['MoveValueTowards'] = lambda m: m.rng.choice([0, 1, -1, 0x7FFF, 0xFFFF8000, m.rng.getrandbits(32)])
    ctx.args[0] = v


def destroy_check(ctx):
    """HandleVehicleDamage(stack, obj, veh): a value stack of 2..6 entries, hit points fF6 around the damage, the flags 0x400 / 0x4000,
    the player flag 4, GameFlags bit 0 and GetObjectVisibility (stub) 0 / 12 / other."""
    rng = ctx.rng
    v = _veh(ctx)
    act = _scene(ctx)
    d = ctx.hscratch(0x30)
    for off in range(0, 0x30, 4):
        ctx.w32(d + off, rng.getrandbits(32))
    ctx.w32(act + 0x64, d)
    ctx.w32(act + 0x58, rng.getrandbits(32))
    stk = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(stk + off, rng.getrandbits(32))
    cnt = rng.randrange(2, 7)
    ctx.w16(stk + 0x30, cnt | (0 if rng.random() < 0.8 else 0))
    dmg = rng.choice([0, 1, 5, 100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(32)])
    ctx.w32(stk + 0xC + 4 * (cnt - 1), dmg)
    f6 = rng.choice([(dmg & 0xFFFF), (dmg & 0xFFFF) + 1, (dmg & 0xFFFF) - 1, 0, 1, 100, -1, 0x7FFF, rng.getrandbits(16)]) & 0xFFFF
    ctx.w16(v + 0xF6, f6)
    ctx.w16(v + 0x116, rng.choice([0, 0x400, 0x4000, 0x4400, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 0, 0xC, 0xC, 1, 0x100, 0x10C, 0xFFFFFF0C])
    obj = ctx.hscratch(16)
    for off in range(0, 16, 4):
        ctx.w32(obj + off, rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2] = stk, obj, v


def spawn_timer(ctx):
    """VehicleSpawnerState(slot): the state 3 / 0x21 / 0x22 and others, the timers 0xA / 0xC and the byte 9 near zero; the kind
    comes from MapCellTypeToByte (stub), AreaVariant is 2 or not; the helpers (PickRandomResultByRow / B2EA8 / ABF60 / AC034) are stubs."""
    rng = ctx.rng
    _scene(ctx)
    slot = ctx.hscratch(0x40)
    req = ctx.hscratch(0x20)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    for off in range(0, 0x20, 4):
        ctx.w32(req + off, rng.getrandbits(32))
    ctx.w32(slot + 0x38, req)
    ctx.w16(slot + 0x32, rng.choice([0x22, 0x22, 0x22, 3, 0x21, 0, 0x23, rng.getrandbits(16)]))
    ctx.w16(req + 0xA, rng.choice([0, 1, 2, 0xE10, rng.getrandbits(16)]))
    ctx.w16(req + 0xC, rng.choice([0, 0, 1, 2, rng.getrandbits(16)]))
    ctx.w8(req + 9, rng.choice([0, 1, 2, 0x14, rng.getrandbits(8)]))
    h0 = rng.choice([0, 1, 5, 100, 0xFFFF, rng.getrandbits(16)])
    h2 = rng.choice([h0 + 1, h0 + 7, h0 - 3, 500, 0xFFFF, 0, rng.getrandbits(16)]) & 0xFFFF
    if h2 == h0:
        h2 = (h0 + 1) & 0xFFFF
    ctx.w16(req, h0)
    ctx.w16(req + 2, h2)
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([2, 2, 0, 1, 3, rng.getrandbits(8)]))
    ctx.rets['MapCellTypeToByte'] = lambda m: m.rng.choice([0, 1, 5, 6, 7, 8, 0x106, 0x107, m.rng.getrandbits(8)])
    ctx.rets['PickRandomResultByRow'] = lambda m: m.rng.choice([0, 1, 0xD, 0xE, 0xF, 0x10D, 0x10E, 0xFF, m.rng.getrandbits(8)])
    ctx.rets['GetSpawnerByte'] = lambda m: m.rng.choice([0, 3, 4, 5, 6, 7, 0x104, 0xFF])
    ctx.rets['FindFarVisibleObject'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    nslot = ctx.hscratch(0x40)
    ctx.w32(nslot + 0x38, ctx.hscratch(8))
    ctx.rets['CreateNewVehicle'] = lambda m, s=rng.choice([nslot, nslot, 0]): s
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)
    ctx.w32(ctx.sym['VisibleObjectList'], rng.getrandbits(32))
    ctx.args[0] = slot


def spawn_point(ctx):
    """PickVehicleSpawnPoint(pos, aux, mode): the player at all sorts of block positions, ClassifyMapMiddleArea / LookupDirectionByte (stubs) give the
    side codes 0, 2, 4, 6, 8 and others, IsCellTypeInDirection accepts or not."""
    rng = ctx.rng
    act = _scene(ctx)
    for off in (0, 4, 8):
        ctx.w32(act + off, rng.choice([0, 0x7FFF, 0x8000, 0x12345, -0x12345 & 0xFFFFFFFF, -1 & 0xFFFFFFFF, rng.getrandbits(32), rng.randrange(0, 0x200000)]))
    ctx.w16(act + 0x12, rng.getrandbits(16))
    codes = [0, 2, 4, 6, 8, 1, 3, 5, 7, 0x100, 0x102, 0x108, 0xFFF8]
    ctx.rets['ClassifyMapMiddleArea'] = lambda m: m.rng.choice(codes)
    ctx.rets['AngleToDirectionNumber'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['LookupDirectionByte'] = lambda m: m.rng.choice([0, 2, 4, 6, 8, 0xFF, m.rng.getrandbits(8)])
    ctx.rets['IsCellTypeInDirection'] = lambda m: m.rng.choice([0, 1, 1, 0x10001, 0xFFFF0001, 2])
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(32)
    pos = ctx.hscratch(16)
    aux = ctx.hscratch(8)
    for off in range(0, 16, 4):
        ctx.w32(pos + off, rng.getrandbits(32))
    ctx.w32(aux, rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = pos, aux
    ctx.args[2] = rng.choice([0, 1, 0x100, 0x1FF, rng.getrandbits(32)])


def integrate(ctx):
    """IntegrateVehicleMovement(obj, veh, rec): velocity record, headings, speed of both signs, the friction factors, the two lateral
    limits fF8 / fFC and fE0 around the lateral part; the force helpers (ApplySteeringFeedback / ChangeVehicleSpeed) return big values
    too so that the length passes the 0x2D40FF test."""
    rng = ctx.rng
    v = _veh(ctx)
    p = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(p + off, rng.getrandbits(32))
    if rng.random() < 0.5:
        ctx.w16(p + 0x20, rng.choice([0, 1, -1, 100, -100, 0x7FFF, 0x8000, rng.getrandbits(16)]))
        ctx.w16(p + 0x24, rng.choice([0, 1, -1, 100, -100, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(v + 0x124, rng.choice([0, 0x1000, -0x1000, 0x20000, -0x20000, 0x7F000, -0x7F000, rng.randrange(-0x80000, 0x80000)]) & 0xFFFFFFFF)
    ctx.w16(v + 0xE6, rng.choice([0, 1, 100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(v + 0x116, rng.getrandbits(16))
    ctx.w32(v + 0xE0, rng.choice([0, 1000, 100000, 0x7FFFFFFF, rng.randrange(0, 2000000)]))
    ctx.w32(v + 0xF8, rng.choice([0, 1000, 100000, rng.randrange(-2000000, 2000000)]) & 0xFFFFFFFF)
    ctx.w32(v + 0xFC, rng.choice([0, 1000, 100000, rng.randrange(-2000000, 2000000)]) & 0xFFFFFFFF)
    ctx.w16(v + 0x100, rng.choice([0, 1, 100, 0x1000, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w16(v + 0x102, rng.choice([0, 1, 100, 0x1000, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    big = [0, 5, -5, 100, -100, 1000, -1000, 700, -700, 2000, -2000, 0x3000, -0x3000]
    force_r = None
    mode = rng.random()
    if mode < 0.2:
        # headings 0 and a speed below 1: the lateral part is X, the forward part Z (+ 3 * force); friction off. The sum
        # lies right at the 0x2D40FF limit of the length computation.
        ctx.w16(v + 0x118, 0)
        ctx.w16(v + 0x11A, 0)
        ctx.w32(v + 0x124, rng.getrandbits(12))
        ctx.w16(v + 0x116, ctx.r32(v + 0x114) >> 16 & 0xBFFF)
        ctx.w16(v + 0x100, 0)
        ctx.w16(v + 0x102, 0)
        target = rng.choice([0x2D40FE, 0x2D40FF, 0x2D4100, 0x2D4101])
        force_r = 241
        rest = target - 12288 * force_r
        x = rng.randrange(-3, 4)
        ctx.w16(p + 0x20, x)
        ctx.w16(p + 0x24, rest - x)
    elif mode < 0.35:
        # lateral part of +-1 with friction (a step of 3 or more)
        ctx.w16(v + 0x118, 0)
        ctx.w16(v + 0x11A, 0)
        ctx.w32(v + 0x124, rng.getrandbits(12))
        ctx.w16(p + 0x20, rng.choice([1, -1]))
        ctx.w16(p + 0x24, rng.choice([0, 1, -1, 50]))
        ctx.w16(v + 0x102, rng.choice([0x1000, 0x1800, 0x2000]))
    ctx.rets['ApplySteeringFeedback'] = (lambda m, r=force_r: r) if force_r is not None else (lambda m: m.rng.choice(big) & 0xFFFFFFFF)
    ctx.rets['ChangeVehicleSpeed'] = lambda m: (m.rng.choice(big) << 12) & 0xFFFFFFFF
    ctx.rets['ratan2'] = lambda m: m.rng.choice([0, 0x400, 0x1400, 0x1401, 0x1FFF, 0xFFFFF000, m.rng.getrandbits(32)])
    ctx.rets['SquareRoot0'] = lambda m: m.rng.choice([0, 1, 100, 0x1000, 0x7FFF, m.rng.getrandbits(20)])
    ctx.rets['MoveValueDownTowards'] = lambda m: m.rng.choice([0, 1, -1, 0x1000, 0x7FFFFFFF, 0x80000000, m.rng.getrandbits(32)])
    ctx.args[0] = ctx.hscratch(0x60) if force_r is not None else rng.choice([0, ctx.hscratch(0x60), ctx.hscratch(0x60)])
    ctx.args[1], ctx.args[2] = v, p


def probe_step(ctx):
    """StepSideProbe(flag, code, pos, vec, o1, o2): positions at all places of a 512 unit cell, vectors that stay inside, cross
    one border or two; block attributes from the wall table (GetBlockTypeByte stub); the stack is zeroed (the crossing point
    stays 0 in both machines when no border is hit)."""
    rng = ctx.rng
    _zstack(ctx)
    cell = rng.choice([0, 1, 5, -1, 0x40, rng.getrandbits(7)])
    px = ((cell << 9) + rng.choice([0, 1, 0x100, 0x1FE, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF
    cell = rng.choice([0, 1, 5, -1, 0x40, rng.getrandbits(7)])
    pz = ((cell << 9) + rng.choice([0, 1, 0x100, 0x1FE, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF
    pos = _vec(ctx, px, rng.getrandbits(32), pz)
    vec = ctx.hscratch(8)
    for i in range(3):
        mag = rng.choice([0, 1, 2, 50, 0x100, 0x1FF, 0x200, 0x201, 0x400, 0x1000, 0x7FFF])
        ctx.w16(vec + 2 * i, mag * rng.choice([1, -1]))
    if rng.random() < 0.2:
        ctx.w16(vec, 0)
    if rng.random() < 0.2:
        ctx.w16(vec + 4, 0)
    if rng.random() < 0.25:
        # very steep vectors: the slope products overflow, no border crossing is found (code 8)
        big = rng.randrange(0x3000, 0x8000) * rng.choice([1, -1])
        small = rng.randrange(1, 4) * rng.choice([1, -1])
        ctx.w16(vec, small if rng.random() < 0.5 else big)
        ctx.w16(vec + 4, big if ctx.r32(vec) & 0xFFFF == (small & 0xFFFF) else small)
    attrs = [0x16, 0x76, 0x56, 0x36, 0x96, 0xB6, 0xD6, 0xF6, 0x19, 0x39, 0, 0x17, 0xFF]
    ctx.rets['GetBlockTypeByte'] = lambda m, a=rng.choice(attrs + [0x16, 0x76, 0x56, 0x36]): a | (0x100 if a == 0 else 0)
    out = ctx.hscratch(32)
    for off in range(0, 32, 4):
        ctx.w32(out + off, rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = out, out + 4, pos, vec
    ctx.args[4], ctx.args[5] = out + 8, out + 16


def vehicle_update(ctx):
    """UpdateVehicleState(slot): the whole vehicle state machine with the handlers as stubs; the player flag 4, the states, the
    block bytes 0x57 / 0x77 / 0x17 / 0x37 / 0xD7, the lane codes, the counters and the neighbours (front and bumped into)."""
    rng = ctx.rng
    v = _veh(ctx, rng.choice([0, 1, 1, 1, 2, 4, 5, 5, 6, 8, rng.getrandbits(8)]))
    act = _scene(ctx)
    ctx.w32(act + 0x58, rng.choice([4, 4, 0, 0xFFFFFFFF, rng.getrandbits(32)]))
    blk = ctx.r32(v + 0x30)
    ctx.w8(blk + 3, rng.choice([0x57, 0x77, 0x17, 0x37, 0xD7, 0x37, 0xD7, 0, rng.getrandbits(8)]))
    bx, bz = rng.randrange(0, 64), rng.randrange(0, 64)
    ctx.w32(v, (bx << 9) + rng.getrandbits(9))
    ctx.w32(v + 8, (bz << 9) + rng.getrandbits(9))
    ctx.w32(v + 0x10C, rng.choice([bx, bx, bx + 1, rng.getrandbits(8)]))
    ctx.w32(v + 0x110, rng.choice([bz, bz + 1, rng.getrandbits(8)]))
    cell = rng.getrandbits(16)
    ctx.w16(v + 0x28, cell)
    ctx.w16(v + 0x114, rng.choice([cell, cell, cell, rng.getrandbits(16)]))
    ctx.w16(v + 0x116, rng.getrandbits(16))
    ctx.w8(v + 0x105, rng.choice([0, 1, 2, 3, 3, rng.getrandbits(8)]))
    b = rng.randrange(0, 8)
    ctx.w8(v + 0x109, b)
    ctx.w8(v + 0x10A, rng.choice([b, (b + 1) & 7, rng.randrange(0, 8)]))
    ctx.w32(v + 0xD8, rng.choice([0, rng.getrandbits(32)]))
    oneway = rng.random() < 0.3
    if oneway:
        # one way blocks: state 1, lane code differs from the wanted one, flag 4 clear
        ctx.w8(v + 0x104, 1)
        ctx.w8(blk + 3, rng.choice([0x57, 0x77]))
        ctx.w8(v + 0x109, rng.choice([0, 1, 5, 6, 7]))
        ctx.w8(v + 0x10A, rng.choice([2, 3, 4]))
        ctx.w16(v + 0x116, rng.getrandbits(16) & ~4)
        ctx.w32(act + 0x58, 0)
    ctx.w32(v + 0x124, rng.choice([0, 0x10000, -0x10000, 0x40000, rng.getrandbits(32), rng.randrange(-0x80000, 0x80000)]) & 0xFFFFFFFF)
    ctx.w16(v + 0x12, rng.getrandbits(16))
    ctx.w8(v + 0xDD, rng.getrandbits(8))
    for i in range(256):
        ctx.w16(ctx.sym['VehicleTargetTable'] + 2 + 32 * i, rng.getrandbits(16))
    slot = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    ctx.w32(slot + 0x38, v)
    ctx.w16(slot + 0x32, rng.choice([0x20, 0x20, 0x21, 0, rng.getrandbits(16)]))

    def other_slot():
        sl = ctx.hscratch(0x40)
        for off in range(0, 0x40, 4):
            ctx.w32(sl + off, rng.getrandbits(32))
        ov = _veh(ctx)
        ctx.w16(ov + 0x116, rng.getrandbits(16))
        ctx.w32(ov + 0x124, rng.choice([0, 0x10000, -0x10000, 0x40000, rng.getrandbits(32)]) & 0xFFFFFFFF)
        ctx.w32(sl + 0x38, ov)
        return sl
    oth = rng.choice([0, other_slot(), other_slot()])
    front = rng.choice([0, other_slot(), other_slot(), oth])
    if oth and rng.random() < 0.2:
        ctx.w32(v + 0xD8, oth)
    ctx.rets['@other'] = lambda m, o=oth: o
    ctx.rets['FindNearestVisibleObject'] = lambda m, f=front: f
    ctx.rets['GetLevelVariantByte'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x102, 0x10000, 0xFF, m.rng.getrandbits(8)])
    ctx.rets['MapVisibilityToVehicleState'] = lambda m, r=rng.choice([0, 1, 2, 3, 4, 5, 0x100]): r
    ctx.rets['VehicleDriveStateB'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.rets['IsObjectVisibleInMode2'] = lambda m: m.rng.choice([0, 0, 1, 0x10001, 2])
    ctx.rets['GetApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x9FF, 0xA00, 0xA01, 0x13FF, 0x1400, 0x1401, 0x7FFFFFFF, -1 & 0xFFFFFFFF])
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0xDFF, 0xE00, 0xE01, -1 & 0xFFFFFFFF, 0x7FFFFFFF])
    ctx.rets['GetDirectionAngleXZ'] = lambda m: m.rng.choice([0, 0x100, 0x7FFF, 0xFFFF8000, m.rng.getrandbits(15)])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, -1, 0x3FF, 0x400, 0x401, -0x3FF, -0x400, -0x401, 0x7FFF, -0x8000]) & 0xFFFFFFFF
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 2, 4, 6, 8, 1, 3, 0x102, 0x106, 0xFFFFFF08])
    ctx.args[0] = slot


def vehicle_physics(ctx):
    """UpdateVehiclePhysics(o, slot, veh, act): the cell nibble, GetObjectVisibility classes, distance and round robin, counters, the result
    of TryVehicleDirections (0 / 1 / 2), hit results of TestHitPointsAgainstMap (native), speeds and headings around the skid limits."""
    rng = ctx.rng
    _zstack(ctx)
    v = _veh(ctx)
    pl = _scene(ctx)
    ctx.w32(pl + 0x58, rng.choice([4, 0, rng.getrandbits(32)]))
    act = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(act + off, rng.getrandbits(32))
    cell = rng.randrange(0, 0x40)
    ctx.w16(act + 0x28, cell)
    ctx.w32(0x80010000 + 4 * cell, rng.choice([0xF, 0xF, 0, 1, rng.getrandbits(32)]) if rng.random() < 0.15 else rng.choice([0, 1, 5, 0x10]))
    ctx.w32(act + 0x30, rng.choice([0, ctx.hscratch(8), ctx.hscratch(8)]))
    ctx.w16(act + 0x22, rng.choice([0, -0x7F, -0x7E, -0x80, -0x81, 5, rng.getrandbits(16)]))
    slots = [ctx.hscratch(0x40) for _ in range(8)]
    for i, sl in enumerate(slots):
        ctx.w32(sl, slots[i + 1] if i + 1 < len(slots) else 0)
    sl = rng.choice(slots)
    ctx.w16(sl + 0x32, rng.choice([0x27, 0x27, 0, rng.getrandbits(16)]))
    head = ctx.hscratch(8)
    ctx.w32(head, slots[0])
    ctx.w32(ctx.sym['VisibleObjectList'], head)
    ctx.w8(ctx.sym['ProfileFrameIndex'], rng.randrange(0, 6))
    ctx.w32(v + 0xE8, rng.choice([0, 0, 1, rng.getrandbits(32)]))
    ctx.w8(v + 0x105, rng.choice([0, 1, 2, 3]))
    ctx.w16(v + 0x122, rng.choice([0, 1, 0x12B, 0x12C, 0x12D, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(v + 0x116, rng.choice([0, 0x1000, 0x1000, 0x8000, rng.getrandbits(16)]))
    ctx.w16(v + 0x11A, rng.choice([0, 7, -7, 6, -6, 8, -8, rng.getrandbits(16)]))
    ctx.w16(v + 0x11E, rng.choice([0, 7, -7, 6, -6, 8, -8, rng.getrandbits(16)]))
    ctx.w16(v + 0xDE, rng.choice([0, 0, 1]))
    ctx.w32(v + 0x54, rng.choice([0, 0, 5]))
    ctx.w32(v + 0x124, rng.choice([0, 0x81000, 0x80FFF, 0x80000, 0x180000, 0x180001, 0x181000, 0x17FFFF, rng.randrange(-0x200000, 0x200000)]) & 0xFFFFFFFF)
    ctx.w16(v + 0x11C, rng.getrandbits(16))
    newspd = rng.choice([0, 0x10000, -0x10000, 0x20000, 0x7F000])
    def _bump(m, v=v, ns=newspd):
        m.uc.mem_write((v + 0x124) & 0x1fffffff, struct.pack('<i', ns))
        return 0
    ctx.hooks = getattr(ctx, 'hooks', None)
    ctx.rets['RespondToSurfaceContact'] = _bump
    ctx.w16(v + 0x118, rng.getrandbits(16))
    ctx.rets['GetObjectVisibility'] = lambda m, c=rng.choice([0, 0, 1, 2, 5, 0x100]): c
    ctx.rets['GetGroundDistanceShifted'] = lambda m: m.rng.choice([0, 0x3C00, 0x3C01, 0x7FFFFFFF, -1 & 0xFFFFFFFF])
    ctx.rets['IsObjectVisibleInMode2'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['TryVehicleDirections'] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001, 0x10002])
    ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, -1, 0x174, 0x175, -0x174, -0x175, 0x7FFF, -0x8000, 0x7000, -0x7000, m.rng.getrandbits(16)]) & 0xFFFFFFFF
    tgt = ctx.hscratch(0x40)
    ctx.rets['@target'] = lambda m, t=rng.choice([0, tgt]): t
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = rng.choice([ctx.hscratch(0x60), ctx.hscratch(0x60)]), sl, v, act


def vehicle_bump(ctx):
    """VehicleCollisionResponse(a, b): two vehicles with corner records; TestHalvedDistance (native stub) reports a hit or not."""
    rng = ctx.rng
    _zstack(ctx)
    def mk():
        sl = ctx.hscratch(0x40)
        v = _veh(ctx)
        for off in range(0x48, 0xD0, 4):
            ctx.w32(v + off, rng.randrange(-3000, 3000) & 0xFFFFFFFF)
        ctx.w16(v + 0xF2, rng.choice([1, 5, 100, 0x7FFF, rng.randrange(1, 0xFFF)]))
        sub = ctx.r32(v + 0x34)
        ctx.w16(sub + 0x1C, rng.choice([0, 100, 400, rng.getrandbits(16)]))
        ctx.w16(v + 0x116, rng.choice([0, 0x100, 0x4000, 0x4100, rng.getrandbits(16)]))
        ctx.w16(v + 0xDE, rng.choice([0, 0, 1]))
        ctx.w32(v + 0x54, rng.choice([0, 0, 5]))
        ctx.w32(sl + 0x38, v)
        ctx.w16(sl + 0x32, rng.choice([0x20, 0x1F, rng.getrandbits(8)]) if rng.random() < 0.2 else 0x20)
        return sl, v
    a, va = mk()
    b, vb = mk()
    if rng.random() < 0.5:
        # shift the second vehicle (x and / or z of its corner records) so that the boxes are separated or just touch
        dxs = rng.choice([0, 0, 1000, -1000, 5000, -5000, rng.randrange(-8000, 8000)])
        dzs = rng.choice([0, 0, 1000, -1000, 5000, -5000, rng.randrange(-8000, 8000)])
        for off in range(0x48, 0xD0, 0x10):
            ctx.w32(vb + off, (ctx.r32(vb + off) + dxs) & 0xFFFFFFFF)
            ctx.w32(vb + off + 8, (ctx.r32(vb + off + 8) + dzs) & 0xFFFFFFFF)
    ctx.rets['ApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x27FF, 0x2800, 0x2801, 0x7FFFFFFF])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 0, 1, 0x100])
    ctx.rets['NormalizeVectorExact'] = lambda m: m.rng.choice([0, 1, 100, 500, 1000, 3000])
    ctx.args[0], ctx.args[1] = a, rng.choice([b, b, b, 0])


def slot_state_machine(ctx):
    """VehicleSlotState(slot): every slot state 3..0x29 (and a few outside), the helpers are stubs; GetObjectVisibility classes, the
    results of UpdateVehiclePhysics (2 ends the slot), timers, flags and globals near their limits."""
    rng = ctx.rng
    _zstack(ctx)
    v = _veh(ctx)
    pl = _scene(ctx)
    scene = ctx.r32(ctx.sym['CurrentScene'])
    ctx.w16(scene + 0x32, rng.choice([0x1C, 0x1C, 0, rng.getrandbits(16)]))
    ctx.w32(pl + 0x58, rng.choice([0x10000, 0x10000, 0, 4, rng.getrandbits(32)]))
    ctx.w8(pl + 0x8A, rng.getrandbits(8))
    obj = ctx.hscratch(0x60)
    inner = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(obj + off, rng.getrandbits(32))
        ctx.w32(inner + off, rng.getrandbits(32))
    ctx.w32(obj + 0x38, rng.choice([inner, inner, inner, 0]))
    ctx.w32(pl + 0x50, rng.choice([obj, obj, obj, 0]))
    slot = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    ctx.w32(slot + 0x38, v)
    st = rng.choice(list(range(3, 0x2A)) * 3 + [0, 1, 2, 0x2A, 0x30, 0xFFFF] + [0x21, 0x27, 0x28, 0x29, 3, 0x1B, 0x1D] * 12)
    ctx.w16(slot + 0x32, st)
    ctx.w32(pl + 0x4C, rng.choice([slot, slot, 0, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w16(ctx.sym['CrashSceneTimer'], rng.choice([0, 1, 1, 2, 0x3C, 0x3C, 0x3D, 0xA, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['D_800D29B0'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameSlotList'], rng.getrandbits(32))
    ctx.w32(ctx.sym['ScriptSlotList'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameState'], rng.getrandbits(32))
    ctx.w16(v + 0x116, rng.getrandbits(16) | (0x4000 if rng.random() < 0.4 else 0))
    ctx.w16(v + 0x120, rng.getrandbits(16))
    ctx.w16(v + 0xDE, rng.choice([0, 1, 5]))
    ctx.w32(v + 0x54, rng.choice([0, 1, 5, -1 & 0xFFFFFFFF]))
    ctx.w16(v + 0xE4, rng.getrandbits(16))
    ctx.w16(v + 0x12, rng.getrandbits(16))
    ctx.w16(v + 0x11C, rng.getrandbits(16))
    ctx.w16(v + 0xF4, rng.getrandbits(16))
    ctx.w16(v + 0x11A, rng.getrandbits(16))
    other = ctx.hscratch(0x40)
    ctx.rets['@other'] = lambda m, o=rng.choice([0, other]): o
    ctx.rets['FindNearestVisibleObject'] = lambda m, o=rng.choice([0, other]): o
    mx = lambda m: m.rng.choice([0, 1, 2, 0x10000, 0x10001, 0x10002, 5])
    ctx.rets['GetObjectVisibility'] = (lambda m: 0) if (st == 0x1D and rng.random() < 0.5) else (lambda m: m.rng.choice([0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0x10C, 0xFF]))
    ctx.rets['HandleVehicleDamage'] = mx
    ctx.rets['UpdateVehiclePhysics'] = lambda m: m.rng.choice([0, 1, 1, 1, 2, 0x10002, 3])
    ctx.rets['PlayerObjectSlotState'] = lambda m: m.rng.choice([0, 1, 0x18000, 0x7FFF, -1 & 0xFFFFFFFF])
    ctx.rets['VehicleObjectVisibleState'] = lambda m: m.rng.choice([0, 1, 0x18000, 0x7FFF])
    ctx.rets['GetApproxDistanceXZ'] = lambda m: m.rng.choice([0, 0x27FF, 0x2800, 0x2801, -1 & 0xFFFFFFFF])
    ctx.rets['IsObjectVisibleInMode2'] = mx
    ctx.rets['GetVehicleMode'] = lambda m, b=other: b
    ctx.rets['AngleToDirectionNumber'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 0x20, 0x21, 0x40, 0x41, 1, 2, 3, 0x5F, 0x3F, m.rng.getrandbits(32)])
    ctx.rets['MoveValueTowards'] = lambda m: m.rng.choice([0, 1, -1 & 0xFFFFFFFF, 0x7FFF])
    nslot = ctx.hscratch(0x40)
    ctx.rets['SpawnProjectile'] = lambda m, n=rng.choice([nslot, 0]): n
    ctx.args[0] = slot

SETUPS = {
    'SetVehicleScaledValue': set_dim,
    'TestHalvedDistance': hit_point,
    'CheckLaneChangeAtEdge': lane_change,
    'PickRandomLaneChoice': spawn_by_block,
    'TestCellDirectionBit': cell_flag,
    'CheckFrontPointState': look_ahead,
    'ProbeGroundType': ground_probe,
    'GetVehicleSidePoint': side_point,
    'GetBlockTypeByte': block_attr,
    'FindNearestMapEdge': edge_bit,
    'PickRandomVehicleTarget': pick_entry,
    'StepVehicleAnimation': wheel_step,
    'ReturnSteering': steer_back,
    'PlaceVehicleOnGround': put_down,
    'SwitchVehicleStateIfIdle': state_switch,
    'VehicleFall': fall,
    'GetVehicleMode': mode_get,
    'SetVehicleMode': mode_set,
    'FindOpenDirectionCode': pick_code,
    'ApplySteeringFeedback': steer_feedback,
    'BuildVehiclePoints': model_points,
    'FillVehicleRotationVectors': move_vec,
    'RegisterVehicleInCell': _cell_lookup_setup,
    'ClassifyMapMiddleArea': middle_area,
    'PlaceActorRelativeTo': place_beside,
    'IsObjectVisibleInMode2': game_mode,
    'GetObjectVisibility': obj_visible,
    'CreateVehicleSpawner': make_slot,
    'GetSpawnerByte': slot_byte,
    'VehicleHandler': load_vehicle,
    'VehicleIdleState': state_a,
    'VehicleDriveStateA': state_b,
    'VehicleDriveStateB': state_c,
    'MapVisibilityToVehicleState': vis_class,
    'VehicleObjectVisibleState': slot_state,
    'GetSceneDirectionCode': dir_code,
    'SpawnObjectOfType': spawn_type,
    'HandleObjectContact': contact_pair,
    'SteerFromContact': steer_contact,
    'ChooseVehicleLane': lane_choice,
    'ComputeVehicleSidePoints': side_points,
    'SpawnVehicleDust': spawn_effect,
    'ChangeVehicleSpeed': speed_change,
    'PickRandomVehicleShape': shape_points,
    'TryVehicleDirections': try_dirs,
    'RespondToSurfaceContact': contact_response,
    'FollowGround': ground_follow,
    'ProbeVehicleSide': probe_side,
    'UpdateLaneChangeAndSteering': lane_update,
    'HandleVehicleDamage': destroy_check,
    'VehicleSpawnerState': spawn_timer,
    'PickVehicleSpawnPoint': spawn_point,
    'IntegrateVehicleMovement': integrate,
    'StepSideProbe': probe_step,
    'UpdateVehicleState': vehicle_update,
    'UpdateVehiclePhysics': vehicle_physics,
    'VehicleCollisionResponse': vehicle_bump,
    'VehicleSlotState': slot_state_machine,
}
