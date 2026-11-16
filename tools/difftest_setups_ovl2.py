"""difftest setups for src/reimpl/ovl2/*.c (OVERLAY2, the game overlay), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""

REQ_SEGS = [(0, 4), (8, 14), (0x18, 12)]      # a MoveReq on the caller's stack without its uninitialised words (f04, the pad)
STACK_ARGS = {'MoveActorSimpleNonRotNonCollide': {0: REQ_SEGS}, 'func_80031F40': {1: 0}, 'func_80090DE8': {0: REQ_SEGS},
              'func_8008FF0C': {0: [(0, 0x16), (0x18, 12)]}, 'func_800ACA60': {2: 0, 3: 0, 4: 4},
              'func_80091500': {6: 0}, 'func_800C2DD0': {2: 0},
              'Actor_MoveActor': {0: REQ_SEGS}, 'func_800CA34C': {2: 12}, 'func_800CA48C': {1: 12}}


def cell_lookup(ctx):
    """func_80090448(actor): the actor stands in a cell of the map table at D_80010000 (words, low nibble = world object)."""
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    for off in range(0, 0x98, 4):
        ctx.w32(a + off, rng.getrandbits(32))
    cx, cz = rng.randrange(0, 6), rng.randrange(0, 4)
    x = (cx << 15) | rng.choice([0, 0x1FF, 0x200, 0x7FFF, rng.getrandbits(15)])
    z = (cz << 15) | rng.choice([0, 0x1FF, 0x200, 0x7FFF, rng.getrandbits(15)])
    idx = cx + (cz << 7)
    ctx.w32(a, x)
    ctx.w32(a + 8, z)
    ctx.w16(a + 0x28, rng.choice([idx, idx, 0xFFFF, rng.getrandbits(16)]))
    word = rng.choice([0, 1, 5, 7, 8, 0xE, 0xF]) | (rng.getrandbits(28) << 4)
    ctx.w32(0x80010000 + 4 * idx, word)
    base = ctx.sym['D_800791D8']
    for i in range(8):
        o = base + i * 0x6A8
        ctx.w16(o + 0x218, rng.choice([0, 1, 3, 8, 0x40, rng.getrandbits(16)]))
        ctx.w32(o + 0x22C, rng.choice([0x80100000, 0x80120000, rng.getrandbits(32) & 0x801FFFF8]))
    ctx.w32(a + 0x2C, rng.choice([0, base + rng.randrange(0, 8) * 0x6A8]))
    ctx.args[0] = a


def edge_push(ctx):
    """func_80091E60(out, pos): blocks of 512 units near the edge columns 0x1D..0x22 (also negative / wrapped coordinates)."""
    rng = ctx.rng
    out = ctx.hscratch(8)
    pos = ctx.hscratch(16)
    for i in range(2):
        blk = rng.choice([0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, rng.randrange(0, 64)]) | (rng.randrange(-3, 4) << 6)
        v = ((blk << 9) | rng.choice([0, 0x1FF, rng.getrandbits(9)])) & 0xFFFFFFFF
        ctx.w32(pos + 8 * i, v)
    ctx.w32(pos + 4, rng.getrandbits(32))
    ctx.args[0], ctx.args[1] = out, pos


def actor_kind(ctx):
    """func_800926A0(actor, kind): kind indexes the 0x60 byte table D_800CF4E8; byte 0x26 of the entry may exceed 100."""
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    for off in range(0, 0x98, 4):
        ctx.w32(a + off, rng.getrandbits(32))
    kind = rng.randrange(0, 12)
    base = ctx.sym['D_800CF4E8'] + kind * 0x60
    for off in range(0, 0x60, 4):
        ctx.w32(base + off, rng.getrandbits(32))
    ctx.w8(base + 0x26, rng.choice([0, 99, 100, 101, 255, rng.getrandbits(8)]))
    ctx.args[0] = a
    ctx.args[1] = kind | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def model_height(ctx):
    """func_80090994(value): Models_GetEntry(6) returns a record whose halfword 0x1E is the height; mode bits in D_800D28C8."""
    rng = ctx.rng
    e = ctx.hscratch(0x28)
    ctx.w16(e + 0x1E, rng.choice([0, 1, 100, 0x7FFF, 0x8000, 0xFF00, rng.getrandbits(16)]))
    ctx.rets['Models_GetEntry'] = lambda m: e
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.args[0] = rng.choice([0, 100, 5000, -5000 & 0xFFFFFFFF, rng.getrandbits(32)])


def same_cell(ctx):
    """func_80091A40(unused, src, dst): positions often in the same block (x >> 15, z >> 15), sometimes differing by one."""
    rng = ctx.rng
    src, dst = ctx.hscratch(12), ctx.hscratch(12)
    for off in (0, 4, 8):
        ctx.w32(src + off, rng.getrandbits(32))
    for off in (0, 8):
        v = ctx.r32(src + off)
        d = rng.choice([0, 0, 0, 1, -1, 0x10000])
        v = ((v & 0xFFFF8000) + (d << 15) & 0xFFFFFFFF) | rng.getrandbits(15)
        ctx.w32(dst + off, v)
    ctx.w32(dst + 4, rng.getrandbits(32))
    ctx.args[1], ctx.args[2] = src, dst


def movie_play(ctx):
    """func_800A4404(movie): the draw buffer index (func_8004C5B0) is 0 or 1."""
    rng = ctx.rng
    ctx.rets['func_8004C5B0'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.args[0] = ctx.hscratch(0x20)


def intro(ctx):
    """func_800A4538(a, b): the state, mode bytes and flag bits that select the branches."""
    rng = ctx.rng
    ctx.w32(ctx.sym['Core_State'], rng.choice([0xC, 0xD, 0xB, 0xE, 0x11, 0x10, 1, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_800D2A94'], rng.getrandbits(32))
    ctx.w8(ctx.sym['D_800D28C3'], rng.choice([0, 1, 2, 2, 3, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['D_800D28C7'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.w32(ctx.sym['D_800D26F8'], rng.getrandbits(32))
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.choice([0xFF, 0xFF, 0x1FF, 0, rng.getrandbits(32)])


def level_end(ctx):
    """func_800A524C: the eleven list pointers differ, so that a swapped pair is seen."""
    rng = ctx.rng
    for n in ('2A9C', '2AA0', '2AA4', '2AA8', '2AAC', '2AB0', '2AB4', '2AB8', '2ABC', '2AC0', '2AC4'):
        ctx.w32(ctx.sym['D_800D' + n], 0x80100000 + rng.getrandbits(16) * 8)
    ctx.w16(ctx.sym['D_800D2A98'], rng.getrandbits(16))


def state_c(ctx):
    """func_800A5AE4: Core_State is 0xC, 0xB, 0xD or random."""
    ctx.w32(ctx.sym['Core_State'], ctx.rng.choice([0xC, 0xC, 0xB, 0xD, ctx.rng.getrandbits(32)]))


def scene_end(ctx):
    """func_800A4634: the scene object (D_800D26F8[0]) points at an object whose flag word has bit 2; level ids around the tests."""
    rng = ctx.rng
    scene = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x60)
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x58, rng.getrandbits(32))
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w32(ctx.sym['D_800D2A94'], rng.getrandbits(32))
    ctx.w16(ctx.sym['D_800D0F84'], rng.choice([0, 1, 0x10, 0x11, 0x12, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, rng.getrandbits(16)]))
    for n in ('2A9C', '2AA0', '2AA4', '2AA8', '2AAC', '2AB0', '2AB4', '2AB8', '2ABC', '2AC0', '2AC4'):
        ctx.w32(ctx.sym['D_800D' + n], 0x80100000 + rng.getrandbits(16) * 8)
    limit = rng.randrange(0, 4)

    def busy(m):                                    # busy for the first `limit` polls (counted per machine)
        m.polls = getattr(m, 'polls', 0) + 1
        return 1 if m.polls <= limit else 0
    ctx.rets['Asset_LoadFromCD'] = busy


def pause(ctx):
    """func_800A53D4: the pause countdown, the state, and a frame helper stub (func_800A5394) that changes the pad words
    D_80082B46 / D_80082B48 / D_80082B7E at every call and ends every wait loop after 6..12 calls."""
    import struct
    rng = ctx.rng
    ctx.w32(ctx.sym['Core_State'], rng.choice([6, 6, 6, 5, 7, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_800D0F86'], rng.choice([0, 0, 0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['D_800D2A94'], rng.getrandbits(32))
    for n in ('D_80082B46', 'D_80082B48', 'D_80082B7E'):
        ctx.w16(ctx.sym[n], rng.choice([0, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['func_8004A734'] = lambda m: m.rng.choice([0, 1, 2, 0x10001])
    limit = rng.randrange(6, 13)

    def frame(m):
        m.frames = getattr(m, 'frames', 0) + 1
        end = m.frames >= limit
        vals = (0xFFFF, 0, 0xFFFF) if end else tuple(m.rng.choice([0, 0xFFFF, m.rng.getrandbits(16)]) for _ in range(3))
        for n, v in zip(('D_80082B46', 'D_80082B48', 'D_80082B7E'), vals):
            m.uc.mem_write(ctx.sym[n] & 0x1fffffff, struct.pack('<H', v))
        return 0
    ctx.rets['func_800A5394'] = frame


def game_setup(ctx):
    """func_800A4EF8: the two failure checks mostly pass; the state decides the VSync branch; every list allocation differs."""
    rng = ctx.rng
    ctx.w32(ctx.sym['Core_State'], rng.choice([0xC, 0xD, 0xB, 0xE, 1, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_800D2A94'], rng.getrandbits(32))
    ctx.rets['func_8004D9F4'] = lambda m: 0 if m.rng.random() < 0.1 else m.rng.choice([1, 0x10001, m.rng.getrandbits(32) | 1])
    ctx.rets['Asset_Frontend_Load'] = lambda m: 1 if m.rng.random() < 0.1 else 0


def level_change(ctx):
    """func_800A4880(id): level ids around the special cases (0, 9, 0x10, 0x11, 0x1A, 0x1D, 0x1E), the state, the map flags and
    a start position (x, y, z at 0x80077FF0, read by the NATIVE func_80031F40)."""
    import struct
    rng = ctx.rng
    ids = [0, 9, 0x10, 0x11, 0x12, 0x1A, 0x1B, 0x1D, 0x1E, 0x1F, 5, rng.getrandbits(16), rng.getrandbits(32)]
    ctx.args[0] = rng.choice(ids)
    ctx.w16(ctx.sym['D_800D0F84'], rng.choice(ids) & 0xFFFF)
    ctx.w32(ctx.sym['Core_State'], rng.choice([0xC, 0xD, 0xE, 0xB, 0x11, 6, 3, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['Core_Flags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_8007C724'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_800D2A94'], rng.getrandbits(32))
    for off in (0, 4, 8):
        ctx.w32(0x80077FF0 + off, rng.getrandbits(32) if rng.random() < 0.5 else rng.randrange(0, 0x100000))
    scene = ctx.hscratch(0x40)
    progress = rng.choice([5, 6, 0, 3, 4])
    ctx.w16(scene + 0x32, progress)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    lst = ctx.hscratch(0x20)
    pending = rng.choice([0, 0, 1, 0x80100000])
    ctx.w32(lst + 0xC, pending)
    ctx.w32(ctx.sym['D_800D2AB0'], lst)
    ctx.w32(ctx.sym['D_800D2AA8'], ctx.hscratch(0x20))
    ctx.w32(ctx.sym['D_800D2AD4'], ctx.hscratch(0x20))
    k = rng.randrange(1, 4) if progress < 5 else 0
    j = rng.randrange(1, 4)
    if progress < 5:
        ctx.rets['@list_poke'] = (k, scene + 0x32, struct.pack('<H', 5))
    if pending:
        ctx.rets['@list_done_after'] = k + j
    ctx.rets['func_800A4538'] = lambda m: m.rng.choice([0, 9, 0x10, 0x11, 0x1A, 0x1D, 0x1E, 0x1F, 5, m.rng.getrandbits(16), m.rng.getrandbits(32)])
    ctx.rets['func_80050364'] = lambda m: 0 if m.rng.random() < 0.4 else 0x80100040


def frame(ctx):
    """func_800A557C: the work base actor (may be NULL, cell -1 or a cell whose table word is 0xF / other), the scene byte,
    three slot lists whose word 0xC is read, and the frame counter."""
    rng = ctx.rng
    actor = ctx.hscratch(0x98)
    idx = rng.randrange(0, 40)
    ctx.w16(actor + 0x28, rng.choice([idx, idx, 0xFFFF, 0x7FFF & idx]))
    ctx.w32(0x80010000 + 4 * idx, rng.choice([0xF, 0x1F, 0xFFFFFFFF, 0, 7, rng.getrandbits(32)]))
    ctx.rets['GsGetWorkBase_ovl2'] = lambda m: 0 if m.rng.random() < 0.2 else actor
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 0x20, 0x0F, 1, rng.getrandbits(8)]))
    ctx.w8(ctx.sym['D_800D1108'], rng.choice([0, 4, 5, 6, 0xFF, rng.getrandbits(8)]))
    for n in ('2AA0', '2AA8', '2AAC', '2ABC', '2AB8', '2AC4'):        # lists that are only handed on: distinct values
        ctx.w32(ctx.sym['D_800D' + n], 0x80100000 + rng.getrandbits(16) * 8)
    for n in ('2A9C', '2AA4', '2AB4'):
        lst = ctx.hscratch(0x20)
        ctx.w32(lst + 0xC, rng.choice([0, 1, 7, rng.getrandbits(16), rng.getrandbits(32)]))
        ctx.w32(ctx.sym['D_800D' + n], lst)
    ctx.w16(ctx.sym['D_800D2A9A'], rng.getrandbits(16))


def main_loop(ctx):
    """func_800A5B0C: the frame loop is ended by a hook on func_8004B170 (called once per frame): after `limit` frames it sets
    bit 2 of D_800D2A94[0]; sometimes it changes D_800D28C7 on the way. Pad word, state, buffers and list as the branches need."""
    import struct
    rng = ctx.rng
    ctx.w32(ctx.sym['Core_State'], rng.choice([6, 9, 0xA, 0xB, 0xC, 0xC, 0xD, 0xD, 8, 7, 0xE, 0x12, 5, 0x10]))
    ctx.w32(ctx.sym['Core_Flags'], rng.getrandbits(32))
    flags = rng.getrandbits(32) & ~0x402 | (0x400 if rng.random() < 0.5 else 0)
    if rng.random() < 0.15:
        flags |= 2
    ctx.w32(ctx.sym['D_800D2A94'], flags)
    ctx.w8(ctx.sym['D_800D28C7'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_80069D8C'], rng.choice([0, 1, 10, 11, 12, 255, rng.getrandbits(8)]))
    ctx.w16(ctx.sym['D_80082B8E'], rng.choice([0, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80082B48'], rng.choice([0, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80082B46'], rng.getrandbits(16))
    ctx.w16(ctx.sym['D_80082B78'], rng.getrandbits(16))
    ctx.w32(ctx.sym['D_800D0F80'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_80071E28'], 0x80100000)
    ctx.w16(ctx.sym['D_800D28B1'], rng.getrandbits(8))
    ctx.w32(ctx.sym['D_80020000'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_8008400C'], rng.getrandbits(32))
    lst = ctx.hscratch(0x20)
    ctx.w32(lst + 0xC, rng.choice([0, 0, 1, 5]))
    ctx.w32(ctx.sym['D_800D2AB0'], lst)
    if ctx.r32(lst + 0xC):
        ctx.rets['@list_done_after'] = 2
    for n in ('2AC0', '2AC4'):
        ctx.w32(ctx.sym['D_800D' + n], 0x80100000 + rng.getrandbits(16) * 8)
    limit = rng.randrange(1, 40)
    change = rng.choice([0, 0, 0, rng.randrange(1, limit + 1)])
    sym = ctx.sym

    def rd32(m, name):
        return struct.unpack('<I', bytes(m.uc.mem_read(sym[name] & 0x1fffffff, 4)))[0]

    def frame_end(m):
        m.fr = getattr(m, 'fr', 0) + 1
        if m.fr >= limit:
            m.uc.mem_write(sym['D_800D2A94'] & 0x1fffffff, struct.pack('<I', rd32(m, 'D_800D2A94') | 2))
        if change and m.fr == change:
            m.uc.mem_write(sym['D_800D28C7'] & 0x1fffffff, bytes([(bytes(m.uc.mem_read(sym['D_800D28C7'] & 0x1fffffff, 1))[0] + 1) & 0xFF]))
        return 0
    ctx.rets['func_8004B170'] = frame_end
    ctx.rets['func_8004B6DC'] = lambda m: m.rng.choice([0, 0, 0, 1, 2, 3])
    ctx.rets['Memory_Alloc'] = lambda m: 0 if m.rng.random() < 0.1 else 0x80100100
    ctx.rets['Asset_Load'] = lambda m: m.rng.choice([0, 0, 1])


def move_test(ctx):
    """func_8008FF0C(req, rec, out): request kinds (req.f14), floor bytes (func_80033864), heights (func_800338DC / func_80033B94),
    obstacle lookups (func_800C9730 returns 0, the owner req.f1C, or another pointer)."""
    rng = ctx.rng
    rec = ctx.hscratch(0x10)
    for off in range(0, 0x10, 4):
        ctx.w32(rec + off, rng.getrandbits(32))
    req = ctx.hscratch(0x28)
    out = ctx.hscratch(0x20)
    small = lambda: rng.choice([0, 1, 0x55, 0x100, 0x200, 0x400, 1000, -1, -0x100, rng.randrange(-2000, 2000)]) & 0xFFFFFFFF
    ctx.w32(req + 0, small())
    ctx.w32(req + 4, rng.choice([small(), small(), 0x4000, 0x7FFF, 0x8000 - 0x55, 0x3FFF]))
    ctx.w32(req + 8, rng.choice([0, 0x200, 0x55, 0x100, 0x80, 0x10000 | 0x55, rng.getrandbits(16)]))
    ctx.w32(req + 0xC, small())
    ctx.w16(req + 0x14, rng.choice([0x100, 0x101, 0x102, 0x103, 0xFF, 0x400, 0x500, 0x800, 0x900, 0x1000, 0x1200, 0x300, 0x501, 0x700, 0x1100, 0x1201, 0x1FF, 0x801, 0x901, rng.getrandbits(16)]))
    ctx.w32(req + 0x18, rng.getrandbits(32))
    owner = 0x80100080
    ctx.w32(req + 0x1C, owner)
    ctx.w32(req + 0x20, rng.choice([0, rec, 0x80100100]))
    for off in (0xC, 0x10, 0x14):
        ctx.w32(out + off, rng.getrandbits(32))
    scene = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x60)
    ctx.w32(scene + 0x38, obj)
    ctx.w32(obj + 0x58, rng.choice([0, 0x800000, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.w32(ctx.sym['D_800D2AAC'], 0x80100200)
    ctx.w32(ctx.sym['D_800D2AA8'], 0x80100300)
    ctx.w32(ctx.sym['D_800D2ABC'], 0x80100400)
    h14 = ctx.r32(req + 0x14) & 0xFFFF
    if h14 == 0x500 or 0x100 <= h14 <= 0x103:
        first = [4, 5, 7, 8, 0xE, 0xF, 0x44, 0x4F, 0x60, 0x80, 0xA0, 0xC0, 0xE0, 0xA6, 0xCF, 0x8F, 0xC8, 0xCE, 3, 0xE1, 0x84, 0x45, 0xC4, 0x20, 0x40, 0x41, 0xC9]
    elif h14 in (0x400, 0x1000, 0x1200, 0x1201):
        first = [0x26, 0xA6, 0x27, 0xA7, 0, 0x20]
    elif h14 in (0x800, 0x900, 0x801, 0x901):
        first = [0x32, 0x40, 4, 5, 6, 7, 3, 0x33, 0x41, 0x20]
    else:
        first = [0, 1, 0x20, 0x26]
    anyb = list(range(0, 0x20))
    b0 = rng.choice(first)
    f04 = ctx.r32(req + 4)
    step = ctx.r32(req + 8) & 0xFFFF
    est = step                                         # the step height this floor byte leads to (as the original computes it)
    if (h14 == 0x500 or 0x100 <= h14 <= 0x102) and b0 in (0xF, 0x4F, 0x8F, 0xCF):
        est = step * 3 + 0x55
    elif (h14 == 0x500 or 0x100 <= h14 <= 0x102) and (b0 & 0x3F) in (4, 5, 7, 8, 0xE):
        est = step * 2
    elif h14 in (0x800, 0x900) and b0 in (4, 5):
        est = 0x200
    est &= 0xFFFF

    def floor_byte(m):
        m.nb = getattr(m, 'nb', 0) + 1
        b = b0 if m.nb == 1 else m.rng.choice(anyb)
        return b | (m.rng.getrandbits(8) << 8 if m.rng.random() < 0.3 else 0)
    ctx.rets['func_80033864'] = floor_byte
    free = rng.random() < 0.3                         # a low floor and no ceiling: the step / byte checks decide
    near = [(f04 + v + d) & 0xFFFFFFFF for v in (est, est, step, 0x200, 0) for d in (-1, 0, 1)]
    floors = [(f04 - 5000) & 0xFFFFFFFF] if free else near
    ceils = [0, 0, -5 & 0xFFFFFFFF] if free else [0x8000, 1, 0x100, 0x300, (f04 + ctx.r32(req)) & 0xFFFFFFFF, (f04 + ctx.r32(req) + 1) & 0xFFFFFFFF, (f04 + ctx.r32(req) - 1) & 0xFFFFFFFF]
    ctx.rets['func_800338DC'] = lambda m: m.rng.choice(floors)
    ctx.rets['func_80090994'] = lambda m: m.rng.choice([0, 0x80, -0x80 & 0xFFFFFFFF, m.rng.choice(floors)])
    ctx.rets['func_80033B94'] = lambda m: m.rng.choice(ceils)
    ctx.rets['func_80033758'] = lambda m: 0 if m.rng.random() < 0.4 else 0x800791D8
    hits = rng.random() < 0.2
    ctx.rets['func_800C9730'] = lambda m: m.rng.choice([0, 0, 0, owner, 0x80100500, 0x80100600]) if hits else m.rng.choice([0, owner])
    ctx.args[0], ctx.args[1], ctx.args[2] = req, rec if rng.random() > 0.08 else 0, out


def _actor(ctx, small=True):
    rng = ctx.rng
    a = ctx.hscratch(0x98)
    for off in range(0, 0x98, 4):
        ctx.w32(a + off, rng.getrandbits(32) if not small else rng.choice([0, 1, 0x100, rng.getrandbits(16), rng.getrandbits(32)]))
    return a


def _req(ctx):
    rng = ctx.rng
    r = ctx.hscratch(0x28)
    for off in range(0, 0x28, 4):
        ctx.w32(r + off, rng.getrandbits(32))
    ctx.w16(r + 0x10, rng.choice([0, 1, 0x40, 0xFFFF, rng.getrandbits(16)]))
    return r


def _free_rets(ctx):
    ctx.rets['func_8008FF0C'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 0x10001, 2])
    ctx.rets['func_800337C8'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100040
    ctx.rets['func_8009053C'] = lambda m: 0 if m.rng.random() < 0.3 else 0x80100080


def edge_scan(ctx):
    """func_800905CC / func_800906C4(req, x, z, dir, out): coordinates inside / at the edge of 512 unit blocks, dir 0 / 1 / 0x10000."""
    rng = ctx.rng
    _free_rets(ctx)
    pos = lambda: rng.choice([0, 0x1FF, 0x200, 0x1FFF, rng.getrandbits(15), -1 & 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.args[0] = _req(ctx)
    ctx.args[1], ctx.args[2] = pos(), pos()
    ctx.args[3] = rng.choice([0, 1, 0x10000, 0x10001, rng.getrandbits(32)])
    ctx.args[4] = ctx.hscratch(0x20)


def move_check(ctx):
    """func_8009091C(req, actor, out): the block lookup sometimes fails, func_8008FF0C blocks or not."""
    _free_rets(ctx)
    ctx.args[0], ctx.args[1] = _req(ctx), _actor(ctx)
    out = ctx.hscratch(0x20)
    for off in range(0, 0x20, 4):
        ctx.w32(out + off, ctx.rng.getrandbits(32))
    ctx.args[2] = out


def actor_move(ctx):
    """func_80090DE8 / MoveActorSimpleNonRotNonCollide(req, actor, out, flag)."""
    rng = ctx.rng
    _free_rets(ctx)
    ctx.rets['func_8009091C'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.args[0], ctx.args[1] = _req(ctx), _actor(ctx)
    ctx.args[2] = ctx.hscratch(0x20)
    if len(ctx.args) > 3:
        ctx.args[3] = rng.choice([0, 1, 0x10000, rng.getrandbits(32)])


def move_collide(ctx):
    """func_80091F50(owner, actor, unused, out)."""
    _free_rets(ctx)
    ctx.rets['func_80090DE8'] = lambda m: m.rng.getrandbits(16)
    ctx.args[0], ctx.args[1] = ctx.rng.choice([0, 0x80100100, ctx.rng.getrandbits(32)]), _actor(ctx)
    out = ctx.hscratch(0x20)
    ctx.w16(out, ctx.rng.getrandbits(16))
    ctx.args[3] = out


def probe(ctx, arg_int=False):
    """func_80092480 / func_80092544(out, actor, a, b): positions as Vec3 records."""
    rng = ctx.rng
    _free_rets(ctx)
    ctx.rets['func_8008FF0C'] = lambda m: m.rng.choice([0, 0, 1, 0x10000, 2])
    out = ctx.hscratch(0x20)
    a = _actor(ctx)
    p1, p2 = ctx.hscratch(0x10), ctx.hscratch(0x10)
    for p in (p1, p2):
        for off in (0, 4, 8):
            ctx.w32(p + off, rng.getrandbits(32))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = out, a, p1, p2
    if arg_int:
        ctx.args[3] = rng.choice([0, 1, rng.getrandbits(32)])


def stick(ctx):
    """func_80092760(actor): pad masks / axes around the dead zone limits 0x50 / 0xB0, actor flag 4, kind byte 0x21."""
    rng = ctx.rng
    a = _actor(ctx)
    d = ctx.hscratch(0x30)
    ctx.w8(d + 0x21, rng.choice([0, 1, 0x40, 0xFF, rng.getrandbits(8)]))
    ctx.w32(a + 0x64, d)
    ctx.w32(a + 0x58, rng.choice([0, 4, rng.getrandbits(32)]))
    held = rng.choice([0xFFFF, rng.getrandbits(16)])
    ctx.w16(ctx.sym['D_80082B46'], held)
    for n in ('D_80082B64', 'D_80082B66', 'D_80082B5E'):
        ctx.w16(ctx.sym[n], rng.choice([0xFFFF, 0, rng.getrandbits(16), 1]))
    axis = lambda: rng.choice([0x50, 0x4F, 0xB0, 0xB1, 0x80, 0x80, 0x80, 0, 0xFF, rng.getrandbits(8), 0x51, 0xAF, 0x30, 0x2F, 0x31, 0x20])
    ctx.w8(ctx.sym['D_80082B51'], axis())
    ctx.w8(ctx.sym['D_80082B4F'], axis())
    ctx.args[0] = a


def actor_init(ctx):
    """func_8009291C(actor): a random actor block."""
    ctx.args[0] = _actor(ctx)


def _slot(ctx, flags_choices):
    rng = ctx.rng
    sl = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(sl + off, rng.getrandbits(32))
    ctx.w16(sl + 0x36, rng.choice(flags_choices) | rng.choice([0, 0, 1, 0x34]))
    return sl


def two_step(ctx):
    """func_800907BC(req, from, to, ref, out): zero / small / negative distances."""
    rng = ctx.rng
    ctx.rets['func_800905CC'] = lambda m: m.rng.getrandbits(32)
    ctx.rets['func_800906C4'] = lambda m: m.rng.getrandbits(32)
    d = lambda: rng.choice([0, 0, 1, -1, 3, -3, 0x200, -0x200, rng.randrange(-5000, 5000), rng.getrandbits(32)]) & 0xFFFFFFFF
    p0, p1, ref = ctx.hscratch(0x10), ctx.hscratch(0x10), ctx.hscratch(0x10)
    for off in (0, 4, 8):
        ctx.w32(p0 + off, rng.getrandbits(32))
        ctx.w32(ref + off, rng.getrandbits(32))
    ctx.w32(p1, (ctx.r32(p0) + d()) & 0xFFFFFFFF)
    ctx.w32(p1 + 4, rng.getrandbits(32))
    ctx.w32(p1 + 8, (ctx.r32(p0 + 8) + d()) & 0xFFFFFFFF)
    out = ctx.hscratch(0x20)
    ctx.w16(out, rng.getrandbits(16))
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3], ctx.args[4] = _req(ctx), p0, p1, ref, out


def slot_move(ctx):
    """func_800913C8(slot, actor, out): slot classes 0x400 / 0x1000 / others."""
    _free_rets(ctx)
    ctx.rets['func_80090DE8'] = lambda m: m.rng.getrandbits(16)
    ctx.args[0] = _slot(ctx, [0x400, 0x1000, 0x100, 0x500, 0x300, 0x1100])
    ctx.args[1] = _actor(ctx)
    out = ctx.hscratch(0x20)
    ctx.w16(out, ctx.rng.getrandbits(16))
    ctx.args[2] = out


def slot_active(ctx):
    """func_800916F8(slot): classes 0x500 / 0x100, the object's flag word bit 0x40000."""
    rng = ctx.rng
    ctx.rets['func_800C8834'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.rets['func_8009AFD8'] = lambda m: m.rng.choice([0, 1, 2, 0x10001])
    sl = _slot(ctx, [0x500, 0x100, 0x300, 0x400, 0x600, 0x101])
    obj = _actor(ctx)
    ctx.w32(obj + 0x58, rng.choice([0, 0x40000, 0x20000, 0x80000, rng.getrandbits(32)]))
    ctx.w32(sl + 0x38, obj)
    ctx.args[0] = sl


def _vec(ctx, lo=-3000, hi=3000):
    rng = ctx.rng
    v = ctx.hscratch(0x10)
    for off in (0, 4, 8):
        ctx.w32(v + off, rng.randrange(lo, hi) & 0xFFFFFFFF)
    return v


def _hitobj(ctx):
    """A HitObj: model pointer (width at 0x1C, height at 0x1E) and three hit points."""
    rng = ctx.rng
    o = ctx.hscratch(0x100)
    for off in range(0, 0x100, 4):
        ctx.w32(o + off, rng.getrandbits(32))
    model = ctx.hscratch(0x40)
    ctx.w16(model + 0x1C, rng.choice([0, 0x40, 0x7FFF, 0x8000, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(model + 0x1E, rng.choice([0, 0x40, 100, 0x7FFF, 0x8000, rng.getrandbits(16)]))
    ctx.w32(o + 0x34, model)
    return o, model


def _chain(ctx, first, nxt, slots):
    """func_80050740 / func_80050758 walk `slots` (per machine) and then return 0."""
    def f(m):
        m.li = 0
        return slots[0] if slots else 0

    def n(m):
        m.li = getattr(m, 'li', 0) + 1
        return slots[m.li] if m.li < len(slots) else 0
    ctx.rets[first] = f
    ctx.rets[nxt] = n


def hit_ball(ctx):
    """func_80091500(a, b, unused, c, d, pos, out): heights around the model height, the distance limit 0x1E00."""
    rng = ctx.rng
    a, model = _hitobj(ctx)
    b, c, pos = _vec(ctx), _vec(ctx), _vec(ctx)
    mh = ctx.r32(model + 0x1C) >> 16
    mh = mh - 0x10000 if mh & 0x8000 else mh
    by = rng.randrange(-2000, 2000)
    ctx.w32(b + 4, by & 0xFFFFFFFF)
    ctx.w32(c + 4, (by + mh + rng.choice([0, 1, -1, 5, -5, 100, -100])) & 0xFFFFFFFF)
    d = rng.choice([0, 1, 100, 0x400, -1 & 0xFFFFFFFF, rng.randrange(-300, 300) & 0xFFFFFFFF])
    ctx.rets['func_800C2E30'] = lambda m: m.rng.choice([0, 0x1E00, 0x1E01, 0x1DFF, 0x7FFFFFFF, 0x80000000, m.rng.randrange(0, 0x3000)])
    ctx.rets['SquareRoot0'] = lambda m: m.rng.randrange(0, 5000)
    out = ctx.hscratch(0x10)
    ctx.args[:7] = [a, b, 0, c, d, pos, out]


def hit_list(ctx):
    """func_8009178C(a, b, owner): the active list D_800D2AAC and the scene object D_800D26F8[0]."""
    rng = ctx.rng
    a, _ = _hitobj(ctx)
    b = _vec(ctx)
    owner = _slot(ctx, [0x500])
    ctx.w16(owner + 0x32, rng.choice([0x1F, 0x1F, 0, 5, 0x1E]))
    slots = []
    for _ in range(rng.choice([0, 1, 2, 3])):
        sl = _slot(ctx, [0x500, 0x500, 0x100, 0x900, 0x400])
        obj = ctx.hscratch(0x60)
        ctx.w32(sl + 0x38, obj)
        slots.append(sl)
    _chain(ctx, 'func_80050740', 'func_80050758', slots)
    scene = 0
    if rng.random() < 0.8:
        scene = ctx.hscratch(0x40)
        obj = ctx.hscratch(0x60)
        ctx.w32(obj + 0x4C, rng.choice([0, 0, 1, 0x80100000]))
        ctx.w32(scene + 0x38, obj)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w32(ctx.sym['D_800D2AAC'], 0x80100200)
    ctx.rets['func_800916F8'] = lambda m: m.rng.choice([0, 1, 0x10000, 0x10001])
    ctx.args[:3] = [a, b, owner]


def push_out(ctx):
    """func_80091AA8(c, d, pos, out): the list D_800D2ABC with slots of class 0x900 (some in state 0x1F)."""
    rng = ctx.rng
    slots = []
    for _ in range(rng.choice([0, 1, 2, 3])):
        sl = _slot(ctx, [0x900, 0x900, 0x500, 0x100])
        ctx.w16(sl + 0x32, rng.choice([0x1F, 0, 3]))
        obj, _m = _hitobj(ctx)
        ctx.w32(sl + 0x38, obj)
        slots.append(sl)
    _chain(ctx, 'func_80050740', 'func_80050758', slots)
    ctx.w32(ctx.sym['D_800D2ABC'], 0x80100400)
    pos = _vec(ctx)
    c = _vec(ctx)
    out = _vec(ctx)
    ctx.args[:4] = [c, rng.choice([0, 1, 0x400, rng.randrange(-300, 300) & 0xFFFFFFFF]), pos, out]


def _near(base, extra=()):
    return [(base + k) & 0xFFFFFFFF for k in (-300, -100, -2, -1, 0, 1, 2, 100, 300, 1000, -1000)] + list(extra)


def _move_rets(ctx, y):
    """Stub results of the move functions: ground / ceiling heights near the actor's height y."""
    ctx.rets['func_80033ACC'] = lambda m: m.rng.choice(_near(y))
    ctx.rets['func_80033B94'] = lambda m: m.rng.choice(_near(y, [0x8000]))
    ctx.rets['func_80034F74'] = lambda m: m.rng.choice([0, 1, 0x10001, 2])
    ctx.rets['func_80090994'] = lambda m: m.rng.choice(_near(y))
    ctx.rets['func_80091A40'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['func_800916F8'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['func_80091AA8'] = lambda m: m.rng.choice([0, 1, 2, 0x10001])


def actor_move_full(ctx):
    """Actor_MoveActor(req, actor, out, flag): speeds of different sizes, the request kind 0x500 or not, the scene flag word."""
    rng = ctx.rng
    a = _actor(ctx)
    y = rng.randrange(-500, 500)
    ctx.w32(a + 4, y & 0xFFFFFFFF)
    for off in (0x10, 0x18, 0x1A, 0x1C, 0x20, 0x22, 0x24):
        ctx.w16(a + off, rng.choice([0, 1, 0x100, 0x200, 0x201, 0x400, 0x7FFF, 0x8000, 0xFE00, 0xFFFF, rng.getrandbits(16)]))
    ctx.w32(a + 0x30, rng.choice([0, 0x80100000]))
    req = _req(ctx)
    ctx.w32(req, rng.choice([0, 1, 0x100, 0x7FFF, rng.randrange(-400, 400) & 0xFFFFFFFF]))
    ctx.w16(req + 0x14, rng.choice([0x500, 0x500, 0x100, 0x300, 0]))
    scene = ctx.hscratch(0x40)
    obj = ctx.hscratch(0x60)
    ctx.w32(obj + 0x58, rng.choice([0, 2, 1, 3, rng.getrandbits(32)]))
    ctx.w32(scene + 0x38, obj)
    ctx.w32(ctx.sym['D_800D26F8'], scene)
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 1, rng.getrandbits(8)]))
    _move_rets(ctx, y)
    out = ctx.hscratch(0x20)
    ctx.args[:4] = [req, a, out, rng.choice([0, 1, 0x10000, rng.getrandbits(32)])]


def _player_obj(ctx):
    """A player object: kind index at 0x42, flag word 0x58, kind record at 0x64, models at 0x34 / 0x3C."""
    rng = ctx.rng
    p = ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(p + off, rng.getrandbits(32))
    flags = rng.choice([0, 1, 2, 3, 0x400, 0x8000000, 0x8000400, 0x100000, 0x8000, 0x200, 0x40000, 0x4000400, rng.getrandbits(32)])
    ctx.w32(p + 0x58, flags)
    d = ctx.hscratch(0x60)
    ctx.w8(d + 0x21, rng.getrandbits(8))
    ctx.w32(p + 0x64, d)
    for off in (0x34, 0x3C):
        mdl = ctx.hscratch(0x40)
        for o in range(0, 0x40, 4):
            ctx.w32(mdl + o, rng.getrandbits(32))
        ctx.w32(p + off, mdl)
    ctx.w16(p + 0x46, rng.choice([0, 0x14, 0x15, 0x16, rng.getrandbits(16)]))
    return p


def _slot_with_obj(ctx):
    sl = _slot(ctx, [0x500])
    obj = ctx.hscratch(0x80)
    for off in range(0, 0x80, 4):
        ctx.w32(obj + off, ctx.rng.getrandbits(32))
    ctx.w32(sl + 0x38, obj)
    return sl


def player_move(ctx):
    """Actor_MovePlayerActor(slot, actor, player, out)."""
    rng = ctx.rng
    a = _actor(ctx)
    ctx.w32(a + 4, rng.randrange(-500, 500) & 0xFFFFFFFF)
    p = _player_obj(ctx)
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.w32(ctx.sym['D_800D2AAC'], 0x80100200)
    other = _slot_with_obj(ctx)
    ctx.rets['func_800CA34C'] = lambda m: 0 if m.rng.random() < 0.4 else other
    ctx.rets['func_800C85B4'] = lambda m: m.rng.choice([0, 0, 1, 0x10000])
    ctx.rets['func_800C2D54'] = lambda m: m.rng.choice([0, 5, 100, 1000, m.rng.randrange(0, 3000)])
    ctx.rets['func_8009100C'] = lambda m: m.rng.randrange(-500, 500) & 0xFFFFFFFF
    ctx.rets['func_800344E4'] = lambda m: m.rng.choice([0, 1, -1, 5, -5, 0x7FFF, 0x8000, 0x18000]) & 0xFFFFFFFF
    ctx.rets['func_800916F8'] = lambda m: m.rng.choice([0, 1])
    ctx.args[:4] = [_slot_with_obj(ctx), a, p, ctx.hscratch(0x20)]


def points_test(ctx):
    """func_80091CD0(self, target, owner, out): nine points in a few map cells; the move test stops at the n-th call."""
    import struct
    rng = ctx.rng
    o, model = _hitobj(ctx)
    cells = set()
    for i in range(9):
        cx, cz = rng.randrange(0, 3), rng.randrange(0, 3)
        x = (cx << 15) | rng.getrandbits(15)
        z = (cz << 15) | rng.getrandbits(15)
        ctx.w32(o + 0x48 + 0x10 * i, x)
        ctx.w32(o + 0x4C + 0x10 * i, rng.randrange(-300, 300) & 0xFFFFFFFF)
        ctx.w32(o + 0x50 + 0x10 * i, z)
        cells.add(cx + (cz << 7))
    for c in cells:
        ctx.w32(0x80010000 + 4 * c, rng.choice([0xF, 0, 3, 0x1F, rng.getrandbits(32)]))
    t = _actor(ctx)
    mobj = ctx.hscratch(0x240)
    ctx.w16(mobj + 0x218, rng.choice([0, 1, 4, 0x40]))
    ctx.w32(mobj + 0x22C, 0x80100000 + rng.getrandbits(12) * 8)
    ctx.w32(t + 0x2C, mobj)
    ctx.w32(t + 0x30, rng.choice([0, 0x80100000]))
    out = ctx.hscratch(0x20)
    stop = rng.choice([0, 1, 2, 5, 20])
    kind = rng.choice([1, 2, 4])

    def blocked(m):
        m.nc = getattr(m, 'nc', 0) + 1
        if stop and m.nc == stop:
            m.uc.mem_write(out & 0x1fffffff, struct.pack('<H', kind))
        return m.rng.getrandbits(8)
    ctx.rets['func_8008FF0C'] = blocked
    ctx.rets['func_80033864'] = lambda m: m.rng.choice([0, 4, 5, 6, 3, 0x24, 0x25, 0xFF])
    ctx.args[:4] = [o, t, 0x80100100, out]


def player_move2(ctx):
    """func_80092024(slot, actor, player, out)."""
    rng = ctx.rng
    a = _actor(ctx)
    y = rng.randrange(-500, 500)
    ctx.w32(a + 4, y & 0xFFFFFFFF)
    for off in (0x1A, 0x20, 0x22, 0x24):
        ctx.w16(a + off, rng.choice([0, 1, 0x7F, 0xFF80, 0xFF81, 0xFFE7, 0xFFFF, 0xFF9A, 0xFF99, 0xFF9B, rng.getrandbits(16)]))
    ctx.w32(a + 0x30, rng.choice([0, 0x80100000]))
    p = _player_obj(ctx)
    other = _slot_with_obj(ctx)
    other2 = _slot_with_obj(ctx)
    ctx.rets['func_800CA34C'] = lambda m: 0 if m.rng.random() < 0.4 else other
    ctx.rets['func_800CA48C'] = lambda m: 0 if m.rng.random() < 0.4 else other2
    ctx.rets['func_800C88F8'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['func_800C0F6C'] = lambda m: m.rng.choice([0, 100, 400, 1000, m.rng.randrange(0, 2000)])
    ctx.rets['func_800C2D54'] = lambda m: m.rng.choice([0, 5, 100, 1000, m.rng.randrange(0, 3000)])
    ctx.rets['func_8009100C'] = lambda m: m.rng.randrange(-500, 500) & 0xFFFFFFFF
    ctx.rets['func_800344E4'] = lambda m: m.rng.choice([0, 1, -1, 5, -5, 0x7FFF, 0x8000]) & 0xFFFFFFFF
    ctx.rets['func_8004F924'] = lambda m: m.rng.choice([0, 31, 62, 1, 30, 32, 0x1F1F, m.rng.getrandbits(16)])
    ctx.rets['func_80033ACC'] = lambda m: m.rng.choice(_near(y))
    ctx.rets['func_80033B94'] = lambda m: m.rng.choice(_near(y))
    ctx.w32(ctx.sym['D_800D2AA8'], 0x80100300)
    ctx.args[:4] = [_slot_with_obj(ctx), a, p, ctx.hscratch(0x20)]


def point_hit(ctx):
    """func_800919E8(c, slot): slot state 0x1F or not, func_80091500 (NATIVE) depth."""
    rng = ctx.rng
    sl = _slot_with_obj(ctx)
    ctx.w16(sl + 0x32, rng.choice([0x1F, 0x1F, 0, 5]))
    ctx.args[:2] = [_vec(ctx), sl]


def camera_setup(ctx):
    """func_800A7290: two slot allocations (each may fail), the slot requests are handed to func_800A71F8 and stored in
    D_800D2AD4[0] / D_800D2AD0; the slot list pointer D_800D2AA8[0] is random."""
    rng = ctx.rng
    slots = []
    for _ in range(2):
        s = ctx.hscratch(0x40)
        ctx.w32(s + 0x38, ctx.hscratch(0x90))
        slots.append(s)
    fail = rng.choice([None, None, None, 0, 1])
    def alloc(m):
        i = getattr(m, 'slot_i', 0)
        m.slot_i = i + 1
        return 0 if i == fail else slots[i % 2]
    ctx.rets['func_80050364'] = alloc
    ctx.w32(ctx.sym['D_800D2AA8'], ctx.hscratch(0x20))
    ctx.w32(ctx.sym['D_800D2AD0'], rng.getrandbits(32))
    ctx.w32(ctx.sym['D_800D2AD4'], rng.getrandbits(32))


SETUPS = {
    'func_800919E8': point_hit,
    'Actor_MoveActor': actor_move_full,
    'Actor_MovePlayerActor': player_move,
    'func_80091CD0': points_test,
    'func_80092024': player_move2,
    'func_80091500': hit_ball,
    'func_8009178C': hit_list,
    'func_80091AA8': push_out,
    'func_800907BC': two_step,
    'func_800913C8': slot_move,
    'func_800916F8': slot_active,
    'func_800905CC': edge_scan,
    'func_800906C4': edge_scan,
    'func_8009091C': move_check,
    'func_80090DE8': actor_move,
    'MoveActorSimpleNonRotNonCollide': actor_move,
    'func_80091F50': move_collide,
    'func_80092480': probe,
    'func_80092544': lambda ctx: probe(ctx, True),
    'func_80092760': stick,
    'func_8009291C': actor_init,
    'func_8008FF0C': move_test,
    'func_800A5B0C': main_loop,
    'func_800A557C': frame,
    'func_800A4880': level_change,
    'func_800A4EF8': game_setup,
    'func_800A53D4': pause,
    'func_800A4634': scene_end,
    'func_800A4538': intro,
    'func_800A524C': level_end,
    'func_800A5AE4': state_c,
    'func_800A4404': movie_play,
    'func_800926A0': actor_kind,
    'func_80090994': model_height,
    'func_80091A40': same_cell,
    'func_80090448': cell_lookup,
    'func_80091E60': edge_push,
    'func_800A7290': camera_setup,
}
