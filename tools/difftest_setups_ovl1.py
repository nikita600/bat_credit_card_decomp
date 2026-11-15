"""difftest setups for src/reimpl/ovl1/*.c (OVERLAY1, the front end), run with `difftest.py -m ovl1`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""

STACK_ARGS = {'func_8004C4C8': {2: 8, 3: 8}, 'LoadAverageCol': {0: 3, 1: 3, 4: 0}, 'LoadAverage12': {0: 12, 1: 12, 4: 0},
              'func_8003B5C0': {3: [(0, 18), (20, 12)], 4: 3}}          # two RECTs on the stack

DEEP_ARGS = {'func_80095BFC': {0: 0x24}, 'func_800960D4': {0: 0x10}}        # the blit request block D_80096DE8 (compared at every call)


def _char(ctx):
    """A char argument: the caller passes it extended (0..255 or a negative char)."""
    ctx.args[0] = ctx.rng.choice([0, 0x20, 0x40, 0x41, 0x5A, 0x60, 0x61, 0x62, 0x7A, 0x7B, 0xFF, ctx.rng.randrange(0, 256)])


def _saved(ctx):
    """func_8008E038 passes the value saved in D_80096950 to func_8004F86C."""
    ctx.w32(ctx.sym['D_80096950'], ctx.rng.choice([0, 1, 0x100, ctx.rng.getrandbits(32)]))


def _fill_map(ctx):
    """Random contents for the 256 x 257 byte map D_80097ED8."""
    ctx.wbytes(ctx.sym['D_80097ED8'], bytes(ctx.rng.getrandbits(8) for _ in range(256 * 257)))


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
    ctx.w16(ctx.sym['D_80096946'], rng.choice([0, 1, 0x100, rng.getrandbits(16)]))


def _rand_state(ctx):
    ctx.w32(ctx.sym['D_8009693C'], ctx.rng.choice([0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x40000000, ctx.rng.getrandbits(32)]))


def _setters(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 0, 1, rng.getrandbits(16)])
    if len(ctx.args) > 1:
        ctx.args[1] = rng.choice([0, rng.getrandbits(16)])
    for n in ('D_80096946', 'D_80096948', 'D_8009694A'):
        ctx.w16(ctx.sym[n], rng.getrandbits(16))


def _index7(ctx):
    """An index into a table of 7 entries (the local copy on the stack has no more)."""
    ctx.args[0] = ctx.rng.randrange(0, 7)


def _pad(ctx):
    """Pad word D_80082B48[0] and the mask D_80082B8E: the AND is zero about half of the time."""
    rng = ctx.rng
    mask = rng.choice([0, 0x8, 0x100, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['D_80082B8E'], mask)
    ctx.w16(ctx.sym['D_80082B48'], rng.choice([0, 0xFFFF, ~mask & 0xFFFF, mask, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80096ED0'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80069D86'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_8006A070'], rng.getrandbits(32))


def _anim(ctx):
    """func_80094440(a): a is a s16 passed extended; D_80096460 is the direction (0..3), D_80096458 the entry count."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 5, 7, 8, rng.randrange(0, 12)])
    ctx.w32(ctx.sym['D_80096458'], n)
    ctx.w32(ctx.sym['D_80096460'], rng.choice([0, 1, 2, 3, 4, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_800966F0'], rng.getrandbits(16))
    ctx.args[0] = rng.choice([0, 0xF0, 0x100, 0xFF, -0x10, -0x11, 0x10, n * 256, n * 256 - 0x10, n * 256 + 0x10, -n * 256, 0x70, 0x80, 0x170, n * 256 + 0x70, n * 256 + 0x80, 0xFF70,
                              rng.randrange(-0x900, 0x900)]) & 0xFFFFFFFF


def _fmts(ctx):
    """func_80094794(x, kind, a2, a3): the format pointers D_80071F78 ... point to printf formats."""
    rng = ctx.rng
    for name, text in (('D_80071F78', b'N%d:%d\0'), ('D_80071F7C', b'ONE %d,%d\0'), ('D_80071F80', b'ZERO %d/%d\0'),
                       ('D_80071F84', b'%d%d\0'), ('D_80071F8C', b'X%dY%d\0')):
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
    """The palette cache: D_80096464 rows of 257 halfwords, the first one is the CLUT id."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 3, 4]) if rows is None else rows
    ctx.w8(ctx.sym['D_80096464'], n)
    ids = [rng.choice([0, 1, 0x7FC0, rng.getrandbits(16)]) for _ in range(4)]
    for r in range(4):
        ctx.wbytes(ctx.sym['D_800974C8'] + r * 514, bytes(rng.getrandbits(8) for _ in range(514)))
        ctx.w16(ctx.sym['D_800974C8'] + r * 514, ids[r])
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
    ctx.wbytes(ctx.sym['D_800972B0'], bytes(ctx.rng.getrandbits(8) for _ in range(512)))


def _fix_palettes(ctx):
    rng = ctx.rng
    ids = _palette_cache(ctx)
    ctx.wbytes(ctx.sym['D_800972B0'], bytes(rng.getrandbits(8) for _ in range(512)))
    sl = ctx.sym['D_8007D498'] + rng.randrange(0, 10) * 0x4E0
    for i in range(14):
        e = sl + 0x104 + 36 * i
        for off in range(0, 36, 4):
            ctx.w32(e + off, rng.getrandbits(32))
        ctx.w32(e + 0x20, rng.choice([6, 6, 0, 1, 5, 7]))
    ctx.args[0] = (sl - ctx.sym['D_8007D498']) // 0x4E0
    ctx.rets['GetClut'] = lambda m: m.rng.choice(ids + [m.rng.getrandbits(16)])


def _model(ctx):
    """func_80093CC8(a0, a1, a2, a3, 0, ang, flag): a0, a2, a3 are s16 passed extended."""
    rng = ctx.rng
    sh = lambda: rng.choice([0, 1, -1, 0x400, -0x400, 0x1000, 0xFFF, 0x800, rng.randrange(-0x1100, 0x1100)]) & 0xFFFFFFFF
    ctx.args[0] = sh()
    ctx.args[1] = rng.randrange(0, 7)
    ctx.args[2] = sh()
    ctx.args[3] = sh()
    ctx.args[4] = 0
    ctx.args[5] = rng.choice([0, 6, 0xFFF, rng.getrandbits(12)])
    ctx.args[6] = rng.choice([0, 0, 1, 2])
    ctx.w32(ctx.sym['D_80096460'], rng.choice([3, 3, 0, 1, 2]))
    for i in range(7):
        ctx.w32(ctx.sym['D_80096968'] + 4 * i, rng.choice([i, rng.randrange(0, 7), 1]))
    ctx.w16(ctx.sym['D_8009645C'], rng.getrandbits(16))


def _spin(ctx):
    """func_80093F18(unused, a1, a2, a3): a2/a3 are s16 passed extended; D_80096458 is the (non-zero) entry count."""
    rng = ctx.rng
    ctx.w32(ctx.sym['D_80096458'], rng.choice([1, 2, 3, 5, 7, 8, 13, rng.randrange(1, 40)]))
    ctx.w16(ctx.sym['D_800966F2'], rng.getrandbits(16))
    ctx.args[1] = rng.randrange(0, 7)
    ctx.args[2] = rng.choice([0, 1, 0xFF, 0x100, -1, -0x100, -0x101, 0x7FFF, -0x8000, rng.randrange(-0x2000, 0x2000)]) & 0xFFFFFFFF
    ctx.args[3] = rng.choice([0, 1, -1, 0x7FFF, -0x8000, rng.randrange(-300, 300)]) & 0xFFFFFFFF


def _steps(ctx):
    """func_80094080(a0, a1): D_80096458 = number of entries (step = 0x1000 / n); a0 is a s16 passed extended."""
    rng = ctx.rng
    n = rng.choice([1, 2, 3, 5, 7, 8, 13, 0x1000, rng.randrange(1, 64)])
    ctx.w32(ctx.sym['D_80096458'], n)
    step = 0x1000 // n
    ctx.w16(ctx.sym['D_8009645C'], rng.getrandbits(16))
    base = rng.choice([0, step, 2 * step, 3 * step, rng.randrange(-0x2000, 0x2000)])
    ctx.args[0] = (base + rng.choice([0, 0, 1, step // 2, -step // 2, step - 1])) & 0xFFFFFFFF
    if rng.random() < 0.15:                          # lands exactly on the last item (n * step)
        ctx.args[0] = 1
        ctx.args[1] = (n * step - 1) & 0xFFFFFFFF
        return
    ctx.args[1] = rng.choice([0, step, -step, 5, step // 2, rng.randrange(-0x1800, 0x1800), rng.getrandbits(16)]) & 0xFFFFFFFF
    if rng.random() < 0.3:
        ctx.rets['func_8002E3EC'] = lambda m: m.rng.choice([0, 1, -1, 0x100, -0x100, m.rng.randrange(-0x800, 0x800)]) & 0xFFFFFFFF


def _spinner(ctx):
    """func_800944DC(): the state machine of the picker, D_80096968 holds item numbers (0..6)."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 3, 5, 7])
    ctx.w32(ctx.sym['D_80096458'], n)
    ctx.w32(ctx.sym['D_80096460'], rng.choice([0, 1, 2, 3, 4, 5, 6, 4, 5, 0]))
    items = [rng.randrange(0, 7) for _ in range(7)]
    for i in range(7):
        ctx.w32(ctx.sym['D_80096968'] + 4 * i, items[i])
    ctx.w16(ctx.sym['D_800966F4'], rng.choice([0, 0x100, 0x7FFF, -0x100, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_800966F6'], rng.choice([-0x32, 0, 0x90, 0x94, 0x95, 0x120, 0x12B, 0x12C, 0xA0, rng.randrange(-100, 400)]))
    ctx.w16(ctx.sym['D_800966F2'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_8009645C'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_80096574'], rng.getrandbits(32))
    ctx.rets['func_8002CD74'] = lambda m: m.rng.choice(items + [m.rng.getrandbits(16)])


def _dev(ctx):
    """A device table D_800965E4 whose status / read callbacks are stubs."""
    rng = ctx.rng
    d = ctx.hscratch(0x40)
    ctx.w32(d + 0x1C, ctx.cb('DevStatusFn'))
    ctx.w32(d + 0x34, ctx.cb('DevReadFn'))
    ctx.w32(ctx.sym['D_800965E4'], d)
    ctx.rets['DevStatusFn'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001, m.rng.getrandbits(16)])
    ctx.rets['DevReadFn'] = lambda m: m.rng.choice([0, 0, 0, 0, 1, 1, 1, 2, 0x8000, 0x10000, m.rng.getrandbits(16)])


def _menu(ctx):
    """func_80094854(): the memory card status screen."""
    rng = ctx.rng
    _dev(ctx)
    ctx.w16(ctx.sym['D_80069D86'], rng.choice([0, 0, 0, 0, 0, 1]))
    ctx.w16(ctx.sym['D_80096700'], rng.choice([0, 0, 1]))
    ctx.w16(ctx.sym['D_800963E0'], rng.getrandbits(2))
    ctx.w32(ctx.sym['D_800963E4'], rng.choice([3, 3, 0xB, 0x13, 0, 8, 0x1F, 4, 7, 0xF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_8009695C'], rng.choice([0, 1, 2, 10, 0xFFFF]))
    ctx.w16(ctx.sym['D_8009695E'], rng.choice([0, 1, 2, 10, 0xFFFF]))
    ctx.w32(ctx.sym['D_800966F8'], rng.choice([0, 1, 2, 0x8000, 0x8001, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['D_800966FC'], rng.choice([0, 1, 2, 0x8000, 0x8001, rng.getrandbits(16)]))
    for n in ('D_80071DE4', 'D_80071DE8', 'D_80071DEC', 'D_80071F64', 'D_80071F68', 'D_80071F6C', 'D_80071F70',
              'D_80071F74', 'D_80071F88', 'D_80071F78', 'D_80071F7C', 'D_80071F80', 'D_80071F84', 'D_80071F8C'):
        p = ctx.scratch(32)
        ctx.wbytes(p, b'T%d' + bytes([ord('a') + len(n) % 7]) + b'%d' + bytes([0]))
        ctx.w32(ctx.sym[n], p)


def _poll(ctx):
    """func_8008E0F8(second): D_800963E4 is the frame counter that selects what is polled."""
    rng = ctx.rng
    _dev(ctx)
    ctx.args[0] = rng.choice([0, 1])
    ctx.w32(ctx.sym['D_800963E4'], rng.choice([0, 3, 8, 0xB, 0x13, 0x1F, 0xF, 4, 7, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_800963E0'], rng.getrandbits(16))


def _rect_entries(ctx):
    """D_80096E18 ... are entries of 0x30 bytes: random words (positions, clut, tpage)."""
    rng = ctx.rng
    for n in ('D_80096E18', 'D_80096E48', 'D_80096E78', 'D_80096EA8'):
        ctx.wbytes(ctx.sym[n], bytes(rng.getrandbits(8) for _ in range(0x30)))
    for n in ('D_80096988', 'D_800969B8'):
        pass


def _pad46(ctx):
    """func_800907CC(): D_80082B46 is a pad word (active low); the d-pad bits are mostly single buttons."""
    rng = ctx.rng
    ctx.w16(ctx.sym['D_80082B46'], ~rng.choice([0x100, 0x200, 0x400, 0x800, 0x300, 0x500, 0xF00, 0, 0x1000, rng.getrandbits(16)]) & 0xFFFF)


def _cursor(ctx):
    """func_80092710 / func_80092748(i): i selects a 0x18 byte entry of D_80096EF0; its angle is at +0xE."""
    rng = ctx.rng
    i = rng.randrange(0, 4)
    ctx.args[0] = i
    ctx.w16(ctx.sym['D_80096EF0'] + 0x18 * i + 0xE, rng.choice([0, 0x700, 0x701, 0x8FF, 0x900, 0xAFF, 0xB00, 0xB01, 0xCFF, 0xD00,
                                                                0xFFFF, 0x1B01, 0xA00, 0xA01, 0xBFF, 0xC00, rng.getrandbits(16)]))


def _teardown(ctx):
    rng = ctx.rng
    if rng.random() < 0.8:
        d = ctx.hscratch(0x40)
        ctx.w32(d + 4, ctx.cb('DevCloseFn'))
        ctx.w32(ctx.sym['D_800965E4'], d)
    else:
        ctx.w32(ctx.sym['D_800965E4'], 0)
    ctx.w16(ctx.sym['D_800974C2'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80096EE8'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_800974B0'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_80062348'], rng.getrandbits(32))


def _load_subs(ctx):
    """func_8008EA78(entry, subA, subB): the asset size / setup results come from stubs."""
    rng = ctx.rng
    ctx.args[0] = ctx.scratch(0x20)
    ctx.args[1] = ctx.scratch(0x20)
    ctx.args[2] = ctx.scratch(0x20)
    blocks = [ctx.hscratch(0x40) for _ in range(3)]
    ctx.rets['Mcd_GetSubFileSize'] = lambda m: m.rng.choice([0, 0x40, 0x1000, 0x20000])
    ctx.rets['Memory_Alloc'] = lambda m: m.rng.choice(blocks)
    ctx.rets['Asset_Setup_2'] = lambda m: 0 if m.rng.random() < 0.85 else m.rng.choice([1, 2, 0xFFFFFFFF])


def _main_loop(ctx):
    rng = ctx.rng
    ctx.rets['VSync'] = lambda m: 0


def _dispatch(ctx):
    """func_8008EC80(): the front end state dispatcher (D_80096574 = screen, 0..15)."""
    rng = ctx.rng
    ctx.w32(ctx.sym['D_80096574'], rng.choice(list(range(16)) + [16, 17, 0xFFFFFFFF]))
    ctx.w16(ctx.sym['D_80096578'], rng.choice([0, 0x383, 0x384, 0x385, 0x7FFF, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80082B46'], rng.choice([0xFFFF, 0xFFFF, 0xFFFF, 0xFEFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80069D80'], rng.choice([2, 3, 6, 7, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80096456'], rng.choice([0, 1, 2, 2, 3, 0xFFFF]))
    ctx.w8(ctx.sym['D_8006A078'], rng.getrandbits(8))
    ctx.w32(ctx.sym['D_800963E4'], rng.getrandbits(32))


SETUPS = {
    'func_8008EC80': _dispatch,
    'func_8008E988': _teardown,
    'func_8008EA78': _load_subs,
    'func_8008EBF0': lambda ctx: ctx.w32(ctx.sym['D_80096574'], 0),
    'func_800907CC': _pad46,
    'func_80092710': _cursor,
    'func_80092748': _cursor,
    'func_8008E098': lambda ctx: ctx.w32(ctx.sym['D_80071E2C'], ctx.scratch(16)),
    'func_8008E0F8': _poll,
    'func_8008E220': _rect_entries,
    'func_8008E560': _rect_entries,
    'func_80094080': _steps,
    'func_800944DC': _spinner,
    'func_80094854': _menu,
    'func_80093878': _find_clut,
    'func_800938E0': _add_clut,
    'func_80093A04': _fix_palettes,
    'func_80093CC8': _model,
    'func_80093F18': _spin,
    'func_80093BEC': _index7,
    'func_80093C64': _index7,
    'func_80094440': _anim,
    'func_80094734': _pad,
    'func_80094C54': _pad,
    'func_80094794': _fmts,
    'func_80094CA8': _movie,
    'func_80096350': _clear_map,
    'func_80095658': _u16_args(2),
    'func_80095684': _u16_args(3, 'u8'),
    'func_800956AC': _u8_args,
    'func_800956E0': _rand_state,
    'func_800960A0': _setters,
    'func_800960C4': _setters,
    'func_8008E038': _saved,
    'func_8008E070': _char,
}
