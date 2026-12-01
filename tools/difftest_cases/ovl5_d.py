"""difftest setups for src/reimpl/ovl5/ovl5_batcomp2.c, part 4 (drawing helpers, the list line / detail views, entry
points and the driver glue); merged by tools/difftest_cases/ovl5.py."""
from .ovl5 import _state
from .ovl5_c import _rec, _page

STACK_ARGS = {'DrawPrim': {0: 0x18}, 'QueueSpriteWithPageChange': {0: 0}, 'ovl5:QueueTexturedQuad': {0: 0}, 'QueueFlatQuad': {0: 0, 1: 8, 2: 3}}

STACK_TOP = 0x801F0000


def _zstack(ctx):
    """Zeroes the stack area below the initial sp: uninitialised locals (primitive tags) are 0 in both machines."""
    ctx.wbytes(STACK_TOP - 0x100 - 0x400, bytes(0x500))


def _strings(ctx, n=6):
    rng = ctx.rng
    out = []
    for _ in range(n):
        a = ctx.hscratch(0x60)
        ctx.wbytes(a, rng.choice([b'', b'A', b'HELLO', b'WORLD OF BATS', b'A\\nB', b'x\nz', b'\\n', b'Q\\']) + b'\0')
        out.append(a)
    return out


def _big(ctx, strs=None):
    """The state with its tables: picture pointers (0x24), sub pictures (0x554), texts (0x8DD4), the driver table."""
    rng = ctx.rng
    st = _state(ctx, 0x9430)
    strs = strs or _strings(ctx)
    blocks = [ctx.hscratch(0x40) for _ in range(3)]
    for i in range(300):
        ctx.w32(st + 0x24 + 4 * i, rng.choice([0] + blocks))
    for i in range(256):
        ctx.w32(st + 0x554 + 4 * i, rng.choice([0, 0] + blocks))
    for i in range(0x400):
        ctx.w32(st + 0x8DD4 + 4 * i, rng.choice(strs))
    ctx.w32(st + 0x20, ctx.hscratch(0x40))
    ctx.w16(st + 0x4D8, rng.choice([0xFFFF, 0xFFFF, 0, 5, 0x1234]))
    ctx.w16(st + 0x4DC, rng.choice([0, 0, 1]))
    ctx.w16(st + 0x4DE, rng.choice([0xFFFF, 0, 1, 2, 7]))
    ctx.w16(st + 0x4E0, rng.getrandbits(16))
    ctx.w32(st + 0x4D4, rng.choice([0, 0, blocks[0]]))
    ctx.w32(st + 0x550, rng.choice([0, 0, 5]))
    for off in (0x4F8, 0x4FA, 0x508, 0x50A, 0x512, 0x51C, 0x51E, 0x538):
        ctx.w16(st + off, rng.choice([0, 1, 0x40, 0x100, 0x1FF, rng.getrandbits(16)]))
    vt = ctx.hscratch(0x40)
    for off, name in ((0, 'AllocSaveSlotBuffer'), (4, 'FreeSaveSlotBuffer'), (8, 'GetSlotLabel'), (0xC, 'SaveSlotToCard'), (0x14, 'LoadSaveFile'), (0x18, 'FormatCardCritical'),
                      (0x1C, 'CheckCard'), (0x20, 'ReadCardCritical'), (0x24, 'GetSlotUsedWord'), (0x28, 'FormatSaveResultMessage')):
        ctx.w32(vt + off, ctx.sym[name])
    ctx.w32(ctx.sym['ViewerDriverTable'], vt)
    for n in ('SaveSlotToCard', 'LoadSaveFile', 'FormatCardCritical', 'CheckCard', 'ReadCardCritical', 'GetSlotUsedWord', 'FormatSaveResultMessage'):
        ctx.rets[n] = (lambda m: m.rng.choice([0, 1, 5, 0x10, 0x11, 0x10000, m.rng.getrandbits(16)]))
    ctx.rets['GetSlotLabel'] = lambda m: m.rng.choice(strs)
    tbl = ctx.hscratch(0x60)
    for name_off, nm in ((0x40, 'InitNostalgia'), (0x44, 'ExitNostalgia'), (0x48, 'UpdateNostalgia')):
        ctx.w32(tbl + name_off, ctx.sym[nm])
    ctx.w32(st + 0x9414, tbl)
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))
    return st


def _draw_state(ctx):
    """Ordering table with room on both sides, the primitive buffer, the draw buffer and the texture record."""
    rng = ctx.rng
    ot = ctx.hscratch(0x1200)
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot + 0x900 if rng.random() < 0.9 else 0)
    ctx.w32(ctx.sym['SavedOrderingTable'], 0 if rng.random() < 0.9 else ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 1, 255]))
    b = ctx.hscratch(0xC0)
    for off in range(0, 0xC0, 4):
        ctx.w32(b + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['DisplayedBuffer'], b)
    tex = ctx.hscratch(0x800)
    for off in range(0, 0x800, 4):
        ctx.w32(tex + off, rng.getrandbits(32))
    ctx.rets['GetTextureOffset'] = lambda m: tex
    tbl = ctx.sym['HintRecords']
    for off in range(0, 8 * 54, 2):
        ctx.w16(tbl + off, rng.choice([0, 1, 0x10, 0x20, 0x40, 0x60, 0x80, 0xE0, rng.randrange(0, 0x100)]))
    return tex


def small_btn(ctx):
    """RightButtonHandler / DownButtonHandler / UpButtonHandler(a, b) with the cursor limits."""
    rng = ctx.rng
    st = _state(ctx)
    for off in (0x540, 0x542, 0x544, 0x546):
        ctx.w16(st + off, rng.choice([0, 0x20, 0x40, 0x100, 0x7FE0, 0x8000, 0xFFE0, rng.getrandbits(16)]))
    a = ctx.hscratch(0x30)
    ctx.w16(a + 0x14, rng.getrandbits(16))
    ctx.args[0] = a
    ctx.args[1] = ctx.hscratch(0x30)
    _rec(ctx, 4)


def button(ctx):
    """DrawButton(x, y, state, unused, text, flag)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    tex = _draw_state(ctx)
    x, y, s = ctx.hscratch(4), ctx.hscratch(4), ctx.hscratch(4)
    ctx.w16(x, rng.choice([0, 8, 0x100, rng.getrandbits(16)]))
    ctx.w16(y, rng.choice([0, 8, 0x80, 0xFFF0, rng.getrandbits(16)]))
    ctx.w16(s, rng.choice([0, 4, 5, 0xFFFF, rng.getrandbits(16)]))
    ctx.args[0], ctx.args[1], ctx.args[2] = x, y, s
    ctx.args[3] = rng.getrandbits(32)
    ctx.args[4] = _strings(ctx, 1)[0]
    ctx.args[5] = rng.choice([0, 1, 0x10000, 0x10001, rng.getrandbits(16)])


def button_c(ctx):
    """DrawCommandButton(x, y, c): c->h4 indexes the name table."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    _draw_state(ctx)
    x, y, c = ctx.hscratch(4), ctx.hscratch(4), ctx.hscratch(0x10)
    ctx.w16(x, rng.getrandbits(16))
    ctx.w16(y, rng.getrandbits(16))
    ctx.w16(c, rng.choice([0, 4, 5]))
    ctx.w16(c + 4, rng.choice([0, 1, 2, 7, 0x10, 0x20]))
    ctx.args[0], ctx.args[1], ctx.args[2] = x, y, c
    ctx.rets['DrawButton'] = lambda m: 0


def button_rec(ctx):
    """DrawCaptionButton / DrawStretchedButton(x, y, rec, unused)."""
    rng = ctx.rng
    _zstack(ctx)
    _big(ctx)
    _draw_state(ctx)
    x, y, c = ctx.hscratch(4), ctx.hscratch(4), ctx.hscratch(0x20)
    ctx.w16(x, rng.getrandbits(16))
    ctx.w16(y, rng.getrandbits(16))
    ctx.w16(c, rng.choice([0, 4]))
    ctx.w16(c + 2, rng.choice([0, 1, 2, 5, 0x10]))
    ctx.w16(c + 0x14, rng.choice([0, 1, 0xFFFF, 5]))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = x, y, c, rng.getrandbits(32)
    ctx.rets['DrawButton'] = lambda m: 0


def toggle_rec(ctx):
    """ToggleSelectedRecord(rec): rec->f14 sometimes already in the list of four."""
    rng = ctx.rng
    st = _state(ctx)
    r = ctx.hscratch(0x20)
    v = rng.choice([0, 1, 5, 0xFF, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(r + 0x14, v)
    for i in range(4):
        ctx.w16(st + 0x4E8 + 2 * i, rng.choice([0xFF, 0xFF, v, 1, 2, rng.getrandbits(16)]))
    ctx.args[0] = r


def pic_slot(ctx):
    """StorePictureSlot(data, name) / StoreSubPictureSlot(data, name)."""
    rng = ctx.rng
    _state(ctx, 0x9430)
    name = ctx.hscratch(0x20)
    ctx.wbytes(name, rng.choice([b'0', b'7', b'299', b'300', b'12', b'x255', b'x0', b'1', b'#17', b'299x', b'x']) + b'\0')
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = name
    ctx.rets['ParseDecimal'] = lambda m: m.rng.choice([0, 1, 5, 255, 256, 299, 300, 0x10000 + 7, m.rng.getrandbits(8)])


def upload(ctx):
    """DrawPackedPicture32(x, y, src)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx, 0x9430)
    ctx.args[0] = rng.choice([0, 0x20, 0xFFE0, 0x7FF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x20, 0xFFE0, rng.getrandbits(16)])
    ctx.args[2] = rng.choice([0, ctx.hscratch(0x40)])


def grid(ctx):
    """DrawPictureGrid(x0, y0, pos): pos points at two s16."""
    rng = ctx.rng
    _big(ctx)
    p = ctx.hscratch(8)
    ctx.w16(p, rng.choice([0, 1, 31, 32, 33, 0x1F0, 0x280, 0x27F, 0xFFE0, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(p + 2, rng.choice([0, 1, 31, 32, 0x1D0, 0x1E0, 0xFFE0, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[2] = p
    ctx.rets['DrawPackedPicture32'] = lambda m: 0


def big_pic(ctx):
    """DrawLargePicture(cx, cy, w, h, which)."""
    rng = ctx.rng
    _zstack(ctx)
    st = _big(ctx)
    ctx.args[0] = rng.choice([0, 0x80, 0xA0, 0xFFF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x78, 0xFFF0, rng.getrandbits(16)])
    ctx.args[2] = rng.choice([0, ONE_, 0x1666, 0x2000, 0xFFFF, rng.randrange(0, 0x3000)])
    ctx.args[3] = rng.choice([0, ONE_, 0x1666, 0x2000, rng.randrange(0, 0x3000)])
    ctx.args[4] = rng.choice([0, 1, 5, 0xFF, 0x10000, 0x10001, rng.getrandbits(8)])
    ctx.w32(st + 0x4D4, rng.choice([0, ctx.r32(st + 0x554 + 4 * (ctx.args[4] & 0xFFFF))]))


ONE_ = 4096


def sprite_or_model(ctx):
    """DrawRecordImage(x, y, rec, obj)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    _draw_state(ctx)
    rec = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(rec + off, rng.getrandbits(32))
    ctx.w16(rec, (ctx.r32(rec) & ~7) | rng.choice([0, 1, 2, 2, 3, 4, 5, 6, 7]))
    ctx.args[0] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[1] = rng.choice([0, 0x20, 0xFFF0, rng.getrandbits(16)])
    ctx.args[2] = rec
    ctx.args[3] = ctx.hscratch(0x30)
    ctx.rets['GetTextureOffset'] = lambda m: ctx.sym['HintRecords']
    ctx.w32(ctx.sym['SpinAngle0'], rng.getrandbits(32))


def has_picture(ctx):
    rng = ctx.rng
    for i in range(0x100):
        ctx.w8(ctx.sym['GlobalByteTable'] + i, rng.choice([0, 0, 1, 2]))
    ctx.args[0] = rng.choice([0, 1, 2, 5, 6, 11, 12, 13, 16, 17, 23, 24, 25, 26, 0x1A, 0x10001, rng.getrandbits(5)])
    ctx.rets['MapEventIdToIndex'] = lambda m: m.rng.choice([0, 1, 5, 0xFF, 0x100, 0x10003, m.rng.getrandbits(8)])


def line(ctx):
    """DrawRecordListLine(yp, unused, item, page)."""
    rng = ctx.rng
    _zstack(ctx)
    _big(ctx)
    _draw_state(ctx)
    recs = _rec(ctx, 4)
    for r in recs:
        ctx.w8(r + 0xB, rng.choice([0, 0x80, 0xFF, rng.getrandbits(8)]))
        ctx.w16(r, rng.choice([0x0C00, 0x0C00 | 6 << 9, 6 << 9, 0, 0x5555, rng.getrandbits(16)]))
    yp = ctx.hscratch(4)
    ctx.w16(yp, rng.choice([0, 0x40, 0x80, 0xC0, 0x100, 0x140, 0x1C0, 0xFFC0, rng.getrandbits(16)]))
    item = ctx.hscratch(0x30)
    ctx.w16(item, rng.choice([0, 4, 4, 4, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(item + 0x14, rng.getrandbits(16))
    page = _page(ctx)
    ctx.w16(page + 0x14, rng.getrandbits(16))
    ctx.w8(page + 0xA, rng.choice([0, 0, 0, 1, rng.getrandbits(8)]))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = yp, rng.getrandbits(32), item, page
    ctx.rets['RecordKindHasPicture'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['MapEventIdToIndex'] = lambda m: m.rng.choice([0, 1, 5, 0xFF, 0x100, m.rng.getrandbits(8)])
    ctx.rets['DrawRecordImage'] = lambda m: 0
    for i in range(0x100):
        ctx.w8(ctx.sym['GlobalByteTable'] + i, rng.getrandbits(8))
    ctx.w32(ctx.sym['ValueLabelText'], rng.choice(_strings(ctx, 2)))


def group(ctx):
    """LoadRecordGroup(rec): rec[5] is the group record."""
    rng = ctx.rng
    _big(ctx)
    rec = ctx.hscratch(0x20)
    ctx.w8(rec + 5, rng.getrandbits(8))
    ctx.args[0] = rec
    g = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(g + off, rng.getrandbits(32))
    ctx.w16(g, rng.choice([0x2000, 0x2005, 0x4000, 0, 0x23FF, 0x2400, rng.getrandbits(16)]))
    ctx.w16(g + 0xA, rng.choice([0x40, 0, 0x41, 0xFF, rng.getrandbits(16)]))
    ctx.rets['GetEventGroup'] = lambda m: 0 if m.rng.random() < 0.2 else g


def detail(ctx):
    """DrawRecordDetail(pidx, a1, a2, rec, mode, arg, sel, extra)."""
    rng = ctx.rng
    _zstack(ctx)
    st = _big(ctx)
    _draw_state(ctx)
    rec = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(rec + off, rng.getrandbits(32))
    ctx.w16(rec, rng.choice([0, 0x2000, 0x2008, 0x8000, 0xA008, 0x2000 | (1 << 3), 0x8000 | (1 << 3), rng.getrandbits(16)]))
    ctx.rets['LookupLevelPair'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['GetEventPositionHalfword'] = lambda m: m.rng.choice([0, 1, 5, 0x3FF, 0x10005])
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 4, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(st + 0x1E, rng.choice([0, 1, 2]))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 5, 7, 0x10001])
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = rng.getrandbits(32)
    ctx.args[3] = rec
    ctx.args[4] = rng.choice([2, 2, 5, 6, 7, 0, 1, 3, 4, 8, 0x10005, 0x10002])
    ctx.args[5] = rng.choice([0, 1, 0x40, 0x3F, 0xFF, 0x10001, rng.getrandbits(8)])
    ctx.args[6] = rng.choice([0xFF, 0xFF, 0, 5, 0x100, 0x3FF, 0x10005])
    ctx.args[7] = rng.getrandbits(32)
    ctx.rets['DrawPictureGrid'] = lambda m: 0
    ctx.rets['DrawLargePicture'] = lambda m: 0


def dispatch(ctx):
    """DrawListItem(a0, a1, item, page)."""
    rng = ctx.rng
    _zstack(ctx)
    _state(ctx)
    recs = _rec(ctx, 3)
    for r in recs:
        ctx.w8(r + 0xB, rng.getrandbits(8))
    item = ctx.hscratch(0x30)
    ctx.w16(item, rng.choice([0, 4, 4, 5, rng.getrandbits(16)]))
    ctx.w16(item + 0x14, rng.getrandbits(16))
    page = ctx.hscratch(0x30)
    ctx.w16(page + 0x20, rng.choice([0, 1, 2, 3, 4, 0xFFFF]))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = ctx.hscratch(8), rng.getrandbits(32), item, page
    for f in ('DrawRecordListLine', 'DrawRecordDetail', 'SetButtonCodes'):
        ctx.rets[f] = lambda m: 0


def init_ovl(ctx):
    """InitBatComputer(a0): the entry point that loads everything."""
    rng = ctx.rng
    _zstack(ctx)
    ctx.w16(ctx.sym['RememberedBatcompId'], rng.choice([0xFF, 0xFF, 0, 5]))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2]))
    state = ctx.hscratch(0x9430)
    for off in range(0, 0x9430, 4):
        ctx.w32(state + off, rng.getrandbits(32))
    big = [ctx.hscratch(0x100)]
    allocs = [state, ctx.hscratch(0x100), ctx.hscratch(0x100), ctx.hscratch(0x100)]
    seq = iter(allocs)
    def alloc(m):
        n = getattr(m, '_nalloc', 0)
        m._nalloc = n + 1
        if m.rng.random() < 0.02:
            return 0
        return state if n == 0 else m.rng.choice(allocs[1:])
    ctx.rets['AllocMemory'] = alloc
    ctx.rets['AllocVramRegionMode2'] = lambda m: m.rng.choice([1] * 12 + [0, 0x10000])
    ctx.rets['AllocVramSlot'] = lambda m: m.rng.choice([1] * 12 + [0, 0x10000])
    ctx.rets['LoadMessagesByIdKind'] = lambda m: m.rng.choice([0] * 14 + [1])
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 1, 0x100, 0x1000] + [0x100] * 10)
    ctx.rets['LoadSubFile'] = lambda m: m.rng.choice([0] * 14 + [1])
    vt = ctx.hscratch(0x40)
    for off, name in ((0, 'AllocSaveSlotBuffer'), (4, 'FreeSaveSlotBuffer')):
        ctx.w32(vt + off, ctx.sym[name])
    ctx.rets['LoadEntryToBuffer'] = lambda m: vt
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 0x200, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['ViewerFlags'], rng.getrandbits(16))
    ctx.w16(ctx.sym['PadHeldState'], rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 1, 0x10, rng.getrandbits(16)])
    ctx.rets['InitScreen'] = lambda m: 0
    ctx.rets['NextMessageSerial'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['NextMemorySerial'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['NextModelGeneration'] = lambda m: m.rng.getrandbits(8)


def exit_ovl(ctx):
    rng = ctx.rng
    _big(ctx)
    ctx.w32(ctx.r32(ctx.sym['BatCompStateBlock']), rng.getrandbits(32))
    ctx.w16(ctx.r32(ctx.sym['BatCompStateBlock']) + 4, rng.getrandbits(16))
    ctx.w16(ctx.r32(ctx.sym['BatCompStateBlock']) + 6, rng.getrandbits(16))


def frame(ctx):
    """UpdateBatComputer(): the per frame update."""
    rng = ctx.rng
    st = _big(ctx)
    ctx.w16(st + 0x4DC, rng.choice([0, 1]))
    ctx.w16(st + 0x10, rng.getrandbits(16))
    ctx.w16(st + 0x12, rng.getrandbits(16))
    ctx.w16(st + 0x1C, rng.choice([0xFFFF, 5, 0]))
    ctx.w8(st + 0x1A, rng.getrandbits(8))
    ctx.w8(st + 0x1B, rng.getrandbits(8))
    for n in ('ClockHours', 'ClockMinutes', 'ClockSeconds', 'MissionProgress', 'D_800D28AE'):
        ctx.w8(ctx.sym[n], rng.choice([0, 1, 5, 0x20, 0x21, 0x3B, 0xFF, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0xFFFF, 0xFFFF, 5, 0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['MessageRecordCount'], rng.choice([0, 0, 1, 3]))
    ctx.w16(ctx.sym['MessageCopyMode'], rng.getrandbits(16))
    ctx.w16(ctx.sym['MessageScanIndex'], rng.getrandbits(16))
    ctx.rets['GetCurrentMenu'] = lambda m: m.rng.choice([ctx.sym['BcMenuAlt'], 0x80100000, 0])


def ovl4_call(ctx):
    """StartMinigame(a, b) / CallMinigameUpdate() / CallMinigameExit(a, b): the table of the minigame overlay."""
    rng = ctx.rng
    _big(ctx)
    tbl = ctx.hscratch(0x60)
    for off, nm in ((0x40, 'InitNostalgia'), (0x44, 'ExitNostalgia'), (0x48, 'UpdateNostalgia')):
        ctx.w32(tbl + off, ctx.sym[nm])
    ctx.rets['LoadEntryToBuffer'] = lambda m: 0 if m.rng.random() < 0.3 else tbl
    if len(ctx.args) >= 2:
        ctx.args[0] = rng.getrandbits(32)
        ctx.args[1] = rng.getrandbits(32)


def message(ctx):
    """ShowSlotLineMessage() / ShowDriverMessage(a) / RunDriverAction(a)."""
    rng = ctx.rng
    st = _big(ctx)
    ctx.w16(st + 0x4DE, rng.choice([0xFFFF, 0, 1, 7]))
    ctx.w32(ctx.sym['CardSlotLabelFormat'], _fmt(ctx))
    if ctx.args:
        ctx.args[0] = rng.choice([0, 1, 0x11, 0x10, 5, rng.getrandbits(16)])
    ctx.w16(ctx.sym['PadHeldState'], rng.getrandbits(16))
    ctx.rets['ShowLine'] = lambda m: 0


def _fmt(ctx):
    a = ctx.hscratch(0x20)
    ctx.wbytes(a, ctx.rng.choice([b'LINE %d', b'N%d', b'%d']) + b'\0')
    return a


def clear_flag(ctx):
    _big(ctx)


def page_fn(ctx):
    """ConfirmPageHandler(page)."""
    rng = ctx.rng
    st = _big(ctx)
    _zstack(ctx)
    _draw_state(ctx)
    page = rng.choice([ctx.sym['BcMenuChoice'], ctx.hscratch(0x40)])
    if page != ctx.sym['BcMenuChoice']:
        for off in range(0, 0x40, 4):
            ctx.w32(page + off, rng.getrandbits(32))
    ctx.w16(page + 0x20, rng.choice([0, 1, 2, 3, 0xFFFF]))
    ctx.w16(page + 0x22, rng.getrandbits(16))
    ctx.w16(page + 0x14, rng.choice([0, 0x20, 0x40, 1, 0x1F, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['DriverMessageDone'], rng.choice([1, 1, 0, 2]))
    ctx.w16(ctx.sym['MinigamePadFlagsA'], rng.getrandbits(16))
    ctx.w16(ctx.sym['MinigamePadFlagsB'], rng.getrandbits(16))
    ctx.w32(ctx.sym['NoControllerText'], _fmt(ctx))
    ctx.w16(ctx.sym['PadHeldState'], rng.getrandbits(16))
    ctx.args[0] = page
    for n in ('FormatCardCritical', 'CheckCard'):
        ctx.rets[n] = (lambda m: m.rng.choice([0, 0, 1, 0x10000, 5]))


def choice_fn(ctx):
    """ConfirmItemChosen(item, page) / GameSlotSelected(item)."""
    rng = ctx.rng
    st = _big(ctx)
    _zstack(ctx)
    item = ctx.hscratch(0x30)
    ctx.w16(item + 0x14, rng.getrandbits(16))
    ctx.args[0] = item
    if len(ctx.args) > 1:
        ctx.args[1] = ctx.hscratch(0x40)
    ctx.w16(ctx.sym['PadHeldState'], 0xFFFF if rng.random() < 0.7 else rng.getrandbits(16))
    ctx.rets['@held_free_after'] = rng.choice([1, 2, 3, 5])
    ctx.rets['VSync'] = lambda m: 0
    ctx.rets['RunDriverAction'] = lambda m: 0
    ctx.rets['ShowDriverMessage'] = lambda m: 0


def pads(ctx):
    """PollControllersForMenu()."""
    rng = ctx.rng
    _big(ctx)
    ctx.w16(ctx.sym['MinigamePadFlagsA'], rng.getrandbits(16))
    ctx.w16(ctx.sym['MinigamePadFlagsB'], rng.getrandbits(16))
    ctx.rets['CheckCard'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 5])


def load_menu(ctx):
    """LoadMenuDataFile()."""
    rng = ctx.rng
    st = _big(ctx)
    ctx.w32(st + 0x550, rng.choice([0, 0, 0x80123456]))
    ctx.rets['LoadSubFile'] = lambda m: m.rng.choice([0, 0, 0, 1])


SETUPS = {
    'RightButtonHandler': small_btn,
    'DownButtonHandler': small_btn,
    'UpButtonHandler': small_btn,
    'DrawButton': button,
    'DrawCommandButton': button_c,
    'DrawCaptionButton': button_rec,
    'DrawStretchedButton': button_rec,
    'ToggleSelectedRecord': toggle_rec,
    'StorePictureSlot': pic_slot,
    'StoreSubPictureSlot': pic_slot,
    'DrawPackedPicture32': upload,
    'DrawPictureGrid': grid,
    'DrawLargePicture': big_pic,
    'DrawRecordImage': sprite_or_model,
    'RecordKindHasPicture': has_picture,
    'DrawRecordListLine': line,
    'LoadRecordGroup': group,
    'DrawRecordDetail': detail,
    'DrawListItem': dispatch,
    'InitBatComputer': init_ovl,
    'ExitBatComputer': exit_ovl,
    'UpdateBatComputer': frame,
    'ApplyPendingSpawnKind': lambda ctx: ctx.w16(ctx.sym['RememberedBatcompId'], ctx.rng.getrandbits(16)),
    'StartMinigame': ovl4_call,
    'CallMinigameUpdate': ovl4_call,
    'CallMinigameExit': ovl4_call,
    'ShowSlotLineMessage': message,
    'ShowDriverMessage': message,
    'ClearSlotFlag': clear_flag,
    'RunDriverAction': message,
    'ConfirmPageHandler': page_fn,
    'ConfirmItemChosen': choice_fn,
    'GameSlotSelected': choice_fn,
    'PollControllersForMenu': pads,
    'OpenControllerMenu': lambda ctx: None,
    'LoadMenuDataFile': load_menu,
}
