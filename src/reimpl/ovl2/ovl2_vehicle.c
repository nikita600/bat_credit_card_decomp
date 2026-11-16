/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion */
/* OVERLAY2.OVL 0x800ACA3C-0x800B3000: the vehicle (state machine, steering, ground contact and the object spawner of the
 * vehicle level). */
#include "ovl2.h"

int Veh_HitTest(void *a, const Vec3 *b, FileSlot *owner) __asm__("func_8009178C");
void Veh_Probe(void *self, Actor *t, void *owner, void *out) __asm__("func_80091CD0");

typedef struct Q4 {
    s16 h[4];
} Q4;

// 0x800AC780
/* Spawns the object of the type `type` (0..10, anything else is a fatal error) through func_800AC034 at (x, z) with the
 * yaw `yaw` on the scene actor: the type is first mapped to a row of D_800D1320 (in the game mode D_800D28C3 == 2 the types
 * 4, 6, 8, 9, 10 give row 0 and 5, 7 give row 1; otherwise 0 gives row 4 and 1 gives row 5, other types keep their number).
 * Only rows 5 and 7, or any row while byte 0 of func_800B2EA8 is below 4, are spawned. The new slot is queued
 * (func_800507C8 on D_800D2ABC) and prepared (func_800B3018); returns it, or 0. */
FileSlot *func_800AC780(int type, int x, int z, int yaw)
{
    u32 s0 = type;
    u32 s1 = (u16)type;
    FileSlot *slot;

    if (s1 >= 0xB) {
        CORE_FAIL(D_8008EAF8, 0xDC9);
    }
    if (D_800D28C3[0] == 2) {
        switch (s1) {
        case 4:
        case 6:
        case 8:
        case 9:
        case 10:
            s0 = 0;
            break;
        case 5:
        case 7:
            s0 = 1;
            break;
        default:
            break;
        }
    } else if (s1 == 0) {
        s0 = 4;
    } else if (s1 == 1) {
        s0 = 5;
    }
    if ((u8)func_800B2EA8(0) < 4 || (u16)s0 == 5 || (u16)s0 == 7) {
        VehSpawn *row = &D_800D1320[(u16)s0];

        slot = func_800AC034(row->kind, *(void **)((u8 *)D_800D26F8[0] + 0x38), row->mode, x, z, (s16)yaw);
        if (slot == 0) {
            return 0;
        }
        func_800507C8((u32)D_800D2ABC, slot);
        func_800B3018(slot->request);
        return slot;
    }
    return 0;
}

// 0x800AC914
/* Contact between two objects: when one of them (a `b`'s request block, or `d`) is of visibility class 10 it is the
 * `strong` one, and the one that equals the scene actor's f4C is the `hit` one; then func_800C8E50 is called for the pair
 * (hit with 0x14 and the strong one with 0x200, or hit alone with 1). */
void func_800AC914(FileSlot *a, FileSlot *b, int unused, void *d)
{
    u8 *scene = *(u8 **)((u8 *)D_800D26F8[0] + 0x38);
    FileSlot *strong = 0;
    FileSlot *hit = 0;
    FileSlot *other = 0;

    if ((ObjVisible(b->request) & 0xFF) == 10) {
        strong = b;
    } else if ((ObjVisible(d) & 0xFF) == 10) {
        strong = a;
    }
    if ((u32)a == *(u32 *)(scene + 0x4C)) {
        hit = a;
        other = b;
    } else if ((u32)b == *(u32 *)(scene + 0x4C)) {
        hit = b;
        other = a;
    }
    if (strong) {
        if (hit) {
            func_800C8E50(strong, 0, 0x200, 5);
            func_800C8E50(hit, other, 0x14, 5);
        }
    } else if (hit) {
        func_800C8E50(hit, other, 1, 5);
    }
}

// 0x800ACA3C
/* Sets the halfword 0xDE of the vehicle to 30 * value / 512 (rounded towards zero). */
void func_800ACA3C(Veh *v, int value)
{
    v->fDE = (value * 30) / 512;
}

// 0x800ACA60
/* Distance test: takes the difference q - p in x and z, halves both until |dx| + |dz| fits 16 bits, and when dx * dx +
 * dz * dz is below *limit stores p and q in *outP / *outQ and the new square in *limit. Returns 1 for a hit, 0 otherwise. */
u32 func_800ACA60(const Vec3 *p, const Vec3 *q, s32 *outP, s32 *outQ, int *limit)
{
    int dx = q->x - p->x;
    int dz = q->z - p->z;
    int sq;

    while ((dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz) > 0xFFFF) {
        dx = dx / 2;
        dz = dz / 2;
    }
    sq = dx * dx + dz * dz;
    if (sq < *limit) {
        *outP = (s32)p;
        *outQ = (s32)q;
        *limit = sq;
        return 1;
    }
    return 0;
}

// 0x800ACB14
/* Steering from a contact: the vector from `p1` to `p0`... in x and z is projected on the unit vector perpendicular
 * (OuterProduct0 with D_800D134C, VectorNormal) to `dir`; the projection, scaled by `gain` and divided by fF2 * (the
 * dimension f20) + 1, is added to the steering f11A (halved when ObjVisible is 0) and the result is clamped to +-0x12C. */
void func_800ACB14(Veh *v, const s32 *p2, const s32 *p1, Vec3 *dir, int gain)
{
    Vec3 n;
    int dx, dz, px, pz, den, t, s;

    OuterProduct0(dir, &D_800D134C, &n);
    VectorNormal(&n, &n);
    dx = p1[0] - p2[0];
    px = dx * n.x;
    dz = p1[2] - p2[2];
    pz = dz * n.z;
    den = v->fF2 * v->f34->f20;
    t = (s16)((px >> 12) + (pz >> 12)) * 2;
    s = (s16)gain * t / (den + 1);
    if ((ObjVisible(v) & 0xFF) == 0) {
        s = s >> 1;
    }
    s = v->f11A + s;
    if (s >= 0x12D) {
        s = 0x12C;
    }
    if (s < -0x12C) {
        s = -0x12C;
    }
    v->f11A = s;
}

// 0x800ACC6C
/* Collision response between two vehicles (the slots `a` and `b`): ignored when `b` is missing or in state 0x1F, when the two
 * are further apart than 0x2800 (func_8002DE2C) or when their boxes (min / max of the corner records 0x48.. of the two
 * vehicles) are separated in both axes. The corner points of the two (records 0x88 .. 0xC8, 16 byte stride) are paired
 * with func_800ACA60, which keeps the closest pair below the sum of the half widths: the hit points p / q. The push is
 * split by the weights (flag 0x100 makes a vehicle immovable, else the halfword 0xF2): both vehicles are moved apart along
 * the normal (halfwords 0x40 / 0x44, and 8 times that into 0x20 / 0x24), steered away (func_800ACB14), b remembers a in
 * 0xD8, dust is made in the middle (func_800CC980), shake and sound start (func_800ACA3C, func_80042508) and depending on
 * the flag 0x4000 either the other vehicle is hurt (func_800C8E50) or func_800AC914 decides; a visible one gets the
 * contact record func_800B3740. */
void func_800ACC6C(FileSlot *a, FileSlot *b)
{
    Veh *va;
    Veh *vb;
    s32 box[8];
    s32 *p = 0;
    s32 *q = 0;
    int lim;
    int half;
    int w1, w2;
    Vec3 n;
    int len, depth, dx, dz, ax, az, bx, bz, g0, g1;
    int a0, a1;
    struct {
        u16 kind;
        u16 pad[3];
        FileSlot *who;
    } rec;

    if (b == 0 || b->state == 0x1F) {
        return;
    }
    va = (Veh *)a->request;
    vb = (Veh *)b->request;
    if (func_8002DE2C(va, vb) >= 0x2801) {
        return;
    }
#define VX(v, o) (*(s32 *)((u8 *)(v) + (o)))
#define MAX2(x, y) ((x) < (y) ? (y) : (x))
#define MIN2(x, y) ((y) < (x) ? (y) : (x))
#define PT(v, o) ((Vec3 *)((u8 *)(v) + (o)))
    box[0] = MAX2(MAX2(VX(va, 0x48), VX(va, 0x58)), MAX2(VX(va, 0x68), VX(va, 0x78)));
    box[1] = MIN2(MIN2(VX(va, 0x48), VX(va, 0x58)), MIN2(VX(va, 0x68), VX(va, 0x78)));
    box[2] = MAX2(MAX2(VX(va, 0x50), VX(va, 0x60)), MAX2(VX(va, 0x70), VX(va, 0x80)));
    box[3] = MIN2(MIN2(VX(va, 0x50), VX(va, 0x60)), MIN2(VX(va, 0x70), VX(va, 0x80)));
    box[4] = MAX2(MAX2(VX(vb, 0x48), VX(va, 0x58)), MAX2(VX(vb, 0x68), VX(va, 0x78)));
    box[5] = MIN2(MIN2(VX(vb, 0x48), VX(va, 0x58)), MIN2(VX(vb, 0x68), VX(va, 0x78)));
    box[6] = MAX2(MAX2(VX(vb, 0x50), VX(va, 0x60)), MAX2(VX(vb, 0x70), VX(va, 0x80)));
    box[7] = MIN2(MIN2(VX(vb, 0x50), VX(va, 0x60)), MIN2(VX(vb, 0x70), VX(va, 0x80)));
    if (box[0] < box[5] || box[4] < box[1]) {
        if (box[2] < box[7] || box[6] < box[3]) {
            return;
        }
    }
    half = ((s16)va->f34->f1C >> 1) + ((s16)vb->f34->f1C >> 1);
    lim = half * half;
    func_800ACA60(PT(va, 0xA8), PT(vb, 0xB8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xA8), PT(vb, 0xA8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xA8), PT(vb, 0xC8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xC8), PT(vb, 0xA8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xC8), PT(vb, 0xB8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xB8), PT(vb, 0xA8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xB8), PT(vb, 0xC8), (s32 *)&p, (s32 *)&q, &lim);
    func_800ACA60(PT(va, 0xB8), PT(vb, 0xB8), (s32 *)&p, (s32 *)&q, &lim);
    if ((ObjVisible(vb) & 0xFF) == 0) {
        func_800ACA60(PT(va, 0xA8), PT(vb, 0x88), (s32 *)&p, (s32 *)&q, &lim);
        func_800ACA60(PT(va, 0xA8), PT(vb, 0x98), (s32 *)&p, (s32 *)&q, &lim);
        func_800ACA60(PT(va, 0xB8), PT(vb, 0x88), (s32 *)&p, (s32 *)&q, &lim);
        func_800ACA60(PT(va, 0xB8), PT(vb, 0x98), (s32 *)&p, (s32 *)&q, &lim);
    } else if ((ObjVisible(va) & 0xFF) == 0) {
        func_800ACA60(PT(va, 0x88), PT(vb, 0xA8), (s32 *)&p, (s32 *)&q, &lim);
        func_800ACA60(PT(va, 0x98), PT(vb, 0xA8), (s32 *)&p, (s32 *)&q, &lim);
        func_800ACA60(PT(va, 0x88), PT(vb, 0xB8), (s32 *)&p, (s32 *)&q, &lim);
        func_800ACA60(PT(va, 0x98), PT(vb, 0xB8), (s32 *)&p, (s32 *)&q, &lim);
    }
    if (p == 0) {
        return;
    }
    if (va->f116 & 0x100) {
        a0 = 1;
        a1 = 0;
    } else if (vb->f116 & 0x100) {
        a0 = 0;
        a1 = 1;
    } else {
        a0 = (u16)va->fF2;
        a1 = (u16)vb->fF2;
    }
    w2 = ((s16)a1 << 12) / (s16)(a0 + a1);
    n.x = q[0] - p[0];
    n.y = 0;
    n.z = q[2] - p[2];
    w1 = 0x1000 - w2;
    len = func_8002E7E0(&n);
    depth = half - len;
    dx = (depth * n.x) >> 12;
    dz = (depth * n.z) >> 12;
    g0 = (s16)w2;
    g1 = (s16)w1;
    ax = (dx * g0) >> 12;
    az = (dz * g0) >> 12;
    bx = (dx * g1) >> 12;
    bz = (dz * g1) >> 12;
    len = (s16)len;
    va->f40 = va->f40 - ax;
    va->f44 = va->f44 - az;
    vb->f40 = vb->f40 + bx;
    vb->f44 = vb->f44 + bz;
    func_800ACB14(va, p, (s32 *)va, &n, len);
    n.x = -n.x;
    n.y = -n.y;
    n.z = -n.z;
    func_800ACB14(vb, q, (s32 *)vb, &n, len);
    va->f20 = va->f20 - (ax << 3);
    va->f24 = va->f24 - (az << 3);
    vb->f20 = vb->f20 + (bx << 3);
    vb->f24 = vb->f24 + (bz << 3);
    vb->fD8 = (u32)a;
    n.x = (q[0] + p[0]) >> 1;
    n.z = (q[2] + p[2]) >> 1;
    n.y = vb->y + 0x200;
    func_800CC980(&n, 0xB);
    if (vb->fDE != 0) {
        return;
    }
    func_800ACA3C(vb, 0x100);
    func_800ACA3C(va, 0x100);
    if (*(s32 *)&vb->f54 == 0) {
        func_80042508(vb, 3);
        *(s32 *)&vb->f54 = 5;
    } else if (*(s32 *)&va->f54 == 0) {
        func_80042508(va, 3);
        *(s32 *)&va->f54 = 5;
    }
    if (va->f116 & 0x4000) {
        func_800C8E50(b, 0, 0x201, 5);
    } else if (vb->f116 & 0x4000) {
        func_800C8E50(a, 0, 0x201, 5);
    } else {
        func_800AC914(b, a, (int)vb, vb);
    }
    rec.who = 0;
    if ((ObjVisible(vb) & 0xFF) == 0) {
        rec.who = a;
    }
    if ((ObjVisible(va) & 0xFF) == 0) {
        rec.who = b;
    }
    if (rec.who != 0) {
        rec.kind = 0xA;
        func_800B3740(&rec, 1);
    }
}

// 0x800AD570
/* Probably the check whether the vehicle is in a lane change at the edge of the road: if the block row / column of
 * `pos` is within 0x14..0x2C for the lane kind (b109) and the lane difference to D_800D2AE2 is +-4, a fast enough vehicle
 * (speed > 0x99999) gets its steering f11A set from fF4 (sign by the side); then state 2 and the kind of b10A are set. */
void func_800AD570(Veh *v, const s32 *pos)
{
    int d = (s8)D_800D2AE2 - v->b10A;
    int bx = (pos[0] >> 9) & 0x3F;
    int bz = (pos[2] >> 9) & 0x3F;
    int k = v->b109;

    if (k == 0 || k == 4) {
        if ((u32)(bz - 0x14) < 0x19) {
            goto hit;
        }
        k = v->b109;
    }
    if (k == 2) {
        if ((u32)(bx - 0x14) < 0x19) {
            goto hit;
        }
    }
    if (k == 6) {
        if ((u32)(bx - 0x14) < 0x19) {
            goto hit;
        }
    }
    {
        int e = (s16)d;
        if (e < 0) {
            e = -e;
        }
        if (e != 4) {
            return;
        }
    }
hit:
    {
        int e = (s16)d;
        if (e < 0) {
            e = -e;
        }
        if (e != 4) {
            goto done;
        }
    }
    if (v->f124 > 0x99999) {
        int x = (v->x >> 9) & 0x3F;
        int z = (v->z >> 9) & 0x3F;
        int a = (u16)v->fF4;

        switch (v->b109) {
        case 0:
            v->f11A = a;
            if (!(x < 0x20)) {
                v->f11A = -a;
            }
            break;
        case 2:
            v->f11A = a;
            if (!(z < 0x20)) {
                v->f11A = -a;
            }
            break;
        case 4:
            v->f11A = a;
            if (x < 0x20) {
                v->f11A = -a;
            }
            break;
        case 6:
            v->f11A = a;
            if (z < 0x20) {
                v->f11A = -a;
            }
            break;
        default:
            v->f11A = a;
            break;
        }
    }
done:
    v->b104 = 2;
    v->b109 = v->b10A;
}

// 0x800AD720
/* Picks a random number 0..29 and, by the block type (byte 3 of the block record under the vehicle: 0x13, 0x33, 0x53,
 * 0x73, 0x93, 0xB3), a kind / count pair, and spawns the matching objects through func_800ABC50. Other block types do
 * nothing. */
void func_800AD720(u8 *obj, Veh *v)
{
    u32 r = (u8)func_8004F924();
    u32 n = r % 30;
    int kind = 0;
    int w;

    switch (v->f30[3]) {
    case 0x13:
        w = 0;
        if (n < 10) {
            kind = 3;
        } else if (n < 20) {
            kind = 0;
        } else {
            kind = 1;
        }
        break;
    case 0x53:
        w = 1;
        kind = (n < 15) ? 3 : 1;
        break;
    case 0x73:
        w = 1;
        kind = (n < 15) ? 0 : 1;
        break;
    case 0x33:
        w = 1;
        kind = (n < 15) ? 3 : 0;
        break;
    case 0x93:
        w = 2;
        kind = 0;
        break;
    case 0xB3:
        w = 2;
        kind = 1;
        break;
    default:
        return;
    }
    func_800ABC50(kind, 0, obj, (u8 *)v, w);
}

// 0x800AD8AC
/* Looks up the upper halfword of map table word `cell` (D_80010000) and tests the bit that belongs to the direction
 * `dir` (0: 8, 2: 1, 4: 4, 6: 2); returns 1 when it is set. Odd directions always return 1. */
int func_800AD8AC(int cell, int dir)
{
    u32 mask;

    switch ((u8)dir) {
    case 0:
        mask = 8;
        break;
    case 2:
        mask = 1;
        break;
    case 4:
        mask = 4;
        break;
    case 6:
        mask = 2;
        break;
    default:
        return 1;
    }
    return (*(u16 *)((u8 *)D_80010002 + ((s16)cell << 2)) & mask) != 0;
}

// 0x800AD978
/* Looks through the four direction codes in row `row` of the table D_800D1300 (4 bytes per row) and returns the first
 * one that func_800AD8AC accepts for the map cell `cell`; 0 when none does. */
u8 func_800AD978(int cell, int row)
{
    u8 *codes = D_800D1300 + ((u8)row << 2);
    u8 i = 0;
    u8 code;

    do {
        code = codes[i];
        if ((u16)func_800AD8AC((s16)cell, code) != 0) {
            return code;
        }
        i++;
    } while (i < 4);
    return 0;
}

// 0x800ADA0C
/* In the states 0, 4 and 7 with a low speed (D_800D2AD8 < 0x2800) and a small turn (|D_800D2ADE| < 0x300) takes the
 * point in front of the scene actor (offset 3 * sin / cos of D_800D12FC scaled by its halfword 0x1C), stores the
 * angle to it (func_8002E3B4) in f106, enters state 7 and sets flag 0x20. Always returns 0. */
int func_800ADA0C(Veh *v)
{
    s32 vec[3];
    u8 *a2;
    int s;
    int ang;

    if (!(v->b104 == 0 || v->b104 == 4 || v->b104 == 7)) {
        return 0;
    }
    if (D_800D2AD8 >= 0x2800) {
        return 0;
    }
    s = D_800D2ADE;
    if ((s < 0 ? -s : s) >= 0x300) {
        return 0;
    }
    ang = D_800D12FC;
    a2 = *(u8 **)((u8 *)D_800D26F8[0] + 0x38);
    vec[0] = *(s32 *)a2 + (*(s16 *)(a2 + 0x1C) * (D_80062C50[ang & 0xFFF] * 3) >> 12);
    vec[2] = *(s32 *)(a2 + 8) + (*(s16 *)(a2 + 0x1C) * (D_80062C50[((s16)ang + 0x400) & 0xFFF] * 3) >> 12);
    vec[1] = *(s32 *)(a2 + 4);
    v->f106 = func_8002E3B4(v, vec);
    v->b104 = 7;
    v->f116 |= 0x20;
    return 0;
}

// 0x800ADB74
/* Vehicle state handler (probably the first of the idle / driving states): sets fE8, lets func_800AF900 look at the scene
 * actor, advances the counter f3E when 600 * (f3E + 1) is below f120 and func_800B7D14 reports 1 for the world object, and
 * after f120 exceeds 0x960 switches fE8 to 0x233000 with the flag 0x10. Always returns 0. */
int func_800ADB74(Veh *v)
{
    v->fE8 = 0x133000;
    func_800AF900(*(Veh **)((u8 *)D_800D26F8[0] + 0x38), v);
    if ((v->f3E + 1) * 600 < v->f120) {
        if ((u16)func_800B7D14(v->f2C, v) == 1) {
            v->f3E = v->f3E + 1;
        }
    }
    if (v->f120 > 0x960) {
        v->fE8 = 0x233000;
        v->f116 |= 0x10;
    }
    return 0;
}

// 0x800ADC44
/* Vehicle state handler: runs func_800B19B0 and func_800B1838(.., 0x1B); when the turn D_800D2ADE is near -0x800 (within
 * 0x200) and the lanes D_800D2AE1 / D_800D2AE2 agree at a speed above 0x1400, a speed above 0x1E00 also sets the flag
 * 0x10 and a random fE8 (table D_800D2B38 << 12, plus 0xFFFB4000); otherwise clears the flag 0x10. Always returns 0. */
int func_800ADC44(Veh *v)
{
    int t;

    func_800B19B0(v);
    t = D_800D2ADE + 0x800;
    if ((t < 0 ? -t : t) < 0x200) {
        if ((s8)D_800D2AE1 == (s8)D_800D2AE2 && D_800D2AD8 > 0x1400) {
            func_800B1838(v, 0x1B);
            if (D_800D2AD8 <= 0x1E00) {
                return 0;
            }
            v->f116 |= 0x10;
            v->fE8 = (*(s16 *)(D_800D2B38 + (u8)func_800ABD58() * 32) << 12) + 0xFFFB4000;
            return 0;
        }
    }
    v->f116 &= 0xFFEF;
    return 0;
}

// 0x800ADD50
/* Vehicle state handler: runs func_800B19B0 and func_800B1838(.., 0x23); with the turn D_800D2ADE within 0x200 of -0x800,
 * equal lanes and a speed above 0x1E00 enters state 8 (fE8 = 0, steering f11A = fF4) and returns 1; otherwise below the
 * speed 0xA00 sets the flag 0x10 and a random fE8 (plus 0x19000), else clears the flag. Returns 0 then. */
int func_800ADD50(Veh *v)
{
    int t;

    func_800B19B0(v);
    func_800B1838(v, 0x23);
    t = D_800D2ADE + 0x800;
    if ((t < 0 ? -t : t) < 0x200) {
        if ((s8)D_800D2AE1 == (s8)D_800D2AE2 && D_800D2AD8 > 0x1E00) {
            v->b104 = 8;
            v->fE8 = 0;
            v->f11A = v->fF4;
            return 1;
        }
    }
    if (D_800D2AD8 < 0xA00) {
        v->f116 |= 0x10;
        v->fE8 = (*(s16 *)(D_800D2B38 + (u8)func_800ABD58() * 32) << 12) + 0x19000;
    } else {
        v->f116 &= 0xFFEF;
    }
    return 0;
}

// 0x800ADE78
/* Maps the visibility class of the object (ObjVisible: 2, 6 or 8 give 3, or 4 with the flag 0x400; 4 gives 2; 10 gives 1)
 * to a small code; everything else gives 0. */
int func_800ADE78(Veh *v)
{
    int r = 0;

    switch (ObjVisible(v) & 0xFF) {
    case 2:
    case 6:
    case 8:
        r = 3;
        if (v->f116 & 0x400) {
            r = 4;
        }
        break;
    case 4:
        r = 2;
        break;
    case 10:
        r = 1;
        break;
    default:
        break;
    }
    return r;
}

// 0x800ADF04
/* Chooses the lane (direction code 0..?) for the vehicle at the actor's map cell: s5 says whether the current direction
 * b109 is blocked there (func_800AD8AC == 0), in which case a free direction is searched (func_800AD978); the lane
 * D_800D2AE0 is taken when the lane of the road D_800D2AE2 matches func_8002E6E8 and the speed is above 0x1400 with differing
 * lanes, or when that lane is open in the cell. A found lane (or a blocked direction) sets b10A, the state 5, clears the
 * words 0x10C / 0x110 and stores the cell in f114lo. */
void func_800ADF04(Veh *v, Actor *a)
{
    int cell = a->cell;
    int blocked = (u16)func_800AD8AC(cell, v->b109) == 0;
    int lane = 0xFF;

    if (blocked) {
        lane = func_800AD978(cell, v->b109);
    }
    if ((s8)D_800D2AE2 == (u8)func_8002E6E8(D_800D2AE0)) {
        if (D_800D2AD8 > 0x1400 && (s8)D_800D2AE1 != (s8)D_800D2AE2) {
            lane = D_800D2AE0;
        }
    } else if ((u16)func_800AD8AC(cell, D_800D2AE0) != 0) {
        lane = D_800D2AE0;
    }
    if (!blocked) {
        if ((u8)lane == 0xFF) {
            return;
        }
        if ((u8)lane == (s8)D_800D2AE2) {
            return;
        }
        if ((s8)D_800D2AE2 == (s8)D_800D2AE1) {
            return;
        }
    }
    v->b10A = lane;
    v->b104 = 5;
    *(s32 *)((u8 *)v + 0x10C) = -1;
    *(s32 *)((u8 *)v + 0x110) = -1;
    v->f114lo = a->cell;
}

// 0x800AE07C
/* The per frame update of a vehicle (the state function of its slot): picks the driving state by the player flag 4 and
 * func_800ADE78 (state handlers func_800ADA0C / ADD50 / ADC44 / ADB74), starts the lane search in the states 0 (func_800AD720)
 * and 4 (func_800ADF04), turns the lane code b109 around on one way blocks (0x57, 0x77) in the state 1, runs func_800AD570 in
 * the state 5, ends the state 1 at the block 0x17 or at the target block, handles the lane counter b105 on the blocks 0x37 /
 * 0xD7, resets the state when the map cell changed, follows the vehicle in front (func_800B3094) by setting the target
 * speed fE8 from its speed and the distance (func_800AB7E0), checks ObjVisible class and heading for the flag 0x200 and finally
 * sets or clears the flag 2 (stop) from the bits 0x04100000 of the word at 0x114, the states 6 / 8 and the slot state 0x20. */
void func_800AE07C(FileSlot *slot)
{
    Veh *v = (Veh *)slot->request;
    int s2 = func_800ABBBC();
    int bx = v->x / 512;
    int bz = v->z / 512;
    int s1 = 0;
    int r;
    FileSlot *other;
    FileSlot *front;
    Veh *ov;
    Veh *fv;

    if (((Actor *)(*(u8 **)((u8 *)D_800D26F8[0] + 0x38)))->f58 & 4) {
        switch (func_800ADE78(v)) {
        case 1:
            func_800ADA0C(v);
            break;
        case 2:
            s1 = func_800ADD50(v);
            break;
        case 3:
            func_800ADC44(v);
            break;
        case 4:
            func_800ADB74(v);
            break;
        default:
            break;
        }
    } else if (v->b104 == 8) {
        v->b104 = 0;
    }
    if ((u16)s1 == 0) {
        if (v->b104 == 0) {
            func_800AD720((u8 *)v, v);
        } else if (v->b104 == 4) {
            func_800ADF04(v, (Actor *)v);
        }
    }
    if (v->b109 != v->b10A) {
        if (v->b104 == 1) {
            if (v->f30[3] == 0x57 && !(v->f116 & 4)) {
                v->b109 = (v->b109 != 0) ? v->b109 - 1 : 7;
                v->f116 |= 4;
            }
            if (v->b104 == 1) {
                if (v->f30[3] == 0x77 && !(v->f116 & 4)) {
                    v->b109 = (v->b109 < 7) ? v->b109 + 1 : 0;
                    v->f116 |= 4;
                }
            }
        }
    }
    if (v->b104 == 5) {
        func_800AD570(v, (const s32 *)v);
    }
    if (v->b104 == 1) {
        if (v->f30[3] == 0x17 || v->w110 == bz || v->w10C == bx) {
            u8 d = v->b109;
            u8 e = v->b10A;

            v->b104 = 2;
            v->b108 = d;
            v->b109 = e;
            v->f116 = v->f116 & 0xFFFB;
        }
    }
    if (!(v->f116 & 0x20)) {
        if (v->f30[3] == 0x37 && v->b105 != 0) {
            v->b105 = ((s16)s2 != 0) ? 2 : 0;
        }
        if (v->f30[3] == 0xD7 && v->b105 != 0) {
            v->b105 = ((s16)s2 == 2) ? 0 : 3;
        }
    }
    if (v->b105 >= 2) {
        int go;

        if (v->b105 == 2) {
            go = (s16)s2 == 0;
        } else if (v->b105 == 3) {
            go = (s16)s2 == 2;
        } else {
            go = 0;
        }
        if (go) {
            v->b105 = 0;
            v->fE8 = ((*(s16 *)(D_800D2B38 + 2 + v->bDD * 32) << 9) / 20) << 12;
        }
    }
    if ((s16)v->f114lo != v->f28) {
        v->f114lo = v->f28;
        v->b104 = 0;
        v->b105 = 1;
        v->f116 = v->f116 & 0xFFFB;
    }
    front = func_800B3094(slot, &other);
    if (other != 0) {
        ov = (Veh *)other->request;
        if ((ov->f116 & 8) || (v->f116 & 8) || v->fD8 == (u32)other) {
            v->fD8 = 0;
        } else {
            func_800ACC6C(slot, other);
        }
    } else {
        ov = 0;
    }
    fv = 0;
    if (front) {
        fv = (Veh *)front->request;
    }
    func_8002E6E8(v->b109);
    if ((u16)func_800B1CD4(v) == 1) {
        v->fE8 = 0;
        v->f116 |= 2;
        return;
    }
    if (fv != 0 && !(v->f116 & 0x20)) {
        int rel = v->f124 - fv->f124;

        r = func_800AB7E0((s32 *)v, (s32 *)fv);
        if (r < 0xA00) {
            int t;

            v->fE8 = fv->f124 - 0x33000;
            t = ((*(s16 *)(D_800D2B38 + 2 + v->bDD * 32) << 9) / 20) << 12;
            if (t < v->f124) {
                v->fE8 = t;
            }
        } else if (rel > 0 && r < 0x1400) {
            v->fE8 = fv->f124;
        }
        if (v->fE8 < 0) {
            v->fE8 = 0;
        }
        v->f116 |= 2;
        return;
    }
    {
        int near = 0;
        int cls = ObjVisible(v) & 0xFF;

        if (ov != 0) {
            if (cls == 6 || cls == 8 || cls == 2 || cls == 4) {
                if (func_8002DE2C(v, ov) < 0xE00) {
                    int h = (s16)func_8002E3B4(v, ov);
                    int c = (s16)func_8002E3EC(((u16)v->f12 - 0x3F0) & 0xFFF, h);

                    if (c < 0) {
                        c = (s16)func_8002E3EC(((u16)v->f12 - 0x3F0) & 0xFFF, h);
                        if (-c < 0x400) {
                            near = 1;
                        }
                    } else {
                        c = (s16)func_8002E3EC(((u16)v->f12 - 0x3F0) & 0xFFF, h);
                        if (c < 0x400) {
                            near = 1;
                        }
                    }
                }
            }
        }
        if ((u16)near != 0) {
            v->f116 |= 0x200;
        } else {
            v->f116 &= 0xFDFF;
        }
    }
    if ((VEH_F114(v) & 0x04100000) != 0 || v->b104 == 6 || v->b104 == 8 || slot->state == 0x20) {
        v->f116 |= 2;
    } else {
        v->f116 &= 0xFFFD;
    }
}

// 0x800AE798
/* Ground probe at `pos`: looks up the map block record (func_800337C8), stores its type byte in *type and returns the
 * ground height of the block (func_800338DC); for most types (not the ones whose low 6 bits are 4 / 5) a ground more than
 * 0x200 above `h` is rejected. Without a block, or when rejected, *type is 0 and `h` is returned. */
int func_800AE798(void *unused, const s32 *pos, void *unused2, int h, u8 *type)
{
    const u8 *blk = func_800337C8(pos[0], pos[2]);
    u32 y = 0;

    if (blk) {
        *type = blk[3];
        y = func_800338DC(blk, pos[0], pos[2]);
        if ((*type & 0x3E) != 4) {
            if ((u32)(h + 0x200) < y) {
                blk = 0;
            }
        }
    }
    if (blk) {
        return y;
    }
    *type = 0;
    return h;
}

// 0x800AE894
/* Computes the position of a point beside the vehicle for the side `mode` (0..8): the offsets come from the two
 * halfwords of the vehicle dimension block (f1C, f20) scaled by 2/5 and 1/6, are rotated by the yaw `yaw`
 * (func_8002DF6C) and added to `base`; the result goes to `out`. A flag (0x80) adds a sixth of the second dimension; in the
 * mode D_800D28C3 == 2 without the bits 0..1 of D_800D28C8 the first dimension is halved while it runs. */
void func_800AE894(int mode, s32 *out, Veh *v, const s32 *base, int yaw)
{
    s16 rot[3];
    s16 vec[3];
    int t0 = 0;
    int s3;
    int A, B, C;

    rot[0] = 0;
    rot[2] = 0;
    rot[1] = (u16)yaw;
    s3 = (u16)v->f34->f1C;
    if (v->f116 & 0x80) {
        t0 = v->f34->f20 / 6;
    }
    if ((D_800D28C8[0] & 3) == 0 && D_800D28C3[0] == 2) {
        v->f34->f1C = (s16)s3 / 2;
    }
    A = (v->f34->f1C * 2) / 5;
    B = (v->f34->f20 * 2) / 5;
    C = (-v->f34->f20) / 6;
    vec[1] = 0;
    switch ((u16)mode) {
    case 0:
        vec[0] = A;
        vec[2] = B + C;
        break;
    case 1:
        vec[0] = -A;
        vec[2] = B + C;
        break;
    case 2:
        vec[0] = A;
        vec[2] = t0 + (C - B);
        break;
    case 3:
        vec[0] = -A;
        vec[2] = t0 + (C - B);
        break;
    case 4:
        vec[0] = A;
        vec[2] = 0;
        break;
    case 5:
        vec[0] = -A;
        vec[2] = 0;
        break;
    case 6:
        vec[0] = 0;
        vec[2] = C + (B - A);
        break;
    case 7:
        vec[0] = 0;
        vec[2] = t0 + (C + (A - B));
        break;
    case 8:
        vec[0] = 0;
        vec[2] = C;
        break;
    }
    func_8002DF6C(rot, vec, vec);
    out[0] = base[0] + vec[0];
    out[1] = base[1] + vec[1];
    out[2] = base[2] + vec[2];
    v->f34->f1C = s3;
}

// 0x800AEADC
/* Computes the nine side points of the vehicle (func_800AE894 for the modes 0..8 into the 16 byte records at 0x48, 0x58,
 * 0x68, 0x78, 0x88, 0x98, 0xA8, 0xB8, 0xC8 of the block) around `base`; when ObjVisible reports non-zero the records of the
 * modes 4 and 5 are copies of the modes 0 and 1 instead. */
void func_800AEADC(void *a, void *base_)
{
    Veh *v = a;
    const s32 *base = base_;
    u8 *b = (u8 *)v;

    func_800AE894(0, (s32 *)(b + 0x48), v, base, (s16)v->f118);
    func_800AE894(1, (s32 *)(b + 0x58), v, base, (s16)v->f118);
    func_800AE894(2, (s32 *)(b + 0x68), v, base, (s16)v->f118);
    func_800AE894(3, (s32 *)(b + 0x78), v, base, (s16)v->f118);
    func_800AE894(6, (s32 *)(b + 0xA8), v, base, (s16)v->f118);
    func_800AE894(7, (s32 *)(b + 0xB8), v, base, (s16)v->f118);
    func_800AE894(8, (s32 *)(b + 0xC8), v, base, (s16)v->f118);
    if ((ObjVisible(v) & 0xFF) == 0) {
        func_800AE894(4, (s32 *)(b + 0x88), v, base, (s16)v->f118);
        func_800AE894(5, (s32 *)(b + 0x98), v, base, (s16)v->f118);
    } else {
        *(s32 *)(b + 0x88) = *(s32 *)(b + 0x48);
        *(s32 *)(b + 0x8C) = *(s32 *)(b + 0x4C);
        *(s32 *)(b + 0x90) = *(s32 *)(b + 0x50);
        *(s32 *)(b + 0x98) = *(s32 *)(b + 0x58);
        *(s32 *)(b + 0x9C) = *(s32 *)(b + 0x5C);
        *(s32 *)(b + 0xA0) = *(s32 *)(b + 0x60);
    }
}

// 0x800AEC50
/* Ground following of the vehicle at the record `r` (position x / y / z and the block record f30): samples the ground height
 * s7 under the record (func_800338DC); when ObjVisible is 0 and the ground is above the record y the bit 0x10 of
 * D_800D2DB0 is set, and y is lifted to the ground. The four corner heights (func_800AE798 on the records 0x48, 0x58,
 * 0x68, 0x78 of the vehicle) give the pitch f38 (catan of the front / rear difference over the dimension f20, 0 when equal);
 * the roll f3C then follows the steering (f11A, or the speed against fE6 while the flag 1 is set, a quarter of it when
 * 0x800 is set) through func_8002E3EC and func_800AB18C with the step 0x55. */
void func_800AEC50(Veh *v, Veh *r)
{
    u32 ground;
    u8 type;
    int r1, r2, r3, r4;
    int a, b, in;

    ground = func_800338DC(r->f30, r->x, r->z);
    if ((ObjVisible(v) & 0xFF) == 0 && ground < (u32)r->y) {
        D_800D2DB0 |= 0x10;
    }
    if ((u32)r->y < ground) {
        r->y = ground;
    }
    r1 = func_800AE798(v, (s32 *)((u8 *)v + 0x48), (u8 *)v + 0x78, ground, &type);
    r2 = func_800AE798(v, (s32 *)((u8 *)v + 0x58), (u8 *)v + 0x68, ground, &type);
    r3 = func_800AE798(v, (s32 *)((u8 *)v + 0x68), (u8 *)v + 0x58, ground, &type);
    r4 = func_800AE798(v, (s32 *)((u8 *)v + 0x78), (u8 *)v + 0x48, ground, &type);
    a = (s16)(((r1 + r2) << 15) >> 16);
    b = (s16)(((r3 + r4) << 15) >> 16);
    if (a == b) {
        v->f38 = 0;
    } else {
        v->f38 = catan(((a - b) << 12) / v->f34->f20);
    }
    v->f38 = (u16)v->f38 & 0xFFF;
    if (v->f116 & 1) {
        int steer = (-(v->f11A << 9)) / v->fF4;
        int lim = ((v->f124 >> 12) << 9) / v->fE6;

        steer = (s16)steer;
        if (steer < lim) {
            lim = steer;
        }
        in = lim;
        if (v->f116 & 0x800) {
            in = -((s16)lim >> 2);
        }
    } else {
        in = (u16)v->f11A & 0xFFF;
    }
    {
        int cur = v->f3C;
        int d = func_8002E3EC(cur, (s16)in);

        v->f3C = func_800AB18C(cur, (s16)(cur + d), 0x55) & 0xFFF;
    }
}

// 0x800AEF10
/* Returns the low byte of the value func_80033864 gives for the map block at the vehicle x / z, 0 without a block. */
u8 func_800AEF10(Veh *v)
{
    const u8 *blk = func_800337C8(v->x, v->z);

    if (blk) {
        return func_80033864(blk, v->x, v->z);
    }
    return 0;
}

// 0x800AEF68
/* Finds which edge of the 64 x 64 block map is nearest to `pos` (0 = z low side, 1 = x high side, 2 = z far side,
 * 3 = x low side; ties favour the later test) and sets the bit of that edge, rotated by 2 for mode 1, in *out; modes other
 * than 0 and 1 set nothing. */
void func_800AEF68(u8 *out, int mode, const s32 *pos)
{
    int best = 0x40;
    int side = 0xFF;
    int bx = (pos[0] / 512) & 0x3F;
    int bz = (pos[2] / 512) & 0x3F;
    int d;

    d = 0x3F - bz;
    if ((u8)d < 0x40) {
        best = d;
        side = 0;
    }
    d = bz;
    if ((u8)d < (u8)best) {
        best = d;
        side = 2;
    }
    d = 0x3F - bx;
    if ((u8)d < (u8)best) {
        best = d;
        side = 3;
    }
    if ((u8)bx < (u8)best) {
        side = 1;
    }
    if ((u8)side < 4) {
        int bit = side;

        if ((u8)mode == 1) {
            bit = side + 2;
            if (!((u8)bit < 4)) {
                bit = side - 2;
            }
        } else if ((u8)mode != 0) {
            return;
        }
        *out |= 1 << bit;
    }
}

// 0x800AF06C
/* One step of the side probe (see func_800AF6BC): checks the map block under `pos` (func_800AEF10 attribute: 0x16, 0x76,
 * 0x56, 0x36, 0x96, 0xB6, 0xD6, 0xF6 mark which of the four edge directions of the block are walls, 0x19 / 0x39 take the
 * walls from func_800AEF68), then moves the position by the vector `vec`: inside the same 512 unit cell the vector is copied
 * to `o1` and 0 returned. Otherwise the point where the path crosses the cell border (side code 0 = +z, 1 = -x, 2 = -z, 3 = +x
 * into *code, crossing point in a local record) is found with the slopes of the vector; *flag is 1 unless the crossed side
 * is a wall (then 0). `o2` receives the offset from `pos` to the crossing, `o1` the rest of the vector (negated on the
 * crossed axis when the way is free). Returns 1 when there is anything to report (a crossing that is free or a wall in
 * the mask), 0 with the code 8 (no crossing) or without a wall. */
int func_800AF06C(u16 *flag, u8 *code, s32 *pos, s16 *vec, s16 *o1, s16 *o2)
{
    u8 mask = 0;
    int s4 = 0;
    int s6 = 0;
    s32 hit[3];
    s32 np[3];
    int a0, a1, a2, a3, t0, t1, v1;

    hit[0] = 0;
    hit[1] = 0;
    hit[2] = 0;
    *code = 8;
    switch ((u8)func_800AEF10((Veh *)pos)) {
    case 0x16:
        mask |= 1;
        break;
    case 0x76:
        mask |= 2;
        break;
    case 0x56:
        mask |= 4;
        break;
    case 0x36:
        mask |= 8;
        break;
    case 0x96:
        mask |= 9;
        break;
    case 0xB6:
        mask |= 0xC;
        break;
    case 0xD6:
        mask |= 6;
        break;
    case 0xF6:
        mask |= 3;
        break;
    case 0x19:
        func_800AEF68(&mask, 0, pos);
        break;
    case 0x39:
        func_800AEF68(&mask, 1, pos);
        break;
    default:
        break;
    }
    np[0] = pos[0] + vec[0];
    np[1] = pos[1] + vec[1];
    np[2] = pos[2] + vec[2];
    a0 = pos[0] & -0x200;
    t1 = a0 + 0x1FF;
    a1 = pos[2] & -0x200;
    t0 = a1 + 0x1FF;
    if (!(np[0] < a0 || t1 < np[0] || np[2] < a1 || t0 < np[2])) {
        o1[0] = vec[0];
        o1[1] = vec[1];
        o1[2] = vec[2];
        return 0;
    }
    a2 = vec[0];
    a3 = vec[2];
    if (a2 != 0 && a3 != 0) {
        s6 = (a2 << 12) / a3;
        s4 = (a3 << 12) / a2;
    }
    if (t1 < np[0]) {
        if (a3 == 0) {
            v1 = pos[2];
        } else {
            v1 = pos[2] + (t1 - pos[0]) * s4 / 4096;
        }
        if (!(t0 < v1) && !(v1 < a1)) {
            hit[0] = t1;
            hit[1] = 0;
            hit[2] = v1;
            *code = 3;
        }
    } else if (np[0] < a0) {
        if (a3 == 0) {
            v1 = pos[2];
        } else {
            v1 = pos[2] + (a0 - pos[0]) * s4 / 4096;
        }
        if (!(t0 < v1) && !(v1 < a1)) {
            hit[0] = a0;
            hit[1] = 0;
            hit[2] = v1;
            *code = 1;
        }
    }
    if (t0 < np[2]) {
        if (a2 == 0) {
            v1 = pos[0];
        } else {
            v1 = pos[0] + (t0 - pos[2]) * s6 / 4096;
        }
        if (!(t1 < v1) && !(v1 < a0)) {
            hit[0] = v1;
            hit[1] = 0;
            hit[2] = t0;
            *code = 0;
        }
    } else if (np[2] < a1) {
        if (a2 == 0) {
            v1 = pos[0];
        } else {
            v1 = pos[0] + (a1 - pos[2]) * s6 / 4096;
        }
        if (!(t1 < v1) && !(v1 < a0)) {
            hit[0] = v1;
            hit[1] = 0;
            hit[2] = a1;
            *code = 2;
        }
    }
    *flag = 1;
    switch (*code) {
    case 0:
        if (mask & 1) {
            *flag = 0;
        }
        break;
    case 1:
        if (mask & 2) {
            *flag = 0;
        }
        break;
    case 2:
        if (mask & 4) {
            *flag = 0;
        }
        break;
    case 3:
        if (mask & 8) {
            *flag = 0;
        }
        break;
    default:
        break;
    }
    if (*flag == 0 && mask == 0) {
        return 0;
    }
    o2[0] = hit[0] - pos[0];
    o2[1] = 0;
    o2[2] = hit[2] - pos[2];
    o1[0] = np[0] - hit[0];
    o1[1] = 0;
    o1[2] = np[2] - hit[2];
    if (*code == 8) {
        return 0;
    }
    if (*flag != 0) {
        return 1;
    }
    switch (*code) {
    case 0:
    case 2:
        o1[2] = -o1[2];
        break;
    case 1:
    case 3:
        o1[0] = -o1[0];
        break;
    default:
        break;
    }
    return 1;
}

// 0x800AF6BC
/* Probe of the vehicle side `side` (record 16 * side + 0x48 of the block): works out where the side point `base` +
 * the offset lies (func_800AE894 into `out`), then walks the probe through func_800AF06C step by step: every step that
 * reports a hit (result 1) with a direction code (not 8) moves the position by the returned offset and nudges it by one
 * unit along the direction (0: z + 1, 1: x - 1, 2: z - 1, 3: x + 1) while it is still blocked, a clear hit stores the
 * direction in D_800D2DCC; the walk ends at the first step without a hit. When any step hit, the offset `d` is the
 * distance from the side point to the final position and c[1] the yaw; returns 1, otherwise 0. */
int func_800AF6BC(void *veh_, void *base, void *c_, s16 *d, u16 side)
{
    Veh *v = veh_;
    s16 *c = c_;
    s32 *rec = (s32 *)((u8 *)v + 0x48 + (side << 4));
    s32 out[3];
    s32 pos[3];
    s16 vec[3];
    s16 o1[3], o2[3];
    u16 a50;
    u8 b52;
    int hit = 0;
    int done = 0;

    func_800AE894(side, out, v, base, c[1]);
    pos[0] = rec[0];
    pos[1] = rec[1];
    pos[2] = rec[2];
    vec[0] = (u16)d[0] + (out[0] - rec[0]);
    vec[1] = 0;
    vec[2] = (u16)d[2] + (out[2] - rec[2]);
    while (!done) {
        u16 r = func_800AF06C(&a50, &b52, pos, vec, o1, o2);

        if (r != 1) {
            done = 1;
            pos[0] += o1[0];
            pos[2] += o1[2];
        } else {
            u8 code = b52;
            int t0, a3, t1, a2;

            if (code == 8) {
                return 0;
            }
            t0 = (u16)o1[0];
            a3 = (u16)o1[2];
            t1 = pos[0] + o2[0];
            a2 = pos[2] + o2[2];
            pos[0] = t1;
            vec[0] = t0;
            vec[2] = a3;
            pos[2] = a2;
            if (a50 == 0) {
                D_800D2DCC = code;
                hit = 1;
            } else if (code == r) {
                pos[0] = t1 - 1;
                vec[0] = t0 + 1;
            } else if (code == 0) {
                pos[2] = a2 + 1;
                vec[2] = a3 - 1;
            } else if (code == 2) {
                pos[2] = a2 - 1;
                vec[2] = a3 + 1;
            } else if (code == 3) {
                pos[0] = t1 + 1;
                vec[0] = t0 - 1;
            }
        }
    }
    if (hit == 0) {
        return 0;
    }
    d[1] = 0;
    d[0] = pos[0] - rec[0];
    d[2] = pos[2] - rec[2];
    c[1] = v->f118;
    return 1;
}

// 0x800AF900
/* When the object `o` has a non-zero f4C and the speed is at most 0x2000: picks a random table entry (func_800ABD58,
 * D_800D2B38, 32 byte stride) and sets fE8 from its halfword (<< 12, plus 0x4C000) and the flag 0x10; otherwise clears
 * the flag 0x10 of the vehicle. */
void func_800AF900(Veh *o, Veh *v)
{
    if (o->f4C == 0 || D_800D2AD8 > 0x2000) {
        v->f116 &= 0xFFEF;
        return;
    }
    v->fE8 = (*(s16 *)(D_800D2B38 + (u8)func_800ABD58() * 32) << 12) + 0x4C000;
    v->f116 |= 0x10;
}

// 0x800AF998
/* Per frame update of the vehicle lane change and steering: counts the lane switch (b10B reaches 4 in the state 6 when the
 * heading f106 has arrived at f118, then the state toggles between 0 and 6, fE8 flips its sign and a free direction b109 is
 * picked), decides the target speed fE8 (0x99999 for a lane change in state 2 that is not at its end, else 0 or a table
 * value), takes the heading f106 from func_800AB8FC outside the state 7 and finally turns f118 / the steering f11A towards
 * it with func_800AB18C (state 8: back to straight, otherwise by the speed scaled step). */
void func_800AF998(Veh *v)
{
    int s2 = 0;
    int s1, s3, a0, a1, a2, v1;
    int cond;

    if (v->b104 == 6 && (s16)v->f106 == (s16)v->f118) {
        v->b10B = 4;
    }
    if (v->b10B >= 4) {
        int cell;

        v->b10B = 0;
        if (v->b104 == 6) {
            v->b104 = 0;
            v->fE8 = -v->fE8;
        } else {
            v->b104 = 6;
            v->fE8 = -v->fE8;
            v->f116 |= 2;
        }
        cell = v->f28;
        if ((u16)func_800AD8AC(cell, v->b109) == 0) {
            v->b109 = func_800AD978(cell, v->b109);
        }
    }
    if (v->b104 == 2) {
        int d = (s16)v->f106 - (s16)v->f11C;

        if ((d < 0 ? -d : d) < 0x37 && v->b109 == v->b10A) {
            s2 = 1;
        }
    }
    if (v->b104 == 2 && (u16)s2 == 0) {
        if (!(v->f116 & 0x20)) {
            v->fE8 = 0x99999;
        }
    } else {
        if (v->b105 < 2) {
            if (!(v->f116 & 2)) {
                v->fE8 = ((*(s16 *)(D_800D2B38 + 2 + v->bDD * 32) << 9) / 20) << 12;
            }
        } else {
            v->fE8 = 0;
        }
    }
    if (v->b104 != 7) {
        v->f106 = func_800AB8FC(v->b109, (s32 *)v);
    }
    if (v->b104 == 8) {
        v->f11A = func_800AB18C(v->f11A, 0, (s16)v->fF4 >> 4);
        return;
    }
    if ((v->f124 >> 12) < 0x1A) {
        return;
    }
    s3 = func_8002E3EC((s16)v->f118, (s16)v->f106);
    if ((s16)s3 == 0) {
        return;
    }
    s1 = (s16)v->fF4 >> 2;
    s2 = s1;
    if ((s16)func_8002E3EC((s16)v->f118, (s16)v->f106) < 0) {
        cond = -(s16)func_8002E3EC((s16)v->f118, (s16)v->f106) < s1;
    } else {
        cond = (s16)func_8002E3EC((s16)v->f118, (s16)v->f106) < s1;
    }
    if (cond) {
        if (!((s16)s2 < v->f11A)) {
            v->f118 = v->f106;
            v->f11A = 0;
            return;
        }
    }
    a0 = v->f124 >> 12;
    if (a0 < 0x19) {
        v1 = (s16)((s16)v->fF4 * a0) / 25;
    } else {
        v1 = (u16)v->fF4;
    }
    a1 = v1;
    if (!((s16)s3 > 0)) {
        a1 = -a1;
    }
    a2 = (s16)v1 >> 2;
    v->f11A = func_800AB18C(v->f11A, (s16)a1, a2);
}

// 0x800AFD1C
/* Steps the animation counter bDC (0..5) of the vehicle once or twice per call (twice when half of fE6 is below the
 * speed in whole units) in the direction of the speed sign; it wraps at both ends. Does nothing at speed 0. */
void func_800AFD1C(Veh *v)
{
    int n;

    if (v->f124 == 0) {
        return;
    }
    n = 1;
    if ((v->fE6 >> 1) < v->f124 / 4096) {
        n = 2;
    }
    do {
        int sp = v->f124 / 4096;
        int c = v->bDC;

        if (sp == 0) {
            v->bDC = c;
        } else if (sp > 0) {
            v->bDC = c + 1;
        } else {
            v->bDC = c - 1;
        }
        if (v->bDC < 0) {
            v->bDC = 5;
        } else if (!(v->bDC < 6)) {
            v->bDC = 0;
        }
        n--;
    } while (n != 0);
}

// 0x800AFDD8
/* Steering return: derives the steering limit lim = 16 * fF4 / max(0x80 - speed, 0x10) (doubled when both flag bits 0x08010000
 * of f114 are set). With a driver input (f54) in range, moves the steering f11A towards it through func_800AB18C by an
 * amount scaled with the product of limit and input / 100; otherwise decays f11A towards 0 by a step of at most fF4 / 8. */
void func_800AFDD8(Veh *o, Veh *v)
{
    int sp = v->f124 >> 12;
    int div = 0x80 - sp;
    int lim;
    int steer;
    int step;
    int in;

    if (div < 0x10) {
        div = 0x10;
    }
    lim = (v->fF4 << 4) / div;
    if ((VEH_F114(v) & 0x08010000) == 0x08010000) {
        lim = lim << 1;
    }
    steer = v->f11A;
    in = o->f54;
    if (sp != 0 && in != 0 && !(steer < -(s16)lim) && !(steer > (s16)lim)) {
        int prod;

        step = ((s16)lim >> 3) > 0 ? ((s16)lim >> 3) : 1;
        if (in > 0) {
            prod = -(s16)lim * in;
            if (steer > 0) {
                step = step << 2;
            }
        } else {
            prod = (s16)lim * -in;
            if (steer < 0) {
                step = step << 2;
            }
        }
        v->f11A = func_800AB18C(steer, (s16)(prod / 100), (s16)step);
        return;
    }
    {
        int a = steer < 0 ? -steer : steer;

        if (a < v->fF4 && a < (s16)lim * 2) {
            step = (s16)lim >> 3;
            if (step <= 0) {
                step = 1;
            }
        } else {
            step = v->fF4 >> 3;
        }
    }
    if (v->f11A != 0) {
        if (v->f11A < 0) {
            v->f11A = v->f11A + step;
            if (v->f11A > 0) {
                v->f11A = 0;
            }
        } else {
            v->f11A = v->f11A - step;
            if (v->f11A < 0) {
                v->f11A = 0;
            }
        }
    }
}

// 0x800AFFD8
/* Steering feedback of the vehicle: scales the halfword 0xEE of the vehicle by 512 / 400 and the input f56 of the driver
 * object, giving a strength; sets bits of D_800D2DB0 (1 = moving, no input; 2 / 4 = input to one side, with `side` > 0 or
 * not; 0x40 = the other side) and halves the strength for the weaker side. An input of -0x65 while the flag 0x800 is set or
 * the vehicle stands still gives 0. Returns the strength. */
int func_800AFFD8(Veh *o, Veh *v, int side)
{
    int in = o->f56;
    int a = ((((s16)v->fEE << 9) / 400) * in) / 100;

    if (in > 0) {
        if (side > 0) {
            D_800D2DB0 |= 4;
        } else {
            a = a >> 1;
            D_800D2DB0 |= 2;
        }
    } else if (in < 0) {
        if (side > 0) {
            D_800D2DB0 |= 2;
        } else {
            a = a >> 1;
            D_800D2DB0 |= 0x40;
        }
        if (o->f56 == -0x65) {
            if ((v->f116 & 0x800) || v->f124 == 0) {
                a = 0;
            }
        }
    } else if (v->f124 != 0) {
        D_800D2DB0 |= 1;
    }
    return a;
}

// 0x800B0108
/* Speed change of the vehicle towards the target speed fE8: nothing (0) while the speed f124 is within 7 whole units of
 * +-fE8; otherwise below the target the acceleration fEE * 512 / 400 << 12, above it minus the braking fF0 * 512 / 400 << 12
 * (the speed is negated first with the flag 0x800, and the result halved); with ObjVisible >= 2, state 2 and a direction b109
 * different from D_800D2AE2 it is divided by 16. */
int func_800B0108(Veh *v)
{
    int s1 = 0;
    int t = v->fE8;
    int sp = v->f124;
    int diff;

    if (t >= 0 ? (sp - t < 0) : (sp + t >= 0 ? 0 : 1)) {
        int a = v->fE8;

        if (a < 0) {
            a = -a;
        }
        diff = a - v->f124;
    } else if (v->fE8 < 0) {
        diff = v->f124 + v->fE8;
    } else {
        diff = v->f124 - v->fE8;
    }
    if ((diff >> 12) < 7) {
        return s1;
    }
    if (v->f116 & 0x800) {
        sp = -sp;
    }
    if (sp < v->fE8) {
        s1 = (((s16)v->fEE << 9) / 400) << 12;
    } else if (v->fE8 < sp) {
        s1 = -((((s16)v->fF0 << 9) / 400) << 12);
    }
    if (v->f116 & 0x800) {
        s1 = s1 >> 1;
    }
    if ((ObjVisible(v) & 0xFF) < 2) {
        return s1;
    }
    if (v->b104 != 2) {
        return s1;
    }
    if (v->b109 == (s8)D_800D2AE2) {
        return s1;
    }
    s1 = s1 >> 4;
    return s1;
}

// 0x800B02A4
/* Builds `count` (2 or 4) points around the vehicle, each a copy of its position plus an offset taken from the tables
 * of model 0 (indexed through its 0x18 list; halfword pairs at 0x14 and 0x10), the second one shifted by a sixth of the
 * dimension f20 and rotated by the yaw f12 (sine / cosine table). The points are written with a stride of 16 bytes to
 * `out`. Any other count is a fatal error. */
void func_800B02A4(Veh *v, Vec3 *out, int count)
{
    u8 *e;
    u8 *t4;
    u8 *s1;
    int i;
    int n = (s16)count;

    if (n != 2 && n != 4) {
        CORE_FAIL(D_8008EAF8, 0x1AB4);
    }
    e = (u8 *)Models_GetEntry(0);
    t4 = *(u8 **)(e + 0x10);
    s1 = *(u8 **)(e + 0x14);
    for (i = 0; (i << 16) < (count << 16); i++) {
        s16 k = i;
        Vec3 *d = (Vec3 *)((u8 *)out + (k << 4));
        u16 idx = *(u16 *)(*(u8 **)(e + 0x18) + (k << 1));
        u16 hA = *(u16 *)(s1 + ((s16)idx << 1));
        s16 hB = *(s16 *)(t4 + ((s16)(idx * 2 + 1) << 1));
        s16 X = *(u16 *)(t4 + ((s16)(idx * 2) << 1));
        s16 Y;
        s16 sinv, cosv;

        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        d->y += hB;
        Y = hA - (v->f34->f20 / 6);
        cosv = D_80062C50[(v->f12 + 0x400) & 0xFFF];
        sinv = D_80062C50[v->f12 & 0xFFF];
        d->x = d->x - ((X * cosv - Y * sinv) >> 12);
        d->z = d->z + ((X * sinv + Y * cosv) >> 12);
    }
}

// 0x800B04A8
/* Picks a random vehicle shape (func_800ABD58 & 0xFF: 0, 1, 3 give four points, 2, 4, 5 two points; others do nothing),
 * builds the points with func_800B02A4, transforms them with func_800CE958 into D_800D2AE8 when only the flag bit 0x80000000
 * (not 0x00080000) of the word at 0x114 is set, and copies the (untransformed) points to D_800D2AE8. */
void func_800B04A8(Veh *v)
{
    s32 pts[16];
    int i;

    switch ((u8)func_800ABD58()) {
    case 0:
    case 1:
    case 3:
        func_800B02A4(v, (Vec3 *)pts, 4);
        if ((VEH_F114(v) & 0x80080000) == 0x80000000) {
            for (i = 0; i < 4; i++) {
                func_800CE958(D_800D2AE8 + i * 0x10, pts + i * 4);
            }
        }
        Core_CopyTo(D_800D2AE8, pts, 0x40);
        break;
    case 2:
    case 4:
    case 5:
        func_800B02A4(v, (Vec3 *)pts, 2);
        if ((VEH_F114(v) & 0x80080000) == 0x80000000) {
            func_800CE958(D_800D2AE8, pts);
            func_800CE958(D_800D2AE8 + 0x10, pts + 4);
        }
        Core_CopyTo(D_800D2AE8, pts, 0x20);
        break;
    default:
        break;
    }
}

// 0x800B05CC
/* Vehicle movement integration for one frame: the planar velocity (x, z halfwords 0x20 / 0x24 of the record `p`, which are
 * cleared) is rotated by the heading (f118 + f11A, negated) and combined with the driving direction f11C scaled by
 * the speed into a lateral part s0 and a forward part s1. Reverse motion (s1 < 0) sets the flag 0x800 and a slower
 * acceleration limit s4 (fE6 << 9 / << 10, else << 12), the driver object `o` (or func_800B0108 without one) adds the
 * engine / brake force s3 (scaled up while the flag 0x4000 is set); friction (f100 on the forward part, f102 on the lateral part)
 * pulls both towards zero, the lateral limit fE0 is switched between fF8 and fFC and the lateral part clamped to it.
 * The result is the new direction f11C (ratan2 of the clamped values, 0x1400 based) and the new speed f124
 * (func_800AB1EC towards the length of the vector, stepped by |2 * s3|). */
void func_800B05CC(Veh *o, Veh *v, Veh *p)
{
    int ang = -((u16)v->f118 + (u16)v->f11A);
    int X = (s16)p->f20;
    int Z = (s16)p->f24;
    int C, S, idx, spd, s0, s1, s3, s4, v1, a0, fr, lim, clamp, s5;

    p->f20 = 0;
    p->f24 = 0;
    C = D_80062C50[((s16)ang + 0x400) & 0xFFF];
    S = D_80062C50[ang & 0xFFF];
    idx = ((u16)v->f11C + ang) & 0xFFF;
    spd = v->f124 >> 12;
    s0 = ((X * C - Z * S) >> 12) + D_80062C50[idx] * spd;
    s1 = ((X * S + Z * C) >> 12) + D_80062C50[(idx + 0x400) & 0xFFF] * spd;
    if (s1 >= 0) {
        s4 = v->fE6 << 12;
        v->f116 = v->f116 & 0xF7FF;
    } else {
        if (v->f116 & 1) {
            s4 = v->fE6 << 9;
        } else {
            s4 = v->fE6 << 10;
        }
        v->f116 = v->f116 | 0x800;
    }
    if (o != 0) {
        int r = func_800AFFD8(o, v, s1);

        s3 = r << 12;
        if (v->f116 & 0x4000) {
            int t;

            s4 = (s4 * 315) >> 8;
            t = (r << 14) + s3;
            t = ((t << 6) - t) << 3;
            t = (t - s3) << 1;
            s3 = t >> 12;
        }
    } else {
        s3 = func_800B0108(v);
    }
    s1 += s3 * 3;
    fr = ((s1 < 0 ? -s1 : s1) * v->f100) >> 12;
    fr = fr * 3;
    if (s1 != 0) {
        if (s1 < 0) {
            s1 += fr;
            if (s1 > 0) {
                s1 = 0;
            }
        } else {
            s1 -= fr;
            if (s1 < 0) {
                s1 = 0;
            }
        }
    }
    lim = v->fE0;
    {
        int over = s0 >= 0 ? lim < s0 : lim < -s0;

        fr = (((s0 < 0 ? -s0 : s0) * v->f102) >> 12) * 3;
        if (s0 != 0) {
            if (s0 < 0) {
                s0 += fr;
                if (s0 > 0) {
                    s0 = 0;
                }
            } else {
                s0 -= fr;
                if (s0 < 0) {
                    s0 = 0;
                }
            }
        }
        v->fE0 = over ? v->fFC : v->fF8;
    }
    if (s0 >= 0) {
        a0 = v->fE0;
        v1 = s0;
        if (a0 < s0) {
            v1 = a0;
        }
    } else {
        a0 = -v->fE0;
        v1 = s0;
        if (s0 < a0) {
            v1 = a0;
        }
    }
    clamp = v1;
    s5 = (0x1400 - ratan2(s1, s0 - clamp)) & 0xFFF;
    if (s1 + s0 > 0x2D40FF) {
        a0 = SquareRoot0((s1 >> 8) * (s1 >> 8) + (s0 >> 8) * (s0 >> 8)) << 8;
    } else {
        a0 = SquareRoot0((s1 >> 6) * (s1 >> 6) + (s0 >> 6) * (s0 >> 6)) << 6;
    }
    if (a0 != 0) {
        v->f11C = (s5 + ((u16)v->f118 + (u16)v->f11A)) & 0xFFF;
    } else {
        v->f11C = (u16)v->f118 + (u16)v->f11A;
    }
    fr = s3 * 2;
    if (fr < 0) {
        fr = -fr;
    }
    v->f124 = func_800AB1EC(a0, s4, fr);
}

// 0x800B0A28
/* Fills two halfword triples for the vehicle: `rot` = (0, f118 + f11A, 0) masked to 12 bits and `vec` = (sin, 0, cos) of the
 * angle f11C scaled by the speed (f124 >> 12) and shifted right by 12, plus the offset halfwords f40 / f42 / f44. */
void func_800B0A28(Veh *v, int unused, u16 *rot, u16 *vec)
{
    int speed;

    rot[0] = 0;
    rot[2] = 0;
    rot[1] = (v->f118 + v->f11A) & 0xFFF;
    speed = v->f124 >> 12;
    vec[1] = 0;
    vec[0] = (u32)(D_80062C50[v->f11C & 0xFFF] * speed) >> 12;
    vec[2] = (u32)(D_80062C50[(v->f11C + 0x400) & 0xFFF] * speed) >> 12;
    vec[0] = vec[0] + v->f40;
    vec[1] = vec[1] + v->f42;
    vec[2] = vec[2] + v->f44;
}

// 0x800B0AEC
/* Tries up to 4 (6 when ObjVisible is 0) directions s1 = 0, 1, 2, 3 (turning on after each failure) with func_800AF6BC;
 * a success sets the result to 1 and, if the output vector `vec` has a non-zero x or z, resets the try count to 4, counts the
 * successes and stores the direction in *dir; more than 16 successes end with the result 2. Returns 0 when nothing worked,
 * 1 for a success with a zero vector, 2 as described. */
int func_800B0AEC(void *obj, void *b, void *c, s16 *vec, u16 *dir)
{
    int s1 = 0;
    int res = 0;
    int cnt = 0;
    int tries = 4;

    if ((ObjVisible(obj) & 0xFF) == 0) {
        tries = 6;
    }
    do {
        if ((u16)func_800AF6BC(obj, b, c, vec, s1) != 1) {
            s1 = (s1 + 1) & 3;
            tries -= 1;
        } else {
            res = 1;
            if (vec[0] == 0 && vec[2] == 0) {
                return 1;
            }
            tries = 4;
            cnt++;
            *dir = s1;
            if ((u16)cnt >= 0x11) {
                return 2;
            }
        }
    } while ((u16)tries != 0);
    return res;
}

// 0x800B0C04
/* Puts the vehicle on the ground of its block: y = ground height at (x, z) (func_800338DC) and clears the vertical speed;
 * does nothing without a block record. */
void func_800B0C04(Veh *v)
{
    if (v->f30) {
        v->y = func_800338DC(v->f30, v->x, v->z);
        v->f22 = 0;
    }
}

// 0x800B0C50
/* Contact response of the vehicle against a surface: normalises the vectors `n1` and `dir` (VectorNormalSS) and scales
 * the speed f124 by ((their dot product >> 14) + 0x800) / 4096, hands the corner point `idx` (16 byte records from
 * offset 0x48 of the block) to func_800ACB14 with a gain from the new speed and a unit vector for the side D_800D2DCC
 * (0: +z, 1: -x, 2: -z, 3: +x), and sets the angle f11C from the direction `dir` (ratan2). */
void func_800B0C50(Veh *v, s32 *p1, SVec *n1, SVec *dir, int idx)
{
    SVec a, b;
    Vec3 side;
    int dot, spd, gain;

    side.x = 0;
    side.y = 0;
    side.z = 0;
    switch (D_800D2DCC) {
    case 1:
        side.x = -ONE;
        break;
    case 0:
        side.z = ONE;
        break;
    case 2:
        side.z = -ONE;
        break;
    case 3:
        side.x = ONE;
        break;
    default:
        break;
    }
    VectorNormalSS(n1, &a);
    VectorNormalSS(dir, &b);
    dot = a.vx * b.vx + a.vy * b.vy + a.vz * b.vz;
    spd = (v->f124 >> 12) * ((dot >> 14) + 0x800);
    v->f124 = spd;
    gain = (int)((u32)(spd >> 12) << 19) >> 16;
    func_800ACB14(v, (s32 *)((u8 *)v + 0x48 + ((s16)idx << 4)), p1, &side, gain);
    v->f11C = (0x1400 - ratan2(dir->vz, dir->vx)) & 0xFFF;
}

// 0x800B0DD0
/* Like func_80090448 for the vehicle actor: looks up the world object of the map cell the actor stands in; an empty cell
 * (object nibble 0xF) clears the cell, object and tile, and an out of range nibble clears cell and object; otherwise the
 * tile pointer is set to the 8 byte record under the actor. */
void func_800B0DD0(Actor *a)
{
    s32 x = a->x;
    s32 z = a->z;
    int idx = (x >> 15) + ((z >> 15) << 7);

    if ((((u32 *)D_80010000)[(s16)idx] & 0xF) == 0xF) {
        a->cell = -1;
        a->map = NULL;
        a->tile = NULL;
        return;
    }
    if ((s16)idx != a->cell) {
        u32 obj;

        a->cell = idx;
        obj = ((u32 *)D_80010000)[(s16)idx] & 0xF;
        if (obj < 8) {
            a->map = MAP_OBJ(obj);
        } else {
            a->cell = -1;
            a->map = NULL;
        }
    }
    if (a->map != NULL) {
        a->tile = a->map->table + a->map->f218 * ((z & 0x7FFF) >> 9) * 8 + (((u32)x >> 6) & 0x1F8);
    }
}

// 0x800B0EE4
/* The per frame physics of one vehicle (called with the driver object `o`, the slot, the vehicle block and the actor that
 * represents it on the map). Returns 2 when the map cell under the actor is empty (cell nibble 0xF) or has no tile, 0 when the
 * vehicle is skipped this frame (far away and not its turn in the round robin of six), otherwise 0 after: the idle counter
 * f122 (flag 0x20 after 0x12D idle frames), the steering / speed update (func_800AFDD8 or func_800AF998, func_800B05CC),
 * the move vector (func_800B0A28) tested against the walls (func_800B0AEC: a crash gives the bump response func_800B0C50 and
 * sounds, a clear way takes the new heading), the actor position / ground (func_800B0DD0, func_800AEADC, func_8009178C,
 * func_80091CD0, func_800AEC50), the skid flag 0x8000 with its sounds when the heading differs from the move direction
 * by more than 0x174, the fall speed of the actor and the rest (func_800B0C04, func_800B04A8). */
int func_800B0EE4(void *o, FileSlot *slot, Veh *v, Actor *act)
{
    int s4;
    u32 cellw;
    u16 rot[3];
    u16 vec[3];
    u16 vec2[3];
    u16 dir;
    struct {
        u16 flag;
        u16 pad;
        s32 f04;
        FileSlot *target;
    } hit;
    int r;
    int spd;
    int c;

    cellw = ((u32 *)D_80010000)[(s16)act->cell];
    if ((cellw & 0xF) == 0xF) {
        return 2;
    }
    s4 = ObjVisible(v);
    if ((u8)s4 != 0) {
        if ((u8)s4 < 2 || !(((Actor *)(*(u8 **)((u8 *)D_800D26F8[0] + 0x38)))->f58 & 4)) {
            if (func_800C2E30_2(o, act) > 0x3C00) {
                u32 *n = *(u32 **)D_800D2ABC;
                int idx = 0;

                if ((FileSlot *)n != slot) {
                    do {
                        n = (u32 *)*n;
                        idx++;
                    } while ((FileSlot *)n != slot);
                }
                if ((u8)idx % 6 != D_800D1108) {
                    return 0;
                }
            }
        }
        if (v->fE8 == 0 && v->b105 < 2) {
            v->f122 = v->f122 + 1;
            if (v->f122 >= 0x12D) {
                if ((u16)func_800B1CD4(v) == 0) {
                    v->f116 |= 0x20;
                }
            }
        } else if (v->f122 != 0) {
            v->f122 = v->f122 - 1;
        }
    }
    if ((u8)s4 == 0 && (v->f116 & 0x1000)) {
        func_800AFDD8((Veh *)o, v);
        func_800B05CC((Veh *)o, v, (Veh *)act);
    } else {
        func_800AF998(v);
        func_800B05CC(0, v, (Veh *)act);
    }
    func_800B0A28(v, (int)act, rot, vec);
    vec2[0] = vec[0];
    vec2[1] = vec[1];
    vec2[2] = vec[2];
    r = (u16)func_800B0AEC(v, act, rot, (s16 *)vec, &dir);
    if (r == 2) {
        vec[0] = 0;
        vec[1] = 0;
        vec[2] = 0;
    } else if (r == 1) {
        spd = v->f124 >> 12;
        func_800B0C50(v, (s32 *)act, (SVec *)vec2, (SVec *)vec, (s16)dir);
        if (*(s32 *)&v->f54 == 0) {
            func_80042508(v, 3);
            *(s32 *)&v->f54 = 5;
        }
        v->b10B = v->b10B + 1;
        v->f116 |= 0x100;
        if ((u8)s4 == 0) {
            D_800D2DB0 |= 0x20;
        } else if (spd - (v->f124 >> 12) >= 0x81) {
            func_800C8E50(slot, 0, 0x201, 5);
        }
    } else {
        v->f116 = v->f116 & 0xFEFF;
        v->f118 = (v->f118 + v->f11A) & 0xFFF;
        act->f12 = v->f118;
    }
    act->f1C = v->f124 / 4096;
    func_800AFD1C(v);
    act->x += (s16)vec[0];
    act->y += (s16)vec[1];
    act->z += (s16)vec[2];
    if ((u8)s4 != 0) {
        int t = v->f11A;

        if (t != 0) {
            if (t < 0) {
                v->f11A = t + 7;
                if (v->f11A > 0) {
                    v->f11A = 0;
                }
            } else {
                v->f11A = t - 7;
                if (v->f11A < 0) {
                    v->f11A = 0;
                }
            }
        }
        t = v->f11E;
        if (t != 0) {
            if (t < 0) {
                v->f11E = t + 7;
                if (v->f11E > 0) {
                    v->f11E = 0;
                }
            } else {
                v->f11E = t - 7;
                if (v->f11E < 0) {
                    v->f11E = 0;
                }
            }
        }
    }
    func_800B0DD0(act);
    if (act->tile == 0) {
        return 2;
    }
    func_800AEADC(v, act);
    if (v->f124 != 0) {
        Veh_HitTest(v, (Vec3 *)act, slot);
    }
    if (v->fDE == 0 && v->f124 != 0) {
        Veh_Probe(v, act, slot, &hit);
        if (hit.flag != 0) {
            if (*(s32 *)&v->f54 == 0) {
                func_80042508(v, 3);
                *(s32 *)&v->f54 = 5;
            }
            func_800ACA3C(v, 0x100);
            if (hit.target != 0) {
                func_800C8E50(hit.target, slot, 0x4B, 0xE);
            }
        }
    }
    func_800AEC50(v, (Veh *)act);
    if ((v->f124 >> 12) > 0x80) {
        int skid = 0;

        c = (s16)func_8002E3EC((s16)v->f11C, (s16)v->f118);
        if (c < 0) {
            c = (s16)func_8002E3EC((s16)v->f11C, (s16)v->f118);
            if (!(-c < 0x175)) {
                skid = 1;
            }
        } else {
            c = (s16)func_8002E3EC((s16)v->f11C, (s16)v->f118);
            if (!(c < 0x175)) {
                skid = 1;
            }
        }
        if (skid) {
            skid = 0;
            c = (s16)func_8002E3EC((s16)v->f11C, ((u16)v->f118 + 0x800) & 0xFFF);
            if (c < 0) {
                c = (s16)func_8002E3EC((s16)v->f11C, ((u16)v->f118 + 0x800) & 0xFFF);
                if (!(-c < 0x175)) {
                    skid = 1;
                }
            } else {
                c = (s16)func_8002E3EC((s16)v->f11C, ((u16)v->f118 + 0x800) & 0xFFF);
                if (!(c < 0x175)) {
                    skid = 1;
                }
            }
        }
        if (skid) {
            if (!(v->f116 & 0x8000)) {
                if ((u8)s4 == 0) {
                    if (v->f124 > 0x180000) {
                        func_800422BC(v);
                    } else {
                        func_8004226C(v);
                    }
                } else {
                    func_80042294(v);
                }
            }
            v->f116 = v->f116 | 0x8000;
        } else {
            v->f116 = v->f116 & 0x7FFF;
        }
    } else {
        v->f116 = v->f116 & 0x7FFF;
    }
    if (act->f22 >= -0x7F) {
        act->f22 = act->f22 - 8;
    }
    if (act->f22 < -0x80) {
        act->f22 = -0x80;
    }
    if (slot->state != 0x27) {
        func_800B0C04((Veh *)act);
    }
    v->f40 = 0;
    v->f42 = 0;
    v->f44 = 0;
    if ((u8)s4 == 0) {
        func_800B04A8(v);
    }
    v->f116 = v->f116 & 0xFFF7;
    return 0;
}

// 0x800B15F8
/* Damage handling of the vehicle: pops two entries of the value stack `stk` (count at 0x30, entries from 0xC; the second
 * one is kept in the halfword 0x32) and takes the first, a damage value, off the hit points fF6 of the vehicle: when it is
 * below fF6, only if ObjVisible is non-zero or the player is flagged (bit 4 of Actor.f58, no 0x4000 flag, Core_Flags bit 0
 * clear); otherwise fF6 becomes 1 (ObjVisible class 12) or 0. With fF6 at 0 the vehicle is destroyed: effect calls for
 * `obj` (func_800CD2A8, func_800CC980) and, when ObjVisible is 0, the player is stopped (speed and angles cleared,
 * func_80098190 / func_800C8E50, def byte 0x26 = 0xFE) and the scene switches to state 0xF with func_80098B18. Returns 1 when
 * destroyed, otherwise 0 (also at once when flag 0x400 is set). */
int func_800B15F8(u8 *stk, s32 *obj, Veh *v)
{
    u32 dmg;
    u16 cnt = *(u16 *)(stk + 0x30);
    FileSlot *scene;
    Actor *actor;
    ActorDef *def;
    s32 pos[3];

    *(u16 *)(stk + 0x30) = cnt - 1;
    dmg = *(u32 *)(stk + 0xC + (u16)(cnt - 1) * 4);
    *(u16 *)(stk + 0x30) = cnt - 2;
    *(u16 *)(stk + 0x32) = *(u16 *)(stk + 0xC + (u16)(cnt - 2) * 4);
    if (v->f116 & 0x400) {
        return 0;
    }
    scene = (FileSlot *)D_800D26F8[0];
    actor = *(Actor **)((u8 *)scene + 0x38);
    def = actor->def;
    if ((s32)(u16)dmg < v->fF6) {
        if ((ObjVisible(v) & 0xFF) != 0 ||
            ((actor->f58 & 4) && !(v->f116 & 0x4000) && !(Core_Flags & 1))) {
            v->fF6 = (u16)v->fF6 - dmg;
        }
    } else if ((ObjVisible(v) & 0xFF) == 0xC) {
        v->fF6 = 1;
    } else {
        v->fF6 = 0;
    }
    if (v->fF6 != 0) {
        return 0;
    }
    pos[0] = obj[0];
    pos[1] = obj[1];
    pos[2] = obj[2];
    func_800CD2A8(obj, v->f34);
    pos[1] += 0x200;
    func_800CC980(obj, 0x12);
    func_800CC980(obj, 4);
    func_800CC980(obj, 0x13);
    func_800CC980(pos, 0x42);
    if ((ObjVisible(v) & 0xFF) == 0) {
        v->f124 = 0;
        v->f20 = 0;
        v->f22 = 0;
        v->f24 = 0;
        func_80098190(actor, actor, D_800D26F8[0], (int)obj);
        func_800C8E50((FileSlot *)D_800D26F8[0], 0, 0x200, 5);
        def->b26 = 0xFE;
        scene->state = 0xF;
        scene->callback = func_80098B18;
    }
    return 1;
}

// 0x800B1838
/* Probably spawns a dust / spark effect behind the vehicle: every 32nd frame (f120 & 0x1F == 0) while D_800B1D18's flag is
 * clear and, when not in state 8, the speed is below 0x3200 and (above 0x2800 or `kind` is 0x1B) and (the turn D_800D2ADE
 * is at least 0x155 or `kind` is not 0x23), a point 3/16 of the sine / cosine of D_800D2ADC away from the vehicle (and
 * 0x100 above it) is handed to func_800BDDD4; the slot it returns is queued on D_800D2A9C. */
void func_800B1838(Veh *v, int kind)
{
    int go = 0;

    if (func_800B1D18() != 0) {
        return;
    }
    if ((v->f120 & 0x1F) != 0) {
        return;
    }
    if (v->b104 == 8) {
        go = 1;
    } else {
        int sp = D_800D2AD8;

        if (sp >= 0x3200) {
            return;
        }
        if (sp > 0x2800 || (u16)kind == 0x1B) {
            int t = D_800D2ADE;

            if ((t < 0 ? -t : t) < 0x155 || (u16)kind != 0x23) {
                go = 1;
            }
        }
    }
    if (go) {
        s32 pos[3];
        FileSlot *s;
        u16 ang = D_800D2ADC;

        pos[0] = v->x + (D_80062C50[ang & 0xFFF] * 3 >> 4);
        pos[2] = v->z + (D_80062C50[((s16)ang + 0x400) & 0xFFF] * 3 >> 4);
        pos[1] = v->y + 0x100;
        s = func_800BDDD4(v, 0, pos, (u16)kind);
        if (s) {
            func_80050780(D_800D2A9C, s);
        }
    }
}

// 0x800B19B0
/* Switches the state b104 to 4 when it is 0 or 1, or when it is 8 and the speed D_800D2AD8 is above 0x3200. */
void func_800B19B0(Veh *v)
{
    u8 s = v->b104;

    if (s < 2 || (s == 8 && D_800D2AD8 > 0x3200)) {
        v->b104 = 4;
    }
}

// 0x800B19F4
/* Classifies a position against the middle area of the 64 x 64 block map (blocks 0x18..0x2E in both axes): returns 4
 * or 0 when x is in the middle and z is outside it (below 0x17 / from 0x30), 6 or 2 when z is in the middle and x is
 * outside (from 0x30 / below 0x17), otherwise 8 (0 for z and x in the middle but z from 0x30). */
u16 func_800B19F4(const s32 *pos)
{
    u16 inX = 0;
    u16 inZ = 0;
    int bx = (pos[0] / 512) & 0x3F;
    int bz = (pos[2] / 512) & 0x3F;

    if ((u32)(bx - 0x18) < 0x17) {
        inX = 1;
    }
    if ((u32)(bz - 0x18) < 0x17) {
        inZ = 1;
    }
    if (inX != 0) {
        if (bz >= 0x30) {
            return 0;
        }
        if (bz < 0x17) {
            return 4;
        }
    }
    if (inZ != 0) {
        if (bx >= 0x30) {
            return 6;
        }
    }
    if (inZ == 0) {
        return 8;
    }
    if (bx < 0x17) {
        return 2;
    }
    return 8;
}

// 0x800B1AB0
/* When ObjVisible(obj) is non-zero returns the (halfword) result of func_800AB75C for the slot, otherwise sets the slot
 * state to 0x1F and returns 0. */
int func_800B1AB0(FileSlot *slot, void *obj)
{
    if ((ObjVisible(obj) & 0xFF) != 0) {
        return (s16)func_800AB75C(slot);
    }
    slot->state = 0x1F;
    return 0;
}

// 0x800B1B08
/* Direction code for the scene actor by its position class (func_800B19F4): 0 gives 4, 2 gives 6, 4 gives 0, 6 gives 2; any other class gives a random even code 0..6. */
int func_800B1B08(void)
{
    switch ((u8)func_800B19F4(*(const s32 **)((u8 *)D_800D26F8[0] + 0x38))) {
    case 0:
        return 4;
    case 2:
        return 6;
    case 4:
        return 0;
    case 6:
        return 2;
    default:
        return (func_8004F924() & 3) << 1;
    }
}

// 0x800B1B98
/* Falling: the vertical speed f22 changes by -0x1C per call while it is -0x7F or more, is clamped at -0x80, is added to y,
 * and f12 is reduced by 0x9B. */
void func_800B1B98(Veh *v)
{
    if (v->f22 >= -0x7F) {
        v->f22 = v->f22 - 0x1C;
    }
    if (v->f22 < -0x80) {
        v->f22 = -0x80;
    }
    v->y += v->f22;
    v->f12 = v->f12 - 0x9B;
}

// 0x800B1BFC
/* Places the actor `out` where the actor `src` is, moved by the vector D_8008EBB8 rotated by the rotation of `src`
 * (at offset 0x10), clears the angle halfwords 0x20..0x24 and sets the yaw to that of `src` turned by 0xC00 (a quarter
 * turn). */
void func_800B1BFC(Actor *out, Actor *src)
{
    Q4 loc;
    s16 vec[3];

    loc.h[0] = D_8008EBB8[0];
    loc.h[1] = D_8008EBB8[1];
    loc.h[2] = D_8008EBB8[2];
    loc.h[3] = D_8008EBB8[3];

    out->x = src->x;
    out->y = src->y;
    out->z = src->z;
    func_8002DF6C(&src->f10, loc.h, vec);
    out->x += vec[0];
    out->y += vec[1];
    out->f20 = 0;
    out->f22 = 0;
    out->f24 = 0;
    out->z += vec[2];
    out->f12 = (src->f12 + 0xC00) & 0xFFF;
}

// 0x800B1CD4
/* Returns 1 in the game mode D_800D28C3 == 2 when ObjVisible reports 1 for the object, otherwise 0. */
int func_800B1CD4(void *obj)
{
    if (D_800D28C3[0] != 2) {
        return 0;
    }
    return (ObjVisible(obj) & 0xFF) == 1;
}

// 0x800B1D18
/* Returns the global D_800D12EC (vehicle mode). */
int func_800B1D18(void)
{
    return D_800D12EC;
}

// 0x800B1D28
/* Sets the global D_800D12EC (vehicle mode). */
void func_800B1D28(int a)
{
    D_800D12EC = a;
}

// 0x800B1D38
/* The state function of a vehicle slot (one call per frame; the slot state is 3..0x29): decrements the timers f54 / fDE,
 * counts f120, then runs the handler of the state: 3 picks the next state from the ObjVisible class; 5..0xB and 0xE
 * (damage states: func_800B15F8 first) and 0x1D wait; 0x1B follows the player (copies the actor to the player, func_800B48AC /
 * func_8003B7B4, globals D_800D12F0..FC / D_800D2AE1); 0x1C, 0x22, 0x23, 0x25 run func_800AE07C / func_800B0EE4 with the
 * contact check func_800B5054; 0x20 and 0x27 are the driven state with the stopped speed; 0x21 makes smoke / sparks; 0x28 and
 * 0x29 count down the crash scene (D_800D2DA8) and end the level (Core_State 7). func_800B0EE4 returning 2 ends the slot
 * (func_800B1AB0 / func_800AB75C). At the end the contact sound / damage record func_800AB814 is made when the slot was
 * not marked as handled (s6). Returns 0 or the result of the end call. */
int func_800B1D38(FileSlot *slot)
{
    Veh *v = (Veh *)slot->request;
    Actor *act = (Actor *)v;
    Actor *pl = *(Actor **)((u8 *)D_800D26F8[0] + 0x38);
    int s6 = 1;
    int s7 = 0;
    int skip = 0;
    int r;
    FileSlot *other;
    void *tile;

    if (slot->state == 5 || slot->state == 0xE) {
        if ((u16)func_800B15F8((u8 *)slot, (s32 *)v, v) != 0) {
            return (s16)func_800AB75C(slot);
        }
        skip = 1;
    } else if (slot->state == 0x1D && (ObjVisible(v) & 0xFF) == 0) {
        if (func_800AB7E0((s32 *)v, (s32 *)pl) < 0x2800) {
            v->f116 = v->f116 & 0xEFFF;
            slot->state = 0x20;
        }
        skip = 1;
    }
    if (!skip) {
        if (v->f116 & 0x2000) {
            return (s16)func_800AB75C(slot);
        }
        if ((ObjVisible(v) & 0xFF) == 0 && D_800D26F8[0]->progress == 0x1C) {
            return (s16)func_800AB75C(slot);
        }
    }
    if (*(s32 *)&v->f54 > 0) {
        *(s32 *)&v->f54 = *(s32 *)&v->f54 - 1;
    }
    if (v->fDE != 0) {
        v->fDE = v->fDE - 1;
    }
    v->f120 = v->f120 + 1;
    switch (slot->state) {
    case 3:
        v->f46 = -1;
        s6 = 0;
        switch (ObjVisible(v) & 0xFF) {
        case 0:
            slot->state = 0x20;
            break;
        case 12:
            slot->state = 0x21;
            v->f116 |= 0x20;
            break;
        case 2:
        case 6:
        case 8:
            slot->state = 0x25;
            v->f116 |= 0x20;
            break;
        case 4:
        case 5:
            slot->state = 0x22;
            v->f116 |= 0x20;
            break;
        case 10:
            slot->state = 0x23;
            break;
        default:
            slot->state = 0x1D;
            if ((u16)func_800B1CD4(v) == 1) {
                v->fE6 = 0;
                v->fE8 = 0;
                v->f116 |= 2;
            }
            break;
        }
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 14:
        slot->state = 0x1D;
        break;
    case 0x1B:
        D_800D2DB0 = 0;
        v->b109 = func_8002E6AC((s16)v->f11C);
        v->b108 = v->b109;
        func_800B3094(slot, &other);
        func_800ACC6C(slot, other);
        if ((s16)func_800B0EE4(pl, slot, v, act) == 2) {
            return (s16)func_800B1AB0(slot, v);
        }
        if ((D_800D28C8[0] & 3) != 0) {
            int s5 = 0;
            u8 *s3;

            if (pl->f58 & 0x10000) {
                s5 = *((u8 *)pl + 0x8A) << 8;
            }
            s3 = *(u8 **)((u8 *)pl + 0x50);
            if (s3 == 0) {
                CORE_FAIL(D_8008EAF8, 0x20E2);
            }
            s3 = *(u8 **)(s3 + 0x38);
            if (s3 == 0) {
                CORE_FAIL(D_8008EAF8, 0x20E5);
            }
            pl->x = act->x;
            pl->y = act->y;
            pl->z = act->z;
            pl->f10 = act->f10;
            pl->f12 = act->f12;
            pl->f14 = act->f14;
            func_800B48AC(s3);
            func_8003B7B4(s3, s5);
        }
        if (v->f116 & 0x4000) {
            func_800AB814((u8 *)act, (u8 *)v, 5, 0, 0);
        }
        D_800D12F0 = act->x;
        D_800D12F4 = act->y;
        D_800D12F8 = act->z;
        D_800D12FC = act->f12;
        D_800D2AE1 = func_8002E6AC(act->f12);
        break;
    case 0x1D:
        func_800425C0(v);
        func_800AE07C(slot);
        if ((s16)func_800B0EE4(pl, slot, v, act) == 2) {
            return (s16)func_800B1AB0(slot, v);
        }
        break;
    case 0x1E:
        CORE_FAIL(D_8008EAF8, 0x2193);
        break;
    case 0x1F:
        s6 = 0;
        break;
    case 0x27:
        D_800D2DA8 = D_800D2DA8 - 1;
        if (D_800D2DA8 == 0) {
            D_800D2DA8 = 0x3C;
            slot->state = 0x28;
            func_800A1F50(act->map, D_800D2AA0, 0x50 | (func_8004F924() & 3), 0, 0);
            break;
        }
        /* fall through */
    case 0x20:
        v->fE8 = 0;
        v->f116 = (v->f116 | 2) & 0xEFFF;
        if ((s16)func_800B0EE4(pl, slot, v, act) == 2) {
            return (s16)func_800B1AB0(slot, v);
        }
        v->f11A = func_800AB18C(v->f11A, 0, (s16)v->fF4 >> 4);
        break;
    case 0x21:
        func_800425C0(v);
        D_800D29B0 = D_800D29B0 & -5;
        if ((func_8004F924() & 0x1F) == 0) {
            int t = func_8004F924() & 3;

            D_800D12E8 = t;
            if (t >= 0) {
                if (t < 2) {
                    D_800D12E8 = -1;
                } else if (t < 4) {
                    D_800D12E8 = 1;
                }
            }
        }
        if ((func_8004F924() & 0x1F) == 0) {
            FileSlot *e;

            if ((func_8004F924() & 0x3F) < 0x21) {
                s32 pos[3];

                pos[0] = act->x + (D_80062C50[(u16)act->f12 & 0xFFF] >> 3);
                pos[2] = act->z + (D_80062C50[(act->f12 + 0x400) & 0xFFF] >> 3);
                pos[1] = act->y + 0x200;
                e = func_800BDDD4((Veh *)act, 0, pos, 0x26);
            } else {
                e = func_800BDDD4((Veh *)act, 0, (s32 *)act, 0x22);
            }
            if (e) {
                func_80050780(D_800D2A9C, e);
            }
        }
        func_800AE07C(slot);
        tile = act->tile;
        if ((s16)func_800B0EE4(pl, slot, v, act) != 2) {
            func_800B5054(slot, 4, 0, tile, act->tile, act->map);
        } else {
            D_800D29B0 = D_800D29B0 | 4;
            return (s16)func_800AB75C(slot);
        }
        break;
    case 0x1C:
    case 0x22:
    case 0x23:
    case 0x25:
        func_800425C0(v);
        func_800AB214(act);
        func_800AE07C(slot);
        tile = act->tile;
        if ((s16)func_800B0EE4(pl, slot, v, act) == 2) {
            return (s16)func_800B1AB0(slot, v);
        }
        if (v->f116 & 0x400) {
            func_800B5054(slot, 4, 0, tile, act->tile, act->map);
        }
        break;
    case 0x28:
        if (D_800D2DA8 == 0x3C) {
            func_800B1BFC(act, (Actor *)func_800B1D18());
        }
        D_800D2DA8 = D_800D2DA8 - 1;
        func_800B1B98((Veh *)act);
        if (D_800D2DA8 == 0) {
            D_800D2DA8 = 0xA;
            slot->state = 0x29;
        }
        break;
    case 0x29:
        D_800D2DA8 = D_800D2DA8 - 1;
        if (D_800D2DA8 == 0) {
            Core_State = 7;
            D_800D2A94[0] = D_800D2A94[0] | 0x22;
        }
        break;
    default:
        break;
    }
    if ((ObjVisible(v) & 0xFF) == 0) {
        if (((Actor *)(*(u8 **)((u8 *)D_800D26F8[0] + 0x38)))->f58 & 0x10000) {
            s7 = func_8004F924() & 0xFFF;
        }
    } else if (v->f116 & 0x400) {
        s7 = 0x2FFF;
    }
    if (Core_Flags & 2) {
        if ((ObjVisible(v) & 0xFF) == 0 && pl->f4C == (u32)slot) {
            s6 = 0;
        }
    }
    if ((u16)s6 != 0) {
        func_800AB814((u8 *)act, (u8 *)v, v->fE4, 0, s7);
    }
    return 0;
}

// 0x800B26A0
/* Loads the sub file D_8008EC94 of the file D_80061CB0[0] (size at least 0x280) into a fresh block and copies its 0x280
 * bytes to D_800D2B28; fatal errors for a missing or small sub file, a failed allocation and a failed setup. */
void VehicleHandler(void)
{
    s32 size;
    u8 *buf;

    size = Mcd_GetSubFileSize((u32)D_80061CB0, D_8008EC94);
    if (size == 0) {
        CORE_FAIL(D_8008EAF8, 0x2291);
    }
    if ((u32)size < 0x280) {
        CORE_FAIL(D_8008EAF8, 0x2292);
    }
    buf = Memory_Alloc(size);
    if (buf == 0) {
        CORE_FAIL(D_8008EAF8, 0x2295);
    }
    if (Asset_Setup_2(D_80061CB0, buf, D_8008EC94) != 0) {
        CORE_FAIL(D_8008EAF8, 0x2298);
    }
    Core_CopyTo(D_800D2B28, buf, 0x280);
    Asset_Clean_Data(buf);
}

// 0x800B282C
/* Visibility class of an object by its byte 0xDD: 0..5 give 0, 14 gives 6, 15 gives 8, 16 gives 4, 17 gives 2, 18 gives
 * 12, 19 gives 10; 6..13 and anything from 20 give 1. */
u32 ObjVisible(void *obj)
{
    switch (((u8 *)obj)[0xDD]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return 0;
    case 14:
        return 6;
    case 15:
        return 8;
    case 16:
        return 4;
    case 17:
        return 2;
    case 18:
        return 0xC;
    case 19:
        return 0xA;
    default:
        return 1;
    }
}

// 0x800B2898
/* Creates a file slot with the state function func_800B2C38 (func_80050364) and fills its request block: flags 0xA00, two
 * byte values 10 and 20, the halfwords 0 / 2 and bytes 4 / 5 copied from `rec`, 0xE10 at 0xA. Returns the slot, 0 when none
 * is free. */
FileSlot *func_800B2898(void *p)
{
    const u8 *rec = p;
    FileSlot *slot = func_80050364((FileCb)func_800B2C38, -1);
    u8 *obj;

    if (!slot) {
        return 0;
    }
    obj = (u8 *)slot->request;
    slot->flags = (u8)slot->flags | 0xA00;
    obj[8] = 10;
    obj[9] = 20;
    *(u16 *)obj = *(const u16 *)rec;
    *(u16 *)(obj + 2) = *(const u16 *)(rec + 2);
    obj[4] = rec[4];
    obj[5] = rec[5];
    obj[6] = 0;
    obj[7] = 0;
    *(u16 *)(obj + 0xA) = 0xE10;
    return slot;
}

// 0x800B292C
/* Picks a spawn point for a vehicle object near the player (the scene actor): the position `pos` starts at the player
 * and is moved to the border of the 64 block cell the player stands in, on the side that func_800B19F4 reports (or
 * func_8002E6E8 of the heading when the player is outside: the side code 0, 2, 4, 6), the side being mirrored when `mode` is
 * 0 and a random number from func_8004F924 & 3 is 0; *aux gets the matching heading (0, 0x400, 0x800, 0xC00). The point is
 * checked with func_800B32D4 for the side found at the new position; on failure x and z are cleared. Returns 1 for a usable
 * point, otherwise 0. */
int func_800B292C(s32 *pos, s16 *aux, int mode)
{
    Actor *act = *(Actor **)((u8 *)D_800D26F8[0] + 0x38);
    u16 s3;
    u16 s4 = 0;
    u16 s5 = 0;
    u8 s1;
    int a0, a1, a2, a3, t0;
    int side;

    if ((u8)mode == 0) {
        s3 = (func_8004F924() & 3) != 0;
    } else {
        s3 = 1;
        s4 = 1;
    }
    pos[0] = act->x;
    pos[1] = act->y;
    pos[2] = act->z;
    s1 = func_8002E6AC(act->f12);
    a0 = func_800B19F4(pos);
    if ((u8)a0 == 8) {
        a0 = func_8002E6E8(s1);
    }
    t0 = pos[0] / 32768;
    a1 = t0 << 6;
    a2 = pos[2] / 32768;
    a3 = a2 << 6;
    if (s3 == 1) {
        switch ((u8)a0) {
        case 2:
            pos[0] = (a1 + 0x3F) << 9;
            pos[2] = (a3 + 0x1E) << 9;
            *aux = 0xC00;
            break;
        case 0:
            pos[0] = (a1 + 0x1E) << 9;
            pos[2] = a2 << 15;
            *aux = 0;
            break;
        case 4:
            pos[0] = (a1 + 0x21) << 9;
            pos[2] = (a3 + 0x3F) << 9;
            *aux = 0x800;
            break;
        case 6:
            pos[0] = t0 << 15;
            pos[2] = (a3 + 0x21) << 9;
            *aux = 0x400;
            break;
        default:
            break;
        }
    } else {
        switch ((u8)a0) {
        case 2:
            pos[0] = (a1 + 0x3F) << 9;
            pos[2] = (a3 + 0x21) << 9;
            *aux = 0x400;
            break;
        case 0:
            pos[0] = (a1 + 0x21) << 9;
            pos[2] = a2 << 15;
            *aux = 0x800;
            break;
        case 4:
            pos[0] = (a1 + 0x1E) << 9;
            pos[2] = (a3 + 0x3F) << 9;
            *aux = 0;
            break;
        case 6:
            pos[0] = t0 << 15;
            pos[2] = (a3 + 0x1E) << 9;
            *aux = 0xC00;
            break;
        default:
            break;
        }
    }
    side = (u8)func_800B19F4(pos);
    switch (side) {
    case 0:
    case 2:
    case 4:
    case 6:
        if ((u16)func_800B32D4(side, pos, s4) == 1) {
            s5 = 1;
        }
        break;
    default:
        break;
    }
    if (s5 == 0) {
        pos[0] = 0;
        pos[2] = 0;
        *aux = 0;
        return 0;
    }
    return 1;
}

// 0x800B2C38
/* State function of the slot made by func_800B2898 (the spawn timer of vehicle objects): counts the halfword 0xA of the
 * request block down (reloading 0xE10 and the byte 9 = 20 at 0), moves the state 3 to 0x22 and in the state 0x22 waits for the
 * delay 0xC; then picks an object kind (6, or func_80032CCC of the actor cell; above 6 is a fatal error), asks func_800AB2C8 /
 * func_800B2EA8 / func_800ABF60 whether a spawn is allowed (the byte 9 counts the spawns for the big kinds), finds a point
 * (func_800B292C) and creates the object with func_800AC034, queueing it (func_800507C8, func_800B3018). The delay 0xC
 * is then set to a random value between the halfwords 0 and 2 of the block. Always returns 0. */
int func_800B2C38(FileSlot *slot)
{
    u8 *obj = (u8 *)slot->request;
    Actor *actor = *(Actor **)((u8 *)D_800D26F8[0] + 0x38);
    u16 t = *(u16 *)(obj + 0xA);
    int kind;
    int s0;
    FileSlot *n;
    s32 pos[3];
    s16 aux;

    if (t == 0) {
        *(u16 *)(obj + 0xA) = 0xE10;
        obj[9] = 0x14;
    } else {
        *(u16 *)(obj + 0xA) = t - 1;
        if ((u16)(t - 1) == 0) {
            *(u16 *)(obj + 0xA) = 0xE10;
            obj[9] = 0x14;
        }
    }
    switch (slot->state) {
    case 0x21:
        return 0;
    case 3:
        *(u16 *)(obj + 0xC) = 0;
        slot->state = 0x22;
        return 0;
    case 0x22:
        break;
    default:
        return 0;
    }
    if (*(u16 *)(obj + 0xC) != 0) {
        *(u16 *)(obj + 0xC) = *(u16 *)(obj + 0xC) - 1;
        return 0;
    }
    if (D_800D28C3[0] == 2) {
        kind = 6;
    } else {
        kind = func_80032CCC(actor->cell);
    }
    kind = (u8)kind;
    if ((u32)kind >= 7) {
        CORE_FAIL(D_8008EAF8, 0x2423);
    }
    s0 = func_800AB2C8(kind);
    if ((u8)s0 >= 0xE) {
        if ((u8)func_800B2EA8(0) >= 4) {
            return 0;
        }
        if (obj[9] == 0) {
            return 0;
        }
        obj[9] = obj[9] - 1;
    } else if ((u8)func_800B2EA8(1) >= 6) {
        if ((u16)func_800ABF60() == 0) {
            return 0;
        }
    }
    func_800B292C(pos, &aux, 0);
    n = func_800AC034((u8)s0, actor, 1, pos[0], pos[2], aux);
    if (n) {
        func_800507C8((u32)D_800D2ABC, n);
        func_800B3018(n->request);
    }
    {
        int r = (u16)func_8004F924();
        int d = *(u16 *)(obj + 2) - *(u16 *)obj;
        u16 h0 = *(u16 *)obj;

        *(u16 *)(obj + 0xC) = h0 + r % d;
        if ((u16)(h0 + r % d) == 0) {
            return 0;
        }
    }
    *(u16 *)(obj + 0xC) = *(u16 *)(obj + 0xC) - 1;
    return 0;
}

// 0x800B2EA8
/* Reads byte 6 (index 0) or 7 (index 1) of the request block of the slot found for D_800D2AB8 (func_80050740); 0 when
 * there is no slot. An index of 2 or more is a fatal error. */
u8 func_800B2EA8(u8 idx)
{
    FileSlot *s;

    if (idx >= 2) {
        CORE_FAIL(D_8008EAF8, 0x2479);
    }
    s = func_80050740(D_800D2AB8);
    if (s) {
        u8 *req = (u8 *)s->request;

        return idx ? req[7] : req[6];
    }
    return 0;
}
