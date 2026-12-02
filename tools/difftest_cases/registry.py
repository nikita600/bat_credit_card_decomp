"""Per-function test setup for tools/difftest.py.

A setup receives a Ctx (see difftest.py) after the random memory and the arguments have been made and
may overwrite them, to reach states that purely random data practically never produces (valid structures,
small counters, function pointers). Use symbol names from config/symbols/symbol_addrs.txt via ctx.sym[name].
"""


def menus_depth(ctx):
    """Menu stack depth near the limits: -2..8 (valid range is 0..5)."""
    ctx.w16(ctx.sym['MenuDepth'], ctx.rng.choice([-2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8]))


def overlay_load(ctx):
    """OverlayDesc objects for LoadOverlay: the argument, and the currently active overlay (or none)."""
    rng = ctx.rng

    def make_desc(ident, request):
        d = ctx.scratch(0x14)
        ctx.w32(d + 0, rng.getrandbits(32))      # load address
        ctx.w32(d + 4, request)
        ctx.w32(d + 8, ctx.cb('OverlayFn'))      # init
        ctx.w32(d + 12, ctx.cb('OverlayFn'))     # exit
        ctx.w16(d + 16, ident)
        return d

    def make_request():
        r = ctx.scratch(0x14)
        ctx.w16(r + 16, rng.getrandbits(16))
        return r

    ident = rng.choice([0, 1, 2, 5, 0x7fff, -1])
    new = make_desc(ident, make_request())
    ctx.args[0] = new
    if rng.random() < 0.3:
        ctx.w32(ctx.sym['CurrentOverlay'], 0)
    else:
        same = rng.random() < 0.4
        cur = make_desc(ident if same else rng.choice([3, 4, 6, 9, 0x1234]), make_request())
        ctx.w32(ctx.sym['CurrentOverlay'], cur)


def message_clear(ctx):
    """ClearMessage: the id is the current message, the 0xFE wildcard, or something else."""
    rng = ctx.rng
    cur = rng.choice([-1, 0, 3, 7, 0xFE, 0xFF, rng.getrandbits(16) - 0x8000])
    ctx.w16(ctx.sym['ActiveMessageId'], cur)
    ctx.args[0] = rng.choice([cur & 0xFFFF, cur & 0xFFFF, 0xFE, 0xFE, 1, rng.getrandbits(16)])
    if rng.random() < 0.3:
        ctx.args[0] |= rng.getrandbits(16) << 16      # only the low 16 bits count


def message_set(ctx):
    """ShowMessageFor: message ids 0xFF, 0..7 (with usage counters 0, 1, 2, 0xFE, 0xFF) and >= 8."""
    rng = ctx.rng
    base = ctx.sym['MessageShowCounts']
    for i in range(8):
        ctx.w8(base + i, rng.choice([0, 1, 2, 0xFE, 0xFF]))
    ident = rng.choice([0xFF, 0xFF, 0, 1, 2, 3, 4, 5, 6, 7, 7, 8, 9, 20, rng.getrandbits(16)])
    ctx.args[0] = ident | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def fileio_handler(ctx):
    """A slot object with a request record behind it; the slot allocator sometimes fails."""
    slot = ctx.scratch(0x40)
    req = ctx.scratch(0x20)
    ctx.w32(slot + 0x38, req)
    ctx.rets['AllocFileSlot'] = lambda m: 0 if m.rng.random() < 0.2 else slot


def iff_setup(ctx):
    """An IFF stream in memory, a table of chunk definitions and handler results."""
    rng = ctx.rng
    ids = [b'ABCD', b'ABXD', b'XYZW', b'QRST', b'FOOO', b'BARZ']
    names = [b'ABCD', b'A??D', b'XYZW', b'FOOO', b'BAR?', b'????']
    chosen = rng.sample(names, rng.randrange(0, 5))
    table = ctx.scratch(8 * (len(chosen) + 1))
    for i, n in enumerate(chosen):
        sa = ctx.scratch(8)
        ctx.wbytes(sa, n + bytes([0]))
        ctx.w32(table + 8 * i, sa)
        ctx.w32(table + 8 * i + 4, ctx.cb('IffHandler'))
    ctx.w32(table + 8 * len(chosen), 0)
    ctx.w32(table + 8 * len(chosen) + 4, 0)

    chunks = b''
    for _ in range(rng.randrange(0, 6)):
        data = bytes(rng.getrandbits(8) for _ in range(rng.randrange(0, 10)))
        chunks += rng.choice(ids) + len(data).to_bytes(4, 'big') + data + (bytes([0]) if len(data) & 1 else b'')
    form_size = 4 + len(chunks)
    if rng.random() < 0.25:
        form_size += rng.randrange(-6, 7)
    magic = b'FORM' if rng.random() > 0.15 else b'FORX'
    stream = magic + (form_size & 0xffffffff).to_bytes(4, 'big') + b'ILBM' + chunks + bytes(16)
    base = ctx.scratch(len(stream))
    ctx.wbytes(base, stream)
    ctx.args[0] = base
    ctx.args[1] = table
    ctx.rets['IffHandler'] = lambda m: m.rng.choice([0, 0, 0, 0, 0x10000, 1, 0xffff, 0x7fff0000])


def strings_func(ctx):
    """Globals of strings.c that live in the initialised data area."""
    rng = ctx.rng
    ctx.w16(ctx.sym['CurrentMessageId'], rng.getrandbits(16))
    ctx.w16(ctx.sym['MessageGenSerial'], rng.getrandbits(16))
    ctx.w32(ctx.sym['TextStringTable'], rng.getrandbits(32))


def mcd_setup_entry(ctx):
    ctx.w16(ctx.sym['AssetDebugFlags'], ctx.rng.getrandbits(16))


def sfx_handler(ctx):
    rng = ctx.rng
    s = ctx.scratch(8)
    ctx.wbytes(s, b'S' + str(rng.randrange(0, 1000)).encode() + bytes([0]))
    ctx.args[1] = s
    idx = ctx.scratch(4)
    ctx.w16(idx, rng.choice([0, 1, 2, 3, 5, 9, 15]))
    ctx.args[3] = idx
    ctx.rets['LoadSoundBank'] = lambda m: m.rng.choice([0xffffffff, 0, 1, 7, 0x1234, 0x7fffffff])


def sfx_alloc(ctx):
    ctx.w32(ctx.sym['SfxHandles'] + 8, ctx.rng.choice([0xffffffff, 0xffffffff, 0, 5]))
    ctx.rets['SpuMalloc'] = lambda m: m.rng.choice([0xffffffff, 0, 0x1000, 0x12345678])


def sfx_setup(ctx):
    rng = ctx.rng
    ctx.args[2] = rng.choice([0, 1, 2, 3, 4, 7, 0xffff, 0x10002, 0x20003])
    ctx.args[0] = rng.choice([0, 1, 5, 17, 100, 255])
    for i in range(8):
        ctx.w32(ctx.sym['SfxHandles'] + 4 * i, rng.choice([0xffffffff, 0xffffffff, 0, 7, 0x1234]))
    ctx.w16(ctx.sym['SfxFlags'], rng.getrandbits(16))


def _poke(m, addr, fmt, val):
    import struct
    m.uc.mem_write(addr & 0x1fffffff, struct.pack(fmt, val & (0xffff if fmt == '<H' else 0xffffffff)))


def main_scene_wait(ctx):
    """FinishSceneSetup: the scene object (sometimes missing) whose progress counter the wait loop watches."""
    import struct
    rng = ctx.rng
    ptr = 0 if rng.random() < 0.12 else ctx.scratch(0x40)
    ctx.w32(ctx.sym['CurrentScene'], ptr)
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    if ptr:
        ctx.w16(ptr + 0x32, rng.choice([0, 1, 3, 4, 5, 6, 0xffff]))
        ctx.w32(ptr + 0x38, rng.getrandbits(32))

        # RunSlotList is a NATIVE stub (its rets hook is not used): the loader's progress is set at the N-th call
        ctx.rets['@list_poke'] = (rng.choice([1, 2, 3, 7]), ptr + 0x32, struct.pack('<H', rng.choice([5, 6, 0xffff])))


def main_loop(ctx):
    """MainLoop: VSync and the overlay entry points change GameState the way the game would, so that
    every state class and the inner checks (7, 8, 0x11) are reached, and the loop finally sees state 1."""
    rng = ctx.rng
    state = ctx.sym['GameState']
    ctx.w32(ctx.sym['GameFlags'], rng.getrandbits(32))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 1, 2]))
    ctx.w16(ctx.sym['CardStatusScreenDone'], rng.choice([0, 0, 1, 0x100]))
    ctx.rets['LoadScreenMessages'] = lambda m: 0 if m.rng.random() < 0.85 else m.rng.choice([1, 0xffffffff])

    def pick(m):
        if m.rng.random() < 0.4:           # sometimes the state set by the loop itself is what the next pass sees
            return 0
        _poke(m, state, '<I', m.rng.choice([1, 1, 1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 0x40, 0xffffffff]))
        return 0

    def late(m):                         # the overlay run may end in the special states
        if m.rng.random() < 0.6:
            _poke(m, state, '<I', m.rng.choice([6, 7, 8, 0x11, 12, 1]))
        return 0
    ctx.rets['VSync'] = pick
    ctx.rets['GameFrameStep'] = late
    ctx.rets['ShutdownLevel'] = late


def draw_buffers(ctx):
    """GetDrawBufferIndex: two draw buffers side by side (the valid case), swapped, or damaged."""
    rng = ctx.rng
    base = ctx.sym['DrawBufferRects']
    w = rng.choice([256, 320, 640])
    x0, y = rng.choice([0, 0, 16, 320]), rng.choice([0, 240, 100])
    x1 = x0 + w
    if rng.random() < 0.5:
        x0, x1 = x1, x0
    rects = [[x0, y, w, 240], [x1, y, w, 240]]
    r = rng.random()
    if r < 0.15: rects[1][1] += rng.choice([1, -1, 240])      # different y
    elif r < 0.30: rects[rng.randrange(2)][0] += rng.choice([1, -1, 7])     # not adjacent
    elif r < 0.35: rects[0][0] = rects[1][0]
    for i, (x, yy, ww, hh) in enumerate(rects):
        for k, v in enumerate((x, yy, ww, hh)):
            ctx.w16(base + 0xB8 * i + 2 * k, v)


def load_screen(ctx):
    """LoadScreenHandler: screen selection state, strings and allocations behind the stubs."""
    rng = ctx.rng
    ctx.args[0] = rng.getrandbits(32) if rng.random() < 0.3 else rng.choice([0, 4, 5, 0xc, 1])
    ctx.args[1] = rng.choice([0, 1, 2, 3, 5, 9, 10, 11, 25, 40, 0xffff])
    # the description of the chosen screen: low byte = number (9, 10 and 99 are the edges of the digit logic)
    ctx.w16(ctx.sym['LoadingScreenInfo'] + 2 * ctx.args[1], rng.choice([0xffff, rng.getrandbits(16), (rng.randrange(16) << 8) | rng.choice([0, 1, 9, 10, 11, 99, 255])]))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 3, 0xff]))
    ctx.w32(ctx.sym['GameState'], rng.choice([0, 6, 11, 12, 13, 14, 17]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.choice([0, 0x4000, 0xffffffff, 0x3fff]))
    ctx.w8(ctx.sym['D_800D28DB'], rng.choice([0, 0x80, 0x81, 0xff]))
    ctx.w16(ctx.sym['LoadScreenFileLow'], rng.choice([0xffff, 0, 3, 9, 10, 11, 25, 99, 0x8000]))
    ctx.w16(ctx.sym['LoadScreenFileHigh'], rng.choice([0xffff, 0, 1, 12, 100]))
    names = [ctx.scratch(16) for _ in range(4)]
    for a in names:
        ctx.wbytes(a, rng.choice([b'', b'A', b'LV01', b'XYZ12345', b'ABCDEFG'])[:7] + b'\x00')
    pool = [ctx.scratch(32) for _ in range(6)]
    ctx.rets['GetCurrentMessageName'] = lambda m: m.rng.choice(names)
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.getrandbits(16)
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.08 else m.rng.choice(pool)
    ctx.rets['LoadSubFile'] = lambda m: 0 if m.rng.random() < 0.9 else 1
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 0x100, 0x20000, 0xffffffff])
    ctx.rets['GetUnpackedSize'] = lambda m: m.rng.choice([0, 0x40, 0x12000])
    ctx.rets['GetDrawBufferIndex'] = lambda m: m.rng.choice([0, 1])


def movie_file(ctx):
    """PlayMovieFile(abortCb, movie, a, b, timeout): the descriptor gets the address of the local file name."""
    if not ctx.args[1]:
        ctx.args[1] = ctx.scratch(0x40)                   # the game never passes no descriptor
    ctx.w16(ctx.args[1], ctx.rng.randrange(0x80))         # a file of AssetTable, not far memory
    ctx.rets['@stack_words'] = [ctx.args[1] + 4]


def movie_play(ctx):
    """PlayMovie: decoder state, timing and the stubs that steer the playback loop."""
    rng = ctx.rng
    st = ctx.sym['CurrentMovieState']
    ctx.w16(st, rng.choice([0, 0, 0, 1, 0xffff]))                 # abort flag
    ctx.w16(st + 4, rng.choice([0, 1, 1, 2, 0xffff]))             # display env shown
    ctx.w16(st + 6, rng.choice([0, 1, 0xffff]))                   # in / out buffer indices
    ctx.w16(st + 8, rng.choice([0, 1, 0xffff]))
    ctx.w16(ctx.sym['MovieStopCode'], rng.choice([0, 1, 5, 0xffff]))
    ctx.args[4] = rng.choice([0, 10, 0xfffffff0, 0x7fffffff, 100, rng.getrandbits(32)])
    ctx.rets['VSync'] = lambda m: m.rng.choice([0, 5, 50, 1000, 0xfffffff0, m.rng.getrandbits(32)])
    ctx.rets['CdSearchFile'] = lambda m: 0 if m.rng.random() < 0.15 else 1
    ctx.rets['StartMovieRead'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice([1, 0x10000, 0x10001])
    ctx.rets['GetNextMovieFrame'] = lambda m: 0 if m.rng.random() < 0.35 else 1
    ctx.rets['ReturnTwoCallback'] = lambda m: m.rng.choice([0, 0, 0, 1, 2, 3, 0x10000])


def display_init(ctx):
    """InitDoubleBuffer: the buffer allocator (AllocOrderingTable) hands out descriptors, sometimes nothing."""
    rng = ctx.rng
    pool = []
    for _ in range(6):
        a = ctx.scratch(0x14)
        for k in range(5):
            ctx.w32(a + 4 * k, rng.getrandbits(32))
        pool.append(a)
    ctx.rets['AllocOrderingTable'] = lambda m: 0 if m.rng.random() < 0.12 else m.rng.choice(pool)


def screen_fx(ctx):
    """UpdateScreenEffect: effect object near its limits, level selection and the stack depth edges."""
    import struct
    rng = ctx.rng
    fx = ctx.scratch(0x40)
    ctx.args[0] = fx
    noise = ctx.scratch(0x20)
    for k in range(4): ctx.w32(noise + 4 * k, rng.getrandbits(32))
    ctx.w32(fx + 0x38, noise)
    scene, level = ctx.scratch(0x40), ctx.scratch(0x40)
    ctx.w32(ctx.sym['CurrentScene'], scene)
    ctx.w32(scene + 0x38, level)
    ctx.w16(level + 0x28, rng.getrandbits(16))
    idx = rng.choice([0, 1, 3, 5, 12, 255])
    fixed = rng.choice([0x12, 0x12, 0, 5])
    ctx.w8(ctx.sym['CurrentLevelNumber'], fixed)
    ctx.w16(ctx.sym['GradientEffectFlags'], rng.getrandbits(16))
    ctx.rets['MapCellTypeToByte'] = lambda m: idx
    limit = struct.unpack_from('<H', ctx.ram, ctx.sym['LevelValueLimits'] - 0x80000000 + 2 * (3 if fixed == 0x12 else idx))[0]
    state = rng.choice([3, 3, 0x1B, 0x1B, 0x1C, 0x1D, 0, 0x20, 0xffff])
    sp = rng.choice([2, 2, 3, 4, 7, 8, 9, 0, 1]) if state != 3 else rng.choice([0, 1, 5, 6, 7, 8, 10])
    ctx.w16(fx + 0x30, sp)
    ctx.w16(fx + 0x32, state)
    delta = rng.choice([0x23, -0x50, 0x23, -0x50, 5, -5, 0, 1, -1, rng.randrange(-300, 300)])
    value = rng.choice([limit - 1, limit, limit + 1, limit - delta, limit - delta - 1, limit - delta + 1, 0, -1, 100, 0x7fffffff, rng.randrange(-100, 5000)])
    for k in range(8): ctx.w32(fx + 0x0C + 4 * k, rng.randrange(-1000, 5000))
    # the state is 3: two values are pushed first, so the pair read afterwards is (0, 0x28) or what lies below
    if state != 3 and 2 <= sp <= 9:
        ctx.w32(fx + 0x0C + 4 * (sp - 1), delta)
        ctx.w32(fx + 0x0C + 4 * (sp - 2), value)
    elif state == 3 and sp >= 2:
        ctx.w32(fx + 0x0C + 4 * (sp - 1), delta)         # not read: overwritten by the pushes, kept for the in-between cases


def _model_world(ctx, with_entries=True, null_chance=0.15):
    """Model list as the models code sees it: slot table (0x260 bytes), entry pointers and a few entries."""
    rng = ctx.rng
    slots = ctx.scratch(0x260 + 16)
    table = ctx.scratch(4 * 40)
    entries = [ctx.scratch(0x30) for _ in range(6)]
    ctx.w32(ctx.sym['ModelList'] + 4, slots)             # IList.slots (D_8007D48C)
    ctx.w32(ctx.sym['ModelEntryTable'], table)
    ctx.w8(ctx.sym['ModelList'] + 2, rng.choice([5, 40, 255]))   # count
    ctx.w8(ctx.sym['ModelList'] + 3, rng.choice([0, 1, 4]))      # cursor
    for i in range(0x260 + 16):
        ctx.w8(slots + i, rng.choice([0, 0, 1, 2, 3, 4, 5, 6, 7, 20, 39]))
    for i in range(40):
        ptr = 0 if rng.random() < null_chance else rng.choice(entries)
        ctx.w32(table + 4 * i, ptr)
    for e in entries:
        ctx.w8(e, rng.getrandbits(8))
        ctx.w8(e + 1, rng.choice([0, 1, 2, 5, 9, 0xff]))
        ctx.w32(e + 8, rng.choice([0, 0, rng.getrandbits(32)]))
        ctx.w32(e + 0x10, rng.choice([0, 0, rng.getrandbits(32)]))
    return entries


def models_gen(ctx):
    ctx.w16(ctx.sym['ModelGeneration'], ctx.rng.choice([0, 1, 0xfffe, 0xffff, 0x1234]))


def model_handler_2(ctx):
    pass


def model_handler(ctx):
    rng = ctx.rng
    _model_world(ctx)
    hdr = ctx.scratch(0x40)
    ctx.args[0] = hdr
    ctx.args[1] = ctx.scratch(16)
    ctx.wbytes(ctx.args[1], bytes([77, 49, 50, 0]))
    ctx.w16(hdr, rng.choice([0, 1, 5, 0x8003, 0xf0ff, 0x1000]))        # count/flags
    ctx.w16(hdr + 2, rng.choice([0, 1, 3, 0xffff, 0x8000]))             # size (s16)
    ctx.w8(hdr + 4, rng.getrandbits(8))
    ctx.w16(hdr + 0x12, rng.choice([0, 0, 1, 0xffff]))
    ctx.rets['ParseDecimal'] = lambda m: m.rng.choice([0, 1, 2, 5, 0x1f, 0x20, 0x2f, 0x30, 0x25f, 0xffff, 0x10001, 0xfffffffd])
    ctx.rets['GetTexturePageIndex'] = lambda m: m.rng.choice([0, 1, 4, 4, 7])


def model_handler_wrap(ctx):
    ents = _model_world(ctx)
    ctx.rets['ModelChunkHandler'] = lambda m: ents[m.rng.randrange(len(ents))]


def model_setup(ctx):
    rng = ctx.rng
    ents = _model_world(ctx)
    hdr = ctx.scratch(0x40)
    ctx.args[7] = hdr
    ctx.args[0] = rng.choice([0, 1, 5, 0x20, 0x25, 0x2f, 0x30, 0x1f, 0x10000, 0x10020, 7, 0x100])
    ctx.args[1] = rng.getrandbits(16)
    data, verts, arrb = ctx.scratch(0x80), ctx.scratch(0x80), ctx.scratch(0x80)
    ctx.args[2], ctx.args[3], ctx.args[4] = data, verts, arrb
    ctx.args[5] = rng.choice([0, ctx.scratch(0x20)])
    ctx.args[6] = rng.getrandbits(32)
    ctx.w16(hdr, rng.choice([0, 1, 2, 3, 0x8003, 0xf002]))
    ctx.w16(hdr + 2, rng.choice([0, 1, 0x17, 0x18, 0x19, 0xffff, 0x8000]))
    ctx.w8(hdr + 4, rng.getrandbits(8))
    for k in range(6): ctx.w16(hdr + 6 + 2 * k, rng.choice([0, 1, 5, 0xfffc, 0x8000, 0x7fff, rng.getrandbits(16)]))
    for k in range(0, 0x80, 2):
        for base in (verts, arrb): ctx.w16(base + k, rng.choice([0, 1, 3, 4, 7, 0xfffd, 0xfffc, 0x8000, 0x7fff, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 0x40, 0x40, 0xffffffff, 0x3f]))
    pool = ctx.scratch(0x28 * 3)
    ctx.w32(ctx.sym['ModelEntryPool'], rng.choice([0, 0, pool]))
    ctx.w16(ctx.sym['ModelGeneration'], rng.getrandbits(16))
    alloc = ctx.scratch(0x40)
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.1 else alloc
    ctx.rets['GetTexturePageIndex'] = lambda m: m.rng.choice([0, 1, 4, 4, 7])


def model_release(ctx):
    rng = ctx.rng
    _model_world(ctx)
    ctx.args[0] = rng.choice([0, 1, 5, 0x30, 0x25f, 0x10003, 7])
    ctx.w16(ctx.sym['ModelGeneration'], rng.getrandbits(16))


def model_release_all(ctx):
    rng = ctx.rng
    _model_world(ctx, null_chance=0.0)
    ctx.args[0] = rng.choice([0, 1, 2, 5, 9, 0xff, 0x101, 0xffff])
    ctx.w16(ctx.sym['ModelGeneration'], rng.getrandbits(16))


def model_create_32(ctx):
    rng = ctx.rng
    _model_world(ctx, null_chance=rng.choice([0.0, 0.5, 1.0]))
    ctx.w16(ctx.sym['ModelGeneration'], rng.choice([0, 7, 0xffff]))
    alloc = ctx.scratch(0x40)
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.03 else alloc


def model_detach_32(ctx):
    rng = ctx.rng
    _model_world(ctx, null_chance=rng.choice([0.0, 0.0, 0.3]))


def models_setup(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 5, 20, 100])
    ctx.args[1] = ctx.scratch(16)
    buf = ctx.scratch(0x40)
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 0, 0x100, 0x20000])
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.1 else buf
    ctx.rets['LoadSubFile'] = lambda m: 0 if m.rng.random() < 0.85 else 1


def tex_shared(ctx):
    """Texture id lookups: the shared set 3 gets a mix of placed and unplaced textures."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 2, 5, 9, 0xff, 0x80, 0x81, 0x85, 0x89, 0x8a, 0x7f, 0x3, 0x100])
    shared = ctx.sym['TextureSets'] + 3 * 0x4E0
    for k in range(10):
        ctx.w16(shared + 0x4CA + 2 * k, rng.choice([0xffff, 0xffff, 0, 1, 5, 0x7fff, 0x8000]))


def tex_reset(ctx):
    ctx.args[0] = ctx.rng.choice([0, 1, 5, 9, 0xff, 3])


def tex_current(ctx):
    ctx.rets['MapTextureSlot'] = lambda m: m.rng.choice([0, 1, 4, 9, 0xff])


def tex_letter(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([ord(c) for c in '0123456789ocpevlgfrwCOPEVLGFRWabdxyzAZ_ ~'] + [0x80, 0xb0, 0xff, 0xffffff30, 0x130, rng.getrandbits(32)])


def tex_name_ptr(ctx):
    ctx.args[0] = ctx.scratch(16)
    ctx.wbytes(ctx.args[0], bytes(ctx.rng.choice([ord(c) for c in 'abcdeopvlgfrw0123456789xyz_']) for _ in range(8)))


def _tex_records(uc, ptr):
    """Records of 16 bytes up to the terminator (type == 0); the terminator's x/y are not set by the code."""
    out = b''
    for i in range(17):
        rec = bytes(uc.mem_read((ptr + 16 * i) & 0x1fffffff, 16))
        if int.from_bytes(rec[8:12], 'little') == 0:
            return out + rec[8:16]
        out += rec
    return out


def tex_free(ctx):
    ctx.args[0] = ctx.rng.choice([0, 1, 3, 9, 0xff])


def tex_image(ctx):
    rng = ctx.rng
    slot, n = rng.choice([0, 1, 3, 9]), rng.choice([0, 1, 6])
    ctx.args[1] = ctx.scratch(16)
    ctx.rets['MapTextureSlot'] = lambda m: slot
    ctx.rets['GetTextureNumberFromName'] = lambda m: n
    ctx.rets['GetTextureSetFromName'] = lambda m: m.rng.getrandbits(8)
    ctx.w32(ctx.sym['TextureSets'] + slot * 0x4E0 + 8 + n * 0x24 + 0x20, rng.choice([6, 6, 0, 4, 8]))


def tex_handler(ctx):
    import struct
    rng = ctx.rng
    kinds = list(struct.unpack_from('<4H', ctx.ram, ctx.sym['TextureListKinds'] - 0x80000000))
    base = ctx.sym['TextureRecords16']
    matches = 0
    for i in range(16):
        kind = rng.choice(kinds + [0, 0, 7])
        if kind in kinds and matches >= 15: kind = 0
        matches += kind in kinds and kinds.count(kind) > 0 and 0
        for k, v in enumerate((rng.getrandbits(10), rng.getrandbits(10), rng.choice([4, 8, 0x10]), kind)):
            ctx.w16(base + 8 * i + 2 * k, v)
    for sym in ('TexturesPlacedKind1', 'TexturesPlacedKind4', 'TexturesPlacedKind3', 'TexturesPlacedKind9'):
        ctx.w16(ctx.sym[sym], rng.choice([0, 1, 5, 20]))
    ctx.w8(ctx.sym['AreaVariant'], rng.choice([0, 1, 2, 9, 0xff]))
    ctx.w32(ctx.sym['TextureFileId'], rng.choice([0, 3, 17]))
    buf = ctx.scratch(0x40)
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 0, 0x100, 0x20000])
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.1 else buf
    ctx.rets['LoadSubFile'] = lambda m: 0 if m.rng.random() < 0.85 else 1


def tex_bounds(ctx):
    rng = ctx.rng
    base = ctx.sym['TextureSets']
    slot, n = rng.choice([0, 1, 3, 9]), rng.choice([0, 1, 3])
    page = rng.choice([slot, 0x80 + rng.randrange(10), 0x85, 2])
    lst = ctx.scratch(0x80)
    cnt = rng.choice([0, 1, 2, 3, 5, -1, -3])
    ctx.w16(lst, cnt)
    for k in range(0, 0x70):
        ctx.w8(lst + 2 + k, rng.getrandbits(8))
    name = ctx.scratch(8)
    ctx.wbytes(name, bytes([rng.choice(b'ocpevlgfrw'), rng.choice(b'48x'), rng.choice(b'abc'), rng.choice(b'0123')]))
    ctx.args[0], ctx.args[1] = lst, name
    dst = 0 if rng.random() < 0.1 else ctx.scratch(0x100)
    s = base + slot * 0x4E0
    ctx.w32(s + 4, dst)
    ctx.w16(s + 0x4C6, rng.choice([0, 3, 10, 0xfffe]))
    ctx.w16(s + 0x4C8, rng.choice([5, 10, 40, 0xffff, 0]))
    for k in range(10):
        ctx.w16(s + 0x4CA + 2 * k, rng.choice([0xffff, 0xffff, 1, 7]))
    ctx.rets['GetTextureSetFromName'] = lambda m: page
    ctx.rets['MapTextureSlot'] = lambda m: slot
    ctx.rets['GetTextureNumberFromName'] = lambda m: n


def tex_clut(ctx):
    rng = ctx.rng
    base = ctx.sym['TextureSets']
    slot, n = rng.choice([0, 1, 3]), rng.choice([0, 1, 2])
    data = ctx.scratch(0x440)
    for k in range(0, 0x440, 2):
        ctx.w16(data + k, rng.choice([0, 0, 1, 0x8000, 0x0421, rng.getrandbits(16)]))
    name = ctx.scratch(8)
    ctx.wbytes(name, bytes([rng.choice(b'ocpevlgfrw'), rng.choice(b'48x'), 97, 48]))
    ctx.args[0], ctx.args[1] = data, name
    s = base + slot * 0x4E0
    ctx.w16(s + 0x4C4, rng.choice([0, 1, 5, 15, 255]))
    for b in range(4):
        ctx.w16(s + 0x104 + (n + b) * 0x24, rng.getrandbits(10))
        ctx.w16(s + 0x106 + (n + b) * 0x24, rng.getrandbits(9))
    ctx.w32(s + 0x124 + n * 0x24, rng.choice([6, 0, 0, 4, 8]))
    ctx.rets['GetTextureSetFromName'] = lambda m: slot
    ctx.rets['MapTextureSlot'] = lambda m: slot
    ctx.rets['GetTextureNumberFromName'] = lambda m: n
    ctx.rets['ReadLittleEndianU32'] = lambda m: m.rng.choice([0, 1, 2, 3, 5, 15, 16, 17, 32, 33, 256, 0xfffffffe])


def tex_setup_set(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 5, 9, 9, 10, 0x80, 0x85, 0x89, 0x8a, 0xff])
    ctx.args[1] = rng.choice([0, 1, 3, 40])
    recs = ctx.scratch(16 * 9)
    n = rng.choice([0, 1, 2, 5, 8])
    for i in range(n):
        for k, v in enumerate((rng.getrandbits(10), rng.getrandbits(9), rng.choice([4, 4, 8, 8, 2, 16]), rng.choice([0, 1, 4]))):
            ctx.w32(recs + 16 * i + 4 * k, v)
    ctx.w32(recs + 16 * n + 8, 0)                           # terminator
    ctx.args[2] = 0 if rng.random() < 0.1 else recs
    buf = ctx.scratch(0x40)
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.1 else buf
    for fn in ('AllocVramPictureAligned', 'AllocVramPicture', 'AllocVramSlot'):
        ctx.rets[fn] = lambda m: 0 if m.rng.random() < 0.12 else m.rng.choice([1, 0x10000 + 1, 5])


def ray_cone(ctx):
    """Camera, the 3x3 cells with a map, the eight objects and an angle table; the ray walker stub fills lists."""
    import struct
    rng = ctx.rng
    sym = ctx.sym
    cam = sym['CameraPosition']
    for k in range(3):
        ctx.w16(cam + 2 * k, rng.choice([0x1000, 0x4000, 0x6fff, rng.randrange(0x1000, 0x7000), rng.randrange(0x1000, 0x7000)]))   # keeps the view inside the 3x3 cells
    ctx.w16(sym['CameraAngle'], rng.getrandbits(16))
    ctx.w16(sym['HalfViewAngle'], rng.choice([0, 0x100, 0x155, 0x200, 0x7ff, rng.getrandbits(12)]))
    ctx.w16(sym['RayLengthScale'], rng.choice([0, 1, 4, 8, 16, 16]))
    ctx.w32(sym['ViewDistance'], rng.choice([0, 0x1000, 0x3000, 0x6000, rng.randrange(0, 0x6000)]))
    # the map: tile words (low nibble 0xF = no object) at 0x80010000 + 4 * index, in the unused low RAM
    base = rng.choice([0xff00, 0xff00, 0xff00, 0xe000])
    ctx.w16(sym['MapBaseIndex'], base)
    objs = sym['WorldObjects']
    cells = sym['MapCells']
    for i in range(9):
        c = cells + 0x28 * i
        off = rng.randrange(0, 0x40)
        ctx.w16(c, off)
        ctx.w32(c + 4, ((i % 3) - 1) * 0x8000 + rng.choice([0, 0, 0x123, -0x400, 0x3ff]))
        ctx.w32(c + 8, ((i // 3) - 1) * 0x8000 + rng.choice([0, 0, 0x123, -0x400, 0x3ff]))
        ctx.w32(c + 0x18, objs + 0x6A8 * rng.randrange(0, 8))      # stale object pointer of cells without a tile
        ctx.w32(c + 0x14, rng.getrandbits(32))
        idx = (base + off) & 0xffff
        idx = idx - 0x10000 if idx & 0x8000 else idx
        tile = rng.choice([0xF, 0xF, 0, 1, 2, 3, 4, 5, 6, 7])
        ctx.w32(0x80010000 + 4 * idx, (rng.getrandbits(28) << 4) | tile)
    # eight objects: parameter table (or none), model table
    for o in range(8):
        a = objs + 0x6A8 * o
        tab = ctx.scratch(0x40)
        for k in range(16): ctx.w32(tab + 4 * k, rng.getrandbits(32))
        ctx.w32(a + 0x228, 0 if rng.random() < 0.06 else tab)
        ctx.w32(a + 0x234, rng.getrandbits(32) & ~3)
    # buffers of the lists
    buf = 0x800a0000
    ctx.w32(sym['ModelIndexLists'], buf)
    # angle table: (angle, scale) pairs while the angle is positive, a terminator <= 0 and one more scale
    n = rng.choice([0, 1, 2, 4, 6])
    angles = [rng.choice([1, 1, 0x7fff, rng.randrange(1, 0x7fff)]) for _ in range(n)]
    ends = [rng.choice([0, 0xfff0, 0x8000, 0xff00])]
    scales = [rng.getrandbits(16) for _ in range(n + 1)]
    seq = [angles[0] if n else ends[0]]
    for k in range(n):
        seq.append(scales[k])
        seq.append(angles[k + 1] if k + 1 < n else ends[0])
    seq.append(scales[n])
    t = ctx.scratch(2 * len(seq))
    for k, w in enumerate(seq): ctx.w16(t + 2 * k, w)
    ctx.w32(sym['ViewAngleTable'], t)
    # the object with the flag word
    o = ctx.scratch(0x90)
    ctx.w16(o + 0x88, rng.choice([0x4E, 0x4B, 0x40, rng.getrandbits(16)]))
    ctx.w32(sym['CameraObjects'], o)

    def walker(m):
        # the real walker appends model indices to the list of a cell it crosses
        c = cells + 0x28 * m.rng.randrange(0, 9)
        mem = m.uc.mem_read
        if struct.unpack('<H', bytes(mem((c + 0x26) & 0x1fffffff, 2)))[0] == 1:
            end = struct.unpack('<I', bytes(mem((c + 0x10) & 0x1fffffff, 4)))[0]
            if 0x800a0000 <= end < 0x800a4800 - 0x20:
                for _ in range(m.rng.randrange(0, 4)):
                    m.uc.mem_write(end & 0x1fffffff, struct.pack('<h', m.rng.randrange(-3, 40)))
                    end += 2
                m.uc.mem_write((c + 0x10) & 0x1fffffff, struct.pack('<I', end))
        return 0
    ctx.rets['WalkRay'] = walker


def mocap_draw(ctx):
    """DrawMocapCharacter: character object, selector bytes, optional pose; callees that matter return scripted values."""
    rng = ctx.rng
    obj = ctx.scratch(0x10E0)
    ctx.args[0] = obj
    ctx.w32(obj + 0x8CC, rng.choice([0, 1, 5, 0x80061000]))
    ctx.w32(obj + 0x10D4, rng.choice([0xFFFF, 0xFFFF, 0, 7, 0x1FFFF, rng.getrandbits(32)]))
    ctx.w8(obj + 0xA, rng.choice([0, 1, 2, 7, 0x20, 255]))
    desc = ctx.scratch(8)
    ctx.wbytes(desc, bytes(rng.choice([0, 1, 255, rng.getrandbits(8)]) for _ in range(8)))
    ctx.w8(desc + 6, rng.choice([0xFF, 0, 1, 3, 9, rng.getrandbits(8)]))
    ctx.w8(desc + 7, rng.choice([0xFF, 0, 2, 4, 9, rng.getrandbits(8)]))
    ctx.args[1] = 0 if rng.random() < 0.08 else desc
    pose = ctx.scratch(0x20)
    ctx.wbytes(pose, rng.randbytes(0x20))
    ctx.args[3] = 0 if rng.random() < 0.4 else pose
    ctx.w16(ctx.sym['TimeCounterB'], rng.getrandbits(16))
    ctx.w16(ctx.sym['TimeCounterA'], rng.getrandbits(16))
    ctx.rets['BuildActorPose'] = lambda m: 0 if m.rng.random() < 0.3 else m.rng.choice([0x80062000, 0x12345678])
    ctx.rets['SetIdentityMatrix'] = lambda m: (m.uc.mem_write(m.reg(4) & 0x1fffffff, bytes(0x20)), 0)[1]


def mocap_skeleton(ctx):
    """BuildBoneMatrices: skeleton header with bones, a stream of tracks, an output array; matrix callees fill their result."""
    rng = ctx.rng
    count = rng.choice([0, 1, 2, 3, 4, 7, 12, 31, 31, 32, 40]) if rng.random() < 0.9 else rng.choice([0, 1, 2])
    hdr = ctx.scratch(0x50 * (min(count, 33) + 1) + 16)
    ctx.wbytes(hdr, rng.randbytes(0x50 * (min(count, 33) + 1)))
    ctx.w16(hdr + 4, count)
    ctx.w8(hdr + 8, rng.choice([1, 1, 2, 3, 4, 9]))
    for k in range(0x47): ctx.w8(hdr + 9 + k, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]))
    for i in range(1, min(count, 33) + 1):
        b = hdr + 0x50 * i
        ctx.w16(b, rng.randrange(-1, max(i - 1, 1)) & 0xffff)
        ctx.w8(b + 3, rng.choice([0, 0, 1, 2, 3, 4]))
        for k in range(4): ctx.w8(b + 4 + k, rng.choice([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]))
    track = 0x800a0000
    h1 = rng.choice([0, 1, 5, 20])
    ctx.w16(track, rng.choice([h1, h1, h1 + 1, 3]))
    ctx.w16(track + 2, h1)
    start = 8 + (0 if ctx.r32(track) & 0xffff == h1 else 4 * h1)
    for r in range(600):
        a = track + start + 16 * r
        ctx.wbytes(a, rng.randbytes(16))
        ctx.w16(a, rng.choice([16, 16, 16, 16, 32, 0]))
    ctx.args[:] = [hdr, track, rng.choice([0, 1, 2, 3, 7]), ctx.scratch(0x20), 0x800a5000]
    ctx.wbytes(ctx.args[3], rng.randbytes(0x20))
    ctx.wbytes(0x800a5000, rng.randbytes(0x20 * 34))
    ctx.w16(ctx.sym['FollowGlobalMotion'], rng.choice([1, 1, 0, 2]))
    ctx.w32(ctx.sym['LastGlobalPosX'], rng.getrandbits(32))
    ctx.w32(ctx.sym['LastGlobalPosY'], rng.getrandbits(32))

    def fill(arg):
        return lambda m: (m.uc.mem_write(m.reg(4 + arg) & 0x1fffffff, m.rng.randbytes(0x20)), 0)[1]
    for fn, arg in (('SetIdentityMatrix', 0), ('BuildRotationMatrixX', 1), ('BuildRotationMatrixY', 1), ('BuildRotationMatrixZ', 1),
                    ('BuildRotationMatrixXYZ', 3), ('BuildSymmetricMatrix', 2), ('BuildRotationMatrix', 1), ('MultiplyMatricesGte', 2)):
        ctx.rets[fn] = fill(arg)


def _ray_tiles(rng, wall=0.12):
    """A 32 x 32 tile grid: seen flag, model index (0x1FFF = none) and wall bits."""
    out = bytearray()
    for _ in range(1024):
        w = (0x80000000 if rng.random() < 0.25 else 0) | ((0x1FFF if rng.random() < 0.1 else rng.getrandbits(13)) << 4)
        for bit in (1, 2, 4, 8):
            if rng.random() < wall: w |= bit
        out += w.to_bytes(4, 'little')
    return bytes(out)


def _ray_cells(ctx, present=0.92, visible=0.8, wall=None):
    """The 3x3 cells with tile grids at 0x800a0000 and empty model lists at 0x800b0000; padding cells are empty."""
    rng, cells = ctx.rng, ctx.sym['MapCells']
    ctx.wbytes(cells - 3 * 0x28, bytes(3 * 0x28))
    ctx.wbytes(cells + 9 * 0x28, bytes(3 * 0x28))
    for i in range(9):
        c = cells + 0x28 * i
        tiles = 0x800a0000 + 0x1000 * i
        ctx.wbytes(tiles, _ray_tiles(rng, rng.choice([0.0, 0.02, 0.12]) if wall is None else wall))
        ctx.w32(c + 0x14, tiles)
        ctx.w32(c + 0x10, 0x800b0000 + 0x800 * i)
        ctx.w16(c + 0x24, 1 if rng.random() < present else 0)
        ctx.w16(c + 0x26, 1 if rng.random() < visible else 0)
        x0, z0 = rng.randrange(0, 32), rng.randrange(0, 32)
        for off, v in ((0x1C, x0), (0x1E, rng.choice([x0 + rng.randrange(-1, 8), 31, x0])), (0x20, z0), (0x22, rng.choice([z0 + rng.randrange(-1, 8), 31, z0]))):
            ctx.w16(c + off, v & 0xffff)


def ray_walk(ctx):
    """WalkRay: a ray from a point in the 3x3 cells in any direction."""
    rng = ctx.rng
    _ray_cells(ctx)
    pos = ctx.scratch(16)
    ctx.w32(pos, rng.randrange(-0x8000, 0x10000))
    ctx.w32(pos + 4, rng.getrandbits(32))
    ctx.w32(pos + 8, rng.randrange(-0x8000, 0x10000))
    ctx.args[0] = rng.choice([0, 0x400, 0x800, 0xc00, 0x1000, 0x200, 0x600, 0xa00, 0xe00, rng.getrandbits(16), rng.getrandbits(16), rng.getrandbits(32)])
    ctx.args[1] = pos
    ctx.args[2] = rng.choice([0, 1, 2, 3, 4, 5, 8, 16, 32, 0x100, 0x400, 0x1000, rng.randrange(0, 0x3000), rng.randrange(0, 0x800)])


def ray_seen(ctx):
    """WasTileSeen / WasTileSeenThunk: a point near the middle cell of the map, the map position of that cell."""
    rng = ctx.rng
    _ray_cells(ctx, visible=0.7)
    pos = ctx.scratch(16)
    x = rng.randrange(-0x10000, 0x20000) if rng.random() < 0.8 else rng.getrandbits(32)
    z = rng.randrange(-0x10000, 0x20000) if rng.random() < 0.8 else rng.getrandbits(32)
    ctx.w32(pos, x); ctx.w32(pos + 8, z)
    ctx.args[0] = pos
    sx, sz = x - (1 << 32) if x & 0x80000000 else x, z - (1 << 32) if z & 0x80000000 else z
    idx = ((sx >> 15) + ((sz >> 15) << 7)) & 0xffff
    idx = idx - 0x10000 if idx & 0x8000 else idx
    row = int(idx / 128)
    col = idx - (row << 7)
    ctx.w16(ctx.sym['MiddleCellRow'], (row - rng.choice([-2, -1, 0, 0, 1, 2])) & 0xffff)
    ctx.w16(ctx.sym['MiddleCellColumn'], (col - rng.choice([-2, -1, 0, 0, 1, 2])) & 0xffff)
    ctx.rets['WasTileSeen'] = lambda m: m.rng.getrandbits(32)


def ray_clear(ctx):
    """ClearSeenTiles: cells that are present and visible, with the covered part of their tiles."""
    _ray_cells(ctx, present=0.85, visible=0.85)


def flag_byte(ctx):
    ctx.w8(ctx.sym['MocapComboState'], ctx.rng.choice([0, 1, 5, 0xff, ctx.rng.getrandbits(8)]))


def six_objects(ctx):
    for i in range(6):
        ctx.w16(ctx.sym['ActorTable'] + 0x11CC * i, ctx.rng.choice([0, 0, 0, 1, 2, 3, ctx.rng.getrandbits(16)]))


def axis_vector(ctx):
    """BuildSymmetricMatrix: a vector of three s16 and a result matrix apart from each other."""
    rng = ctx.rng
    v = ctx.scratch(8)
    for k in range(3): ctx.w16(v + 2 * k, rng.choice([0, 0x1000, -0x1000, 0x7fff, -0x8000, rng.getrandbits(16), rng.randrange(-4096, 4096)]))
    ctx.args[1] = v
    ctx.args[2] = ctx.scratch(0x20)


def map_cell_arg(ctx):
    """ReleaseCellObject / StartCellLoad: a map cell index (s16, with garbage in the upper half, as callers may leave it).
    The cell array starts at 0x80010000; negative indices put the cell in the unused low RAM, away from the code."""
    rng = ctx.rng
    idx = -rng.randrange(1, 0x1000)
    ctx.args[0] = ((rng.getrandbits(16) << 16) if rng.random() < 0.5 else 0) | (idx & 0xffff)
    tile = rng.choice([0, 0x001, 0x0ff, 0x123, rng.getrandbits(12)])
    low = rng.choice([0xF, 0xF, 0xF, 0, 1, 7, 0xE])
    word = (rng.getrandbits(32) & ~0xFFFF) | (tile << 4) | low
    if rng.random() < 0.7: word &= ~0x100000          # bit 20 = already marked
    ctx.w32(0x80010000 + 4 * idx, word)
    # five map units (0x4C bytes) and their count: an unbounded random count would loop past the instruction limit
    sym = ctx.sym
    ctx.w16(sym['MapUnitsInUse'], rng.choice([0, 1, 3, 5, 5]))
    ctx.w16(sym['WorldObjectCount'], rng.choice([0, 1, 4, 8, 8]))
    if rng.random() < 0.6:                              # a unit that already holds the tile
        ctx.w16(sym['MapUnits'] + 0x4C * rng.randrange(0, 5) + 8, tile)

    # results of the stubs: a load slot with its request record, an object index, a free unit index (0xF = none yet)
    slot = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, ctx.hscratch(0x40))
    ctx.rets['AllocFileSlot'] = lambda m: 0 if m.rng.random() < 0.05 else slot
    ctx.rets['FindReusableMapObject'] = lambda m: 0xF if m.rng.random() < 0.05 else m.rng.randrange(0, 8)
    ctx.rets['FindFreeMapUnit'] = lambda m: m.rng.choice([0xF, 0xF, 0, 1, 2, 3, 4])


def _small_halfwords(rng, nbytes):
    """nbytes of little-endian halfwords 0..2: record counts that keep table walks short."""
    return bytes(b for _ in range(nbytes // 2) for b in (rng.choice([0, 0, 1, 2]), 0))


def _map_world(ctx, ncells=0x600, f02_none=True):
    """core_map state: cell words below 0x80010000 (negative indices keep them in the unused low RAM), five map
    units, eight objects, six contexts, and the results of the stubs that hand out those structures.
    Returns (ctxs, slot) where slot is a load slot with a request record."""
    import struct
    rng, sym = ctx.rng, ctx.sym
    words = []
    for _ in range(ncells):
        tile = 0 if rng.random() < 0.25 else rng.getrandbits(12)
        low = 0xF if rng.random() < 0.5 else rng.randrange(0, 8)
        words.append((rng.getrandbits(16) << 16) | (tile << 4) | low)
    ctx.wbytes(0x80010000 - 4 * ncells, struct.pack('<%dI' % ncells, *words))
    ctxs = [sym['MapContexts'] + 0x1248 * i for i in range(6)]
    units = [sym['MapUnits'] + 0x4C * i for i in range(5)]
    for ub in units:
        hdr = ctx.hscratch(0x200)
        ctx.wbytes(hdr, _small_halfwords(rng, 0x200))                                # table record counts stay small
        for off in range(0, 0x4C, 4):
            ctx.w32(hdr + off, rng.randrange(0, 0x80) & ~1)
        ctx.w32(hdr + 0x00, 0x100)                                                   # data part
        ctx.w32(hdr + 0x48, rng.choice([0, 0x20, 0x40, 0x80]))                       # its size
        for off in range(0x50, 0x6A, 2):
            ctx.w16(hdr + off, rng.getrandbits(16))
        ctx.w16(hdr + 0x66, rng.randrange(0, 5))                                     # number of table records
        for j in range(6):
            ctx.w16(hdr + 0x6C + 4 * j, rng.choice([0xFFFF, rng.randrange(0, 6), rng.randrange(0, 6), rng.getrandbits(16)]))
        ctx.w32(ub, ctx.hscratch(0x20))
        ctx.w32(ub + 4, hdr)
        ctx.w16(ub + 8, rng.choice([0, rng.getrandbits(12)]))
        ctx.w16(ub + 0xA, rng.choice([0x800, 0, 2, rng.getrandbits(16)]))
        ctx.w8(ub + 0xC, rng.choice([0, 1, 2, 3]))
        for j in range(6):
            ctx.w32(ub + 0x10 + 4 * j, rng.choice([0] + ctxs))
            ctx.w32(ub + 0x28 + 4 * j, rng.choice([0] + ctxs))
        for k in range(8):
            ctx.w8(ub + 0x40 + k, rng.choice([0xF, 0xF, 0xF] + list(range(8))))
        ctx.w8(ub + 0x48, rng.choice([0, 1, 2, 3, 4, 5, 6, 7]))
    for o in range(8):
        ob = sym['WorldObjects'] + 0x6A8 * o
        ctx.w16(ob + 0, rng.choice([0x800, 0, 2]))
        ctx.w16(ob + 2, rng.choice([0xFFF, (-rng.randrange(1, ncells - 0x180)) & 0xFFFF] if f02_none else [(-rng.randrange(1, ncells - 0x180)) & 0xFFFF]))
        ctx.w16(ob + 4, rng.choice([0, 1]))
        ctx.w16(ob + 6, rng.choice([0, 1]))
        ctx.w16(ob + 8, rng.getrandbits(16))
        ctx.w32(ob + 0x228, rng.choice(units))
        buf = ctx.hscratch(0x200)
        ctx.wbytes(buf, _small_halfwords(rng, 0x200))
        ctx.w32(ob + 0x66C, buf)
    ctx.w32(sym['MapDataBufferSize'], rng.choice([0x100, 0x80, 0x40, 0x20, 0]))
    ctx.w16(sym['MapUnitsInUse'], rng.choice([0, 1, 3, 5, 5]))
    ctx.w16(sym['WorldObjectCount'], rng.choice([0, 1, 4, 8, 8]))
    slot = ctx.hscratch(0x40)
    req = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, req)
    ctx.w16(slot + 0x36, rng.getrandbits(16))
    ctx.rets['FindMbxContext'] = lambda m: m.rng.choice([0, 0] + ctxs)
    ctx.rets['PickFreeMapContext'] = lambda m: m.rng.choice([0] + ctxs)
    ctx.rets['AllocFileSlot'] = lambda m: 0 if m.rng.random() < 0.05 else slot
    return ctxs, slot, req


def map_id_world(ctx):
    """ReleaseMapObject: object index (upper halfword is ignored) and the world."""
    _map_world(ctx)
    rng = ctx.rng
    ctx.args[0] = (rng.getrandbits(16) << 16 if rng.random() < 0.5 else 0) | rng.randrange(0, 8)


def map_near_slot(ctx):
    """LoadCellNeighbourContexts: slot whose request is {cell, mask}; neighbours are +-1 and +-128 cells away."""
    ctxs, slot, req = _map_world(ctx)
    rng = ctx.rng
    ctx.args[0] = slot
    ctx.w32(req, (-rng.randrange(0x100, 0x300)) & 0xFFFFFFFF)
    ctx.w32(req + 4, rng.choice([0xFF, 0x1F, rng.getrandbits(8)]))


def map_grid_slot(ctx):
    """BindUnitWindowContexts: slot whose request is {_, x, z}; (x + 0..7, z + 0..7) must stay at negative cell indices."""
    ctxs, slot, req = _map_world(ctx)
    rng = ctx.rng
    ctx.args[0] = slot
    ctx.w32(req + 4, (-rng.randrange(8, 20)) & 0xFFFFFFFF)
    ctx.w32(req + 8, (-rng.randrange(8, 11)) & 0xFFFFFFFF)


def map_textures_slot(ctx):
    """LoadMapTexturesTask: slot in state 3/5/6/7 with a request that names a context."""
    ctxs, slot, req = _map_world(ctx)
    rng = ctx.rng
    ctx.args[0] = slot
    ctx.w16(slot + 0x32, rng.choice([3, 5, 6, 7, 3, 6, 7, 0, 4, 9]))
    ctx.w16(req + 0, rng.randrange(0, 20))
    ctx.w32(req + 0x20, rng.choice(ctxs))
    ctx.w32(req + 0x2C, rng.getrandbits(8))
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 0x100, 0x20000, 0xffffffff])


def map_start_load(ctx):
    """StartMapLoad: a map id (upper bits ignored) and a file slot from FileIoHandler (sometimes none)."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, ctx.hscratch(0x40))
    ctx.rets['FileIoHandler'] = lambda m: 0 if m.rng.random() < 0.15 else slot
    ctx.args[0] = (rng.getrandbits(16) << 16 if rng.random() < 0.4 else 0) | rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, rng.getrandbits(16)])


def map_mcl(ctx):
    """MCLChunkHandler: a palette chunk. The palette count comes from a stub; a negative count shifted left by 9 can
    become a huge positive byte count, which no caller produces (it comes from the file), so keep it small."""
    rng = ctx.rng
    ctxs = [ctx.sym['MapContexts'] + 0x1248 * i for i in range(6)]
    data = ctx.hscratch(0x1000)
    ident = ctx.hscratch(8)
    ctx.wbytes(ident, b'MCL' + rng.choice([b'4', b'4', b'1', b'\x00', b'X']) + b'\x00')
    arg = ctx.hscratch(0x30)
    dst = ctx.hscratch(0x30)
    ctx.w16(dst + 8, rng.getrandbits(16))
    ctx.w16(dst + 0xA, rng.getrandbits(16))
    ctx.w32(arg + 0x1C, dst)
    ctx.w32(arg + 0x20, rng.choice(ctxs))
    ctx.args[0], ctx.args[1], ctx.args[3] = data, ident, arg
    ctx.rets['ReadLittleEndianU32'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x10, 0x11, 0x12, 0x20, 0x40, 0x41, 0x100, -1, -5])


def map_asset_setup(ctx):
    """ParseMapHeader(unit, obj): the unit's block header (small offsets and counts) and an object buffer."""
    rng, sym = ctx.rng, ctx.sym
    ub = sym['MapUnits'] + 0x4C * rng.randrange(0, 5)
    ob = sym['WorldObjects'] + 0x6A8 * rng.randrange(0, 8)
    hdr = ctx.hscratch(0x400)
    ctx.wbytes(hdr, _small_halfwords(rng, 0x400))                # table record counts stay small
    for off in range(0, 0x4C, 4):
        ctx.w32(hdr + off, rng.randrange(0, 0x80) & ~1)
    ctx.w32(hdr + 0x00, 0x100)                                   # data part
    ctx.w32(hdr + 0x48, rng.choice([0, 0x20, 0x40, 0x80]))       # its size
    for off in range(0x50, 0x6A, 2):
        ctx.w16(hdr + off, rng.getrandbits(16))
    ctx.w16(hdr + 0x66, rng.randrange(0, 5))                     # number of table records
    ctx.w32(ub + 4, hdr)
    buf = ctx.hscratch(0x400)
    ctx.wbytes(buf, _small_halfwords(rng, 0x400))
    ctx.w32(ob + 0x66C, buf)
    ctx.w32(sym['MapDataBufferSize'], rng.choice([0x100, 0x80, 0x40, 0x20, 0]))
    ctx.args[0], ctx.args[1] = ub, ob


def map_file_found(ctx):
    """MapFileFoundCallback: a file slot whose request names a map id (the callback then calls SwitchMap)."""
    rng, sym = ctx.rng, ctx.sym
    slot = ctx.hscratch(0x40)
    req = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, req)
    ident = rng.choice([0, 1, 2, 3, 4, 5, 0xFC, 0xFD, 0xFE, 0xFF, rng.getrandbits(16)])
    ctx.w32(req + 0x34, ident | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0))
    ctx.w8(sym['LoadedMapId'], rng.choice([ident & 0xFF, ident & 0xFF, rng.getrandbits(8)]))
    ctx.args[0] = slot


def map_chunk_handler(ctx):
    """MBXChunkHandler / MapChunkHandler (data, id, size, arg): arg is a MapArg whose context has a remap table."""
    rng, sym = ctx.rng, ctx.sym
    ctxs = [sym['MapContexts'] + 0x1248 * i for i in range(6)]
    data = ctx.hscratch(0x1200)
    ident = ctx.hscratch(8)
    ctx.wbytes(ident, b'MBX' + rng.choice([b'4', b'4', b'1', b'X']) + b'\x00')
    arg = ctx.hscratch(0x30)
    ctx.w32(arg + 0x20, rng.choice(ctxs))
    table = ctx.hscratch(0x400)
    for c in ctxs:
        ctx.w32(c + 0xC4, table)
    ctx.w32(sym['MapBufferSize'], rng.choice([0, 0x10, 0x100, 0x1000, 0x20000, 0xFFFFFFF8, rng.getrandbits(32)]))
    ctx.args[0], ctx.args[1], ctx.args[3] = data, ident, arg
    ctx.args[2] = rng.choice([0, 8, 0x10, 0x100, 0x1180, 0x1180, 0x1181, 0x2000, 0xFFFFFFF8, rng.randrange(0, 0x1200)])


def _map_slot(ctx, obj_field, cell_field, garbage):
    """LoadMapTask / LoadMapObjectTask: slot in state 3/5/6/7 with a request {object, cell, unit} in the world. The request
    keeps the object index in one field and the cell index (negative, in the low RAM) in another. `garbage`: the
    code masks the object and unit indices to a byte, so the upper bits may be set."""
    ctxs, slot, req = _map_world(ctx, f02_none=False)
    rng = ctx.rng
    ctx.args[0] = slot
    ctx.w16(slot + 0x32, rng.choice([3, 5, 6, 7, 3, 5, 6, 7, 4, 9]))
    ctx.w16(req + 0, rng.randrange(0, 20))
    ctx.w32(req + obj_field, rng.randrange(0, 8) | (rng.getrandbits(8) << 8 if garbage and rng.random() < 0.3 else 0))
    ctx.w32(req + cell_field, (-rng.randrange(1, 0x400)) & 0xFFFFFFFF)
    ctx.w32(req + 0x34, rng.randrange(0, 5) | (rng.getrandbits(8) << 8 if garbage and rng.random() < 0.3 else 0))
    ctx.rets['GetSubFileSize'] = lambda m: m.rng.choice([0, 0x100, 0x20000, 0xffffffff])


def map_slot_setup(ctx):
    """LoadMapTask: request f2C = object, f30 = cell."""
    _map_slot(ctx, 0x2C, 0x30, False)


def map_slot2_setup(ctx):
    """LoadMapObjectTask: request f30 = object, f2C = cell."""
    _map_slot(ctx, 0x30, 0x2C, True)


def map_slot_world_only(ctx):
    """UpdateMapFileSlots and friends: only the world."""
    _map_world(ctx)


def map_file_slot_bits(ctx):
    """MapFileLoadedCallback: a file slot whose request holds the map id and the bit number to mark."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    req = ctx.hscratch(0x40)
    ctx.w32(slot + 0x38, req)
    ctx.w32(req + 0x30, rng.choice([0, 0, 1, 5, 31, 32, 63, 100, 1000]))
    ctx.w32(req + 0x34, rng.choice([0, 1, 2, 3, 4, 5, 6, 0xFF, rng.getrandbits(16)]))
    ctx.args[0] = slot


def rotate_stubs(ctx):
    """RotateVectorByAngles / RotateVectorByAnglesAdd: the stubs fill what the function reads back. BuildRotationMatrix writes the 9
    halfwords of the matrix, ApplyMatrix the result vector; both are on the function's stack."""
    def fill(arg, n):
        return lambda m: (m.uc.mem_write(m.reg(4 + arg) & 0x1fffffff, m.rng.randbytes(n)), 0)[1]
    ctx.rets['BuildRotationMatrix'] = fill(1, 18)
    ctx.rets['ApplyMatrix'] = fill(2, 12)


def atan_args(ctx):
    """LookupArctan(a, b): table lookup ArctanTable[724 * a / b]; callers guarantee 0 <= a <= b and b != 0 (a zero
    divisor traps in the original), and a * 724 must not overflow."""
    rng = ctx.rng
    b = rng.choice([1, 2, 3, 100, 0x1000, 0x2D0000, rng.randrange(1, 0x2D0000), rng.randrange(1, 0x7fffffff)])
    a = rng.choice([0, b, b // 2, rng.randrange(0, min(b, 0x2D0000) + 1)])
    ctx.args[0], ctx.args[1] = a, b


def chunk_request(ctx):
    """IffHandler(data, id, size, arg) of StoreSecondWordChunkHandler / StoreFirstWordChunkHandler / MTPChunkHandler: `arg` is a request block that
    stores the data pointer (+0 / +4) or holds a Rect pointer (+0x18)."""
    rng = ctx.rng
    arg = ctx.scratch(0x40)
    rect = ctx.scratch(8)
    for k in range(4):
        ctx.w16(rect + 2 * k, rng.getrandbits(16))
    ctx.w32(arg + 0x18, rect)
    ctx.args[3] = arg


def copy_small(ctx):
    """CopyBytes / memset-like helpers: a small length (0 included) and non-overlapping buffers."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 3, 7, 16, 33, rng.randrange(64)])
    a, b = ctx.scratch(64), ctx.scratch(64)
    ctx.args[0], ctx.args[1], ctx.args[2] = a, b, n


def ilist_init(ctx):
    """InitIdList(list, size, count, slots, entries, init): the slot table is filled with garbage first."""
    rng = ctx.rng
    size = rng.choice([0, 1, 2, 7, 64, 0x120, rng.randrange(0x200)])
    count = rng.choice([0, 1, 2, 5, 40, 255, 256, 257, rng.randrange(300)])
    slots = ctx.scratch(0x220)
    for i in range(0x220):
        ctx.w8(slots + i, rng.getrandbits(8))
    ctx.args[0] = ctx.scratch(16)
    ctx.args[1] = size | (rng.getrandbits(16) << 16 if rng.random() < 0.4 else 0)
    ctx.args[2] = count | (rng.getrandbits(16) << 16 if rng.random() < 0.4 else 0)
    ctx.args[3] = slots
    ctx.args[4] = rng.choice([0, ctx.scratch(0x40), rng.getrandbits(32)])
    ctx.args[5] = ctx.cb('IListInitFn')


def ilist_release(ctx):
    """ReleaseIdListEntry(list, index, fn): the callback is a stub; the slot table is in scratch RAM."""
    rng = ctx.rng
    slots = ctx.scratch(0x220)
    for i in range(0x220):
        ctx.w8(slots + i, rng.getrandbits(8))
    lst = ctx.scratch(16)
    ctx.w32(lst + 4, slots)
    ctx.args[0] = lst
    ctx.args[1] = rng.choice([0, 1, 7, 0x100, 0x1FF, rng.randrange(0x200)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.4 else 0)
    ctx.args[2] = ctx.cb('ModelsFreeFn')


def list_free(ctx):
    """ClearModelListEntry: a model list whose entry pointers live in scratch RAM (random pointers hit code)."""
    rng = ctx.rng
    lst, tab = ctx.scratch(16), ctx.scratch(0x400)
    ctx.w32(lst + 8, tab)
    ctx.args[0] = lst
    ctx.args[1] = rng.choice([0, 1, 5, 0xFF, 0x100, 0x1FF, rng.getrandbits(8), rng.getrandbits(12)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def list_add(ctx):
    """AddModelListEntry: entry pointers in scratch RAM, half of the entries already taken, arg -> a value word."""
    rng = ctx.rng
    lst, tab, val = ctx.scratch(16), ctx.scratch(0x400), ctx.scratch(16)
    ctx.w32(lst + 8, tab)
    ctx.w32(val, rng.getrandbits(32))
    ident = rng.choice([0, 1, 5, 0xFF, 0x100, rng.getrandbits(8)])
    ctx.w32(tab + ident * 4, rng.choice([0, 0, rng.getrandbits(32)]))
    ctx.args[0], ctx.args[2] = lst, val
    ctx.args[1] = ident | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def cell_negative(ctx):
    """MapCellTypeToByte: the cell index is negative so that the cell lies in unused low RAM, not on the code."""
    rng = ctx.rng
    idx = -rng.randrange(1, 0x3000)
    ctx.w32(0x80010000 + 4 * idx, rng.getrandbits(32))      # the cell itself (the low RAM is all zeros otherwise)
    ctx.args[0] = idx & 0xFFFF | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def rec_index(ctx):
    """Record tables at 0x80080888 / word table at 0x800629FC: small indices that stay in the data area."""
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 2, 0x7F, 0x80, rng.randrange(0x300)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


def word_index(ctx):
    """GetPadLayoutEntry: signed halfword index into the table at 0x800629FC, kept inside the data area."""
    rng = ctx.rng
    v = rng.choice([0, 1, -1, 0x3F, -0x40, rng.randrange(-0x180, 0x400)])
    ctx.args[0] = (v & 0xFFFF) | (rng.getrandbits(16) << 16 if rng.random() < 0.3 else 0)


SETUPS = {
    'MapCellTypeToByte': cell_negative,
    'GetSoundEntryFlag2': rec_index, 'GetSoundEntryVolume': rec_index, 'GetSoundEntryPitch': rec_index,
    'GetPadLayoutEntry': word_index,
    'AddModelListEntry': list_add,
    'ClearModelListEntry': list_free,
    'InitIdList': ilist_init,
    'ReleaseIdListEntry': ilist_release,
    'CopyBytes': copy_small,
    'SetupTextureSet': tex_setup_set,
    'TextureBoundsHandler': tex_bounds,
    'TextureClutHandler': tex_clut,
    'FreeTextureSet': tex_free,
    'TextureImageHandler': tex_image,
    'TextureHandler': tex_handler,
    'GetTextureOffset': tex_shared,
    'ResetTextureSet': tex_reset,
    'SetTextureSetDepth': tex_current,
    'GetTextureListA': tex_current,
    'ReleaseCellObject': map_cell_arg,
    'RotateVectorByAngles': rotate_stubs,
    'LookupArctan': atan_args,
    'MTPChunkHandler': chunk_request,
    'StoreSecondWordChunkHandler': chunk_request,
    'StoreFirstWordChunkHandler': chunk_request,
    'RotateVectorByAnglesAdd': rotate_stubs,
    'ReleaseMapObject': map_id_world,
    'StartMapLoad': map_start_load,
    'MCLChunkHandler': map_mcl,
    'MBXChunkHandler': map_chunk_handler,
    'MapChunkHandler': map_chunk_handler,
    'LoadMapTask': map_slot_setup,
    'LoadMapObjectTask': map_slot2_setup,
    'UpdateMapFileSlots': map_slot_world_only,
    'MapFileLoadedCallback': map_file_slot_bits,
    'MapFileFoundCallback': map_file_found,
    'ParseMapHeader': map_asset_setup,
    'LoadCellNeighbourContexts': map_near_slot,
    'BindUnitWindowContexts': map_grid_slot,
    'LoadMapTexturesTask': map_textures_slot,
    'StartCellLoad': map_cell_arg,
    'GetTextureListB': tex_current,
    'GetTexturePageIndex': tex_letter,
    'GetTextureSetFromName': tex_name_ptr,
    'GetTextureNumberFromName': tex_name_ptr,
    'NextModelGeneration': models_gen,
    'ModelChunkHandler2': model_handler_2,
    'ModelChunkHandlerLarge': model_handler_wrap,
    'ModelChunkHandler': model_handler,
    'SetupModel': model_setup,
    'ReleaseModel': model_release,
    'ReleaseModelsFromGeneration': model_release_all,
    'CreateEmptyModelEntries': model_create_32,
    'DetachModelEntries': model_detach_32,
    'LoadModelsSubFile': models_setup,
    'UpdateScreenEffect': screen_fx,
    'DrawVisibleCells': ray_cone,
    'ConsumeScriptFlag': flag_byte,
    'GetActorsActiveMode': six_objects,
    'BuildSymmetricMatrix': axis_vector,
    'WalkRay': ray_walk,
    'WasTileSeen': ray_seen,
    'WasTileSeenThunk': ray_seen,
    'ClearSeenTiles': ray_clear,
    'DrawMocapCharacter': mocap_draw,
    'BuildBoneMatrices': mocap_skeleton,
    'InitDoubleBuffer': display_init,
    'PlayMovie': movie_play,
    'PlayMovieFile': movie_file,
    'GetDrawBufferIndex': draw_buffers,
    'LoadScreenHandler': load_screen,
    'FinishSceneSetup': main_scene_wait,
    'MainLoop': main_loop,
    'PushMenu': menus_depth,
    'PopMenu': menus_depth,
    'LoadOverlay': overlay_load,
    'FileIoHandler': fileio_handler,
    'ParseIffFile': iff_setup,
    'LoadMessages': strings_func,
    'ClearMessage': message_clear,
    'ShowMessageFor': message_set,
    'OpenMcdEntry': mcd_setup_entry,
    'SfxChunkHandler': sfx_handler,
    'AllocSfxSpuMemory': sfx_alloc,
    'SetupSfx': sfx_setup,
}


# Number of bytes at a stack address passed to a stubbed function that are meaningful (instead of a string).
# {callee: {argument index: byte count}}
STACK_ARGS = {
    'FileIoHandler': {1: 4},      # the 4 character file name (the original builds it without a terminator)
    'MultiplyMatricesGte': {0: [(0, 18), (20, 12)], 1: [(0, 18), (20, 12)], 2: 0}, 'BuildRotationMatrixX': {1: 0}, 'BuildRotationMatrixY': {1: 0}, 'BuildRotationMatrixZ': {1: 0}, 'BuildRotationMatrixXYZ': {3: 0}, 'BuildSymmetricMatrix': {2: 0},      # MATRIX results are filled by the stubs
    'BuildActorPose': {1: [(0, 18), (20, 12)]}, 'ScaleMatrixL': {0: [(0, 18), (20, 12)]}, 'SetIdentityMatrix': {0: 0},      # MATRIX without its pad
    'WalkRay': {1: [(0, 4), (8, 4)]},      # VECTOR: x and z (y is not set for the outer edge rays)
    'ApplyMatrixLV': {1: 12, 2: 0},      # the result vector is written by the stub (native)
    'ApplyMatrix': {0: 18, 2: 0},      # the matrix (9 halfwords) the function built; the result vector is filled by the stub
    'RenderPolyCommands': {0: [(0, 0x18), (0x1C, 0x24), (0x44, 2), (0x48, 4)]},     # the words RenderReq is filled with
    'MulMatrix2': {0: 0}, 'BuildRotationMatrix': {0: 6, 1: 0},      # a matrix on the stack that the stubs do not fill
    'ParseIffFile': {2: 2},
    'AddModelEntry': {2: 4},                   # pointer to a local pointer variable
    'CdSearchFile': {0: 0}, 'StartMovieRead': {0: 0}, 'ReturnTwoCallback': {0: 2},     # CdlFILE not filled by the stubs / the stop code
    'QueueGouraudQuad': {0: 8, 1: [(0, 3), (4, 3), (8, 3), (12, 3)]},     # rect, rgb of the 4 corners (pad bytes are not set)
    'SetupTextureSet': {2: _tex_records},
    'sprintf': {0: 0},                           # destination buffer is not initialised yet
    'DrawPrim': {0: (4, 20)},                    # POLY_F4 without its tag (the tag address field is not set)
    'LoadImage': {0: 8},                         # RECT
    'FillRectWithColour': {0: 8, 1: 3},               # RECT, rgb
    'SetDefDispEnv': {0: 0}, 'SetDefDrawEnv': {0: 0}, 'PutDispEnv': {0: 0}, 'PutDrawEnv': {0: 0},   # uninitialised env on the stack
}


from .sound import SETUPS as _SOUND_SETUPS, STACK_ARGS as _SOUND_STACK_ARGS    # noqa: E402
SETUPS.update(_SOUND_SETUPS)
STACK_ARGS.update(_SOUND_STACK_ARGS)
from .fx import SETUPS as _FX_SETUPS, STACK_ARGS as _FX_STACK_ARGS    # noqa: E402
SETUPS.update(_FX_SETUPS)
STACK_ARGS.update(_FX_STACK_ARGS)
from .movie import SETUPS as _MOVIE_SETUPS, STACK_ARGS as _MOVIE_STACK_ARGS    # noqa: E402
SETUPS.update(_MOVIE_SETUPS)
STACK_ARGS.update(_MOVIE_STACK_ARGS)
from .console import SETUPS as _CON_SETUPS, STACK_ARGS as _CON_STACK_ARGS    # noqa: E402
SETUPS.update(_CON_SETUPS)
STACK_ARGS.update(_CON_STACK_ARGS)
from .world import SETUPS as _WORLD_SETUPS, STACK_ARGS as _WORLD_STACK_ARGS    # noqa: E402
SETUPS.update(_WORLD_SETUPS)
STACK_ARGS.update(_WORLD_STACK_ARGS)
from .mem import SETUPS as _MEM_SETUPS, STACK_ARGS as _MEM_STACK_ARGS    # noqa: E402
SETUPS.update(_MEM_SETUPS)
STACK_ARGS.update(_MEM_STACK_ARGS)
from .actor import SETUPS as _ACTOR_SETUPS, STACK_ARGS as _ACTOR_STACK_ARGS    # noqa: E402
SETUPS.update(_ACTOR_SETUPS)
STACK_ARGS.update(_ACTOR_STACK_ARGS)
from .font import SETUPS as _FONT_SETUPS, STACK_ARGS as _FONT_STACK_ARGS    # noqa: E402
SETUPS.update(_FONT_SETUPS)
STACK_ARGS.update(_FONT_STACK_ARGS)
from .slots import SETUPS as _SLOTS_SETUPS, STACK_ARGS as _SLOTS_STACK_ARGS    # noqa: E402
SETUPS.update(_SLOTS_SETUPS)
STACK_ARGS.update(_SLOTS_STACK_ARGS)
from .models import SETUPS as _MODELS_SETUPS, STACK_ARGS as _MODELS_STACK_ARGS    # noqa: E402
SETUPS.update(_MODELS_SETUPS)
STACK_ARGS.update(_MODELS_STACK_ARGS)
from .screen import SETUPS as _SCREEN_SETUPS, STACK_ARGS as _SCREEN_STACK_ARGS    # noqa: E402
SETUPS.update(_SCREEN_SETUPS)
STACK_ARGS.update(_SCREEN_STACK_ARGS)
from .entry import SETUPS as _ENTRY_SETUPS, STACK_ARGS as _ENTRY_STACK_ARGS    # noqa: E402
SETUPS.update(_ENTRY_SETUPS)
STACK_ARGS.update(_ENTRY_STACK_ARGS)
from .prims import SETUPS as _PRIMS_SETUPS, STACK_ARGS as _PRIMS_STACK_ARGS    # noqa: E402
SETUPS.update(_PRIMS_SETUPS)
STACK_ARGS.update(_PRIMS_STACK_ARGS)
from .queue import SETUPS as _QUEUE_SETUPS, STACK_ARGS as _QUEUE_STACK_ARGS    # noqa: E402
SETUPS.update(_QUEUE_SETUPS)
STACK_ARGS.update(_QUEUE_STACK_ARGS)
from .ovl4 import SETUPS as _OVL4_SETUPS, STACK_ARGS as _OVL4_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL4_SETUPS)
STACK_ARGS.update(_OVL4_STACK_ARGS)
from .ovl1 import SETUPS as _OVL1_SETUPS, STACK_ARGS as _OVL1_STACK_ARGS, DEEP_ARGS as _OVL1_DEEP_ARGS    # noqa: E402
SETUPS.update(_OVL1_SETUPS)
DEEP_ARGS = {}
DEEP_ARGS.update(_OVL1_DEEP_ARGS)
STACK_ARGS.update(_OVL1_STACK_ARGS)
from .ovl6 import SETUPS as _OVL6_SETUPS, STACK_ARGS as _OVL6_STACK_ARGS, DEEP_ARGS as _OVL6_DEEP_ARGS    # noqa: E402
SETUPS.update(_OVL6_SETUPS)
DEEP_ARGS.update(_OVL6_DEEP_ARGS)
STACK_ARGS.update(_OVL6_STACK_ARGS)
from .ovl5 import SETUPS as _OVL5_SETUPS, STACK_ARGS as _OVL5_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL5_SETUPS)
STACK_ARGS.update(_OVL5_STACK_ARGS)
from .ovl2 import SETUPS as _OVL2_SETUPS, STACK_ARGS as _OVL2_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2_SETUPS)
STACK_ARGS.update(_OVL2_STACK_ARGS)
from .ovl2_ev import SETUPS as _OVL2EV_SETUPS, STACK_ARGS as _OVL2EV_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2EV_SETUPS)
STACK_ARGS.update(_OVL2EV_STACK_ARGS)

from .ovl2_info import SETUPS as _OVL2INFO_SETUPS, STACK_ARGS as _OVL2INFO_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2INFO_SETUPS)
STACK_ARGS.update(_OVL2INFO_STACK_ARGS)
from .ovl2_clues import SETUPS as _OVL2CL_SETUPS, STACK_ARGS as _OVL2CL_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2CL_SETUPS)
STACK_ARGS.update(_OVL2CL_STACK_ARGS)
from .ovl2_batcomp import SETUPS as _OVL2BC_SETUPS, STACK_ARGS as _OVL2BC_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2BC_SETUPS)
STACK_ARGS.update(_OVL2BC_STACK_ARGS)
from .ovl2_menu import SETUPS as _OVL2MN_SETUPS, STACK_ARGS as _OVL2MN_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2MN_SETUPS)
STACK_ARGS.update(_OVL2MN_STACK_ARGS)
from .ovl2_cam import SETUPS as _OVL2CAM_SETUPS, STACK_ARGS as _OVL2CAM_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2CAM_SETUPS)
STACK_ARGS.update(_OVL2CAM_STACK_ARGS)
from .ovl2_veh import SETUPS as _OVL2VEH_SETUPS, STACK_ARGS as _OVL2VEH_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2VEH_SETUPS)
STACK_ARGS.update(_OVL2VEH_STACK_ARGS)
from .ovl2_player import SETUPS as _OVL2PL_SETUPS, STACK_ARGS as _OVL2PL_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2PL_SETUPS)
STACK_ARGS.update(_OVL2PL_STACK_ARGS)
from .ovl2_player2 import SETUPS as _OVL2PL2_SETUPS, STACK_ARGS as _OVL2PL2_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2PL2_SETUPS)
STACK_ARGS.update(_OVL2PL2_STACK_ARGS)
from .ovl2_player3 import SETUPS as _OVL2PL3_SETUPS, STACK_ARGS as _OVL2PL3_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2PL3_SETUPS)
STACK_ARGS.update(_OVL2PL3_STACK_ARGS)
from .ovl2_player4 import SETUPS as _OVL2PL4_SETUPS, STACK_ARGS as _OVL2PL4_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2PL4_SETUPS)
STACK_ARGS.update(_OVL2PL4_STACK_ARGS)
from .ovl2_enemies import SETUPS as _OVL2EN_SETUPS, STACK_ARGS as _OVL2EN_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2EN_SETUPS)
STACK_ARGS.update(_OVL2EN_STACK_ARGS)
from .ovl2_enemies2 import SETUPS as _OVL2EN2_SETUPS, STACK_ARGS as _OVL2EN2_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2EN2_SETUPS)
STACK_ARGS.update(_OVL2EN2_STACK_ARGS)
from .ovl2_enemies3 import SETUPS as _OVL2EN3_SETUPS, STACK_ARGS as _OVL2EN3_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2EN3_SETUPS)
STACK_ARGS.update(_OVL2EN3_STACK_ARGS)
from .ovl2_hud import SETUPS as _OVL2HUD_SETUPS, STACK_ARGS as _OVL2HUD_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2HUD_SETUPS)
STACK_ARGS.update(_OVL2HUD_STACK_ARGS)
from .ovl2_script import SETUPS as _OVL2SCR_SETUPS, STACK_ARGS as _OVL2SCR_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2SCR_SETUPS)
STACK_ARGS.update(_OVL2SCR_STACK_ARGS)

from .ovl2_misc import SETUPS as _OVL2MISC_SETUPS, STACK_ARGS as _OVL2MISC_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2MISC_SETUPS)
STACK_ARGS.update(_OVL2MISC_STACK_ARGS)

from .ovl2_deep import SETUPS as _OVL2DEEP_SETUPS, STACK_ARGS as _OVL2DEEP_STACK_ARGS    # noqa: E402
SETUPS.update(_OVL2DEEP_SETUPS)
STACK_ARGS.update(_OVL2DEEP_STACK_ARGS)

from .render import SETUPS as _RENDER_SETUPS, STACK_ARGS as _RENDER_STACK_ARGS, DEEP_ARGS as _RENDER_DEEP_ARGS, DEEP_STACK, REAL_FOR    # noqa: E402
SETUPS.update(_RENDER_SETUPS)
STACK_ARGS.update(_RENDER_STACK_ARGS)
DEEP_ARGS.update(_RENDER_DEEP_ARGS)
