"""difftest setups for src/reimpl/ovl5/ovl5_batcomp2.c, part 2 (messages, entry list, screen setup); merged by
difftest_setups_ovl5.py."""
from difftest_setups_ovl5 import _state

STACK_ARGS = {}


def _str(ctx, choices):
    a = ctx.hscratch(0x60)
    ctx.wbytes(a, ctx.rng.choice(choices) + b'\0')
    return a


def _rect(ctx):
    rng = ctx.rng
    r = ctx.hscratch(0x10)
    for off in (0, 2, 4, 6):
        ctx.w16(r + off, rng.choice([0, 1, 8, 0x40, 0x100, 0x8000, 0xFFF0, rng.getrandbits(16), rng.randrange(0, 0x140)]))
    return r


def message(ctx):
    """func_800108DC(font, rect, src): the message queue; src has time markers sometimes."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(ctx.sym['D_800159B2'], rng.choice([0, 1, 5, 5, 6, 7, rng.randrange(0, 8)]))
    ctx.w16(ctx.sym['D_800159B0'], rng.choice([0, 0, 0, 1]))
    ctx.w16(ctx.sym['D_8001661C'], rng.choice([0, 1, 5, 6, 7, rng.randrange(0, 8)]))
    ctx.w16(st + 0x14, rng.choice([0, 1, 5, 99, rng.getrandbits(16)]))
    ctx.w16(st + 0x16, rng.choice([0, 1, 59, 60, rng.getrandbits(16)]))
    buf = ctx.sym['D_800159B8']
    for off in range(0, 6 * 0x210, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.args[0] = rng.choice([0, 1, 0xFF, 0x10001, rng.getrandbits(16)])
    ctx.args[1] = _rect(ctx)
    ctx.args[2] = 0 if rng.random() < 0.08 else _str(ctx, [b'', b'HELLO', b'AB$tCD', b'$t', b'$t-30', b'$t-7x$t', b'$x$',
                                                            b'T$t-5', b'$t-', b'$t-99999', b'$t-0'])


def box_line(ctx):
    """func_80010C5C(str, flag)."""
    rng = ctx.rng
    ctx.wbytes(0x801F0000 - 0x500, bytes(0x500))                 # zero stack: the primitive tag is not initialised
    st = _state(ctx)
    ctx.w16(st + 0x0C, rng.choice([0, 0x36, 0x7FFF, rng.getrandbits(16)]))
    ctx.w16(st + 0x0E, rng.choice([0, 0x12, rng.getrandbits(16)]))
    ctx.args[0] = _str(ctx, [b'', b'HELLO', b'A longer line of text'])
    ctx.args[1] = rng.choice([0, 1, 0x10000, 2, rng.getrandbits(16)])


def time_out(ctx):
    """func_80010DB4()."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(st + 0x0A, rng.choice([0, 0xFFFF, 0xFFFF, 1, 2, 200]))
    ctx.w8(st + 0xD54, rng.choice([0, 0x41, 0x41]))
    pad = 0xFFFF if rng.random() < 0.4 else rng.getrandbits(16)
    ctx.w16(ctx.sym['D_80082B48'], pad)
    for n in ('D_80082B7C', 'D_80082B7E', 'D_80082B84', 'D_80082B86'):
        ctx.w16(ctx.sym[n], rng.choice([1, 2, 4, 0x10, 0x8000, rng.getrandbits(16)]))


def show_line(ctx):
    """func_80010EE0(s, flag): D_8006A090 / D_8006A0A0 are draw buffers."""
    rng = ctx.rng
    _state(ctx)
    bufs = [ctx.hscratch(0xC0) for _ in range(2)]
    for b in bufs:
        for off in range(0, 0xC0, 4):
            ctx.w32(b + off, rng.getrandbits(32))
    ctx.w32(bufs[0] + 0xB4, bufs[1])
    ctx.w32(bufs[1] + 0xB4, bufs[0])
    ctx.w32(ctx.sym['D_8006A090'], bufs[0])
    ctx.w32(ctx.sym['D_8006A0A0'], bufs[1])
    ctx.args[0] = 0 if rng.random() < 0.15 else _str(ctx, [b'', b'HI', b'THE BATCOMPUTER'])
    ctx.args[1] = rng.choice([0, 1, 0x10000, 0x20000, rng.getrandbits(16)])


def build_list(ctx):
    """func_80010FE4(target): the table of 200 entries and the record function."""
    rng = ctx.rng
    _state(ctx)
    tbl = ctx.hscratch(200 * 0x1C + 8)
    ctx.w32(ctx.sym['D_800158A4'], tbl)
    recs = [ctx.hscratch(0x10) for _ in range(3)]
    for r in recs:
        ctx.w16(r, rng.choice([0x1000, 0x1040, 0, 0x0FFF, rng.getrandbits(16)]))
    ctx.rets['func_800BED5C'] = lambda m: 0 if m.rng.random() < 0.2 else m.rng.choice(recs)
    ctx.args[0] = rng.choice([0, 1, 5, 50, 199, 200, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['D_800158AA'], rng.getrandbits(16))


def init_screen(ctx):
    rng = ctx.rng
    block = ctx.hscratch(0x15E0 + 8)
    ctx.rets['Memory_Alloc'] = lambda m: 0 if m.rng.random() < 0.15 else block
    ctx.rets['func_800BED5C'] = lambda m: 0
    ctx.w16(ctx.sym['D_800D1BFA'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_800D1BFC'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_800158A4'], 0)


def load_sub(ctx):
    """func_800111DC(entry, id)."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(st + 0x4D8, rng.choice([0, 0xFFFF, 5, 0x1234, rng.getrandbits(16)]))
    ctx.w32(st + 0x20, ctx.hscratch(0x40))
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2]))
    lim = [ctx.r32(ctx.sym['D_80010020'] + 4 * k) for k in range(3)]
    ctx.rets['Mcd_GetSubFileSize'] = lambda m: m.rng.choice([0, 1, lim[0], lim[1], lim[2], lim[0] - 1, lim[1] - 1, lim[2] - 1,
                                                              m.rng.getrandbits(32), 0xFFFFFFFF])
    ctx.rets['Asset_Setup_2'] = lambda m: m.rng.choice([0, 0, 0, 1])
    ctx.w32(ctx.sym['D_80071DF0'], ctx.hscratch(0x20))
    ctx.args[0] = ctx.hscratch(0x20)
    ctx.args[1] = rng.choice([0, 5, 0x1234, 0xFFFF, 0x11234, rng.getrandbits(16)])
    b0, b1 = ctx.hscratch(0xC0), ctx.hscratch(0xC0)
    ctx.w32(ctx.sym['D_8006A090'], b0)
    ctx.w32(ctx.sym['D_8006A0A0'], b1)
    ctx.w32(b0 + 0xB4, b1)


def menu_push(ctx):
    """func_80011364(a, b)."""
    rng = ctx.rng
    _state(ctx)
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.getrandbits(32)
    ctx.w16(ctx.sym['D_800158AA'], rng.getrandbits(16))
    for n in ('D_800159A8', 'D_800159AA', 'D_800159AC', 'D_80015886'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))


def open_record(ctx):
    """func_80011410(a, b): a->f14 is the record index; the record kind is 0..7."""
    rng = ctx.rng
    _state(ctx)
    a = ctx.hscratch(0x20)
    ctx.w16(a + 0x14, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = rng.getrandbits(32)
    rec = ctx.hscratch(0x10)
    ctx.w16(rec, rng.getrandbits(16))
    ctx.w8(rec + 8, rng.getrandbits(8))
    ctx.rets['func_800BED5C'] = lambda m: rec
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2]))
    ctx.rets['func_800111DC'] = lambda m: 0
    ctx.w16(ctx.sym['D_800158AA'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80015886'], rng.getrandbits(16))


def clamp(ctx):
    rng = ctx.rng
    for n in ('D_800159A8', 'D_800159AA'):
        ctx.w16(ctx.sym[n], rng.choice([0, 0x3C, 0x34, 0x35, 0xFFC4, 0xFFCC, 0xFFCB, 0x7FF8, 0x8000, rng.getrandbits(16)]))


def strip_frame(ctx):
    """func_80011614(a): driver table with fn1C = a stubbed function."""
    rng = ctx.rng
    _state(ctx)
    a = ctx.hscratch(0x20)
    ctx.w16(a + 0x14, rng.choice([0, 8, 16, 1, 3, rng.getrandbits(16)]))
    ctx.args[0] = a
    vt = ctx.hscratch(0x40)
    ctx.w32(vt + 0x1C, ctx.sym['func_8004A720'])
    ctx.w32(ctx.sym['D_8001544C'], vt)
    ctx.w16(ctx.sym['D_8001598C'], rng.choice([0, 0, 1, 5]))
    ctx.w16(ctx.sym['D_8001598E'], rng.choice([0, 0, 1, 5]))
    ctx.w16(ctx.sym['D_800155B4'], rng.getrandbits(16))
    ctx.rets['func_8004A720'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x10000])
    ctx.w16(ctx.sym['D_800158AA'], rng.getrandbits(16))


SETUPS = {
    'func_800108DC': message,
    'func_80010C5C': box_line,
    'func_80010DB4': time_out,
    'func_80010EE0': show_line,
    'func_80010FE4': build_list,
    'func_80011100': init_screen,
    'func_800111DC': load_sub,
    'func_8001133C': lambda ctx: _state(ctx),
    'func_80011364': menu_push,
    'func_80011410': open_record,
    'func_8001152C': clamp,
    'func_80011568': clamp,
    'func_800115A4': clamp,
    'func_800115DC': clamp,
    'func_80011614': strip_frame,
}
