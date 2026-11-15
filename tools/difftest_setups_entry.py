"""difftest setups for src/reimpl/text_8002BFC0.c (program entry, loading screen hooks, frame timer event, text slots).

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
import struct


def _w16(m, addr, val):
    m.uc.mem_write(addr & 0x1fffffff, struct.pack('<H', val & 0xffff))


def _r16(m, addr):
    return struct.unpack('<H', bytes(m.uc.mem_read(addr & 0x1fffffff, 2)))[0]


def pad_wait(ctx):
    """func_8002C000: the first loop waits for the pad word to meet mask 0x3C, the second one while it meets mask
    0x46; the stubs of VSync / Core_Render_2 change the pad after a few frames so that both loops end."""
    rng = ctx.rng
    base = ctx.sym['D_80082B48']
    pad = rng.choice([0, 1, 0x10, 0x8000, rng.getrandbits(16), rng.getrandbits(16)])
    m3c = rng.choice([0, 1, 0x10, rng.getrandbits(16), rng.getrandbits(16)])
    m46 = rng.choice([0, 1, 0x10, 0x8000, rng.getrandbits(16), rng.getrandbits(16)])
    ctx.w16(base, pad)
    ctx.w16(base + 0x3C, m3c)
    ctx.w16(base + 0x46, m46)
    n1, n2 = rng.randrange(1, 5), rng.randrange(1, 5)

    def vsync(m):
        m.vs = getattr(m, 'vs', 0) + 1
        if m.vs >= n1:
            _w16(m, base, _r16(m, base) | m3c | (1 if m3c == 0 else 0))
            if m3c == 0:                       # never satisfiable by the mask: make the word meet a mask that is zero... end the run
                _w16(m, base + 0x3C, 0xFFFF)
        return 0

    def render(m):
        m.rn = getattr(m, 'rn', 0) + 1
        if m.rn >= n2:
            _w16(m, base, _r16(m, base) & ~m46)
        return 0

    ctx.rets['VSync'] = vsync
    ctx.rets['Core_Render_2'] = render


def bar(ctx):
    """func_8002C2D0: the loading bar counter D_80061C88 and the target D_80061C86."""
    rng = ctx.rng
    ctx.w16(ctx.sym['D_80061C86'], rng.choice([0, 0x64, 1, 5, 0x10, 0x20, 0x30, 0x80, rng.getrandbits(16), rng.randrange(0, 0x100)]))
    ctx.w16(ctx.sym['D_80061C88'], rng.choice([0, 0x10, 0x100, 0x400, rng.getrandbits(16), rng.randrange(0, 0x800)]))
    if rng.random() < 0.5:        # a distance right at the step thresholds
        c = rng.randrange(0, 0x400)
        ctx.w16(ctx.sym['D_80061C88'], (c << 4) | rng.getrandbits(4))
        ctx.w16(ctx.sym['D_80061C86'], c + rng.choice([0, 1, 0xB, 0xC, 0xD, 0x23, 0x24, 0x25, 0x40]))


def timer_cb(ctx):
    rng = ctx.rng
    ctx.w16(ctx.sym['D_80061C86'], rng.choice([0, 0, 1, 0x64, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['D_80061C88'], rng.getrandbits(16))


def timer_count(ctx):
    rng = ctx.rng
    ctx.w16(ctx.sym['D_80061C84'], rng.choice([0, 1, 2, 3, 0xFFFF, 0xFFFE, rng.getrandbits(16)]))
    ctx.w32(ctx.sym['D_80071C60'], rng.getrandbits(32))
    ctx.rets['OpenEvent'] = lambda m: m.rng.getrandbits(32)


def _slots(ctx):
    """The four text slots with random buffers, tables and generation counters."""
    rng = ctx.rng
    base = ctx.sym['Strings_SlotTable']
    for i in range(4):
        s = base + 20 * i
        tab = ctx.hscratch(0x100)
        for off in range(0, 0x100, 4):
            ctx.w32(tab + off, rng.getrandbits(32) | 1)
        ctx.w32(s, rng.choice([0, 0, ctx.hscratch(0x40), ctx.hscratch(0x40)]))
        ctx.w32(s + 4, tab)
        ctx.w32(s + 8, rng.getrandbits(32))
        ctx.w16(s + 0xC, rng.choice([0, 1, 2, 3, 4, 5, 0xFFFF]))
        ctx.w16(s + 0xE, rng.randrange(0, 0x10))
        ctx.w16(s + 0x10, rng.choice([0, 1, 2, 3, 4]))
        ctx.w8(s + 0x12, rng.getrandbits(8))
    ctx.w16(ctx.sym['D_80069DA4'], rng.choice([0, 1, 2, 3, 5, rng.getrandbits(16)]))


def free_slots(ctx):
    rng = ctx.rng
    _slots(ctx)
    ctx.args[0] = rng.choice([0, 1, 2, 3, 4, 5, 0xFF, 0x10000, 0x10003, rng.getrandbits(16), rng.getrandbits(32)])


def asset_size(ctx):
    rng = ctx.rng
    # the 4 byte selector is compared as a string: no stack garbage behind it (the two builds place it differently)
    ctx.wbytes(0x801F0000 - 0x100 - 0x200, bytes(0x200))
    ctx.rets['Mcd_GetSubFileSize'] = lambda m: m.rng.choice([0, 0x100, 0x20000, 0xffffffff, m.rng.getrandbits(32), m.rng.getrandbits(16)])


def load_texts(ctx):
    """func_8002C944(slot, str, id, kind, a, index, c)."""
    rng = ctx.rng
    s, tab, text = ctx.hscratch(0x20), ctx.hscratch(0x400), ctx.hscratch(0x100)
    pos = 0
    for _ in range(rng.choice([0, 1, 2, 3, 5])):
        n = rng.randrange(1, 7)
        for k in range(n):
            ctx.w8(text + pos + k, rng.randrange(1, 0x7F) | (0x80 if rng.random() < 0.1 else 0))
        ctx.w8(text + pos + n, 0)
        pos += n + 1
    ctx.w8(text + pos, 0)
    ctx.w32(ctx.sym['D_8006A084'], tab)
    ctx.args[0], ctx.args[1] = s, text
    ctx.args[4] = rng.choice([0, 1, 5, 0x40, rng.getrandbits(8)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    ctx.args[5] = rng.randrange(0, 7) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    ctx.args[6] = rng.choice([0, 1, 2, rng.getrandbits(16)]) | (rng.getrandbits(16) << 16 if rng.random() < 0.2 else 0)
    ctx.rets['Asset_Setup_2'] = lambda m: 0 if m.rng.random() < 0.85 else m.rng.choice([1, 2, 0xFFFFFFFF])


def forever(ctx):
    """func_8002BFC0 never returns: the third frame ends the run (as a call that does not return)."""
    def render(m):
        m.rn = getattr(m, 'rn', 0) + 1
        if m.rn >= 3:
            m.halted = True
            m.uc.emu_stop()
        return 0
    ctx.rets['Core_Render_2'] = render


SETUPS = {
    'func_8002BFC0': forever,
    'func_8002C000': pad_wait,
    'func_8002C2D0': bar,
    'func_8002C3C4': timer_cb,
    'func_8002C408': timer_count,
    'func_8002C490': timer_count,
    'func_8002C504': timer_count,
    'func_8002C5B4': free_slots,
    'func_8002C6C0': free_slots,
    'func_8002C6E0': free_slots,
    'func_8002C700': free_slots,
    'GetMcdAssetPtr': asset_size,
    'func_8002C944': load_texts,
}

STACK_ARGS = {}
