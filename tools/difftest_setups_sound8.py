"""difftest setups for src/reimpl/text_8003FF00.c, part 8: the music script interpreter (func_80040CB0, func_80044C74 ..).

Merged into SETUPS / STACK_ARGS by difftest_setups_sound7.py.
"""
import struct
from difftest_setups_sound2 import _sfx_on


def _chans8(ctx):
    """Channel setups of the current song (D_8006A104) and the id of the song (D_8006A10C)."""
    rng = ctx.rng
    chans = ctx.scratch(8 * 16)
    for i in range(16 * 8):
        ctx.w8(chans + i, rng.getrandbits(8))
    ctx.w32(ctx.sym['D_8006A104'], chans)
    ctx.w32(ctx.sym['D_8006A10C'], rng.randrange(4))
    return chans


def _bytes(ctx, first=None, n=16):
    """A buffer of random bytes (a script); the first byte is `first` when given."""
    rng = ctx.rng
    buf = ctx.scratch(n)
    for i in range(n):
        ctx.w8(buf + i, rng.getrandbits(8))
    if first is not None:
        ctx.w8(buf, first)
    return buf


def _track(ctx, status, first=None, last=None, flags=None):
    """A song track whose cursor points to a script buffer (SongTrack: cursor +4, timer +0xC, status +0x10)."""
    rng = ctx.rng
    t = ctx.scratch(0x20)
    ctx.w32(t + 4, _bytes(ctx, first))
    ctx.w32(t + 0xC, rng.randrange(-20, 20) & 0xFFFFFFFF)
    ctx.w8(t + 0x10, status)
    ctx.w8(t + 0x11, rng.getrandbits(8) if last is None else last)
    ctx.w16(t + 0x12, rng.choice([0, 1, 2, 4, 6, 3, 5, rng.getrandbits(16)]) if flags is None else flags)
    return t


def music_start(ctx):
    """func_80040CB0(mode, music)."""
    rng = ctx.rng
    _sfx_on(ctx)
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.args[1] = ctx.scratch(0x20)
    ctx.w32(ctx.sym['D_80080878'], rng.choice([0, ctx.args[1]]))
    ctx.w16(ctx.sym['D_80080874'], rng.getrandbits(16))


def controller(ctx):
    """func_80044C74(chan, ctrl, val)."""
    rng = ctx.rng
    _chans8(ctx)
    ctx.args[0] = ctx.scratch(8)
    for i in range(8):
        ctx.w8(ctx.args[0] + i, rng.getrandbits(8))
    ctx.args[1] = rng.choice([7, 10, 11, 12, 13, 14, 0x1F, 0x20, 0x7A, 0x7B, 0x7F, 0x80, 0xFF, 0, 6, 8, 9,
                              rng.getrandbits(8), rng.randrange(0x70, 0x90)])
    ctx.args[2] = rng.getrandbits(8)


def channel_event(ctx):
    """func_80044D78(track): every kind of channel event, running status and an unknown one."""
    rng = ctx.rng
    _chans8(ctx)
    st = rng.choice([0x80, 0x90, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0x00, 0x70, 0x90, 0xB0]) + rng.randrange(16)
    ctx.args[0] = _track(ctx, st)
    ctx.rets['func_800444F8'] = lambda m: m.rng.choice([0, 1, 2, 0x30, m.rng.getrandbits(8)])


def system_event(ctx):
    """func_80044F98 / func_80044FE0 / func_8004501C: the cursor at a meta or system event."""
    rng = ctx.rng
    _chans8(ctx)
    first = rng.choice([0x51, 0x2F, 0, 7, 8, 0x20, 0x21, 0x2E, 0x54, 0x58, 0x59, 0x5A, 0x7F, 0x52, 0x53, 0x57,
                        0x80, 0xFF, rng.getrandbits(8)])
    ctx.args[0] = _track(ctx, rng.choice([0xF2, 0xF3, 0xF0, 0xFF, 0x90, rng.getrandbits(8)]), first)
    ctx.rets['func_800444F8'] = lambda m: m.rng.choice([0, 1, 2, 0x30, m.rng.getrandbits(8)])


def next_event(ctx):
    """func_80045170(track): the status byte at the cursor."""
    rng = ctx.rng
    first = rng.choice([0xF0, 0xF1, 0xF2, 0xF3, 0xF7, 0xFF, 0xFE, 0x80, 0x90, 0xB5, 0x30, 0x00, 0xEF,
                        rng.getrandbits(8), rng.randrange(0xF0, 0x100)])
    ctx.args[0] = _track(ctx, rng.getrandbits(8), first)
    ctx.rets['func_8004501C'] = lambda m: m.rng.choice([0, 0, 0xFFFFFFC5, 5])
    ctx.rets['func_80044D78'] = lambda m: m.rng.choice([0, 0xFFFFFFC4])


def song_update(ctx):
    """func_80045228(song): tracks that are due, finished, muted, with a tempo change and without."""
    rng = ctx.rng
    song = ctx.hscratch(0x230)
    for i in range(0x230):
        ctx.w8(song + i, rng.getrandbits(8))
    n = rng.choice([0, 1, 2, 3, 4, 5, 8, 20])
    ctx.w8(song + 0x1B, n)
    ctx.w32(song + 8, rng.choice([1, 2, 5, 0x30, rng.randrange(1, 1000), 1, 3]))
    ctx.w32(song + 0xC, rng.choice([0, 1, 2, 5, 0x30, rng.randrange(0, 40)]))
    ctx.w16(song + 0x10, rng.choice([1, 24, 96, 480, 0xFFFF, rng.randrange(1, 0x8000)]))
    ctx.w8(song + 0x1A, rng.choice([0, 1, 4, rng.getrandbits(8)]))
    tempo = ctx.sym['D_8006A108']
    for i in range(20):
        t = song + 0x20 + 0x14 * i
        ctx.w32(t + 4, rng.choice([0, _bytes(ctx), _bytes(ctx)]))
        ctx.w32(t + 0xC, rng.choice([-5, 0, 1, 3, 20, rng.randrange(-30, 30)]) & 0xFFFFFFFF)
        ctx.w16(t + 0x12, rng.choice([0, 0, 1, 1, 2, 4, 5, rng.getrandbits(16)]))

    def next_ev(m):
        if m.rng.random() < 0.3:
            m.uc.mem_write(tempo & 0x1fffffff, struct.pack('<I', m.rng.choice([0, 0x7A120, 0x80000000, m.rng.getrandbits(32), m.rng.randrange(1, 10 ** 7)])))
        return m.rng.choice([0, 0, 0, 0, 0xFFFFFFC4, 0xFFFFFFC5])
    ctx.rets['func_80045170'] = next_ev
    ctx.rets['func_800444F8'] = lambda m: m.rng.choice([1, 2, 3, 0x30, m.rng.randrange(1, 100)])
    ctx.args[0] = song


def _song_slot(ctx, loaded=None, ntracks=None):
    """Fills the song slot D_80082C78 with random data; returns its address."""
    rng = ctx.rng
    s = ctx.sym['D_80082C78']
    for i in range(0x230):
        ctx.w8(s + i, rng.getrandbits(8))
    on = rng.random() < 0.8 if loaded is None else loaded
    ctx.w32(s, _bytes(ctx, None, 0x40) if on else 0)
    ctx.w32(s + 8, rng.choice([1, 2, 5, 0x30, rng.randrange(1, 1000)]))
    ctx.w32(s + 0xC, rng.choice([0, 1, 20000, rng.randrange(0, 40000)]))
    ctx.w8(s + 0x1A, rng.choice([0, 1, 2, 4, 6, 7, 3, 5, rng.getrandbits(8)]))
    ctx.w8(s + 0x1B, rng.choice([0, 1, 2, 3, 5, 20, 21]) if ntracks is None else ntracks)
    ctx.w16(s + 0x1C, rng.choice([0x512, 0x512, 0, 1, 2, rng.getrandbits(16)]))
    return s


def _song_arg(rng):
    return rng.choice([0, 0, 0, 0, 1, 0xFFFFFFFF, 2, rng.getrandbits(32)])


def song_update_all(ctx):
    """func_800453F0(step)."""
    rng = ctx.rng
    _song_slot(ctx)
    ctx.w32(ctx.sym['D_8006A10C'], rng.getrandbits(32))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 0xFFFFFFFF, rng.getrandbits(8), rng.getrandbits(32)])
    ctx.rets['func_80045228'] = lambda m: m.rng.choice([0, 0, 0, 0xFFFFFFC4, 0xFFFFFFFF])


def song_ctl(ctx):
    """func_80045560(song, mode, flag, vol) / func_800456D4(song) / func_80045E80(song): song slot, tracks, notes."""
    rng = ctx.rng
    _song_slot(ctx)
    _notes_for_song(ctx)
    ctx.args[0] = _song_arg(rng)
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, 1, 1, 2, 0xFFFFFFFF])
    if len(ctx.args) > 2:
        ctx.args[2] = rng.choice([0, 1, 1, 2, 0xFFFFFFFF])
    if len(ctx.args) > 3:
        ctx.args[3] = rng.choice([0, 0x7F, 0x80, 0xFF, rng.getrandbits(8)])
    ctx.rets['func_800444F8'] = lambda m: m.rng.choice([0, 1, 5, 0x30, m.rng.getrandbits(8)])


def _notes_for_song(ctx):
    """Note slots of song 0: used, free, other owners."""
    rng = ctx.rng
    base = ctx.sym['D_80082EA8']
    for i in range(24):
        a = base + 0x10 * i
        ctx.w8(a, rng.choice([0, 1, 0x3B, 0x3C, rng.getrandbits(8)]))
        ctx.w8(a + 1, rng.choice([0, 1, 15, rng.randrange(16)]))
        ctx.w8(a + 2, rng.choice([0, 1, 0x40, 0x7F, rng.getrandbits(8)]))
        ctx.w32(a + 4, rng.choice([0xFFFFFFFF, 0xFFFFFFFF, 0, 1, rng.getrandbits(16)]))
        ctx.w32(a + 8, rng.choice([0, 0, 0xFFFFFFFF, 1]))
        ctx.w32(a + 0xC, rng.choice([0xFFFFFFFF, 0, 1, 5, rng.getrandbits(32)]))


def song_volume(ctx):
    """func_8004578C(song, vol, pan)."""
    rng = ctx.rng
    s = _song_slot(ctx)
    _notes_for_song(ctx)
    for k in range(16):                       # channel volume / pan
        ctx.w8(s + 0x1B0 + 8 * k + 1, rng.choice([0, 1, 0x7F, 0xFF, rng.getrandbits(8)]))
        ctx.w8(s + 0x1B0 + 8 * k + 2, rng.choice([0, 0x40, 0x7F, 0xFF, rng.getrandbits(8)]))
    ctx.w8(s + 0x19, rng.choice([0, 0x7F, 0x80, rng.getrandbits(8)]))
    ctx.args[0] = _song_arg(rng)
    ctx.args[1] = rng.choice([0, 1, 0x7F, 0x80, 0xFF, rng.getrandbits(8)])
    ctx.args[2] = rng.choice([0, 0x40, 0x7F, 0x80, 0xFF, rng.getrandbits(8)])


def song_bend(ctx):
    """func_8004593C(song, bend)."""
    rng = ctx.rng
    _song_slot(ctx)
    _notes_for_song(ctx)
    ctx.args[0] = _song_arg(rng)
    ctx.args[1] = rng.choice([0, 1, 0xFFFFFFFF, 50, 0xFFFF8000, (rng.getrandbits(16) ^ 0x8000) - 0x8000]) & 0xFFFFFFFF
    ctx.rets['func_800445FC'] = lambda m: m.rng.getrandbits(16)


def song_tracks(ctx):
    """func_80045A4C(song): the file is a run of "MTrk" ids, so that the chunks after a 4-aligned length are found."""
    rng = ctx.rng
    s = _song_slot(ctx, True, rng.choice([0, 1, 2, 3, 5, 20]))
    ident = bytes(ctx.r32(ctx.sym['D_80069F28']).to_bytes(4, 'little'))
    hdr = rng.choice([6, 6, 6, 4, 0, 10])
    buf = ctx.scratch(0x400)
    for j in range(0x3F0):
        ctx.w8(buf + j, ident[j % 4])
    ctx.w16(s + 0x12, hdr)
    ctx.w32(s, buf - ((hdr + 8) % 4) if rng.random() < 0.8 else buf + 1)
    ctx.w16(s + 0x1C, rng.choice([0x512, 0, 1, rng.getrandbits(16)]))
    ctx.rets['func_80044588'] = lambda m: m.rng.choice([4, 8, 0x10, 0x20, 0, 5, m.rng.randrange(0, 0x30)])
    ctx.args[0] = s


def song_prepare(ctx):
    """func_80045B38(song): one track, a tempo track that ends after some events, tempo changes."""
    rng = ctx.rng
    s = _song_slot(ctx, True, rng.choice([0, 1, 1, 2, 3, 5]))
    ctx.w32(s + 8, rng.choice([1, 2, 5, 0x30, rng.randrange(1, 1000)]))
    ctx.w16(s + 0x10, rng.choice([1, 24, 96, 480, 0xFFFF, rng.randrange(1, 0x8000)]))
    tempo = ctx.sym['D_8006A108']
    flag0 = s + 0x20 + 0x12

    def event(m):
        m.ncalls = getattr(m, 'ncalls', 0) + 1
        if m.rng.random() < 0.4:
            m.uc.mem_write(tempo & 0x1fffffff, struct.pack('<I', m.rng.choice([0, 0x7A120, m.rng.randrange(1, 10 ** 7)])))
        if m.ncalls >= 3 or m.rng.random() < 0.4:
            f = struct.unpack('<H', bytes(m.uc.mem_read(flag0 & 0x1fffffff, 2)))[0]
            m.uc.mem_write(flag0 & 0x1fffffff, struct.pack('<H', f | 1))
        return 0
    ctx.rets['func_80045170'] = event
    ctx.rets['func_800444F8'] = lambda m: m.rng.choice([0, 1, 2, 0x30, m.rng.getrandbits(8)])
    ctx.args[0] = s


def song_load(ctx):
    """func_80045CC4(data, id): a free slot or a used one, the file header and its fields from the stubs."""
    rng = ctx.rng
    s = _song_slot(ctx, rng.random() < 0.15)
    ident = ctx.r32(ctx.sym['D_80069F30']).to_bytes(4, 'little')
    buf = _bytes(ctx, None, 0x20)
    if rng.random() < 0.85:
        for k in range(4):
            ctx.w8(buf + k, ident[k])
    ctx.args[0] = buf
    ctx.args[1] = rng.choice([0, 0xC0, 0xFFFF, rng.getrandbits(16)])
    vals = [rng.choice([6, 6, 6, 5, 0]), rng.choice([0, 1, 1, 2, 3]),
            rng.choice([1, 2, 3, 5, 0x14, 0x15, 0, 0x100 + 3]), rng.choice([1, 24, 96, 480, rng.randrange(1, 0x8000), 0x8000])]
    ctx.rets['func_80044588'] = lambda m: vals[0]

    def hdr_field(m):
        k = getattr(m, 'nfield', 0)
        m.nfield = k + 1
        return vals[1 + k] if k < 3 else 1
    ctx.rets['func_80044554'] = hdr_field
    ctx.rets['func_80045A4C'] = lambda m: m.rng.choice([0, 0, 0, 0xFFFFFFC6])


SETUPS = {'func_80040CB0': music_start, 'func_80044C74': controller, 'func_80044D78': channel_event,
          'func_80044F98': system_event, 'func_80044FE0': system_event, 'func_8004501C': system_event,
          'func_80045170': next_event, 'func_80045228': song_update,
          'func_800453F0': song_update_all, 'func_80045560': song_ctl, 'func_800456D4': song_ctl,
          'func_80045E80': song_ctl, 'func_8004578C': song_volume, 'func_8004593C': song_bend,
          'func_80045A4C': song_tracks, 'func_80045B38': song_prepare, 'func_80045CC4': song_load}
STACK_ARGS = {'func_80044588': {0: 4}}
