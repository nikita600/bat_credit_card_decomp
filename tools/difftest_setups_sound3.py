"""difftest setups for src/reimpl/text_8003FF00.c, part 3: sound system start/stop and requests.

Merged into SETUPS / STACK_ARGS by difftest_setups_sound2.py.
"""
from difftest_setups_sound2 import _chans, _sfx_on


def music_gate(ctx):
    """UpdateMusic: sound on/off, the stopping flag and a music state that plays or not."""
    rng = ctx.rng
    _sfx_on(ctx)
    ptr = ctx.scratch(0x20)
    ctx.w32(ptr + 8, rng.choice([0, 0, 1, 6]))
    ctx.w32(ctx.sym['CurrentMusicState'], rng.choice([0, ptr, ptr]))
    ctx.w16(ctx.sym['MusicStopping'], rng.choice([0, 1, 1, 2, rng.getrandbits(16)]))


def frame_update(ctx):
    """UpdateSound: ticks per frame and the tick counter."""
    rng = ctx.rng
    _sfx_on(ctx)
    ctx.w8(ctx.sym['D_800D28B1'], rng.choice([0, 1, 2, 3, 0xFF, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['VoiceTickCounter'], rng.choice([0, 5, 0xFFFFFFF0, rng.getrandbits(32)]))


def chan_reset(ctx):
    """FreeAllChannels: channels in any state; the music pointer and the stopping flag are set."""
    rng = ctx.rng
    _chans(ctx, 0.7)
    ctx.w16(ctx.sym['MusicStopping'], rng.choice([0, 1, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['CurrentMusicState'], rng.getrandbits(32))


def sound_start(ctx):
    """StartSoundSystem: the flags before, the sound handles (all get -1)."""
    rng = ctx.rng
    ctx.w16(ctx.sym['SfxFlags'], rng.getrandbits(16))
    for i in range(24):
        ctx.w32(ctx.sym['SfxHandles'] + 4 * i, rng.getrandbits(32))


def sound_stop(ctx):
    """ShutdownSoundSystem: sound on or off, banks loaded or not."""
    rng = ctx.rng
    _sfx_on(ctx)
    for i in range(24):
        ctx.w32(ctx.sym['SfxHandles'] + 4 * i, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.getrandbits(20)]))


def source_sound(ctx):
    """PlaySoundFromSource: an object with or without an info byte, any offset."""
    rng = ctx.rng
    src, info = ctx.scratch(0x40), ctx.scratch(4)
    ctx.w8(info, rng.getrandbits(8))
    ctx.w32(src + 0x3C, rng.choice([0, info, info]))
    ctx.args[0] = src
    ctx.args[1] = rng.choice([0, 1, 5, 0xFFFFFFFF, 0x1000, rng.getrandbits(32)])


def stop_sound(ctx):
    """StopSound: channels playing a few different sounds, one of them is stopped."""
    rng = ctx.rng
    _sfx_on(ctx)
    _chans(ctx, 0.7)
    base = ctx.sym['SoundChannels']
    for i in range(24):
        ctx.w16(base + 0x18 * i + 0x12, rng.randrange(4))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 0xFFFF, rng.randrange(4) | (rng.getrandbits(16) << 16)])


def sound_request(ctx):
    """HandleSoundRequest: a request (byte 2 = 0x45 stops) and a holder whose trigger position is zero or not."""
    rng = ctx.rng
    req = ctx.scratch(4)
    ctx.w8(req + 1, rng.getrandbits(8))
    ctx.w8(req + 2, rng.choice([0x45, 0x45, 0x44, 0, rng.getrandbits(8)]))
    holder, trig = ctx.scratch(0x40), ctx.scratch(0x20)
    ctx.w32(holder + 0x38, trig)
    for k in (0x14, 0x18, 0x1C):
        ctx.w32(trig + k, rng.choice([0, 0, 0, 1, rng.getrandbits(32)]))
    ctx.args[0], ctx.args[1] = req, holder


def _play_cmd_content(uc, v):
    """SndCmd handed to PlaySoundCommand by the callers in this file: the fields they set (pan only for the flat ops)."""
    raw = bytes(uc.mem_read(v & 0x1fffffff, 0x18))
    op = int.from_bytes(raw[0:4], 'little')
    positioned = op in (2, 3, 4, 5, 10)          # the position is only read by these ops, the pan only by the others
    return raw[0:4] + (raw[4:8] if positioned else b'') + raw[8:0xC] + (b'' if positioned else raw[0xC:0xE]) + raw[0xE:0x14]


SETUPS = {
    'UpdateMusic': music_gate, 'UpdateSound': frame_update, 'FreeAllChannels': chan_reset,
    'StartSoundSystem': sound_start, 'ShutdownSoundSystem': sound_stop, 'PlaySoundFromSource': source_sound,
    'StopSound': stop_sound, 'HandleSoundRequest': sound_request,
}

STACK_ARGS = {
    'PlaySoundCommand': {0: _play_cmd_content},
    'PlaySoundAtPosition': {0: 12},
}


from difftest_setups_sound4 import SETUPS as _S4, STACK_ARGS as _A4    # noqa: E402
SETUPS.update(_S4)
STACK_ARGS.update(_A4)
