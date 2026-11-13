"""difftest setups for src/reimpl/text_8003FF00.c, part 7: the CD audio layer (func_80042754 .. func_80042F70).

Merged into SETUPS / STACK_ARGS by difftest_setups_sound6.py.
"""
from difftest_setups_sound2 import _put


def _ret16(m, rng_choices=(0, 1, 0x10000, 0x10001, 2)):
    return m.rng.choice(rng_choices)


def cd_common(ctx):
    """The CD audio globals in plausible and edge states, and stub results that reach both outcomes."""
    rng = ctx.rng
    s = ctx.sym
    start = rng.choice([-1, -1, 0, 0x1000, rng.randrange(0, 0x100000)])
    ctx.w32(s['D_8006A0F4'], start)
    ctx.w32(s['D_8006A0F8'], rng.choice([-1, start, start + 1, start - 1, start + rng.randrange(0, 0x400), rng.getrandbits(32)]))
    ea = rng.choice([0, 0x80, 0x100, 0x7F, 0x81, 0xFF80, 0x3C0, rng.getrandbits(16)])
    ec = rng.choice([ea, (ea + 0x80) & 0xFFFF, (ea - 0x80) & 0xFFFF, (ea + 0x40) & 0xFFFF, (ea - 0x40) & 0xFFFF,
                     0, rng.getrandbits(16)])
    ctx.w16(s['D_8006A0EA'], ea)
    ctx.w16(s['D_8006A0EC'], ec)
    ctx.w16(s['D_8006A0E8'], rng.choice([0, 1, 0x100, 0x1000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(s['D_8006A0EE'], rng.choice([0, 0x2000, 0x4000, 0x8000, 0x2001, 0x4005, 0x8001, 0x6000, rng.getrandbits(16)]))
    ctx.w16(s['D_80069F1C'], rng.choice([0, 1]))
    ctx.w32(s['D_80069F18'], rng.getrandbits(32))
    ctx.w16(s['Sfx_Flags'], rng.choice([0, 1, 4, 5, rng.getrandbits(16)]))
    ctx.w8(s['D_800D28C7'], rng.getrandbits(8))
    for i in range(2):
        ctx.w32(s['D_80082A50'] + 8 * i, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1, 2, rng.getrandbits(32)]))
        ctx.w32(s['D_80082A50'] + 8 * i + 4, rng.getrandbits(32))

    ctx.rets['func_8004FC48'] = _ret16
    ctx.rets['Asset_LoadFromCD'] = lambda m: _ret16(m, (0, 0, 1, 0x10000, 0x10001))
    ctx.rets['Asset_Search'] = lambda m: _ret16(m, (0, 1, 1, 0x10000, 0x10001))
    ctx.rets['func_80045560'] = lambda m: m.rng.choice([-1, 0, 1, 5])
    ctx.rets['CdPosToInt'] = lambda m: m.rng.randrange(0, 0x100000)
    ctx.rets['CdMode'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['func_80043030'] = lambda m: m.rng.choice([0, 1, 0x100, 0x1000, 0xFFFF, m.rng.getrandbits(16)])
    ctx.rets['func_80045CC4'] = lambda m: m.rng.getrandbits(32)

    def int_to_pos(m):
        _put(m, m.reg(5), '<I', m.reg(4) & 0xFFFFFFFF)
        return m.reg(5)
    ctx.rets['CdIntToPos'] = int_to_pos


def cd_track(ctx):
    cd_common(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 3, ctx.rng.getrandbits(16), ctx.rng.getrandbits(32)])


def cd_xa(ctx):
    """func_8004286C: the entry is one of the asset table or the XA file, the table of XA assets points to it."""
    cd_common(ctx)
    rng = ctx.rng
    table = ctx.sym['D_80061CB0']
    n = rng.randrange(0, 40)
    entry = table + 20 * n
    ctx.args[0] = rng.choice([entry, ctx.sym['D_800625FC'], table + 20 * rng.randrange(0, 40)])
    for i in range(13):
        a = ctx.sym['D_800629A8'] + 4 * i
        ctx.w16(a, rng.choice([n, rng.randrange(0, 40), n]) if rng.random() < 0.25 else rng.randrange(0, 40))
        ctx.w16(a + 2, rng.choice([0, 1, 2, 0xFFFE, 0xFFFF, rng.getrandbits(16)]))
    e = ctx.args[0]
    ctx.w32(e + 4, rng.choice([0, 0x800, 0x10000, rng.getrandbits(32)]))
    ctx.w32(e + 0xC, rng.getrandbits(32))
    ctx.args[1] = rng.choice([0, 1, 2, 0xFF, rng.getrandbits(32)])


def cd_flags(ctx):
    """func_80042BA4 / func_80042C10: flag words with each of the bits 0x4000, 0x2000, 0x8000."""
    cd_common(ctx)
    rng = ctx.rng
    ctx.args[0] = rng.choice([0x4000, 0x2000, 0x8000, 0, 0x4000 | rng.getrandbits(8), 0x2000 | rng.getrandbits(8),
                              0x8000 | rng.randrange(0, 2), 0x8000 | rng.getrandbits(8), rng.getrandbits(32),
                              rng.getrandbits(16)])


def cd_bytes(ctx):
    """func_80042EAC: pointer to a record with the XA channel in the second byte."""
    cd_common(ctx)
    p = ctx.scratch(8)
    for i in range(8):
        ctx.w8(p + i, ctx.rng.getrandbits(8))
    ctx.args[0] = p


def cd_volume(ctx):
    cd_common(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 31, 32, 33, 0x100, 0xFFFF, ctx.rng.getrandbits(16), ctx.rng.getrandbits(32)])


def _one_byte(uc, v):
    """CdControl / CdControlB parameter: the 0xC8 / mode byte, or the two bytes (1, channel) of the filter call."""
    raw = bytes(uc.mem_read(v & 0x1fffffff, 2))
    return raw[:2] if raw[0] == 1 else raw[:1]



def cd_music(ctx):
    """func_8004303C .. func_80043390: level kind, level object and queue object, music id."""
    cd_common(ctx)
    rng = ctx.rng
    s = ctx.sym
    ctx.w8(s['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 1, 9, rng.getrandbits(8)]))
    ctx.w16(s['D_8007C76A'], rng.choice([0xFFFF, 0, 1, 0x2005, 0x4000, rng.getrandbits(16)]))
    ctx.w16(s['D_80080872'], rng.choice([0, 0x1000, 0x800, rng.getrandbits(16)]))
    level = ctx.scratch(0x60)
    ctx.w16(level + 0x28, rng.getrandbits(16))
    ctx.w32(level + 0x4C, rng.choice([0, 0, 1]))
    scene = ctx.scratch(0x40)
    ctx.w32(scene + 0x38, level)
    ctx.w32(s['D_800D26F8'], scene)
    queue = ctx.scratch(0x20)
    ctx.w32(queue + 0xC, rng.choice([0, 0, 1]))
    ctx.w32(s['D_800D2AB0'], queue)
    ctx.w32(s['D_8006A0F4'], rng.choice([-1, -1, 5]))
    if ctx.args:
        ctx.args[0] = rng.choice([0, 0xFF, 1, 50, 100, 0xFFFF, 14, 15, 16, 17, rng.getrandbits(8), rng.getrandbits(32)])
    ctx.rets['func_8002CD74'] = lambda m: m.rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0x10000, m.rng.getrandbits(16)])
    ctx.rets['func_80040160'] = lambda m: m.rng.choice([0, 0x1000, 0xFFFF, m.rng.getrandbits(16)])
    ctx.rets['func_80032CCC'] = lambda m: m.rng.choice([0, 1, 2, 3, 0xFF, m.rng.getrandbits(32)])
    ctx.rets['func_8004F924'] = lambda m: m.rng.choice([0, 0x40, 1, 0x3F, 0x41, 0x20, 0x1F, m.rng.getrandbits(32)])
    if ctx.rng.random() < 0.5:
        ctx.w32(s['D_8006A0F4'], -1)


SETUPS = {name: cd_common for name in (
    'func_800427CC', 'func_80042818', 'func_800429FC', 'func_80042A80', 'func_80042AC8', 'func_80042D34',
    'func_80042DB0', 'func_80042E54', 'func_80042ED0')}
SETUPS.update({name: cd_music for name in (
    'func_8004303C', 'func_80043080', 'func_800430C0', 'func_80043144', 'func_80043240', 'func_8004328C', 'func_80043390')})
SETUPS.update({'func_80042754': cd_track, 'func_8004286C': cd_xa, 'func_80042BA4': cd_flags,
               'func_80042C10': cd_flags, 'func_80042EAC': cd_bytes, 'func_80042F38': cd_volume,
               'func_80042F70': cd_volume})
STACK_ARGS = {
    'CdControl': {1: _one_byte, 2: 0}, 'CdControlB': {1: _one_byte, 2: 0},
    'CdPosToInt': {0: 4}, 'CdIntToPos': {1: 0},
}
