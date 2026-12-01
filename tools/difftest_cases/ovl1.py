"""difftest setups for src/reimpl/ovl1/*.c (OVERLAY1, the front end), run with `difftest.py -m ovl1`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""

STACK_ARGS = {'AdjustValueWithButtons': {0: 2}, 'DrawMenuShade': {2: 8}, 'DrawLeaderLine': {0: 8}, 'RotTransPers': {0: 6, 1: 0, 2: 0, 3: 0}, 'DrawModelObject': {0: [(0, 12), (0x10, 6), (0x34, 4)]}, 'ApplyMatrixSV': {0: 18, 1: 6, 2: 0}, 'DrawModelFaces': {0: [(0, 4), (0x1C, 4), (0x28, 12), (0x48, 4)]}, 'RotTransSV': {0: 6, 1: 0, 2: 0}, 'RotNclip4': {0: 6, 1: 6, 2: 6, 3: 6, 8: 0, 9: 0, 10: 0}, 'RotNclip3': {0: 6, 1: 6, 2: 6, 6: 0, 7: 0, 8: 0},
              'OuterProduct0': {0: 12, 1: 12, 2: 0}, 'VectorNormal': {0: 12, 1: 0}, 'DrawLogoSprite': {0: 0, 2: 3}, 'TransMatrix': {0: 0, 1: 12}, 'SetTransMatrix': {0: 0}, 'SetRotMatrix': {0: 18}, 'RotTransPers4': {8: 0, 9: 0},
              'DrawSprite3D': {0: 0, 1: 6, 4: 4}, 'DrawFlatSprite': {0: 0}, 'PlayMovieFile': {2: 8, 3: 8}, 'LoadAverageCol': {0: 3, 1: 3, 4: 0}, 'LoadAverage12': {0: 12, 1: 12, 4: 0},
              'DrawModelAtScreenPos': {3: [(0, 18), (20, 12)], 4: 3}}          # two RECTs on the stack

DEEP_ARGS = {'TransMatrix': {1: 12}, 'BuildRotationMatrix': {0: 6}, 'DrawLogoSprite': {1: 6}, 'RotTransPers4': {0: 8, 1: 8, 2: 8, 3: 8}, 'DrawSprite3D': {1: 6, 4: 4}, 'GeneratePlasmaTexture': {0: 0x24}, 'BuildGradientPalette': {0: 0x10}}        # the blit request block BackdropBlitRequest (compared at every call)


def _char(ctx):
    """A char argument: the caller passes it extended (0..255 or a negative char)."""
    ctx.args[0] = ctx.rng.choice([0, 0x20, 0x40, 0x41, 0x5A, 0x60, 0x61, 0x62, 0x7A, 0x7B, 0xFF, ctx.rng.randrange(0, 256)])


def _saved(ctx):
    """ReleaseFrontEndHeap passes the value saved in FrontendHeapMark to FreeAgedBlocks."""
    ctx.w32(ctx.sym['FrontendHeapMark'], ctx.rng.choice([0, 1, 0x100, ctx.rng.getrandbits(32)]))


def _fill_map(ctx):
    """Random contents for the 256 x 257 byte map PlasmaMap."""
    ctx.wbytes(ctx.sym['PlasmaMap'], bytes(ctx.rng.getrandbits(8) for _ in range(256 * 257)))


def _clear_map(ctx):
    _fill_map(ctx)
    ctx.rets['@insn_limit'] = 1000000        # the original needs ~270000 instructions (the default limit is 200000)


def _u16_args(n, flag=None):
    """n narrow arguments: the caller passes u16/u8 values zero-extended (last one u8 if `flag` == 'u8')."""
    def setup(ctx):
        rng = ctx.rng
        _fill_map(ctx)
        for i in range(n):
            ctx.args[i] = rng.choice([0, 1, 2, 0xFF, 0x100, 0x101, rng.randrange(0, 0x102)]) if not (flag == 'u8' and i == n - 1)                 else rng.choice([0, 1, 0x7F, 0x80, 0xFF, rng.getrandbits(8)])
    return setup


def _u8_args(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 2, 0xFF, rng.getrandbits(8)])
    ctx.args[1] = rng.choice([0, 1, 2, 0xFF, rng.getrandbits(8)])
    ctx.w16(ctx.sym['PlasmaEnabled'], rng.choice([0, 1, 0x100, rng.getrandbits(16)]))


def _rand_state(ctx):
    ctx.w32(ctx.sym['PlasmaRandomState'], ctx.rng.choice([0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x40000000, ctx.rng.getrandbits(32)]))


def _setters(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 0, 1, rng.getrandbits(16)])
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, rng.getrandbits(16)])
    for n in ('PlasmaEnabled', 'PlasmaColourOffset', 'PlasmaRoughness'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))


def _index7(ctx):
    """An index into a table of 7 entries (the local copy on the stack has no more)."""
    ctx.args[0] = ctx.rng.randrange(0, 7)


def _pad(ctx):
    """Pad word PadButtons[0] and the mask D_80082B8E: the AND is zero about half of the time."""
    rng = ctx.rng
    mask = rng.choice([0, 0x8, 0x100, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['D_80082B8E'], mask)
    ctx.w16(ctx.sym['PadButtons'], rng.choice([0, 0xFFFF, ~mask & 0xFFFF, mask, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['OrbitSpritesShown'], rng.getrandbits(16))
    ctx.w16(ctx.sym['CardStatusScreenDone'], rng.getrandbits(16))
    ctx.w32(ctx.sym['GameState'], rng.getrandbits(32))


def _anim(ctx):
    """StepCarousel(a): a is a s16 passed extended; CarouselDirection is the direction (0..3), EnabledItemCount the entry count."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 5, 7, 8, rng.randrange(0, 12)])
    ctx.w32(ctx.sym['EnabledItemCount'], n)
    ctx.w32(ctx.sym['CarouselDirection'], rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['CarouselYOffset'], rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 0xF0, 0x100, 0xFF, -0x10, -0x11, 0x10, n * 256, n * 256 - 0x10, n * 256 + 0x10, -n * 256, 0x70, 0x80, 0x170, n * 256 + 0x70, n * 256 + 0x80, 0xFF70,
                              rng.randrange(-0x900, 0x900)]) & 0xFFFFFFFF


def _fmts(ctx):
    """PrintCardSlotStatus(x, kind, a2, a3): the format pointers CardResultOtherFormat ... point to printf formats."""
    rng = ctx.rng
    for name, text in (('CardResultOtherFormat', b'N%d:%d\0'), ('CardResult1Format', b'ONE %d,%d\0'), ('CardResult0Format', b'ZERO %d/%d\0'),
                       ('CardAbsentFormat', b'%d%d\0'), ('CardFlaggedFormat', b'X%dY%d\0')):
        p = ctx.scratch(32)
        ctx.wbytes(p, text)
        ctx.w32(ctx.sym[name], p)
    ctx.args[0] = rng.choice([0, 1, 0x40, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])      # the callee takes a s16
    ctx.args[1] = rng.choice([0, 0, 1, 2, 0xFFFF, rng.getrandbits(16)])
    ctx.args[2] = rng.getrandbits(32)
    ctx.args[3] = rng.choice([0, 1, 2, 3, 0x8000, 0x8001, 0xFFFF, 0x10000, 0x10001, rng.getrandbits(32)])


def _movie(ctx):
    ctx.args[0] = ctx.scratch(0x40)
    ctx.args[1] = ctx.rng.choice([0, 1, 60, 0xFFFFFFFF, ctx.rng.getrandbits(32)])


def _palette_cache(ctx, rows=None):
    """The palette cache: PaletteCacheRows rows of 257 halfwords, the first one is the CLUT id."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 3, 4]) if rows is None else rows
    ctx.w8(ctx.sym['PaletteCacheRows'], n)
    ids = [rng.choice([0, 1, 0x7FC0, rng.getrandbits(16)]) for _ in range(4)]
    for r in range(4):
        ctx.wbytes(ctx.sym['PaletteCache'] + r * 514, bytes(rng.getrandbits(8) for _ in range(514)))
        ctx.w16(ctx.sym['PaletteCache'] + r * 514, ids[r])
    return ids


def _find_clut(ctx):
    ids = _palette_cache(ctx)
    ctx.args[0] = ctx.rng.choice(ids + [0xFFFF, ctx.rng.getrandbits(16)])


def _add_clut(ctx):
    ids = _palette_cache(ctx)
    ctx.args[0] = ctx.rng.choice(ids + [ctx.rng.getrandbits(16)])
    pal = ctx.scratch(512)
    ctx.wbytes(pal, bytes(ctx.rng.getrandbits(8) for _ in range(512)))
    ctx.args[1] = pal
    ctx.wbytes(ctx.sym['PaletteBuffer'], bytes(ctx.rng.getrandbits(8) for _ in range(512)))


def _fix_palettes(ctx):
    rng = ctx.rng
    ids = _palette_cache(ctx)
    ctx.wbytes(ctx.sym['PaletteBuffer'], bytes(rng.getrandbits(8) for _ in range(512)))
    sl = ctx.sym['TextureSets'] + rng.randrange(0, 10) * 0x4E0
    for i in range(14):
        e = sl + 0x104 + 36 * i
        for off in range(0, 36, 4):
            ctx.w32(e + off, rng.getrandbits(32))
        ctx.w32(e + 0x20, rng.choice([6, 6, 0, 1, 5, 7]))
    ctx.args[0] = (sl - ctx.sym['TextureSets']) // 0x4E0
    ctx.rets['GetClut'] = lambda m: m.rng.choice(ids + [m.rng.getrandbits(16)])


def _model(ctx):
    """DrawMenuItem3D(a0, a1, a2, a3, 0, ang, flag): a0, a2, a3 are s16 passed extended."""
    rng = ctx.rng
    sh = lambda: rng.choice([0, 1, -1, 0x400, -0x400, 0x1000, 0xFFF, 0x800, rng.randrange(-0x1100, 0x1100)]) & 0xFFFFFFFF
    ctx.args[0] = sh()
    ctx.args[1] = rng.randrange(0, 7)
    ctx.args[2] = sh()
    ctx.args[3] = sh()
    ctx.args[4] = 0
    ctx.args[5] = rng.choice([0, 6, 0xFFF, rng.getrandbits(12)])
    ctx.args[6] = rng.choice([0, 0, 1, 2])
    ctx.w32(ctx.sym['CarouselDirection'], rng.choice([3, 3, 0, 1, 2]))
    for i in range(7):
        ctx.w32(ctx.sym['ItemOrder'] + 4 * i, rng.choice([i, rng.randrange(0, 7), 1]))
    ctx.w16(ctx.sym['CarouselIndex'], rng.getrandbits(16))


def _spin(ctx):
    """PlaceCarouselItem(unused, a1, a2, a3): a2/a3 are s16 passed extended; EnabledItemCount is the (non-zero) entry count."""
    rng = ctx.rng
    ctx.w32(ctx.sym['EnabledItemCount'], rng.choice([1, 2, 3, 5, 7, 8, 13, rng.randrange(1, 40)]))
    ctx.w16(ctx.sym['CarouselSpinAngle'], rng.getrandbits(16))
    ctx.args[1] = rng.randrange(0, 7)
    ctx.args[2] = rng.choice([0, 1, 0xFF, 0x100, -1, -0x100, -0x101, 0x7FFF, -0x8000, rng.randrange(-0x2000, 0x2000)]) & 0xFFFFFFFF
    ctx.args[3] = rng.choice([0, 1, -1, 0x7FFF, -0x8000, rng.randrange(-300, 300)]) & 0xFFFFFFFF


def _steps(ctx):
    """GetCarouselSnapDistance(a0, a1): EnabledItemCount = number of entries (step = 0x1000 / n); a0 is a s16 passed extended."""
    rng = ctx.rng
    n = rng.choice([1, 2, 3, 5, 7, 8, 13, 0x1000, rng.randrange(1, 64)])
    ctx.w32(ctx.sym['EnabledItemCount'], n)
    step = 0x1000 // n
    ctx.w16(ctx.sym['CarouselIndex'], rng.getrandbits(16))
    base = rng.choice([0, step, 2 * step, 3 * step, rng.randrange(-0x2000, 0x2000)])
    ctx.args[0] = (base + rng.choice([0, 0, 1, step // 2, -step // 2, step - 1])) & 0xFFFFFFFF
    if rng.random() < 0.15:                          # lands exactly on the last item (n * step)
        ctx.args[0] = 1
        ctx.args[1] = (n * step - 1) & 0xFFFFFFFF
        return
    ctx.args[1] = rng.choice([0, step, -step, 5, step // 2, rng.randrange(-0x1800, 0x1800), rng.getrandbits(16)]) & 0xFFFFFFFF
    if rng.random() < 0.3:
        ctx.rets['GetAngleDifference'] = lambda m: m.rng.choice([0, 1, -1, 0x100, -0x100, m.rng.randrange(-0x800, 0x800)]) & 0xFFFFFFFF


def _spinner(ctx):
    """CarouselStateMachine(): the state machine of the picker, ItemOrder holds item numbers (0..6)."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 3, 5, 7])
    ctx.w32(ctx.sym['EnabledItemCount'], n)
    ctx.w32(ctx.sym['CarouselDirection'], rng.choice([0, 1, 2, 3, 4, 5, 6, 4, 5, 0]))
    items = [rng.randrange(0, 7) for _ in range(7)]
    for i in range(7):
        ctx.w32(ctx.sym['ItemOrder'] + 4 * i, items[i])
    ctx.w16(ctx.sym['CarouselPosition'], rng.choice([0, 0x100, 0x7FFF, -0x100, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['CarouselSlidePos'], rng.choice([-0x32, 0, 0x90, 0x94, 0x95, 0x120, 0x12B, 0x12C, 0xA0, rng.randrange(-100, 400)]))
    ctx.w16(ctx.sym['CarouselSpinAngle'], rng.getrandbits(16))
    ctx.w16(ctx.sym['CarouselIndex'], rng.getrandbits(16))
    ctx.w32(ctx.sym['CurrentScreen'], rng.getrandbits(32))
    ctx.rets['GetCurrentMessageId'] = lambda m: m.rng.choice(items + [m.rng.getrandbits(16)])


def _dev(ctx):
    """A device table DeviceOps whose status / read callbacks are stubs."""
    rng = ctx.rng
    d = ctx.hscratch(0x40)
    ctx.w32(d + 0x1C, ctx.sym['CheckCard'])
    ctx.w32(d + 0x34, ctx.sym['GetCardFreeBlocks'])
    ctx.w32(ctx.sym['DeviceOps'], d)
    ctx.rets['CheckCard'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(16)])
    ctx.rets['GetCardFreeBlocks'] = lambda m: m.rng.choice([0, 0, 0, 0, 1, 1, 1, 2, 0x8000, 0x10000, m.rng.getrandbits(16)])


def _menu(ctx):
    """CardStatusScreen(): the memory card status screen."""
    rng = ctx.rng
    _dev(ctx)
    ctx.w16(ctx.sym['CardStatusScreenDone'], rng.choice([0, 0, 0, 0, 0, 1]))
    ctx.w16(ctx.sym['CardStatusInitPending'], rng.choice([0, 0, 1]))
    ctx.w16(ctx.sym['CardPresenceBits'], rng.getrandbits(2))
    ctx.w32(ctx.sym['PollFrameCounter'], rng.choice([3, 3, 0xB, 0x13, 0, 8, 0x1F, 4, 7, 0xF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['CardSlotCooldown'], rng.choice([0, 1, 2, 10, 0xFFFF]))
    ctx.w16(ctx.sym['D_8009695E'], rng.choice([0, 1, 2, 10, 0xFFFF]))
    ctx.w32(ctx.sym['CardReadResult0'], rng.choice([0, 1, 2, 0x8000, 0x8001, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['CardReadResult1'], rng.choice([0, 1, 2, 0x8000, 0x8001, rng.getrandbits(16)]))
    for n in ('CardSlot1StatusText', 'CardSlot2StatusText', 'CardSlotLabelFormat', 'CardMessageLine1', 'CardMessageLine2', 'CardMessageLine3', 'CardMessageLine4',
              'CardMessageLine5', 'CardPromptText', 'CardResultOtherFormat', 'CardResult1Format', 'CardResult0Format', 'CardAbsentFormat', 'CardFlaggedFormat'):
        p = ctx.scratch(32)
        ctx.wbytes(p, b'T%d' + bytes([ord('a') + len(n) % 7]) + b'%d' + bytes([0]))
        ctx.w32(ctx.sym[n], p)


def _poll(ctx):
    """PollCardPorts(second): PollFrameCounter is the frame counter that selects what is polled."""
    rng = ctx.rng
    _dev(ctx)
    ctx.args[0] = rng.choice([0, 1])
    ctx.w32(ctx.sym['PollFrameCounter'], rng.choice([0, 3, 8, 0xB, 0x13, 0x1F, 0xF, 4, 7, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['CardPresenceBits'], rng.getrandbits(16))


def _rect_entries(ctx):
    """FrontEndImage0 ... are entries of 0x30 bytes: random words (positions, clut, tpage)."""
    rng = ctx.rng
    for n in ('FrontEndImage0', 'FrontEndImage1', 'FrontEndImage2', 'FrontEndImage3'):
        ctx.wbytes(ctx.sym[n], bytes(rng.getrandbits(8) for _ in range(0x30)))
    for n in ('BackdropPrimA', 'BackdropPrimB'):
        pass


def _pad46(ctx):
    """DecodeDpadDirection(): PadHeldState is a pad word (active low); the d-pad bits are mostly single buttons."""
    rng = ctx.rng
    ctx.w16(ctx.sym['PadHeldState'], ~rng.choice([0x100, 0x200, 0x400, 0x800, 0x300, 0x500, 0xF00, 0, 0x1000, rng.getrandbits(16)]) & 0xFFFF)


def _cursor(ctx):
    """AdvanceEntryRotation / StepEntryRotation(i): i selects a 0x18 byte entry of MenuCursors; its angle is at +0xE."""
    rng = ctx.rng
    i = rng.randrange(0, 4)
    ctx.args[0] = i
    ctx.w16(ctx.sym['MenuCursors'] + 0x18 * i + 0xE, rng.choice([0, 0x700, 0x701, 0x8FF, 0x900, 0xAFF, 0xB00, 0xB01, 0xCFF, 0xD00,
                                                                0xFFFF, 0x1B01, 0xA00, 0xA01, 0xBFF, 0xC00, rng.getrandbits(16)]))


def _teardown(ctx):
    rng = ctx.rng
    if rng.random() < 0.8:
        d = ctx.hscratch(0x40)
        ctx.w32(d + 4, ctx.sym['FreeSaveSlotBuffer'])
        ctx.w32(ctx.sym['DeviceOps'], d)
    else:
        ctx.w32(ctx.sym['DeviceOps'], 0)
    ctx.w16(ctx.sym['FrontendModelGeneration'], rng.getrandbits(16))
    ctx.w16(ctx.sym['FrontEndMessageGen'], rng.getrandbits(16))
    ctx.w32(ctx.sym['FrontendBlockMark'], rng.getrandbits(32))
    ctx.w32(ctx.sym['DeviceOpsOpen'], rng.getrandbits(32))


def _load_subs(ctx):
    """LoadFrontEndAsset(entry, subA, subB): the asset size / setup results come from stubs."""
    rng = ctx.rng
    ctx.args[0] = ctx.scratch(0x20)
    ctx.args[1] = ctx.scratch(0x20)
    ctx.args[2] = ctx.scratch(0x20)
    blocks = [ctx.hscratch(0x40) for _ in range(3)]
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 0x40, 0x1000, 0x20000])
    ctx.rets['AllocMemory'] = lambda m: m.rng.choice(blocks)
    ctx.rets['LoadSubFile'] = lambda m: 0 if m.rng.random() < 0.85 else m.rng.choice([1, 2, 0xFFFFFFFF])


def _main_loop(ctx):
    rng = ctx.rng
    ctx.rets['VSync'] = lambda m: 0


def _dispatch(ctx):
    """UpdateScreenDispatcher(): the front end state dispatcher (CurrentScreen = screen, 0..15)."""
    rng = ctx.rng
    ctx.w32(ctx.sym['CurrentScreen'], rng.choice(list(range(16)) + [16, 17, 0xFFFFFFFF]))
    ctx.w16(ctx.sym['IdleTimer'], rng.choice([0, 0x383, 0x384, 0x385, 0x7FFF, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0xFFFF, 0xFFFF, 0xFFFF, 0xFEFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['StartScreenToggleCounter'], rng.choice([2, 3, 6, 7, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 1, 2, 2, 3, 0xFFFF]))
    ctx.w8(ctx.sym['SavedSelection'], rng.getrandbits(8))
    ctx.w32(ctx.sym['PollFrameCounter'], rng.getrandbits(32))


def _build_menu(ctx):
    """BuildScreenMenu(screen): screen ids are the ones of the table ScreenTable (5 entries of 0x10 bytes), sometimes unknown."""
    rng = ctx.rng
    d = ctx.hscratch(0x40)
    ctx.w32(d + 8, ctx.sym['GetSlotLabel'])
    ctx.w32(ctx.sym['DeviceOps'], d)
    texts = []
    for t in (b'A', b'MEMORY CARD', b'', b'X' * 40):
        p = ctx.scratch(48)
        ctx.wbytes(p, t + bytes([0]))
        texts.append(p)
    ctx.rets['GetSlotLabel'] = lambda m: m.rng.choice(texts)
    for k in range(0x300):                      # the language table TextStrings (the random data area overwrote it)
        ctx.w32(ctx.sym['TextStrings'] + 4 * k, rng.choice(texts))
    ids = [ctx.r32(ctx.sym['ScreenTable'] + 0x10 * k) & 0xFFFF for k in range(5)]
    for k in range(5):                              # own item lists: plain ids, special ids 0x8000 | 0..8
        e = ctx.sym['ScreenTable'] + 0x10 * k
        items = ctx.hscratch(0x20)
        n = rng.randrange(0, 8)
        for j in range(8):
            ctx.w16(items + 2 * j, rng.choice([0, 1, 5, 0x20, 0x8000, 0x8001, 0x8006, 0x8007, 0x8008, 0x8000 | rng.randrange(0, 9), rng.randrange(0, 0x200)]))
        ctx.w32(e + 4, items)
        ctx.w16(e + 8, n)
        ctx.w16(e + 0xA, rng.choice([0, 0x10, 0x20, rng.getrandbits(16)]))
        ctx.w16(e + 0xC, rng.choice([0, 0x40, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice(ids + ids + [0, 0xFFFF, rng.getrandbits(8)])
    ctx.w16(ctx.sym['ScreenState'], rng.getrandbits(16))
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.getrandbits(16))


def _sprite(ctx):
    """DrawFlatSprite(out, x, y, tex, rgb, depth): primitive buffer and ordering table in free RAM."""
    rng = ctx.rng
    area = ctx.hscratch(0x3000)
    ot = area + 0x1000
    for k in range(0x400):
        ctx.w32(ot + 4 * k, rng.choice([0, 0x00FFFFFF, 0x80123456, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    buf = ctx.hscratch(0x200)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], buf)
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 5, 0xFFFFFFFF]))
    tex = ctx.scratch(16)
    ctx.wbytes(tex, bytes(rng.getrandbits(8) for _ in range(16)))
    rgb = ctx.scratch(4)
    ctx.wbytes(rgb, bytes(rng.getrandbits(8) for _ in range(4)))
    ctx.args[0] = ctx.scratch(8)
    ctx.args[1] = rng.choice([0, 160, -1, 0x7FFF, -0x8000, rng.randrange(-300, 600)]) & 0xFFFFFFFF
    ctx.args[2] = rng.choice([0, 120, -1, 0x7FFF, -0x8000, rng.randrange(-300, 600)]) & 0xFFFFFFFF
    ctx.args[3] = tex
    ctx.args[4] = rgb
    ctx.args[5] = rng.choice([0, 1, 31, 32, 0x7FFF, 0x7FE0, 0x7FDF, -1, -32, -0x8000, rng.randrange(-0x8000, 0x8000), 0x2000]) & 0xFFFFFFFF


_CURSOR_MASKS = ('D_80082C5A', 'D_80082C5E', 'D_80082C60', 'D_80082C64', 'D_80082C66', 'D_80082C68', 'D_80082C6A', 'D_80082C6C', 'D_80082C6E')


def _debug_cursor(ctx):
    """UpdateDebugCursor(): pad word D_80082C2A (current) / D_80082C2C (edge) against button masks (one bit each)."""
    rng = ctx.rng
    bits = [1 << k for k in range(16)]
    for n in _CURSOR_MASKS:
        ctx.w16(ctx.sym[n], rng.choice(bits))
    pad = 0xFFFF
    for n in _CURSOR_MASKS:                          # press some of the buttons (clear their bits)
        if rng.random() < 0.25:
            pad &= ~ctx.r32(ctx.sym[n]) & 0xFFFF
    ctx.w16(ctx.sym['D_80082C2A'], pad)
    ctx.w16(ctx.sym['D_80082C2C'], rng.choice([0xFFFF, pad, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['DebugCursorEnabled'], rng.choice([0, 1, 1, 1, 2]))
    ctx.w16(ctx.sym['DebugCursorX'], rng.choice([0, 1, 7, 8, 0xF, 0x10, 0x13F, 0x138, 0x12F, 0x140, rng.getrandbits(9)]))
    ctx.w16(ctx.sym['DebugCursorY'], rng.choice([0, 1, 7, 8, 0xF, 0x10, 0xEF, 0xE8, 0xDF, 0xF0, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['ScrollMinPosition'], rng.getrandbits(16))
    ctx.w16(ctx.sym['ScrollStepAcceleration'], rng.choice([0, 1, 2, 0x4000, 0x8000, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['ScrollBlinkCounter'], rng.choice([0, 0xE, 0xF, 0x1E, 0x1F, 0xFFFF, rng.getrandbits(16)]))


def _debug_draw(ctx):
    rng = ctx.rng
    ot = ctx.hscratch(0x1000)
    for k in range(0x400):
        ctx.w32(ot + 4 * k, rng.choice([0, 0x00FFFFFF, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 3]))
    ctx.w16(ctx.sym['DebugCursorEnabled'], rng.choice([0, 1, 1, 1]))
    ctx.w16(ctx.sym['DebugCursorX'], rng.choice([0, 3, 4, 0x13F, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['DebugCursorY'], rng.choice([0, 3, 4, 0xEF, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['ScrollMinPosition'], rng.getrandbits(16))


def _back_buttons(ctx):
    rng = ctx.rng
    masks = [1 << rng.randrange(0, 16) for _ in range(3)]
    for n, m in zip(('D_80082B8E', 'D_80082B7C', 'D_80082B7E'), masks):
        ctx.w16(ctx.sym[n], m)
    pad = 0xFFFF
    for m in masks:
        if rng.random() < 0.3:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], rng.choice([pad, pad, 0xFFFF, rng.getrandbits(16)]))


def _scroll_marker(ctx):
    rng = ctx.rng
    base = rng.choice([0, 0x10, -0x40, 0x100, rng.randrange(-0x400, 0xCE0)])
    ctx.w16(ctx.sym['ScrollMinPosition'], base & 0xFFFF)
    ctx.w16(ctx.sym['OrbitSpriteDepth'], rng.choice([0, 0x10, 0x20, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([base, base + 1, 0xCE4, 0xCE3, 0x600, -0x100, rng.randrange(-0x2000, 0x2000)]) & 0xFFFFFFFF
    tex = ctx.hscratch(0x200)
    ctx.rets['GetTextureOffset'] = lambda m: tex


def _entry_step(ctx):
    rng = ctx.rng
    i = rng.randrange(0, 5)
    ctx.args[0] = i
    e = ctx.sym['MenuCursors'] + 0x18 * i
    spacing = rng.choice([0, 4, 0x10, 0x20, 0x7FFF, -8, rng.randrange(-100, 100)])
    ctx.w16(ctx.sym['OrbitSpriteDepth'], spacing & 0xFFFF)
    ctx.w16(e + 6, rng.choice([0, 5, -5, 10, -10, 0x50, -0x50, rng.getrandbits(16)]))
    ctx.w16(e + 0xA, rng.choice([0, spacing - 1, spacing, spacing + 1, -1, rng.getrandbits(16)]) & 0xFFFF)
    ctx.w16(e + 0x10, rng.choice([0, 1, 0xFF, 0x100, 0x101, 0xF00, 0xF01, 0x1000, 0xFFFF, 0x8000, 0x200, rng.getrandbits(16)]))


def _attach_text(ctx):
    rng = ctx.rng
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.randrange(0, 4))
    if rng.random() < 0.8:
        p = ctx.scratch(48)
        ctx.wbytes(p, rng.choice([b'', b'A', b'HELLO', b'X' * 30]) + bytes([0]))
        ctx.w32(ctx.sym['PendingText'], p)
    else:
        ctx.w32(ctx.sym['PendingText'], 0)


def _carousel_input(ctx):
    rng = ctx.rng
    names = ('PadMaskDown', 'PadMaskUp', 'D_80082B7C', 'D_80082B7E', 'D_80082B8E')
    masks = [1 << k for k in rng.sample(range(16), 5)]
    pad = 0xFFFF
    for n, m in zip(names, masks):
        ctx.w16(ctx.sym[n], m)
        if rng.random() < 0.3:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    ctx.w32(ctx.sym['CarouselDirection'], rng.choice([0, 1, 2, 3, 3, 3, 4, 5, 6]))
    ctx.w16(ctx.sym['IdleTimer'], rng.getrandbits(16))
    ctx.w16(ctx.sym['CarouselIndex'], rng.randrange(0, 7))
    for i in range(7):
        ctx.w32(ctx.sym['ItemOrder'] + 4 * i, rng.getrandbits(32))


def _frame_end(ctx):
    """EndFrontEndFrame(): two display buffers (DrawBuf, 0xB8 bytes) pointing at each other, each with ordering table descriptors."""
    rng = ctx.rng
    bufs = [ctx.hscratch(0xB8) for _ in range(2)]
    for k, b in enumerate(bufs):
        for off in range(0, 0xB8, 4):
            ctx.w32(b + off, rng.getrandbits(32))
        ctx.w32(b + 0xB4, bufs[1 - k])
        for i in range(8):
            if i == 4 or rng.random() < 0.5:
                ob = ctx.hscratch(0x18)
                ot = ctx.hscratch(0x40)
                ctx.w32(ob, ot)
                ctx.w32(ob + 4, rng.choice([1, 2, 4, 8, 16]))
                for off in (8, 0xC, 0x10, 0x14):
                    ctx.w32(ob + off, rng.getrandbits(32))
                ctx.w32(b + 0x94 + 4 * i, ob)
            else:
                ctx.w32(b + 0x94 + 4 * i, 0)
    ctx.w32(ctx.sym['DisplayedBuffer'], rng.choice(bufs))
    ctx.w32(ctx.sym['DrawingBuffer'], rng.choice(bufs))


def _wrap_text(ctx):
    rng = ctx.rng
    d = ctx.hscratch(0x40)
    ctx.w32(d + 0x28, ctx.sym['FormatSaveResultMessage'])
    ctx.w32(ctx.sym['DeviceOps'], d)
    ctx.args[0] = rng.getrandbits(32)
    ctx.wbytes(ctx.sym['WrappedTextLines'], bytes(rng.choice([0, 0, 0, 65, 66, 32]) for _ in range(0x300)))


def _select_range(ctx):
    """MoveMenuSelection(lo, hi): s16 arguments passed extended; CurrentMenuEntry is the selection."""
    rng = ctx.rng
    names = ('PadMaskPrevious', 'PadMaskNext')
    masks = [1 << k for k in rng.sample(range(16), 2)]
    pad = 0xFFFF
    for n, m in zip(names, masks):
        ctx.w16(ctx.sym[n], m)
        if rng.random() < 0.4:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    lo = rng.choice([0, 1, -1, 3])
    hi = lo + rng.choice([0, 1, 4, 7])
    ctx.args[0], ctx.args[1] = lo & 0xFFFFFFFF, hi & 0xFFFFFFFF
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.choice([lo, hi, lo - 1, hi + 1, lo + 1, hi - 1, rng.getrandbits(16)]) & 0xFFFF)
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 1, 2, 3, 0xFFFF, 0x8002]))


def _noise(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([1, 2, 3, 7, 0x100, 0xFFFFFFFF, rng.getrandbits(32) | 1])
    ctx.args[1] = rng.choice([0, 1, 0xFF, 0x100, 0x1FF, rng.getrandbits(16)])
    ctx.w32(ctx.sym['PlasmaRandomState'], rng.choice([0, 1, 0x80000000, 0x40000000, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['PlasmaNoiseScale'], rng.choice([0, 1, 0x10000, 0xFFFF, 0x7FFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['PlasmaEnabled'], rng.choice([0, 1]))


def _marker(ctx):
    rng = ctx.rng
    sh = lambda: rng.choice([0, 1, -1, 160, 0x7FFF, -0x8000, rng.randrange(-400, 400)]) & 0xFFFFFFFF
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = sh(), sh(), rng.getrandbits(32), sh()
    ctx.w8(ctx.sym['SelectedEntry'], rng.choice([0, 1, 2, 3, 0xFF, rng.getrandbits(8)]))


def _stepper(ctx):
    rng = ctx.rng
    names = ('PadMaskDown', 'PadMaskUp')
    masks = [1 << k for k in rng.sample(range(16), 2)]
    pad = 0xFFFF
    for n, m in zip(names, masks):
        ctx.w16(ctx.sym[n], m)
        if rng.random() < 0.4:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    p = ctx.scratch(8)
    mx = rng.choice([0, 10, 100, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(p, rng.choice([0, 1, 5, 9, 10, 11, mx, mx - 1, 0xFFFF, rng.getrandbits(16)]) & 0xFFFF)
    ctx.args[0] = p
    ctx.args[1] = rng.choice([0, 1, 5, 10, 0xFFFF, rng.getrandbits(16)])
    ctx.args[2] = mx
    ctx.w16(ctx.sym['OptionSliderValue'], rng.getrandbits(16))


def _main_menu(ctx):
    rng = ctx.rng
    masks = [1 << k for k in rng.sample(range(16), 2)]
    for n, m in zip(('D_80082B7E', 'D_80082B8E'), masks):
        ctx.w16(ctx.sym[n], m)
    pad = 0xFFFF
    for m in masks:
        if rng.random() < 0.4:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 0, 0, 1, 2, 0x8000]))
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.choice([0, 1, 2, 3, 0xFFFF, rng.getrandbits(16)]))


def _card_screen(ctx):
    rng = ctx.rng
    d = ctx.hscratch(0x40)
    ctx.w32(d + 0x1C, ctx.sym['CheckCard'])
    ctx.w32(d + 0x14, ctx.sym['LoadSaveFile'])
    ctx.w32(ctx.sym['DeviceOps'], d)
    ctx.rets['CheckCard'] = lambda m: m.rng.choice([0, 1, 0x10000, 5])
    ctx.rets['LoadSaveFile'] = lambda m: m.rng.choice([0, 1, 2, 7, 0xFFFFFFFF])
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 0, 0, 1, 2]))
    ctx.w16(ctx.sym['BackdropVisible'], rng.getrandbits(16))
    ctx.w16(ctx.sym['OrbitSpritesHidden'], rng.getrandbits(16))


def _card_select(ctx):
    """LoadFromCardScreen / SaveToCardScreen: three buttons (back, select, select2), the device with status / find / check / io callbacks."""
    rng = ctx.rng
    masks = [1 << k for k in rng.sample(range(16), 3)]
    for n, m in zip(('D_80082B7C', 'D_80082B7E', 'D_80082B8E'), masks):
        ctx.w16(ctx.sym[n], m)
    pad = 0xFFFF
    for m in masks:
        if rng.random() < 0.3:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    d = ctx.hscratch(0x40)
    ctx.w32(d + 0x1C, ctx.sym['CheckCard'])
    ctx.w32(d + 0x14, ctx.sym['LoadSaveFile'])
    ctx.w32(d + 0x10, ctx.sym['CopySlotTo'])
    ctx.w32(d + 0x24, ctx.sym['GetSlotUsedWord'])
    ctx.w32(ctx.sym['DeviceOps'], d)
    ctx.rets['CheckCard'] = lambda m: m.rng.choice([0, 1, 0x10000, 5])
    ctx.rets['LoadSaveFile'] = lambda m: m.rng.choice([0, 1, 2, 7, 0xFFFFFFFF])
    ctx.rets['GetSlotUsedWord'] = lambda m: m.rng.choice([0, 1, 0x10000, 5])
    ctx.rets['WrapDeviceText'] = lambda m: m.rng.choice([0x2, 0xC, 9])
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 0, 0, 1, 2]))
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.choice([0, 1, 2, 3, 4, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['CardPresenceBits'], rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['PollFrameCounter'], rng.getrandbits(32))
    ctx.w16(ctx.sym['CardPresentFlag0'], rng.getrandbits(16))
    ctx.w16(ctx.sym['CardPresentFlag1'], rng.getrandbits(16))


def _options(ctx):
    """OptionsScreen(): options screen. Buttons: down / up (PadMaskDown / 8A), confirm (8E), 8C and back (7C)."""
    rng = ctx.rng
    names = ('PadMaskDown', 'PadMaskUp', 'D_80082B8E', 'D_80082B8C', 'D_80082B7C')
    masks = [1 << k for k in rng.sample(range(16), 5)]
    pad = 0xFFFF
    for n, m in zip(names, masks):
        ctx.w16(ctx.sym[n], m)
        if rng.random() < 0.25:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 0, 0, 1]))
    ctx.w32(ctx.sym['MenuCursorState'], rng.choice([0, 0, 0, 3, 6, 7, 7]))
    ctx.w8(ctx.sym['SelectedEntry'], rng.choice([0, 1, 4, 5, 6, 0xFF, 0x80, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['PrevEntryIndex'], rng.getrandbits(8))
    ctx.w16(ctx.sym['DpadDirection'], rng.getrandbits(16))
    ctx.w16(ctx.sym['OptionsChangedBits'], rng.getrandbits(16))
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.getrandbits(16))
    ctx.w16(ctx.sym['OrbitSpritesShown'], rng.getrandbits(16))


def _shade(ctx):
    """DrawMenuShade(_, _, box, shadow): primitive buffer + ordering table (slot 3 is used)."""
    rng = ctx.rng
    ot = ctx.hscratch(0x1000)
    for k in range(8):
        ctx.w32(ot + 4 * k, rng.choice([0, 0x00FFFFFF, 0x80123456, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 9, 0xFFFFFFFF]))
    box = ctx.scratch(8)
    ctx.wbytes(box, bytes(rng.getrandbits(8) for _ in range(8)))
    ctx.args[2] = box
    ctx.args[3] = rng.choice([0, 0, 1, 2, 0x10000, 0xFFFF])


def _leader(ctx):
    """DrawLeaderLine(entry, x1, y2, mode): entry = x, y, w, h (u16 each); x1 / y2 are u16 passed extended."""
    rng = ctx.rng
    ot = ctx.hscratch(0x1000)
    for k in range(8):
        ctx.w32(ot + 4 * k, rng.choice([0, 0x00FFFFFF, 0x80123456, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 9, 0xFFFFFFFF]))
    e = ctx.scratch(8)
    for k in range(4):
        ctx.w16(e + 2 * k, rng.choice([0, 1, 2, 40, 100, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.args[0] = e
    ctx.args[1] = rng.choice([0, 100, 0x7FFF, rng.getrandbits(16), (ctx.r32(e) & 0xFFFF) + 20,
                              ((ctx.r32(e) & 0xFFFF) - 2 + ((ctx.r32(e + 4) & 0xFFFF) ^ 0x8000) - 0x8000) & 0xFFFF])
    ctx.args[2] = rng.getrandbits(16)
    ctx.args[3] = rng.choice([0, 1, 2, 3, 0xFFFFFFFF])


def _scroll_anim(ctx):
    """UpdateScrollAnimation(): state MenuCursorState (0..8), position ScrollBarPosition, base ScrollMinPosition (never 0xCE4: the original divides by the difference)."""
    rng = ctx.rng
    base = rng.choice([0, 0x10, 0x100, 0x7F0, 0xC00, 0xCE3, -0x40, rng.randrange(-0x400, 0xCE0)])
    ctx.w16(ctx.sym['ScrollMinPosition'], base & 0xFFFF)
    ctx.w32(ctx.sym['MenuCursorState'], rng.choice(list(range(9))))
    pos = rng.choice([base, base + 0xE6, base + 0xE7, 0xCE4, 0xCE4 - 0xE6, 0xCE4 - 0xE7, 0xCE4 + 0xE6, rng.randrange(-0x400, 0xE00)])
    ctx.w16(ctx.sym['ScrollBarPosition'], pos & 0xFFFF)
    ctx.w8(ctx.sym['SelectedEntry'], rng.getrandbits(8))
    ctx.w8(ctx.sym['PrevEntryIndex'], rng.getrandbits(8))
    ctx.w16(ctx.sym['OrbitSpritesShown'], rng.getrandbits(16))


def _list_update(ctx):
    """UpdateMenuListScreens(_, count, flag): the entries of MenuCursors (0x18 bytes each) are updated by the (real) per entry functions."""
    rng = ctx.rng
    ctx.args[1] = rng.choice([0, 1, 2, 3, 5, 0x10000, 0xFFFF & rng.getrandbits(3)])
    ctx.args[2] = rng.getrandbits(16)
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.choice([0, 1, 2, 0xFFFF]))
    ctx.w32(ctx.sym['PendingScreenMenu'], rng.getrandbits(32))
    ctx.w16(ctx.sym['OrbitSpriteDepth'], rng.choice([0, 0x10, 0x20, 0x7FFF]))
    for i in range(6):
        e = ctx.sym['MenuCursors'] + 0x18 * i
        for off in (6, 8, 0xA, 0xE, 0x10):
            ctx.w16(e + off, rng.choice([0, 0xA, 0xFFF6, 0x100, 0x701, 0xB01, rng.getrandbits(16)]))
    ctx.rets['FlyOutMenuEntry'] = lambda m: m.rng.choice([0, 1, 2, 0x10000])


def _quad_env(ctx):
    rng = ctx.rng
    ot = ctx.hscratch(0x1000)
    for k in range(0x200):
        ctx.w32(ot + 4 * k, rng.choice([0, 0x00FFFFFF, 0x80123456, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x100))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 9, 0xFFFFFFFF]))
    ctx.rets['RotTransPers4'] = lambda m: m.rng.choice([0, 1, 7, 8, 9, 100, 0x400, -1, -8, -9, m.rng.randrange(-0x400, 0x600)]) & 0xFFFFFFFF


def _sprite3d(ctx):
    """DrawSprite3D(out, pos, rot, tex, rgb, scale, mode)."""
    rng = ctx.rng
    _quad_env(ctx)
    pos = ctx.scratch(8)
    for k in range(3):
        ctx.w16(pos + 2 * k, rng.choice([0, 1, -1, 0x100, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    rot = ctx.scratch(8)
    ctx.wbytes(rot, bytes(rng.getrandbits(8) for _ in range(8)))
    tex = ctx.scratch(16)
    ctx.wbytes(tex, bytes(rng.getrandbits(8) for _ in range(16)))
    rgb = ctx.scratch(8)
    ctx.wbytes(rgb, bytes(rng.getrandbits(8) for _ in range(4)))
    mode = rng.choice([0, 0, 1, 2, 0xFFFF])
    scale = rng.choice([1, 2, 0x100, 0x800, 0x1000, 0x2000, 0x7FFF, rng.randrange(1, 0x4000)])
    if mode == 0 and rng.random() < 0.3:
        scale = rng.choice([0, 0x8000, 0xFFFF])
    ctx.args[:7] = [ctx.scratch(8), pos, rot, tex, rgb, scale, mode]


def _fly_out(ctx):
    """FlyOutMenuEntry(i): the entry spins until 0xC00, then drifts; OrbitSpriteDepth (spacing) never in 0 .. 11 (a division by d)."""
    rng = ctx.rng
    _quad_env(ctx)
    ctx.args[0] = rng.randrange(0, 4)
    ctx.w16(ctx.sym['ScreenState'], rng.choice([2, 2, 2, 2, 1, 3]))
    ctx.w16(ctx.sym['OrbitSpriteDepth'], rng.choice([12, 24, 0x100, 0x7FFF, 0xFFF4, 0x8000, rng.randrange(12, 0x400)]))
    tex = ctx.hscratch(0x200)
    ctx.rets['GetTextureOffset'] = lambda m: tex
    e = ctx.sym['MenuCursors'] + 0x18 * ctx.args[0]
    ctx.w16(e + 0xE, rng.choice([0, 0x600, 0x601, 0x700, 0x701, 0x7FF, 0x800, 0xAFF, 0xB01, 0xBFF, 0xC00, 0xCFF, 0xD00, 0xFFFF, rng.getrandbits(16)]))
    for off in (6, 8, 0xA):
        ctx.w16(e + off, rng.choice([0, 1, 5, 0x40, 0xFFF0, 0x7FFF, rng.getrandbits(16)]))
    sp = ctx.r32(ctx.sym['OrbitSpriteDepth']) & 0xFFFF
    d = (sp - 0x10000 if sp & 0x8000 else sp) // 12
    ctx.w16(e + 0xA, rng.choice([0, 0x10, 0x20, 0x100, 0xFFFF, 2 * d, 2 * d + 1, 2 * d - 1, rng.randrange(0, 0x400)]) & 0xFFFF)


def _credits(ctx):
    """DrawCredits(): the loop ends when the pad word PadButtons[0] has a pressed exit button; the setup presses one (or both) of them at
    the N-th pad poll. Long runs (N up to 220 frames) let the scroll position reach the last credit lines and the speed limits."""
    rng = ctx.rng
    n = rng.choice([1, 2, 3, 5, 9, 30, 60, 60, 220, 220])
    ctx.rets['@pad_exit_after'] = n
    ctx.rets['@insn_limit'] = 8000000
    m1, m2 = 1 << rng.randrange(16), 1 << rng.randrange(16)
    ctx.w16(ctx.sym['PadButtons'] + 2 * 27, m1)
    ctx.w16(ctx.sym['PadButtons'] + 2 * 35, m2)
    ctx.rets['@pad_exit_value'] = rng.choice([~m1 & 0xFFFF, ~m2 & 0xFFFF, ~(m1 | m2) & 0xFFFF])
    ctx.w16(ctx.sym['PadButtons'], 0xFFFF)
    k1, k2 = 1 << rng.randrange(16), 1 << rng.randrange(16)
    ctx.w16(ctx.sym['PadButtons'] + 2 * 30, k1)
    ctx.w16(ctx.sym['PadButtons'] + 2 * 31, k2)
    ctx.w16(ctx.sym['PadButtons'] - 2, rng.choice([0xFFFF, ~k1 & 0xFFFF, ~k2 & 0xFFFF, ~k1 & ~k2 & 0xFFFF, rng.getrandbits(16)]))


def _plasma(ctx):
    """SubdividePlasma(x0, y0, x1, y1): small rectangles (the recursion makes 4^levels calls); pixel reads / noise come from stubs."""
    rng = ctx.rng
    x0 = rng.randrange(0, 20)
    ctx.args[0] = x0
    ctx.args[1] = rng.randrange(0, 20)
    ctx.args[2] = x0 + rng.choice([0, 1, 2, 3, 4, 5, 8, 9, 12])
    ctx.args[3] = ctx.args[1] + rng.choice([0, 1, 2, 3, 4, 8, 12])
    ctx.w16(ctx.sym['PlasmaAverageEnabled'], rng.choice([0, 1]))
    ctx.rets['ReadPlasmaByte'] = lambda m: 0 if m.rng.random() < 0.5 else m.rng.getrandbits(8)
    ctx.rets['AverageColourBytes'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['ManhattanDistance'] = lambda m: m.rng.randrange(-5, 40) & 0xFFFFFFFF
    ctx.rets['GetPlasmaNoise'] = lambda m: m.rng.getrandbits(8)


def _logo_draw(ctx):
    """DrawLogoSprite(out, rot, rgb, tex, scale, z)."""
    rng = ctx.rng
    _quad_env(ctx)
    ctx.rets['SubdividePolyC'] = lambda m: m.rng.choice([0, 0, 1, 2, 5])
    rot = ctx.scratch(8)
    ctx.wbytes(rot, bytes(rng.getrandbits(8) for _ in range(8)))
    tex = ctx.scratch(16)
    ctx.wbytes(tex, bytes(rng.getrandbits(8) for _ in range(16)))
    rgb = ctx.scratch(8)
    ctx.wbytes(rgb, bytes(rng.getrandbits(8) for _ in range(4)))
    ctx.args[:6] = [ctx.scratch(8), rot, rgb, tex, rng.choice([0, 1, 0x800, 0x1000, 0x7FFF, 0xFFFF, 0x8000, rng.getrandbits(16)]),
                    rng.choice([0, 0x800, 0x1000, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)])]


def _logo_spin(ctx):
    """SpinningLogoState(slot): slot state and the logo object (Ovl1Spin)."""
    rng = ctx.rng
    _quad_env(ctx)
    ctx.rets['SubdividePolyC'] = lambda m: 0
    o = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(o + off, rng.choice([0, 1, rng.getrandbits(16)]))
    ctx.w16(o + 0x10, rng.getrandbits(16))
    ctx.w16(o + 0x12, rng.getrandbits(16))
    ctx.w16(o + 0x14, rng.choice([0, 0, 0, 0x10, 0xFFF, 0x1000, 0xFFF0, rng.getrandbits(16)]))
    ctx.w32(o + 0x3C, rng.choice([0, 0x12B, 0x12C, 0x13F, 0x140, 0x141, 0xE60, 0xE61, 0xE74, 0xE75, 0x1000, 0x7FFFFFFF, rng.randrange(0, 0x1000)]))
    ctx.w32(o + 0x40, rng.choice([0, 9, 0xA, 0xB, 0xC7, 0xC8, 0xC9, rng.randrange(0, 0xE0)]))
    ctx.w32(o + 0x44, rng.choice([0, 0, 0x40, -0x40, 0x7FF, 5, rng.getrandbits(12)]) & 0xFFFFFFFF)
    ctx.w32(o + 0x48, rng.choice([0, 1, 0x1FDE, 0x1FDF, 0x1FE0, 0x1FFF, 0x2000, 0x2001, rng.randrange(0, 0x2200)]))
    ctx.w32(o + 0x4C, ctx.hscratch(0x20))
    s = ctx.hscratch(0x40)
    ctx.w16(s + 0x32, rng.choice([3, 0x1B, 0x1B, 0x1C, 0x1D, 0, 2, 0x1E]))
    ctx.w32(s + 0x38, o)
    ctx.args[0] = s


def _logo_scene(ctx):
    """RunLogoScene(): the logo scene loop; slots and the list come from stubs, the list empties at the N-th RunSlotList."""
    rng = ctx.rng
    lst = ctx.hscratch(0x10)
    ctx.w32(lst + 0xC, rng.choice([0, 1, 2]))
    ctx.rets['AllocSlotList'] = lambda m: lst
    slots = []
    for _ in range(2):
        o = ctx.hscratch(0x60)
        s = ctx.hscratch(0x40)
        ctx.w32(s + 0x38, o)
        slots.append(s)
    state = {'i': 0}
    def next_slot(m):
        v = slots[m.slot_i % 2] if hasattr(m, 'slot_i') else slots[0]
        m.slot_i = getattr(m, 'slot_i', 0) + 1
        return v
    ctx.rets['AllocFileSlot'] = next_slot
    tex = ctx.hscratch(0x40)
    ctx.rets['GetTextureOffset'] = lambda m: tex
    ctx.rets['@list_done_after'] = rng.choice([1, 2, 3, 6])
    ctx.rets['@pad_exit_after'] = rng.choice([1, 2, 3, 5])
    m1, m2, m3 = [1 << k for k in rng.sample(range(16), 3)]
    ctx.w16(ctx.sym['PadButtons'] + 2 * 27, m1)
    ctx.w16(ctx.sym['PadButtons'] + 2 * 35, m2)
    ctx.w16(ctx.sym['PadButtons'] + 2 * 26, m3)
    ctx.w16(ctx.sym['PadButtons'], rng.choice([0xFFFF, ~m1 & 0xFFFF, ~m2 & 0xFFFF, ~m3 & 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['@pad_exit_value'] = ctx.r32(ctx.sym['PadButtons']) & 0xFFFF


def _plasma_gen(ctx):
    """GeneratePlasmaTexture(b): request block of 0x24 bytes (corner rectangle as words, four corner colours, noise words, VRAM position)."""
    rng = ctx.rng
    _fill_map(ctx)
    b = ctx.scratch(0x28)
    for off in range(0, 0x28, 4):
        ctx.w32(b + off, rng.getrandbits(32))
    for off in (0, 4, 8, 0xC):
        ctx.w32(b + off, rng.choice([0, 1, 0x80, 0xFF, 0x100, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.args[0] = b
    ctx.rets['@insn_limit'] = 2000000       # the byte loop of the C version needs ~330000 instructions


def _pal_step(ctx):
    """StepPaletteAnimation(obj): obj = (src pointer, _, step, pos) with u16 step / pos."""
    rng = ctx.rng
    obj = ctx.scratch(8)
    src = ctx.hscratch(0x400)
    ctx.wbytes(src, bytes(rng.getrandbits(8) for _ in range(0x400)))
    ctx.w32(obj, src)
    ctx.w16(obj + 4, rng.choice([0, 1, 2, 0x10, 0x80, 0xFF, 0x100, 0x101]))
    ctx.w16(obj + 6, rng.choice([0, 1, 0x7F, 0xF0, 0xFF, 0x100, 0x101, 0xFFFF, rng.randrange(0, 0x100)]))
    ctx.wbytes(ctx.sym['AnimatedPalette'], bytes(rng.getrandbits(8) for _ in range(0x300)))
    ctx.w16(ctx.sym['PlasmaEnabled'], rng.choice([0, 1]))
    ctx.w16(ctx.sym['AnimatedPaletteX'], rng.getrandbits(16))
    ctx.w16(ctx.sym['AnimatedPaletteY'], rng.getrandbits(16))
    ctx.args[0] = obj


def _pal_rotate(ctx):
    rng = ctx.rng
    obj = ctx.scratch(0x10)
    pal = ctx.hscratch(0x200)
    ctx.wbytes(pal, bytes(rng.getrandbits(8) for _ in range(0x200)))
    ctx.w32(obj + 8, pal)
    ctx.w16(obj + 0xC, rng.getrandbits(16))
    ctx.w16(obj + 0xE, rng.getrandbits(16))
    ctx.args[0] = obj
    ctx.args[1] = rng.choice([1, 2, 0x10, 0x7E, 0x7F, rng.randrange(1, 0x80), 0, 0x80, 0xFFFF, -1 & 0xFFFFFFFF])


def _gradient(ctx):
    """BuildGradientPalette(g): n key colours (n != 0, steps = 0x100 / n != 0), destination palette or none."""
    rng = ctx.rng
    n = rng.choice([1, 2, 4, 8, 16, 32, 64, 128, 256, 3, 5, 6, 7, 100])
    g = ctx.scratch(0x18)
    keys = ctx.hscratch(0x400)
    ctx.wbytes(keys, bytes(rng.choice([0, 0xFF, 0x80, rng.getrandbits(8)]) for _ in range(4 * 256)))
    dst = ctx.hscratch(0x600) if rng.random() < 0.7 else 0
    ctx.w32(g, n)
    ctx.w32(g + 4, keys)
    ctx.w32(g + 8, dst)
    ctx.w16(g + 0xC, rng.getrandbits(16))
    ctx.w16(g + 0xE, rng.getrandbits(16))
    ctx.w16(g + 0x10, rng.choice([0, 0, 1, 0xFFFF]))
    ctx.w16(ctx.sym['PlasmaEnabled'], rng.choice([0, 1]) if dst else 0)
    ctx.w16(ctx.sym['PlasmaColourOffset'], rng.choice([0, 1]))
    ctx.w16(ctx.sym['PlasmaRoughness'], rng.getrandbits(16))
    ctx.wbytes(ctx.sym['AnimatedPalette'], bytes(rng.getrandbits(8) for _ in range(0x400)))
    ctx.args[0] = g
    ctx.rets['@insn_limit'] = 1000000


def _movie_screen(ctx):
    rng = ctx.rng
    ctx.args[0] = ctx.scratch(0x40)
    ctx.args[1] = rng.choice([0, 60, 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.rets['GetDrawBufferIndex'] = lambda m: m.rng.choice([0, 1, 0xFFFF0001 & 0xFFFFFFFF])
    ctx.rets['AllocVramRegionMode3'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000, 0x10001])
    for k in range(2):
        b = ctx.sym['DisplayBuffers'] + 0xB8 * k
        for off in (0x70, 0x72):
            ctx.w16(b + off, rng.getrandbits(16))


def _model_draw(ctx):
    """DrawModelFaces(model): 1..4 faces (the last one has bit 7 of flagA), triangles and quads, vertex tables, colours."""
    rng = ctx.rng
    area = ctx.hscratch(0x3000)
    ot = area + 0x1000
    for k in range(0x420):
        ctx.w32(ot - 0x800 + 4 * k, rng.choice([0, 0x00FFFFFF, 0x80123456, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x300))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 5]))
    nv = 8
    xy = ctx.hscratch(4 * nv)
    zt = ctx.hscratch(2 * nv)
    for k in range(nv):
        ctx.w16(xy + 4 * k, rng.getrandbits(16))
        ctx.w16(xy + 4 * k + 2, rng.getrandbits(16))
        ctx.w16(zt + 2 * k, rng.getrandbits(16))
    tex = ctx.hscratch(0x1000)
    ctx.wbytes(tex, bytes(rng.getrandbits(8) for _ in range(0x1000)))
    nf = rng.randrange(1, 5)
    faces = ctx.hscratch(12 * nf + 12)
    for f in range(nf):
        o = faces + 12 * f
        for k in range(4):
            ctx.w16(o + 2 * k, rng.randrange(0, nv))
        ctx.w16(o + 8, rng.choice([0, 1, 5, 0x2003, 0x1003, rng.randrange(0, 0x100)]))
        ctx.w8(o + 0xA, 0x80 if f == nf - 1 else rng.choice([0, 0x7F]))
        ctx.w8(o + 0xB, rng.choice([0, 1, 0, 1, 0xFE, 0xFF]))
    col = ctx.hscratch(8)
    ctx.wbytes(col, bytes(rng.choice([0, 0x20, 0x80, 0xFF, rng.getrandbits(8)]) for _ in range(4)))
    if rng.random() < 0.5:
        ctx.w8(col, 0)
    m = ctx.hscratch(0x60)
    for off in range(0, 0x60, 4):
        ctx.w32(m + off, 0)
    ctx.w32(m, tex)
    ctx.w32(m + 0x1C, col)
    ctx.w32(m + 0x28, xy)
    ctx.w32(m + 0x2C, zt)
    ctx.w32(m + 0x30, faces)
    ctx.w32(m + 0x48, rng.choice([0, 1, 2, 3]))
    for n in ('LightBaseR', 'LightBaseG', 'LightBaseB', 'LightSquareR', 'LightSquareG', 'LightSquareB', 'LightQuarticR', 'LightQuarticG', 'LightQuarticB',
              'LightBoostR', 'LightBoostG', 'LightBoostB'):
        ctx.w32(ctx.sym[n], rng.choice([0, 0x10, 0x40, 0x80, 0x100, 0x1000, rng.randrange(0, 0x2000)]))
    if rng.random() < 0.4:                           # constant colours: hit the clamp limits (0x100 / 0x50) exactly
        for n in ('LightSquareR', 'LightSquareG', 'LightSquareB', 'LightQuarticR', 'LightQuarticG', 'LightQuarticB'):
            ctx.w32(ctx.sym[n], 0)
        base = [rng.choice([0x80, 0xB0, 0xFF, 0x50]) for _ in range(3)]
        for n, v in zip(('LightBaseR', 'LightBaseG', 'LightBaseB'), base):
            ctx.w32(ctx.sym[n], v)
        ctx.w32(ctx.sym['LightBoostR'], rng.choice([0x100 - base[0], base[0] - 0x50, 0x101 - base[0], base[0] - 0x4F, 5]))
        ctx.w32(ctx.sym['LightBoostG'], rng.choice([0x100 - base[1], base[1] - 0x50, 0x101 - base[1], base[1] - 0x4F, 5]))
        ctx.w32(ctx.sym['LightBoostB'], rng.choice([0x100 - base[1], base[1] - 0x50, 0x101 - base[1], base[1] - 0x4F, 5]))
        ctx.w8(col, 0)
    for n in ('LightPointX', 'LightPointY', 'LightPointZ'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))
    ctx.args[0] = m
    ctx.rets['@insn_limit'] = 1000000


def _draw_object(ctx):
    """DrawModelObject(obj, bright, dark, colour)."""
    rng = ctx.rng
    obj = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(obj + off, rng.getrandbits(32))
    ctx.w32(obj + 8, rng.choice([0, 0x100, 0x101, 0xFF, 0x1000, -1 & 0xFFFFFFFF, rng.randrange(-0x200, 0x2000) & 0xFFFFFFFF]))
    hdr = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(hdr + off, rng.getrandbits(32))
    ctx.w32(obj + 0x34, hdr)
    ctx.args[:4] = [obj, rng.choice([0, 1, 0x10000 & 0xFFFF, 0xFFFF]), rng.choice([0, 0, 1, 0xFFFF]), rng.getrandbits(32)]


def _backdrop(ctx):
    """DrawFrontEndBackdrop(): flags BackdropActive / ECE / ED0 / ED2; the quads BackdropPrimA / BackdropPrimB are linked into OT slots 0x3FE / 0x3FF."""
    rng = ctx.rng
    area = ctx.hscratch(0x2000)
    ot = area + 0x100
    for k in range(0x400):
        ctx.w32(ot + 4 * k, rng.choice([0, 0x00FFFFFF, 0x80123456, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.w16(ctx.sym['BackdropActive'], rng.choice([0, 1, 1, 1]))
    ctx.w16(ctx.sym['BackdropVisible'], rng.choice([0, 1, 1, 1]))
    ctx.w16(ctx.sym['OrbitSpritesShown'], rng.choice([0, 1, 1, 1]))
    ed2 = rng.choice([0, 0, 1])
    ctx.w16(ctx.sym['OrbitSpritesHidden'], ed2)
    if not ed2 and ctx.r32(ctx.sym['BackdropVisible']) & 0xFFFF == 0:
        ctx.w16(ctx.sym['BackdropVisible'], 1)            # the original reads uninitialised stack positions otherwise
    for n in ('OrbitAnglesA', 'OrbitAnglesB'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))
        ctx.w16(ctx.sym[n] + 2, rng.getrandbits(16))
    ctx.w16(ctx.sym['OrbitSpriteDepth'], rng.getrandbits(16))
    tex = ctx.hscratch(0x200)
    ctx.rets['GetTextureOffset'] = lambda m: tex
    for n in ('BackdropPrimA', 'BackdropPrimB'):
        ctx.w32(ctx.sym[n], rng.getrandbits(32))


def _screen_step(ctx):
    """UpdateFrontEnd(): state CurrentScreen (0..15, sometimes 16+), counters and the language count EnabledItemCount."""
    rng = ctx.rng
    ctx.w32(ctx.sym['CurrentScreen'], rng.choice(list(range(16)) + [16, 17, 0xFFFFFFFF]))
    ctx.w32(ctx.sym['EnabledItemCount'], rng.choice([0, 1, 2, 3, 0xFFFFFFFF]))
    ctx.w16(ctx.sym['OptionsMenuBuilt'], rng.choice([0, 1, 7]))
    ctx.w32(ctx.sym['WobblePhaseA'], rng.getrandbits(32))
    ctx.w32(ctx.sym['WobblePhaseB'], rng.getrandbits(32))
    ctx.w16(ctx.sym['OrbitSpriteDepth'], rng.getrandbits(16))
    ctx.w32(ctx.sym['CurrentMenuListTable'], rng.getrandbits(32))
    ctx.w16(ctx.sym['OptionsList'], rng.getrandbits(16))
    for n in ('BackdropActive', 'BackdropVisible', 'CarouselIndex'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))


def _menu_text(ctx):
    """DrawMenuEntryText(): draws the text of cursor entry CurrentMenuEntryText as 3D letters."""
    rng = ctx.rng
    cur = rng.randrange(0, 4)
    ctx.w16(ctx.sym['CurrentMenuEntryText'], cur)
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.choice([cur, cur, (cur + 1) & 3, 0xFFFF]))
    e = ctx.sym['MenuCursors'] + 0x18 * cur
    txt = ctx.scratch(48)
    text = rng.choice([b'HELLO WORLD', b'abc Def', b'  X ', b'A', b'', b'Q' * 20, b'M1 2'])
    ctx.wbytes(txt, text + bytes([0]))
    ctx.w32(e, txt)
    ctx.w8(e + 4, rng.choice([len(text), len(text), len(text), 0, 1, 3, 5, 0x80, 0xFF, rng.randrange(0, 12)]))
    for off in (6, 8, 0xA, 0xE, 0x10, 0x12, 0x16):
        ctx.w16(e + off, rng.getrandbits(16))
    if rng.random() < 0.5:
        ctx.w16(ctx.sym['OptionSliderMax'], rng.choice([1, 2, 3]))
        ctx.w16(ctx.sym['OptionSliderValue'], 1)
    else:
        ctx.w16(ctx.sym['OptionSliderMax'], rng.choice([0, 1, 3, 0x10, 0xFFFF, rng.getrandbits(16)]))
        ctx.w16(ctx.sym['OptionSliderValue'], rng.choice([0, 1, 5, 0x7FFF, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['CurrentScreen'], rng.choice([0xA, 3, 9, 3, 9]))
    ctx.w16(ctx.sym['ScreenState'], rng.choice([5, 6, 5, 6, 4, 7, 0, 0xFFFF]))
    ctx.w32(ctx.sym['MenuTextY'], rng.getrandbits(32))
    ctx.wbytes(ctx.sym['LetterWidths'], bytes(rng.getrandbits(8) for _ in range(0x100)))
    ctx.rets['GetCurrentMessageId'] = lambda m: m.rng.choice([0, 1, 2, 3, 2, 3])
    ctx.rets['GetModelEntry'] = lambda m: m.rng.choice([0, 0x80100000, 0x80100010])
    for n in ('MenuTextColourR', 'MenuTextColourG', 'MenuTextColourB', 'MenuSelTextColourR', 'MenuSelTextColourG', 'MenuSelTextColourB'):
        ctx.w8(ctx.sym[n], rng.getrandbits(8))
    ctx.w16(ctx.sym['FontWindowSwitchEnabled'], rng.getrandbits(16))


def _options_draw(ctx):
    """DrawOptionsScreen(draw, progress): the options page; progress is a s16 (ONE = fully moved in)."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 0xFFFF, 0x10000])
    ctx.args[1] = rng.choice([0, 4096, 2048, 0x7FFF, 0xFFFF8000 & 0xFFFFFFFF, rng.randrange(0, 0x1800)]) & 0xFFFFFFFF
    model = ctx.hscratch(0x40)
    xy = ctx.hscratch(0x100)
    zt = ctx.hscratch(0x80)
    vi = ctx.hscratch(0x80)
    for k in range(0x40):
        ctx.w16(xy + 2 * k, rng.getrandbits(16))
    for k in range(0x20):
        ctx.w16(zt + 2 * k, rng.getrandbits(16))
        ctx.w16(vi + 2 * k, rng.randrange(0, 0x40))
    ctx.w32(model + 0x10, xy)
    ctx.w32(model + 0x14, zt)
    ctx.w32(model + 0x18, vi)
    ctx.rets['GetModelEntry'] = lambda m: model
    texts = []
    for t in (b'ON', b'OFF', b'SOUND', b'X'):
        p = ctx.scratch(16)
        ctx.wbytes(p, t + bytes([0]))
        texts.append(p)
    for k in range(0x300):
        ctx.w32(ctx.sym['TextStrings'] + 4 * k, rng.choice(texts))
    for n in ('OptionsPageTitleText', 'OptionsItemText', 'OptionsHintText'):
        ctx.w32(ctx.sym[n], rng.choice(texts))
    ctx.w16(ctx.sym['DpadDirection'], rng.choice([0, 1, 2, 3, 4]))
    ctx.w8(ctx.sym['SelectedEntry'], rng.choice([0, 1, 2, 3, 4, 5, 0xFF, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['ScrollMinPosition'], rng.getrandbits(16))
    for k in range(5):                               # option numbers that match the direction
        ctx.w16(ctx.sym['PlayerJumpStart'] + 2 * k, rng.randrange(0, 5))
    if rng.random() < 0.5:                           # random option boxes (the real ones all move horizontally)
        for r in range(12):
            rec = ctx.sym['OptionBoxRecords'] + 16 * r
            for off in (0, 2, 4, 6):
                ctx.w16(rec + off, rng.getrandbits(9))
            ctx.w16(rec + 8, rng.randrange(0, 0x20))
            ctx.w32(rec + 0xC, rng.choice([0, 1, 2, 3, 0xFFFFFFFF]))
        for r in range(2):                           # the option rows: put the box number i at index 15 sometimes
            for k in range(16):
                ctx.w16(ctx.sym['ButtonLayoutTable'] + 32 * r + 2 * k, rng.choice([k % 12, rng.randrange(0, 14), 15 if k == 15 else 0]))
    ctx.rets['@insn_limit'] = 600000


def _settings(ctx):
    """SettingsScreen(): settings screen: state ScreenState, selection CurrentMenuEntry, entry count OptionsList, buttons 7E / 8E (select), 7C (back)."""
    rng = ctx.rng
    masks = [1 << k for k in rng.sample(range(16), 3)]
    for n, m in zip(('D_80082B7E', 'D_80082B8E', 'D_80082B7C'), masks):
        ctx.w16(ctx.sym[n], m)
    pad = 0xFFFF
    for m in masks:
        if rng.random() < 0.3:
            pad &= ~m & 0xFFFF
    ctx.w16(ctx.sym['PadButtons'], pad)
    ctx.w16(ctx.sym['ScreenState'], rng.choice([0, 0, 5, 5, 4, 7, 1, 0xFFFF]))
    ctx.w16(ctx.sym['CurrentMenuEntry'], rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['OptionsList'], rng.choice([6, 7, 7, 8, 1, 2]))
    ctx.w16(ctx.sym['OptionSliderMax'], rng.getrandbits(16))
    ctx.w16(ctx.sym['OptionSliderValue'], rng.getrandbits(16))
    ctx.w16(ctx.sym['OptionsChangedBits'], rng.getrandbits(16))
    for n in ('OptionEntry1Text', 'OptionEntry0Text', 'OptionEntry3Text', 'OptionConfirmText', 'PendingText'):
        ctx.w32(ctx.sym[n], rng.getrandbits(32))
    ctx.rets['GetMasterVolumeSetting'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetMusicVolume'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['GetColourScale'] = lambda m: m.rng.getrandbits(8)
    ctx.rets['AdjustValueWithButtons'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])


def _front_init(ctx):
    """InitFrontEnd(): the front end initialisation; the device table comes from LoadEntryToBuffer (a block whose first word is the init callback)."""
    rng = ctx.rng
    ctx.w8(ctx.sym['PendingSelection'], rng.choice([0xFF, 0xFF, 0, 1, 5, 0x80, rng.getrandbits(8)]))
    d = ctx.hscratch(0x40)
    ctx.w32(d, ctx.sym['AllocSaveSlotBuffer'])
    ctx.rets['LoadEntryToBuffer'] = lambda m: d
    tex = ctx.hscratch(0x100)
    ctx.rets['GetTextureOffset'] = lambda m: tex
    ctx.rets['CreateVramSlotTable'] = lambda m: m.rng.choice([0, 1, 1, 1, 0x10000])
    ctx.rets['LoadScreenMessages'] = lambda m: m.rng.choice([0, 0, 0, 1])
    ctx.w8(ctx.sym['SelectedEntry'], rng.getrandbits(8))
    for n in ('PaletteCacheRows',):
        ctx.w8(ctx.sym[n], rng.getrandbits(8))
    for n in ('OrbitSpritesShown', 'OrbitSpritesHidden', 'OptionsChangedBits', 'FrontEndMessageGen', 'FrontendModelGeneration'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))


SETUPS = {
    'InitFrontEnd': _front_init,
    'SettingsScreen': _settings,
    'DrawOptionsScreen': _options_draw,
    'DrawMenuEntryText': _menu_text,
    'UpdateFrontEnd': _screen_step,
    'DrawFrontEndBackdrop': _backdrop,
    'DrawModelObject': _draw_object,
    'DrawModelFaces': _model_draw,
    'PlayMovieAtTop': _movie_screen,
    'BuildGradientPalette': _gradient,
    'GeneratePlasmaTexture': _plasma_gen,
    'StepPaletteAnimation': _pal_step,
    'RotatePalette': _pal_rotate,
    'DrawLogoSprite': _logo_draw,
    'SpinningLogoState': _logo_spin,
    'RunLogoScene': _logo_scene,
    'SubdividePlasma': _plasma,
    'DrawCredits': _credits,
    'DrawSprite3D': _sprite3d,
    'FlyOutMenuEntry': _fly_out,
    'UpdateMenuListScreens': _list_update,
    'UpdateScrollAnimation': _scroll_anim,
    'DrawLeaderLine': _leader,
    'DrawMenuShade': _shade,
    'OptionsScreen': _options,
    'LoadFromCardScreen': _card_select,
    'SaveToCardScreen': _card_select,
    'MainMenuScreen': _main_menu,
    'EnterMemoryCardScreen': _card_screen,
    'GetPlasmaNoise': _noise,
    'DrawSelectionMarker': _marker,
    'AdjustValueWithButtons': _stepper,
    'WrapDeviceText': _wrap_text,
    'MoveMenuSelection': _select_range,
    'EndFrontEndFrame': _frame_end,
    'CarouselInput': _carousel_input,
    'LeaveScreenOnBack': _back_buttons,
    'DrawScrollBarMarker': _scroll_marker,
    'SlideMenuEntryIn': _entry_step,
    'AttachPendingText': _attach_text,
    'UpdateDebugCursor': _debug_cursor,
    'DrawDebugCursor': _debug_draw,
    'BuildScreenMenu': _build_menu,
    'DrawFlatSprite': _sprite,
    'UpdateScreenDispatcher': _dispatch,
    'ShutdownFrontEnd': _teardown,
    'LoadFrontEndAsset': _load_subs,
    'RunFrontEnd': lambda ctx: ctx.w32(ctx.sym['CurrentScreen'], 0),
    'DecodeDpadDirection': _pad46,
    'AdvanceEntryRotation': _cursor,
    'StepEntryRotation': _cursor,
    'DrawTitleTextTwice': lambda ctx: ctx.w32(ctx.sym['PauseText'], ctx.scratch(16)),
    'PollCardPorts': _poll,
    'SetupFrontEndBackdrop': _rect_entries,
    'LoadFrontEndImages': _rect_entries,
    'GetCarouselSnapDistance': _steps,
    'CarouselStateMachine': _spinner,
    'CardStatusScreen': _menu,
    'FindPaletteInCache': _find_clut,
    'GetPaletteCacheRow': _add_clut,
    'ReuploadTexturePalettes': _fix_palettes,
    'DrawMenuItem3D': _model,
    'PlaceCarouselItem': _spin,
    'GetMenuItemText': _index7,
    'GetMenuItemIcon': _index7,
    'StepCarousel': _anim,
    'EnterCardScreenOnButton': _pad,
    'MovieAbortCallback': _pad,
    'PrintCardSlotStatus': _fmts,
    'PlayStandardMovie': _movie,
    'ClearPlasmaMap': _clear_map,
    'ReadPlasmaByte': _u16_args(2),
    'WritePlasmaByte': _u16_args(3, 'u8'),
    'AverageColourBytes': _u8_args,
    'NextPlasmaRandom': _rand_state,
    'SetupPlasmaEffect': _setters,
    'SetPlasmaColourOffset': _setters,
    'ReleaseFrontEndHeap': _saved,
    'ToUpperCase': _char,
}
