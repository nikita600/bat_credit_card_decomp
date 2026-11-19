"""difftest setups for the enemy state functions of src/reimpl/ovl2/ovl2_enemies.c (TurnObjectTowards, WalkAlongPathState ..
JoinBorderNodes), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
import struct

from difftest_setups_ovl5_d import _zstack
from difftest_setups_ovl2_enemies2 import _nodes, _world_cell, MAPOBJ, _rnd

# out parameters on the stack of the callers (written by the stubs) and the small vectors they hand over
STACK_ARGS = {'GetSquaredDistanceToNode': {2: 0, 3: 0}, 'ChooseNextNode': {1: 0}, 'PickRandomNeighbourNode': {2: 0}, 'FindNearestOtherEnemy': {0: 0, 1: 0, 3: 0},
              'GetAngleToTarget': {1: 12}, 'sprintf': {0: 0}}

STATE_RET = [0x1C, 0x1C, 0x1B, 0x29, 0x2, 0]


def _w58(rng):
    w = rng.getrandbits(32)
    if rng.random() < 0.5:
        w |= 0x100
    else:
        w &= ~0x100
    for bit in (0x2000, 0x40000, 0x8000, 0x400, 0x800, 0x1000):
        if rng.random() < 0.3:
            w ^= bit
    return w & 0xFFFFFFFF


def _globals(ctx):
    """The scene (CurrentScene), flags and tables the state functions look at."""
    rng = ctx.rng
    scene = ctx.hscratch(0x80)
    other = ctx.hscratch(0x100)
    _rnd(ctx, other, 0x100)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, other)
    ctx.w32(other + 0x4C, rng.choice([0, 0, 1, 0x300, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_800D29BC'], rng.choice([0, 0x20, 0x21, rng.getrandbits(32)]))
    ctx.w8(ctx.sym['EnemyAlertMode'], rng.choice([0, 1, 1, 2]))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x10, 0x11, 0x12, 3, 0x1A, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['EnemyHitPending'], rng.getrandbits(8))
    _rnd(ctx, ctx.sym['EnemyDistanceTable'], 40 * 0x30)
    ctx.w16(ctx.sym['EnemyRandomPart'], rng.getrandbits(16))
    for i in range(0, 0x40 * 40, 40):
        ctx.w16(ctx.sym['EnemyDistanceTable'] + i, rng.choice([0, 0x100, 0x200, 0x1FF, rng.getrandbits(16)]))


def _obj(ctx):
    """An enemy object: kind data at 0x34, the counter byte 0x64, flags 0x58, node bytes, a graph at 0x2C."""
    rng = ctx.rng
    obj = ctx.hscratch(0x100)
    data = ctx.hscratch(0x40)
    _rnd(ctx, obj, 0x100)
    _rnd(ctx, data, 0x40)
    ctx.w32(obj + 0x34, data)
    ctx.w8(obj + 0x64, rng.choice([0, 0, 1, 2, 0xFF]))
    ctx.w32(obj + 0x58, _w58(rng))
    ctx.w32(obj + 0x4C, rng.choice([0, 0x300, 0x301, 0x1000, 0x19FF, 0x1A00, rng.getrandbits(32), rng.randrange(0, 0x3000)]))
    ctx.w8(obj + 0x65, rng.choice([0, 0, 1]))
    ctx.w16(obj + 0x90, rng.choice([0, 0, 1, rng.getrandbits(16)]))
    ctx.w16(obj + 0x84, rng.choice([0xFFFF, 0xFFFF, 0, rng.getrandbits(16)]))
    ctx.w16(obj + 0x5E, rng.choice([0xE5, 0xE0, rng.getrandbits(16)]))
    ctx.w16(data + 0x14, rng.choice([0x20, 0x31, 0x32, 0x33, 0x30, 0x34, rng.getrandbits(16)]))
    ctx.w16(data + 0x18, rng.choice([0, 0, 1, rng.getrandbits(16)]))
    ctx.w8(data + 0xC, rng.choice([0, 1, 0x7F, 0x80, rng.getrandbits(8)]))
    ctx.w16(obj + 0x66, rng.choice([0, 5, rng.getrandbits(16)]))
    # the table of EnemyRecordTable (records of 210 bytes, halfwords at 0x8C)
    tbl = ctx.hscratch(210 * 8)
    _rnd(ctx, tbl, 210 * 8)
    ctx.w32(ctx.sym['EnemyRecordTable'], tbl)
    ctx.w8(data + 0x1A, rng.randrange(0, 8))
    return obj, data


def _graph_for(ctx, obj):
    """The object's own graph (+0x2C), its cell (+0x60) and node bytes, plus the map table word of that cell."""
    rng = ctx.rng
    mc = rng.randrange(0x40, 0x100)
    cell = rng.choice([0, 1, 2, 5, 7, 7])
    g = _world_cell(ctx, mc, cell)
    ctx.w16(obj + 0x60, mc)
    ctx.w32(obj + 0x2C, g if g else ctx.sym['WorldObjects'])
    ctx.w8(obj + 0x55, rng.choice([0, 1, 2, 7, 0xFF, rng.randrange(0, 8)]))
    ctx.w8(obj + 0x54, rng.choice([0, 1, 2, 7, 0xFF]))
    return g


def _stubs(ctx, obj=None, extra=None):
    """Callee results used by many state functions."""
    r = ctx.rets
    r['GetKindRecordHalfword'] = lambda m: m.rng.choice([0, 1, 0x20, 0x7FFF, 0xFFFF, m.rng.getrandbits(16)])
    r['TurnObjectTowards'] = lambda m: m.rng.choice([0, 1, 1, 0x10000])
    for n in ('PlayAnimationState', 'PlayAnimationOnceState', 'PlayAnimationOnceStateAlt', 'WalkAlongPathState', 'AttackAnimationState', 'WalkToPlayerState', 'WalkToPlayerAnim1State',
              'EnemyTurnAnim6State'):
        r[n] = lambda m: m.rng.choice(STATE_RET + [0x1C | 0x10000, 0x1B | 0x20000])
    r['GetVehicleMode'] = lambda m: m.rng.choice([0, 0, 0, 1, 5])
    r['HasZeroKindLimit'] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001])
    r['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 0x3F, 0x40, 0x10, 0x11, 0x800, 0x801, 0xFFF, 0x1000, m.rng.getrandbits(16)])
    for n in ('IsBossType', 'IsEnemyRecordMark39', 'IsObjectType37', 'IsNearCellEdge'):
        r[n] = lambda m: m.rng.choice([0, 1, 1, 2, 0x10001, 0x10000])
    r['GetEnemyRecordValue'] = lambda m: m.rng.choice([0, 1, 0x17, 0x18, 0x19, 0x1A, 0x30, m.rng.getrandbits(16)])
    r['GetBlockRecordByte1'] = lambda m: m.rng.choice([0, 1, 0xFF, 0x1FF, 5, m.rng.getrandbits(32)])
    if extra:
        r.update(extra)


def state_obj(ctx):
    """State functions that take only the object (wrappers included)."""
    _globals(ctx)
    obj, data = _obj(ctx)
    _graph_for(ctx, obj)
    _stubs(ctx)
    ctx.args[0] = obj


def state_obj_anim(ctx):
    """PlayAnimationState(obj, anim, a2) / AttackAnimationState(obj, anim) / WalkToPlayerState(obj, anim)."""
    state_obj(ctx)
    ctx.args[1] = ctx.rng.choice([0, 1, 4, 5, 0x17, 0x1E, 0xFF, ctx.rng.getrandbits(8)])
    if len(ctx.args) > 2:
        ctx.args[2] = 0


def state_obj_anim16(ctx):
    """PlayAnimationOnceState / PlayAnimationOnceStateAlt(obj, anim, flag)."""
    state_obj(ctx)
    ctx.args[1] = ctx.rng.choice([0, 1, 0x154, 0x7FFF, -1, -0x8000, ctx.rng.randrange(-0x8000, 0x8000)]) & 0xFFFFFFFF
    ctx.args[2] = ctx.rng.choice([0, 1, 2, 0xFFFF])


def turn_towards(ctx):
    """TurnObjectTowards(obj, target, step): angle logic around the boundaries."""
    rng = ctx.rng
    o = ctx.hscratch(0x40)
    _rnd(ctx, o, 0x40)
    t = rng.choice([0, 1, 0x7FF, 0x800, 0x801, 0xFFF, 0x400, rng.getrandbits(12)])
    step = rng.choice([0, 1, -1, 5, t - 1, t, t + 1, 0x1000 - t - 1, 0x1000 - t, 0x1000 - t + 1, 0x7FFF, -0x8000, rng.randrange(-0x8000, 0x8000)])
    step = max(-0x8000, min(0x7FFF, step))
    ctx.args[:3] = [rng.choice([o, o, o, 0]), (t | (rng.getrandbits(20) << 12 if rng.random() < 0.3 else 0)) & 0xFFFFFFFF, step & 0xFFFFFFFF]


def _writer(off_arg, vals):
    def f(m):
        a = m.reg(4 + off_arg) & 0x1fffffff
        m.uc.mem_write(a, struct.pack('<H', m.rng.choice(vals) & 0xFFFF))
        return m.rng.choice([0, 1, 0xFF, 0x105, 5, 3])
    return f


def walk_state(ctx):
    """WalkAlongPathState(obj, dirIn, mode)."""
    rng = ctx.rng
    _globals(ctx)
    obj, data = _obj(ctx)
    _graph_for(ctx, obj)
    _zstack(ctx)

    def dist(m):                    # GetSquaredDistanceToNode(obj, idx, &dx, &dz, obj2): writes two halfwords, returns the squared distance
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        m.uc.mem_write(m.reg(7) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        return m.rng.choice([0, 0x10000, 0x10001, 0x20000, 5, 0xFFFFFFFF])

    def step(m):                    # ChooseNextNode(obj, &out, dir)
        m.uc.mem_write(m.reg(5) & 0x1fffffff, struct.pack('<h', m.rng.choice([0, 0, 1, 0x80, -1, 0x100])))
        return m.rng.choice([0, 1, 5, 0xFF, 0x1FF])
    _stubs(ctx, extra={'GetSquaredDistanceToNode': dist, 'ChooseNextNode': step,
                       'GetAngleToTarget': lambda m: m.rng.choice([0xBA, 0xBB, 0xBC, 0xF44, 0xF45, 0xF46, 0x7FFF, 0xFFFF, 0, m.rng.getrandbits(16)])})
    w58 = ctx.r32(obj + 0x58)
    cur = (w58 & 0xB0) >> 5
    ctx.args[:3] = [obj, rng.choice([cur, cur, cur + 1, cur - 1, 0, 1, 4, 5, rng.getrandbits(8)]) & 0xFF, rng.choice([0, 1, 0, 1, 2, 3])]


def wander_state(ctx):
    """WanderState(obj)."""
    rng = ctx.rng
    _globals(ctx)
    obj, data = _obj(ctx)
    _graph_for(ctx, obj)
    _zstack(ctx)

    def dist(m):
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        m.uc.mem_write(m.reg(7) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-300, 300)))
        return m.rng.choice([0, 0x10000, 0x10001, 0x20000, 5])

    def pick(m):                    # PickRandomNeighbourNode(obj, 1, &out)
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 0x80, 0xFFFF])))
        return m.rng.choice([0, 1, 5, 0xFF, 0x1FF])
    _stubs(ctx, extra={'GetSquaredDistanceToNode': dist, 'PickRandomNeighbourNode': pick,
                       'GetAngleToTarget': lambda m: m.rng.choice([0xBA, 0xBB, 0xBC, 0xF44, 0xF45, 0xF46, 0x7FFF, 0xFFFF, 0, m.rng.getrandbits(16)])})
    ctx.args[0] = obj


def stalk_state(ctx):
    """StalkPlayerState(obj): FindNearestOtherEnemy reports the distance, the angle and a flag."""
    state_obj(ctx)

    def report(m):                  # FindNearestOtherEnemy(&dist, &angle, obj, &flag)
        m.uc.mem_write(m.reg(4) & 0x1fffffff, struct.pack('<i', m.rng.choice([0, 0x2FF, 0x300, 0x301, 0xA00, 0xA01, 0x1000, -1, m.rng.randrange(-2000, 3000)])))
        m.uc.mem_write(m.reg(5) & 0x1fffffff, struct.pack('<h', m.rng.randrange(-0x8000, 0x8000)))
        m.uc.mem_write(m.reg(7) & 0x1fffffff, struct.pack('<H', m.rng.choice([0, 1, 1, 2])))
        return 0
    ctx.rets['FindNearestOtherEnemy'] = report


def list_set(ctx):
    """AddToByteList(v, list, count) / FindInByteList(v, list, count): a byte list with a few values."""
    rng = ctx.rng
    lst = ctx.hscratch(0x120)
    _rnd(ctx, lst, 0x120)
    n = rng.choice([0, 1, 2, 5, 10, 0x20, 0xFF])
    vals = [rng.randrange(0, 12) for _ in range(n)]
    for i, v in enumerate(vals):
        ctx.w8(lst + i, v)
    v = rng.choice(vals + [rng.randrange(0, 12), 0xFF, 0]) if vals else rng.randrange(0, 12)
    ctx.args[:3] = [v, lst, n]


def table_free(ctx):
    """FreeEnemyTable(): EnemyRecordTable holds a block or 0."""
    ctx.w32(ctx.sym['EnemyRecordTable'], ctx.rng.choice([0, ctx.hscratch(16), 0x80123450]))


def node_find(ctx):
    """FindGraphNodeAt(col, row, g): nodes of g, the wanted block position often exists."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    n = rng.choice([0, 1, 4, 8, 0x80, 0xFF])
    ctx.w16(g + 0x210, n)
    nodes = _nodes(ctx)
    ctx.w32(g + 0x244, nodes)
    node = rng.randrange(0, max(n, 1))
    px, pz = ctx.r32(nodes + 16 * node), ctx.r32(nodes + 16 * node + 4)
    col = (px // 512 if px < 0x80000000 else -(((-px) & 0xFFFFFFFF) // 512)) & 0xFF
    row = (pz // 512 if pz < 0x80000000 else -(((-pz) & 0xFFFFFFFF) // 512)) & 0xFF
    ctx.args[:3] = [rng.choice([col, col, col, rng.getrandbits(8)]), rng.choice([row, row, row, 0x3F, 0]), g]


def node_join(ctx):
    """JoinNodeWithNeighbourGraph(idx, side, g1, g2, col, row): FindGraphNodeAt is a stub."""
    rng = ctx.rng
    g1 = ctx.hscratch(0x250)
    g2 = ctx.hscratch(0x250)
    for g in (g1, g2):
        _rnd(ctx, g, 0x250)
        ctx.w32(g + 0x244, _nodes(ctx))
    ctx.rets['FindGraphNodeAt'] = lambda m: m.rng.choice([0xFF, 0x1FF, 0x100, 0, 3, 7, 0xFE])
    ctx.args[:6] = [rng.randrange(0, 8), rng.choice([1, 2, 4, 8, 0, 3, 0x10]), g1, g2, rng.choice([0, 0x3F, 0x3F, 0, 5]), rng.choice([0, 0x3F, 0x3F, 0, 5])]


def border_join(ctx):
    """JoinBorderNodes(g): the map table words around the cell, the side flags and the node positions."""
    rng = ctx.rng
    g = ctx.hscratch(0x250)
    _rnd(ctx, g, 0x250)
    mc = rng.randrange(0x100, 0x180)
    ctx.w16(g + 2, mc)
    ctx.w16(g + 0x210, rng.choice([0, 1, 4, 8, 8, 0x108, 0x20]))
    ctx.w32(g + 0x244, _nodes(ctx))
    offs = [1, 0xFFFF, 0x80, 0xFF80]
    for k in range(4):
        ctx.w16(ctx.sym['GraphNeighbourOffsets'] + 2 * k, offs[k] if rng.random() < 0.8 else rng.getrandbits(16))
    ctx.w32(0x80010000 + 4 * mc, rng.getrandbits(16))
    ctx.w16(0x80010002 + 4 * mc, (rng.getrandbits(12) << 4) | rng.choice([0xF, 0, 5, rng.getrandbits(4)]))
    for d in (1, -1, 0x80, -0x80):
        w = ((rng.getrandbits(12) << 4) | rng.choice([0, 3, 7, 0xF, 1])) if rng.random() > 0.2 else rng.choice([0, 7, 0xF])
        ctx.w32(0x80010000 + 4 * (mc + d), w)
    ctx.args[0] = g


def spawn(ctx):
    """CreateEnemyFromChunk(list, world, idx): a world object with 0x24 byte enemy records."""
    rng = ctx.rng
    world = ctx.sym['WorldObjects'] + MAPOBJ * rng.randrange(0, 8)
    recs = ctx.hscratch(36 * 8)
    _rnd(ctx, recs, 36 * 8)
    n = rng.choice([0, 1, 3, 8])
    ctx.w16(world + 0x212, n)
    ctx.w32(world + 0x238, recs)
    ctx.w16(world + 2, rng.choice([0, 5, 0x81, -1, 0x7FFF, rng.randrange(-0x8000, 0x8000), 0x100]))
    for i in range(8):
        r = recs + 36 * i
        ctx.w16(r + 0x16, rng.choice([0, 2, 4, 6, 0xFFFF, rng.getrandbits(16)]))
        ctx.w8(r + 9, rng.choice([0, 0x7F, 0x80, 0xFF]))
        ctx.w16(r + 4, rng.getrandbits(16))
        ctx.w16(r + 6, rng.getrandbits(16))
        ctx.w8(r + 0xA, rng.getrandbits(8))
    slot = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x100)
    extra = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    _rnd(ctx, obj, 0x100)
    ctx.w32(slot + 0x38, obj)
    ctx.rets['IsInMissionProgressWindow'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000])
    ctx.rets['AllocFileSlot'] = lambda m: m.rng.choice([0, slot, slot, slot])
    ctx.rets['ReleaseFirstActiveActor'] = lambda m: m.rng.choice([0, extra, extra])
    ctx.rets['MapCommandCodeToValue'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['GetObjectRecordAtPos'] = lambda m: m.rng.choice([0, 0x80100000, 0x80100000])
    ctx.rets['GetModelEntry'] = lambda m: m.rng.getrandbits(32)
    ctx.args[:3] = [rng.choice([0, ctx.hscratch(16)]), rng.choice([world, world, world, 0]), rng.choice([0, 0, 1, 2, 3, 7, 8, 0xFFFF])]


def load_enemies(ctx):
    """LoadEnemyData(): the sub file, the world objects with their enemy records and the allocator are stubs / data."""
    rng = ctx.rng
    base = ctx.hscratch(0x9800 + 0x2000)
    _rnd(ctx, base + 0x9800, 0x2000)
    ctx.w32(ctx.sym['LevelDataBase'], base)
    nw = rng.choice([0, 1, 3, 8])
    ctx.w16(ctx.sym['WorldObjectCount'], nw)
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 0x10, 0x11, 3, 0x1A, 0x12, 7, 7]))
    for w in range(8):
        m = ctx.sym['WorldObjects'] + MAPOBJ * w
        cnt = rng.choice([0, 1, 2, 5])
        recs = ctx.hscratch(36 * 6)
        _rnd(ctx, recs, 36 * 6)
        for i in range(6):
            ctx.w8(recs + 36 * i + 0x1A, rng.randrange(0, 6))
        ctx.w16(m + 4, rng.choice([0, 0, 0, 1]))
        ctx.w16(m + 0x212, cnt)
        ctx.w32(m + 0x238, recs)
    dst = ctx.hscratch(210 * 40)
    _rnd(ctx, dst, 210 * 40)
    ctx.w32(ctx.sym['EnemyRecordTable'], rng.getrandbits(32))
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0x100, 0x2800, 0x1234, 0x100, 0x2801, 0])
    ctx.rets['LoadSubFile'] = lambda m: m.rng.choice([0, 0, 0, 0, 1])
    ctx.rets['AllocMemory'] = lambda m: m.rng.choice([dst, dst, dst, dst, 0])


SETUPS = {
    'TurnObjectTowards': turn_towards,
    'WalkAlongPathState': walk_state,
    'PlayAnimationState': state_obj_anim,
    'PlayAnimationOnceState': state_obj_anim16,
    'PlayAnimationOnceStateAlt': state_obj_anim16,
    'EnemyTurnState': state_obj,
    'EnemyTurnAnim5State': state_obj,
    'EnemyTurnAnim6State': state_obj,
    'WanderState': wander_state,
    'EnemyAnim4State': state_obj,
    'AttackAnimationState': state_obj_anim,
    'WalkToPlayerState': state_obj_anim,
    'StalkPlayerState': stalk_state,
    'FindGraphNodeAt': node_find,
    'JoinNodeWithNeighbourGraph': node_join,
    'JoinBorderNodes': border_join,
    'CreateEnemyFromChunk': spawn,
    'LoadEnemyData': load_enemies,
    'AddToByteList': list_set,
    'FindInByteList': list_set,
    'FreeEnemyTable': table_free,
}
for _n in ('WalkPathSide0Mode0State', 'WalkPathSide1Mode0State', 'WalkPathSide2Mode0State', 'WalkPathSide3Mode0State', 'WalkPathSide0Mode1State', 'WalkPathSide1Mode1State', 'WalkPathSide2Mode1State',
           'WalkPathSide3Mode1State', 'AttackOnSightState', 'EnemyGetHitState', 'EnemyTurnStateThunk', 'EnemyStunnedState', 'EnemyHitReactionState', 'FinishAtOnceState',
           'FinishAtOnceState2', 'FinishAtOnceState3', 'PlayAnim1EState', 'PlayAnim1FState', 'PlayAnim20State', 'PlayAnim21State', 'PlayAnim22State',
           'FinishAtOnceState4', 'PlayAnim6State', 'EnemyAnim15CState', 'NextStateFromHalfword68', 'FaceThePlayerState', 'RandomAnimState', 'NextStateKeepWord88',
           'EnemyAnim1FState', 'EnemyGetHitStateVariant', 'TurnThenAnim45State', 'TurnThenAnim46State', 'TurnThenStoredAnimState', 'PlayAnim154OnceStateA', 'PlayAnim154OnceStateB',
           'PlayAnim154OnceStateC', 'PlayAnim154OnceStateD', 'WalkToPlayerAnim0State', 'WalkToPlayerAnim1State', 'TurnThenAnim2State', 'PlayAnim134OnceState', 'PlayAnim104Or7CState',
           'PlayAnim105Or7DState'):
    SETUPS[_n] = state_obj
for _a in range(0x432C, 0x456C, 0x24):
    SETUPS['func_800C%X' % _a] = state_obj


def hit_react(ctx):
    """EnemyHitReaction(from, slot, src, anim, power): the attacker class (flags high byte) picks the branch."""
    rng = ctx.rng
    _globals(ctx)
    obj, data = _obj(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w32(slot + 0x38, obj)
    from_ = ctx.hscratch(0xA0)
    _rnd(ctx, from_, 0xA0)
    for off in (0x18, 0x1A, 0x1C):
        ctx.w16(from_ + off, rng.choice([0, 0x40, 0x80, 0x81, 0xFF80, 0xFF7F, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    src = ctx.hscratch(0x40)
    so = ctx.hscratch(0x100)
    _rnd(ctx, src, 0x40)
    _rnd(ctx, so, 0x100)
    ctx.w32(src + 0x38, so)
    ctx.w16(src + 0x36, rng.choice([0x500, 0x100, 0x900, 0x300, 0x100, 0x500]) | rng.getrandbits(8))
    ctx.w16(data + 0x18, rng.choice([0, 5, 100, rng.getrandbits(16)]))
    ctx.w16(data + 0x1A, rng.randrange(0, 8))
    _zstack(ctx)
    ctx.rets['IsSlotEnemyType37'] = lambda m: m.rng.choice([0, 1, 1, 0x10001])
    ctx.rets['IsEnemyType21Or22'] = lambda m: m.rng.choice([0, 1, 1])
    ctx.rets['IsEnemyRecordMarkNot27'] = lambda m: m.rng.choice([0, 1, 1])
    ctx.rets['IsBossType'] = lambda m: m.rng.choice([0, 0, 1])
    ctx.rets['CountRepeatedMoves'] = lambda m: m.rng.choice([0, 3, 4, 5, 0x80, 0xFF])
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetKindRecordHalfword'] = lambda m: m.rng.getrandbits(16)

    def vecout(m):                  # GetDistance3DExact(a, b, &v): three differences into v
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<3i', *[m.rng.randrange(-4096, 4096) for _ in range(3)]))
        return 0
    ctx.rets['GetDistance3DExact'] = vecout

    def rotout(m):                  # RotateVectorByAngles(rot, in, &out): three halfwords
        m.uc.mem_write(m.reg(6) & 0x1fffffff, struct.pack('<3h', *[m.rng.choice([0, 0x80, -0x80, 0x100, -300, m.rng.randrange(-3000, 3000)]) for _ in range(3)]))
        return 0
    ctx.rets['RotateVectorByAngles'] = rotout
    ctx.args[:5] = [rng.choice([from_, from_, from_, 0]), slot, rng.choice([src, src, 0]),
                    rng.choice([0xED, 5, 0, 0x1234]), 0]
    ctx.args.extend([0] * (6 - len(ctx.args)))
    ctx.args[4] = rng.choice([0, 9, 10, 50, 100, 200, rng.getrandbits(16)])


SETUPS['EnemyHitReaction'] = hit_react
STACK_ARGS['GetDistance3DExact'] = {2: 0}
STACK_ARGS['RotateVectorByAngles'] = {0: 6, 1: 0, 2: 0}
STACK_ARGS['NormalizeAndClampVector'] = {0: 12}
