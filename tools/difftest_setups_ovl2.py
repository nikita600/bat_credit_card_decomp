"""difftest setups for src/reimpl/ovl2/*.c (OVERLAY2, the game overlay), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""

STACK_ARGS = {'MoveActorSimpleNonRotNonCollide': {0: 0x24}, 'func_80031F40': {1: 0}}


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


SETUPS = {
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
}
