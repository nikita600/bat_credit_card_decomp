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
    base = ctx.sym['SoundChannels']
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
    """StopSourceSounds / StopSourceSoundInSlot / StopSourceSound / StopAllSourceSounds: (pos, sound, slot, all) in any arity."""
    rng = ctx.rng
    _sfx_on(ctx)
    pos = _source_chans(ctx)
    vals = [pos, rng.choice([0xFFFFFFFF, 0xFFFF, 0, 1, 2, 3, 0x10001]), _slot(ctx), rng.choice([0, 1, 2, 0x10000, 0x10001])]
    for i in range(len(ctx.args)):
        ctx.args[i] = vals[i]


def _chan_writer(ctx):
    """PlaySoundCommand gives the command the channel it got (offset 0x14)."""
    def put(m):
        _put(m, m.reg(4) + 0x14, '<h', m.rng.choice([-1, -1, m.rng.randrange(24)]))
        return 0
    ctx.rets['PlaySoundCommand'] = put


def play_at(ctx):
    """PlaySoundAtSource: (pos, sound|0x400, slot, plain)."""
    rng = ctx.rng
    _sfx_on(ctx)
    _chan_writer(ctx)
    ctx.args[0] = ctx.scratch(12)
    ctx.args[1] = rng.choice([0, 0x41, 0x400, 0x441, 0x3FF, 0xFFFF, rng.getrandbits(16)])
    ctx.args[2] = _slot(ctx)
    ctx.args[3] = rng.choice([0, 1, 2, 0x10000])


def pause_all(ctx):
    """PauseSound / ResumeSound: sound flags, channels, a music state."""
    rng = ctx.rng
    ctx.w16(ctx.sym['SfxFlags'], rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    _chans(ctx, 0.7)
    base = ctx.sym['SoundChannels']
    for i in range(24):
        ctx.w16(base + 0x18 * i + 0x16, rng.choice([0, 8, 1, 9, rng.getrandbits(16)]))
    ptr = ctx.scratch(0x20)
    ctx.w32(ctx.sym['CurrentMusicState'], rng.choice([0, ptr]))


def sound_arg(ctx):
    """PlaySoundFlat / PlayEffectSound13 family: any sound number."""
    rng = ctx.rng
    for i in range(len(ctx.args)):
        ctx.args[i] = rng.choice([0, 1, 0x14, 0x3A, 0x400, 0x401, 0xFFFF, rng.getrandbits(16), rng.getrandbits(32)])
    if ctx.args:
        ctx.args[0] = ctx.scratch(12) if 'pos' in ctx.__dict__ else ctx.args[0]


def play_pos(ctx):
    """PlaySoundAtPosition / PlaySoundWithPitchSpread / PlayEffectSound3B...: (pos, sound[, pitch, spread])."""
    rng = ctx.rng
    ctx.args[0] = ctx.scratch(12)
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 0x3B, 0x13, 0x400, 0x41, 0x7FF, 0xFFFF, rng.getrandbits(16)])
    if len(ctx.args) > 2:
        ctx.args[2] = rng.choice([0, 5, 0xFFFFFFFF, 0x7FFF, rng.getrandbits(32)])
    if len(ctx.args) > 3:
        ctx.args[3] = rng.choice([0, 1, 0x64, 0xC8, 0x10000, rng.getrandbits(16)])
    ctx.rets['GetSoundEntryFlag2'] = lambda m: m.rng.choice([0, 1, 4, 0x10000])
    ctx.rets['GetSoundEntryPitch'] = lambda m: m.rng.choice([0, 0x1000, 0xFFFF8000, m.rng.getrandbits(16)])


def object_sound(ctx):
    """PlayObjectSoundByKind: (pos, object with type and info pointers, kind)."""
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
    """StartObjectLoopSound: (object, kind); the sound player stub gives the channel slot."""
    rng = ctx.rng
    ctx.args[0] = _object(ctx)
    ctx.args[1] = rng.choice([0, 1, 2, 3, 4, 0xFFFF, 0x10000, rng.getrandbits(8)])

    def play(m):                                  # PlaySoundAtSource(obj, sound, &slot, plain)
        _put(m, m.reg(6), '<h', m.rng.choice([-1, 0, m.rng.randrange(24)]))
        return 0
    ctx.rets['PlaySoundAtSource'] = play


def object_frame(ctx):
    """UpdateObjectLoopSound: an object, the scene info and the helpers that measure distance and visibility."""
    rng = ctx.rng
    ctx.args[0] = _object(ctx)
    scene, info = ctx.scratch(0x40), ctx.scratch(0x60)
    ctx.w32(info + 0x4C, rng.choice([0, 1]))
    ctx.w32(scene + 0x38, info)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    for k in (0, 4, 8):
        ctx.w32(ctx.sym['RenderCameraPosition'] + k, rng.getrandbits(16))
    ctx.rets['ApproxDistance2D'] = lambda m: m.rng.choice([0, 0x1BFF, 0x1C00, 0x2BFF, 0x2C00, 0x2C01, 0x5000, m.rng.getrandbits(16)])
    ctx.rets['GetObjectVisibility'] = lambda m: m.rng.choice([0, 0x100, 1, 0xFF])
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 0x40, 1, m.rng.getrandbits(16)])
    ctx.rets['StartObjectLoopSound'] = lambda m: m.rng.choice([0xFFFF, 0, m.rng.randrange(24)])
    ctx.rets['GetSoundEntryPitch'] = lambda m: m.rng.choice([0, 0x1000, 0xFFFF8000, m.rng.getrandbits(16)])


SETUPS = {
    'StopSourceSounds': stop_source, 'StopSourceSoundInSlot': stop_source, 'StopSourceSound': stop_source, 'StopAllSourceSounds': stop_source,
    'PlaySoundAtSource': play_at, 'PauseSound': pause_all, 'ResumeSound': pause_all, 'PlaySoundFlat': sound_arg,
    'PlaySoundAtPosition': play_pos, 'PlaySoundWithPitchSpread': play_pos, 'PlayEffectSound3B': play_pos, 'PlayEffectSound3A': play_pos,
    'PlayEffectSound3C': play_pos, 'PlayRandomSoundOfThree': play_pos, 'PlayRandomSoundFromTable': play_pos, 'PlayEffectSound13': play_pos,
    'PlayObjectSoundByKind': object_sound, 'StartObjectLoopSound': object_loop, 'UpdateObjectLoopSound': object_frame,
}

STACK_ARGS = {
    'PlaySoundAtSource': {2: 0},             # the slot (on the caller's stack) is written by the stub
}


from difftest_setups_sound5 import SETUPS as _S5, STACK_ARGS as _A5    # noqa: E402
SETUPS.update(_S5)
STACK_ARGS.update(_A5)
