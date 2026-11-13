"""difftest setups for src/reimpl/text_8003FF00.c, part 4: sound requests of the game objects.

Merged into SETUPS / STACK_ARGS by difftest_setups_sound3.py.
"""
import struct

from difftest_setups_sound2 import _chans, _sfx_on, _put


def _source_chans(ctx):
    """Channels, some of them started by the source `pos` (3D, flag 4); returns pos."""
    rng = ctx.rng
    pos = ctx.scratch(12)
    _chans(ctx, 0.8)
    base = ctx.sym['D_80080630']
    for i in range(24):
        a = base + 0x18 * i
        if rng.random() < 0.5:
            ctx.w32(a + 4, pos)
        ctx.w16(a + 0x12, rng.randrange(4))
        ctx.w16(a + 0x16, rng.choice([0, 4, 6, 8, 0xC, rng.getrandbits(16)]))
    return pos


def _slot(ctx, chance_null=0.4):
    rng = ctx.rng
    if rng.random() < chance_null:
        return 0
    s = ctx.scratch(4)
    ctx.w16(s, rng.choice([0xFFFF, 0xFFFF, rng.randrange(24)]))
    return s


def stop_source(ctx):
    """func_80041CE8 / func_80041DF8 / func_80041E20 / func_80041E4C: (pos, sound, slot, all) in any arity."""
    rng = ctx.rng
    _sfx_on(ctx)
    pos = _source_chans(ctx)
    vals = [pos, rng.choice([0xFFFFFFFF, 0xFFFF, 0, 1, 2, 3, 0x10001]), _slot(ctx), rng.choice([0, 1, 2, 0x10000, 0x10001])]
    for i in range(len(ctx.args)):
        ctx.args[i] = vals[i]


def _chan_writer(ctx):
    """func_80041220 gives the command the channel it got (offset 0x14)."""
    def put(m):
        _put(m, m.reg(4) + 0x14, '<h', m.rng.choice([-1, -1, m.rng.randrange(24)]))
        return 0
    ctx.rets['func_80041220'] = put


def play_at(ctx):
    """func_80041E74: (pos, sound|0x400, slot, plain)."""
    rng = ctx.rng
    _sfx_on(ctx)
    _chan_writer(ctx)
    ctx.args[0] = ctx.scratch(12)
    ctx.args[1] = rng.choice([0, 0x41, 0x400, 0x441, 0x3FF, 0xFFFF, rng.getrandbits(16)])
    ctx.args[2] = _slot(ctx)
    ctx.args[3] = rng.choice([0, 1, 2, 0x10000])


def pause_all(ctx):
    """func_80041F98 / func_80042028: sound flags, channels, a music state."""
    rng = ctx.rng
    ctx.w16(ctx.sym['Sfx_Flags'], rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    _chans(ctx, 0.7)
    base = ctx.sym['D_80080630']
    for i in range(24):
        ctx.w16(base + 0x18 * i + 0x16, rng.choice([0, 8, 1, 9, rng.getrandbits(16)]))
    ptr = ctx.scratch(0x20)
    ctx.w32(ctx.sym['D_80080878'], rng.choice([0, ptr]))


def sound_arg(ctx):
    """func_8004209C / func_800424BC family: any sound number."""
    rng = ctx.rng
    for i in range(len(ctx.args)):
        ctx.args[i] = rng.choice([0, 1, 0x14, 0x3A, 0x400, 0x401, 0xFFFF, rng.getrandbits(16), rng.getrandbits(32)])
    if ctx.args:
        ctx.args[0] = ctx.scratch(12) if 'pos' in ctx.__dict__ else ctx.args[0]


def play_pos(ctx):
    """func_800420E4 / func_8004215C / func_8004226C...: (pos, sound[, pitch, spread])."""
    rng = ctx.rng
    ctx.args[0] = ctx.scratch(12)
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 0x3B, 0x13, 0x400, 0x41, 0x7FF, 0xFFFF, rng.getrandbits(16)])
    if len(ctx.args) > 2:
        ctx.args[2] = rng.choice([0, 5, 0xFFFFFFFF, 0x7FFF, rng.getrandbits(32)])
    if len(ctx.args) > 3:
        ctx.args[3] = rng.choice([0, 1, 0x64, 0xC8, 0x10000, rng.getrandbits(16)])
    ctx.rets['func_8003FBF8'] = lambda m: m.rng.choice([0, 1, 4, 0x10000])
    ctx.rets['func_8003FC38'] = lambda m: m.rng.choice([0, 0x1000, 0xFFFF8000, m.rng.getrandbits(16)])


def object_sound(ctx):
    """func_800423C4: (pos, object with type and info pointers, kind)."""
    rng = ctx.rng
    obj, typ, info = ctx.scratch(0x40), ctx.scratch(0x10), ctx.scratch(4)
    ctx.w8(typ + 8, rng.choice([0x59, 0x5A, 0x5B, 0x63, 0x64, rng.getrandbits(8)]))
    ctx.w8(info, rng.choice([0, 4, 8, 0x3C, rng.getrandbits(8)]))
    ctx.w32(obj + 0x34, typ)
    ctx.w32(obj + 0x38, rng.choice([0, info, info]))
    ctx.args[0], ctx.args[1] = ctx.scratch(12), obj
    ctx.args[2] = rng.choice([0, 1, 2, 3, 0x10001, 0x10002])


def _object(ctx):
    rng = ctx.rng
    obj, info = ctx.scratch(0x130), ctx.scratch(4)
    ctx.w8(info, rng.choice([0, 4, 8, 0x3C, rng.getrandbits(8)]))
    ctx.w32(obj + 0x34, rng.choice([0, info, info]))
    ctx.w16(obj + 0x116, rng.choice([0, 0x40, 0x40, rng.getrandbits(16)]))
    ctx.w16(obj + 0x46, rng.choice([0xFFFF, 0xFFFF, rng.randrange(24)]))
    ctx.w32(obj + 0x124, rng.choice([0, 0x1000, 0xFFFFF000, rng.getrandbits(32)]))
    ctx.w32(obj, rng.getrandbits(16))
    ctx.w32(obj + 8, rng.getrandbits(16))
    return obj


def object_loop(ctx):
    """func_80042508: (object, kind); the sound player stub gives the channel slot."""
    rng = ctx.rng
    ctx.args[0] = _object(ctx)
    ctx.args[1] = rng.choice([0, 1, 2, 3, 4, 0xFFFF, 0x10000, rng.getrandbits(8)])

    def play(m):                                  # func_80041E74(obj, sound, &slot, plain)
        _put(m, m.reg(6), '<h', m.rng.choice([-1, 0, m.rng.randrange(24)]))
        return 0
    ctx.rets['func_80041E74'] = play


def object_frame(ctx):
    """func_800425C0: an object, the scene info and the helpers that measure distance and visibility."""
    rng = ctx.rng
    ctx.args[0] = _object(ctx)
    scene, info = ctx.scratch(0x40), ctx.scratch(0x60)
    ctx.w32(info + 0x4C, rng.choice([0, 1]))
    ctx.w32(scene + 0x38, info)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    for k in (0, 4, 8):
        ctx.w32(ctx.sym['D_800721E8'] + k, rng.getrandbits(16))
    ctx.rets['func_8002DDE8'] = lambda m: m.rng.choice([0, 0x1BFF, 0x1C00, 0x2BFF, 0x2C00, 0x2C01, 0x5000, m.rng.getrandbits(16)])
    ctx.rets['func_800B282C'] = lambda m: m.rng.choice([0, 0x100, 1, 0xFF])
    ctx.rets['func_8004F924'] = lambda m: m.rng.choice([0, 0x40, 1, m.rng.getrandbits(16)])
    ctx.rets['func_80042508'] = lambda m: m.rng.choice([0xFFFF, 0, m.rng.randrange(24)])
    ctx.rets['func_8003FC38'] = lambda m: m.rng.choice([0, 0x1000, 0xFFFF8000, m.rng.getrandbits(16)])


SETUPS = {
    'func_80041CE8': stop_source, 'func_80041DF8': stop_source, 'func_80041E20': stop_source, 'func_80041E4C': stop_source,
    'func_80041E74': play_at, 'func_80041F98': pause_all, 'func_80042028': pause_all, 'func_8004209C': sound_arg,
    'func_800420E4': play_pos, 'func_8004215C': play_pos, 'func_8004226C': play_pos, 'func_80042294': play_pos,
    'func_800422BC': play_pos, 'func_800422E4': play_pos, 'func_80042354': play_pos, 'func_800424BC': play_pos,
    'func_800423C4': object_sound, 'func_80042508': object_loop, 'func_800425C0': object_frame,
}

STACK_ARGS = {
    'func_80041E74': {2: 0},             # the slot (on the caller's stack) is written by the stub
}


from difftest_setups_sound5 import SETUPS as _S5, STACK_ARGS as _A5    # noqa: E402
SETUPS.update(_S5)
STACK_ARGS.update(_A5)
