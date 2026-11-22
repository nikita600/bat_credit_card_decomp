"""difftest setups for src/reimpl/ovl2/ovl2_text_8009B620.c (OVERLAY2 flashes, minimap, HUD helpers), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""

STACK_ARGS = {'DrawCentredText': {1: 0}, 'QueueFlatQuad': {0: 0, 1: 8, 2: 3}, 'GetCurrentLevelStartWorldPos': {0: 0}, 'DrawRotatedTexturedQuad': {0: 0, 1: 6, 2: 3}, 'ScaleMatrixL': {0: [(0, 18), (20, 12)]}}


def _flash_table(ctx, n=4):
    rng = ctx.rng
    base = ctx.sym['FlashRecords']
    for i in range(n):
        o = base + i * 20
        for off in range(0, 20, 4):
            ctx.w32(o + off, rng.getrandbits(32))
        ctx.w16(o + 0xA, rng.choice([0xFFFF, 0, 1, 2, 5, 0x7FFF]))
        ctx.w16(o + 0xC, rng.choice([0, 0, 1, 3, 4]))
        lo, hi = sorted((rng.getrandbits(8), rng.getrandbits(8)))
        for k in (0xE, 0x10, 0x12):
            a, b = sorted((rng.getrandbits(8), rng.getrandbits(8)))
            ctx.w8(o + k, a)
            ctx.w8(o + k + 1, b)


def id_listed(ctx):
    """IsActorIdListed(actor): the id table ActorIdTable (0xFFFF terminated, 4 byte entries) holds the actor's id or not."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 5, 20])
    ids = [rng.randrange(0, 0xFFFF) for _ in range(n)]
    base = ctx.sym['ActorIdTable']
    for i, v in enumerate(ids):
        ctx.w16(base + 4 * i, v)
        ctx.w16(base + 4 * i + 2, rng.getrandbits(16))
    ctx.w16(base + 4 * n, 0xFFFF)
    a = ctx.hscratch(0x98)
    blk = ctx.hscratch(8)
    ctx.w32(a + 0x68, blk)
    want = rng.choice(ids) if ids and rng.random() < 0.6 else rng.choice([0, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(blk + 2, want)
    ctx.w16(blk, rng.getrandbits(16))
    ctx.args[0] = a


def _tex_block(ctx, size=0x800):
    """A texture page block that GetTextureOffset hands out."""
    blk = ctx.hscratch(size)
    for off in range(0, size, 4):
        ctx.w32(blk + off, ctx.rng.getrandbits(32))
    ctx.rets['GetTextureOffset'] = lambda m, v=blk: v


def minimap_disc(ctx):
    """DrawMinimapDisc(actor, b, p): flag bit 2, angle at p + 0x12, scroll offsets around +-14, colour state variables."""
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    ctx.w32(a + 0x58, rng.getrandbits(32) | (4 if rng.random() < 0.85 else 0) & 0xFFFFFFFF)
    if rng.random() < 0.15:
        ctx.w32(a + 0x58, ctx.r32(a + 0x58) & ~4)
    p = ctx.hscratch(0x20)
    ctx.w16(p + 0x12, rng.choice([0, 0x400, 0x800, 0xC00, 0xFFF, 0x1000, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    v = lambda: rng.choice([0, 1, -1, 13, 14, 15, -13, -14, -15, 40, -40, 100, rng.randrange(-60, 60)]) & 0xFFFF
    ctx.w16(ctx.sym['MinimapCenterX'], v())
    ctx.w16(ctx.sym['MinimapCenterZ'], v())
    ctx.w8(ctx.sym['MissionProgress'], rng.choice([0, 1, 6, 7, 8, 200]))
    ctx.w8(ctx.sym['ClockSeconds'], rng.getrandbits(8))
    x = rng.getrandbits(8)
    ctx.rets['GetMissionTableByte'] = lambda m, v=x: v
    ctx.rets['GetCurrentLevelId'] = lambda m, v=rng.choice([x, x, x, rng.getrandbits(16), x | 0x100]): v
    ctx.rets['GetVectorAngle'] = lambda m, v=rng.choice([0, 0x400, 0x800, 0xC00, rng.getrandbits(12), rng.getrandbits(15)]): v
    for off in range(0, 0x10, 4):
        ctx.w32(ctx.sym['HudQuadRect'] + off, rng.getrandbits(32))
    _tex_block(ctx, 0x1000)
    ctx.args[:3] = [a, rng.getrandbits(16), p]


def hud_row(ctx):
    """DrawHudQuadRow(count, base): halfword arguments in range."""
    rng = ctx.rng
    _tex_block(ctx, 0x400)
    ctx.args[0] = rng.choice([0, 1, 2, 5, -1 & 0xFFFFFFFF, -3 & 0xFFFFFFFF, 20, 0x7FFF])
    if ctx.args[0] == 0x7FFF:
        ctx.args[0] = 3
    ctx.args[1] = rng.choice([0, 1, 5, -1 & 0xFFFFFFFF, -2 & 0xFFFFFFFF, rng.randrange(0, 30)])


def prim_quad(ctx):
    """AddHudTexturedQuad(out, base): the primitive buffer has room (or not, with the limit at +0xA7 / +0xA8 / +0xA9), 16 byte
    picture records at base, frame selectors in HudPictureIndices."""
    rng = ctx.rng
    buf = ctx.hscratch(0x100)
    cur = buf
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], cur)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], cur + rng.choice([0, 0xA7, 0xA8, 0xA9, 0xAA, 0x200, 0x1000]))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3, 0xFF]))
    pics = ctx.hscratch(0x100)
    for off in range(0, 0x100, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    for i in range(8):
        ctx.w16(ctx.sym['HudPictureIndices'] + 2 * i, rng.choice([0, 1, 2, 3, 15, -1 & 0xFFFF]) if i < 4 else rng.randrange(0, 8))
    for off in range(0, 0xA8, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.args[:2] = [ctx.hscratch(8), pics + 16]


def text_box(ctx):
    """DrawHudBoxFrame(slot, blend, pics, colA, colB): box records 0..3 (flag 0x4000 or not), picture records with
    width/height bytes, a primitive buffer with room (or not), the ordering table word at CurrentOrderingTable."""
    rng = ctx.rng
    buf = ctx.hscratch(0x100)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], buf)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], buf + rng.choice([0xA7, 0xA8, 0xA9, 0x200, 0x1000, 0x1000, 0x1000]))
    ot = ctx.hscratch(16)
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ot, rng.getrandbits(32))
    ctx.w32(buf, rng.getrandbits(32))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    pics = ctx.hscratch(0x100)
    for off in range(0, 0x100, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    for i in range(8):
        ctx.w16(ctx.sym['HudPictureIndices'] + 2 * i, rng.randrange(0, 12))
    for i in range(4):
        ctx.w16(ctx.sym['FlashRecords'] + 20 * i + 8, rng.getrandbits(16))
        ctx.w16(ctx.sym['FlashRecords'] + 20 * i + 4, rng.getrandbits(16))
        ctx.w16(ctx.sym['FlashRecords'] + 20 * i + 6, rng.getrandbits(16))
    for i in range(4 * 6):
        ctx.w16(ctx.sym['HudBoxRows'] + 2 * i, rng.randrange(0, 12))
    ca, cb = ctx.hscratch(8), ctx.hscratch(8)
    for k in range(3):
        ctx.w8(ca + k, rng.getrandbits(8))
        ctx.w8(cb + k, rng.getrandbits(8))
    blend = rng.choice([0, 1, 0x80, 0x100, 0x101, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16), rng.randrange(0, 0x200)])
    ctx.args[:5] = [rng.randrange(0, 4), blend, pics, ca, cb]


def bar(ctx):
    """DrawHudBar(box, value, pics, flag): the bar value is a halfword (also negative / past 255 cells), the primitive
    buffer holds room for two quads (or none / one), the real AddHudTexturedQuad hands them out."""
    rng = ctx.rng
    buf = ctx.hscratch(0x200)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], buf)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], buf + rng.choice([0x200, 0x200, 0x200, 0x28 + 0xA8, 0x28 + 0xA7, 0xA8, 0xA9]))
    for off in range(0, 0x80, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ot = ctx.hscratch(16)
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ot, rng.getrandbits(32))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    pics = ctx.hscratch(0x100)
    for off in range(0, 0x100, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    for k in range(0, 0x100, 16):
        if rng.random() < 0.6:     # sane widths: the bar cell size is (width - 10) / 6
            ctx.w8(pics + k, rng.randrange(0, 40))
            ctx.w8(pics + k + 4, rng.randrange(0, 140))
    for i in range(8):
        ctx.w16(ctx.sym['HudPictureOffsetTable'] + 2 * i, rng.randrange(0, 12))
        ctx.w16(ctx.sym['HudPictureIndices'] + 2 * i, rng.randrange(0, 12))
    box = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(box + off, rng.getrandbits(32))
    value = rng.choice([0, 1, 59, 60, 61, 119, 120, 121, 300, 15299, 15300, 0x7FFF, 0x8000, 0xFFFF, 0xFFC4, rng.getrandbits(16), rng.randrange(0, 600)])
    ctx.args[:4] = [box, value, pics, rng.choice([0, 1, 0x10000 & 0xFFFF, 0xFFFF, rng.getrandbits(16)])]


def clock(ctx):
    """DrawHudClock(x, y): halfword coordinates; hours/minutes/colon state randomised (also 99 minutes, hour 24+)."""
    rng = ctx.rng
    _tex_block(ctx, 0x400)
    ctx.w8(ctx.sym['ClockHours'], rng.choice([0, 5, 6, 10, 11, 12, 28, 0xFF, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['ClockMinutes'], rng.choice([0, 1, 9, 10, 11, 59, 99, 0xFF, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['ClockSeconds'], rng.getrandbits(8))
    for i in range(5):
        ctx.w8(ctx.sym['HudOffsetTable'] + i, rng.choice([0, 8, 16, -3 & 0xFF, 0x7F, 0x80, rng.getrandbits(8)]))
    ctx.args[0] = rng.choice([0, 100, -5 & 0xFFFFFFFF, 0x7FF0, rng.randrange(0, 320)])
    ctx.args[1] = rng.choice([0, 20, -1 & 0xFFFFFFFF, rng.randrange(0, 240)])


def hud_pics(ctx):
    """DrawHudPictures(pics): the two selections are -1 or small indices; HudPictureBlocks picks the picture block."""
    rng = ctx.rng
    pics = ctx.hscratch(0x200)
    for off in range(0, 0x200, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['HudLeftPicture'], rng.choice([-1 & 0xFFFFFFFF, -1 & 0xFFFFFFFF, 0, 1, 5, 9]))
    ctx.w32(ctx.sym['HudRightPicture'], rng.choice([-1 & 0xFFFFFFFF, -1 & 0xFFFFFFFF, 0, 1, 5, 9]))
    for i in range(8):
        ctx.w16(ctx.sym['HudPictureBlocks'] + 2 * i, rng.randrange(0, 12))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    ctx.args[0] = pics


def hud_boxes(ctx):
    """DrawHudClockAndBoxes(pics, x, y): box records 5 and 6 random; halfword offsets."""
    rng = ctx.rng
    pics = ctx.hscratch(0x300)
    for off in range(0, 0x300, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    for i in range(8):
        for off in range(0, 20, 4):
            ctx.w32(ctx.sym['FlashRecords'] + 20 * i + off, rng.getrandbits(32))
    for i in range(8 * 6):
        ctx.w16(ctx.sym['HudBoxRows'] + 2 * i, rng.randrange(0, 12))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    ctx.args[:3] = [pics, rng.choice([0, 10, -10 & 0xFFFF, 0x7FFF, rng.randrange(0, 300)]), rng.choice([0, 10, -10 & 0xFFFF, rng.randrange(0, 240)])]


def hud_counters(ctx):
    """DrawHudCounters(pics): level state block bytes drawn at random, level 0..3 (the cases 1 / 2 are separate branches)."""
    rng = ctx.rng
    pics = ctx.hscratch(0x600)
    for off in range(0, 0x600, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    base = ctx.sym['AreaVariant']
    for off in range(0, 0x70):
        ctx.w8(base + off, rng.getrandbits(8))
    ctx.w8(base, rng.choice([0, 1, 2, 3]))
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, -1 & 0xFFFF, 0x1000, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.args[0] = pics


def gauge(ctx):
    """DrawHudGauge(pics, rgb, v2, v1, x, y): u16 values up to 150 (10 cells) and beyond, offsets as halfwords."""
    rng = ctx.rng
    pics = ctx.hscratch(0x300)
    for off in range(0, 0x300, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    for i in range(8):
        ctx.w16(ctx.sym['HudGadgetPictureTable'] + 2 * i, rng.randrange(0, 12))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    val = lambda: rng.choice([0, 1, 2, 3, 14, 15, 16, 17, 29, 30, 44, 45, 59, 60, 149, 150, 151, 0xFFFF, rng.randrange(0, 160), rng.randrange(0, 160)])
    ctx.args[:6] = [pics, ctx.hscratch(16), val(), val(), rng.choice([0, 10, 0xFFF6, 0x7FFF, 0x8000, rng.randrange(0, 320)]),
                    rng.choice([0, 10, 0xFFF6, rng.randrange(0, 240)])]


def gauge_update(ctx):
    """UpdatePlayerHudGauge(pics, actor): flag bit 4 / state bytes 0x5C..0x5E select the set, timer and previous set random;
    the shown value starts around the start / target bytes of the definition."""
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    for off in range(0, 0x98, 4):
        ctx.w32(a + off, rng.getrandbits(32))
    if rng.random() < 0.6:
        ctx.w32(a + 0x58, ctx.r32(a + 0x58) & ~0x10)
    for k in (0x5C, 0x5D, 0x5E):
        if rng.random() < 0.5:
            ctx.w8(a + k, 0)
    d = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(d + off, rng.getrandbits(32))
    for k in range(0x1C, 0x22):
        ctx.w8(d + k, rng.choice([0, 1, 2, 3, 10, 50, 100, 150, 255, rng.getrandbits(8)]))
    ctx.w32(a + 0x64, d)
    ctx.w8(ctx.sym['HudMessageTimer'], rng.choice([0, 0, 1, 2, 0x50, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['HudMessageId'], rng.choice([0, 1, 2, 3, 4, 5, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['HudGaugeValue'], rng.choice([0, 1, 2, 3, 9, 10, 11, 49, 50, 51, 99, 100, 101, 255, 256, 0xFFFF, rng.getrandbits(16)]))
    ctx.args[:2] = [ctx.hscratch(16), a]


def frame_quads(ctx):
    """DrawHudBoxFrames(): the four box ids (also 4 with SharedBossHitPoints on both sides of 0), box records random, room for 0..4 quads."""
    rng = ctx.rng
    buf = ctx.hscratch(0x200)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], buf)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], buf + rng.choice([0x28 * 4 + 0xA8, 0x200, 0xA8, 0xA9, 0x28 + 0xA8, 0x28 + 0xA9, 0x50 + 0xA8, 0x50 + 0xA9, 0x78 + 0xA8, 0x78 + 0xA9, 0x1000]))
    ot = ctx.hscratch(16)
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ot, rng.getrandbits(32))
    for off in range(0, 0x80, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    for i in range(4):
        ctx.w16(ctx.sym['HudBoxIds'] + 2 * i, rng.choice([4, 0, 1, 2, 3, 5, 6, 7, rng.randrange(0, 8)]))
    ctx.w16(ctx.sym['SharedBossHitPoints'], rng.choice([0, 1, -1 & 0xFFFF, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    for i in range(8):
        for off in range(0, 20, 4):
            ctx.w32(ctx.sym['FlashRecords'] + 20 * i + off, rng.getrandbits(32))
    for i in range(8 * 6):
        ctx.w16(ctx.sym['HudBoxRows'] + 2 * i, rng.randrange(0, 12))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    blk5 = ctx.hscratch(0x300)
    blk6 = ctx.hscratch(0x300)
    for off in range(0, 0x300, 4):
        ctx.w32(blk5 + off, rng.getrandbits(32))
        ctx.w32(blk6 + off, rng.getrandbits(32))
    ctx.rets['GetTextureOffset'] = lambda m, a=blk5, b=blk6: a if m.reg(4) == 5 else b


def sprite_scaled(ctx):
    """DrawHudPictureScaled(pics, x, y, scale): halfword x / y, u16 scale, effect state bytes around 0..2."""
    rng = ctx.rng
    pics = ctx.hscratch(0x300)
    for off in range(0, 0x300, 4):
        ctx.w32(pics + off, rng.getrandbits(32))
    for i in range(8):
        ctx.w16(ctx.sym['HudFramePictureTable'] + 2 * i, rng.randrange(0, 12))
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 2, 3]))
    ctx.w8(ctx.sym['MissionProgress'], rng.choice([0, 1, 2, 3]))
    ctx.w8(ctx.sym['ClockSeconds'], rng.getrandbits(8))
    ctx.args[:4] = [pics, rng.choice([0, 100, 0xFFF0, 0x7FFF, rng.randrange(0, 320)]), rng.choice([0, 50, 0xFFF0, rng.randrange(0, 240)]),
                    rng.choice([0, 0x1000, 0x800, 0xFFFF, rng.getrandbits(16)])]


def _hud_texts(ctx):
    rng = ctx.rng
    for i in range(8):
        st = ctx.hscratch(16)
        for k in range(6):
            ctx.w8(st + k, rng.choice([0x41 + i, 0x61 + k, 0x30 + k]))
        ctx.w8(st + 6, 0)
        ctx.w32(ctx.sym['TextStrings'] + 4 * i, st)
    for nm in ('ValueLabelText', 'OptionalValueText'):
        st = ctx.hscratch(16)
        for k in range(5):
            ctx.w8(st + k, 0x58 + k)
        ctx.w8(st + 5, 0)
        ctx.w32(ctx.sym[nm], st)


def _hud_menu(ctx, n):
    rng = ctx.rng
    items = ctx.hscratch(0x1C * 8 + 16)
    for off in range(0, 0x1C * 8, 4):
        ctx.w32(items + off, rng.getrandbits(32))
    for i in range(n):
        ctx.w16(items + 0x1C * i + 2, rng.randrange(0, 8))
        ctx.w16(items + 0x1C * i + 0x16, rng.choice([0, 5, -1 & 0xFFFF, rng.getrandbits(16)]))
    m = ctx.hscratch(16)
    ctx.w32(m + 4, items)
    ctx.w16(m + 8, n)
    return m, items


def hud_item_text(ctx):
    """DrawSelectedEntryText / DrawSelectedEntryValueText(a, b, item): item flags with and without bit 2 / bit 1, text index < 8."""
    rng = ctx.rng
    _hud_texts(ctx)
    m, items = _hud_menu(ctx, 2)
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, -1 & 0xFFFF, 0x1000, rng.getrandbits(16)]))
    ctx.args[:3] = [rng.getrandbits(16), rng.getrandbits(16), items]


def hud_menu_walk(ctx):
    """ClearMenuEntryFields / CountVisibleMenuEntries(menu): 0..8 entries with random flags."""
    m, items = _hud_menu(ctx, ctx.rng.choice([0, 1, 2, 5, 8]))
    ctx.args[0] = m


def level_gate(ctx):
    """SetHudRightPicture(v): CurrentLevelNumber at the special levels 2 and 9."""
    rng = ctx.rng
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([2, 9, 1, 3, 8, 10, rng.getrandbits(8)]))


def scroll_text(ctx):
    """DrawSlidingTitle(str): the extent comes from the native MeasureText, the scroll phase is signed."""
    rng = ctx.rng
    st = ctx.hscratch(16)
    for k in range(8):
        ctx.w8(st + k, 0x41 + k)
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, -1 & 0xFFFF, 16, 17, -16 & 0xFFFF, 0x1000, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.args[0] = st


def msg_colour(ctx):
    """SelectHudMessageColours(id): u16 argument, 0..6 and 0xFFFF."""
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFFFF, 0x100, ctx.rng.getrandbits(16)])


def rand_range(ctx):
    """RandomByteInRange(lo, hi): u8 bounds, hi = lo - 1 would divide by zero in the original."""
    rng = ctx.rng
    lo = rng.choice([0, 1, 0x7F, 0xFF, rng.getrandbits(8)])
    hi = rng.choice([lo, lo, min(lo + 1, 255), 0xFF, rng.getrandbits(8)])
    if hi == (lo - 1) & 0xFF:
        hi = lo
    ctx.args[0], ctx.args[1] = lo, hi


def flash_update(ctx):
    """UpdateScreenFlash(idx): index 0..3 (idx 0 draws the fill), the random helper returns a drawn byte."""
    rng = ctx.rng
    _flash_table(ctx)
    ctx.rets['RandomByteInRange'] = lambda m, v=rng.getrandbits(8): v
    ctx.args[0] = rng.choice([0, 0, 1, 2, 3])


def flash_start(ctx):
    """StartScreenFlash(idx, timer, rLo, rHi, gLo, gHi, bLo, bHi): the stack arguments are bytes, timer is a halfword."""
    rng = ctx.rng
    _flash_table(ctx)
    ctx.args[0] = rng.choice([0, 1, 2, 3])
    ctx.args[1] = rng.choice([0, 1, 5, 0x7FFF, -1 & 0xFFFFFFFF, -5 & 0xFFFFFFFF, rng.randrange(0, 100)])
    ctx.args[2], ctx.args[3] = rng.getrandbits(8), rng.getrandbits(8)
    for i in range(4, len(ctx.args)):
        ctx.args[i] = rng.getrandbits(8)


def nibble_write(ctx):
    """SetMinimapNibble(x, y, val): the buffer lies at level data + 0x9800; x may be negative (division rounds to zero)."""
    rng = ctx.rng
    buf = ctx.hscratch(0x400) + 0x100
    ctx.w32(ctx.sym['LevelDataBase'], buf - 0x9800)
    for off in range(-0x100, 0x300, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 63, -1 & 0xFFFFFFFF, -2 & 0xFFFFFFFF, -3 & 0xFFFFFFFF, -4 & 0xFFFFFFFF, -5 & 0xFFFFFFFF, rng.randrange(0, 64)])
    ctx.args[1] = rng.choice([0, 1, 2, 31, rng.randrange(0, 32)])
    ctx.args[2] = rng.choice([0, 0xF, 1, 5, 0xA, rng.randrange(0, 16), rng.randrange(0, 0x7FFF),
                              (-rng.randrange(1, 100)) & 0xFFFFFFFF])


def minimap(ctx):
    """BuildMinimapBuffer(): scene position and start position in cells near the borders of the 128 x 128 map; cells get
    random words, many with the type nibble 5."""
    rng = ctx.rng
    px = rng.choice([0, 3, 14, 15, 16, 60, 112, 113, 127, rng.randrange(0, 128)])
    pz = rng.choice([0, 3, 14, 15, 16, 60, 112, 113, 127, rng.randrange(0, 128)])
    if rng.random() < 0.8:
        buf = ctx.hscratch(0x400)
        ctx.w32(ctx.sym['LevelDataBase'], buf - 0x9800)
    else:
        ctx.w32(ctx.sym['LevelDataBase'], 0)
    obj = ctx.hscratch(0x40)
    pos = ctx.hscratch(0x10)
    ctx.w32(ctx.sym['CurrentScene'], obj)
    ctx.w32(obj + 0x38, pos)
    ctx.w32(pos, (px << 15) | rng.getrandbits(15))
    ctx.w32(pos + 8, (pz << 15) | rng.getrandbits(15))
    sx = rng.choice([px, px, px + 1, px - 1, px + 5, px - 5, px + 20, px - 20, px + 15, px + 16, px + 17, px - 15, px - 16, px - 14, rng.randrange(0, 128)])
    sz = rng.choice([pz, pz, pz + 1, pz - 1, pz + 5, pz - 5, pz + 20, pz - 20, pz + 15, pz + 16, pz + 17, pz - 15, pz - 16, pz - 14, rng.randrange(0, 128)])
    ctx.w32(0x80077FF0, (sx << 15) & 0xFFFFFFFF)
    ctx.w32(0x80077FF4, 0)
    ctx.w32(0x80077FF8, (sz << 15) & 0xFFFFFFFF)
    for zz in range(pz - 15, pz + 17):
        for xx in range(px - 15, px + 17):
            if 0 <= xx < 0x80 and 0 <= zz < 0x80:
                w = rng.choice([0, 0, 0x5000, 0x4000, 0x1000, 0xF, 0x10, rng.getrandbits(32)])
                ctx.w32(0x80010000 + 4 * (zz * 0x80 + xx), w | (rng.getrandbits(32) & 0xFFFF0000 if rng.random() < 0.5 else 0))
    tex = ctx.hscratch(8)
    ctx.w16(tex, rng.getrandbits(16))
    ctx.w16(tex + 2, rng.getrandbits(15))
    ctx.rets['GetTextureListA'] = lambda m, v=tex: v


def minimap_scroll(ctx):
    """UpdateMinimapScroll(): step PanelSlideStep and phase PanelSlidePhase around zero and ONE; the callback may be unset."""
    rng = ctx.rng
    step = rng.choice([0, 0x100, -0x100 & 0xFFFF, 0x7FFF, 0x8000, rng.getrandbits(16)])
    sstep = step - 0x10000 if step & 0x8000 else step
    phase = rng.choice([0, 0xF00, 0xFFF, 0x1000, 0x1001, 0x7FFF, 0x8000, 0xF000, rng.getrandbits(16),
                        (0x1000 - sstep) & 0xFFFF, (0x1001 - sstep) & 0xFFFF, (0xFFF - sstep) & 0xFFFF, (-sstep) & 0xFFFF,
                        (-sstep - 1) & 0xFFFF, (1 - sstep) & 0xFFFF])
    ctx.w16(ctx.sym['PanelSlideStep'], step)
    ctx.w16(ctx.sym['PanelSlidePhase'], phase)
    ctx.w32(ctx.sym['MinimapScrollCallback'], rng.choice([0, ctx.cb('MapScrollCb')]))


def _menu_at(ctx, addr, n, keys=8):
    """A HudMenu object at a fixed address: n entries with random flags and keys."""
    rng = ctx.rng
    items = ctx.hscratch(0x1C * 8 + 16)
    for off in range(0, 0x1C * 8, 4):
        ctx.w32(items + off, rng.getrandbits(32))
    for i in range(n):
        ctx.w16(items + 0x1C * i + 0x14, rng.randrange(-2, keys))
        ctx.w16(items + 0x1C * i, rng.choice([0, 0x4000, 0x2000, 0x6000, 0x4001, 0x2003, rng.getrandbits(16)]))
    ctx.w32(addr + 4, items)
    ctx.w16(addr + 8, n)
    return items


def item_find(ctx):
    """FindMenuEntry(menu, mask, key): entries with matching / non matching masks and keys."""
    rng = ctx.rng
    m = ctx.hscratch(16)
    n = rng.choice([0, 1, 2, 5, 8])
    _menu_at(ctx, m, n)
    ctx.args[:3] = [m, rng.choice([0x4000, 0x2000, 0x6000, 1, 3, 0, 0xFFFF, rng.getrandbits(16)]),
                    rng.choice([-2, -1, 0, 1, 2, 3, 7]) & 0xFFFFFFFF]


def item_lookup(ctx):
    """FindHudItem(mask, key): the first lookup finds an entry or not, the second likewise (per machine counter)."""
    rng = ctx.rng
    vals = [rng.choice([0, 0x80123450, 0x80123470]), rng.choice([0, 0x80123490])]

    def find(m, v=vals):
        k = getattr(m, 'find_calls', 0)
        m.find_calls = k + 1
        return v[k % 2]
    ctx.rets['FindMenuEntry'] = find
    ctx.args[:2] = [rng.choice([0x4000, 0x2000, 1, 0xFFFF, rng.getrandbits(16)]), rng.choice([0, 3, -1 & 0xFFFFFFFF, 7])]


def item_set(ctx):
    """SetHudItemValue(item, a1, a2, tbl): item may be NULL, key 0..31, masks with the key bit set or clear."""
    rng = ctx.rng
    it = ctx.hscratch(0x1C)
    for off in range(0, 0x1C, 4):
        ctx.w32(it + off, rng.getrandbits(32))
    key = rng.randrange(0, 32)
    ctx.w16(it + 0x14, key)
    tbl = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(tbl + off, rng.getrandbits(32))
    bit = 1 << key
    a1 = rng.getrandbits(32) & ~bit | (bit if rng.random() < 0.5 else 0)
    a2 = rng.getrandbits(32) & ~bit | (bit if rng.random() < 0.5 else 0)
    ctx.args[:4] = [it if rng.random() < 0.9 else 0, a1, a2, tbl]


def item_refresh(ctx):
    """RefreshHudItemLists(): the inventory block behind the scene object (+0x38 -> +0x64); item lookups alternate between NULL and entries."""
    rng = ctx.rng
    obj = ctx.hscratch(0x40)
    blk = ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    ctx.w8(blk + 0x27, rng.randrange(0, 32))
    ctx.w16(blk + 0x24, rng.choice([0, 1, 5]))
    holder = ctx.hscratch(0x70)
    ctx.w32(holder + 0x64, blk)
    ctx.w32(obj + 0x38, holder)
    ctx.w32(ctx.sym['CurrentScene'], obj)
    pat = [rng.choice([0, 0x80123450, 0x80123470]) for _ in range(5)]

    def find(m, v=pat):
        k = getattr(m, 'find_calls', 0)
        m.find_calls = k + 1
        return v[k % 5]
    ctx.rets['FindHudItem'] = find


def pane_reset(ctx):
    """ResetPaneSelection(pane): halfword at +0x22 and PaneScrollStep get cleared."""
    rng = ctx.rng
    a = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(a + off, rng.getrandbits(32))
    ctx.w16(ctx.sym['PaneScrollStep'], rng.getrandbits(16))
    ctx.args[0] = a


def panel_text(ctx):
    """DrawPanelDescription(sel): sel -1 or an index into the 6 byte rows of PanelTextIndices; panel phase PanelSlidePhase signed."""
    rng = ctx.rng
    _hud_texts(ctx)
    _tex_block(ctx, 0x400)
    for i in range(7):
        for k in range(3):
            ctx.w16(ctx.sym['PanelTextIndices'] + 6 * i + 2 * k, rng.randrange(0, 8))
    for off in range(0, 8, 4):
        ctx.w32(ctx.sym['PanelTitleRect'] + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['PanelTitleColour'], rng.getrandbits(32))
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, -1 & 0xFFFF, 0x1000, 0xFFF, 0x7FFF, 0x8000, 0xF000, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([-1 & 0xFFFFFFFF, -1 & 0xFFFFFFFF, 0, 1, 2, 3, 6])


def _inventory(ctx):
    """Scene object -> +0x38 -> +0x64 inventory block with random bytes; returns the block."""
    rng = ctx.rng
    obj = ctx.hscratch(0x40)
    blk = ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    holder = ctx.hscratch(0x70)
    ctx.w32(holder + 0x64, blk)
    ctx.w32(obj + 0x38, holder)
    ctx.w32(ctx.sym['CurrentScene'], obj)
    return blk


def gadget_screen(ctx):
    """DrawGadgetSelectionScreen(): inventory bytes 0x1C..0x21, three line records, panel phase."""
    rng = ctx.rng
    _hud_texts(ctx)
    _tex_block(ctx, 0x400)
    _inventory(ctx)
    for i in range(3):
        ctx.w16(ctx.sym['GaugeColumnLines'] + 8 * i, rng.randrange(0, 8))
        ctx.w32(ctx.sym['GaugeColumnLines'] + 8 * i + 4, ctx.hscratch(8))
    ctx.w32(ctx.sym['PaneTitleTextA'], ctx.hscratch(8))
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, -1 & 0xFFFF, 0x1000, 0xFFF, 0x7FFF, 0x8000, rng.getrandbits(16)]))


def _pane(ctx, n=4):
    rng = ctx.rng
    pane = ctx.hscratch(0x30)
    for off in range(0, 0x30, 4):
        ctx.w32(pane + off, rng.getrandbits(32))
    items = ctx.hscratch(0x1C * 8 + 16)
    for off in range(0, 0x1C * 8, 4):
        ctx.w32(items + off, rng.getrandbits(32))
    ctx.w32(pane + 4, items)
    ctx.w16(pane + 8, n)
    ctx.w16(pane + 0xA, rng.randrange(0, n) << 8 | rng.choice([0, 0x55, rng.getrandbits(8)]))
    return pane, items


def key_repeat(ctx):
    """StepPaneKeyRepeat(a0, pane): delay f20 around zero; LevelState bit 4; the wait call changes ClockMinutes at the N-th call."""
    rng = ctx.rng
    pane, _ = _pane(ctx)
    ctx.w16(pane + 0x20, rng.choice([0, 1, 2, 15, 0xFFFF, 0xFFFE, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['LevelState'], rng.choice([0, 0x10, 0xFFFFFFEF, rng.getrandbits(32)]))
    ctx.w8(ctx.sym['ClockMinutes'], rng.getrandbits(8))
    after = rng.choice([1, 1, 2, 3])
    addr = ctx.sym['ClockMinutes'] & 0x1fffffff

    def wait(m, after=after, addr=addr):
        k = getattr(m, 'wait_calls', 0) + 1
        m.wait_calls = k
        if k >= after:
            cur = bytes(m.uc.mem_read(addr, 1))[0]
            m.uc.mem_write(addr, bytes([(cur + 1) & 0xFF]))
        return 0
    ctx.rets['AdvanceGameClock'] = wait
    ctx.args[:2] = [rng.getrandbits(32), pane]


def pane_clear(ctx):
    """ClearPaneKeyRepeat(a0, pane)."""
    pane, _ = _pane(ctx)
    ctx.args[:2] = [ctx.rng.getrandbits(32), pane]


def pane_update(ctx):
    """UpdatePane(pane): the steps PaneScrollStepY / PaneScrollStep and the position f22 build the +-0x100 boundary."""
    rng = ctx.rng
    pane, items = _pane(ctx)
    step = rng.choice([0, 0, 1, -1, 0x10, -0x10, 0x100, -0x100, 0x7FFF, -0x8000, rng.randrange(-300, 300)])
    pos_target = rng.choice([0xFF, 0x100, 0x101, 0xFEFF, 0xFF00, 0xFF01, 0, 0x80, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['PaneScrollStep'], step & 0xFFFF)
    ctx.w16(ctx.sym['PaneScrollStepY'], rng.choice([0, 1, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(pane + 0x22, (pos_target - step) & 0xFFFF)
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, 0xFFFF, 0x1000, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], rng.getrandbits(32))
    ctx.args[0] = pane


def title_pair(ctx):
    """UpdatePaneWithText1 / UpdatePaneWithText0(): the two title strings."""
    ctx.w32(ctx.sym['PaneTitleText1'], ctx.hscratch(8))
    ctx.w32(ctx.sym['PaneTitleText0'], ctx.hscratch(8))


def pane_step(ctx):
    """ScrollPanePrevious / ScrollPaneNext(a0, pane): the pane position f22 is passed on; the step result is a halfword."""
    rng = ctx.rng
    pane, _ = _pane(ctx)
    ctx.w16(ctx.sym['PaneScrollStep'], rng.getrandbits(16))
    ctx.rets['GetCursorStep'] = lambda m, v=rng.choice([0, 1, -1 & 0xFFFFFFFF, 0x10, 0x7FFF, 0x8000]): v
    ctx.args[:2] = [rng.getrandbits(32), pane]


def item_select(ctx):
    """SelectGadgetItem(item): both lists with flag bits 0x4000 / 0x0002 mixed; the item sits in a list; key halfword at +0x14."""
    rng = ctx.rng
    inv = _inventory(ctx)
    a = _menu_at(ctx, ctx.sym['SecondListMenu'], rng.choice([0, 1, 3, 6]))
    b = _menu_at(ctx, ctx.sym['FirstListMenu'], rng.choice([0, 1, 3, 6]))
    for base in (a, b):
        for i in range(6):
            ctx.w16(base + 0x1C * i, rng.choice([0x4000, 0x4002, 0x4003, 0x0002, 0xFFFF, 0, rng.getrandbits(16)]))
    it = a if rng.random() < 0.5 else b
    ctx.args[0] = it + 0x1C * rng.randrange(0, 3)


def item_toggle(ctx):
    """ToggleGadgetSelection(item): selection masks at inventory +0x30 / +0x34, halfword +0x24 picks one, key 0..31."""
    rng = ctx.rng
    blk = _inventory(ctx)
    ctx.w16(blk + 0x24, rng.choice([0, 1, 5, 0x8000]))
    it = ctx.hscratch(0x1C)
    ctx.w16(it + 0x14, rng.randrange(0, 32))
    ctx.args[0] = it


def level_state(ctx):
    """CloseGadgetScreen / F768 / F7B4: level byte CurrentLevelNumber around 0x1A, 0x1D, 0x1E; saved states."""
    rng = ctx.rng
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([0x1A, 0x1D, 0x1E, 0x19, 0x1B, 0x1C, 0x1F, 0, 0xFF, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['GadgetSavedState'], rng.getrandbits(32))
    ctx.w32(ctx.sym['PauseSavedState'], rng.getrandbits(32))


def tiled_bg(ctx):
    """DrawTiledBackdrop(cx, cy, scale, idx): tile records of 60..255 x 60..255 pixels (few tiles), a primitive buffer for a limited number of quads."""
    rng = ctx.rng
    blk = ctx.hscratch(0x200)
    for off in range(0, 0x200, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    for i in range(8):
        w = rng.choice([64, 80, 160, 106, 107, 29, 29, rng.randrange(60, 128)])
        h = rng.choice([60, 80, 120, 79, 81, 239, 239, rng.randrange(60, 128)])
        u0, v0 = rng.randrange(0, 256 - w), rng.randrange(0, 256 - h)
        ctx.w8(blk + 16 * i, u0)
        ctx.w8(blk + 16 * i + 1, v0)
        ctx.w8(blk + 16 * i + 4, u0 + w)
        ctx.w8(blk + 16 * i + 9, v0 + h)
    ctx.rets['GetTextureOffset'] = lambda m, v=blk: v
    buf = ctx.hscratch(0x34 * 40 + 0x100)
    for off in range(0, 0x34 * 40, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], buf)
    q = rng.choice([0, 1, 3, 8, 30, 38, 38, 38])
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], buf + 0xB4 + rng.choice([0, 1, 0x34 * q, 0x34 * q + 1, 0x34 * q - 1 if q else 5]))
    ot = ctx.hscratch(0x900)
    for off in range(0, 0x900, 4):
        ctx.w32(ot + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveCount'], rng.getrandbits(32))
    ctx.args[:4] = [rng.choice([0, 160, 319, 320, 400, rng.randrange(0, 400)]), rng.choice([0, 120, 239, 240, 300, rng.randrange(0, 300)]),
                    rng.choice([0x1000, 0x800, 0x2000, 0, -0x1000 & 0xFFFFFFFF, 0x7FFF, -1 & 0xFFFFFFFF, rng.randrange(-0x2000, 0x2000) & 0xFFFFFFFF]),
                    rng.randrange(0, 8)]


def light_path(ctx):
    """MoveBackdropLight(): the two phases, the panel phase (u16) around 0 / ONE."""
    rng = ctx.rng
    ctx.w16(ctx.sym['BackdropLightPhases'], rng.choice([0, 0xFFF6, 0x1000 - 10, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['BackdropLightPhases'] + 2, rng.choice([0, 0xFFF4, 0x7FF4, 0x7FF3, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, 0x1000, 0x1001, 0xFFFF, 0x8000, rng.getrandbits(16)]))


def screen_open(ctx):
    """OpenGadgetScreen(): current menu pointer PreviousMenu unset or set, any main loop state."""
    rng = ctx.rng
    ctx.w32(ctx.sym['PreviousMenu'], rng.choice([0, 0, ctx.sym['SecondListMenu'], 0x800D0000]))
    ctx.w32(ctx.sym['GameState'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GadgetSavedState'], rng.getrandbits(32))
    ctx.rets['CountVisibleMenuEntries'] = lambda m, v=rng.choice([0, 3, 0x7FFF, -5]): v & 0xFFFFFFFF


def info_window(ctx):
    """DrawGadgetInfoWindow(pane): selected item 0..3 (kind bits 4..5 of halfword 4 incl. the unused kind 3), HUD values small."""
    rng = ctx.rng
    pane, items = _pane(ctx)
    for i in range(4):
        ctx.w16(items + 0x1C * i + 4, rng.getrandbits(16))
    ctx.w16(pane + 0xA, rng.randrange(0, 4) << 8 | rng.getrandbits(8))
    for nm in ('HintCrossText', 'HintUpText', 'HintDownText', 'HintLeftRightText', 'HintLeftRightTextA', 'HintLeftRightTextB', 'HintTriangleText'):
        ctx.w32(ctx.sym[nm], rng.choice([0, 1, 99, 0xFFFFFFFF, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['FooterTitleText'], ctx.hscratch(8))
    ctx.w16(ctx.sym['PanelSlidePhase'], rng.choice([0, 1, 0xFFFF, 0x1000, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.args[0] = pane


# ---- pause menu / sound options (0x800A010C..0x800A0BC0) ----

def _hud_item(ctx, f04=None):
    """One HudItem (0x1C bytes): flags with bit 2 mixed, small text index, mode nibble in halfword 4, key at +0x14."""
    rng = ctx.rng
    it = ctx.hscratch(0x1C)
    for off in range(0, 0x1C, 4):
        ctx.w32(it + off, rng.getrandbits(32))
    ctx.w16(it, rng.choice([0, 4, 5, 0xFFFB, rng.getrandbits(16)]))
    ctx.w16(it + 2, rng.randrange(0, 0x20))
    ctx.w16(it + 4, rng.choice([0, 1, 2, 0x11, 0x1F, 0xFFF1, rng.getrandbits(16)]) if f04 is None else f04)
    ctx.w16(it + 0x14, rng.choice([0, 0, 1, 0xFFFF, 5]))
    return it


def _u16ptr(ctx):
    p = ctx.hscratch(4)
    ctx.w16(p, ctx.rng.choice([0, 1, 100, 0x7FFF, 0xFFFF, ctx.rng.getrandbits(16)]))
    return p


def _phase(ctx):
    ctx.w16(ctx.sym['PanelSlidePhase'], ctx.rng.choice([0, 1, 0x1000, 0xFFFF, 0x8000, 0x7FFF, 0xF000, ctx.rng.getrandbits(16)]))


def menu_open(ctx):
    """OpenPauseMenu(): level byte around the special levels, GetMissionTableByte (u8) at 0 / 7 / other, HasZeroKindLimit 0 / 1 / 2."""
    rng = ctx.rng
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.choice([1, 2, 4, 8, 9, 0x12, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0, 0xFF, rng.getrandbits(8)]))
    ctx.rets['GetMissionTableByte'] = lambda m, v=rng.choice([0, 7, 1, 0xFF, rng.getrandbits(8)]): v
    ctx.rets['HasZeroKindLimit'] = lambda m, v=rng.choice([0, 0, 1, 2, 0x10000]): v
    ctx.w16(ctx.sym['GadgetMenuFlags'], rng.getrandbits(16))
    ctx.w32(ctx.sym['GameState'], rng.getrandbits(32))
    ctx.w32(ctx.sym['CurrentScene'], ctx.hscratch(0x60))


def cursor_menu(ctx):
    """ForgetCursorMenu(): the current menu is the cursor menu or something else."""
    ctx.w32(ctx.sym['PreviousMenu'], ctx.rng.choice([ctx.sym['CursorMenu'], ctx.sym['CursorMenu'], 0, ctx.sym['SecondListMenu'], ctx.rng.getrandbits(32)]))


def spin_model(ctx):
    """DrawSpinningModel(): model id and timer around the boundaries (timer 0, 1, 2, 3, negative), three angles random."""
    rng = ctx.rng
    ctx.w16(ctx.sym['SpinningModelId'], rng.choice([0, 0, 1, 0x1F, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['SpinningModelTimer'], rng.choice([0, 1, 2, 3, 0xFFFF, 0xFFFE, 60, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    for nm in ('SpinAngle0', 'SpinAngle1', 'SpinAngle2'):
        ctx.w16(ctx.sym[nm], rng.choice([0, 0xFFF, 0xFFFF, 0x1000, rng.getrandbits(16)]))


def spin_start(ctx):
    """StartSpinningModel(id)."""
    ctx.args[0] = ctx.rng.choice([0, 1, 0x1F, 0xFFFF, ctx.rng.getrandbits(16)])


def item_name(ctx):
    """DrawHudItemName(x*, y*, item)."""
    _phase(ctx)
    ctx.args[:3] = [_u16ptr(ctx), _u16ptr(ctx), _hud_item(ctx)]


def _volume_rets(ctx):
    rng = ctx.rng
    for nm in ('GetMusicVolume', 'GetMasterVolumeSetting'):
        ctx.rets[nm] = lambda m, v=rng.choice([0, 1, 0xF, 0x800, 0xFFF, 0x1000, 0x1001, 0xFFF0, 0xFFFF, 0x7FFF, rng.getrandbits(16)]): v


def slider_row(ctx):
    """DrawHudSliderRow(x*, y*, item): the volume the getters return, mode nibble 1 or other."""
    _phase(ctx)
    _volume_rets(ctx)
    ctx.args[:3] = [_u16ptr(ctx), _u16ptr(ctx), _hud_item(ctx, ctx.rng.choice([1, 0, 2, 0x11, 0x21, ctx.rng.getrandbits(16)]))]


def item_only(ctx):
    """ActivateSoundSubMenu(item)."""
    ctx.args[0] = _hud_item(ctx)


def option_help(ctx):
    """DrawSoundOptionHelp(a0, a1, item, pane): pane delay 0 / 1 / other, item key zero or not."""
    rng = ctx.rng
    pane, _ = _pane(ctx)
    ctx.w16(pane + 0x20, rng.choice([0, 0, 1, 2, 0xFFFF, rng.getrandbits(16)]))
    for nm in ('GadgetMsgA', 'GadgetMsgLine1', 'GadgetMsgLine2', 'GadgetMsgB', 'GadgetMsgFooter'):
        ctx.w32(ctx.sym[nm], rng.getrandbits(32))
    ctx.args[:4] = [rng.getrandbits(32), rng.getrandbits(32), _hud_item(ctx), pane]


def pause_action(ctx):
    """PauseMenuAction(item, pane): item key 0 / other, pane delay 0 / 1 / other, the scene object tree, the wait loop."""
    rng = ctx.rng
    scene = ctx.hscratch(0x60)
    obj = ctx.hscratch(0x200)
    p = ctx.hscratch(0x60)
    q = ctx.hscratch(0x140)
    for a, n in ((scene, 0x60), (obj, 0x200), (p, 0x60), (q, 0x140)):
        for off in range(0, n, 4):
            ctx.w32(a + off, rng.getrandbits(32))
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x4C, p)
    ctx.w32(p + 0x38, q)
    ctx.w32(obj + 0x58, rng.choice([0, 4, 0xFFFFFFFB, rng.getrandbits(32), 5]))
    ctx.w32(ctx.sym['CurrentScene'], scene)
    pane, _ = _pane(ctx)
    ctx.w16(pane + 0x20, rng.choice([0, 0, 0, 1, 1, 2, 0xFFFF, 0x7FFF]))
    it = _hud_item(ctx)
    ctx.w16(it + 0x14, rng.choice([0, 1, 0xFFFF, 5]))
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['PauseText'], ctx.hscratch(8))
    ctx.w8(ctx.sym['ClockMinutes'], rng.getrandbits(8))
    ctx.rets['GetScreenFxState'] = lambda m, v=rng.choice([2, 2, 0, 1, 0x10002]): v
    after = rng.choice([1, 1, 2, 3])
    addr = ctx.sym['ClockMinutes'] & 0x1fffffff

    def wait(m, after=after, addr=addr):
        k = getattr(m, 'wait_calls', 0) + 1
        m.wait_calls = k
        if k >= after:
            cur = bytes(m.uc.mem_read(addr, 1))[0]
            m.uc.mem_write(addr, bytes([(cur + 1) & 0xFF]))
        return 0
    ctx.rets['AdvanceGameClock'] = wait
    ctx.args[:2] = [it, pane]


def slider_change(ctx):
    """ChangeSliderVolume(item, unused, delta): the getters return values near both clamps; some sums are multiples of 7."""
    rng = ctx.rng
    delta = rng.choice([0x10, -0x10, 0x7FFF, -0x8000, 1, -1, rng.randrange(-0x2000, 0x2000)])
    cur = rng.choice([0, 1, 0xF, 0x10, 0x11, 0x800, 0xFFF, 0x1000, 0x1001, 0xFFF0, 0xFFFF, 0x7FFF, rng.getrandbits(16),
                      (7 * rng.randrange(0, 0x250) - delta) & 0xFFFF, (0x1000 - delta) & 0xFFFF, (-delta) & 0xFFFF, (-delta - 1) & 0xFFFF, (0x1001 - delta) & 0xFFFF])
    for nm in ('GetMusicVolume', 'GetMasterVolumeSetting'):
        ctx.rets[nm] = lambda m, v=cur: v
    ctx.args[:3] = [_hud_item(ctx, rng.choice([1, 0, 2, 0x11, 0x21, rng.getrandbits(16)])), rng.getrandbits(32), delta & 0xFFFFFFFF]


def slider_step(ctx):
    """SliderStepUp / SliderStepDown(item, a1): fixed steps +-0x10."""
    rng = ctx.rng
    cur = rng.choice([0, 1, 0xF, 0x10, 0x11, 0xFF0, 0xFFF, 0x1000, 0x1001, 0xFFF0, 0xFFFF, rng.getrandbits(16), 7 * rng.randrange(0, 0x250)])
    for nm in ('GetMusicVolume', 'GetMasterVolumeSetting'):
        ctx.rets[nm] = lambda m, v=cur: v
    ctx.args[:2] = [_hud_item(ctx, rng.choice([1, 0, 2, 0x11, rng.getrandbits(16)])), rng.getrandbits(32)]


# ---- game clock / mission records (0x800A25A8..0x800A2A68) ----

def _rec_block(ctx, b0=None):
    """A level record block CurrentLevelRecord points to: random bytes, byte 0 the level (0xFF = terminator)."""
    rng = ctx.rng
    blk = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    ctx.w8(blk, rng.choice([0xFF, 6, 0, 5, 0x1A, rng.getrandbits(8)]) if b0 is None else b0)
    ctx.w32(ctx.sym['CurrentLevelRecord'], blk)
    return blk


def _byte_table(ctx, name, n):
    for off in range(0, n, 4):
        ctx.w32(ctx.sym[name] + off, ctx.rng.getrandbits(32))


def round_reset(ctx):
    """StartNextDifficultyRound(): round counter around 0, 1, 2 after the increment; bit 0x2000 of GameStateFlags mixed."""
    rng = ctx.rng
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0xFF, 0, 1, 2, 3, 0x7F, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.choice([0, 0x2000, 0xFFFFFFFF, 0xFFFFDFFF, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentLevelRecord'], rng.getrandbits(32))
    _byte_table(ctx, 'ClockTicks', 4)


def record_done(ctx):
    """FinishCurrentMission(): the record pointer, mission counter at 0xFF."""
    rng = ctx.rng
    _rec_block(ctx)
    ctx.w8(ctx.sym['MissionsDone'], rng.choice([0, 0xFF, 5, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['MissionProgress'], rng.getrandbits(8))
    for nm in ('ClockHours', 'ClockMinutes', 'D_800D28F6'):
        ctx.w8(ctx.sym[nm], rng.choice([0, 59, 0xFF, 11, rng.getrandbits(8)]))


def mission_start(ctx):
    """StartMission(): terminator or record kind 6 or other; random value 0..0xFFFF (mod 30); level state bits 0x44."""
    rng = ctx.rng
    _rec_block(ctx)
    ctx.rets['GetRandomNumber'] = lambda m, v=rng.choice([0, 29, 30, 59, 60, 0xFFFF, rng.getrandbits(16)]): v
    ctx.rets['GetLevelMissionState'] = lambda m, v=rng.choice([0x44, 0x54, 0x04, 0x40, 0, rng.getrandbits(8)]): v
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_800D292F'], rng.choice([0, 1, 50, 0xFF, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['MissionProgress'], rng.getrandbits(8))
    _byte_table(ctx, 'GlobalByteTable', 0x60)


def mission_level(ctx):
    """GetCurrentMissionLevel / GetMissionLevelTableByte / GetMissionTableByte(): mission flag, bytes 0 and 4 of the record, the 0x100 byte map table."""
    rng = ctx.rng
    blk = _rec_block(ctx)
    ctx.w8(blk + 4, rng.choice([0xFF, 0, 7, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['MissionProgress'], rng.choice([0, 0, 1, 0xFE, rng.getrandbits(8)]))
    _byte_table(ctx, 'MissionTableBytes', 0x100)


def level_pair(ctx):
    """LookupLevelPair(level, *a, *b): the 24 entry table with levels 0..30, byte 2 sometimes 0xFF, byte 3 signed."""
    rng = ctx.rng
    base = ctx.sym['MissionLevelTableRound0']
    lv = []
    for i in range(0x18):
        v = rng.randrange(0, 31)
        lv.append(v)
        ctx.w8(base + 4 * i, v)
        ctx.w8(base + 4 * i + 1, rng.getrandbits(8))
        ctx.w8(base + 4 * i + 2, rng.choice([0xFF, 0, 1, 0x7F, 0x80, rng.getrandbits(8)]))
        ctx.w8(base + 4 * i + 3, rng.choice([0, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    q = ctx.hscratch(8)
    ctx.w32(q, rng.getrandbits(32))
    ctx.w32(q + 4, rng.getrandbits(32))
    want = rng.choice([rng.choice(lv), rng.choice(lv), rng.randrange(0, 40), 0xFFFF & rng.getrandbits(16), lv[-1], lv[0]])
    ctx.args[:3] = [want, q, q + 4]


def clock_split(ctx):
    """StoreClockInLevelRecord(): hours / minutes / countdown bytes up to 0xFF."""
    rng = ctx.rng
    _rec_block(ctx)
    for nm in ('ClockHours', 'ClockMinutes', 'D_800D28F6'):
        ctx.w8(ctx.sym[nm], rng.choice([0, 1, 59, 60, 0xFF, 11, 12, 0x77, 0x78, rng.getrandbits(8)]))


def clock_tick(ctx):
    """AdvanceGameClock(ticks): tick, second and minute boundaries, the 12 hour limit, mission flag and timers near zero."""
    rng = ctx.rng
    a = rng.choice([0, 1, 2, 0x3B, 0x3C, 0x3D, 0x78, rng.randrange(0, 200)])
    ctx.args[0] = a
    ctx.w16(ctx.sym['ClockTicks'], (0x3C - a + rng.choice([-1, 0, 1, 0, rng.randrange(-60, 60)])) & 0xFFFF)
    ctx.w8(ctx.sym['ClockSeconds'], rng.choice([0x1C, 0x1D, 0x1E, 0x3A, 0x3B, 0x3C, 0xFF, 0, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['ClockMinutes'], rng.choice([0x3A, 0x3B, 0x3C, 0xFF, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['ClockHours'], rng.choice([0xA, 0xB, 0xC, 0, rng.getrandbits(8)]))
    for off in (0, 1):
        ctx.w8(ctx.sym['D_800D28C0'] + off, rng.choice([0, 1, 2, rng.getrandbits(8)]))
        ctx.w8(ctx.sym['D_800D28BE'] + off, rng.choice([0, 1, 2, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['MissionProgress'], rng.choice([0, 0, 1, 0xFD, 0xFE, 0xFF]))
    ctx.w8(ctx.sym['D_800D28F6'], rng.choice([0, 1, 2, 0xFF]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['LevelState'], rng.getrandbits(32))
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.getrandbits(8))
    _rec_block(ctx, rng.choice([0xFF, 3, 6, 0]))
    ctx.rets['GetLevelMissionState'] = lambda m, v=rng.choice([0x44, 0x4C, 0x08, 0x04, 0x40, 0, rng.getrandbits(8)]): v


# ---- game progress tables (0x800A3190..0x800A43C8) ----

def _fill(ctx, name, n, lo=0):
    rng = ctx.rng
    for off in range(lo, n, 4):
        ctx.w32(ctx.sym[name] + off, rng.getrandbits(32))


def _tables(ctx):
    """The per level tables, the Var / flag arrays and the level table with random contents (clears must be visible)."""
    for nm, n in (('GlobalByteTable', 0x120), ('MarkedBitSet', 0x30), ('LevelStateBits', 0x60), ('LevelVisitCounts', 0x40), ('LevelProgressBytes', 0x120),
                  ('MissionLevelTableRound0', 0x80), ('CurrentLevelProgress', 8)):
        _fill(ctx, nm, n)


def state_refresh(ctx):
    """UpdateLevelState(): level byte, level state result."""
    ctx.w8(ctx.sym['CurrentLevelNumber'], ctx.rng.getrandbits(8))
    ctx.w32(ctx.sym['LevelState'], ctx.rng.getrandbits(32))
    ctx.rets['GetLevelMissionState'] = lambda m, v=ctx.rng.getrandbits(32): v


def progress_window(ctx):
    """IsInMissionProgressWindow(a, len): state bits 0 / 1, mission counter, a and a + len around the window end."""
    rng = ctx.rng
    st = rng.choice([0, 1, 2, 3, rng.getrandbits(32)])
    ctx.w32(ctx.sym['LevelState'], st)
    end = rng.choice([0, 1, 5, 0xFE, 0xFF, rng.getrandbits(8)])
    ctx.w8(ctx.sym['MissionProgress'], end)
    e = 0 if st & 1 else end
    if st & 2:
        e = 0xFF
    a = max(0, e + rng.choice([-1, 0, 1, -3, 3, 0]))
    tot = e + rng.choice([-1, 0, 1, 2])
    ln = max(0, tot - a)
    if rng.random() < 0.15:
        a |= rng.getrandbits(16) << 16
        ln |= rng.getrandbits(16) << 16
    ctx.args[:2] = [a & 0xFFFFFFFF, ln & 0xFFFFFFFF]


def shuffle(ctx):
    """ShuffleLevelTable(lo, hi): random numbers from a per machine list; small windows repeat the pairs; flag 0x2000 of entries."""
    rng = ctx.rng
    _tables(ctx)
    base = ctx.sym['MissionLevelTableRound0']
    for i in range(24):
        ctx.w16(base + 4 * i, rng.choice([0, 0x2000, 0x2001, rng.getrandbits(16)]) if rng.random() < 0.4 else rng.getrandbits(16) & ~0x2000)
    lo = rng.choice([0, 0, 8, 0xF, 3, 20, 22])
    n = rng.choice([2, 3, 4, 7, 9, 24, 30])
    vals = [rng.getrandbits(16) for _ in range(48)]

    def nxt(m, vals=vals):
        k = getattr(m, 'rn', 0)
        m.rn = k + 1
        return vals[k % len(vals)]
    ctx.rets['GetRandomNumber'] = nxt
    ctx.args[:2] = [lo, lo + n]


def level_clear(ctx):
    """ResetLevelMissionVars(level): levels 0, 0x10, 0x11, 0xF, 0x12, 0xFF and others; tables random."""
    rng = ctx.rng
    _tables(ctx)
    _fill(ctx, 'LevelVisitCounts', 0x100)
    lv = rng.choice([0, 0x10, 0x11, 0xF, 0x12, 0xFF, 1, 5, 0x1F, 0x20, rng.randrange(0, 0x30)])
    if rng.random() < 0.1:
        lv |= rng.getrandbits(16) << 16 & 0xFFFF0000
    ctx.args[0] = lv


def new_game(ctx):
    """ResetGameProgress(): every table filled with garbage that must be cleared; the random list and VSync."""
    rng = ctx.rng
    _tables(ctx)
    for nm in ('LevelVisitCounts', 'LevelStateBits', 'LevelProgressBytes'):
        _fill(ctx, nm, 0x100)
    _fill(ctx, 'GameStateFlags', 4)
    ctx.rets['GetRandomNumber'] = lambda m, v=rng.choice([0, 19, 20, 0xFFFF, rng.getrandbits(16)]): v
    ctx.rets['VSync'] = lambda m, v=rng.getrandbits(32): v


def level_leave(ctx):
    """StoreLeftLevelState(level): level states with both bits 0x50 or not, flags, the visit counter near 0xFF."""
    rng = ctx.rng
    _tables(ctx)
    ctx.rets['GetLevelMissionState'] = lambda m, v=rng.choice([0x50, 0x7F, 0x10, 0x40, 0x5F, rng.getrandbits(16)]): v
    ctx.w8(ctx.sym['LevelVisitCounts'] + 5, rng.choice([0xFE, 0xFF, 0, 1]))
    ctx.args[0] = rng.choice([5, 0xFF, 0, 0x10, rng.randrange(0, 0x30), 0x10005])


def round_flags(ctx):
    """SetRoundStateFlags / ScriptSetRoundStateFlags / ScriptEnterState7: round byte around 2, flags random."""
    rng = ctx.rng
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([2, 2, 1, 0, 3, 0xFF, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameState'], rng.getrandbits(32))


def level_gate(ctx):
    """ScriptWaitLevelState(cmd, f): command byte 1 and the state bits 0x41."""
    rng = ctx.rng
    cmd = ctx.hscratch(8)
    ctx.w32(cmd, rng.getrandbits(32))
    ctx.w32(cmd + 4, rng.getrandbits(32))
    ctx.rets['GetLevelMissionState'] = lambda m, v=rng.choice([0x41, 0x40, 0x01, 0xFF, 0x141, 0, rng.getrandbits(32)]): v
    ctx.args[:2] = [cmd, ctx.hscratch(0x40)]


def debug_line(ctx):
    """DrawGameStateDebugLine(flag): pad words with and without the wanted buttons, level state bits, clock and record bytes."""
    rng = ctx.rng
    p46, p48 = rng.choice([0, 1, 2, 0x10, 0xFFFF, rng.getrandbits(16)]), rng.choice([0, 1, 2, 0x10, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['PadHeldState'], p46)
    ctx.w16(ctx.sym['PadButtons'], p48)
    ctx.w16(ctx.sym['WalkButtonMask'], p46 & rng.choice([0, 0xFFFF]) if rng.random() < 0.7 else rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80082B76'], p46 & rng.choice([0, 0xFFFF]) if rng.random() < 0.7 else rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80082B80'], p48 & rng.choice([0, 0xFFFF]) if rng.random() < 0.7 else rng.getrandbits(16))
    ctx.rets['GetLevelMissionState'] = lambda m, v=rng.choice([0, 0x7F, 0x55, 0xAA, 0x10001, rng.getrandbits(8)]): v
    ctx.w8(ctx.sym['CurrentLevelNumber'], rng.getrandbits(8))
    for nm in ('AreaVariant', 'ClockHours', 'ClockMinutes', 'ClockSeconds', 'D_800D28F6', 'D_800D28F7', 'MissionProgress'):
        ctx.w8(ctx.sym[nm], rng.choice([0, 1, 9, 59, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.choice([0, 0x40, 0x80, 0xC0, rng.getrandbits(32)]))
    blk = ctx.hscratch(0x10)
    for off in range(0, 0x10, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['CurrentLevelRecord'], blk)
    ctx.args[0] = rng.choice([0, 1, 0x10000, 0x10001, 5])


def progress_buffer(ctx):
    """CopyGameProgress(buf, mode) / LoadGameProgress / SaveGameProgress(buf): the save buffer with random contents."""
    rng = ctx.rng
    _tables(ctx)
    buf = ctx.hscratch(0x1400)
    for off in range(0, 0x1400, 4):
        ctx.w32(buf + off, rng.getrandbits(32))
    ctx.w16(ctx.sym['RememberedBatcompId'], rng.getrandbits(16))
    ctx.w32(ctx.sym['NostalgiaHighScore'], rng.getrandbits(32))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['StartPosX'], rng.getrandbits(32))
    ctx.w32(ctx.sym['CurrentLevelRecord'], ctx.sym['MissionLevelTableRound0'] + 4 * rng.randrange(0, 24))
    ctx.w32(buf + 0x12B0, rng.choice([0, 1, 23, 24, 0xFFFFFFFF, rng.randrange(0, 30)]))
    ctx.args[:2] = [buf, rng.choice([0, 1, 1, 0, 2, 0x10000, 0x10001])]
    if len(ctx.args) > 2:
        pass


def wipe_bar(ctx):
    """UpdateWipeBarHeight(): the height value returned by GetCameraYawSpeed, any s16."""
    rng = ctx.rng
    ctx.rets['GetCameraYawSpeed'] = lambda m, v=rng.choice([0, 1, 0x3C, 0x3D, 0x7FFF, -1 & 0xFFFFFFFF, -0x8000 & 0xFFFFFFFF, rng.randrange(-100, 100) & 0xFFFFFFFF]): v
    ctx.w16(ctx.sym['WipeBarHeight'], rng.getrandbits(16))


def wipe_angle(ctx):
    """UpdateWipeBarPosition(): the work base block with the view angle word at +0x10 around the clamp points."""
    rng = ctx.rng
    blk = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(blk + off, rng.getrandbits(32))
    # (0x800 - ((ang + 0x400) & 0xFFF)) >> 3 : 0 at x = 0x800, 0xF0 at x = 0x800 - 0x780 = 0x80
    x = rng.choice([0x800, 0x801, 0x7FF, 0x80, 0x7F, 0x81, 0x88, 0x87, 0, 0xFFF, 0x7E8, rng.getrandbits(12)])
    ctx.w16(blk + 0x10, ((x - 0x400) & 0xFFF) | (rng.getrandbits(4) << 12))
    ctx.rets['GetCameraBlock'] = lambda m, v=blk: v
    ctx.w16(ctx.sym['WipeBarPosition'], rng.getrandbits(16))


def map_effects(ctx):
    """DrawMapEffects(): map flag bits 0x10, 0x8, 0x20, 0x40 in every combination."""
    ctx.w32(ctx.sym['MapFlags'], ctx.rng.getrandbits(32))


def abort_poll(ctx):
    """IsNoButtonHeld(): the held buttons and the abort mask."""
    rng = ctx.rng
    ctx.w16(ctx.sym['PadButtons'], rng.choice([0, 0xFFFF, 1, 2, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80082B8E'], rng.choice([0, 0xFFFF, 1, 2, rng.getrandbits(16)]))


SETUPS = {
    'UpdateLevelState': state_refresh,
    'IsInMissionProgressWindow': progress_window,
    'ShuffleLevelTable': shuffle,
    'ResetLevelMissionVars': level_clear,
    'ResetGameProgress': new_game,
    'StoreLeftLevelState': level_leave,
    'SetRoundStateFlags': round_flags,
    'ScriptSetRoundStateFlags': round_flags,
    'ScriptEnterState7': round_flags,
    'ScriptWaitLevelState': level_gate,
    'DrawGameStateDebugLine': debug_line,
    'CopyGameProgress': progress_buffer,
    'LoadGameProgress': progress_buffer,
    'SaveGameProgress': progress_buffer,
    'UpdateWipeBarHeight': wipe_bar,
    'UpdateWipeBarPosition': wipe_angle,
    'DrawMapEffects': map_effects,
    'IsNoButtonHeld': abort_poll,
    'StartNextDifficultyRound': round_reset,
    'FinishCurrentMission': record_done,
    'StartMission': mission_start,
    'GetCurrentMissionLevel': mission_level,
    'GetMissionLevelTableByte': mission_level,
    'GetMissionTableByte': mission_level,
    'LookupLevelPair': level_pair,
    'StoreClockInLevelRecord': clock_split,
    'AdvanceGameClock': clock_tick,
    'OpenPauseMenu': menu_open,
    'ForgetCursorMenu': cursor_menu,
    'DrawSpinningModel': spin_model,
    'StartSpinningModel': spin_start,
    'DrawHudItemName': item_name,
    'DrawHudSliderRow': slider_row,
    'ActivateSoundSubMenu': item_only,
    'DrawSoundOptionHelp': option_help,
    'PauseMenuAction': pause_action,
    'ChangeSliderVolume': slider_change,
    'SliderStepUp': slider_step,
    'SliderStepDown': slider_step,
    'DrawGadgetInfoWindow': info_window,
    'MoveBackdropLight': light_path,
    'OpenGadgetScreen': screen_open,
    'DrawTiledBackdrop': tiled_bg,
    'ToggleGadgetSelection': item_toggle,
    'CloseGadgetScreen': level_state,
    'StartGadgetPanelSlideOut': level_state,
    'OnOtherPanelClosed': level_state,
    'DrawGadgetSelectionScreen': gadget_screen,
    'StepPaneKeyRepeat': key_repeat,
    'ClearPaneKeyRepeat': pane_clear,
    'UpdatePane': pane_update,
    'UpdatePaneWithText1': title_pair,
    'UpdatePaneWithText0': title_pair,
    'ScrollPanePrevious': pane_step,
    'ScrollPaneNext': pane_step,
    'SelectGadgetItem': item_select,
    'FindMenuEntry': item_find,
    'FindHudItem': item_lookup,
    'SetHudItemValue': item_set,
    'RefreshHudItemLists': item_refresh,
    'ResetPaneSelection': pane_reset,
    'DrawPanelDescription': panel_text,
    'DrawSelectedEntryText': hud_item_text,
    'DrawSelectedEntryValueText': hud_item_text,
    'ClearMenuEntryFields': hud_menu_walk,
    'CountVisibleMenuEntries': hud_menu_walk,
    'DrawHudPictureScaled': sprite_scaled,
    'DrawHudBoxFrames': frame_quads,
    'UpdatePlayerHudGauge': gauge_update,
    'DrawHudGauge': gauge,
    'DrawHudClockAndBoxes': hud_boxes,
    'DrawHudCounters': hud_counters,
    'DrawHudClock': clock,
    'DrawHudPictures': hud_pics,
    'DrawHudBar': bar,
    'DrawHudBoxFrame': text_box,
    'AddHudTexturedQuad': prim_quad,
    'SetHudRightPicture': level_gate,
    'DrawSlidingTitle': scroll_text,
    'SelectHudMessageColours': msg_colour,
    'DrawMinimapDisc': minimap_disc,
    'DrawHudQuadRow': hud_row,
    'IsActorIdListed': id_listed,
    'RandomByteInRange': rand_range,
    'UpdateScreenFlash': flash_update,
    'StartScreenFlash': flash_start,
    'SetMinimapNibble': nibble_write,
    'BuildMinimapBuffer': minimap,
    'UpdateMinimapScroll': minimap_scroll,
}
