"""difftest setups for src/reimpl/text_8003FF00.c, part 2: positioned sounds, channels, music state.

Merged into SETUPS / STACK_ARGS by difftest_setups_sound.py.
"""
import struct


_state = {'op10': False}


def _put(m, addr, fmt, *vals):
    m.uc.mem_write(addr & 0x1fffffff, struct.pack(fmt, *vals))


def _chans(ctx, active_chance=0.5):
    """The 24 sound channels: free or used, with a voice handle or -1."""
    rng = ctx.rng
    base = ctx.sym['SoundChannels']
    for i in range(24):
        a = base + 0x18 * i
        ctx.w32(a, rng.choice([0, 1, 2, 5, 9, 10]) if rng.random() < active_chance else 0)
        ctx.w32(a + 4, rng.getrandbits(32))
        ctx.w32(a + 8, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, rng.getrandbits(16)]))
        for k in (0xC, 0xE, 0x10, 0x12, 0x14, 0x16):
            ctx.w16(a + k, rng.getrandbits(16))


def _sfx_on(ctx, chance=0.85):
    ctx.w16(ctx.sym['SfxFlags'], 1 if ctx.rng.random() < chance else 0)


def music_state(ctx):
    """StopMusic / ClearMusicState: the music player state (or none) and its three channel slots."""
    rng = ctx.rng
    _sfx_on(ctx)
    _chans(ctx)
    ptr = ctx.scratch(0x20)
    ctx.w32(ptr + 8, rng.choice([0, 1, 2, 5, 6]))
    for k in (0x14, 0x16, 0x18):
        ctx.w16(ptr + k, rng.choice([0xFFFF, 0xFFFF, rng.randrange(24)]))
    ctx.w32(ctx.sym['CurrentMusicState'], rng.choice([0, ptr, ptr, ptr]))
    ctx.w16(ctx.sym['MusicStopping'], rng.getrandbits(16))


def free_channel(ctx):
    """FindFreeChannel: the channels in use or free."""
    _chans(ctx, ctx.rng.choice([0.0, 0.5, 0.9, 1.0]))


def release_cmd(ctx):
    """ReleaseSoundChannels: release one channel (op 6), everything (op 8) or nothing (other ops)."""
    rng = ctx.rng
    _sfx_on(ctx)
    _chans(ctx, 0.7)
    cmd = ctx.scratch(0x20)
    ctx.w32(cmd, rng.choice([6, 6, 8, 8, 1, 7, 9, 0, rng.getrandbits(8)]))
    ctx.w16(cmd + 0x14, rng.choice([0xFFFF, rng.randrange(24), rng.randrange(24)]))
    ctx.w32(ctx.sym['CurrentMusicState'], 0)           # keeps StopMusic (stubbed in the music test) out of the way
    ctx.args[0] = cmd


def reverb_cmd(ctx):
    """SoundWantsReverb: the reverb request bits of a command."""
    rng = ctx.rng
    cmd = ctx.scratch(0x20)
    ctx.w16(cmd + 0x12, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.args[0] = cmd


def wave_angle(ctx):
    """AngleToVector: any angle, the output vector in scratch RAM."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 0x400, 0xFFF, 0x1000, 0xFC00, rng.getrandbits(16), rng.getrandbits(32)])
    ctx.args[1] = ctx.scratch(8)


def _points(ctx, spread=0x3000):
    """Two world positions (x, y, z words) close enough to meet both the near and the far cases."""
    rng = ctx.rng
    a, b = ctx.scratch(12), ctx.scratch(12)
    for p in (a, b):
        for k in (0, 4, 8):
            ctx.w32(p + k, rng.choice([0, rng.randrange(-spread, spread), rng.randrange(-0x100, 0x100),
                                       rng.randrange(-0x40000, 0x40000)]))
    return a, b


def distance(ctx):
    """GetPlaneDistance: two positions, the direction output; SquareRoot0 gives plausible roots."""
    rng = ctx.rng
    a, b = _points(ctx)
    ctx.args[0], ctx.args[1], ctx.args[2] = a, b, ctx.scratch(8)
    if rng.random() < 0.35:        # exactly on the limit of the squaring shortcut (|d| = 0x2C00 / 0x2C01)
        for k in (0, 8):
            if rng.random() < 0.6:
                ctx.w32(a + k, 0)
                ctx.w32(b + k, rng.choice([0x2C00, -0x2C00, 0x2C01, -0x2C01, 0x2BFF]) & 0xFFFFFFFF)
    ctx.rets['SquareRoot0'] = lambda m: m.rng.choice([0, 0xFFFFFFFF, 1, 0x100, 0x2C00, 0x1000]) if m.rng.random() < 0.3 \
        else m.rng.randrange(1, 0x20000)


def volume_pan(ctx):
    """ComputeSoundVolumePan: a position, the camera and the distance/direction helpers (stubs that write their results)."""
    rng = ctx.rng
    pos = ctx.scratch(12)
    ctx.args[0], ctx.args[1], ctx.args[2] = pos, ctx.scratch(4), ctx.scratch(4)
    ctx.w16(ctx.sym['MinChannelVolume'], rng.choice([0, 0x100, 0x1000, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['CameraAngle'], rng.getrandbits(16))

    shared = {}

    def pick(m):
        return m.rng.choice([-0x1000, 0, 0x1000, m.rng.randrange(-0x1000, 0x1001)])

    def view(m):                                  # AngleToVector(angle, out)
        if m.rng.random() < 0.2:
            shared['v'] = (-1, 0, 0)              # with dir (4095, 0, 0): the dot product is -4095
            shared['d'] = (4095, 0, 0)
        else:
            shared['v'] = (pick(m), 0, pick(m))
            shared['d'] = (pick(m), 0, pick(m))
        _put(m, m.reg(5), '<hhh', *shared['v'])
        return 0

    def dist(m):                                  # GetPlaneDistance(from, to, dir)
        _put(m, m.reg(6), '<hhh', *shared['d'])
        return m.rng.choice([0, 0xFFFFFFFF, 0x100, 0x1FF, 0x200, 0x2C00, 0x2C01, 0x5000, m.rng.randrange(0x3000)])

    ctx.rets['AngleToVector'] = view
    ctx.rets['GetPlaneDistance'] = dist


def play_cmd(ctx):
    """PlaySoundCommand: a sound command of any op; the helpers it calls are stubs that give plausible results."""
    rng = ctx.rng
    _sfx_on(ctx)
    cmd = ctx.scratch(0x20)
    pos = ctx.scratch(12)
    op = rng.choice([1, 2, 3, 4, 5, 6, 7, 8, 9, 9, 10, 10, 0, 11, rng.getrandbits(8)])
    ctx.w32(cmd, op)
    _state['op10'] = op == 10          # op 10 leaves volume and pan of the voice request undefined
    ctx.w32(cmd + 4, pos)
    ctx.w16(cmd + 8, rng.getrandbits(16))
    ctx.w16(cmd + 0xA, rng.choice([0xFFFF, 0xFFFF, 0, 0x1000, 0x3FFF, rng.getrandbits(16)]))
    ctx.w16(cmd + 0xC, rng.getrandbits(16))
    ctx.w16(cmd + 0xE, rng.getrandbits(16))
    ctx.w16(cmd + 0x10, rng.getrandbits(16))
    ctx.w16(cmd + 0x12, rng.getrandbits(16))
    ctx.w16(ctx.sym['MasterVolumeSetting'], rng.choice([0, 0x1000, 0x2000, rng.getrandbits(16)]))
    _chans(ctx, 0.5)
    ctx.args[0] = cmd

    def free(m):
        return 0xFFFF if m.rng.random() < 0.15 else m.rng.randrange(24)

    def volpan(m):                                # ComputeSoundVolumePan(pos, &volume, &pan)
        _put(m, m.reg(5), '<H', m.rng.choice([0, 0x1000, m.rng.getrandbits(16)]))
        _put(m, m.reg(6), '<h', m.rng.choice([-0x1000, 0, 0x1000, m.rng.randrange(-0x1000, 0x1001)]))
        return m.rng.getrandbits(32)

    ctx.rets['FindFreeChannel'] = free
    ctx.rets['ComputeSoundVolumePan'] = volpan
    ctx.rets['PlayVoiceSound'] = lambda m: 0xFFFFFFFF if m.rng.random() < 0.2 else m.rng.getrandbits(16)
    ctx.rets['SoundWantsReverb'] = lambda m: m.rng.choice([0, 1, 1])
    ctx.rets['GetSoundEntryVolume'] = lambda m: m.rng.getrandbits(32)


def _snd_cmd_content(uc, v):
    """SndCmd handed to ReleaseSoundChannels by StopMusic: the op and, for op 6, the channel."""
    raw = bytes(uc.mem_read(v & 0x1fffffff, 0x18))
    return raw[0:4] + (raw[0x14:0x16] if int.from_bytes(raw[0:4], 'little') == 6 else b'')


def byte_cursor(ctx):
    """ReadBigEndianS16: a cursor (pointer to a pointer) into readable data, so that the read cannot fault half way."""
    rng = ctx.rng
    cur, data = ctx.scratch(4), ctx.scratch(16)
    for k in range(0, 16, 4):
        ctx.w32(data + k, rng.getrandbits(32))
    ctx.w32(cur, data + rng.randrange(8))
    ctx.args[0] = cur


SETUPS = {
    'ReadBigEndianS16': byte_cursor,
    'StopMusic': music_state, 'ClearMusicState': music_state, 'FindFreeChannel': free_channel,
    'ReleaseSoundChannels': release_cmd, 'SoundWantsReverb': reverb_cmd, 'AngleToVector': wave_angle,
    'GetPlaneDistance': distance, 'ComputeSoundVolumePan': volume_pan, 'PlaySoundCommand': play_cmd,
}

def _voice_ctx_content(uc, v):
    """VoiceCtx handed to PlayVoiceSound: volume and pan are undefined for op 10."""
    raw = bytes(uc.mem_read(v & 0x1fffffff, 20))
    return raw[0:4] + raw[12:20] if _state['op10'] else raw


STACK_ARGS = {
    'ReleaseSoundChannels': {0: _snd_cmd_content},
    'PlayVoiceSound': {0: _voice_ctx_content},
    'ComputeSoundVolumePan': {1: 0, 2: 0},       # outputs, written by the stub
    'AngleToVector': {1: 0},
    'GetPlaneDistance': {2: 0},
}


from difftest_setups_sound3 import SETUPS as _S3, STACK_ARGS as _A3    # noqa: E402
SETUPS.update(_S3)
STACK_ARGS.update(_A3)
