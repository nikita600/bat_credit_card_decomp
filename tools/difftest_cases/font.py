"""difftest setups for src/reimpl/text_8003D458.c (font windows, word copy, list cursors).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _wins(ctx):
    """Eight window records whose fonts point at random glyph tables."""
    rng = ctx.rng
    base = ctx.sym['FontWindows']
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
    ctx.w32(ctx.sym['CurrentFontWindow'], rng.randrange(0, 8))


def setup_all(ctx):
    rng = ctx.rng
    for s in ('GlyphDrawCallback', 'CurrentFontWindow'):
        ctx.w32(ctx.sym[s], rng.getrandbits(32))
    ctx.w16(ctx.sym['TabStopWidth'], rng.getrandbits(16))
    for s in ('TextAreaX', 'TextAreaY', 'TextAreaWidth', 'TextAreaHeight'):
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
    """A list with entries of 28 bytes; IsListEntrySelectable (stubbed) decides which one is selectable."""
    rng = ctx.rng
    l = ctx.scratch(0x20)
    tab = ctx.hscratch(28 * 8)
    n = rng.choice([0, 1, 2, 3, 5, 8, 8, rng.randrange(0, 12)])
    ctx.w16(l, rng.choice([0, 1, 0x20, 0x21]))
    ctx.w32(l + 4, tab)
    ctx.w16(l + 8, n)
    ctx.w16(l + 0xA, rng.choice([0, 0x100, 0x200, 0x700, 0xFF00, rng.getrandbits(16)]) & 0xFFFF)
    ctx.rets['IsListEntrySelectable'] = lambda m: m.rng.choice([0, 0, 0, 1, 0x10000, 1])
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
    ctx.w8(ctx.sym['ColourScale'], rng.choice([0, 1, 0x40, 0x7F, 0x80, 0xA0, 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = c


def letter_code(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.choice([ord(ch) for ch in 'DLORSTUEFXC'] + [0x43, 0x44, 0x55, 0x56, 0, 0xC4, 0x144, rng.getrandbits(8), rng.getrandbits(32)])


def text_draw(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.choice([0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345, rng.getrandbits(32)])
    ctx.args[2] = rng.choice([0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345, rng.getrandbits(32)])
    ctx.args[3] = ctx.scratch(8)
    ctx.rets['DrawTextInFont'] = lambda m: m.rng.getrandbits(32)


def text_size(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['GlyphDrawCallback'], rng.choice([0, 1, 5, rng.getrandbits(32)]))
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = ctx.scratch(8)
    ctx.args[2] = ctx.scratch(8)
    d0 = ctx.sym['GlyphDrawCallback']
    # the result shows the value of GlyphDrawCallback while the drawer runs (it has to be 0)
    ctx.rets['DrawTextInFont'] = lambda m: int.from_bytes(bytes(m.uc.mem_read(d0 & 0x1fffffff, 4)), 'little') | 0x100


def number_text(ctx):
    rng = ctx.rng
    ctx.args[0] = ctx.scratch(0x30)
    ctx.args[1] = rng.choice([0, 1, 9, 10, 99, 100, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x12345678,
                              0xFFFF8000, 0xFFFFFFFE, 0xA, 0xF, 0x1000, 0x9999999, 0x98967F, 0x989680,
                              rng.getrandbits(16), rng.getrandbits(32), rng.getrandbits(32)])
    ctx.args[2] = rng.choice([0, 1, 2, 3, 4, 5, 6, 7, rng.getrandbits(3), rng.getrandbits(32)])


def word_wrap(ctx):
    rng = ctx.rng
    words = [b'a', b'hello', b'x' * 9, b'ab', b'cd', b'word', b'', b'longerword']
    s = b' '.join(rng.choice(words) for _ in range(rng.randrange(0, 7)))
    s += rng.choice([b'', b' ', b'  '])
    src = ctx.scratch(0x80)
    ctx.wbytes(src, s + b'\0')
    dst = ctx.scratch(0x100)
    ctx.wbytes(dst, rng.choice([b'', b'old', b'x']) + b'\0')
    box = ctx.scratch(8)
    for i in range(4):
        ctx.w16(box + 2 * i, rng.choice([0, 1, 8, 100, 320, 321, 0xFFFD, rng.getrandbits(16)]))
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = box
    ctx.args[2] = src
    ctx.args[3] = dst


def _menu(ctx):
    """A menu whose current item has a table of input entries (8 bytes: code, handler) that ends with a 0 handler."""
    rng = ctx.rng
    m = ctx.hscratch(0x40)
    items = ctx.hscratch(28 * 4)
    nitems = 4
    idx = rng.randrange(0, nitems)
    ctx.w32(m + 4, items)
    ctx.w16(m + 0xA, (idx << 8) | rng.getrandbits(8))
    ctx.w16(m + 0x14, rng.getrandbits(16))
    ctx.w16(m + 0x1E, rng.getrandbits(16))
    for i in range(nitems):
        n = rng.choice([0, 1, 2, 3, 5])
        tab = ctx.hscratch(8 * (n + 2))
        ctx.w16(items + 28 * i, rng.getrandbits(16))
        ctx.w32(items + 28 * i + 8, tab)
        for e in range(n):
            kind = rng.choice([0x0000, 0x0100, 0x0300, 0x0400, 0x0A00, 0x0200, 0x0500, 0x0B00, rng.getrandbits(16) & 0xFF00])
            ctx.w16(tab + 8 * e, kind | rng.getrandbits(8))
            ctx.w32(tab + 8 * e + 4, ctx.cb('MenuInputFn'))
        ctx.w32(tab + 8 * n + 4, 0)
        ctx.w16(tab + 8 * n, rng.getrandbits(16))
    base = ctx.sym['PadButtons']
    for off in range(-2, 12 * 4, 2):
        ctx.w16(base + off, rng.choice([0, 0xFFFF, rng.getrandbits(16), 1 << rng.randrange(0, 16)]))
    return m


def menu_input(ctx):
    m = _menu(ctx)
    ctx.w32(ctx.sym['CurrentMenu'], m)
    ctx.args[0] = ctx.rng.choice([0, 0, m, m])
    if ctx.rng.random() < 0.1:
        ctx.w32(ctx.sym['CurrentMenu'], 0)
        ctx.args[0] = m if ctx.rng.random() < 0.5 else 0
        if ctx.args[0] == m:
            ctx.w32(ctx.sym['CurrentMenu'], m)     # (the original reads the field of CurrentMenu as well)


def menu_input_cur(ctx):
    ctx.w32(ctx.sym['CurrentMenu'], ctx.rng.choice([0, ctx.scratch(8), ctx.rng.getrandbits(32)]))


def text_drawer(ctx):
    rng = ctx.rng
    _wins(ctx)
    base = ctx.sym['FontWindows']
    for i in range(8):
        ctx.w8(base + 12 * i + 7, rng.choice([1, 4, 8, 8, 0x10, rng.randrange(1, 0x20)]))     # `range` is a divisor
        if rng.random() < 0.5:
            # small glyph boxes so that the clip rectangle is hit in all ways
            font = ctx.r32(base + 12 * i)
            for j in range(40):
                ctx.w8(font + 16 * j, rng.randrange(0, 8))
                ctx.w8(font + 16 * j + 4, rng.randrange(0, 20))
                ctx.w8(font + 16 * j + 1, rng.randrange(0, 4))
                ctx.w8(font + 16 * j + 9, rng.randrange(0, 20))
    alphabet = [b'a', b'b', b'A', b' ', b' ', b'\n', b'\t', b'\\n', b'\\x', b'|D', b'|L', b'|O', b'|R', b'|S', b'|T',
                b'|U', b'|X', b'|0', b'|1', b'|2', b'|3', b'|7', b'|', b'~', b'\x80', b'\x1f', b'!']
    s = b''.join(rng.choice(alphabet) for _ in range(rng.randrange(0, 14)))
    if rng.random() < 0.1:
        s += b'|'
    src = ctx.scratch(0x100)
    ctx.wbytes(src, s + b'\0' + bytes(rng.getrandbits(8) for _ in range(8)))
    out = ctx.scratch(8)
    ctx.w16(ctx.sym['TextAreaX'], rng.choice([0, 0, 10, 0xFFF0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TextAreaY'], rng.choice([0, 0, 10, 0xFFF0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TextAreaWidth'], rng.choice([320, 40, 100, 0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TextAreaHeight'], rng.choice([240, 40, 100, 0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TabStopWidth'], rng.choice([1, 2, 4, 8, 8, 3, rng.randrange(1, 20)]))
    ctx.w16(ctx.sym['FontWindowSwitchEnabled'], rng.choice([0, 1, 1, 0xFFFF]))
    ctx.w32(ctx.sym['GlyphDrawCallback'], rng.choice([0, ctx.cb('TextDrawFn'), ctx.cb('TextDrawFn')]))
    ctx.w32(ctx.sym['CurrentFontWindow'], rng.randrange(0, 8))
    ctx.rets['MapLetterToControlCode'] = lambda m: m.rng.choice([0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0x45, 0xFFFF, 0x8000])
    ctx.args[0] = rng.choice([0xFF, 0xFF, rng.randrange(0, 8)])
    ctx.args[1] = rng.choice([0, 5, 100, 0xFFFB, 0x7FFF, 0x8000, 0x12345, rng.getrandbits(32)])
    ctx.args[2] = rng.choice([0, 5, 100, 0xFFFB, 0x7FFF, 0x8000, 0x12345, rng.getrandbits(32)])
    ctx.args[3] = src
    ctx.args[4] = rng.choice([out, out, 0])


def _drawer_env(ctx):
    """Font windows, clip rectangle and callback shared by the drawer setups."""
    rng = ctx.rng
    _wins(ctx)
    base = ctx.sym['FontWindows']
    for i in range(8):
        ctx.w8(base + 12 * i + 7, rng.choice([1, 4, 8, 8, 0x10, rng.randrange(1, 0x20)]))     # `range` is a divisor
        if rng.random() < 0.5:
            font = ctx.r32(base + 12 * i)
            for j in range(40):
                ctx.w8(font + 16 * j, rng.randrange(0, 8))
                ctx.w8(font + 16 * j + 4, rng.randrange(0, 20))
                ctx.w8(font + 16 * j + 1, rng.randrange(0, 4))
                ctx.w8(font + 16 * j + 9, rng.randrange(0, 20))
    ctx.w16(ctx.sym['TextAreaX'], rng.choice([0, 0, 10, 0xFFF0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TextAreaY'], rng.choice([0, 0, 10, 0xFFF0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TextAreaWidth'], rng.choice([320, 40, 100, 0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TextAreaHeight'], rng.choice([240, 40, 100, 0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['TabStopWidth'], rng.choice([1, 2, 4, 8, 8, 3, rng.randrange(1, 20)]))
    ctx.w16(ctx.sym['FontWindowSwitchEnabled'], rng.choice([0, 1, 1, 0xFFFF]))
    ctx.w32(ctx.sym['GlyphDrawCallback'], rng.choice([0, ctx.cb('TextDrawFn'), ctx.cb('TextDrawFn')]))
    ctx.w32(ctx.sym['CurrentFontWindow'], rng.randrange(0, 8))
    ctx.rets['MapLetterToControlCode'] = lambda m: m.rng.choice([0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0x45, 0xFF, 0x80])


def format_drawer(ctx):
    rng = ctx.rng
    _drawer_env(ctx)
    # (text, kind of the argument it consumes)
    pieces = [(b'a', None), (b'B', None), (b' ', None), (b' ', None), (b'\n', None), (b'\t', None), (b'\\n', None),
              (b'\\x', None), (b'|D', None), (b'|L', None), (b'|O', None), (b'|R', None), (b'|S', None), (b'|T', None),
              (b'|U', None), (b'|X', None), (b'|0', None), (b'|1', None), (b'|2', None), (b'|3', None), (b'|7', None),
              (b'|Z', None), (b'|~', None), (b'~', None), (b'\x80', None), (b'!', None), (b'%%', None), (b'%q', None),
              (b'%d', 'i'), (b'%x', 'i'), (b'%ld', 'i'), (b'%lx', 'i'), (b'%lq', 'i'), (b'%s', 's'), (b'%c', 'c'),
              (b'%d', 'i'), (b'%s', 's')]
    text, vals = b'', []
    for _ in range(rng.randrange(0, 9)):
        t, kind = rng.choice(pieces)
        text += t
        if kind == 'i':
            vals.append(rng.choice([0, 1, 9, 10, 99, 100, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x12345678,
                                    0xFFFF8000, 0xFFFFFFFE, 0xF, 0x1000, 0x98967F, 0x989680, rng.getrandbits(16), rng.getrandbits(32)]))
        elif kind == 's':
            sp = ctx.scratch(0x20)
            ctx.wbytes(sp, rng.choice([b'', b'ab', b'Hello', b'x y', b'\x1f\x80z']) + bytes([0]))
            vals.append(sp)
        elif kind == 'c':
            vals.append(rng.choice([0x41, 0x20, 0x0A, 0x7F, 0x80, 0xFF, 0, 0x1234, rng.getrandbits(32)]))
    fmt = ctx.scratch(0x80)
    ctx.wbytes(fmt, text + bytes([0]) + bytes(rng.getrandbits(8) for _ in range(8)))
    ctx.args[:] = [rng.choice([0xFF, 0xFF, rng.randrange(0, 8)]),
                   rng.choice([0, 5, 100, 0xFFFB, 0x7FFF, 0x8000, 0x12345, rng.getrandbits(32)]),
                   rng.choice([0, 5, 100, 0xFFFB, 0x7FFF, 0x8000, 0x12345, rng.getrandbits(32)]),
                   rng.choice([ctx.scratch(8), ctx.scratch(8), 0]),
                   fmt] + vals


SETUPS = {
    'SelectPreviousListEntry': list_walk,
    'SelectNextListEntry': list_walk,
    'SelectFirstListEntry': list_walk1,
    'ResetFontWindows': setup_all,
    'SetFontWindow': set_font,
    'SetFontWindowFirstChar': set_first,
    'SetFontWindowColour': set_color,
    'GetCharWidth': glyph_size,
    'GetCharHeight': glyph_size,
    'AppendNextWord': word_copy,
    'MoveCursorBack': cursor,
    'MoveCursorForward': cursor,
    'ClampListSelection': selection,
    'ScaleColour': scale_colour,
    'DrawText': text_draw,
    'DrawTextInFont': text_drawer,
    'DrawFormattedText': format_drawer,
    'MeasureText': text_size,
    'FormatNumber': number_text,
    'WrapText': word_wrap,
    'RunMenuInput': menu_input,
    'RunCurrentMenuInput': menu_input_cur,
    'MapLetterToControlCode': letter_code,
}

STACK_ARGS = {}
