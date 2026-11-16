"""difftest setups for src/reimpl/ovl6/ovl6_saveload.c (OVERLAY6, memory card save / load), run with `difftest.py -m ovl6`.

Merged into SETUPS / STACK_ARGS / DEEP_ARGS by difftest_setups.py. The game state is a 0x3900 byte slot buffer (D_80018AE8),
the current card index (D_80018AEC), the text table D_80071DB8 and the label area D_80018C9C. The file level SDK calls are
NATIVE stubs in difftest.py (firstfile / nextfile / read / write / func_80017B84 / func_80017EB8 / func_800180E4).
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
    'func_80017B84': {2: 0},
    'firstfile': {0: lambda uc, v: _rd(uc, v), 1: 0},
    'nextfile': {0: 0},
    'open': {0: lambda uc, v: _rd(uc, v)},
    'erase': {0: lambda uc, v: _rd(uc, v)},
    'read': {1: 0},
    'write': {1: _info_bytes},
    'func_80017EB8': {0: 0, 3: 0},
    'func_80017F88': {0: 0},
    'func_800180E4': {2: 0},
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
    labels = ctx.sym.get('D_80018C9C', 0x80018C9C)
    ctx.wbytes(labels, rng.randbytes(0x60))
    for i in range(0x1A):
        ctx.w32(D_TEXT + 4 * i, _text(ctx, rng.choice([b'SAVE', b'Card %d', b'', b'No card', bytes(rng.choice(b'abcXYZ ') for _ in range(8))])))
    ctx.w32(D_TEXT, _text(ctx, rng.choice(NAMES)))
    ctx.w32(D_EMPTY, _text(ctx, rng.choice([b'Empty', b'', b'-- free --'])))
    ctx.w32(D_E20, _text(ctx, rng.choice([b' Slot', b'', b': '])))
    for off in range(0, 0x20, 4):
        ctx.w32(0x8006A050 + off, rng.getrandbits(32))
    blocks = [ctx.hscratch(0x3900 + 0x10) for _ in range(2)]
    ctx.rets['Memory_Alloc'] = lambda m: 0 if m.rng.random() < 0.15 else m.rng.choice(blocks)
    ctx.rets['TestEvent'] = lambda m: m.rng.choice([1, 1, 0, 2, 0, 1])
    ctx.rets['_card_info'] = lambda m: m.rng.choice([0, 1, 1, 0])
    ctx.rets['_card_load'] = lambda m: m.rng.choice([0, 1, 1, 1])
    ctx.rets['open'] = lambda m: m.rng.choice([-1, -1, 3, 4, 0, 3]) & 0xffffffff
    ports = [D_AF0, D_AF0 + 16]
    ctx.rets['func_8001818C'] = lambda m: 0 if m.rng.random() < 0.2 else m.rng.choice(ports)
    ctx.rets['func_80017D7C'] = lambda m: m.rng.choice([0, 2, 3, 1, 0, 3])
    ctx.rets['func_80017BC4'] = lambda m: m.rng.choice([0, 1, 2, 3, 3, 0])
    ctx.rets['func_80017C48'] = lambda m: m.rng.choice([0, 1, 2, 3])
    ctx.rets['func_80017FE4'] = lambda m: m.rng.choice([0, 1, 2, 3, 0x8000, 0x8001, 0x8005, 0xF, m.rng.getrandbits(16)])
    ctx.rets['func_800182F0'] = lambda m: m.rng.choice([0, 0, 0, 3, 5, 0xA, 1])
    ctx.rets['func_800188B8'] = lambda m: m.rng.choice([0, 0, 5, 3, 1, 6, 0xC])
    ctx.rets['func_800179B8'] = lambda m: m.rng.choice([0, 1, 0xFFFF, 0x100])
    ctx.rets['func_80017F88'] = lambda m: m.rng.choice([0, 1, 2, 0xFFFF, 3])
    ctx.rets['func_80017FB0'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['func_8001827C'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['func_80017DB0'] = lambda m: m.rng.choice([0, 1])
    ctx.rets['func_8001808C'] = lambda m: m.rng.choice([0, 1, 5])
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
    """func_800182F0(name, data, size, card, hdr)"""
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
    """func_800188B8(name, buf, card, hdr)"""
    rng = ctx.rng
    _env(ctx)
    ctx.args[0] = _text(ctx, rng.choice(NAMES))
    ctx.args[1] = ctx.hscratch(0x3900 + 0x10)
    ctx.args[2] = rng.choice([0, 1, 0, 1, 0xFFFF])
    ctx.args[3] = ctx.hscratch(0x200) if rng.random() < 0.5 else 0


SETUPS = {
    'func_800171E4': noargs,
    'func_80017228': lambda ctx: (_env(ctx), ctx.args.__setitem__(0, ctx.hscratch(0x12E0 + 0x10)),
                                  ctx.wbytes(ctx.args[0], ctx.rng.randbytes(0x12E0))),
    'func_8001724C': noargs,
    'func_800172C4': noargs,
    'func_8001734C': noargs,
    'func_80017430': idx_fn,
    'func_800174A4': save,
    'func_8001769C': copy_out,
    'func_800177EC': load,
    'func_800178CC': card_fn,
    'func_8001790C': card_fn,
    'func_80017978': card_fn,
    'func_800179B8': idx_fn,
    'func_80017A64': message,
    'func_80017B74': noargs,
    'func_80017B84': path,
    'func_80017BC4': noargs,
    'func_80017C48': noargs,
    'func_80017CCC': noargs,
    'func_80017D24': noargs,
    'func_80017D7C': chan_fn,
    'func_80017DB0': port_fn,
    'func_80017E44': table,
    'func_80017E5C': name_card,
    'func_80017EB8': list_fn,
    'func_80017F88': list_fn,
    'func_80017FB0': name_card,
    'func_80017FE4': card_name,
    'func_8001808C': port_fn,
    'func_800180BC': checksum,
    'func_800180E4': sums,
    'func_8001818C': pick,
    'func_8001827C': pick,
    'func_800182A0': noargs,
    'func_800182F0': write_file,
    'func_800188B8': read_file,
}
