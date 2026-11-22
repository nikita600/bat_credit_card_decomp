"""difftest setups for src/reimpl/ovl6/ovl6_saveload.c (OVERLAY6, memory card save / load), run with `difftest.py -m ovl6`.

Merged into SETUPS / STACK_ARGS / DEEP_ARGS by tools/difftest_cases/registry.py. The game state is a 0x3900 byte slot buffer (SaveSlots),
the current card index (CurrentCardIndex), the text table TextStrings and the label area SlotLabels. The file level SDK calls are
NATIVE stubs in difftest.py (firstfile / nextfile / read / write / BuildCardPath / ListCardFiles / WriteBlockChecksums).
"""
import struct

D_AE8, D_AEC, D_AF0 = 0x80018AE8, 0x80018AEC, 0x80018AF0
D_TEXT, D_EMPTY, D_E20 = 0x80071DB8, 0x80071DE0, 0x80071E20
NAMES = [b'BASLUS-00393', b'BASLUS-00393A', b'XYZ', b'BASLUS-00393B', b'A']


def _rd(uc, v, n=0x40):
    return bytes(uc.mem_read(v & 0x1fffffff, n)).split(b'\0')[0]


def _info_bytes(uc, v):
    """The 0x100 byte info block that is written to the card: the size word and one checksum byte per 0x400 bytes."""
    size = struct.unpack('<I', bytes(uc.mem_read(v & 0x1fffffff, 4)))[0]
    return bytes(uc.mem_read(v & 0x1fffffff, 4 + min((size + 0x3FF) // 0x400, 0x20)))


STACK_ARGS = {
    'BuildCardPath': {2: 0},
    'firstfile': {0: lambda uc, v: _rd(uc, v), 1: 0},
    'nextfile': {0: 0},
    'open': {0: lambda uc, v: _rd(uc, v)},
    'erase': {0: lambda uc, v: _rd(uc, v)},
    'read': {1: 0},
    'write': {1: _info_bytes},
    'ListCardFiles': {0: 0, 3: 0},
    'CountCardFiles': {0: 0},
    'WriteBlockChecksums': {2: 0},
    'format': {0: lambda uc, v: _rd(uc, v)},
}
DEEP_ARGS = {'write': {1: 0x200}}


def _text(ctx, data):
    a = ctx.hscratch(0x40)
    ctx.wbytes(a, data + b'\0')
    return a


def _env(ctx, alloc=True, card=None):
    """Slot buffer with random slots, text table, labels, the current card and the stub results of the card functions."""
    rng = ctx.rng
    buf = ctx.hscratch(0x3900 + 0x10)
    data = bytearray(rng.randbytes(0x3900))
    for i in range(3):
        o = i * 0x12E0
        data[o:o + 2] = struct.pack('<H', rng.choice([0, 0, 1, 0x100, rng.getrandbits(16)]))
        data[o + 0xE3B:o + 0xE3F] = bytes([rng.choice([0, 1, 5, 99, 255]), rng.choice([0, 4, 5, 6, 23, 100, 255]),
                                            rng.choice([0, 7, 59, 255]), rng.choice([0, 8, 59, 255])])
    ctx.wbytes(buf, bytes(data))
    ctx.w32(D_AE8, buf if alloc and rng.random() > 0.15 else 0)
    ctx.w16(D_AEC, rng.choice([-1, 0, 1, 1, 0, -1]) if card is None else card)
    labels = ctx.sym.get('SlotLabels', 0x80018C9C)
    ctx.wbytes(labels, rng.randbytes(0x60))
    for i in range(0x1A):
        ctx.w32(D_TEXT + 4 * i, _text(ctx, rng.choice([b'SAVE', b'Card %d', b'', b'No card', bytes(rng.choice(b'abcXYZ ') for _ in range(8))])))
    ctx.w32(D_TEXT, _text(ctx, rng.choice(NAMES)))
    ctx.w32(D_EMPTY, _text(ctx, rng.choice([b'Empty', b'', b'-- free --'])))
    ctx.w32(D_E20, _text(ctx, rng.choice([b' Slot', b'', b': '])))
    for off in range(0, 0x20, 4):
        ctx.w32(0x8006A050 + off, rng.getrandbits(32))
    blocks = [ctx.hscratch(0x3900 + 0x10) for _ in range(2)]
    ctx.rets['AllocMemory'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice(blocks)
    ctx.rets['TestEvent'] = lambda m: m.rng.choice([1, 1, 0, 2, 0, 1])
    ctx.rets['_card_info'] = lambda m: m.rng.choice([0, 1, 1, 0])
    ctx.rets['_card_load'] = lambda m: m.rng.choice([0, 1, 1, 1])
    ctx.rets['open'] = lambda m: m.rng.choice([-1, -1, 3, 4, 0, 3]) & 0xffffffff
    ports = [D_AF0, D_AF0 + 16]
    ctx.rets['SelectCardPort'] = lambda m: 0 if m.rng.random() < 0.2 else m.rng.choice(ports)
    ctx.rets['StartCardStatusRequest'] = lambda m: m.rng.choice([0, 2, 3, 1, 0, 3])
    ctx.rets['WaitCardHardwareEvent'] = lambda m: m.rng.choice([0, 1, 2, 3, 3, 0])
    ctx.rets['WaitCardSoftwareEvent'] = lambda m: m.rng.choice([0, 1, 2, 3])
    ctx.rets['GetCardFreeBlocks'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x8000, 0x8001, 0x8005, 0xF, m.rng.getrandbits(16)])
    ctx.rets['WriteSaveFile'] = lambda m: m.rng.choice([0, 0, 0, 3, 5, 0xA, 1])
    ctx.rets['ReadSaveFile'] = lambda m: m.rng.choice([0, 0, 5, 3, 1, 6, 0xC])
    ctx.rets['GetSlotUsedWord'] = lambda m: m.rng.choice([0, 1, 0xFFFF, 0x100])
    ctx.rets['CountCardFiles'] = lambda m: m.rng.choice([0, 1, 2, 0xFFFF, 3])
    ctx.rets['DeleteCardFile'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['IsCardPortUsable'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['ReadCardOfPort'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['FormatCardPort'] = lambda m: m.rng.choice([0, 1, 5])
    return buf


def noargs(ctx):
    _env(ctx)


def idx_fn(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 0, 1, 2, 3, 0xFFFF])


def card_fn(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([-1, 0, 1, 0, 1, 2]) & 0xffffffff


def save(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 0, 1, 2, 3])
    ctx.args[1] = ctx.hscratch(0x200) if ctx.rng.random() < 0.5 else 0


def copy_out(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 0, 1, 2, 3])
    ctx.args[1] = ctx.hscratch(0x12E0 + 0x10)


def load(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([-1, 0, 1, 2])  & 0xffffffff
    ctx.args[1] = ctx.hscratch(0x200) if ctx.rng.random() < 0.5 else 0


def message(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice(list(range(0x14)) + [0x13, 0x14, -1, 0x80000000, 0xFFFFFFF0]) & 0xffffffff
    ctx.args[1] = ctx.hscratch(0x100)


def path(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1])
    ctx.args[1] = _text(ctx, ctx.rng.choice(NAMES))
    ctx.args[2] = ctx.hscratch(0x100)


def port_fn(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 0x10000, 0x10001]) & 0xffffffff


def chan_fn(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 0x10, 1, 0xFFFF0000, 0x20])


def table(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.randrange(0, 19)


def name_card(ctx):
    """func(name, card)"""
    _env(ctx)
    ctx.args[0] = _text(ctx, ctx.rng.choice(NAMES))
    ctx.args[1] = ctx.rng.choice([0, 1])


def card_name(ctx):
    """func(card, name)"""
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1])
    ctx.args[1] = _text(ctx, ctx.rng.choice(NAMES + [b'', b'BASLUS-00393 extra']))


def list_fn(ctx):
    _env(ctx)
    ctx.args[0] = ctx.hscratch(0x28 * 16)
    ctx.args[1] = _text(ctx, ctx.rng.choice(NAMES + [b'*']))
    ctx.args[2] = ctx.rng.choice([0, 1])
    if len(ctx.args) > 3:
        ctx.args[3] = ctx.hscratch(16)


def checksum(ctx):
    _env(ctx)
    p = ctx.hscratch(0x500)
    ctx.wbytes(p, ctx.rng.randbytes(0x500))
    ctx.args[0] = p
    ctx.args[1] = ctx.rng.choice([0, 1, 2, 5, 0x10, 0x3FF, 0x400, 0x401, 0x4FF, 0x500, -1 & 0xffffffff, -5 & 0xffffffff])


def sums(ctx):
    _env(ctx)
    p = ctx.hscratch(0x4000)
    ctx.wbytes(p, ctx.rng.randbytes(0x4000))
    ctx.args[0] = p
    ctx.args[1] = ctx.rng.choice([0, 1, 0x3FF, 0x400, 0x401, 0x7FF, 0x800, 0x801, 0xC00, 0x1000, 0x3900, -3 & 0xffffffff])
    ctx.args[2] = ctx.hscratch(0x40)


def pick(ctx):
    _env(ctx)
    ctx.args[0] = ctx.rng.choice([-1, 0, 1, 2, 3, 0x10000, 0xFFFF]) & 0xffffffff


def write_file(ctx):
    """WriteSaveFile(name, data, size, card, hdr)"""
    rng = ctx.rng
    _env(ctx)
    ctx.args[0] = _text(ctx, rng.choice(NAMES))
    data = ctx.hscratch(0x4000)
    ctx.wbytes(data, rng.randbytes(0x4000))
    ctx.args[1] = data
    ctx.args[2] = rng.choice([0, 1, 0x7F, 0x80, 0x81, 0x400, 0x1D00, 0x1D80, 0x3900, 0x2000 - 0x300, 0x2000 - 0x300 - 1, rng.randrange(0, 0x3900)])
    ctx.args[3] = rng.choice([0, 1, 0, 1, 0xFFFF])
    ctx.args[4] = ctx.hscratch(0x200) if rng.random() < 0.5 else 0
    ctx.wbytes(ctx.args[4] or data, rng.randbytes(0x200)) if ctx.args[4] else None


def read_file(ctx):
    """ReadSaveFile(name, buf, card, hdr)"""
    rng = ctx.rng
    _env(ctx)
    ctx.args[0] = _text(ctx, rng.choice(NAMES))
    ctx.args[1] = ctx.hscratch(0x3900 + 0x10)
    ctx.args[2] = rng.choice([0, 1, 0, 1, 0xFFFF])
    ctx.args[3] = ctx.hscratch(0x200) if rng.random() < 0.5 else 0


SETUPS = {
    'FreeSaveSlotBuffer': noargs,
    'ClearSaveSlot': lambda ctx: (_env(ctx), ctx.args.__setitem__(0, ctx.hscratch(0x12E0 + 0x10)),
                                  ctx.wbytes(ctx.args[0], ctx.rng.randbytes(0x12E0))),
    'ClearAllSaveSlots': noargs,
    'AllocSaveSlotBuffer': noargs,
    'BuildSlotLabels': noargs,
    'GetSlotLabel': idx_fn,
    'SaveSlotToCard': save,
    'CopySlotTo': copy_out,
    'LoadSaveFile': load,
    'FormatCardCritical': card_fn,
    'CheckCard': card_fn,
    'ReadCardCritical': card_fn,
    'GetSlotUsedWord': idx_fn,
    'FormatSaveResultMessage': message,
    'GetCurrentCard': noargs,
    'BuildCardPath': path,
    'WaitCardHardwareEvent': noargs,
    'WaitCardSoftwareEvent': noargs,
    'ClearCardHardwareEvents': noargs,
    'ClearCardSoftwareEvents': noargs,
    'StartCardStatusRequest': chan_fn,
    'ReadCardOfPort': port_fn,
    'GetSaveMessageText': table,
    'RefreshCardDirectory': name_card,
    'ListCardFiles': list_fn,
    'CountCardFiles': list_fn,
    'DeleteCardFile': name_card,
    'GetCardFreeBlocks': card_name,
    'FormatCardPort': port_fn,
    'ComputeChecksumByte': checksum,
    'WriteBlockChecksums': sums,
    'SelectCardPort': pick,
    'IsCardPortUsable': pick,
    'GetUsableCardMask': noargs,
    'WriteSaveFile': write_file,
    'ReadSaveFile': read_file,
}
