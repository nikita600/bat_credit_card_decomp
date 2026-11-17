"""difftest setups for src/reimpl/ovl2/ovl2_player.c, part 4 (script commands, combo table, kind records), run with `difftest.py -m ovl2`.

Merged into SETUPS / STACK_ARGS by difftest_setups.py.
"""
from difftest_setups_ovl2_player2 import _pa, _rnd

STACK_ARGS = {}


def _scene(ctx, a):
    sc = ctx.hscratch(0x40)
    _rnd(ctx, sc, 0x40)
    ctx.w32(sc + 0x38, a)
    ctx.w32(ctx.sym['D_800D26F8'], sc)
    return sc


def _cmd(ctx, b1=None, b2=None, b3=None):
    rng = ctx.rng
    c = ctx.hscratch(8)
    ctx.w8(c, rng.getrandbits(8))
    ctx.w8(c + 1, rng.getrandbits(7) if b1 is None else b1)
    ctx.w8(c + 2, rng.getrandbits(7) if b2 is None else b2)
    ctx.w8(c + 3, rng.choice([0, 1, 2, 3]) if b3 is None else b3)
    return c


def place(ctx):
    """func_80099C58(cmd): level 0 / 0x10 / 0x11 do nothing, no scene object, mode 0 / 1 / other, the height tests around 0x7FFF."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    sc = _scene(ctx, a)
    if rng.random() < 0.1:
        ctx.w32(ctx.sym['D_800D26F8'], 0)
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x10, 0x11, 0x12, 3, 5, 0x20]))
    lst = ctx.hscratch(0x20)
    _rnd(ctx, lst, 0x20)
    ctx.w32(lst + 0xC, 0)
    ctx.w32(ctx.sym['D_800D2AB0'], lst)
    ctx.w32(a + 0x0, rng.getrandbits(32))
    ctx.w32(a + 0x8, rng.getrandbits(32))
    ctx.rets['func_800338DC'] = lambda m, v=rng.choice([0, 0x100, 0x7FFF, rng.getrandbits(16)]): v
    ctx.rets['func_80033B94'] = lambda m, v=rng.choice([0x7FFE, 0x7FFF, 0x8000, 0x8001, 0x200, 0x100, 0xFFFFF000]): v
    ctx.rets['func_80034F94'] = lambda m, v=rng.choice([0, 1]): v
    ctx.rets['func_80090994'] = lambda m, v=rng.choice([0, 0x7FFF, 0x8001, 0x300]): v
    ctx.args[0] = _cmd(ctx)


def step_flag(ctx):
    """func_8009A034 / func_8009A0A8(cmd): flag 1 of the scene player set or clear, the direction byte 0..3."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    _scene(ctx, a)
    ctx.w32(a + 0x58, rng.choice([0, 1, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(a + 0x30, rng.choice([0, ctx.hscratch(0x10)]))
    ctx.rets['func_800338DC'] = lambda m, v=rng.choice([0, 0x100, rng.getrandbits(16)]): v
    ctx.args[0] = _cmd(ctx, b1=rng.choice([0, 1, 2, 3, 4]))


def start_combo(ctx):
    """Start_player_combo(cmd): byte 1 >= 0x80 (handler call), below 0xE (the step loop with the record byte 6), above."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    _scene(ctx, a)
    tab = ctx.hscratch(0xC * 16)
    for i in range(16):
        ctx.w8(tab + i * 12 + 6, rng.choice([0, 1, 2, 3]))
    ctx.w32(d + 0x14, tab)
    for i in range(0x31):
        ctx.w32(ctx.sym['D_800CF608'] + 4 * i, ctx.cb('ScriptFn'))
    ctx.rets['func_8009B2B4'] = lambda m: 0
    ctx.args[0] = _cmd(ctx, b1=rng.choice([0, 1, 5, 0xD, 0xE, 0x20, 0x7F, 0x80, 0x81, 0x90, 0xB0, 0xB1, 0xFF]))


def hit_strength(ctx):
    """func_8009A360(a): the packed colour word h4A and the kind's colour bytes, flags 0x80 / 0x60, the energy f8C around zero."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    ctx.w16(a + 0x4A, rng.getrandbits(16))
    for off in (0x1F, 0x20, 0x21):
        ctx.w8(d + off, rng.choice([0, 1, 10, 20, 100, 255]))
    ctx.w32(d + 0x30, rng.choice([0, 0x80, 0x20, 0x40, 0x60, 0xE0, rng.getrandbits(32)]))
    ctx.w16(a + 0x8C, rng.choice([0, 1, -1, 100, -100, rng.getrandbits(16)]))
    ctx.args[0] = a


def hit_react(ctx):
    """func_8009A45C(p, e, c, _, x, mode): modes 6..14 and others, a hit slot with / without class 0x900, the kind with / without energy."""
    rng = ctx.rng
    p, pd, _ = _pa(ctx)
    obj, d, anim = _pa(ctx)
    e = ctx.hscratch(0x40)
    _rnd(ctx, e, 0x40)
    ctx.w32(e + 0x38, obj)
    c = ctx.hscratch(0x40)
    _rnd(ctx, c, 0x40)
    ctx.w16(c + 0x36, rng.choice([0x900, 0x100, 0x500, rng.getrandbits(16)]))
    ctx.w8(d + 0x26, rng.choice([0, 1, 50]))
    ctx.w16(p + 0x18, rng.choice([0, 1, -1, 100, -100, rng.getrandbits(16)]))
    ctx.w16(p + 0x1C, rng.choice([0, 1, -1, 100, -100, rng.getrandbits(16)]))
    ctx.rets['func_800C2D54'] = lambda m, v=rng.choice([0, 5, 1]): v
    ctx.rets['func_800C2D54'] = lambda m: 0
    ctx.args[0], ctx.args[1], ctx.args[2], ctx.args[3] = p, e, rng.choice([c, c, c, 0]), 0
    ctx.args[4] = rng.choice([0, 5, 10, 19, 20, 29, 30, 39, 40, 49, 50, 99, 255, rng.getrandbits(16)])
    ctx.args[5] = rng.choice([6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 5, 0x20, 0])


def knockback(ctx):
    """func_8009A71C(a): large knock-back speeds around the limit 0xC8."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    for off in (0x70, 0x72, 0x74):
        ctx.w16(a + off, rng.choice([0, 1, -1, 0xC8, -0xC8, 0xC9, -0xC9, 500, -500, 30000, -30000, rng.getrandbits(16)]))
    ctx.args[0] = a


def kind_copy(ctx):
    """func_8009AC88 / func_8009AD7C(def, src) and the three-record versions: random blocks."""
    rng = ctx.rng
    d = ctx.hscratch(0x60)
    _rnd(ctx, d, 0x60)
    s = ctx.hscratch(0x100)
    _rnd(ctx, s, 0x100)
    ctx.args[0] = d
    ctx.args[1] = s


def kind_copy3(ctx):
    s = ctx.hscratch(0x100)
    _rnd(ctx, s, 0x100)
    for i in range(0, 0x120, 4):
        ctx.w32(ctx.sym['D_800CF4E8'] + i, ctx.rng.getrandbits(32))
    ctx.args[0] = s


def combo_dec(ctx):
    ctx.w16(ctx.sym['D_800CF2EA'], ctx.rng.choice([0, 1, 2, 3, 0xFFFF, 100]))


def combo_step(ctx):
    """func_8009B07C(anim, id, rate, mode): step 0 / 1 / later, the animation call result, animation flags."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    _scene(ctx, a)
    ctx.w32(a + 0x58, rng.choice([0, 0x800000, rng.getrandbits(32)]))
    ctx.w16(anim, rng.choice([0, 0x800, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(anim + 8, rng.choice([0, 0, 1, 5]))
    ctx.w8(ctx.sym['D_800CF2E8'], rng.choice([0, 1, 2, 3, 4]))
    ctx.rets['func_80027DC4'] = lambda m, v=rng.choice([0, 1, 7]): v
    ctx.args[0] = anim
    ctx.args[1] = rng.getrandbits(16) | (rng.getrandbits(8) << 16 if rng.random() < 0.3 else 0)
    ctx.args[2] = rng.getrandbits(16)
    ctx.args[3] = rng.choice([0, 0, 1, 2, 3, 4]) | (0x10000 if rng.random() < 0.2 else 0)


def combo_ring_add(ctx):
    rng = ctx.rng
    ctx.w8(ctx.sym['D_800CF2E8'], rng.choice([0, 1, 2, 3, 4]))
    ctx.args[0] = rng.getrandbits(16)


def combo_count(ctx):
    """func_8009B224(): the ring of five ids with runs of the newest id."""
    rng = ctx.rng
    cur = rng.choice([0, 1, 2, 3, 4])
    ctx.w8(ctx.sym['D_800CF2E8'], cur)
    ids = [rng.choice([0, 0x41, 0x7F, 0x80, 0xFF, 7]) for _ in range(5)]
    same = rng.choice([0, 1, 2, 3, 4, 5])
    for k in range(5):
        if k < same:
            ids[(cur - k) % 5] = ids[cur]
    for k in range(5):
        ctx.w16(ctx.sym['D_800D2700'] + 2 * k, ids[k])


def combo_input(ctx):
    """func_8009B460(cmd): a list of the input moves D_800D26E0 that matches a prefix of a record of the kind's table."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    _scene(ctx, a)
    tab = ctx.hscratch(12 * 14)
    keys = []
    for i in range(14):
        n = rng.choice([1, 2, 3, 4, 5])
        kp = ctx.hscratch(8)
        ks = [rng.choice([1, 2, 3]) for _ in range(n)]
        for j, k in enumerate(ks):
            ctx.w8(kp + j, k)
        keys.append(ks)
        ctx.w8(tab + i * 12 + 6, n)
        ctx.w32(tab + i * 12 + 8, kp)
    ctx.w32(d + 0x14, tab)
    cnt = rng.choice([0, 0, 1, 2, 3, 4, 8, 9])
    ctx.w16(ctx.sym['D_800CF2EC'], cnt)
    pick = rng.choice(keys)
    for j in range(10):
        ctx.w16(ctx.sym['D_800D26E0'] + 2 * j, pick[j] if j < len(pick) and rng.random() < 0.8 else rng.choice([1, 2, 3, 4]))
    ctx.w16(ctx.sym['D_800CF2EA'], rng.choice([0, 1, 2, 3]))
    ctx.rets['func_8009B2B4'] = lambda m: 0
    ctx.args[0] = rng.choice([1, 2, 3, 4, pick[-1]])


def hit_handler(ctx):
    """func_8009A7F0(slot, a, kind): the state stack depth 2..9, states inside / outside 0xF..0x18, carry flag, shield flags, energy."""
    rng = ctx.rng
    a, d, anim = _pa(ctx)
    slot = ctx.hscratch(0x40)
    _rnd(ctx, slot, 0x40)
    ctx.w16(slot + 0x30, rng.choice([2, 3, 5, 9]))
    ctx.w16(slot + 0x32, rng.choice([0, 3, 0xE, 0xF, 0x10, 0x18, 0x19, 0x1B, rng.getrandbits(8)]))
    ctx.w32(a + 0x58, rng.choice([0, 4, 0x80000, 0x40, rng.getrandbits(32)]))
    ctx.w32(a + 0x4C, ctx.hscratch(0x40))
    ctx.w32(d + 0x30, rng.choice([0, 2, 8, 0xA, rng.getrandbits(32)]))
    ctx.w8(d + 0x26, rng.choice([0, 1, 5, 9, 10, 50, 0xFF]))
    ctx.w8(ctx.sym['D_800D28C8'], rng.getrandbits(8))
    ctx.w8(ctx.sym['D_800D28C7'], rng.choice([0, 0x20, 5]))
    ctx.w32(ctx.sym['Core_Flags'], rng.choice([0, 1, 2, rng.getrandbits(32)]))
    ctx.w16(ctx.sym['D_800CF0A2'], rng.choice([0, 1]))
    ctx.w16(anim, rng.choice([0, 0x80, 0x2, rng.getrandbits(16)]))
    for off in (0x70, 0x72, 0x74):
        ctx.w16(a + off, rng.getrandbits(16))
    ctx.args[0], ctx.args[1] = slot, a
    ctx.args[2] = rng.choice([0xC, 6, 7, 8, 9, 10, 11, 5, 0, rng.getrandbits(16)])


def carried_obj(ctx):
    """func_80095384 / 800953E4 / 8009544C / 800954B4(a, b): a carried object with a valid model block."""
    rng = ctx.rng
    a, d, anim = _pa(ctx, with_obj=True)
    o = ctx.r32(a + 0x4C)
    m = ctx.r32(o + 0x38)
    ctx.w32(m + 0x124, rng.choice([0x9D000, 0x9E000, 0x9DFFF, 0x10000000, 0, rng.getrandbits(32)]))
    ctx.w16(m + 0x11A, rng.choice([0, 0x5C, 0xFFA4, 0xFFE6, 0xFFE5, 0x19, 0x1A, 0x1B, rng.getrandbits(16)]))
    ctx.w16(m + 0x116, rng.getrandbits(16))
    ctx.w16(m + 0xF6, rng.choice([0, 0xF9, 0xFA, 0xFB]))
    ctx.w16(d + 0x24, rng.choice([0, 0x3B, 0x3C, 0x3D, 100]))
    ctx.args[0] = a
    if len(ctx.args) > 1:
        ctx.args[1] = ctx.hscratch(0x10)


def _none(ctx):
    pass


SETUPS = {
    'ovl2:func_800956AC': _none,
    'func_80099C58': place,
    'func_8009A034': step_flag,
    'func_8009A0A8': step_flag,
    'Start_player_combo': start_combo,
    'func_8009A360': hit_strength,
    'func_8009A45C': hit_react,
    'func_8009A71C': knockback,
    'func_8009AC88': kind_copy,
    'func_8009AD7C': kind_copy,
    'func_8009AE70': kind_copy3,
    'func_8009AEC8': kind_copy3,
    'func_8009B030': combo_dec,
    'func_8009B07C': combo_step,
    'func_8009B1DC': combo_ring_add,
    'func_8009B224': combo_count,
    'func_8009B460': combo_input,
    'func_8009A7F0': hit_handler,
    'func_80095384': carried_obj,
    'func_800953E4': carried_obj,
    'func_8009544C': carried_obj,
    'func_800954B4': carried_obj,
}
