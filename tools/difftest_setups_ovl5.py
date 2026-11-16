"""difftest setups for src/reimpl/ovl5/ovl5_batcomp2.c (OVERLAY5, the Batcomputer screens), run with `difftest.py -m ovl5`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py. The screen state is a 0x15E0 byte block (BcState) at D_800159A0,
the data records are 0x1C byte BcEntry structs at D_800158A4.
"""

STACK_ARGS = {'func_8002B258': {0: 0, 1: 8, 2: 3}}

BC = 'D_800159A0'


def _state(ctx, size=0x15E0):
    """A random BcState block; the fields the screens read get typical and boundary values."""
    rng = ctx.rng
    st = ctx.hscratch(size)
    for off in range(0, size, 4):
        ctx.w32(st + off, rng.choice([0, 0, 1, rng.getrandbits(8), rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.w16(st + 0x0A, rng.choice([0, 0, 1, 0xFFFF, 0xC8, 5, rng.getrandbits(16)]))
    ctx.w16(st + 0x0C, rng.choice([0, 0x36, 0x10, rng.randrange(0, 0x100)]))
    ctx.w16(st + 0x0E, rng.choice([0, 0x12, 0x20, rng.randrange(0, 0xE0)]))
    ctx.w16(st + 0x18, rng.choice([0, 1, -1, -0x63, -0x64, -0x62, -5, 7, rng.randrange(-0x80, 0x10)]))
    ctx.w8(st + 0x1A, rng.choice([0, 8, 1, 0xFF, rng.getrandbits(8)]))
    ctx.w8(st + 0x1B, rng.getrandbits(8))
    ctx.w32(ctx.sym['D_800159A0'], st)
    ctx.w8(ctx.sym['D_800D28B1'], rng.choice([0, 1, 2, 3, 0xFF, 0x80, rng.getrandbits(8)]))
    return st


def _bc(ctx):
    _state(ctx)


def pad_fn(ctx):
    rng = ctx.rng
    _state(ctx)
    ctx.args[0] = rng.choice([0, 1, 2, 2, 3, 3, 4, 7, 8, 9])
    ctx.args[1] = rng.choice([0, 1, 5, 0x10, rng.getrandbits(16)])


def init_entries(ctx):
    """func_80010214(v): the entry table of 200 records."""
    rng = ctx.rng
    tbl = ctx.hscratch(200 * 0x1C + 8)
    for off in range(0, 200 * 0x1C, 4):
        ctx.w32(tbl + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['D_800158A4'], tbl)
    ctx.args[0] = rng.choice([0, 1, 0x80015000, rng.getrandbits(32)])


def _draw_env(ctx):
    """Ordering table pointer, texture record, colour table and the string table of the icon strip."""
    rng = ctx.rng
    _state(ctx)
    ctx.w32(ctx.sym['D_800D1BA4'], rng.choice([0] * 7 + [0x80100000]))
    ctx.w32(ctx.sym['D_8006A08C'], rng.choice([0x80110000] * 4 + [0x80120000] * 3 + [0]))
    tex = ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(tex + off, rng.getrandbits(32))
    ctx.rets['Texture_GetUnkOffset'] = lambda m: tex
    tbl = ctx.sym['D_800D1BAC']                    # button table: 8 entries of 54 bytes, halfwords = codes
    for off in range(0, 8 * 54, 2):
        ctx.w16(tbl + off, rng.choice([0, 0, 1, 2, 3, 0x45, rng.randrange(0, 12)]))
    return tex


def strip(ctx):
    rng = ctx.rng
    _draw_env(ctx)
    ctx.args[0] = rng.choice([0, 1, 2, 3, rng.randrange(0, 8)])


SETUPS = {
    'func_80010214': init_entries,
    'func_80010264': pad_fn,
    'func_80010348': lambda ctx: None,
    'func_80010364': lambda ctx: None,
    'func_80010380': lambda ctx: None,
    'func_80010398': lambda ctx: None,
    'func_800103B0': strip,
    'func_80010734': _bc,
    'func_8001076C': _bc,
    'func_800107A4': _bc,
    'func_800107E4': _bc,
    'func_8001086C': _bc,
}

from difftest_setups_ovl5_b import SETUPS as _B_SETUPS    # noqa: E402
SETUPS.update(_B_SETUPS)
from difftest_setups_ovl5_c import SETUPS as _C_SETUPS, STACK_ARGS as _C_STACK_ARGS    # noqa: E402
SETUPS.update(_C_SETUPS)
STACK_ARGS.update(_C_STACK_ARGS)
from difftest_setups_ovl5_d import SETUPS as _D_SETUPS, STACK_ARGS as _D_STACK_ARGS    # noqa: E402
SETUPS.update(_D_SETUPS)
STACK_ARGS.update(_D_STACK_ARGS)
