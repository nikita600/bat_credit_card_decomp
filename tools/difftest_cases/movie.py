"""difftest setups for src/reimpl/text_8004BAE4.c (movie player helpers).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""

CTX = 'MovieContext'
ST = 'CurrentMovieState'


def _rect(ctx, x=None, y=None, w=None, h=None):
    rng = ctx.rng
    a = ctx.scratch(8)
    for off, v in ((0, x), (2, y), (4, w), (6, h)):
        ctx.w16(a + off, rng.choice([0, 1, 16, 240, 320, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]) if v is None else v)
    return a


def _state(ctx):
    """Copy of the movie parameters and the slice destinations, with values on and around the compare edges."""
    rng = ctx.rng
    c, st = ctx.sym[CTX], ctx.sym[ST]
    ctx.w16(c, rng.choice([0, 1, 1, 2]))                               # depth
    ctx.w16(c + 2, rng.choice([0, 256, 320, rng.getrandbits(16)]))      # width
    ctx.w16(c + 8, rng.choice([0, 160, 320, rng.getrandbits(16)]))      # frame w
    ctx.w16(c + 0xA, rng.choice([0, 1, 15, 16, 17, 240, 0xFFFF, rng.getrandbits(16)]))   # frame h
    ctx.w32(c + 0xC, rng.choice([0, 10, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(c + 0x14, rng.choice([0, 1, 9, 10, 11, rng.getrandbits(32)]))
    for i in range(2):                                                # dest rects
        ctx.w16(c + 0x18 + 8 * i, rng.choice([0, 16, 100, 0x7FF0, 0x8000, 0xFFF0, rng.getrandbits(16)]))
        ctx.w16(c + 0x1A + 8 * i, rng.getrandbits(16))
        ctx.w16(c + 0x1C + 8 * i, rng.choice([0, 16, 24, 32, 160, rng.getrandbits(16)]))
        ctx.w16(c + 0x1E + 8 * i, rng.getrandbits(16))
    ctx.w16(c + 0x28, rng.choice([0, 16, 100, 0x7FF0, 0xFFF0, rng.getrandbits(16)]))   # cur.x
    ctx.w16(c + 0x2C, rng.choice([0, 16, 24, 0xFFF0, rng.getrandbits(16)]))            # cur.w
    ctx.w16(st, rng.choice([0, 0, 1]))                                # abort
    ctx.w16(st + 2, rng.choice([0, 0, 1, 0xFFFF]))                    # ready
    ctx.w16(st + 4, rng.choice([0, 1, 0, 1, 0xFFFF]))                 # shown
    ctx.w16(st + 6, rng.choice([0, 1]))
    ctx.w16(st + 8, rng.choice([0, 1]))
    ctx.w32(st + 0xC, rng.choice([0x80078000, rng.getrandbits(32) | 0x80000000]))
    ctx.w32(st + 0x10, 0x80078100)
    ctx.w32(st + 0x14, 0x80078200)
    ctx.w32(st + 0x18, 0x80078300)
    ctx.w32(ctx.sym['StCdIntrFlag'], rng.choice([0, 1, 5]))


def out_callback(ctx):
    """MdecOutputCallback()."""
    _state(ctx)
    ctx.rets['GetMdecSliceSize'] = lambda m: m.rng.choice([0, 128, 192, 3840, m.rng.getrandbits(32)])


def stream_frame(ctx):
    """GetNextMovieFrame(): the header written by StGetNext is checked against these values."""
    _state(ctx)


def flip(ctx):
    """WaitForMdecPicture(): the wait loop is only left early when `ready` is set (the cycle limit of the emulator is
    otherwise hit at different points by the two builds)."""
    _state(ctx)
    ctx.w16(ctx.sym[ST] + 2, ctx.rng.choice([1, 2, 0xFFFF]))


def rect_pair(ctx):
    """StopMoviePlayback(a, b) / ClearMovieBuffers(a, b)."""
    _state(ctx)
    ctx.args[0] = _rect(ctx)
    ctx.args[1] = _rect(ctx)
    ctx.rets['PixelsToVramUnits'] = lambda m: m.rng.choice([0, 16, 24, 320, 480, m.rng.getrandbits(16)])


def setup_movie(ctx):
    """SetupMoviePlayback(movie, a, b)."""
    rng = ctx.rng
    _state(ctx)
    d = ctx.scratch(0x30)
    ctx.w16(d, rng.getrandbits(16))
    ctx.w32(d + 4, 0x80062000)
    ctx.w16(d + 8, rng.choice([0, 1, 1, 2, 0xFFFF]))
    ctx.w16(d + 0xA, rng.choice([0, 0, 1, 0xFFFF]))
    for off in (0xC, 0xE, 0x10, 0x12, 0x14, 0x20):
        ctx.w16(d + off, rng.choice([0, 16, 240, 320, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(d + 0x18, rng.getrandbits(32))
    ctx.w32(d + 0x1C, rng.choice([0, 0, 0x4000, rng.getrandbits(32)]))
    ctx.args[0] = d
    ctx.args[1] = _rect(ctx)
    ctx.args[2] = _rect(ctx)
    ctx.rets['PixelsToVramUnits'] = lambda m: m.rng.choice([0, 16, 24, 320, 480, m.rng.getrandbits(16)])
    ctx.rets['AllocMemory2'] = lambda m: m.rng.choice([0x80100000, 0x80110000, 0x80120000, 0])
    ctx.rets['GetMasterVolumeSetting'] = lambda m: m.rng.getrandbits(32)


SETUPS = {
    'MdecOutputCallback': out_callback,
    'GetNextMovieFrame': stream_frame,
    'WaitForMdecPicture': flip,
    'StopMoviePlayback': rect_pair,
    'ClearMovieBuffers': rect_pair,
    'SetupMoviePlayback': setup_movie,
}

STACK_ARGS = {
    'StGetNext': {0: (0, 0), 1: (0, 0)},       # output slots, not filled before the call
}
