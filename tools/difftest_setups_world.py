"""difftest setups for src/reimpl/text_80031BF0.c (the world code after source/core/map.c).

Merged into SETUPS / STACK_ARGS by difftest_setups.py. The map world (objects, units, contexts) comes from
difftest_setups._map_world.
"""


def _world(ctx):
    from difftest_setups import _map_world
    return _map_world(ctx)


def _signed_arg(rng):
    return rng.choice([0, 1, 7, 0x7F, 0x80, 0xFFFF, 0x8000, -1, -8, rng.randrange(-300, 300), rng.getrandbits(32)]) & 0xFFFFFFFF


def world_plain(ctx):
    """Functions that only read the world tables."""
    _world(ctx)
    for o in range(8):
        ctx.w16(ctx.sym['WorldObjects'] + 0x6A8 * o + 8, ctx.rng.choice([0, 1, 1, 2, 0x100, ctx.rng.getrandbits(16)]))


def world_units(ctx):
    """LinkUnitContexts: contexts with and without entries."""
    ctxs, slot, req = _world(ctx)
    rng = ctx.rng
    for c in ctxs:
        ctx.w16(c + 0xBE, rng.choice([0, 0, 1, 3, rng.getrandbits(16)]))


def world_queue(ctx):
    """QueueOverlayCallbackSlot / QueueMapBlockSlots: the file slot functions hand out a slot (or nothing)."""
    ctxs, slot, req = _world(ctx)
    rng = ctx.rng
    ctx.w32(ctx.sym['MapUpdateQueue'], rng.getrandbits(32))
    ctx.rets['StartCellLoad'] = lambda m: m.rng.choice([0, 0, slot, slot + 4])
    for i in range(len(ctx.args)):
        ctx.args[i] = _signed_arg(rng)


def start_pos(ctx):
    """GetLevelStartPos(type, out)."""
    rng = ctx.rng
    for name in ('StartPosX', 'StartPosZ', 'DefaultStartX', 'DefaultStartZ'):
        ctx.w32(ctx.sym[name], rng.choice([0, 0, 1, 5, 0x7FFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['SavedStartRot'], rng.getrandbits(16))
    ctx.w16(ctx.sym['DefaultStartRot'], rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 0x10, 0x11, 0x12, 0xF, 1, 0x40, rng.getrandbits(16) | (rng.getrandbits(16) << 16)])
    if rng.random() < 0.5:
        ctx.args[0] = (ctx.args[0] & 0xFFFF) | (rng.getrandbits(16) << 16)
    ctx.args[1] = ctx.scratch(16)


def start_pos_set(ctx):
    """RememberLevelStartPos(type, obj): an object whose record holds the marker words (0x43 / 0x32..0x33) or not."""
    rng = ctx.rng
    obj, rec = ctx.scratch(0x40), ctx.scratch(0x20)
    ctx.w32(obj + 0x38, rec)
    first = rng.choice([0x43 << 15, 0x43 << 15, 0x42 << 15, rng.getrandbits(32)])
    if first & 0x80000000 == 0 and rng.random() < 0.5:
        first |= rng.getrandbits(15)
    ctx.w32(rec, first)
    ctx.w32(rec + 8, (rng.choice([0x32, 0x33, 0x31, 0x34, rng.getrandbits(17)]) << 15) | rng.getrandbits(15))
    ctx.w16(rec + 0x12, rng.getrandbits(16))
    for name in ('StartPosX', 'StartPosZ'):
        ctx.w32(ctx.sym[name], rng.getrandbits(32))
    ctx.w16(ctx.sym['SavedStartRot'], rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 0x10, 0x11, 0x12, 0xF, 1, rng.getrandbits(16) | (rng.getrandbits(16) << 16)])
    ctx.args[1] = 0 if rng.random() < 0.08 else obj


def level_index(ctx):
    """GetLevelDataWord(id) / GetLevelStartWorldPos(id, out) / GetCurrentLevelStartWorldPos(out): the level index in CurrentLevelId."""
    rng = ctx.rng
    ctx.w16(ctx.sym['CurrentLevelId'], rng.choice([0xFF, 0xFF, 0, 1, 2, 3, 4, 5, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 0xFF, 0xFF, rng.randrange(0, 0x40)])      # larger ids read the code that is being compared
    if rng.random() < 0.5:
        ctx.args[0] = (ctx.args[0] & 0xFFFF) | (rng.getrandbits(16) << 16)
    if len(ctx.args) > 1:
        ctx.args[1] = ctx.scratch(16)


def level_data(ctx):
    """GetLevelDataWord(id): ids of the real level table (0x38 places); larger ids read memory behind the table."""
    rng = ctx.rng
    ctx.w16(ctx.sym['CurrentLevelId'], rng.choice([0xFF, 0xFF, 0, 1, 2, 3, 4, 5, rng.getrandbits(16)]))
    ctx.args[0] = rng.randrange(0, 0x38)
    if rng.random() < 0.5:
        ctx.args[0] = (ctx.args[0] & 0xFFFF) | (rng.getrandbits(16) << 16)


def level_current(ctx):
    """GetCurrentLevelDataWord(): only CurrentLevelId matters."""
    ctx.w16(ctx.sym['CurrentLevelId'], ctx.rng.choice([0xFF, 0xFF, 0, 1, 2, 3, 4, 5, ctx.rng.getrandbits(16)]))


def level_index_out(ctx):
    level_index(ctx)
    ctx.args[0] = ctx.scratch(16)        # GetCurrentLevelStartWorldPos(out)


SETUPS = {
    'AgeMapObjects': world_plain,
    'QueueOverlayCallbackSlot': world_queue,
    'QueueMapBlockSlots': world_queue,
    'LinkUnitContexts': world_units,
    'GetLevelStartPos': start_pos,
    'RememberLevelStartPos': start_pos_set,
    'SumVisibleObjectBufferSizes': world_plain,
    'GetLevelDataWord': level_data,
    'GetCurrentLevelDataWord': level_current,
    'GetLevelStartWorldPos': level_index,
    'GetCurrentLevelStartWorldPos': level_index_out,
}

STACK_ARGS = {}

from difftest_setups_world2 import SETUPS as _W2, STACK_ARGS as _W2S    # noqa: E402
SETUPS.update(_W2)
STACK_ARGS.update(_W2S)
