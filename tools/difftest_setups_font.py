"""difftest setups for src/reimpl/text_8003D458.c (font windows, word copy, list cursors).

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""


def _wins(ctx):
    """Eight window records whose fonts point at random glyph tables."""
    rng = ctx.rng
    base = ctx.sym['D_80080558']
    for i in range(8):
        font = ctx.hscratch(16 * 40)
        for j in range(16 * 40):
            ctx.w8(font + j, rng.getrandbits(8))
        r = base + 12 * i
        ctx.w32(r, font)
        ctx.w16(r + 4, rng.getrandbits(16))
        ctx.w8(r + 6, rng.choice([0x20, 0x20, 0x30, rng.randrange(0x10, 0x60)]))
        ctx.w8(r + 7, rng.getrandbits(8))
        for k in (8, 9, 10):
            ctx.w8(r + k, rng.getrandbits(8))
    ctx.w32(ctx.sym['D_8006A0E0'], rng.randrange(0, 8))


def setup_all(ctx):
    rng = ctx.rng
    for s in ('D_8006A0D0', 'D_8006A0E0'):
        ctx.w32(ctx.sym[s], rng.getrandbits(32))
    ctx.w16(ctx.sym['D_8006A0E4'], rng.getrandbits(16))
    for s in ('D_8006A0D8', 'D_8006A0DA', 'D_8006A0DC', 'D_8006A0DE'):
        ctx.w16(ctx.sym[s], rng.getrandbits(16))


def set_font(ctx):
    rng = ctx.rng
    _wins(ctx)
    font = ctx.hscratch(0x100)
    for j in range(8):
        ctx.w8(font + j, rng.getrandbits(8))
    ctx.args[0] = rng.randrange(0, 8)
    ctx.args[1] = font
    ctx.args[2] = rng.getrandbits(16)
    ctx.args[3] = rng.getrandbits(8)


def set_first(ctx):
    _wins(ctx)
    ctx.args[0] = ctx.rng.randrange(0, 8)
    ctx.args[1] = ctx.rng.getrandbits(8)


def set_color(ctx):
    _wins(ctx)
    ctx.args[0] = ctx.rng.choice([0xFF, 0xFF, ctx.rng.randrange(0, 8)])
    for i in (1, 2, 3):
        ctx.args[i] = ctx.rng.getrandbits(8)


def glyph_size(ctx):
    rng = ctx.rng
    _wins(ctx)
    ctx.args[0] = rng.choice([0xFF, 0xFF, rng.randrange(0, 8)])
    ctx.args[1] = rng.choice([0x20, 0x21, 0x41, 0x7A, 0x1F, 0, 0x7F, 0xFF, rng.randrange(0x10, 0x50)])


def word_copy(ctx):
    rng = ctx.rng
    src = ctx.scratch(0x40)
    dst = ctx.scratch(0x80)
    words = [b'', b'a', b'hello', b'x' * 10, b'ab cd', b'  ab', b'   ', b' ', b'a b c', b'word  next']
    s = rng.choice(words) + rng.choice([b'', b' tail', b'  '])
    ctx.wbytes(src, s + b'\0')
    d = rng.choice([b'', b'pre', b'pre '])
    ctx.wbytes(dst, d + b'\0')
    ctx.wbytes(dst + len(d) + 1, b'\xAA' * 0x20)
    ctx.args[0] = src
    ctx.args[1] = dst


def cursor(ctx):
    rng = ctx.rng
    c = ctx.scratch(0x20)
    ctx.w16(c, rng.choice([0, 0x20, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(c + 0x14, rng.choice([0, 1, 5, 0xFFFF, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    lo = rng.choice([0, 1, 3, 0xFFFF, rng.getrandbits(16)])
    ctx.w16(c + 0x16, lo)
    hi = rng.choice([lo + 5, 9, 0x7FFF, rng.getrandbits(16)])
    ctx.w16(c + 0x18, hi)
    if rng.random() < 0.6:
        # next to the limits, where the cursor wraps or stops
        ctx.w16(c + 0x14, rng.choice([lo, lo + 1, lo - 1, hi, hi + 1, hi - 1]))
    ctx.args[0] = c


def selection(ctx):
    rng = ctx.rng
    l = ctx.scratch(0x20)
    ctx.w16(l, rng.choice([0, 1, 0x20, 0x21, rng.getrandbits(16)]))
    ctx.w16(l + 8, rng.choice([0, 1, 2, 5, 10, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(l + 0xA, rng.choice([0xFF00, 0, 0x100, 0x300, 0xFE00, 0x7F00, rng.getrandbits(16)]))
    ctx.args[0] = l


def _list(ctx):
    """A list with entries of 28 bytes; func_8003E8E8 (stubbed) decides which one is selectable."""
    rng = ctx.rng
    l = ctx.scratch(0x20)
    tab = ctx.hscratch(28 * 8)
    n = rng.choice([0, 1, 2, 3, 5, 8, 8, rng.randrange(0, 12)])
    ctx.w16(l, rng.choice([0, 1, 0x20, 0x21]))
    ctx.w32(l + 4, tab)
    ctx.w16(l + 8, n)
    ctx.w16(l + 0xA, rng.choice([0, 0x100, 0x200, 0x700, 0xFF00, rng.getrandbits(16)]) & 0xFFFF)
    ctx.rets['func_8003E8E8'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x10000, 1])
    return l


def list_walk(ctx):
    l = _list(ctx)
    ctx.args[0] = ctx.rng.getrandbits(8)
    ctx.args[1] = l


def list_walk1(ctx):
    ctx.args[0] = _list(ctx)


def scale_colour(ctx):
    rng = ctx.rng
    c = ctx.scratch(8)
    comp = lambda: rng.choice([0, 1, 2, 15, 16, 30, 31, rng.randrange(0, 32)])
    ctx.w16(c, comp() | (comp() << 5) | (comp() << 10) | (rng.getrandbits(1) << 15))
    ctx.w8(ctx.sym['D_80069EC0'], rng.choice([0, 1, 0x40, 0x7F, 0x80, 0xA0, 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = c


def letter_code(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.choice([ord(ch) for ch in 'DLORSTUEFXC'] + [0x43, 0x44, 0x55, 0x56, 0, 0xC4, 0x144, rng.getrandbits(8), rng.getrandbits(32)])


SETUPS = {
    'func_8003E994': list_walk,
    'func_8003EA20': list_walk,
    'func_8003EAAC': list_walk1,
    'func_8003D638': setup_all,
    'func_8003D6AC': set_font,
    'func_8003D6EC': set_first,
    'func_8003D748': set_color,
    'func_8003D79C': glyph_size,
    'func_8003D814': glyph_size,
    'func_8003E424': word_copy,
    'func_8003E838': cursor,
    'func_8003E890': cursor,
    'func_8003E918': selection,
    'func_8003D514': scale_colour,
    'func_8003D88C': letter_code,
}

STACK_ARGS = {}
