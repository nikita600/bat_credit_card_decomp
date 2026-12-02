"""difftest setups for the render core (main EXE, core/render.c) and its COP2 code.

The helpers of the core pass their arguments in registers of their own, so the core is compared as a whole: the test
runs RenderPolyCommands on a random render request with every function of the core running for real. Merged into
SETUPS by tools/difftest_cases/registry.py.
"""
STACK_TOP = 0x801F0000
RENDER_CORE = ('RenderPolyCommands', 'LinkPrimToOt', 'AdvancePrimPointer', 'GetMinMaxZ', 'DispatchSubdivision',
               'SubdivideClosePrimitive', 'ClassifyScreenPoint', 'IsQuadOffScreen', 'LoadTriangleVertices', 'GetPolyUv',
               'RenderPolyHandler', 'FillPolyTextureCoords', 'RenderPolyHandlerTextured', 'RenderPolyHandler2',
               'RenderPolyHandlerUvOffset', 'RenderPolyHandlerQuad', 'RenderPolyHandlerColourIndexed',
               'RenderPolyHandlerSubdivided', 'SetDrawAreaFromRecord', 'RenderPolyHandlerScrolling', 'SubdividePolyA',
               'SubdividePolyB', 'SubdividePolyC', 'SubdividePolyD')

REAL_FOR = {'RenderPolyCommands': RENDER_CORE}
STACK_ARGS = {'main:TransMatrix': {0: 0, 1: 12}}      # the translation vector is the input, the matrix the output
DEEP_ARGS = {'SetTexWindow': {1: 8}}      # the original keeps the rectangle in a static, the C in a local
DEEP_STACK = {'SetTexWindow'}             # so its content is compared the same way for a local

# command numbers of the table RenderCommands that lead to a handler of this core (26 points into the middle of other code)
COMMANDS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 18, 20, 22, 24, 30, 32, 34, 36, 38, 44, 46, 68]
VERTS, PAGE_RECORDS = 64, 32


def _flat_projection(ctx, req, vertices, heights):
    """Identity rotation with H equal to the depth: screen = vertex + (160, 120), so vertices land exactly on the edges."""
    rng = ctx.rng
    regs = [0] * 64
    depth = rng.choice([0x200, 0x400, 0x700])
    regs[32 + 0], regs[32 + 2], regs[32 + 4] = 0x1000, 0x1000, 0x1000
    regs[32 + 7] = depth
    regs[32 + 24], regs[32 + 25], regs[32 + 26] = 160 << 16, 120 << 16, depth
    regs[32 + 29], regs[32 + 30] = 0x555, 0x400
    ctx.rets['@gte'] = regs
    for i in range(VERTS):
        ctx.w16(vertices + 4 * i, rng.choice([-161, -160, -159, 159, 160, 161, 0, 5]))
        ctx.w16(vertices + 4 * i + 2, rng.choice([-121, -120, -119, 119, 120, 121, 0, 5]))
        ctx.w16(heights + 2 * i, 0)
    # one side of the screen at a time, so that "all four corners left / right / above / below" happens
    side = rng.choice([None, (0, [-161, -160]), (0, [160, 161]), (2, [-121, -120]), (2, [120, 121])])
    if side:
        for i in range(VERTS):
            ctx.w16(vertices + 4 * i + side[0], rng.choice(side[1]))
    ctx.w16(req + 0x3C, 0)


def subdivide(ctx):
    """SubdividePolyA..D(prim, ot, level): the primitive is split in place into up to 16 pieces."""
    rng = ctx.rng
    prim, ot = ctx.hscratch(0x1000), ctx.hscratch(4)
    ctx.wbytes(prim, rng.randbytes(0x40))
    ctx.w32(ot, rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2] = prim, ot, rng.choice([0, 1, 2])


def render_commands(ctx):
    rng = ctx.rng
    req = ctx.hscratch(0x4C)
    vertices, heights = ctx.hscratch(4 * VERTS), ctx.hscratch(2 * VERTS)
    spread = rng.choice([0x20, 0x80, 0x180, 0x600])
    for i in range(VERTS):
        ctx.w16(vertices + 4 * i, rng.randrange(-spread, spread))
        ctx.w16(vertices + 4 * i + 2, rng.randrange(-spread, spread))
        ctx.w16(heights + 2 * i, rng.randrange(-0x80, 0x100))
    for p in range(7):
        page = 0
        if rng.random() < 0.9:
            page = ctx.hscratch(16 * PAGE_RECORDS)
            ctx.wbytes(page, rng.randbytes(16 * PAGE_RECORDS))
        ctx.w32(req + 4 * p, page)

    def ref():
        return (rng.randrange(7) << 13) | rng.randrange(PAGE_RECORDS - 8)

    colors, textures, indices = ctx.hscratch(0x400), ctx.hscratch(12 * 128), ctx.hscratch(0x200)
    ctx.wbytes(colors, rng.randbytes(0x400))
    ctx.wbytes(indices, rng.randbytes(0x200))
    for i in range(128):
        ctx.w16(textures + 12 * i + 6, ref())
    n = rng.choice([1, 1, 2, 3, 5, 8])
    cmds = ctx.hscratch(12 * (n + 1))
    for i in range(n):
        c = cmds + 12 * i
        for k in range(4):
            flag = 0x8000 if k == 3 and rng.random() < 0.2 else 0
            ctx.w16(c + 2 * k, rng.randrange(VERTS) | flag)
        ctx.w16(c + 8, ref() if rng.random() < 0.8 else rng.randrange(128))
        ctx.w8(c + 10, rng.randrange(64) | (0x80 if i == n - 1 else 0))
        num = rng.choice(COMMANDS)
        if rng.random() < 0.03:
            num = rng.choice([0x71, 0x7F, 0x80, 0xFF])      # out of range: the dispatcher takes entry 0x2C
        ctx.w8(c + 11, num)
    prims = ctx.hscratch(0x4000)
    ctx.w32(req + 0x1C, colors)
    ctx.w32(req + 0x20, textures)
    ctx.w32(req + 0x24, indices)
    ctx.w32(req + 0x28, vertices)
    ctx.w32(req + 0x2C, heights)
    ctx.w32(req + 0x30, cmds)
    ctx.w32(req + 0x34, prims)
    ctx.w32(req + 0x38, prims + rng.choice([0x4000, 0x4000, 0x4000, 0x4000, 0x28, 0]))
    ctx.w16(req + 0x3C, rng.choice([0, 0, 0x40, 0x200, -0x100, -0x400]))
    ctx.w16(req + 0x3E, rng.randrange(8))
    ctx.w16(req + 0x40, rng.randrange(4))
    ctx.w16(req + 0x44, rng.choice([0, 0, 0x40, 0x180, 0x400]))
    mode = 0xFFFF0000
    for bit in (0x40, 0x200, 0x800, 0x1000, 0x4000, 0x8000):
        if rng.random() < 0.15:
            mode |= bit
    ctx.w32(req + 0x48, mode)
    ot = ctx.hscratch(0x2000)
    for i in range(0, 0x2000, 4):
        ctx.w32(ot + i, rng.getrandbits(24))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    table = ctx.sym['GlobalByteTable']
    ctx.wbytes(table, rng.randbytes(0x200))
    flash = ctx.sym['LightFlashTable']
    for i in range(0, 0x100, 4):
        ctx.w32(flash + i, rng.getrandbits(24) | ((rng.choice([0, 0, 0x80 | rng.randrange(0x80), rng.randrange(0x80)])) << 24))
    ctx.rets['@ignore'] = [(0x80020EC8, 8)]       # the rectangle of SetDrawAreaFromRecord
    if rng.random() < 0.3:
        _flat_projection(ctx, req, vertices, heights)
    ctx.args[0] = req


def skin_vertices(ctx):
    """SkinMocapVertices: 1..4 bones with runs and blends inside the 370 entry vertex lists of the mocap object."""
    rng = ctx.rng
    obj, desc, mats = ctx.hscratch(0x11CC), ctx.hscratch(0x28), ctx.hscratch(0x20 * 5)
    verts, depths = ctx.hscratch(4 * 370), ctx.hscratch(2 * 370)
    ctx.wbytes(obj, rng.randbytes(0x11CC))
    ctx.wbytes(verts, rng.randbytes(4 * 370))
    ctx.wbytes(depths, rng.randbytes(2 * 370))
    bones = rng.choice([1, 1, 2, 3, 4])
    data = ctx.hscratch(0x200)
    ctx.w16(data + 6, bones)
    p = data + 8
    for i in range(bones):
        count, blends = rng.choice([0, 1, 2, 5]), rng.choice([0, 1, 2, 5])
        ctx.w16(p, count)
        ctx.w16(p + 2, blends)
        ctx.w16(p + 4, rng.getrandbits(16))
        ctx.w16(p + 6, rng.randrange(360))
        p += 8
        for _ in range(blends):
            ctx.w16(p, rng.randrange(370))
            ctx.w16(p + 2, rng.choice([0, 0x10, 0x8000, 0xFFF0, 0x10000 - 1, rng.getrandbits(16)]))
            p += 4
        for k in range(9):
            ctx.w16(mats + 0x20 * i + 2 * k, rng.randrange(-0x1100, 0x1100))
        for k in range(3):
            ctx.w32(mats + 0x20 * i + 0x14 + 4 * k, rng.randrange(-0x20000, 0x20000))
    ctx.w32(obj + 0x1C, data)
    ctx.w32(desc + 0x10, verts)
    ctx.w32(desc + 0x14, depths)
    ctx.args[0], ctx.args[1], ctx.args[2] = mats, obj, desc


def multiply_matrices(ctx):
    """The C multiplies with integers where the original uses the GTE: compare the result, not the GTE."""
    rng = ctx.rng
    a, b, out = ctx.hscratch(0x20), ctx.hscratch(0x20), ctx.hscratch(0x20)
    for m in (a, b):
        for k in range(9):
            ctx.w16(m + 2 * k, rng.choice([rng.randrange(-0x1100, 0x1100), rng.getrandbits(16)]))
        for k in range(3):
            ctx.w32(m + 0x14 + 4 * k, rng.choice([rng.randrange(-0x10000, 0x10000), rng.getrandbits(32)]))
    ctx.args[0], ctx.args[1], ctx.args[2] = a, b, rng.choice([out, out, out, a, b])
    ctx.rets['@no_gte'] = True


def _camera_pools(ctx):
    rng = ctx.rng
    lo = STACK_TOP - 0x100 - 0x400
    ctx.wbytes(lo, bytes(0x400))                  # uninitialised matrices that only stubs would fill
    pool = ctx.hscratch(0x200)
    ctx.wbytes(pool, rng.randbytes(0x200))
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], pool)
    ctx.w32(ctx.sym['PrimitiveBufferEnd'], pool + rng.choice([0x200, 0x200, 0x200, 0xA9, 0xA8, 0xA7, 0]))
    ot = ctx.hscratch(0x400)
    ctx.wbytes(ot, rng.randbytes(0x400))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ot)
    ctx.wbytes(ctx.sym['SpriteCorners'], rng.randbytes(0x20))
    tex, rgb = ctx.hscratch(0x20), ctx.hscratch(4)
    ctx.wbytes(tex, rng.randbytes(0x20))
    ctx.wbytes(rgb, rng.randbytes(4))
    return tex, rgb


def perspective_sprite(ctx):
    rng = ctx.rng
    tex, rgb = _camera_pools(ctx)
    cam = [rng.randrange(-0x8000, 0x8000) for _ in range(3)]
    ctx.w32(ctx.sym['RenderCameraPosition'], cam[0])
    ctx.w32(ctx.sym['RenderCameraPositionY'], cam[1])
    ctx.w32(ctx.sym['RenderCameraPositionZ'], cam[2])
    pos = ctx.hscratch(0x20)
    near = lambda: rng.choice([0, 1, -1, 0x100, 0x3FFF, 0x4000, 0x4001, -0x4000, -0x4001])
    ctx.w32(pos, cam[0] + near())
    ctx.w32(pos + 4, cam[1] + rng.randrange(-0x800, 0x800))
    ctx.w32(pos + 8, cam[2] + near())
    ctx.w32(pos + 12, rng.choice([0xF0F0F0F0, 0, 0x12345678]))
    ctx.w32(pos + 16, rng.choice([0xF0F0F0F0, 0]))
    ang, mat = ctx.hscratch(8), ctx.hscratch(0x20)
    ctx.wbytes(mat, rng.randbytes(0x20))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = ctx.hscratch(4), pos, rgb, tex
    ctx.args[4], ctx.args[5] = rng.getrandbits(16), rng.getrandbits(16)
    ctx.args[6], ctx.args[7] = rng.choice([0, mat]), ang
    depth = [0, 0x63, 0x64, 0x65, 0xA4, 0x100, 0x7FF, -8]
    ctx.rets['RotTransPers4'] = lambda m: m.rng.choice(depth)
    ctx.rets['@gte_calls'] = ('MulRotMatrix', 'RotTransPers4')


def rotated_quad(ctx):
    rng = ctx.rng
    tex, rgb = _camera_pools(ctx)
    ang = ctx.hscratch(8)
    ctx.wbytes(ang, rng.randbytes(8))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = ctx.hscratch(4), ang, rgb, tex
    ctx.args[4] = rng.choice([0, 1, 0x800, 0x1000, 0x2000, 0xFFFF, rng.getrandbits(32)])
    ctx.args[5] = rng.getrandbits(32)
    ctx.rets['@gte_calls'] = ('MulMatrix2', 'RotTransPers4')


SETUPS = {'DrawPerspectiveSprite': perspective_sprite, 'DrawRotatedTexturedQuad': rotated_quad,
          'SubdividePolyA': subdivide, 'SubdividePolyB': subdivide, 'SubdividePolyC': subdivide, 'SubdividePolyD': subdivide,
          'RenderPolyCommands': render_commands, 'SkinMocapVertices': skin_vertices,
          'MultiplyMatricesGte': multiply_matrices}
