"""difftest setups for src/reimpl/ovl1/*.c (OVERLAY1, the front end), run with `difftest.py -m ovl1`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""

STACK_ARGS = {'func_8004C4C8': {2: 8, 3: 8}}          # two RECTs on the stack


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


SETUPS = {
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
