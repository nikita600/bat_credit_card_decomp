"""difftest setups for src/reimpl/ovl5/ovl5_batcomp2.c, part 3 (record viewer page and button handlers); merged by
difftest_setups_ovl5.py."""
from difftest_setups_ovl5 import _state

STACK_ARGS = {'LookupLevelPair': {1: 0, 2: 0}}


def _rec(ctx, n=3):
    rng = ctx.rng
    recs = []
    for _ in range(n):
        r = ctx.hscratch(0x20)
        for off in range(0, 0x20, 4):
            ctx.w32(r + off, rng.getrandbits(32))
        ctx.w16(r, rng.choice([0, 0x2000, 0x2018, 0x2028, 0x0042, 0x0080, 0x0180, 0x01C0, 0x0100, 0x8002, 0x0002,
                               0x2000 | (3 << 3), 0x2000 | (5 << 3), rng.getrandbits(16)]))
        recs.append(r)
    ctx.rets['GetEventRecord'] = lambda m: m.rng.choice(recs)
    return recs


def _page(ctx):
    """An object of the viewer: f20 is the page mode, f14 the record index, fA the scroll position."""
    rng = ctx.rng
    o = ctx.hscratch(0x30)
    for off in range(0, 0x30, 4):
        ctx.w32(o + off, rng.getrandbits(32))
    ctx.w16(o + 0x20, rng.choice([0, 1, 2, 3, 3, 4, 0xFFFF]))
    ctx.w16(o + 0xA, rng.choice([0, 0x10, 0x11, 0xFFF0, 0xFFF1, 0xFF00, 0x1234, 0x0100, 0xFE20, 0x1020, 0x1021, 0x10DE, 0x10DF, 0x10E0, 0x1220, 0x12DF, rng.getrandbits(16)]))
    ctx.w16(o + 8, rng.choice([0, 1, 2, 5, 0x100]))
    return o


def viewer(ctx):
    rng = ctx.rng
    st = _state(ctx, 0xA000)
    ctx.w16(st + 0x54A, rng.choice([0, 0, 0x20, 0xFFE0, 5, 0xFFFB, rng.getrandbits(16)]))
    for i in range(4):
        ctx.w16(st + 0x4E8 + 2 * i, rng.choice([0xFF, 0xFF, 0xFF, 0, 1, 7, rng.getrandbits(16)]))
        ctx.w16(st + 0x4F0 + 2 * i, rng.choice([0xFF, 0xFF, 1, 2, rng.getrandbits(16)]))
    ctx.w32(st + 0x4E4, ctx.hscratch(0x20))
    _rec(ctx, 4)
    tbl = ctx.sym['HintRecords']
    for off in range(0, 8 * 54, 2):
        ctx.w16(tbl + off, rng.choice([0, 1, 0x20, 0x40, 0xF0, 0x100, rng.getrandbits(16)]))
    for i in range(4):
        ctx.w16(ctx.sym['RecordImageTable'] + 2 * i, rng.getrandbits(16))
    b = ctx.hscratch(0xC0)
    for off in range(0, 0xC0, 4):
        ctx.w32(b + off, rng.getrandbits(32))
    ctx.w32(ctx.sym['DisplayedBuffer'], b)
    ctx.w32(ctx.sym['PrimitiveBufferCursor'], ctx.hscratch(0x40))
    ctx.w32(ctx.sym['CurrentOrderingTable'], ctx.hscratch(0x1000))
    ctx.w32(ctx.sym['PrimitiveCount'], rng.choice([0, 1, 255, 0xFFFFFFFF]))
    for n in ('View3dSpinX', 'View3dSpinY'):
        ctx.w16(ctx.sym[n], rng.choice([0, 6, 5, 7, 0xFFFA, 0xFFF9, 0xFFFB, 0x40, 0xFFC0, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['SpinAngle0'], rng.getrandbits(16))
    ctx.w16(ctx.sym['SpinAngle1'], rng.getrandbits(16))
    ctx.args[0] = _page(ctx)


def record_fn(ctx):
    """RecordButtonHandler / RecordTouchTest / BackButtonHandler(a, b): a->f14 is a record index."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(st + 0x540, rng.choice([0, 0x10, 0x20, 0x21, 0x7FF0, 0x40, 99, 100, 101, 0xFF9B, 0xFF9C, 0xFF9D, rng.getrandbits(16)]))
    ctx.w16(st + 0x542, rng.choice([0, 0x10, 0x30, 99, 100, 101, 0xFF9B, 0xFF9C, 0xFF9D, rng.getrandbits(16)]))
    a = ctx.hscratch(0x30)
    ctx.w16(a + 0x14, rng.getrandbits(16))
    ctx.args[0] = a
    if len(ctx.args) > 1:
        ctx.args[1] = ctx.hscratch(0x30)
    _rec(ctx, 4)
    ctx.rets['CanStartEvent'] = lambda m: m.rng.choice([0, 1, 1, 0x10000])
    ctx.w32(ctx.sym['GameFlags'], rng.choice([0, 4, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.rets['LookupLevelPair'] = lambda m: m.rng.choice([0, 1, 0x10000])
    ctx.rets['ArmEvent'] = lambda m: 0
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))
    ctx.w16(ctx.sym['EntryListCount'], rng.getrandbits(16))


def two_ptr(ctx):
    """ApplyStripChoice / PageDown / PageUp / LeaveViewerPage / EnterViewerPage / EnterStripPage(unused, b)."""
    rng = ctx.rng
    st = _state(ctx)
    ctx.w16(st + 0x4DA, rng.choice([0, 1, 0xFFFF]))
    ctx.w16(st + 0x1E, rng.getrandbits(16))
    b = ctx.hscratch(0x30)
    for off in range(0, 0x30, 4):
        ctx.w32(b + off, rng.getrandbits(32))
    ctx.w16(b + 0x20, rng.choice([0, 1, 3, 4, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(b + 0xA, rng.choice([0, 0x100, 0x1FF, 0x0200, 0x0301, 0x0001, rng.getrandbits(16)]))
    ctx.w16(b + 8, rng.choice([0, 1, 2, 3, 4, rng.getrandbits(8)]))
    ctx.w8(b + 0xA, rng.choice([0, 0, 1]) if rng.random() < 0.3 else ctx.r32(b + 0xA) & 0xFF)
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = b
    ctx.rets['GetCursorStep'] = lambda m: m.rng.choice([0, 8, -8 & 0xFFFFFFFF, 0x7FFF, 0xFFFF8000, m.rng.getrandbits(16)])
    ctx.w16(ctx.sym['EntryListPosition'], rng.getrandbits(16))
    ctx.w16(ctx.sym['ListScrollPhase'], rng.getrandbits(16))
    for n in ('Ovl5HookSlot2', 'Ovl5HookSlot3', 'Ovl5HookSlot4'):
        ctx.w32(ctx.sym[n], rng.getrandbits(32))
    ctx.w32(ctx.sym['BatcompEntries'], ctx.hscratch(200 * 0x1C + 8))
    ctx.rets['GetEventRecord'] = lambda m: 0 if m.rng.random() < 0.2 else b + 0x10


SETUPS = {
    'UpdateViewerPage': viewer,
    'RecordButtonHandler': record_fn,
    'RecordTouchTest': record_fn,
    'ApplyStripChoice': two_ptr,
    'PageDown': two_ptr,
    'PageUp': two_ptr,
    'LeaveViewerPage': two_ptr,
    'EnterViewerPage': two_ptr,
    'EnterStripPage': two_ptr,
    'BackButtonHandler': record_fn,
}
