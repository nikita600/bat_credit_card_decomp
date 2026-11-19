"""difftest setups for src/reimpl/text_8003FF00.c, part 5: the per frame channel update.

Merged into SETUPS / STACK_ARGS by difftest_setups_sound4.py.
"""
from difftest_setups_sound2 import _sfx_on, _put


def channel_update(ctx):
    """UpdateChannels: 24 channels in all ops and flag states; the helpers it calls give plausible results."""
    rng = ctx.rng
    _sfx_on(ctx)
    base = ctx.sym['SoundChannels']
    for i in range(24):
        a = base + 0x18 * i
        ctx.w32(a, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 11, 0xFF, rng.getrandbits(32)]))
        ctx.w32(a + 4, ctx.scratch(12))
        ctx.w32(a + 8, rng.choice([0xFFFFFFFF, rng.getrandbits(16)]))
        ctx.w16(a + 0xC, rng.choice([0, 0x1000, rng.getrandbits(16)]))
        ctx.w16(a + 0xE, rng.getrandbits(16))
        ctx.w16(a + 0x14, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
        ctx.w16(a + 0x16, rng.choice([0, 1, 8, 9, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['MasterVolumeSetting'], rng.choice([0, 0x1000, rng.getrandbits(16)]))

    def volpan(m):                                # ComputeSoundVolumePan(pos, &volume, &pan)
        _put(m, m.reg(5), '<H', m.rng.choice([0, 0x1000, m.rng.getrandbits(16)]))
        _put(m, m.reg(6), '<h', m.rng.choice([-0x1000, 0, 0x1000, m.rng.randrange(-0x1000, 0x1001)]))
        return m.rng.getrandbits(32)

    ctx.rets['ComputeSoundVolumePan'] = volpan
    ctx.rets['GetReverbOption'] = lambda m: m.rng.choice([0, 1, 1, 2])
    ctx.rets['IsVoicePlaying'] = lambda m: m.rng.choice([0, 1, 1])


SETUPS = {'UpdateChannels': channel_update}
STACK_ARGS = {}


from difftest_setups_sound6 import SETUPS as _S6, STACK_ARGS as _A6    # noqa: E402
SETUPS.update(_S6)
STACK_ARGS.update(_A6)
