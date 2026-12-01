"""difftest setups for src/reimpl/ovl5/ovl5_batcomp2.c, part 2 (messages, entry list, screen setup); merged by
tools/difftest_cases/ovl5.py."""
from .ovl5 import _state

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
    """QueueMessage(font, rect, src): the message queue; src has time markers sometimes."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(ctx.sym['MessageRecordCount'], rng.choice([0, 1, 5, 5, 6, 7, rng.randrange(0, 8)]))
    ctx.w16(ctx.sym['MessageCopyMode'], rng.choice([0, 0, 0, 1]))
    ctx.w16(ctx.sym['MessageScanIndex'], rng.choice([0, 1, 5, 6, 7, rng.randrange(0, 8)]))
    ctx.w16(st + 0x14, rng.choice([0, 1, 5, 99, rng.getrandbits(16)]))
    ctx.w16(st + 0x16, rng.choice([0, 1, 59, 60, rng.getrandbits(16)]))
    buf = ctx.sym['MessageRecords']
    for off in range(0, 6 * 0x210, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.args[0] = rng.choice([0, 1, 0xFF, 0x10001, rng.getrandbits(16)])
    ctx.args[1] = _rect(ctx)
    ctx.args[2] = 0 if rng.random() < 0.08 else _str(ctx, [b'', b'HELLO', b'AB$tCD', b'$t', b'$t-30', b'$t-7x$t', b'$x$',
                                                            b'T$t-5', b'$t-', b'$t-99999', b'$t-0'])


def box_line(ctx):
    """DrawShadedLine(str, flag)."""
    rng = ctx.rng
    ctx.wbytes(0x801F0000 - 0x500, bytes(0x500))                 # zero stack: the primitive tag is not initialised
    st = _state(ctx)
    ctx.w16(st + 0x0C, rng.choice([0, 0x36, 0x7FFF, rng.getrandbits(16)]))
    ctx.w16(st + 0x0E, rng.choice([0, 0x12, rng.getrandbits(16)]))
    ctx.args[0] = _str(ctx, [b'', b'HELLO', b'A longer line of text'])
    ctx.args[1] = rng.choice([0, 1, 0x10000, 2, rng.getrandbits(16)])


def time_out(ctx):
    """UpdateLineDisplayTime()."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(st + 0x0A, rng.choice([0, 0xFFFF, 0xFFFF, 1, 2, 200]))
    ctx.w8(st + 0xD54, rng.choice([0, 0x41, 0x41]))
    pad = 0xFFFF if rng.random() < 0.4 else rng.getrandbits(16)
    ctx.w16(ctx.sym['PadButtons'], pad)
    for n in ('D_80082B7C', 'D_80082B7E', 'PadMaskPrevious', 'PadMaskNext'):
        ctx.w16(ctx.sym[n], rng.choice([1, 2, 4, 0x10, 0x8000, rng.getrandbits(16)]))


def show_line(ctx):
    """ShowLine(s, flag): DisplayedBuffer / DrawingBuffer are draw buffers."""
    rng = ctx.rng
    _state(ctx)
    bufs = [ctx.hscratch(0xC0) for _ in range(2)]
    for b in bufs:
        for off in range(0, 0xC0, 4):
            ctx.w32(b + off, rng.getrandbits(32))
    ctx.w32(bufs[0] + 0xB4, bufs[1])
    ctx.w32(bufs[1] + 0xB4, bufs[0])
    ctx.w32(ctx.sym['DisplayedBuffer'], bufs[0])
    ctx.w32(ctx.sym['DrawingBuffer'], bufs[1])
    ctx.args[0] = 0 if rng.random() < 0.15 else _str(ctx, [b'', b'HI', b'THE BATCOMPUTER'])
    ctx.args[1] = rng.choice([0, 1, 0x10000, 0x20000, rng.getrandbits(16)])


def build_list(ctx):
    """BuildEntryList(target): the table of 200 entries and the record function."""
    rng = ctx.rng
    _state(ctx)
    tbl = ctx.hscratch(200 * 0x1C + 8)
    ctx.w32(ctx.sym['BatcompEntries'], tbl)
    recs = [ctx.hscratch(0x10) for _ in range(3)]
    for r in recs:
        ctx.w16(r, rng.choice([0x1000, 0x1040, 0, 0x0FFF, rng.getrandbits(16)]))
    ctx.rets['GetEventRecord'] = lambda m: 0 if m.rng.random() < 0.2 else m.rng.choice(recs)
    ctx.args[0] = rng.choice([0, 1, 5, 50, 199, 200, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))


def init_screen(ctx):
    rng = ctx.rng
    block = ctx.hscratch(0x15E0 + 8)
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.15 else block
    ctx.rets['GetEventRecord'] = lambda m: 0
    ctx.w16(ctx.sym['PanelOriginX'], rng.getrandbits(16))
    ctx.w16(ctx.sym['PanelOriginY'], rng.getrandbits(16))
    ctx.w32(ctx.sym['BatcompEntries'], 0)


def load_sub(ctx):
    """LoadScreenSubFile(entry, id)."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(st + 0x4D8, rng.choice([0, 0xFFFF, 5, 0x1234, rng.getrandbits(16)]))
    ctx.w32(st + 0x20, ctx.hscratch(0x40))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))
    lim = [ctx.r32(ctx.sym['MinimumSubFileSizes'] + 4 * k) for k in range(3)]
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 1, lim[0], lim[1], lim[2], lim[0] - 1, lim[1] - 1, lim[2] - 1,
                                                              m.rng.getrandbits(32), 0xFFFFFFFF])
    ctx.rets['LoadSubFile'] = lambda m: m.rng.choice([0, 0, 0, 1])
    ctx.w32(ctx.sym['SystemMessageStrings'], ctx.hscratch(0x20))
    ctx.args[0] = ctx.hscratch(0x20)
    ctx.args[1] = rng.choice([0, 5, 0x1234, 0xFFFF, 0x11234, rng.getrandbits(16)])
    b0, b1 = ctx.hscratch(0xC0), ctx.hscratch(0xC0)
    ctx.w32(ctx.sym['DisplayedBuffer'], b0)
    ctx.w32(ctx.sym['DrawingBuffer'], b1)
    ctx.w32(b0 + 0xB4, b1)


def menu_push(ctx):
    """OpenMenu(a, b)."""
    rng = ctx.rng
    _state(ctx)
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.getrandbits(32)
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))
    for n in ('View3dSpinX', 'View3dSpinY', 'View3dSpinZ', 'ListScrollPhase'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))


def open_record(ctx):
    """OpenRecord(a, b): a->f14 is the record index; the record kind is 0..7."""
    rng = ctx.rng
    _state(ctx)
    a = ctx.hscratch(0x20)
    ctx.w16(a + 0x14, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = rng.getrandbits(32)
    rec = ctx.hscratch(0x10)
    ctx.w16(rec, rng.getrandbits(16))
    ctx.w8(rec + 8, rng.getrandbits(8))
    ctx.rets['GetEventRecord'] = lambda m: rec
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))
    ctx.rets['LoadScreenSubFile'] = lambda m: 0
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))
    ctx.w16(ctx.sym['ListScrollPhase'], rng.getrandbits(16))


def clamp(ctx):
    rng = ctx.rng
    for n in ('View3dSpinX', 'View3dSpinY'):
        ctx.w16(ctx.sym[n], rng.choice([0, 0x3C, 0x34, 0x35, 0xFFC4, 0xFFCC, 0xFFCB, 0x7FF8, 0x8000, rng.getrandbits(16)]))


def strip_frame(ctx):
    """UpdateStripScreen(a): driver table with the CheckCard slot, as in the overlay."""
    rng = ctx.rng
    _state(ctx)
    a = ctx.hscratch(0x20)
    ctx.w16(a + 0x14, rng.choice([0, 8, 16, 1, 3, rng.getrandbits(16)]))
    ctx.args[0] = a
    vt = ctx.hscratch(0x40)
    ctx.w32(vt + 0x1C, ctx.sym['CheckCard'])
    ctx.rets['CheckCard'] = lambda m: m.rng.choice([0, 0, 1, 5, 0xFFFF])
    ctx.w32(ctx.sym['ViewerDriverTable'], vt)
    ctx.w16(ctx.sym['PadSlot0State'], rng.choice([0, 0, 1, 5]))
    ctx.w16(ctx.sym['PadSlot1State'], rng.choice([0, 0, 1, 5]))
    ctx.w16(ctx.sym['ViewerPadFlags'], rng.getrandbits(16))
    ctx.rets['IsScreenFxActive'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x10000])
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))


SETUPS = {
    'QueueMessage': message,
    'DrawShadedLine': box_line,
    'UpdateLineDisplayTime': time_out,
    'ShowLine': show_line,
    'BuildEntryList': build_list,
    'InitScreen': init_screen,
    'LoadScreenSubFile': load_sub,
    'CloseMenuAndResetMessage': lambda ctx: _state(ctx),
    'OpenMenu': menu_push,
    'OpenRecord': open_record,
    'SpinViewRightStep': clamp,
    'SpinViewLeftStep': clamp,
    'TiltViewUpStep': clamp,
    'TiltViewDownStep': clamp,
    'UpdateStripScreen': strip_frame,
}
