"""difftest setups for the command queue interpreters RunPlayerCommandQueue / RunActorCommandQueue (src/reimpl/text_80028E08.c).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""

CMDS = [0x00, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x17, 0x18, 0x19, 0x1F, 0x20, 0x21, 0x40, 0x44, 0x45,
        0xCF, 0xD0, 0xD1, 0xD2, 0xD7, 0xD8, 0xDF, 0xE0, 0xE3, 0xE7, 0xE8, 0xEF, 0xF0, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFF]


def _objects(ctx):
    """An object whose +0x38/+0x68 state block holds three queued commands, plus info block (+0x64) and position."""
    rng = ctx.rng
    state = ctx.scratch(0x1200)
    info = ctx.scratch(0x80)
    obj = ctx.scratch(0x100)
    pos = ctx.scratch(0x40)
    for k in range(3):
        ctx.w8(state + 0x11BC + k, rng.choice(CMDS) if rng.random() < 0.9 else rng.getrandbits(8))
    ctx.w16(state, rng.getrandbits(16))
    for off in (0x1108, 0x110C, 0x1110, 0x1148, 0x114C, 0x1150):
        ctx.w32(state + off, rng.choice([0, 0, 0, 1, rng.getrandbits(32)]))
    ctx.w8(info + 0x27, rng.randrange(0, 8))
    for k in range(8):
        ctx.w8(info + 0x38 + k, rng.choice([0, 1, 1, rng.getrandbits(8)]))
    ctx.w32(obj + 0x38, state)
    ctx.w32(obj + 0x64, info)
    ctx.w32(obj + 0x68, state)
    ctx.w32(obj + 0x58, rng.choice([0, 1, 0x200, 0x201, rng.getrandbits(32)]))
    ctx.w16(obj + 0x86, rng.getrandbits(16))
    ctx.w8(obj + 0x65, rng.getrandbits(8))
    ctx.w16(pos + 0x12, rng.choice([0, 0x400, 0xC00, 0xFFF, rng.getrandbits(16)]))
    ctx.args[:] = [rng.getrandbits(32), obj, pos]
    ent = ctx.scratch(0x30)
    ctx.w16(ent + 2, rng.getrandbits(16))
    ctx.rets['GetModelEntry'] = lambda m: ent
    node = ctx.scratch(0x20)
    ctx.rets['SpawnProjectile'] = lambda m: m.rng.choice([0, node])
    ctx.rets['GetEnemyRecordValue'] = lambda m: m.rng.choice([0xFF, 0x19, 0x1A, 0x1234, 0, 5])


def model_lists(ctx):
    """FreeModelLists(): ModelIndexLists (the model index lists) is handed to FreeMemory and cleared."""
    ctx.w32(ctx.sym['ModelIndexLists'], ctx.rng.choice([0x800A0000, ctx.rng.getrandbits(32) | 0x80000000, 0]))


SETUPS = {
    'FreeModelLists': model_lists,
    'RunPlayerCommandQueue': _objects,
    'RunActorCommandQueue': _objects,
}
STACK_ARGS = {}
