"""difftest setups for the sound system (src/reimpl/text_8003EC60.c): voice slots, sound records, menus.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""


_state = {'skip_addr': False}      # StartSpu selects the sample address (mask bit 0x80) without setting it


def sound_init(ctx):
    """StartSpu: the voice attributes it hands to the SPU have a mask bit for the sample address but no address."""
    _state['skip_addr'] = True


def _voice_world(ctx):
    """The sound system tables (voice slots, sound records, tick counter, generation counter) in plausible states."""
    _state['skip_addr'] = False
    rng = ctx.rng
    slots, recs = ctx.sym['VoiceSlots'], ctx.sym['SoundBankEntries']
    for v in range(24):
        a = slots + 12 * v
        ctx.w16(a, rng.choice([0, 0, 0xFFFF, 1, 2, 5, rng.getrandbits(16)]))        # time left
        ctx.w16(a + 2, rng.choice([0, 1, 2, 3, 5, 0xFFFF, rng.getrandbits(16)]))   # priority
        ctx.w16(a + 4, rng.randrange(8))                                            # sound
        ctx.w16(a + 6, rng.randrange(1, 4))                                         # generation
        ctx.w16(a + 8, rng.getrandbits(16))
        ctx.w16(a + 10, rng.getrandbits(16))
    for s in range(8):
        a = recs + 32 * s
        ctx.w32(a, rng.getrandbits(32))
        ctx.w16(a + 4, rng.choice([0, 1, 2, 3, 0xFFFF, rng.getrandbits(16)]))      # priority
        ctx.w16(a + 6, rng.choice([0, 1, 100, rng.getrandbits(16)]))               # length
        ctx.w16(a + 8, rng.choice([0, 0x1000, 0x3FFF, rng.getrandbits(15)]))       # volume
        ctx.w16(a + 10, rng.choice([0, 1, 0x1000, 0x2000, rng.getrandbits(14)]))   # pitch
        ctx.w16(a + 12, rng.getrandbits(3))                                         # flags: 1 keep, 2 fixed, 4 endless
        ctx.w16(a + 14, rng.randrange(24))                                          # voice used last
        for k in range(16, 32, 2):
            ctx.w16(a + k, rng.getrandbits(16))
    ctx.w16(ctx.sym['NextGeneration'], rng.choice([1, 2, 7, 0xFFFE, 0xFFFF, 0]))
    ctx.w32(ctx.sym['VoiceTickCounter'], rng.choice([0, 1, 3, 100, 0xFFFF, 0xFFFFFFF0]))
    ctx.rets['SpuGetKeyStatus'] = lambda m: m.rng.choice([0, 1, 2, 3, 3])


def voice_handle(ctx):
    """Handle based functions (SetVoiceVolumePan / F4F8 / F55C / F5C0 / F6C8): a handle that is fresh or stale."""
    rng = ctx.rng
    _voice_world(ctx)
    v = rng.choice([rng.randrange(24)] * 6 + [rng.randrange(256)])
    gen = rng.randrange(1, 4)
    ctx.w16(ctx.sym['VoiceSlots'] + 12 * v + 6, gen if rng.random() < 0.75 else gen + 1)
    ctx.args[0] = (gen << 8) | v
    for i in range(1, len(ctx.args)):
        ctx.args[i] = rng.choice([0, 1, 0x1000, 0x3FFF, 0x7FFF, 100, 0xFFFFFF00, rng.getrandbits(16), rng.getrandbits(32)])
    if len(ctx.args) == 3:        # volume, pan
        ctx.args[2] = rng.choice([0, 0, 100, -100 & 0xFFFFFFFF, 0x4000, -0x4000 & 0xFFFFFFFF, 0x7FFF, rng.getrandbits(32)])


def voice_play(ctx):
    """StartVoiceSound / PlayVoiceSound: a play request for one of the sounds."""
    rng = ctx.rng
    _voice_world(ctx)
    c = ctx.scratch(0x14)
    ctx.w32(c, rng.randrange(8))
    ctx.w32(c + 4, rng.choice([0xFFFFFFFF, 0, 0x1000, 0x3FFF, rng.getrandbits(15), 0xFFFFFF00]))
    ctx.w32(c + 8, rng.choice([0, 0, 100, -100 & 0xFFFFFFFF, 0x4000, -0x4000 & 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(c + 12, rng.choice([0xFFFFFFFF, 0, 1, 0x1000, rng.randrange(1, 0x2000), 0xFFFFFF00, rng.getrandbits(32)]))
    ctx.w32(c + 16, rng.choice([0, 1, 5]))
    ctx.args[0] = c
    if rng.random() < 0.5:        # the sound is still on the voice it used last
        snd = ctx.r32(c)
        v = ctx.r32(ctx.sym['SoundBankEntries'] + 32 * snd + 12) >> 16
        ctx.w16(ctx.sym['VoiceSlots'] + 12 * v + 4, snd)
    ctx.args[1] = rng.choice([0xFFFFFFFF, rng.randrange(24), rng.randrange(24), 0xFFFF, 3, 0, rng.getrandbits(16)])


def voice_find(ctx):
    """PickVoice: voice range inside the 24 voices, priorities and key states."""
    rng = ctx.rng
    _voice_world(ctx)
    frm = rng.choice([0, 0, 0, rng.randrange(25)])
    to = rng.choice([24, 24, rng.randrange(frm, 25)])
    ctx.args[0], ctx.args[1] = frm, to
    ctx.args[2] = rng.choice([0, 1, 2, 3, 5, 0xFFFF, rng.getrandbits(16), rng.getrandbits(32)])
    if rng.random() < 0.6:        # all voices busy and none ended: the steal-by-priority part is reached
        ctx.rets['SpuGetKeyStatus'] = lambda m: m.rng.choice([1, 3])
        slots = ctx.sym['VoiceSlots']
        for v in range(24):
            ctx.w16(slots + 12 * v, rng.choice([1, 2, 5, 0xFFFF, rng.getrandbits(16) | 1]))
            ctx.w16(slots + 12 * v + 2, rng.choice([1, 2, 3, ctx.args[2] & 0xFFFF, ctx.args[2] & 0xFFFF]))


def voice_tick(ctx):
    """UpdateVoices: voices aging by the elapsed ticks, key states."""
    _voice_world(ctx)


def reverb_set(ctx):
    """ApplyReverbSettings: new reverb settings, the mode the same as the current one or not."""
    rng = ctx.rng
    attr = ctx.sym['LastReverbAttr']
    cfg = ctx.scratch(0x14)
    mode = rng.choice([0, 1, 5, 9, rng.getrandbits(32)])
    ctx.w32(attr + 4, mode if rng.random() < 0.5 else rng.getrandbits(32))
    for k in range(0, 0x14, 4):
        ctx.w32(cfg + k, rng.getrandbits(32))
    ctx.w32(cfg + 4, mode)
    ctx.args[0] = cfg


def sfx_bank(ctx):
    """LoadSoundBank: a sound bank with a few entries (0 fields for the default modes), SPU memory that is sometimes full."""
    rng = ctx.rng
    count = rng.choice([0, 1, 2, 3, 5, 8])
    b = ctx.hscratch(8 + 0x38 * count + 64)
    ctx.w32(b, count)
    ctx.w32(b + 4, rng.choice([0, 1, 63, 64, 65, 1000]))
    for i in range(count):
        for k in range(0, 0x38, 4):
            ctx.w32(b + 8 + 0x38 * i + k, rng.choice([0, 0, 1, 2, 3, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.args[0] = rng.choice([0, 1, 5, 0xF0, 0xFC, 0xFD, 0xFE, 0x100, 0x101, rng.randrange(0xF8)])
    ctx.args[1] = b
    ctx.args[2] = rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0x1000, rng.getrandbits(20)])
    ctx.rets['SpuMalloc'] = lambda m: 0xFFFFFFFF if m.rng.random() < 0.25 else m.rng.randrange(0x1000, 0x70000)


def _menu(ctx, items=True):
    rng = ctx.rng
    m = ctx.scratch(0x20)
    count = rng.choice([0, 1, 2, 3, 4]) if items else 0
    it = ctx.scratch(0x1C * 5)
    for i in range(count):
        a = it + 0x1C * i
        ctx.w16(a, rng.choice([0, 1, 1, 1, 3, 5, 0xFFFF, rng.getrandbits(16)]))
        ctx.w32(a + 0xC, ctx.cb('MenuItemFn') if rng.random() < 0.6 else 0)
        ctx.w32(a + 0x10, ctx.cb('MenuItemDrawFn') if rng.random() < 0.6 else 0)
    ctx.w32(m + 4, it)
    ctx.w16(m + 8, count)
    ctx.w16(m + 0xA, ((rng.randrange(-1, 5) & 0xFF) << 8) | rng.getrandbits(8))
    ctx.w32(m + 0xC, ctx.cb('MenuFn') if rng.random() < 0.6 else 0)
    ctx.w32(m + 0x10, ctx.cb('MenuFn') if rng.random() < 0.6 else 0)
    ctx.w16(m + 0x14, rng.getrandbits(16))
    ctx.w16(m + 0x1A, rng.getrandbits(16))
    ctx.w16(m + 0x1C, rng.getrandbits(16))
    return m


def menu_select(ctx):
    """SetCurrentMenu: a menu (or none) becomes the current one."""
    ctx.args[0] = 0 if ctx.rng.random() < 0.2 else _menu(ctx, False)
    ctx.w32(ctx.sym['CurrentMenu'], ctx.rng.choice([0, ctx.args[0], _menu(ctx, False)]))


def menu_draw(ctx):
    """DrawMenu: draw a menu given or the current one, at a position or the default one (-1)."""
    rng = ctx.rng
    cur = _menu(ctx) if rng.random() < 0.7 else 0
    ctx.w32(ctx.sym['CurrentMenu'], cur)
    ctx.args[0] = rng.choice([0, 0, _menu(ctx), cur])
    ctx.args[1] = rng.choice([0xFFFFFFFF, 0xFFFF, 0, 50, rng.getrandbits(16), rng.getrandbits(32)])
    ctx.args[2] = rng.choice([0xFFFFFFFF, 0xFFFF, 0, 60, rng.getrandbits(16), rng.getrandbits(32)])


def _voice_attr_content(uc, v):
    """SpuVoiceAttr: only the fields selected by `mask` are meaningful (the rest is stack garbage)."""
    raw = bytes(uc.mem_read(v & 0x1fffffff, 0x3A))
    mask = int.from_bytes(raw[4:8], 'little')
    out = raw[0:8]
    if mask & 0x3: out += raw[8:12]
    if mask & 0x10: out += raw[0x14:0x16]
    if mask & 0x80 and not _state['skip_addr']: out += raw[0x1C:0x20]
    if mask & 0x100: out += raw[0x24:0x28]
    if mask & 0x200: out += raw[0x28:0x2C]
    if mask & 0x400: out += raw[0x2C:0x30]
    for bit, off in ((0x800, 0x30), (0x1000, 0x32), (0x2000, 0x34), (0x4000, 0x36), (0x8000, 0x38)):
        if mask & bit: out += raw[off:off + 2]
    return out


def _common_attr_content(uc, v):
    raw = bytes(uc.mem_read(v & 0x1fffffff, 0x28))
    mask = int.from_bytes(raw[0:4], 'little')
    out = raw[0:4]
    if mask & 0x3: out += raw[4:8]
    if mask & 0xC0: out += raw[0x10:0x14]
    if mask & 0x100: out += raw[0x14:0x18]
    if mask & 0x200: out += raw[0x18:0x1C]
    return out


def _reverb_attr_content(uc, v):
    raw = bytes(uc.mem_read(v & 0x1fffffff, 0x14))
    mask = int.from_bytes(raw[0:4], 'little')
    out = raw[0:4]
    if mask & 1: out += raw[4:8]
    if mask & 0x6: out += raw[8:12]
    if mask & 0x8: out += raw[12:16]
    if mask & 0x10: out += raw[16:20]
    return out


def _env_pair(ctx):
    """An envelope state and its parameters in scratch RAM; returns (state, params)."""
    rng = ctx.rng
    e, p = ctx.scratch(0x14), ctx.scratch(0x10)
    ctx.w32(e, rng.choice([0, 1, 2, 4, 8, 0x40, 0x41, 5, 0xFF, rng.getrandbits(8)]))
    ctx.w16(e + 0xC, rng.choice([0, 1, 2, 3, 4, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(e + 0x10, rng.getrandbits(16))
    ctx.w16(e + 0x12, rng.choice([0, 1, 100, 0x7FFF, 0xFFFF, rng.getrandbits(16)]))
    for k in range(0, 0x10, 2):
        ctx.w16(p + k, rng.choice([0, 1, 2, 0x10, 0x100, 0x7FFF, 0xFFFF, rng.getrandbits(16), rng.getrandbits(16)]))
    lvl, fa, fc = ctx.r32(e + 0x10) >> 16, ctx.r32(p + 8) >> 16, ctx.r32(p + 0xC) & 0xFFFF
    for prob, off, val in ((0.4, 6, (lvl + fa) & 0xFFFF), (0.2, 2, (lvl - fc) & 0xFFFF),
                           (0.1, 2, (lvl - ((fc * 3) >> 1)) & 0xFFFF), (0.1, 2, (lvl - (fc >> 2)) & 0xFFFF),
                           (0.1, 6, (((lvl + (fa >> 2)) & 0xFFFF) << 2) & 0xFFFF)):
        if rng.random() < prob:             # land exactly on a limit of the phase
            ctx.w16(p + off, val)
    return e, p


def env_two(ctx):
    """GetEnvelopeUpperBound / GetEnvelopeLowerBound / StepEnvelopeLevel / UpdateEnvelope: (state, params)."""
    ctx.args[0], ctx.args[1] = _env_pair(ctx)


def env_limit(ctx):
    """StepEnvelopeAttack / StepEnvelopeDecay / StepEnvelopeReleaseFull / StepEnvelopeReleaseSoft: (state, params, limit)."""
    rng = ctx.rng
    ctx.args[0], ctx.args[1] = _env_pair(ctx)
    ctx.args[2] = rng.choice([0, 1, 100, 0x7FFF, 0xFFFF, rng.getrandbits(16), rng.getrandbits(32)])


def env_step(ctx):
    """StepEnvelopeRelease: (state, params, limit, step)."""
    rng = ctx.rng
    env_limit(ctx)
    ctx.args[3] = rng.choice([0, 1, 0x1000, 0x10000, 0xFFFFFFFF, rng.getrandbits(32)])


def sound_chan(ctx):
    """UpdateChannelVoice / SetChannelPitch: one channel (in scratch RAM)."""
    rng = ctx.rng
    c = ctx.scratch(0x18)
    ctx.w32(c + 8, rng.getrandbits(32))
    ctx.w16(c + 0xC, rng.getrandbits(16))
    ctx.w16(c + 0xE, rng.getrandbits(16))
    ctx.w16(c + 0x10, rng.getrandbits(16))
    ctx.w32(ctx.sym['SoundVolumeSetting'] + 2, rng.choice([0, 0x1000, 0x2000, rng.getrandbits(16)]) & 0xFFFF)
    ctx.args[0] = c


def sound_chans(ctx):
    """SetChannelVolumeScale: the 24 channels, active or not, some of them left alone (flag 8)."""
    rng = ctx.rng
    base = ctx.sym['SoundChannels']
    for i in range(24):
        a = base + 0x18 * i
        ctx.w32(a, rng.choice([0, 1, 1, rng.getrandbits(32)]))
        ctx.w32(a + 8, rng.getrandbits(32))
        ctx.w16(a + 0xC, rng.getrandbits(16))
        ctx.w16(a + 0xE, rng.getrandbits(16))
        ctx.w16(a + 0x16, rng.choice([0, 8, 1, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 0x1000, 0x2000, rng.getrandbits(16), rng.getrandbits(32)])


def sfx_release(ctx):
    """FreeSfxBank: sound loading on or off, a bank handle or -1."""
    rng = ctx.rng
    ctx.w16(ctx.sym['SfxFlags'], rng.choice([0, 1, 1, 3, 0xFFFE]))
    idx = rng.randrange(4)
    ctx.w32(ctx.sym['SfxHandles'] + 4 * idx, rng.choice([0xFFFFFFFF, rng.getrandbits(20)]))
    if ctx.args:
        ctx.args[0] = idx | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def sfx_release3(ctx):
    """FreeLevelSfxBank (takes no argument): bank 3."""
    sfx_release(ctx)
    ctx.w32(ctx.sym['SfxHandles'] + 12, ctx.rng.choice([0xFFFFFFFF, ctx.rng.getrandbits(20)]))


def sound_config(ctx):
    """LoadLevelSoundConfig: the level kind, the game state bytes that choose the name."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 2, 9, 1, 5, 10, 15, 16, 17, 18, 0xFF, 0x1FF, rng.getrandbits(8), rng.getrandbits(16)])
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.choice([0, 1, 2]) | (rng.getrandbits(6) << 2))      # mode 3 leaves the buffer undefined
    ctx.w32(ctx.sym['MapFlags'], rng.getrandbits(32))


SETUPS = {
    'GetEnvelopeUpperBound': env_two, 'GetEnvelopeLowerBound': env_two, 'StepEnvelopeLevel': env_two, 'UpdateEnvelope': env_two,
    'StepEnvelopeAttack': env_limit, 'StepEnvelopeDecay': env_limit, 'StepEnvelopeReleaseFull': env_limit, 'StepEnvelopeReleaseSoft': env_limit,
    'StepEnvelopeRelease': env_step, 'UpdateChannelVoice': sound_chan, 'SetChannelPitch': sound_chan, 'SetChannelVolumeScale': sound_chans,
    'FreeSfxBank': sfx_release, 'FreeLevelSfxBank': sfx_release3, 'LoadLevelSoundConfig': sound_config,
    'SetVoiceVolumePan': voice_handle, 'SetVoicePitch': voice_handle, 'StopVoice': voice_handle,
    'IsVoicePlaying': voice_handle, 'SetVoiceReverb': voice_handle,
    'StartVoiceSound': voice_play, 'PlayVoiceSound': voice_play, 'PickVoice': voice_find, 'UpdateVoices': voice_tick,
    'ApplyReverbSettings': reverb_set, 'StartSpu': sound_init, 'LoadSoundBank': sfx_bank, 'SetCurrentMenu': menu_select, 'DrawMenu': menu_draw,
}

STACK_ARGS = {
    'SpuSetVoiceAttr': {0: _voice_attr_content}, 'SpuSetKeyOnWithAttr': {0: _voice_attr_content},
    'SpuSetCommonAttr': {0: _common_attr_content}, 'SpuSetReverbModeParam': {0: _reverb_attr_content},
    'MenuItemDrawFn': {0: 2, 1: 2},      # the x / y shorts on the caller's stack
}


from difftest_setups_sound2 import SETUPS as _S2, STACK_ARGS as _A2    # noqa: E402
SETUPS.update(_S2)
STACK_ARGS.update(_A2)
