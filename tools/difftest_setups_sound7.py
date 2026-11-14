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


def _pad_ports(ctx):
    rng = ctx.rng
    s = ctx.sym
    for i in range(2):
        a = s['D_80082AB0'] + 0xE4 * i
        ctx.w32(a, rng.choice([0, 1, 2, 3, 3, 4, 4, rng.getrandbits(8)]))
        ctx.w16(a + 4, rng.choice([0, 4, 7, 0xFF, rng.getrandbits(16)]))
        ctx.w16(a + 8, rng.choice([0, 1, 4, 5, 6, 0xFFFF, rng.getrandbits(16)]))
        ctx.w16(a + 0xA, rng.choice([0, 0, 1, 2, rng.getrandbits(16)]))
        ctx.w16(a + 0xC, rng.choice([0xFFFF, 0, 0x100, rng.getrandbits(16)]))
        ctx.w16(a + 0xE, rng.choice([0, 1, 2, 3, 5, rng.getrandbits(16)]))
        for off in (0x90, 0x96, 0x98, 0x9A):
            ctx.w16(a + off, rng.choice([0xFFFF, 0, 0xFFF7, rng.getrandbits(16)]))
        ctx.w16(a + 0x9C, rng.getrandbits(16))
        for k in range(4):
            ctx.w8(a + 0x9E + k, rng.choice([0x80, 0, 0x4F, 0x50, 0xB0, 0xB1, 0xFF, rng.getrandbits(8)]))
        for k in range(16):
            ctx.w16(a + 0xA4 + 2 * k, rng.getrandbits(16))
        raw = s['D_80082A68'] + 0x22 * i
        ctx.w8(raw, rng.choice([0, 0xFF, 0xFF, rng.getrandbits(8)]))
        ctx.w8(raw + 1, rng.choice([0x40, 0x70, 0x41, 0x73, rng.getrandbits(8)]))
        for k in range(2, 10):
            ctx.w8(raw + k, rng.getrandbits(8))
    recs = ctx.scratch(4 * 40)
    for k in range(40):
        ctx.w16(recs + 4 * k, rng.choice([0xFFFF, 0, rng.getrandbits(16)]))
        ctx.w16(recs + 4 * k + 2, rng.choice([0, 1, 2, rng.getrandbits(16)]))
    ctx.w32(s['D_80082A60'], recs)
    ctx.w32(s['D_80082A64'], rng.choice([0, 1, 3, 30, 39]))
    ctx.w16(s['D_800629F8'], rng.choice([0, 1, 1]))
    ctx.w16(s['D_80069D8A'], rng.choice([0, 1, 1]))


def pad_idx(ctx):
    _pad_ports(ctx)
    ctx.args[0] = ctx.rng.choice([0, 0, 1, 1])


def pad_none(ctx):
    _pad_ports(ctx)
    if ctx.args:
        ctx.args[0] = ctx.rng.choice([0, 1, ctx.rng.getrandbits(32)])


def pad_decode(ctx):
    _pad_ports(ctx)
    rng = ctx.rng
    ctx.args[0] = ctx.sym['D_80082AB0'] + 0xE4 * rng.randrange(2)
    ctx.args[1] = ctx.sym['D_80082A68'] + 0x22 * rng.randrange(2)
    ctx.args[2] = ctx.scratch(8)
    raw = ctx.args[1]
    ctx.w8(raw + 1, rng.choice([0x40, 0x70, 0x73, 0x41, 0xF0, rng.getrandbits(8)]))
    ctx.w16(raw + 2, rng.getrandbits(16))


def pad_frame(ctx):
    """func_80043B30 / func_80043C18 / func_80043DA4 .. func_80043F78: ports, raw buffers and recording buffer."""
    _pad_ports(ctx)
    rng = ctx.rng
    n = len(ctx.args)
    buf = rng.choice([0, ctx.scratch(160), ctx.scratch(160)])
    size = rng.choice([0, 4, 8, 12, 160, rng.getrandbits(8)])
    if n == 1:
        ctx.args[0] = rng.choice([0, 1])
    elif n == 2:                                   # func_80043DA4(buf, size)
        ctx.args[0], ctx.args[1] = buf, size
    elif n == 3:                                   # (idx, buf, size)
        ctx.args[0], ctx.args[1], ctx.args[2] = rng.choice([0, 1]), buf, size

    def decode(m):                                 # func_80043738(port, raw, out): fills the out record
        _put(m, m.reg(6), '<H', m.rng.getrandbits(16))
        _put(m, m.reg(6) + 2, '<4B', *[m.rng.getrandbits(8) for _ in range(4)])
        return 0
    ctx.rets['func_80043738'] = decode
    ctx.rets['func_800433CC'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])


def pad_script(ctx):
    """func_80043FCC: a port with a script table (commands of every kind) and slots in every state."""
    _pad_ports(ctx)
    rng = ctx.rng
    s = ctx.sym
    ctx.w32(s['Core_State'], rng.choice([0xC, 0xD, 0xE, 5, 0, 1]))
    ncmd = 16
    cmds = ctx.scratch(6 * ncmd + 8)
    for i in range(ncmd):
        ctx.w8(cmds + 6 * i, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xFF, rng.getrandbits(8)]))
        ctx.w8(cmds + 6 * i + 1, rng.choice([0, 1, 2, 3, rng.getrandbits(8)]))
        ctx.w16(cmds + 6 * i + 2, rng.choice([rng.getrandbits(16), rng.randrange(16)]))
        ctx.w16(cmds + 6 * i + 4, rng.choice([0, 0, 0xFFFF, 1, 0x10, 0xF0F0, rng.getrandbits(16)]))
    nent = rng.choice([0, 1, 3, 12, 31])
    table = ctx.scratch(8 * 33)
    for i in range(33):
        ctx.w32(table + 8 * i, cmds if i < nent else 0)
        ctx.w16(table + 8 * i + 4, rng.getrandbits(16))
    port = s['D_80082AB0'] + 0xE4 * rng.randrange(2)
    ctx.w32(port + 0x10, rng.choice([table, table, table, 0]))
    ctx.w16(port + 0x8C, rng.getrandbits(16))
    ctx.w16(port + 0x8E, rng.getrandbits(16))
    for k in range(30):
        ctx.w16(port + 0x14 + 4 * k, rng.choice([0, 1, 2, 5, 9, 14, 15, 0xFFFF, 0xFFFE, rng.randrange(16)]))
        ctx.w8(port + 0x16 + 4 * k, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xFF, rng.getrandbits(8)]))
        ctx.w8(port + 0x17 + 4 * k, rng.choice([0, 1, 1, 2, rng.getrandbits(8)]))
    ctx.args[0] = port


def pad_read(ctx):
    """func_800442FC: both ports, flags and the stick."""
    _pad_ports(ctx)
    rng = ctx.rng
    s = ctx.sym
    ctx.w16(s['D_800629FA'], rng.choice([0, 1, 1, 1]))
    ctx.w16(s['D_800629F6'], rng.choice([0, 1, 1]))
    ctx.w16(s['D_80082AB0'] + 0x8E, rng.choice([0, 1, 1, 2, rng.getrandbits(16)]))
    ctx.w16(s['D_80082AB0'] + 6, rng.choice([0, 0x40, 0x40, rng.getrandbits(16)]))
    ctx.rets['func_80043B30'] = lambda m: m.rng.choice([0xFF, 0xFF, 0, 0x41, 0x1FF, m.rng.getrandbits(8)])


def pad_layout(ctx):
    cd_common(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 3, 4, 5])


def byte_stream(ctx):
    """func_800444F8 / func_80044588: a pointer to a pointer into random bytes (long runs of continuation bytes too)."""
    rng = ctx.rng
    data = ctx.scratch(24)
    mode = rng.choice(['rnd', 'cont', 'short'])
    for i in range(24):
        ctx.w8(data + i, rng.getrandbits(8) if mode == 'rnd' else
               (rng.getrandbits(8) | 0x80) if (mode == 'cont' and i < rng.randrange(1, 8)) else rng.getrandbits(7))
    pp = ctx.scratch(4)
    ctx.w32(pp, data)
    ctx.args[0] = pp


def _notes(ctx, owner):
    rng = ctx.rng
    base = ctx.sym['D_80082EA8']
    for i in range(24):
        a = base + 0x10 * i
        ctx.w8(a, rng.choice([0, 1, 2, 0x3C, rng.getrandbits(8)]))
        ctx.w8(a + 1, rng.choice([0, 1, 2, 0xFF, rng.getrandbits(8)]))
        ctx.w32(a + 4, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1, rng.getrandbits(16)]))
        ctx.w32(a + 8, rng.choice([owner, owner, 0xFFFFFFFF, rng.randrange(0, 4)]))
        ctx.w32(a + 0xC, rng.choice([0xFFFFFFFF, 0, 1, 5, 0x10, rng.getrandbits(8), rng.getrandbits(32)]))


def note_chan(ctx):
    """func_800446CC(chan, note)."""
    rng = ctx.rng
    owner = rng.randrange(0, 4)
    ctx.w32(ctx.sym['D_8006A10C'], owner)
    _notes(ctx, owner)
    ctx.args[0] = rng.choice([0, 1, 2, 0xFF, rng.getrandbits(8)])
    ctx.args[1] = rng.choice([0, 1, 2, 0x3C, rng.getrandbits(8)])


def note_owner(ctx):
    """func_800447A4 / func_80044888(owner)."""
    rng = ctx.rng
    owner = rng.randrange(0, 4)
    _notes(ctx, owner)
    for k in range(4):
        ctx.w32(ctx.sym['D_80082C84'] + 560 * k, rng.choice([0, 1, 2, 5, 0x10, rng.getrandbits(8), 0xFFFFFFFF]))
    ctx.args[0] = owner


def pitch_bend(ctx):
    """func_800445FC(idx, percent): the pitch table, at its ends too."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 0x3A, 0x3B, rng.randrange(0, 0x3C), rng.randrange(0, 0x3C)])
    ctx.args[1] = rng.choice([0, 1, -1, 50, -50, 100, -100, 127, -128, 255, 1000, -1000, rng.randrange(-300, 300)]) & 0xFFFFFFFF


def note_on(ctx):
    """func_80044928(chan, note, vel, len): channel setups, a voice handle (or none) from the play stub."""
    rng = ctx.rng
    sy = ctx.sym
    owner = rng.randrange(0, 4)
    ctx.w32(sy['D_8006A10C'], owner)
    _notes(ctx, owner)
    chans = ctx.scratch(8 * 16)
    for i in range(16 * 8):
        ctx.w8(chans + i, rng.getrandbits(8))
    ctx.w32(sy['D_8006A104'], chans)
    ctx.w8(sy['D_8006A100'], rng.choice([0x40, 0, 0xFF, rng.getrandbits(8)]))
    ctx.w16(sy['D_8006A110'], rng.choice([0, 1, 0xFFFF, 50, rng.getrandbits(16)]))
    ctx.w16(sy['D_8006A112'], rng.getrandbits(16))
    ctx.w8(sy['D_8006A114'], rng.choice([0, 0x7F, 0xFF, rng.getrandbits(8)]))
    for k in range(4):
        ctx.w32(sy['D_80082C80'] + 560 * k, rng.choice([0, 1, 3, 0x30, rng.getrandbits(8), rng.getrandbits(32)]))
    ctx.args[0] = rng.randrange(16) if rng.random() < 0.9 else rng.getrandbits(8)
    ctx.args[1] = rng.choice([0x24, 0x25, 0x60, 0x7F, rng.getrandbits(8), rng.randrange(0x24, 0x60)])
    ctx.args[2] = rng.choice([0, 1, 0x7F, 0xFF, rng.getrandbits(8)])
    ctx.args[3] = rng.choice([0xFFFFFFFF, 0, 1, 6, 0x30, rng.getrandbits(8), rng.getrandbits(32)])
    ctx.rets['func_8003F33C'] = lambda m: m.rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 5, 0x1017, 0x23, m.rng.getrandbits(16)])
    ctx.rets['func_800445FC'] = lambda m: m.rng.getrandbits(16)


def song_reset(ctx):
    """func_80044AE0(song)."""
    _notes(ctx, 1)
    ctx.args[0] = ctx.rng.randrange(4)


def reverb_preset(ctx):
    """func_80044B58(p, preset): the current preset is one of the table, the same one or none."""
    rng = ctx.rng
    sy = ctx.sym
    preset = rng.choice([0, 1, 5, 13, 14, 255, rng.randrange(14)])
    table = sy['D_80062A20']
    cur = rng.choice([0, table + 12 * rng.randrange(14), table + 12 * (preset % 14)])
    ctx.w32(sy['D_8006A118'], cur)
    ctx.args[0] = ctx.scratch(8)
    ctx.args[1] = preset


def reverb_depth(ctx):
    """func_80044BF4(vol, right)."""
    rng = ctx.rng
    ent = ctx.sym['D_80062A20'] + 12 * rng.randrange(14)
    ctx.w32(ctx.sym['D_8006A118'], ent)
    ctx.w32(ent + 4, rng.getrandbits(32))   # left/right differ here, unlike the real table
    ctx.args[0] = rng.choice([0, 1, 0x7F, 0xFF, rng.getrandbits(8)])
    ctx.args[1] = rng.choice([0, 1, 7, 0xFFFFFFFF])



SETUPS = {name: cd_common for name in (
    'func_800427CC', 'func_80042818', 'func_800429FC', 'func_80042A80', 'func_80042AC8', 'func_80042D34',
    'func_80042DB0', 'func_80042E54', 'func_80042ED0')}
SETUPS.update({name: cd_music for name in (
    'func_8004303C', 'func_80043080', 'func_800430C0', 'func_80043144', 'func_80043240', 'func_8004328C', 'func_80043390')})
SETUPS.update({name: pad_frame for name in ('func_80043B30', 'func_80043C18', 'func_80043DA4', 'func_80043DE0',
                                           'func_80043E9C', 'func_80043EF0', 'func_80043F78')})
SETUPS.update({'func_80044928': note_on, 'func_80044AE0': song_reset, 'func_80044B58': reverb_preset,
               'func_80044BF4': reverb_depth})
SETUPS.update({'func_800446CC': note_chan, 'func_800447A4': note_owner, 'func_80044888': note_owner,
               'func_800445FC': pitch_bend})
SETUPS.update({'func_80043FCC': pad_script, 'func_800442FC': pad_read, 'func_80044484': pad_layout,
               'func_800444F8': byte_stream, 'func_80044588': byte_stream})
SETUPS.update({'func_800433EC': pad_none, 'func_800434B4': pad_idx, 'func_800434F4': pad_none, 'func_800436DC': pad_idx,
               'func_80043738': pad_decode, 'func_80043848': pad_idx})
SETUPS.update({'func_80042754': cd_track, 'func_8004286C': cd_xa, 'func_80042BA4': cd_flags,
               'func_80042C10': cd_flags, 'func_80042EAC': cd_bytes, 'func_80042F38': cd_volume,
               'func_80042F70': cd_volume})
STACK_ARGS = {
    'CdControl': {1: _one_byte, 2: 0}, 'CdControlB': {1: _one_byte, 2: 0},
    'CdPosToInt': {0: 4}, 'CdIntToPos': {1: 0}, 'func_80043738': {2: 0},
    'func_8003F728': {0: [(4, 16)]},
}


from difftest_setups_sound8 import SETUPS as _S8, STACK_ARGS as _A8    # noqa: E402
SETUPS.update(_S8)
STACK_ARGS.update(_A8)
