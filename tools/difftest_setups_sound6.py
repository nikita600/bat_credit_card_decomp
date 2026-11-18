"""difftest setups for src/reimpl/text_8003FF00.c, part 6: the music state machine RunMusicStateMachine.

Merged into SETUPS / STACK_ARGS by difftest_setups_sound5.py.
"""
from difftest_setups_sound2 import _chans, _sfx_on, _put


def music_player(ctx):
    """RunMusicStateMachine: a music state in each of its states, with channels and the helper stubs of the envelope."""
    rng = ctx.rng
    _sfx_on(ctx, 0.9)
    _chans(ctx, 0.7)
    base = ctx.sym['SoundChannels']
    for i in range(24):
        a = base + 0x18 * i
        ctx.w16(a + 0xC, rng.choice([0, 0x63, 0x64, 0x65, 0x80, 0x81, 0x82, 0x83, rng.getrandbits(16)]))      # volume
        ctx.w16(a + 0x10, rng.choice([0, 0x64, 0x65, 0x66, 0x82, 0x83, 0x84, 0x400, 0x2000, rng.getrandbits(16)]))    # pitch
    music = ctx.scratch(0x20)
    ctx.w32(music, rng.choice([0, 2, 8, 0x20, 0x28, 0x4, 0x41, rng.getrandbits(8)]))
    ctx.w32(music + 4, rng.choice([0, 1, 2]))
    ctx.w32(music + 8, rng.choice([0, 1, 2, 3, 4, 5, 5, 5, 6, 6, 7, 0xFFFFFFFF, 100]))
    ctx.w16(music + 0xC, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.w16(music + 0xE, rng.choice([0, 1]))
    ctx.w16(music + 0x10, rng.getrandbits(16))
    ctx.w16(music + 0x12, rng.choice([0, 0x100, 0x1FE0, 0x1FFF, 0x2000, 0x2001, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(music + 0x14, rng.randrange(24))
    ctx.w16(music + 0x16, rng.choice([0xFFFF, rng.randrange(24), rng.randrange(24)]))
    ctx.w16(music + 0x18, rng.getrandbits(16))
    ctx.w32(ctx.sym['CurrentMusicState'], music)
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0, 2, 9, 5, 2, 9]))
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 0x40, 0x40, 0x80, rng.getrandbits(32)]))

    def sound_cmd(m):                             # PlaySoundCommand(cmd) gives the command its channel
        _put(m, m.reg(4) + 0x14, '<h', m.rng.choice([-1, m.rng.randrange(24), m.rng.randrange(24)]))
        return 0

    def tweak_level(m):                           # StepEnvelopeLevel / UpdateEnvelope move the level of the music
        _put(m, m.reg(4) + 0x12, '<H', m.rng.choice([0, 0x100, 0x15D, 0x15E, 0x3E7, 0x3E8, 0x1F40, 0x1F41, 0x2000,
                                                      m.rng.getrandbits(16)]))
        return 0

    ctx.rets['PlaySoundCommand'] = sound_cmd
    ctx.rets['StepEnvelopeLevel'] = tweak_level
    ctx.rets['UpdateEnvelope'] = tweak_level
    ctx.rets['GetSoundEntryVolume'] = lambda m: m.rng.choice([0, 0x80, 0xFFFF8000, m.rng.getrandbits(16)])


SETUPS = {'RunMusicStateMachine': music_player}
STACK_ARGS = {}


from difftest_setups_sound7 import SETUPS as _S7, STACK_ARGS as _A7    # noqa: E402
SETUPS.update(_S7)
STACK_ARGS.update(_A7)
