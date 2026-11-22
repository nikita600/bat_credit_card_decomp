"""difftest setups for src/reimpl/ovl2/ovl2_text_800A6388.c (OVERLAY2 option / debug menu, start position reader, camera
block reset), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.

The pad words are active low: a button is pressed when (PadButtons[0] & mask) == 0; the masks live behind PadButtons
(index 0x1E / 0x1F / 0x20 / 0x21 = PadMaskPrevious / 86 / 88 / 8A, 0x17 = D_80082B76, 0x1A / 0x1B = D_80082B7C / 7E, 0x22 / 0x23 =
D_80082B8C / 8E).
"""

STACK_ARGS = {}


def _cstring(ctx, text):
    p = ctx.hscratch(len(text) + 8)
    for k, ch in enumerate(text + b'\0'):
        ctx.w8(p + k, ch)
    return p


def _bit(ctx):
    return 1 << ctx.rng.randrange(16)


def _pad_masks(ctx, idxs):
    """One single-bit mask per index (some equal on purpose); returns the masks."""
    pad = ctx.sym['PadButtons']
    masks = {}
    for i in idxs:
        masks[i] = _bit(ctx)
        ctx.w16(pad + 2 * i, masks[i])
    return masks


def _pad_state(ctx):
    pad = ctx.sym['PadButtons']
    rng = ctx.rng
    ctx.w16(pad, rng.choice([0xFFFF, rng.getrandbits(16), rng.getrandbits(16) | rng.getrandbits(16)]))
    ctx.w16(pad - 2, rng.choice([0xFFFF, rng.getrandbits(16), rng.getrandbits(16) | rng.getrandbits(16)]))


def menu_text(ctx):
    """DrawMenuText(str): a string on the current line."""
    ctx.w16(ctx.sym['MenuLineY'], ctx.rng.randrange(-8, 0x100))
    ctx.args[0] = _cstring(ctx, b'Line ' + bytes([65 + ctx.rng.randrange(26)]))


def menu_pair(ctx):
    """DrawMenuLineWithValue(str, idx): the string of DebugMenuLabels[idx] is printed behind it."""
    rng = ctx.rng
    ctx.w16(ctx.sym['MenuLineY'], rng.randrange(-8, 0x100))
    for i in range(6):
        ctx.w32(ctx.sym['DebugMenuLabels'] + 4 * i, _cstring(ctx, b'v%d' % rng.randrange(100)))
    ctx.args[0] = _cstring(ctx, b'Key' + bytes([65 + rng.randrange(26)]))
    ctx.args[1] = rng.randrange(6)


def menu_mode(ctx):
    """DrawMenuLineMode(str, idx): idx 0 / 1 / 2 are the named cases (other values leave the buffer uninitialised)."""
    rng = ctx.rng
    ctx.w16(ctx.sym['MenuLineY'], rng.randrange(-8, 0x100))
    ctx.args[0] = _cstring(ctx, b'Opt' + bytes([65 + rng.randrange(26)]))
    ctx.args[1] = rng.randrange(3)


def level_set(ctx):
    """SetLevelFromMenu(idx): CurrentLevelNumber = low byte of LevelNumberTable[idx]."""
    rng = ctx.rng
    for i in range(40):
        ctx.w16(ctx.sym['LevelNumberTable'] + 2 * i, rng.getrandbits(16))
    ctx.args[0] = rng.randrange(40)


def menu_page(ctx):
    """DrawDebugMenuPage(on): the counter DebugMenuCounter steps when the held buttons PadHeldState[0] leave the masks released."""
    rng = ctx.rng
    ctx.w16(ctx.sym['DebugMenuCounter'], rng.choice([0, 1, 0x3F, 0x40, rng.getrandbits(16)]))
    _pad_masks(ctx, (0x1E, 0x1F))
    ctx.w16(ctx.sym['PadHeldState'], rng.choice([0xFFFF, rng.getrandbits(16), rng.getrandbits(16) | rng.getrandbits(16)]))
    ctx.args[0] = rng.choice([0, 1, 1, 0x10000, 0x10001, rng.getrandbits(16)])


def _entries(ctx):
    rng = ctx.rng
    base = ctx.sym['DebugMenuLines']
    for i in range(4):
        o = base + i * 0x1C
        obj = ctx.hscratch(4)
        ctx.w32(obj, rng.getrandbits(32))
        ctx.w32(o, obj)
        ctx.w32(o + 4, ctx.cb('PauseDrawFn'))
        ctx.w32(o + 8, ctx.cb('PauseInitFn'))
        mn = rng.randrange(-3, 4)
        mx = mn + rng.randrange(0, 5)
        cur = rng.choice([mn, mx, mn - 1, mx + 1, rng.randrange(mn, mx + 1)])
        prev = cur if rng.random() < 0.4 else rng.randrange(-4, 9)
        ctx.w32(o + 0xC, cur)
        ctx.w32(o + 0x10, prev)
        ctx.w32(o + 0x14, mn)
        ctx.w32(o + 0x18, mx)
    vals = [rng.randrange(-5, 12) for _ in range(4)]

    def init(m):
        # per machine counter: the original and the C run share `rets`
        k = getattr(m, 'init_calls', 0)
        m.init_calls = k + 1
        return vals[k % 4]
    ctx.rets['PauseInitFn'] = init


def menu_lines(ctx):
    """DrawDebugMenu(): the four lines, the selection and value changes by the pad, the init call on a changed value."""
    rng = ctx.rng
    _entries(ctx)
    ctx.w16(ctx.sym['DebugMenuCursor'], rng.randrange(4))
    ctx.w16(ctx.sym['MenuLineY'], rng.randrange(-8, 0x100))
    _pad_masks(ctx, (0x1E, 0x1F, 0x20, 0x21))
    ctx.w16(ctx.sym['PadButtons'], rng.choice([0xFFFF, 0xFFFF, rng.getrandbits(16), rng.getrandbits(16) & rng.getrandbits(16)]))


def pause_loop(ctx):
    """DebugPauseLoop(): frames run until the exit mask (index 0x23) is pressed, which the pad poll stub does at the N-th poll;
    the page counter DebugPage steps over the enabled pages of DebugPageEnabled."""
    rng = ctx.rng
    pad = ctx.sym['PadButtons']
    ctx.w8(ctx.sym['EffectModeBits'], rng.getrandbits(8))
    masks = _pad_masks(ctx, (0x17, 0x1A, 0x1B, 0x22, 0x23))
    pw = rng.choice([0xFFFF, rng.getrandbits(16) | masks[0x23]]) | masks[0x23]
    if rng.random() < 0.5:                       # page up released, page down pressed (wrap below 0)
        pw = (pw | masks[0x1A]) & ~masks[0x1B] if masks[0x1A] != masks[0x1B] else pw
    ctx.w16(pad, pw)
    ctx.w16(pad - 2, rng.choice([0xFFFF, rng.getrandbits(16), rng.getrandbits(16) | rng.getrandbits(16)]))
    ctx.rets['@pad_exit_after'] = rng.choice([1, 2, 3, 4, 6])
    ctx.rets['@pad_exit_value'] = rng.getrandbits(16) & ~masks[0x23] & 0xFFFF
    ctx.rets['@insn_limit'] = 600000
    on = rng.randrange(0x11)
    for i in range(0x11):
        ctx.w8(ctx.sym['DebugPageEnabled'] + i, 1 if (i == on or i == 0x10 or rng.random() < 0.5) else 0)
    if rng.random() < 0.3:                       # only the first pages and the last one enabled
        for i in range(2, 0x10):
            ctx.w8(ctx.sym['DebugPageEnabled'] + i, 0)
        ctx.w8(ctx.sym['DebugPageEnabled'] + 0x10, 1)
        ctx.w8(ctx.sym['DebugPageEnabled'] + 1, 1)
    ctx.w16(ctx.sym['DebugPage'], rng.choice([0, 0, 0, 1, 2, 0x10, rng.randrange(0x11)]))


def number_reader(ctx):
    """ReadNextDecimal(str): the text is either given or continues at the cursor NumberReaderCursor; digit runs of 0..40 characters."""
    rng = ctx.rng
    parts = []
    for _ in range(rng.randrange(1, 6)):
        parts.append(bytes(rng.choice(b'abc ,-;') for _ in range(rng.randrange(0, 4))))
        parts.append(bytes(rng.choice(b'0123456789') for _ in range(rng.choice([1, 2, 3, 5, 9, 31, 32, 40]))))
    if rng.random() < 0.5:
        parts.append(b'x')
    text = b''.join(parts)
    p = _cstring(ctx, text)
    if rng.random() < 0.5:
        ctx.args[0] = p
        ctx.w32(ctx.sym['NumberReaderCursor'], rng.choice([p, p + 1, 0x800F0000]))
    else:
        ctx.args[0] = 0
        ctx.w32(ctx.sym['NumberReaderCursor'], p + rng.randrange(len(text) + 1))


def start_pos(ctx):
    """LoadStartPointConfig(): the config text holds up to two numbers (or nothing)."""
    rng = ctx.rng
    n = rng.choice([0, 1, 2, 2, 3])
    words = [b'%d' % rng.choice([0, 1, 7, 100, 511, 512, 1023, 1024, 65535, 1 << 20, 1 << 31, rng.getrandbits(32)]) for _ in range(n)]
    ctx.rets['@cfg_text'] = rng.choice([b' ', b'', b'x']) + b' '.join(words)
    ctx.w32(ctx.sym['GameStateFlags'], rng.getrandbits(32))
    ctx.w32(ctx.sym['StartPosX'], rng.getrandbits(32))
    ctx.w32(ctx.sym['StartPosZ'], rng.getrandbits(32))


def camera_name(ctx):
    """DrawCameraModeLine(): the camera block (override at 0x88, mode at 0x86, record pointer at 0x38) comes from GetCameraBlock."""
    rng = ctx.rng
    blk = ctx.hscratch(0x90)
    modes = [0, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51,
             0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0xFF, 0x3F, 0x10, 0x8000, 0xFFFF]
    ctx.w16(blk + 0x88, rng.choice([0, modes[rng.randrange(len(modes))]]))
    ctx.w16(blk + 0x86, modes[rng.randrange(len(modes))])
    rec = ctx.hscratch(8)
    for i in range(8):
        ctx.w8(rec + i, rng.getrandbits(8))
    ctx.w32(blk + 0x38, rng.choice([0, rec, rec]))
    ctx.rets['GetCameraBlock'] = lambda m, v=blk: v


def cam_mode(ctx):
    """SetCameraField82(): the first camera block CameraObjects[0]."""
    ctx.w32(ctx.sym['CameraObjects'], ctx.hscratch(0x90))


def cam_reset(ctx):
    """ResetCameraBlock(block, slot): fill both with random bytes first so every cleared field shows."""
    rng = ctx.rng
    blk = ctx.hscratch(0x90)
    for i in range(0, 0x90, 4):
        ctx.w32(blk + i, rng.getrandbits(32))
    slot = ctx.hscratch(0x40)
    for i in range(0, 0x40, 4):
        ctx.w32(slot + i, rng.getrandbits(32))
    ctx.args[0] = blk
    ctx.args[1] = slot


def settings_restore(ctx):
    """RestoreSoundVideoSettings(block): the five parts are skipped by the bits 4, 8, 1, 2, 0x10 of OptionsChangedBits."""
    rng = ctx.rng
    blk = ctx.hscratch(0x12F0)
    for i in range(0x12D8, 0x12E0):
        ctx.w8(blk + i, rng.getrandbits(8))
    ctx.w16(ctx.sym['OptionsChangedBits'], rng.getrandbits(5))
    ctx.args[0] = blk


SETUPS = {
    'RestoreSoundVideoSettings': settings_restore,
    'DrawMenuText': menu_text,
    'DrawMenuLineWithValue': menu_pair,
    'DrawMenuLineMode': menu_mode,
    'SetLevelFromMenu': level_set,
    'DrawDebugMenuPage': menu_page,
    'DrawDebugMenu': menu_lines,
    'DebugPauseLoop': pause_loop,
    'ReadNextDecimal': number_reader,
    'LoadStartPointConfig': start_pos,
    'DrawCameraModeLine': camera_name,
    'SetCameraField82': cam_mode,
    'ResetCameraBlock': cam_reset,
}
