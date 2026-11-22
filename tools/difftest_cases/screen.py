"""difftest setups for src/reimpl/text_8002CBE0.c (message box, frame end, overlay table, ordering table allocator).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _bufs(ctx, same_slots=True):
    """Two DrawBufs (0xB8 bytes) pointing at each other, with ordering table descriptors in slots 0..7
    (slot 4 is always present: it is the primitive pool)."""
    rng = ctx.rng
    a, b = ctx.hscratch(0xC0), ctx.hscratch(0xC0)
    present = [rng.random() < 0.5 for _ in range(8)]
    present[4] = True
    for buf, other in ((a, b), (b, a)):
        ctx.w32(buf + 0xB4, other)
        for i in range(8):
            if present[i]:
                o = ctx.hscratch(0x20)
                ctx.w32(o, ctx.hscratch(0x100))
                ctx.w32(o + 4, rng.choice([1, 2, 3, 0x10, rng.randrange(1, 0x40)]))
                for off in (8, 0xC, 0x10):
                    ctx.w32(o + off, rng.getrandbits(32))
                ctx.w32(buf + 0x94 + 4 * i, o)
    ctx.w32(ctx.sym['DisplayedBuffer'], a)
    ctx.w32(ctx.sym['DrawingBuffer'], b)
    return a, b


def frame_end(ctx):
    rng = ctx.rng
    _bufs(ctx)
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 5, 0x100, rng.getrandbits(16), rng.getrandbits(32)]))
    ctx.w32(ctx.sym['MaxPrimitiveCount'], rng.choice([0, 5, 0x100, rng.getrandbits(16), rng.getrandbits(32)]))


def message(ctx):
    """DrawMessageBox(flag)."""
    rng = ctx.rng
    _bufs(ctx)
    ctx.w16(ctx.sym['MessageFramesLeft'], rng.choice([0, 1, 2, 0x64, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['CurrentMessageString'], rng.choice([0, 0x80071CB8, ctx.hscratch(16), ctx.hscratch(16)]))
    ctx.w16(ctx.sym['PauseCountdown'], rng.choice([0, 1, 2, 3, 4, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['SecondMessageLine'], rng.choice([ctx.hscratch(16), 0x80071CB8]))
    for k in range(3):
        ctx.w8(ctx.sym['MessageBoxColour'] + k, rng.getrandbits(8))
    ctx.args[0] = rng.choice([0, 1, 0x10000, 0x10001, rng.getrandbits(32), 0, 1])


def request(ctx):
    """HandleMessageRequest(p): p[1] = message, p[2] = duration."""
    rng = ctx.rng
    p = ctx.hscratch(8)
    ctx.w8(p + 1, rng.choice([0, 1, 7, 0xF8, rng.getrandbits(8)]))
    ctx.w8(p + 2, rng.choice([0, 0, 1, 0x20, rng.getrandbits(8)]))
    ctx.args[0] = p
    ctx.w32(ctx.sym['GameState'], rng.choice([6, 6, 0xC, 1, 5, 7, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32) | (0x800 if rng.random() < 0.3 else 0))
    ctx.w16(ctx.sym['MessageFramesLeft'], rng.getrandbits(16))
    ctx.rets['GetScreenFxState'] = lambda m: m.rng.choice([1, 1, 0, 2, 0x10001, 3])


def overlay_table(ctx, aligned=False):
    """The three start/end pairs of OverlayAddressTable."""
    rng = ctx.rng
    base = ctx.sym['OverlayAddressTable']
    for i in range(3):
        start = 0x80090000 + (rng.getrandbits(16) << 2)
        ctx.w32(base + 8 * i, start)
        ctx.w32(base + 8 * i + 4, start + rng.choice([0, 0x7FF, 0x800, 0x801, 0x1234, rng.getrandbits(16), 0xFFFFFFF0 - start if rng.random() < 0.1 else 0x4000]))
    ctx.w32(ctx.sym['HeapAreaStart'], rng.getrandbits(24))
    ctx.w32(ctx.sym['HeapAreaEnd'], rng.getrandbits(32))


def load_by_idx(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 2, 3, 0xFFFF, 0x10001, 0xFFFFFFFF, rng.getrandbits(16)])
    ctx.rets['LoadOverlay'] = lambda m: m.rng.choice([0, 0, 1, 0xFFFFFFFF])


def ot_alloc(ctx):
    rng = ctx.rng
    blk = ctx.hscratch(0x400)
    ctx.args[0] = rng.choice([0, 1, 2, 0x400, rng.randrange(0, 0x100)])
    ctx.args[1] = rng.choice([0, 0x800, 0x13880, 0x18, rng.randrange(0, 0x1000)])
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.2 else blk
    for off in range(0, 0x30, 4):
        ctx.w32(blk + off, rng.getrandbits(32))


def bg_color(ctx):
    rng = ctx.rng
    p = ctx.hscratch(8)
    for k in range(3):
        ctx.w8(p + k, rng.getrandbits(8))
    ctx.args[0] = p


SETUPS = {
    'DrawMessageBox': message,
    'HandleMessageRequest': request,
    'EndFrame': frame_end,
    'ClearOrderingTables': frame_end,
    'SetupOverlays': overlay_table,
    'LoadOverlayByIndex': load_by_idx,
    'SizeOverlayAreas': overlay_table,
    'AllocOrderingTable': ot_alloc,
    'SetBackgroundColour': bg_color,
}

STACK_ARGS = {'QueueFlatQuad': {0: 0, 1: 8}}
