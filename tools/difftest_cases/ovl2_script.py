"""difftest setups for the map script interpreter of src/reimpl/ovl2/ovl2_text_8009B620.c (OVERLAY2 0x800A0BE0-0x800A2548:
command handlers, ScriptSlotState, event start helpers, mission state), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""

STACK_ARGS = {}

VARS = 0x800D28A0     # Var(n), 256 bytes
FLAGS = 0x800D29A8    # Flag(n), 8 words


def _vars(ctx):
    rng = ctx.rng
    for i in range(0x100):
        ctx.w8(VARS + i, rng.choice([0, 1, 2, 3, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    for i in range(8):
        ctx.w32(FLAGS + 4 * i, rng.getrandbits(32))


def _cmd(ctx, op=None, a=None, b=None, c=None):
    rng = ctx.rng
    p = ctx.hscratch(8)
    vals = [op if op is not None else rng.getrandbits(8)]
    for v in (a, b, c):
        vals.append(v if v is not None else rng.choice([0, 1, 2, 3, 4, 5, 0x10, 0x7F, 0x80, 0xFF, rng.getrandbits(8)]))
    ctx.wbytes(p, bytes(vals))
    return p, vals


def _script(ctx, n=None):
    """A script: u16 count, u16 0, count x 4 byte commands."""
    rng = ctx.rng
    n = n if n is not None else rng.choice([0, 1, 2, 3, 5, 8, 20])
    p = ctx.hscratch(4 + 4 * max(n, 1))
    ctx.w16(p, n)
    ctx.w16(p + 2, 0)
    for i in range(n):
        ctx.w32(p + 4 + 4 * i, rng.getrandbits(32))
    return p


def _anims(ctx, n=256):
    rng = ctx.rng
    base = ctx.hscratch(12 * n)
    for i in range(n):
        o = base + 12 * i
        ctx.w16(o, rng.choice([0, 1, 5, 0xFF, 0x100, 0x17F, rng.getrandbits(9)]))
        ctx.w16(o + 2, rng.choice([0, 1, 0x7F, 0x80, 0x81, 0xFF, 0xFFFF, rng.getrandbits(8)]))
        ctx.w16(o + 4, rng.getrandbits(16))
        ctx.w16(o + 6, rng.getrandbits(16))
        ctx.w32(o + 8, 0)
    return base


def _fsm(ctx, sp=None, state=None):
    """A script slot (Fsm, 0x3C bytes) with a random stack."""
    rng = ctx.rng
    f = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(f + off, rng.getrandbits(32))
    ctx.w16(f + 0x30, sp if sp is not None else rng.randrange(0, 6))
    ctx.w16(f + 0x32, state if state is not None else rng.choice([3, 0x19, 0x1A, 0x1B, 0x10]))
    for i in range(9):
        ctx.w32(f + 0xC + 4 * i, rng.choice([0, 1, 2, 3, 0x1A, 0x1B, 0xFF, 0x100, 0x10001, rng.getrandbits(32)]))
    return f


def _piece(ctx, nscripts=None):
    """A map piece: scripts at 0x25C (256 pointers), animation table at 0x660, count at 0x220, cell at 0x02."""
    rng = ctx.rng
    p = ctx.hscratch(0x6A8)
    for off in range(0, 0x6A8, 4):
        ctx.w32(p + off, rng.getrandbits(32))
    for i in range(256):
        ctx.w32(p + 0x25C + 4 * i, 0 if rng.random() < 0.1 else _script(ctx) if i < 8 or rng.random() < 0.05 else 0)
    anims = _anims(ctx)
    ctx.w32(p + 0x660, anims)
    ctx.w16(p + 0x220, rng.choice([0, 1, 2, 5, 12]))
    return p


def _evs(ctx, piece, anim=None):
    rng = ctx.rng
    s = ctx.hscratch(0x28)
    num = rng.choice([0, 1, 2, 3, 4, 5, 7])
    scr = ctx.r32(piece + 0x25C + 4 * num)
    if scr == 0:
        scr = _script(ctx)
        ctx.w32(piece + 0x25C + 4 * num, scr)
    cnt = ctx.r32(scr) & 0xFFFF
    line = rng.choice([0, 1, cnt, max(cnt - 1, 0), rng.randrange(0, cnt + 1)])
    ctx.w32(s, scr)
    ctx.w32(s + 4, scr + 4 + 4 * line)
    ctx.w16(s + 8, line)
    ctx.w16(s + 0xA, rng.getrandbits(16))
    ctx.w16(s + 0xC, num)
    ctx.w32(s + 0x10, piece)
    for off in (0x14, 0x18, 0x1C, 0x20):
        ctx.w32(s + off, rng.getrandbits(32))
    if anim is None:
        anim = ctx.r32(piece + 0x660) + 12 * rng.randrange(0, 256) if rng.random() < 0.7 else 0
    ctx.w32(s + 0x24, anim)
    return s


def _slot_in_anims(ctx, piece):
    """Give a few animation records a slot link (a Fsm) so the resume / park branches are reached."""
    rng = ctx.rng
    anims = ctx.r32(piece + 0x660)
    for i in range(256):
        if rng.random() < 0.5:
            ctx.w32(anims + 12 * i + 8, _fsm(ctx, sp=rng.randrange(2, 7)))


def _queue(ctx):
    q = ctx.hscratch(0x10)
    ctx.w32(ctx.sym['ScriptSlotList'], q)
    return q


def _new_slot(ctx):
    """AllocFileSlot hands out a slot whose request points to a script block (or NULL)."""
    rng = ctx.rng
    slot = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(slot + off, rng.getrandbits(32))
    blk = ctx.hscratch(0x28)
    ctx.w32(slot + 0x38, blk)
    ctx.rets['AllocFileSlot'] = lambda m, v=(slot if rng.random() < 0.85 else 0): v


def handler(ctx):
    """A script command handler (cmd, slot): random command bytes, variables, flags, piece, script, slot stack."""
    rng = ctx.rng
    _vars(ctx)
    _queue(ctx)
    _new_slot(ctx)
    piece = _piece(ctx)
    _slot_in_anims(ctx, piece)
    f = _fsm(ctx)
    ctx.w32(f + 0x38, _evs(ctx, piece))
    cmd, vals = _cmd(ctx, a=rng.choice([0, 1, 2, 3, 5, 0xFF, rng.getrandbits(8)]))
    ctx.args[:2] = [cmd, f]


def handler_rel(ctx):
    """Var comparisons: operator 0..3 (sometimes out of range) and values close to the variable."""
    handler(ctx)
    rng = ctx.rng
    cmd = ctx.args[0]
    a = rng.getrandbits(8)
    v = rng.getrandbits(8)
    ctx.w8(VARS + a, v)
    c = rng.choice([v, v, (v + 1) & 0xFF, (v - 1) & 0xFF, rng.getrandbits(8)])
    ctx.wbytes(cmd, bytes([ctx.ram[cmd - 0x80000000], a, rng.choice([0, 1, 2, 3, 0, 1, 2, 3, 4, 0xFF]), c]))


def handler_rel_var(ctx):
    handler_rel(ctx)
    rng = ctx.rng
    cmd = ctx.args[0]
    b = ctx.ram[cmd + 3 - 0x80000000]
    c = rng.getrandbits(8)
    ctx.w8(VARS + c, b)
    ctx.w8(cmd + 3, c)


def handler_goto(ctx):
    """Goto-line commands: the condition hits often, the target line lies around the end of the script."""
    handler(ctx)
    rng = ctx.rng
    cmd, f = ctx.args[0], ctx.args[1]
    s = ctx.r32(f + 0x38)
    piece = ctx.r32(s + 0x10)
    num = ctx.r32(s + 0xC) & 0xFFFF
    cnt = ctx.r32(ctx.r32(piece + 0x25C + 4 * num)) & 0xFFFF
    a = rng.getrandbits(8)
    v = rng.getrandbits(8)
    ctx.w8(VARS + a, v)
    ln = rng.choice([0, cnt, cnt + 1, max(cnt - 1, 0), rng.getrandbits(8)]) & 0xFF
    ctx.wbytes(cmd + 1, bytes([a, rng.choice([v, v, (v + 1) & 0xFF]), ln]))
    if rng.random() < 0.5:   # flag form: line in byte 2
        ctx.w8(cmd + 2, ln)


def handler_event(ctx):
    """Goto event / Goto if flag: the target script exists with a few commands."""
    handler(ctx)
    rng = ctx.rng
    cmd, f = ctx.args[0], ctx.args[1]
    s = ctx.r32(f + 0x38)
    piece = ctx.r32(s + 0x10)
    for k in (1, 3):
        n = ctx.ram[cmd + k - 0x80000000]
        if ctx.r32(piece + 0x25C + 4 * n) == 0:
            ctx.w32(piece + 0x25C + 4 * n, _script(ctx))


def handler_anim(ctx):
    """Animation commands: the index is below the record count, the power around 0x80."""
    handler(ctx)
    rng = ctx.rng
    cmd, f = ctx.args[0], ctx.args[1]
    a = rng.choice([0, 1, 2, 5, 0xFF, rng.getrandbits(8)])
    ctx.w8(cmd + 1, a)
    ctx.w8(cmd + 2, rng.choice([0, 1, 2, 0x10, 0x50, 0x63, 0x64, 0x7F, 0x80, 0x81, 0xFF, rng.getrandbits(8)]))
    s = ctx.r32(f + 0x38)
    if rng.random() < 0.3:
        ctx.w32(s + 0x24, 0)
    elif rng.random() < 0.5:
        anims = ctx.r32(ctx.r32(s + 0x10) + 0x660)
        ctx.w32(s + 0x24, anims + 12 * a)
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 49, 50, 98, 99, 100, m.rng.getrandbits(16)])


def handler_stop(ctx):
    """Stop event (a): a slot list with event slots of several scripts / cells, the caller among them sometimes."""
    handler(ctx)
    rng = ctx.rng
    cmd, f = ctx.args[0], ctx.args[1]
    s = ctx.r32(f + 0x38)
    a = rng.choice([0, 1, 2, 0xFF])
    ctx.w8(cmd + 1, a)
    cell = ctx.r32(s + 8) >> 16
    q = ctx.r32(ctx.sym['ScriptSlotList'])
    slots = []
    for _ in range(rng.choice([0, 1, 2, 4, 6])):
        if rng.random() < 0.15 and f not in slots:
            sl = f
        else:
            sl = ctx.hscratch(0x40)
            e = ctx.hscratch(0x28)
            ctx.w32(sl + 0x38, e)
            ctx.w16(e + 0xA, rng.choice([cell, cell, cell + 1]))
        ctx.w16(sl + 0x36, rng.choice([0xC00 | a, 0xC00 | a, 0xD00 | a, 0xC00 | (a + 1) & 0xFF, rng.getrandbits(16)]))
        slots.append(sl)
    for i, sl in enumerate(slots):
        ctx.w32(sl, slots[i + 1] if i + 1 < len(slots) else 0)
    ctx.w32(q, slots[0] if slots else 0)
    ctx.w32(q + 8, rng.getrandbits(32))


def interp(ctx):
    """ScriptSlotState(slot): a script of random commands, handler table pointing at a callback stub with random
    result codes, all wait / park states."""
    rng = ctx.rng
    handler(ctx)
    f = ctx.args[1]
    s = ctx.r32(f + 0x38)
    scr = _script(ctx, rng.choice([0, 1, 3, 6, 20]))
    cnt = ctx.r32(scr) & 0xFFFF
    for i in range(cnt):
        ctx.w8(scr + 4 + 4 * i, rng.choice([0, 1, 0x32, 0x81, 0x82, 0xFF, rng.randrange(0, 0x82)]))
    line = rng.choice([0, 0, 1, cnt, rng.randrange(0, cnt + 1)])
    ctx.w32(s, scr)
    ctx.w32(s + 4, scr + 4 + 4 * line)
    ctx.w16(s + 8, line)
    tbl = ctx.sym['ScriptHandlerTable']
    for i in range(0x82):
        ctx.w32(tbl + 4 * i, ctx.cb('GameCmdFn'))
    ctx.rets['GameCmdFn'] = lambda m: m.rng.choice([0, 1, 2, 3, 3, 3, 4, 5, 0x13, 0x10, 0xF])
    if rng.random() < 0.15:   # a long loop of 'go on' results reaches the 0x100 budget
        ctx.rets['GameCmdFn'] = lambda m: m.rng.choice([0, 0, 0, 3])
    ctx.w16(f + 0x32, rng.choice([3, 0x1A, 0x19, 0x1B, 0x1B, 2, 0x18, 0x1C]))
    sp = rng.randrange(2, 9)
    ctx.w16(f + 0x30, sp)
    ctx.w32(f + 0xC + 4 * (sp - 1), rng.choice([0, 1, 2, 3, 0x10000, 0x10001, rng.getrandbits(32)]))
    ctx.args[0] = f


def interp_cb(ctx):
    """ScriptSlotCallback(slot): the map word of the script's cell (low nibble 0xF = no piece)."""
    interp(ctx)
    rng = ctx.rng
    s = ctx.r32(ctx.args[1] + 0x38)
    cell = rng.randrange(0x40, 0x7FFF)
    ctx.w16(s + 0xA, cell)
    ctx.w32(0x80010000 + 4 * cell, rng.choice([0xF, 0xFFFFFFFF, 0, 3, rng.getrandbits(32)]))
    ctx.args[0] = ctx.args[1]


def start(ctx):
    """StartPieceScript(piece, queue, n, pos, anim)."""
    rng = ctx.rng
    _vars(ctx)
    _new_slot(ctx)
    piece = _piece(ctx)
    n = rng.choice([0, 1, 2, 7, 0xFF, 0xFFFF, 0x10005, rng.getrandbits(8)])
    ctx.w32(piece + 0x258, rng.choice([0, _script(ctx)]))     # script 'n = -1' (0xFFFF)
    pos = rng.choice([0, ctx.hscratch(0x10)])
    if pos:
        for off in (0, 4, 8):
            ctx.w32(pos + off, rng.getrandbits(32))
    anim = rng.choice([0, ctx.r32(piece + 0x660) + 12 * rng.randrange(0, 12)])
    ctx.args[:5] = [piece, rng.getrandbits(32), n, pos, anim]


def start_anim(ctx):
    """StartAnimLoopScript(piece, queue, idx)."""
    start(ctx)
    rng = ctx.rng
    ctx.args[2] = rng.choice([0, 1, 2, 5, 0x10003, rng.getrandbits(8)])


def start_obj(ctx):
    """StartObjectScript(obj, queue, n): the object's cell word picks one of the 8 world objects."""
    rng = ctx.rng
    _new_slot(ctx)
    obj = ctx.hscratch(0x40)
    for off in range(0, 0x40, 4):
        ctx.w32(obj + off, rng.getrandbits(32))
    cell = rng.randrange(0x40, 0x7FFF)
    ctx.w16(obj + 0x2A, cell)
    k = rng.choice([0, 1, 3, 7, 0xF])
    ctx.w32(0x80010000 + 4 * cell, (rng.getrandbits(28) << 4) | k)
    n = rng.choice([0, 1, 2, 0xFF, 0x1FF, rng.getrandbits(8)])
    if k != 0xF:
        o = 0x800791D8 + 0x6A8 * k
        for i in range(256):
            ctx.w32(o + 0x25C + 4 * i, 0)
        ctx.w32(o + 0x25C + 4 * (n & 0xFF), rng.choice([0, _script(ctx)]))
    ctx.args[:3] = [obj, rng.getrandbits(32), n]


def anim_power(ctx):
    """StartPieceAnimationLoops(piece): records with power around the chance limits."""
    start(ctx)
    ctx.args[:1] = [ctx.args[0]]
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 49, 50, 98, 99, 100, m.rng.getrandbits(16)])
    ctx.rets['StartAnimLoopScript'] = lambda m: 0


def chance(ctx):
    rng = ctx.rng
    ctx.args[0] = rng.choice([0, 1, 50, 98, 99, 100, 101, 0x80, 0xFFFF, 0x10005, rng.getrandbits(8)])
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 49, 50, 98, 99, 100, 0x10031, m.rng.getrandbits(16)])


def piece_start(ctx):
    """StartPieceScripts(piece): mission state from GetLevelMissionState."""
    start(ctx)
    ctx.rets['GetLevelMissionState'] = lambda m: m.rng.getrandbits(8)


def start_all(ctx):
    """StartScriptInAllPieces(n): world objects with word 4 zero or not."""
    rng = ctx.rng
    ctx.w16(ctx.sym['WorldObjectCount'], rng.choice([0, 1, 3, 8]))
    for k in range(8):
        ctx.w32(0x800791D8 + 0x6A8 * k + 4, rng.choice([0, 0, 1, 0x10000]))
    ctx.args[0] = rng.choice([0, 2, 4, 0xFF, 0x10004, rng.getrandbits(8)])


def mission_state(ctx):
    """GetLevelMissionState(level): level table, current level, mission timer bytes, GameState."""
    rng = ctx.rng
    base = ctx.sym['MissionLevelTableRound0']
    lv = rng.getrandbits(8)
    for i in range(0x18):
        ctx.w16(base + 4 * i, rng.choice([lv, lv | 0x1000, rng.getrandbits(16), lv | 0x100]) if rng.random() < 0.3 else rng.getrandbits(16))
    cur = ctx.hscratch(4)
    ctx.w8(cur, rng.choice([lv, lv, (lv + 1) & 0xFF]))
    ctx.w32(ctx.sym['CurrentLevelRecord'], cur)
    c2 = rng.choice([0, 0, 1, 5, 6, 0xFF])
    ctx.w8(ctx.sym['MissionProgress'], c2)
    ctx.w8(ctx.sym['D_800D28F7'], rng.choice([0, c2, (c2 - 1) & 0xFF, (c2 + 1) & 0xFF, 0xFF]))
    ctx.w32(ctx.sym['GameState'], rng.choice([0, 3, 11, 12, 13, 14]))
    ctx.args[0] = rng.choice([lv, lv, lv | 0x10000, (lv + 1) & 0xFF])


def clear_range(ctx):
    rng = ctx.rng
    _vars(ctx)
    lo = rng.choice([0, 1, 5, 31, 32, 0xFE, 0xFF, rng.getrandbits(8)])
    hi = rng.choice([lo, lo + 1, lo - 1 if lo else 0, lo + 40, 0xFF, rng.getrandbits(8)])
    ctx.args[:2] = [lo | rng.choice([0, 0x10000]), hi | rng.choice([0, 0x10000])]


def compare(ctx):
    """CompareScriptValues(a, op, b): operators 0..3 and others, bytes with high garbage."""
    rng = ctx.rng
    a = rng.getrandbits(8)
    b = rng.choice([a, (a + 1) & 0xFF, (a - 1) & 0xFF, rng.getrandbits(8)])
    hi = lambda: rng.choice([0, 0, 0x100, 0xFFFF00])
    ctx.args[:3] = [a | hi(), rng.choice([0, 1, 2, 3, 4, 0xFF, 0x100]) | hi(), b | hi()]


def goto_event(ctx):
    """JumpToScriptLine(cmd, slot, n, line): line around the end of script n."""
    handler_event(ctx)
    rng = ctx.rng
    f = ctx.args[1]
    piece = ctx.r32(ctx.r32(f + 0x38) + 0x10)
    n = rng.choice([0, 1, 2, 5, 7])
    scr = ctx.r32(piece + 0x25C + 4 * n)
    if scr == 0:
        scr = _script(ctx)
        ctx.w32(piece + 0x25C + 4 * n, scr)
    cnt = ctx.r32(scr) & 0xFFFF
    ctx.args[2:4] = [n | rng.choice([0, 0x10000]), rng.choice([0, cnt, cnt + 1, max(cnt - 1, 0), 0x10000 | max(cnt - 1, 0)])]


SETUPS = {'CompareScriptValues': compare, 'JumpToScriptLine': goto_event}
for _n in ('ScriptIllegalOpcode', 'ScriptDebugMarker', 'ScriptPressKey', 'ScriptWaitFlag', 'ScriptTerminateIfFlag', 'ScriptLoopBegin',
           'ScriptLoopEnd', 'ScriptWaitTenths', 'ScriptWaitSeconds', 'ScriptWaitFrames', 'ScriptVarAdd', 'ScriptVarAddVars',
           'ScriptVarRandom', 'ScriptVarSub', 'ScriptVarSet', 'ScriptVarCopy', 'ScriptSetFlag', 'ScriptClearFlag',
           'ScriptToggleFlag', 'ScriptStartEvent', 'ScriptDisableEvent', 'ScriptSetFrame', 'ScriptSetFrameRandomWait', 'ScriptFullDebugging'):
    SETUPS[_n] = handler
SETUPS.update({
    'ScriptWaitVarCompare': handler_rel,
    'ScriptTerminateIfVar': handler_rel,
    'ScriptTerminateIfVarVar': handler_rel_var,
    'ScriptStopEvent': handler_stop,
    'ScriptGotoEvent': handler_event,
    'ScriptGotoEventIfFlag': handler_event,
    'ScriptIfVarEqualGoto': handler_goto,
    'ScriptIfVarNotEqualGoto': handler_goto,
    'ScriptIfFlagSetGoto': handler_goto,
    'ScriptIfFlagClearGoto': handler_goto,
    'ScriptStartAnim': handler_anim,
    'ScriptForceAnim': handler_anim,
    'ScriptAnimPowerAdd': handler_anim,
    'ScriptAnimPowerSub': handler_anim,
    'ScriptAnimPowerSet': handler_anim,
    'ScriptResetAnim': handler_anim,
    'ScriptSlotState': interp,
    'ScriptSlotCallback': interp_cb,
    'StartPieceScript': start,
    'StartAnimLoopScript': start_anim,
    'StartObjectScript': start_obj,
    'StartPieceAnimationLoops': anim_power,
    'ResolveAnimPower': chance,
    'StartPieceScripts': piece_start,
    'StartScriptInAllPieces': start_all,
    'GetLevelMissionState': mission_state,
    'ClearScriptVars': clear_range,
    'ClearScriptFlags': clear_range,
})
