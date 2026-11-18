/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables */
/* OVERLAY2.OVL 0x800B2F4C-0x800C604C: object helpers, path finding, cheats and misc game code. */
#include "ovl2.h"

// 0x800B2F4C
/* Counts down the "hit" timer of an object's slot: finds the object's slot in the list D_800D2AB8, and by the kind
 * (ObjVisible) decrements byte 7 of its block for kind 1; otherwise byte 6, and for the kinds 6 and 8 also the global
 * counters D_800D2900 / D_800D28FF (each stops at 0). */
void func_800B2F4C(void *p)
{
    FileSlot *s = func_80050740(D_800D2AB8);
    u8 *o;
    u8 k;
    u8 *cnt;

    if (s == NULL) {
        return;
    }
    o = (u8 *)FLD32(s, 0x38);
    k = ObjVisible(p);
    if (k == 1) {
        if (o[7] != 0) {
            o[7]--;
        }
        return;
    }
    if (o[6] != 0) {
        o[6]--;
    }
    if (k == 6) {
        cnt = &D_800D2900;
    } else if (k == 8) {
        cnt = &D_800D28FF;
    } else {
        return;
    }
    if (*cnt != 0) {
        (*cnt)--;
    }
}

// 0x800B3018
/* Counts up the timer of an object's slot (the counterpart of func_800B2F4C): byte 7 of the block for kind 1, else byte 6. */
void func_800B3018(void *p)
{
    FileSlot *s = func_80050740(D_800D2AB8);
    u8 *o;

    if (s != NULL) {
        o = (u8 *)FLD32(s, 0x38);
        if ((u8)ObjVisible(p) == 1) {
            o[7]++;
        } else {
            o[6]++;
        }
    }
}

// 0x800B3094
/* Finds the object in the list D_800D2ABC that is closest to the given slot's object (func_800AB7E0 distance) and returns
 * the closest one that is also within 0x2800 units, nearer than the best so far in the plane (func_8002E420) and has a free
 * line (func_800C3010 with 0xF74); *out receives the plain closest object (distance < 0x1600). */
FileSlot *func_800B3094(FileSlot *slot, FileSlot **out)
{
    s32 *me = (s32 *)FLD32(slot, 0x38);
    int bestAny = 0x1600;
    int bestSee = 0x1600;
    s16 zero[3] = {0, 0, 0};
    s16 diff[3];
    s16 sub[3];
    FileSlot *res = NULL;
    FileSlot *s;

    *out = NULL;
    for (s = func_80050740(D_800D2ABC); s != NULL; s = func_80050758(D_800D2ABC)) {
        s32 *other = (s32 *)FLD32(s, 0x38);
        int d;

        if (other == me) {
            continue;
        }
        d = func_800AB7E0(other, me);
        if (d < bestAny) {
            bestAny = d;
            *out = s;
        }
        if (d < 0x2800) {
            int r;

            diff[0] = me[0] - other[0];
            diff[1] = me[1] - other[1];
            diff[2] = me[2] - other[2];
            r = func_8002E420(zero, diff, sub);
            if (r < bestSee) {
                if ((u16)func_800C3010(me, other, 0xF74) != 0) {
                    res = s;
                    bestSee = r;
                }
            }
        }
    }
    return res;
}

// 0x800B31FC
/* Sets or clears bit 0 of the halfword 0x116 of the first object of the list D_800D2ABC: set for the difficulty
 * D_800D28C8 & 3 == 1, or == 2 in a round other than 2, or when the object kind (ObjVisible) is 6, 2 or 8. */
void func_800B31FC(void)
{
    FileSlot *s = func_80050740(D_800D2ABC);
    u8 *o;
    int r;

    if (s == NULL) {
        return;
    }
    r = D_800D28C8[0] & 3;
    o = (u8 *)FLD32(s, 0x38);
    if ((r == 2 && D_800D28C3[0] != 2) || (r != 2 && r == 1) || (u8)ObjVisible(o) == 6 || (u8)ObjVisible(o) == 2 ||
        (u8)ObjVisible(o) == 8) {
        FLD16(o, 0x116) |= 1;
    } else {
        FLD16(o, 0x116) &= 0xFFFE;
    }
}

// 0x800B32D4
/* Tests the map cell next to a position in the direction dir (0, 2, 4, 6): the position / 0x8000 * 0x40 is shifted by
 * the direction's offsets, func_800337C8 returns the block there; returns 1 when the block type (byte 3) is 0xD3, or 0xF3
 * with `flag` set, else 0 (also for odd directions). */
u16 func_800B32D4(u32 dir, s32 *pos, u32 flag)
{
    int xs = (pos[0] / 0x8000) << 6;
    int zs = (pos[2] / 0x8000) << 6;
    int x, z;
    u8 *r;

    switch ((u8)dir) {
    case 0:
        x = (xs + 0x21) << 9;
        z = (zs + 0x3F) << 9;
        break;
    case 2:
        x = xs << 9;
        z = (zs + 0x21) << 9;
        break;
    case 4:
        x = (xs + 0x1E) << 9;
        z = zs << 9;
        break;
    case 6:
        x = (xs + 0x3F) << 9;
        z = (zs + 0x1E) << 9;
        break;
    default:
        return 0;
    }
    r = (u8 *)func_800337C8(x, z);
    if (r == NULL) {
        return 0;
    }
    if (r[3] == 0xD3) {
        return 1;
    }
    if (r[3] == 0xF3 && (u16)flag != 0) {
        return 1;
    }
    return 0;
}

// 0x800B33C8
/* Appends the byte v to the buffer at position n unless it is full (n == max); returns the new count. */
u32 func_800B33C8(u8 *buf, u8 v, u32 n, u32 max)
{
    if ((u8)n == (u8)max) {
        return (u8)n;
    }
    buf[(u8)n] = v;
    return (u8)(n + 1);
}

// 0x800B33F0
/* Looks the byte key up in the first n bytes of the buffer; returns its index or -1. */
int func_800B33F0(u32 key, u8 *buf, u32 n)
{
    s8 i;

    n &= 0xFF;
    if (n == 0) {
        return -1;
    }
    for (i = 0; i < (int)n; i++) {
        if (buf[i] == (u8)key) {
            return i;
        }
    }
    return -1;
}

// 0x800B3448
/* Collects the directions (0, 2, 4, 6) in which func_800B32D4 finds a door block next to the position into the buffer
 * (at most 4); returns how many. */
u32 func_800B3448(u8 *buf, s32 *pos)
{
    u32 n = 0;
    u32 d;

    for (d = 0; d < 8; d += 2) {
        if ((u16)func_800B32D4(d, pos, 1) == 1) {
            n = func_800B33C8(buf, d, n, 4);
        }
    }
    return (u8)n;
}

// 0x800B3560
/* Places a freshly picked object on a free spot: func_800B292C finds the position (sp+0x10) and the angle (sp+0x20); then
 * the object block gets state 0x1D in its slot, the start values from the kind table D_800D2B3A (speed 'x << 9 / 20 << 12'),
 * the position and angle, the model index from func_8002E6AC and cleared timers, runs the set-up calls (func_80090448,
 * func_800AEADC, func_800ABDEC) and finally the ground height at that position. */
void func_800B3560(FileSlot *s1, Fsm *unused)
{
    s32 pos[3];
    s32 aux[3];
    u8 *o = (u8 *)FLD32(s1, 0x38);
    u8 k;
    int v1, t, r;

    if ((u16)func_800B292C(pos, (s16 *)aux, 1) == 0) {
        return;
    }
    *(u16 *)((u8 *)s1 + 0x32) = 0x1D;
    k = o[0xDD];
    v1 = D_800D2B3A[k * 16] << 9;
    FLD32(o, 0xD8) = 0;
    o[0x104] = 0;
    FLD16(o, 0x116) &= 0xFFF9;
    o[0x105] = 1;
    t = (v1 / 20) << 12;
    FLD32(o, 0xE8) = t;
    FLD32(o, 0x124) = t;
    FLD32(o, 0) = pos[0];
    FLD32(o, 4) = pos[1];
    FLD16(o, 0x10) = 0;
    FLD16(o, 0x12) = 0;
    FLD16(o, 0x14) = 0;
    FLD16(o, 0x18) = 0;
    FLD16(o, 0x1A) = 0;
    FLD16(o, 0x1C) = 0;
    FLD16(o, 0x20) = 0;
    FLD16(o, 0x22) = 0;
    FLD16(o, 0x24) = 0;
    FLD16(o, 0x22) = (u16)-8;
    FLD16(o, 0x12) = *(u16 *)&aux[0];
    FLD32(o, 8) = pos[2];
    r = func_8002E6AC((s16)aux[0]);
    o[0x109] = r;
    o[0x10A] = r;
    FLD16(o, 0x38) = 0;
    FLD16(o, 0x3A) = 0;
    FLD16(o, 0x3C) = 0;
    FLD16(o, 0x11A) = 0;
    FLD16(o, 0x11E) = 0;
    FLD16(o, 0x11C) = FLD16(o, 0x12);
    FLD16(o, 0x118) = FLD16(o, 0x12);
    o[0x108] = o[0x109];
    Debug_Info_ovl2(NULL, (Actor *)o, D_8008ED10);
    func_80090448_2((Actor *)o, 0xB);
    func_800AEADC(o, o);
    func_800ABDEC(s1, 0);
    FLD32(o, 4) = func_800338DC((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
}

// 0x800B36EC
/* Starts the sound of an object's kind (D_800D135C[kind] for kinds 0..6, buffer D_800D2DB0); returns 1, or 0 for other kinds. */
u32 func_800B36EC(u8 *o)
{
    u8 k = o[0xDD];

    if (k < 7) {
        func_80040CB0(D_800D135C[k], &D_800D2DB0);
        return 1;
    }
    return 0;
}

// 0x800B3740
/* Camera shake / hint reaction to a slot of state 0xA with a target: when the target's object is the player (flag == 1) or
 * of kind 1 and the level flag bit 1 is set, tells the player's object (func_800C8E50) with strength 3, or 5 when the
 * target's halfword 0xE4 is 0x26. */
void func_800B3740(FileSlot *slot, u32 flag)
{
    FileSlot *target;
    u8 *o;
    int a2;

    if (*(u16 *)slot != 0xA) {
        return;
    }
    target = (FileSlot *)FLD32(slot, 8);
    if (target == NULL) {
        return;
    }
    o = (u8 *)FLD32(target, 0x38);
    if ((u16)flag != 1 && (u8)ObjVisible(o) != 1) {
        return;
    }
    a2 = FLD16(o, 0xE4) == 0x26 ? 5 : 3;
    if (D_800D29A8[0] & 2) {
        FileSlot *q = (FileSlot *)FLD32(FLD32(D_800D26F8[0], 0x38), 0x4C);

        if (q != NULL) {
            func_800C8E50(q, NULL, a2, 5);
        }
    }
}

// 0x800B3804
/* Replaces the helper object D_800D138C: frees the old one (func_800B3858), creates a new one from the given actor
 * (func_800B38FC). */
void func_800B3804(Actor *a)
{
    if (D_800D138C != 0) {
        func_800B3858();
    }
    D_800D138C = func_800B38FC(a);
}

// 0x800B3858
/* Frees the helper object D_800D138C from the list D_800D2AA8 and clears the pointer. */
void func_800B3858(void)
{
    if (D_800D138C != 0) {
        func_80050814(D_800D2AA8[0], (void *)D_800D138C);
        D_800D138C = 0;
    }
}

// 0x800B38A4
/* Draws / updates the helper object D_800D138C (func_800B48AC, then func_8003B7B4 with 0) when it exists. */
void func_800B38A4(void)
{
    if (D_800D138C != 0) {
        func_800B48AC((void *)FLD32(D_800D138C, 0x38));
        func_8003B7B4((u8 *)FLD32(D_800D138C, 0x38), 0);
    }
}

// 0x800B38FC
/* Creates the helper object slot (state function func_800B4FD8, 0x65C bytes) as a copy of the given actor's placement:
 * position, angles (0x10, 0x12, 0x14), halfword 0x28 and words 0x2C, 0x30; the actor itself is kept at 0x34, the rotation
 * speeds are cleared; the slot is put into the list D_800D2AA8. Returns the slot or NULL. */
u32 func_800B38FC(Actor *a)
{
    FileSlot *s1 = func_80050364((FileCb)func_800B4FD8, 0x65C);
    u8 *o;
    u32 v;

    if (s1 != NULL) {
        FLD16(s1, 0x36) = *((u8 *)s1 + 0x36) | 0xB00;
        o = (u8 *)FLD32(s1, 0x38);
        FLD32(o, 0) = FLD32(a, 0);
        FLD32(o, 4) = FLD32(a, 4);
        FLD32(o, 8) = FLD32(a, 8);
        FLD16(o, 0x10) = FLD16(a, 0x10);
        FLD16(o, 0x12) = FLD16(a, 0x12);
        v = FLD16(a, 0x14);
        FLD16(o, 0x20) = 0;
        FLD16(o, 0x22) = 0;
        FLD16(o, 0x24) = 0;
        FLD16(o, 0x18) = 0;
        FLD16(o, 0x1A) = 0;
        FLD16(o, 0x1C) = 0;
        FLD16(o, 0x14) = v;
        FLD16(o, 0x28) = FLD16(a, 0x28);
        FLD32(o, 0x2C) = FLD32(a, 0x2C);
        v = FLD32(a, 0x30);
        FLD32(o, 0x34) = (u32)a;
        FLD16(o, 0x658) = 0;
        FLD32(o, 0x30) = v;
        func_80050780(D_800D2AA8, s1);
    }
    return (u32)s1;
}

// 0x800B39E8
/* Looks up the three model data pointers of the player: for the helper object (or the player when there is none, by flag
 * bit 2) the entry 0 of the model table gives words 0x10, 0x14 to *a1, *a2; otherwise the entry 6 and the player's block at
 * 0x68 (+0x20, +0x5E8); word 0x18 of the entry goes to *a3. */
void func_800B39E8(u32 id, u32 *a1, u32 *a2, u32 *a3)
{
    u8 *s0 = (u8 *)FLD32(D_800D26F8[0], 0x38);
    u8 *m;
    int cond;

    if (D_800D138C == 0) {
        cond = (FLD32(s0, 0x58) >> 2) & 1;
    } else {
        cond = id == FLD32(D_800D138C, 0x38);
    }
    if ((u16)cond != 0) {
        m = (u8 *)Models_GetEntry(0);
        *a1 = FLD32(m, 0x10);
        *a2 = FLD32(m, 0x14);
    } else {
        m = (u8 *)Models_GetEntry(6);
        *a1 = FLD32(s0, 0x68) + 0x20;
        *a2 = FLD32(s0, 0x68) + 0x5E8;
    }
    *a3 = FLD32(m, 0x18);
}

// 0x800B3ACC
/* Fills the model vertex cache of an object (halfwords from 0x38 on, 4 values per vertex, 8 bytes each) from the player's
 * model tables (t1: x / y pairs, t2: z values, picked by func_800B39E8) using the vertex indices stored in the model
 * header m (0x00 / 0x34 by the player flag, 0x36, 0x38, 0x3A, 0x3C, 0x3E); for a player with flag bit 2 the first 7 vertices
 * are rotated by the matrix of the inverse look angle of the helper object and moved by a sixth of its tilt. Returns 1 when
 * a model header was found. */
u32 func_800B3ACC(u8 *o)
{
    u16 *t1, *t2;
    u8 *m;
    u8 *s0 = (u8 *)FLD32(D_800D26F8[0], 0x38);
    int i0, i1, i2, i3, i4, i5;

#define PX(i) t1[(i) * 2]
#define PY(i) t1[(i) * 2 + 1]
#define PZ(i) t2[(i)]
    func_800B39E8((u32)o, (u32 *)&t1, (u32 *)&t2, (u32 *)&m);
    if (m != NULL) {
        i0 = (FLD32(s0, 0x58) & 0x100000) ? FLD16(m, 2) : FLD16(m, 0x3E);
        FLD16(o, 0x3C) = PZ(i0);
        FLD16(o, 0x38) = PX(i0);
        FLD16(o, 0x3A) = PY(i0);
        i1 = FLD16(m, 0x3C);
        FLD16(o, 0x44) = PZ(i1);
        FLD16(o, 0x40) = PX(i1);
        FLD16(o, 0x42) = PY(i1);
        i2 = FLD16(m, 0x3A);
        FLD16(o, 0x4C) = PZ(i2);
        FLD16(o, 0x48) = PX(i2);
        FLD16(o, 0x4A) = PY(i2);
        i3 = FLD16(m, 0x38);
        FLD16(o, 0x54) = ((s16)FLD16(o, 0x4C) + (s16)PZ(i3)) >> 1;
        FLD16(o, 0x50) = ((s16)FLD16(o, 0x48) + (s16)PX(i3)) >> 1;
        FLD16(o, 0x52) = ((s16)FLD16(o, 0x4A) + (s16)PY(i3)) >> 1;
        i3 = FLD16(m, 0x38);
        FLD16(o, 0x5C) = PZ(i3);
        FLD16(o, 0x58) = PX(i3);
        FLD16(o, 0x5A) = PY(i3);
        i4 = FLD16(m, 0x36);
        FLD16(o, 0x64) = PZ(i4);
        FLD16(o, 0x60) = PX(i4);
        FLD16(o, 0x62) = PY(i4);
        i5 = (FLD32(s0, 0x58) & 0x100000) ? FLD16(m, 0) : FLD16(m, 0x34);
        FLD16(o, 0x6C) = PZ(i5);
        FLD16(o, 0x68) = PX(i5);
        FLD16(o, 0x6A) = PY(i5);
    }
    if (FLD32(s0, 0x58) & 4) {
        u8 *s4 = (u8 *)FLD32(FLD32(s0, 0x4C), 0x38);
        s16 ang[3];
        Matrix mat;
        int i;

        ang[0] = FLD16(s4, 0x38);
        ang[1] = FLD16(s4, 0x3A);
        ang[0] = (-(int)FLD16(s4, 0x38)) & 0xFFF;
        ang[2] = FLD16(s4, 0x3C);
        func_8002E494(ang, &mat);
        for (i = 0; i < 7; i++) {
            ApplyMatrixSV(&mat, o + 0x38 + i * 8, o + 0x38 + i * 8);
            FLD16(o + i * 8, 0x3C) = FLD16(o + i * 8, 0x3C) - (s16)FLD16(FLD32(s4, 0x34), 0x20) / 6;
        }
    }
    return m != NULL;
#undef PX
#undef PY
#undef PZ
}

// 0x800B3E90
/* Angle of the second vector (halfwords 0x60..0x64) as seen from the first (0x40..0x44) via func_8002E3B4, plus the angle at
 * 0x12 of the block at 0x34 and 0x400, masked to 12 bits. */
u32 func_800B3E90(u8 *o)
{
    s32 v1[3];
    s32 v2[3];
    int r;

    v1[0] = (s16)FLD16(o, 0x40);
    v1[1] = (s16)FLD16(o, 0x42);
    v1[2] = (s16)FLD16(o, 0x44);
    v2[0] = (s16)FLD16(o, 0x60);
    v2[1] = (s16)FLD16(o, 0x62);
    v2[2] = (s16)FLD16(o, 0x64);
    r = func_8002E3B4_2(v2, v1);
    return (FLD16(FLD32(o, 0x34), 0x12) + r + 0x400) & 0xFFF;
}

// 0x800B3F18
/* Clears the three halfwords at 0x38 of the records 7..55 (8 bytes each) of the object, when func_800B3ACC returns non-zero;
 * returns that result. */
u16 func_800B3F18(u8 *o)
{
    u16 n = func_800B3ACC(o);
    u32 i, j;

    if (n == 0) {
        return 0;
    }
    for (i = 1; i < 8; i++) {
        for (j = 0; j < 7; j++) {
            u8 *r = o + (((j + i * 7) & 0xFFFF) << 3);

            FLD16(r, 0x38) = 0;
            FLD16(r, 0x3A) = 0;
            FLD16(r, 0x3C) = 0;
        }
    }
    return n;
}

// 0x800B3FA8
/* Builds the 7 x 6 quad list of the player's cloth / cape mesh in the object block: for the difficulty D_800D28C8 & 3
 * (0, 1, 2; 3 = nothing) and the round D_800D28C3 it picks a colour index table from D_800D1374 and the base value of the
 * byte 0x65A (100, 55, 80; two less with the player flag bit 2); every quad record (12 bytes at 0x1F8) gets four vertex
 * indices (mirrored order for the second half of a row), the colour byte from the table, then the 8 x 7 height table at
 * 0x498 is filled with a V shaped profile. */
u16 func_800B3FA8(void *obj)
{
    u8 *o = (u8 *)obj;
    u16 n = func_800B3F18(o);
    u8 *tab;
    u32 t1, a1;
    int round = D_800D28C3[0];

    if (n == 0) {
        return 0;
    }
    switch (D_800D28C8[0] & 3) {
    case 0:
        tab = (u8 *)D_800D1374[round == 2 ? 3 : 0];
        o[0x65A] = 100;
        break;
    case 1:
        tab = (u8 *)D_800D1374[round == 2 ? 5 : 2];
        o[0x65A] = 0x37;
        break;
    case 2:
        tab = (u8 *)D_800D1374[round == 2 ? 4 : 1];
        o[0x65A] = 0x50;
        break;
    default:
        return 0;
    }
    if (FLD32(FLD32(D_800D26F8[0], 0x38), 0x58) & 4) {
        o[0x65A] -= 2;
    }
    for (t1 = 0; (u8)t1 < 7; t1++) {
        u32 t2 = (u8)t1 * 3;

        for (a1 = 0; (u8)a1 < 6; a1++) {
            u32 idx = (u8)a1 + t2 * 2;
            u32 v = (u8)a1 + (u8)t1 * 7;
            u32 t0;
            u8 *rec = o + idx * 12;

            if ((u8)a1 < 3) {
                t0 = (u8)a1 + t2;
                FLD16(rec, 0x1F8) = v + 7;
                FLD16(rec, 0x1FA) = v + 8;
                FLD16(rec, 0x1FC) = v + 1;
                FLD16(rec, 0x1FE) = v;
            } else {
                t0 = t2 + 5 - (u8)a1;
                FLD16(rec, 0x1F8) = v + 8;
                FLD16(rec, 0x1FA) = v + 7;
                FLD16(rec, 0x1FC) = v;
                FLD16(rec, 0x1FE) = v + 1;
            }
            rec[0x203] = 4;
            rec[0x202] = 0;
            FLD16(rec, 0x200) = tab[(u16)t0];
        }
    }
    o[0x3EE] |= 0x80;
    for (t1 = 0; (u8)t1 < 8; t1++) {
        for (a1 = 0; (u8)a1 < 7; a1++) {
            int d = 3 - (int)(u8)a1;

            if (d < 0) {
                d = (u8)a1 - 3;
            }
            FLD16(o + (((u8)a1 + (u8)t1 * 7) & 0xFFFF) * 2, 0x498) = 0x4B - (u8)t1 * 3 - d * 4;
        }
    }
    
    return n;
}

// 0x800B4268
/* Copies the placement (position, three angles) from the block at 0x34 of the object into the object. */
void func_800B4268(u8 *o)
{
    u8 *p = (u8 *)FLD32(o, 0x34);

    FLD32(o, 0) = FLD32(p, 0);
    FLD32(o, 4) = FLD32(p, 4);
    FLD32(o, 8) = FLD32(p, 8);
    FLD16(o, 0x10) = FLD16(p, 0x10);
    FLD16(o, 0x12) = FLD16(p, 0x12);
    FLD16(o, 0x14) = FLD16(p, 0x14);
}

// 0x800B42B8
/* Copies the placement from the parent block (func_800B4268) and switches the flag halfword 0x658 on. */
void func_800B42B8(u8 *o)
{
    func_800B4268(o);
    FLD16(o, 0x658) = 1;
}

// 0x800B42E8
/* Switches the flag halfword 0x658 off. */
void func_800B42E8(u8 *o)
{
    FLD16(o, 0x658) = 0;
}

// 0x800B42F0
/* Returns the index (9..55) of the vertex of the object's cache (8 byte records at 0x38) that is closest to the point v
 * (squared distance; later vertices win ties by going downwards). */
u32 func_800B42F0(u8 *o, s16 *v)
{
    u32 best = 0xFFFFFFFF;
    u32 idx = 0x37;
    u32 i = 0x37;
    int x = v[0], y = v[1], z = v[2];

    do {
        u8 *r = o + ((u8)i << 3);
        int dx = (s16)FLD16(r, 0x38) - x;
        int dy = (s16)FLD16(r, 0x3A) - y;
        int dz = (s16)FLD16(r, 0x3C) - z;
        u32 d = dx * dx + dy * dy + dz * dz;

        if (d < best) {
            best = d + 1;
            idx = i;
        }
        i--;
    } while ((u8)i >= 9);
    return (u8)idx;
}

// 0x800B4384
/* Pulls the point dst towards src when it is further away than `dist` (func_8002E420 gives the distance and the difference):
 * moves it along the difference by (distance - dist) / distance. */
void func_800B4384(u16 *dst, s16 *src, u32 dist)
{
    s16 diff[3];
    int r = func_8002E420(src, (s16 *)dst, diff);
    int k;

    if ((int)(dist & 0xFFFF) < r) {
        k = (s16)(r - dist);
        dst[0] += diff[0] * k / r;
        dst[1] += diff[1] * k / r;
        dst[2] += diff[2] * k / r;
    }
}

// 0x800B44EC
/* Rope / chain physics step for one vertex of the object's cache: finds the vertex nearest to v (func_800B42F0), refuses
 * when that vertex lies below v (z) or is in the first 8; drops its z to v.z - 0x1E, moves its x, y, z towards v by at most
 * 5 per axis and then drags its neighbours (previous / next in the row, the one in the previous row) along with
 * func_800B4384. Returns 1 when something was moved, else 0. */
u32 func_800B44EC(u8 *o, s16 *v)
{
    u32 s2 = (u8)func_800B42F0(o, v);
    u32 s4 = s2 << 3;
    s16 *rec = (s16 *)(o + 0x38 + s4);
    u32 col;

    if (rec[2] < v[2]) {
        return 0;
    }
    if (s2 < 8) {
        return 0;
    }
    rec[2] = v[2] - 0x1E;
    if (v[0] + 5 < rec[0]) {
        rec[0] = rec[0] - 5;
    }
    if (rec[0] < v[0] - 5) {
        rec[0] = rec[0] + 5;
    }
    if (v[1] + 5 < rec[1]) {
        rec[1] = rec[1] - 5;
    }
    if (rec[1] < v[1] - 5) {
        rec[1] = rec[1] + 5;
    }
    if (v[2] + 5 < rec[2]) {
        rec[2] = rec[2] - 5;
    }
    if (rec[2] < v[2] - 5) {
        rec[2] = rec[2] + 5;
    }
    col = (u8)(s2 - (s2 / 7) * 7);
    if (col != 0) {
        func_800B4384((u16 *)(o + s4 + 0x30), rec, (s2 >> 3) * 5 + 0x3A);
    }
    if (col != 6) {
        func_800B4384((u16 *)(o + s4 + 0x40), rec, (s2 >> 3) * 5 + 0x3A);
    }
    if (s2 >= 0xF) {
        func_800B4384((u16 *)(o + s4), rec, o[0x65A] + (s2 >> 3) * 5);
    }
    return 1;
}

// 0x800B46F0
/* Drags the rope vertices 12..21 of the object towards the points of the player's body model (entry 6 of the model table):
 * for every index k of the model's index list (word 0x18) the point is x, y = halfwords at p + 0x20 + 4k and z = the
 * halfword at p + 0x5E8 + 2k of the player block p; func_800B44EC moves the nearest vertex of the object there. */
void func_800B46F0(u8 *o, u8 *player)
{
    u8 *p = (u8 *)FLD32(player, 0x68);
    u8 *m = (u8 *)Models_GetEntry(6);
    s16 *idx = (s16 *)FLD32(m, 0x18);
    s16 i;
    s16 v[3];

    for (i = 0xC; i < 0x16; i++) {
        int k = idx[i];

        v[2] = FLD16(p, 0x5E8 + k * 2);
        v[0] = FLD16(p, 0x20 + k * 4);
        v[1] = FLD16(p, 0x20 + (k * 2 + 1) * 2);
        func_800B44EC(o, v);
    }
}

// 0x800B47B4
/* The same for the model entry 0 of the table: x, y from the table at word 0x10 of the entry, z from the table at word
 * 0x14 minus a sixth of the halfword at 0x20 of the entry. */
void func_800B47B4(u8 *o)
{
    u8 *m = (u8 *)Models_GetEntry(0);
    s16 *idx = (s16 *)FLD32(m, 0x18);
    s16 i;
    s16 v[3];

    for (i = 0xC; i < 0x16; i++) {
        int k = idx[i];

        v[2] = FLD16(FLD32(m, 0x14), k * 2) - (s16)FLD16(m, 0x20) / 6;
        v[0] = FLD16(FLD32(m, 0x10), k * 4);
        v[1] = FLD16(FLD32(m, 0x10), (k * 2 + 1) * 2);
        func_800B44EC(o, v);
    }
}

// 0x800B4FD8
/* State function of the cloth helper object slot: in state 3 builds the mesh (func_800B3FA8); when that worked switches to
 * state 0x23 and sets the flag halfword 0x658, else clears it. Always returns 0. */
int func_800B4FD8(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    u16 st = FLD16(s, 0x32);

    if (st == 0x23 || st >= 0x24) {
        return 0;
    }
    if (st != 3) {
        return 0;
    }
    if ((u16)func_800B3FA8(o) != 0) {
        FLD16(s, 0x32) = 0x23;
        FLD16(o, 0x658) = 1;
    } else {
        FLD16(o, 0x658) = 0;
    }
    return 0;
}

// 0x800B5054
/* Map trigger test between two records: looks up the trigger entries (6 bytes in the table at piece + 0x254, index in
 * byte 7 of a3 and a4; the default D_800D1390) and, for the entry whose flags match the mask (bits & 0x2AA for the first,
 * & 0x555 for the second; the 0x7000 group must agree) and whose level byte passes, counts its repeat byte down and starts
 * the script of the entry (func_800A1F50). Returns 1 when any entry fired, else 0. */
u32 func_800B5054(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *a4, u8 *piece)
{
    u8 *s0;
    u8 *t0;
    u32 i3, i4;
    u16 s1 = 0;
    u16 s2 = 0;
    u32 grp;

    if (piece == NULL) {
        return 0;
    }
    if (a4 == NULL) {
        a4 = D_800D1390;
    }
    if (a3 == NULL) {
        a3 = D_800D1390;
    }
    i3 = a3[7];
    s0 = (u8 *)FLD32(piece, 0x254) + i3 * 6;
    if ((mask & 0x800) && !(FLD16(s0, 0) & 0x800)) {
        i3 = 0;
    }
    i4 = a4[7];
    t0 = (u8 *)FLD32(piece, 0x254) + i4 * 6;
    if ((mask & 0x800) && !(FLD16(t0, 0) & 0x800)) {
        i4 = 0;
    }
    if (i4 == i3) {
        return 0;
    }
    grp = mask & 0x7000;
    if (i3 != 0 && s0[4] != 0) {
        u32 fl = FLD16(s0, 0);
        u32 a0 = (fl & mask) & 0x2AA;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            a0 = 0;
        }
        if (a0 != 0) {
            if (!(a0 & 0x80)) {
                s2 = 1;
            } else if ((u8)lvl < s0[3]) {
                s2 = 1;
            }
        }
    }
    if (i4 != 0 && t0[4] != 0) {
        u32 fl = FLD16(t0, 0);
        u32 a0 = (fl & mask) & 0x555;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            a0 = 0;
        }
        if (a0 != 0) {
            if (!(a0 & 0x40)) {
                s1 = 1;
            } else if (t0[3] < (u8)lvl) {
                s1 = 1;
            }
        }
    }
    if (s1 != 0) {
        if (t0[4] != 0xFF) {
            t0[4]--;
        }
        func_800A1F50(piece, D_800D2AA0, t0[2], 0, 0);
    }
    if (s2 != 0) {
        if (s0[4] != 0xFF) {
            s0[4]--;
        }
        func_800A1F50(piece, D_800D2AA0, s0[2], 0, 0);
    }
    return s1 != 0 || s2 != 0;
}

// 0x800B52C0
/* Single record version of func_800B5054: tests the trigger entry of a3 (index in byte 7, entry byte 5 must be non-zero)
 * against the mask (bits 0x40 etc., the 0x7000 group must agree), counts the repeat byte down and starts the entry's script
 * (byte 5). Returns 1 when it fired. */
u32 func_800B52C0(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *piece)
{
    u8 *ent;
    u16 s0 = 0;
    u32 grp;

    if (piece == NULL || a3 == NULL) {
        return 0;
    }
    grp = mask & 0x7000;
    if (a3[7] == 0) {
        return 0;
    }
    ent = (u8 *)FLD32(piece, 0x254) + a3[7] * 6;
    if (ent[5] == 0) {
        return 0;
    }
    if (ent[4] != 0) {
        u32 fl = FLD16(ent, 0);
        u32 v1 = fl & mask;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            v1 = 0;
        }
        if (v1 != 0) {
            if (!(v1 & 0x40)) {
                s0 = 1;
            } else if (ent[3] < (u8)lvl) {
                s0 = 1;
            }
        }
    }
    if (s0 != 0) {
        if (ent[4] != 0xFF) {
            ent[4]--;
        }
        func_800A1F50(piece, D_800D2AA0, ent[5], 0, 0);
    }
    return s0;
}

// 0x800B53CC
/* Script command: sets the repeat counter (byte 4) of the trigger entry command[1] of the map piece of the slot's object to
 * command[2]; returns 3. */
int func_800B53CC(const u8 *cmd, Fsm *f)
{
    u8 *p = (u8 *)FLD32(FLD32(f, 0x38), 0x10);

    if (p != NULL) {
        *((u8 *)FLD32(p, 0x254) + cmd[1] * 6 + 4) = cmd[2];
    }
    return 3;
}

// 0x800B540C
/* Map light colour animation, switching on: for the light record idx of the map piece (20 byte records at piece + 0x664;
 * colours A at +0 and B at +4, mode in byte 0x10 & 0x7F, state byte 0x11) runs the mode's transition when a change is pending
 * (state non-zero), then copies the colour that belongs to the state (A when it is 1, else B) to the piece's light colour
 * table at piece + 0xC + idx * 4. */
void func_800B540C(u32 idx, u8 *piece)
{
    u8 *rec = (u8 *)FLD32(piece, 0x664) + (u16)idx * 20;
    u8 *dst;

    if (rec[0x11] == 0) {
        return;
    }
    switch (rec[0x10] & 0x7F) {
    case 0:
        if ((s16)FLD16(rec, 8) == 0) {
            rec[0x11] = 0;
            FLD16(rec, 0xC) = 0;
        } else {
            FLD16(rec, 0xC) = 1;
            FLD16(rec, 0xE) = 0;
            rec[0x11] = 1;
        }
        break;
    case 1:
        FLD16(rec, 0xA) = 1;
        rec[0x11] = 0;
        FLD16(rec, 8) = FLD16(rec, 0xE);
        break;
    case 2:
    case 5:
        rec[0x11] = 0;
        FLD16(rec, 8) = D_800D28A0[0];
        break;
    case 3:
        rec[0x11] = 0;
        FLD16(rec, 0xC) = FLD16(rec, 0xA);
        break;
    case 6:
        FLD16(rec, 0xA) = 0;
        rec[0x11] = 1;
        break;
    case 7:
        FLD16(rec, 0xA) = 0;
        if ((s16)FLD16(rec, 0xC) == 0) {
            rec[0x11] = 0;
        } else {
            rec[0x11] = 1;
        }
        break;
    default:
        break;
    }
    if (rec[0x11] != 1) {
        rec += 4;
    }
    dst = piece + 0xC + (u16)idx * 4;
    dst[0] = rec[0];
    dst[1] = rec[1];
    dst[2] = rec[2];
}

// 0x800B5540
/* Map light colour animation, switching off: for a record whose state is not 1 mode 0 either sets state 1 (halfword 0xA
 * zero) or starts the fade (0xC = -1, saves 0xA in 0xE), the modes 1..7 set state 1; then copies the colour of the state to
 * the piece's colour table like func_800B540C. */
void func_800B5540(u32 idx, u8 *piece)
{
    u8 *rec = (u8 *)FLD32(piece, 0x664) + (u16)idx * 20;
    u8 *dst;
    u32 mode;

    if (rec[0x11] == 1) {
        return;
    }
    mode = rec[0x10] & 0x7F;
    if (mode == 0) {
        if ((s16)FLD16(rec, 0xA) == 0) {
            rec[0x11] = 1;
            FLD16(rec, 0xC) = 0;
        } else {
            u16 v = FLD16(rec, 0xA);

            FLD16(rec, 0xC) = (u16)-1;
            rec[0x11] = 0;
            FLD16(rec, 0xE) = v;
        }
    } else if (mode < 8) {
        rec[0x11] = 1;
    }
    if (rec[0x11] != 1) {
        rec += 4;
    }
    dst = piece + 0xC + (u16)idx * 4;
    dst[0] = rec[0];
    dst[1] = rec[1];
    dst[2] = rec[2];
}

// 0x800B560C
/* Per frame update of the map piece's light records: fades the colours of the records with the state bits 0x80 (colour B)
 * and 0x40 (colour A) towards the piece's ambient colour (word 0x20C, halfway), advances the record's power
 * (func_800A1994) and applies the switch on / off transition for power >= 0x80 or below. */
void func_800B560C(u8 *piece)
{
    u8 *rec = (u8 *)FLD32(piece, 0x664);
    int i;

    for (i = 0; i < (int)FLD16(piece, 0x224); i++, rec += 0x14) {
        if (rec[0x11] & 0x80) {
            LoadAverageCol(rec + 4, (u8 *)FLD32(piece, 0x20C), 0x800, 0x800, rec + 4);
        }
        if (rec[0x11] & 0x40) {
            LoadAverageCol(rec, (u8 *)FLD32(piece, 0x20C), 0x800, 0x800, rec);
        }
        FLD16(rec, 0x12) = func_800A1994(FLD16(rec, 0x12));
        if (FLD16(rec, 0x12) >= 0x80) {
            func_800B540C((u16)i, piece);
        } else {
            func_800B5540((u16)i, piece);
        }
    }
}

// 0x800B56FC
/* Script command: adds command[2] to the power of light record command[1] of the map piece; when it crosses 0x80 upwards
 * the switch on transition runs (func_800B540C). Returns 3. */
int func_800B56FC(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = old + cmd[2];
    if (FLD16(rec, 0x12) >= 0x80 && old < 0x80) {
        func_800B540C(cmd[1], piece);
    }
    return 3;
}

// 0x800B5774
/* Script command: subtracts command[2] from the power of light record command[1]; when it falls below 0x80 the switch off
 * transition runs (func_800B5540). Returns 3. */
int func_800B5774(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = old - cmd[2];
    if (FLD16(rec, 0x12) < 0x80 && old >= 0x80) {
        func_800B5540(cmd[1], piece);
    }
    return 3;
}

// 0x800B57EC
/* Script command: sets the power of light record command[1] to func_800A1994(command[2]) and runs the switch on / off
 * transition when it crosses 0x80. Returns 3. */
int func_800B57EC(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = func_800A1994(cmd[2]);
    if (FLD16(rec, 0x12) >= 0x80) {
        if (old < 0x80) {
            func_800B540C(cmd[1], piece);
        }
    } else if (old >= 0x80) {
        func_800B5540(cmd[1], piece);
    }
    return 3;
}

// 0x800B58A0
/* Steps n light colour records (20 bytes each: colours A at +0 and B at +4, halfwords 8, 0xA, 0xC, 0xE as timers, mode in
 * byte 0x10, state in byte 0x11, power in halfword 0x12) by one frame and writes the current colour of each into the output
 * table out (4 bytes per record). A record runs when its power is at least 0x80 (mode 0: when halfword 0xC is non-zero).
 * Modes: 0 = fade between the colours by the timer 0xE, 1 = blink a counted number of times, 2 / 5 = alternate with random
 * periods, 3 = alternate with the periods 8 / 0xA, 4 = static, 6 = blend while the timer 0xA is inside the window,
 * 7 = on inside a window of the timer. */
void func_800B58A0(u8 *rec, u8 *out, int n)
{
    int i;

    for (i = 0; i < n; i++, rec += 0x14, out += 4) {
        u8 *s1 = NULL;
        u8 *colA = rec;
        u8 *colB = rec + 4;
        u8 mode = rec[0x10] & 0x7F;
        u32 active;

        if (mode == 0) {
            active = (s16)FLD16(rec, 0xC) != 0;
        } else {
            active = !(FLD16(rec, 0x12) < 0x80);
        }
        if (active == 0) {
            goto store;
        }
        switch (mode) {
        case 1:
            if ((s16)FLD16(rec, 8) <= 0) {
                break;
            }
            FLD16(rec, 0xA) = FLD16(rec, 0xA) - 1;
            if (rec[0x11] == 1) {
                if ((s16)FLD16(rec, 0xA) >= 0) {
                    break;
                }
                FLD16(rec, 8) = FLD16(rec, 8) - 1;
                s1 = colB;
                rec[0x11] = 0;
            } else {
                if ((s16)FLD16(rec, 0xA) >= 0) {
                    break;
                }
                s1 = colA;
                rec[0x11] = 1;
            }
            FLD16(rec, 0xA) = D_800D28A0[0] + 1;
            break;
        case 2:
            FLD16(rec, 8) = FLD16(rec, 8) - 1;
            if ((s16)FLD16(rec, 8) > 0) {
                break;
            }
            if (rec[0x11] == 0) {
                s1 = colA;
                rec[0x11] = 1;
                FLD16(rec, 8) = D_800D28A1[0];
            } else {
                rec[0x11] = 0;
                s1 = colB;
                FLD16(rec, 8) = D_800D28A0[0];
            }
            break;
        case 3:
            FLD16(rec, 0xC) = FLD16(rec, 0xC) - 1;
            if ((s16)FLD16(rec, 0xC) >= 0) {
                break;
            }
            if (rec[0x11] == 0) {
                s1 = colA;
                rec[0x11] = 1;
                FLD16(rec, 0xC) = FLD16(rec, 8);
            } else {
                s1 = colB;
                rec[0x11] = 0;
                FLD16(rec, 0xC) = FLD16(rec, 0xA);
            }
            break;
        case 5: {
            u32 v;

            FLD16(rec, 8) = FLD16(rec, 8) - 1;
            if ((s16)FLD16(rec, 8) > 0) {
                break;
            }
            if (rec[0x11] == 0) {
                s1 = colA;
                v = D_800D28A1[0];
                rec[0x11] = 1;
            } else {
                s1 = colB;
                v = D_800D28A0[0];
                rec[0x11] = 0;
            }
            FLD16(rec, 8) = (s16)(v - 1) >> 1;
            break;
        }
        case 6: {
            int b, c = (s16)FLD16(rec, 0xC);

            FLD16(rec, 0xA) = FLD16(rec, 0xA) + 1;
            b = (s16)FLD16(rec, 0xA);
            if (!(b < c) && b < c + (s16)FLD16(rec, 0xE)) {
                int d = (s16)FLD16(rec, 0xE);
                int a3 = d / 2;
                int v1, num;

                rec[0x11] = 0;
                if (a3 <= 0) {
                    a3 = 2;
                }
                v1 = (s16)FLD16(rec, 0xA) - (s16)FLD16(rec, 0xC);
                if (v1 <= a3) {
                    num = v1 << 12;
                } else {
                    num = (d - v1) << 12;
                }
                a3 = num / a3;
                LoadAverageCol(colA, colB, ONE - a3, a3, out);
                goto store;
            } else {
                int a1 = (s16)FLD16(rec, 0xA);
                int v1 = (s16)FLD16(rec, 8);

                if (!(a1 < v1)) {
                    FLD16(rec, 0xA) = a1 - v1;
                }
                if (rec[0x11] != 1) {
                    s1 = colA;
                    rec[0x11] = 1;
                }
            }
            break;
        }
        case 7: {
            int a2 = 1;
            u32 a1 = (u16)(FLD16(rec, 0xA) + 1);
            int a0 = (s16)a1;
            int v1 = (s16)FLD16(rec, 0xC);
            u32 s0;

            FLD16(rec, 0xA) = a1;
            if (!(a0 < v1)) {
                a2 = !(a0 < v1 + (s16)FLD16(rec, 0xE));
            }
            s0 = rec[0x11];
            if (s0 != (u32)a2 || s0 == 1) {
                int av = (s16)FLD16(rec, 8);

                if (!(a0 < av)) {
                    FLD16(rec, 0xA) = a1 - av;
                }
            }
            if (s0 != (u32)a2) {
                if (s0 != 0) {
                    rec[0x11] = 0;
                    s1 = colB;
                } else {
                    s1 = colA;
                    rec[0x11] = 1;
                }
            }
            break;
        }
        case 0: {
            int c = (s16)FLD16(rec, 0xC);
            int num, den;

            if (c == 0) {
                break;
            }
            FLD16(rec, 0xE) = FLD16(rec, 0xE) + c;
            if ((s16)FLD16(rec, 0xC) > 0) {
                if (!((s16)FLD16(rec, 0xE) < (s16)FLD16(rec, 8))) {
                    s1 = colB;
                    rec[0x11] = 0;
                    FLD16(rec, 0xC) = 0;
                    FLD16(rec, 0xE) = FLD16(rec, 8);
                }
                num = (s16)FLD16(rec, 0xE) << 12;
                den = (s16)FLD16(rec, 8);
            } else {
                if ((s16)FLD16(rec, 0xE) < 0) {
                    s1 = colA;
                    rec[0x11] = 1;
                    FLD16(rec, 0xC) = 0;
                    FLD16(rec, 0xE) = 0;
                }
                num = (s16)FLD16(rec, 0xE) << 12;
                den = (s16)FLD16(rec, 0xA);
            }
            {
                int a3 = num / den;

                LoadAverageCol(colA, colB, ONE - a3, a3, out);
            }
            goto store;
        }
        default:
            break;
        }
    store:
        if (s1 != NULL) {
            out[0] = s1[0];
            out[1] = s1[1];
            out[2] = s1[2];
        }
    }
}

// 0x800B5DAC
/* Per frame light update of the whole map: steps the light colour records of every loaded map piece (0x6A8 bytes each, table
 * D_800791D8) that is not hidden (halfwords 4 and 6 zero) with func_800B58A0, writing the colours to the piece's colour table at
 * +0xC, then updates the global lights (func_800B62D0). */
void func_800B5DAC(void)
{
    int i;
    u8 *piece = (u8 *)D_800791D8;
    u8 *out = piece + 0xC;

    for (i = 0; i < (int)D_8007C75C; i++, piece += 0x6A8, out += 0x6A8) {
        if (FLD16(piece, 4) == 0 && FLD16(piece, 6) == 0) {
            func_800B58A0((u8 *)FLD32(piece, 0x664), out, FLD16(piece, 0x224));
        }
    }
    func_800B62D0();
}

// 0x800B5E50
/* Steps the 24 global light records D_800D139C into the colour table D_800D2E38, sets D_800D1580 to 0x4000 and derives the
 * two light state bytes D_800D28FB / D_800D28FA (0 = off, 1, 2) from the record flags D_800D1489 / D_800D14D9 and
 * D_800D149D / D_800D14ED. */
void func_800B5E50(void)
{
    func_800B58A0(D_800D139C, D_800D2E38, 0x18);
    D_800D1580 = 0x4000;
    D_800D28FB = D_800D1489 ? (D_800D14D9 ? 1 : 2) : 0;
    D_800D28FA = D_800D149D ? (D_800D14ED ? 1 : 2) : 0;
}

// 0x800B5EFC
/* Resets the 24 global light records: copies colour A of each into the colour table D_800D2E38, sets the state byte to 1 and
 * clears the timer that the mode starts from (0xE for mode 0, 0xA for modes 1, 6, 7, 8 for modes 2, 5, 0xC for mode 3); then
 * runs func_800B637C. */
void func_800B5EFC(void)
{
    s16 i;

    for (i = 0; i < 0x18; i++) {
        u8 *rec = D_800D139C + i * 20;
        u8 *out = D_800D2E38 + i * 4;

        out[0] = rec[0];
        out[1] = rec[1];
        out[2] = rec[2];
        rec[0x11] = 1;
        switch (rec[0x10] & 0x7F) {
        case 0:
            FLD16(rec, 0xE) = 0;
            break;
        case 1:
        case 6:
        case 7:
            FLD16(rec, 0xA) = 0;
            break;
        case 2:
        case 5:
            FLD16(rec, 8) = 0;
            break;
        case 3:
            FLD16(rec, 0xC) = 0;
            break;
        default:
            break;
        }
    }
    func_800B637C();
}

// 0x800B6040
/* Blends the 24 global light colours towards the colour col by t / 0x1000 into the table D_800D2DD8 (records with bit 0x80
 * of the mode byte are copied unchanged); remembers col and t in D_800D157C / D_800D1580 and skips the work when they are the
 * same as last time. Returns the table D_800D2DD8. */
u8 *func_800B6040(u8 *col, u32 t)
{
    u32 same = 0;
    s16 i;

    if (col[0] == D_800D157C[0] && col[1] == D_800D157C[1]) {
        same = col[2] == D_800D157C[2];
    }
    if (same) {
        same = D_800D1580 == (u16)t;
    }
    if (!same) {
        u32 s2 = (u16)t;

        D_800D157C[0] = col[0];
        D_800D157C[1] = col[1];
        D_800D1580 = t;
        D_800D157C[2] = col[2];
        for (i = 0; i < 0x18; i++) {
            u8 *rec = D_800D139C + i * 20;
            u8 *a = D_800D2E38 + i * 4;
            u8 *o = D_800D2DD8 + i * 4;

            if (!(rec[0x10] & 0x80)) {
                LoadAverageCol(a, col, ONE - s2, s2, o);
            } else {
                o[0] = a[0];
                o[1] = a[1];
                o[2] = a[2];
            }
        }
    }
    return D_800D2DD8;
}

// 0x800B61EC
/* Finds a free entry (timer byte 3 zero) in the 64 entry light table D_800D2ED8, searching on from the last used index
 * D_800D1398, and initialises it (colour 0xFF, 0x7F, 0x7F, timer 0x7F); returns its index or -1 when all are busy. */
int func_800B61EC(void)
{
    u32 start = D_800D1398;

    for (;;) {
        D_800D1398 = D_800D1398 + 1;
        if (!(D_800D1398 < 0x41)) {
            D_800D1398 = 0;
        }
        if (D_800D2ED8[D_800D1398 * 4 + 3] == 0) {
            break;
        }
        if (start == D_800D1398) {
            return -1;
        }
    }
    D_800D2ED8[D_800D1398 * 4 + 3] = 0x7F;
    D_800D2ED8[D_800D1398 * 4] = 0xFF;
    D_800D2ED8[D_800D1398 * 4 + 1] = 0x7F;
    D_800D2ED8[D_800D1398 * 4 + 2] = 0x7F;
    return (s16)D_800D1398;
}

// 0x800B62D0
/* Per frame update of the 64 light flash entries D_800D2ED8: an entry with a timer (byte 3) of 3..0x7F counts it down and
 * fades its colour by one per frame; when the timer reaches 1 it is replaced by the saved value of D_800D2E98 with bit 0x80. */
void func_800B62D0(void)
{
    int i;
    u8 *e = D_800D2ED8;

    for (i = 0; i < 0x40; i++, e += 4) {
        u8 t = e[3];

        if ((u32)(t - 3) < 0x7D) {
            e[3] = t - 1;
            if ((u8)(t - 1) == 1) {
                e[3] = D_800D2E98[i] | 0x80;
            } else {
                if (e[0] != 0) {
                    e[0]--;
                }
                if (e[1] != 0) {
                    e[1]--;
                }
                if (e[2] != 0) {
                    e[2]--;
                }
            }
        }
    }
}

// 0x800B637C
/* Clears the 64 light flash entries: colour 0x80, 0x80, 0x80 and timer 0. */
void func_800B637C(void)
{
    int i;
    u8 *e = D_800D2ED8;

    for (i = 0; i < 0x40; i++, e += 4) {
        e[0] = 0x80;
        e[1] = 0x80;
        e[2] = 0x80;
        e[3] = 0;
    }
}

// 0x800B63B4
/* Starts light flashes on the map cell around the position: looks up the cell's piece (func_80033758), walks the list of
 * light spots of the cell block and for every spot (not yet started: bit 0x8000 of its halfword) whose midpoint is closer than
 * the limit starts a flash entry (func_800B61EC); the entry number goes into the spot's byte (with bit 0x80 kept) and the
 * spot is marked started, the previous byte is saved in D_800D2E98. Stops when no entry is free. */
void func_800B63B4(s32 *pos, u32 limit)
{
    u8 *c = (u8 *)func_80033758(pos[0], pos[2]);
    int lim = (s16)limit;
    int bx, bz;
    u8 *s1, *s0;
    s32 p[3];
    u32 term;

    if (c == NULL) {
        return;
    }
    bx = ((pos[0] >> 15) << 15) + 0x4000;
    bz = ((pos[2] >> 15) << 15) + 0x4000;
    s1 = (u8 *)FLD32(c, 0x234) +
         ((FLD32(FLD32(c, 0x230) + ((pos[2] >> 3) & 0xF80), (pos[0] >> 8) & 0x7C) >> 4) & 0x1FFF) * 12;
    s0 = s1 + 0xA;
    do {
        if (!(FLD16(s0, -4) & 0x8000)) {
            u8 *vt = (u8 *)FLD32(c, 0x23C);
            u32 a = FLD16(s1, 0);
            u32 b = FLD16(s0, -6);
            int d, slot;

            p[0] = (((s16)FLD16(vt + a * 4, 0) + (s16)FLD16(vt + b * 4, 0)) >> 1) + bx;
            p[1] = ((s16)FLD16(vt + a * 4, 2) + (s16)FLD16(vt + b * 4, 2)) >> 1;
            p[2] = (s16)FLD16(FLD32(c, 0x240), a * 2) + bz;
            d = func_8002DE88(pos, p);
            if (d < lim) {
                slot = func_800B61EC();
                if ((s16)slot == -1) {
                    return;
                }
                D_800D2E98[(s16)slot] = s0[0];
                s0[0] = slot | (s0[0] & 0x80);
                FLD16(s0, -4) = FLD16(s0, -4) | 0x8000;
            }
        }
        term = s0[0xC];
        s0 += 0x18;
        s1 += 0x18;
    } while (!(term & 0x80));
}

// 0x800B65A0
/* Box test: returns 1 when the position a is inside the box (half sizes box[0] in x, box[2] in z, box[1] in y) around b,
 * with a raised by 0x200 in y. */
u32 func_800B65A0(s32 *a, s32 *b, s16 *box)
{
    int dx = a[0] - b[0];
    int dz, dy;

    if (dx < 0) {
        dx = b[0] - a[0];
    }
    if (box[0] < dx) {
        return 0;
    }
    dz = a[2] - b[2];
    if (dz < 0) {
        dz = b[2] - a[2];
    }
    if (box[2] < dz) {
        return 0;
    }
    dy = (a[1] - 0x200) - b[1];
    if (dy < 0) {
        dy = b[1] - (a[1] - 0x200);
    }
    return !(box[1] < dy);
}

// 0x800B6634
/* Returns the player's scene object when the position is inside the player's hit box (0x200 or 0x400 half size by the
 * player flag word 0x4C, 0x300 in y), else NULL. */
void *func_800B6634(s32 *pos)
{
    s16 box[3];
    u8 *p;
    int v1;

    if (D_800D26F8[0] == NULL) {
        return NULL;
    }
    p = (u8 *)FLD32(D_800D26F8[0], 0x38);
    v1 = FLD32(p, 0x4C) != 0 ? 0x400 : 0x200;
    box[0] = v1;
    box[1] = 0x300;
    box[2] = v1;
    if ((u16)func_800B65A0(pos, (s32 *)p, box) != 0) {
        return D_800D26F8[0];
    }
    return NULL;
}

// 0x800B66AC
/* Adds `step` to the counter cnt[id] of a status effect (ids below 0x20; 0x15 only when the difficulty D_800D28C8 & 3 is
 * non-zero, 0x14 only when it is 1) and sets the bit in the flag word *flags. The cap is 1 for the ids 0xF and 0x12, else
 * 10. Returns 1 when the counter was raised, else 0 (it is clamped to the cap when it overflows it). */
u32 func_800B66AC(s32 step, u32 id, u32 *flags, u8 *cnt)
{
    u32 cap;
    int bit;

    if ((u16)id >= 0x20) {
        return 0;
    }
    if ((s16)id == 0x15 && (D_800D28C8[0] & 3) == 0) {
        return 0;
    }
    if ((s16)id == 0x14 && (D_800D28C8[0] & 3) != 1) {
        return 0;
    }
    cap = ((s16)id == 0xF || (s16)id == 0x12) ? 1 : 0xA;
    bit = (s16)id;
    *flags |= 1 << bit;
    if ((int)(u16)cap < (s16)step) {
        cnt[bit] = cap;
        return 0;
    }
    if (cnt[bit] < (u16)cap) {
        u8 n = step + cnt[bit];

        cnt[bit] = n;
        if ((int)(u16)cap < n) {
            cnt[bit] = cap;
        }
        return 1;
    }
    return 0;
}

// 0x800B7448
/* Remaps a pickup id by the round: ids 16 and 19 become 0x20 (when the round is 0 only while D_800D290E < 5), 21, 34, 53..55, 57
 * become 0x20 in rounds 0 and up, 20, 22, 23, 25, 27, 29, 33 become 0x20 from round 1, 9 becomes 7 (round 0 up) and 10 becomes 7
 * (from round 1); when the id was remapped and a slot p is given, ids 7 and 0x20 are stored there (halfword 0x12 = 1, byte 0xF =
 * the id). Returns the (possibly new) id. */
u32 func_800B7448(u8 *p, u32 id)
{
    int a2 = -1;
    int v1 = -1;
    u16 changed = 0;
    u32 a1 = id;

    switch ((u16)id < 0x5A ? (u16)id : -1) {
    case 16:
    case 19:
        if (D_800D28C3[0] == 0) {
            a2 = D_800D290E < 5;
        } else {
            a2 = 1;
        }
        v1 = 0x20;
        break;
    case 21:
    case 34:
    case 53:
    case 54:
    case 55:
    case 57:
        a2 = 1;
        v1 = 0x20;
        break;
    case 9:
        a2 = 1;
        v1 = 7;
        break;
    case 20:
    case 22:
    case 23:
    case 25:
    case 27:
    case 29:
    case 33:
        a2 = 2;
        v1 = 0x20;
        break;
    case 10:
        a2 = 2;
        v1 = 7;
        break;
    default:
        break;
    }
    if ((s16)v1 != -1) {
        a2 = (s16)a2;
        if (a2 != -1 && D_800D28C3[0] < a2) {
            a1 = v1;
            changed = 1;
        }
    }
    if (changed && p != NULL) {
        if ((u16)a1 == 7 || (u16)a1 == 0x20) {
            FLD16(p, 0x12) = 1;
            p[0xF] = a1;
        }
    }
    return (u16)a1;
}

// 0x800B754C
/* Applies the pickup record rec (id in byte 0xF, amount in halfword 0x12) to the player slot with func_800B67AC; when it takes
 * effect stores the two result halfwords (message sprite and sound) in the object block o at 0x40 and 0x3C. Returns the result. */
u32 func_800B754C(FileSlot *player, u8 *unused, u8 *o, u8 *rec)
{
    s16 sound[2];
    u32 r = (u16)func_800B67AC(player, rec[0xF], FLD16(rec, 0x12), &sound[0], &sound[1]);

    if (r != 0) {
        FLD16(o, 0x40) = sound[0];
        FLD16(o, 0x3C) = sound[1];
    }
    return r;
}

// 0x800B75A8
/* Keeps the object's height (word 4) at or below the ground: raises it to func_800338DC's floor when it is under it, else
 * lowers it to the ceiling func_80033B94 - 0x200 when it is above that. */
void func_800B75A8(u8 *o)
{
    int h = func_800338DC((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
    int c;

    if ((s32)FLD32(o, 4) < h) {
        FLD32(o, 4) = h;
        return;
    }
    c = MsgOffset3((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8)) - 0x200;
    if (c < (s32)FLD32(o, 4)) {
        FLD32(o, 4) = c;
    }
}

// 0x800B7620
/* State function of a pickup item on the map (slot s). Ends (returns 2) when the item's map cell is marked 0xF. States: 0x19
 * waits for the pickup flag (byte 0xA of the record at 0x34 >= 0x80), 3 / 0x1A / 0x1B lets the player pick it up (when
 * func_800B6634 finds the player inside and func_800B754C applies it the script of the record runs and the item turns into
 * state 0x1C), and 0x1C plays the spin-away animation for 21 frames (rises, rotates), then plays the sound, starts the sprite
 * message and finishes. While in a pick-up state the item is drawn (func_8003B598). */
int func_800B7620(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    u8 *rec = (u8 *)FLD32(o, 0x34);
    u16 drawn = 0;
    u16 st;
    FileSlot *player;

    if ((FLD32(D_80010000, (s16)FLD16(o, 0x2A) * 4) & 0xF) == 0xF) {
        return 2;
    }
    st = FLD16(s, 0x32);
    switch (st) {
    case 0x19:
        if (rec[0xA] >= 0x80) {
            FLD16(s, 0x32) = 0x1B;
        }
        break;
    case 3:
    case 0x1A:
        FLD16(s, 0x32) = 0x1B;
        /* fall through */
    case 0x1B:
        drawn = 1;
        player = (FileSlot *)func_800B6634((s32 *)o);
        if (player != NULL) {
            if ((u16)func_800B754C(player, o, o, rec) != 0) {
                func_800A2130(o, D_800D2AA0, rec[0xC]);
                FLD16(o, 0x3E) = 0;
                FLD16(s, 0x32) = 0x1C;
            }
        }
        func_800B75A8(o);
        break;
    case 0x1C: {
        s16 v;

        FLD16(o, 0x3E) = FLD16(o, 0x3E) + 1;
        drawn = 1;
        if ((s16)FLD16(o, 0x3E) < 0xC) {
            FLD32(o, 4) = FLD32(o, 4) + 0x40;
        }
        FLD16(o, 0x10) = (FLD16(o, 0x10) + 0x18) & 0xFFF;
        FLD16(o, 0x12) = (FLD16(o, 0x12) + 0x1C) & 0xFFF;
        FLD16(o, 0x14) = (FLD16(o, 0x14) + 0x12) & 0xFFF;
        if ((s16)FLD16(o, 0x3E) >= 0x15) {
            if (FLD16(o, 0x3C) != 0) {
                func_8004209C(FLD16(o, 0x3C));
            }
            v = FLD16(o, 0x40);
            if (v == -2) {
                func_800CD2A8(o, FLD32(o, 0x38));
                FLD32(rec, 0) = 0;
            } else {
                if (v != -1) {
                    func_800CC980(o, (u16)v);
                }
                FLD32(rec, 0) = 0;
            }
            return 2;
        }
        break;
    }
    default:
        break;
    }
    if (drawn != 0) {
        func_8003B598((u32)o, o, FLD16(rec, 0x10), 0);
    }
    return 0;
}

// 0x800B784C
/* State function of a hovering pickup: in state 3 remembers the height (halfword 0x40) and resets the phase (0x3E); runs the
 * pickup logic func_800B7620; while idle spins the item (angles +0xC, +0x18, +0x10) and bobs it on a sine of the phase
 * (sine / 24 around the remembered height + 0x255). Returns the result of func_800B7620 (non-zero ends the item). */
int func_800B784C(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    int r;
    int a2;
    int sinv, t;

    if (FLD16(s, 0x32) == 3) {
        u32 y = FLD32(o, 4);

        FLD16(o, 0x3E) = 0;
        FLD16(o, 0x40) = y;
    }
    r = func_800B7620(s);
    if (FLD16(s, 0x32) == 0x1C) {
        return (s16)r;
    }
    a2 = (s16)r;
    if (a2 != 0) {
        return a2;
    }
    FLD16(o, 0x12) = (FLD16(o, 0x12) + 0x18) & 0xFFF;
    FLD16(o, 0x14) = (FLD16(o, 0x14) + 0x10) & 0xFFF;
    FLD16(o, 0x10) = (FLD16(o, 0x10) + 0xC) & 0xFFF;
    sinv = (s16)D_80062C50[FLD16(o, 0x3E) & 0xFFF];
    FLD16(o, 0x3E) = (FLD16(o, 0x3E) + 0x1E) & 0xFFF;
    t = (s16)(sinv / 24);
    FLD32(o, 4) = (s16)FLD16(o, 0x40) + t + 0x255;
    return a2;
}

// 0x800B7960
/* State function of a falling pickup: lowers the item by a speed that depends on its height above the floor (func_800338DC:
 * 0x4C, 0x80, 0x99 or 0xCC per frame), runs the pickup logic, and when the item stopped (height unchanged) switches to the
 * hovering state function func_800B784C (state 3). Returns the result of func_800B7620. */
int func_800B7960(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    s32 y0 = FLD32(o, 4);
    int h = func_800338DC((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
    int d = FLD32(o, 4) - h;
    int a1;
    int r;

    if (d >= 0x1801) {
        a1 = 0xCC;
    } else if (d >= 0x1401) {
        a1 = 0x99;
    } else if (d >= 0x1001) {
        a1 = 0x80;
    } else {
        a1 = 0x4C;
    }
    FLD32(o, 4) = FLD32(o, 4) - a1;
    r = func_800B7620(s);
    if ((s16)r != 0) {
        return (s16)r;
    }
    if (y0 == (s32)FLD32(o, 4)) {
        FLD16(s, 0x32) = 3;
        FLD32(s, 8) = (u32)func_800B784C;
    }
    return (s16)r;
}

// 0x800B7A40
/* Creates the pickup object for entry `idx` of the pickup table of a map piece (20 bytes per entry at piece + 0x248; the
 * entry must be active (byte 0xA >= 0x80) and pass func_800A31C0 on bytes 0xD / 0xE): allocates a slot with the state function
 * D_8008EE78[entry byte 9], links entry and slot, places the object in the map cell from the entry's offsets (halfwords 4 and
 * 6), puts it on the floor (or 0x500 below the ceiling when byte 0xB has bit 0x40), loads the model (halfword 0x10) and
 * puts the slot into the list. Returns the slot or NULL. */
FileSlot *func_800B7A40(void *list, u8 *piece, u32 idx)
{
    u8 *e;
    FileSlot *slot;
    u8 *o;
    u8 *cell;
    int v1, y;

    if (!((u16)idx < FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A))) {
        return NULL;
    }
    e = (u8 *)FLD32(piece, 0x248) + (u16)idx * 20;
    if (e[0xA] < 0x80) {
        return NULL;
    }
    if ((u16)func_800A31C0(e[0xD], e[0xE]) == 0) {
        return NULL;
    }
    func_800B7448(e, e[0xF]);
    slot = func_80050364((FileCb)D_8008EE78[e[9]], -1);
    if (slot == NULL) {
        return NULL;
    }
    o = (u8 *)FLD32(slot, 0x38);
    FLD32(o, 0x34) = (u32)e;
    FLD32(e, 0) = (u32)slot;
    FLD16(slot, 0x36) = (u16)idx | 0x200;
    FLD32(o, 0x2C) = (u32)piece;
    FLD16(o, 0x2A) = FLD16(piece, 2);
    FLD16(o, 0x28) = FLD16(piece, 2);
    v1 = (s16)FLD16(piece, 2);
    FLD32(o, 0) = ((s16)(v1 - ((v1 / 128) << 7)) << 15) + FLD16(e, 4);
    FLD32(o, 8) = (((s16)FLD16(piece, 2) / 128) << 15) + FLD16(e, 6);
    FLD16(o, 0x10) = 0;
    FLD16(o, 0x12) = 0;
    FLD16(o, 0x14) = 0;
    FLD16(o, 0x3C) = 0;
    cell = func_800337C8(FLD32(o, 0), FLD32(o, 8));
    if (cell == NULL) {
        func_80050494(slot);
        return NULL;
    }
    if (e[0xB] & 0x40) {
        y = MsgOffset3(cell, FLD32(o, 0), FLD32(o, 8)) - 0x500;
    } else {
        y = func_800338DC(cell, FLD32(o, 0), FLD32(o, 8));
    }
    FLD32(o, 4) = y;
    FLD32(o, 0x38) = (u32)Models_GetEntry(FLD16(e, 0x10));
    func_8003BE30(FLD16(e, 0x10), o);
    Debug_Info_ovl2(NULL, (Actor *)o, D_8008F320);
    func_80090448_2((Actor *)o, FLD16(o, 0x3C));
    func_800B75A8(o);
    FLD16(o, 0x20) = 0;
    FLD16(o, 0x22) = 0;
    FLD16(o, 0x24) = 0;
    FLD16(o, 0x18) = 0;
    FLD16(o, 0x1A) = 0;
    FLD16(o, 0x1C) = 0;
    if (list != NULL) {
        func_80050780(list, slot);
    }
    return slot;
}

// 0x800B7C9C
/* Spawns all pickups of a map piece: refreshes the level state (func_800A3190), then creates the object of every entry of
 * the piece's pickup table, from the last to the first (func_800B7A40 with the list D_800D2AA4). */
void func_800B7C9C(u8 *piece)
{
    s16 i;

    func_800A3190();
    i = (s16)FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A);
    if (i <= 0) {
        return;
    }
    i--;
    for (;;) {
        s16 cur = i;

        func_800B7A40(D_800D2AA4, piece, (u16)cur);
        if (!(cur > 0)) {
            break;
        }
        i = cur - 1;
    }
}

// 0x800B7D14
/* Looks for a pickup entry of kind 2 in the piece's table (from the last to the first), turns it into a normal active entry
 * (kind 0, flags 0x80), spawns its object (func_800B7A40) and puts it at the position pos. Returns 1 when one was placed. */
u32 func_800B7D14(u8 *piece, s32 *pos)
{
    s16 n;
    s16 i;

    if (piece == NULL || FLD32(piece, 0x228) == 0 || FLD32(FLD32(piece, 0x228), 4) == 0) {
        return 0;
    }
    n = (s16)FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A);
    if (n <= 0) {
        return 0;
    }
    i = n - 1;
    for (;;) {
        u8 *e = (u8 *)FLD32(piece, 0x248) + i * 20;

        if (e[9] == 2) {
            FileSlot *slot;

            e[9] = 0;
            e[0xA] = 0x80;
            slot = func_800B7A40(D_800D2AA4, piece, (u16)i);
            if (slot != NULL) {
                u8 *o = (u8 *)FLD32(slot, 0x38);

                FLD32(o, 0) = pos[0];
                FLD32(o, 4) = pos[1];
                FLD32(o, 8) = pos[2];
                return 1;
            }
        }
        if (!(i > 0)) {
            break;
        }
        i--;
    }
    return 0;
}

// 0x800B7E18
/* Tests whether idx is a valid index of the pickup table of the object's map piece (idx below the entry count). */
u32 func_800B7E18(void *unused, u8 *obj, u32 idx, const void *name)
{
    return (u16)idx < FLD16(FLD32(FLD32(FLD32(obj, 0x10), 0x228), 4), 0x5A);
}

// 0x800B7E40
/* Script command: adds command[2] to the activity byte (0xA) of pickup entry command[1] of the map piece; when it reaches
 * 0x80 the entry's object is woken (state 0x1A) or created (func_800B7A40). Returns 3. */
int func_800B7E40(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)func_800B7E18(piece, obj, cmd[1], D_8008F330) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    old = e[0xA];
    e[0xA] = old + cmd[2];
    slot = FLD32(e, 0);
    if (e[0xA] < 0x80) {
        return 3;
    }
    if (!(old < 0x80)) {
        return 3;
    }
    if (slot != 0) {
        FLD16(slot, 0x32) = 0x1A;
        return 3;
    }
    func_800B7A40(D_800D2AA4, piece, cmd[1]);
    return 3;
}

// 0x800B7F14
/* Script command: subtracts command[2] from the activity byte of pickup entry command[1]; when it falls below 0x80 the entry's
 * object (if any) goes to state 0x19. Returns 3. */
int func_800B7F14(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)func_800B7E18(piece, obj, cmd[1], D_8008F33C) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    old = e[0xA];
    slot = FLD32(e, 0);
    e[0xA] = old - cmd[2];
    if (slot == 0) {
        return 3;
    }
    if (e[0xA] >= 0x80) {
        return 3;
    }
    if (old < 0x80) {
        return 3;
    }
    FLD16(slot, 0x32) = 0x19;
    return 3;
}

// 0x800B7FC4
/* Script command: sets the activity byte (0xA) of pickup entry command[1] to command[2]; crossing 0x80 upwards wakes the
 * entry's object (state 0x1A) or creates it, crossing downwards sends it to state 0x19. Returns 3. */
int func_800B7FC4(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)func_800B7E18(piece, obj, cmd[1], D_8008F348) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    old = e[0xA];
    e[0xA] = cmd[2];
    slot = FLD32(e, 0);
    if (e[0xA] >= 0x80) {
        if (old < 0x80) {
            if (slot != 0) {
                FLD16(slot, 0x32) = 0x1A;
            } else {
                func_800B7A40(D_800D2AA4, piece, cmd[1]);
            }
        }
    } else if (old >= 0x80 && slot != 0) {
        FLD16(slot, 0x32) = 0x19;
    }
    return 3;
}

// 0x800B80A0
/* Script command: moves the object of pickup entry command[1] (if it exists) to a random spot near the script's object
 * (x, z within 450 units from -0xDE, y + 0x200) and refreshes it (Debug_Info_ovl2, func_80090448). Returns 3. */
int func_800B80A0(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u32 slot;
    u8 *t;
    u16 r1, r2;

    if ((u16)func_800B7E18(piece, obj, cmd[1], D_8008F354) == 0) {
        return 3;
    }
    slot = FLD32((u8 *)FLD32(piece, 0x248) + cmd[1] * 20, 0);
    if (slot == 0) {
        return 3;
    }
    t = (u8 *)FLD32(slot, 0x38);
    r1 = func_8004F924();
    FLD32(t, 0) = FLD32(obj, 0x14) - 0xDE + (u16)(r1 % 450);
    FLD32(t, 4) = FLD32(obj, 0x18) + 0x200;
    r2 = func_8004F924();
    FLD32(t, 8) = FLD32(obj, 0x1C) - 0xDE + (u16)(r2 % 450);
    Debug_Info_ovl2(NULL, (Actor *)t, D_8008F364);
    func_80090448_2((Actor *)t, 0);
    return 3;
}

// 0x800B81F8
/* Condition of a script test on a pickup entry: mode 0 = value non-zero, 1 = value zero, 2 = the entry is active (byte 0xA
 * >= 0x80), 3 = it is inactive; any other mode is true. */
u32 func_800B81F8(u32 mode, u32 value, u8 *e)
{
    switch ((u16)mode) {
    case 0:
        return value != 0;
    case 1:
        return value == 0;
    case 2:
        return e[0xA] >> 7;
    case 3:
        return e[0xA] < 0x80;
    default:
        return 1;
    }
}

// 0x800B8268
/* Script condition: tests pickup entry command[1] with the mode command[2] (func_800B81F8 on the entry's slot pointer);
 * returns 3 (go on) when it holds or the entry does not exist, else 1 (wait). */
int func_800B8268(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;

    if ((u16)func_800B7E18(piece, obj, cmd[1], D_8008F378) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    if ((u16)func_800B81F8(cmd[2], FLD32(e, 0), e) == 0) {
        return 1;
    }
    return 3;
}

// 0x800B82F4
/* Script condition like func_800B8268 but returns 2 (branch) when the test holds, else 3 (go on). */
int func_800B82F4(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;

    if ((u16)func_800B7E18(piece, obj, cmd[1], D_8008F384) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    if ((u16)func_800B81F8(cmd[2], FLD32(e, 0), e) == 0) {
        return 3;
    }
    return 2;
}

// 0x800B8388
/* Script command: gives the player the pickup with the id command[1] (remapped by the round, func_800B7448) and the amount
 * command[2] (func_800B67AC), when a player exists. Returns 3. */
int func_800B8388(const u8 *cmd, Fsm *f)
{
    s16 out[2];

    if (D_800D26F8[0] != NULL) {
        u32 id = func_800B7448(NULL, cmd[1]);

        func_800B67AC((FileSlot *)D_800D26F8[0], (u16)id, cmd[2], &out[0], &out[1]);
    }
    return 3;
}

// 0x800B84F8
/* Halfword 0 of the 40 byte record idx of the table D_800D15E0. */
s16 func_800B84F8(s16 idx)
{
    return *(s16 *)((u8 *)D_800D15E0 + idx * 40);
}

// 0x800B8520
/* Initialises a slot's object: clears the words 0x48 and the halfwords 0x3C / 0x3E and points word 0x44 at the 40 byte record
 * D_800D15BC[slot byte 0x36]. */
void func_800B8520(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);

    FLD32(o, 0x48) = 0;
    FLD16(o, 0x3C) = 0;
    FLD16(o, 0x3E) = 0;
    FLD32(o, 0x44) = (u32)D_800D15BC + *((u8 *)s + 0x36) * 40;
}

// 0x800B8558
/* Applies a hit (record rec: type halfword 0, words 4 and 8 = attacker slot data, offset 0xC = position) with the attack
 * definition `att` to the victim slot `vs` (object vo): the damage is byte 0x13 of the attack for enemies (slot class 0x12xx),
 * else halfword 0xE; against enemies the id 0x77 / 0x79 / 0x78 / 0x7A weapons add a quarter when the attacker's flags
 * match. Tells the attacker (func_800C8E50, with a bonus pickup in some cases), spawns hit effects (func_800C9120,
 * func_800CC980) for enemies, plays the attack sound / sprite and script triggers (func_80034D9C, func_800B5054), and
 * starts the victim's hit reaction (func_80041E4C, func_800CC980, func_8004215C). */
void func_800B8558(u32 *rec, FileSlot *vs, u8 *vo, u8 *att)
{
    u16 isEnemy = (FLD16(vs, 0x36) & 0xFF00) == 0x1200;
    u32 dmg;
    u16 flag6 = 0;

    if (isEnemy) {
        dmg = att[0x13];
    } else {
        dmg = FLD16(att, 0xE);
    }
    if (isEnemy) {
        flag6 = (FLD16(att, 0xC) >> 9) & 1;
    }
    if (*(u16 *)rec != 0) {
        FileSlot *attacker;

        if (*(u16 *)rec == 6) {
            u8 *ao = (u8 *)FLD32(rec[2], 0x38);
            u32 id = FLD16(att, 0x10);
            u32 k;
            u8 *cr = (u8 *)FLD32(ao, 0x34);

            if (id == 0x78) {
                k = 4;
            } else if (id < 0x79) {
                k = id == 0x77 ? 3 : 0;
            } else if (id == 0x79) {
                k = 1;
            } else {
                k = id == 0x7A ? 2 : 0;
            }
            switch (k) {
            case 2:
                if (FLD16(cr, 0x16) & 0x80) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            case 3:
                if (FLD16(cr, 0x16) & 1) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            case 4:
                if (!(FLD16(cr, 0x16) & 0x81)) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            default:
                break;
            }
        }
        attacker = (FileSlot *)rec[2];
        if (attacker != NULL) {
            if ((Core_Flags & 0x100) && (FLD16(attacker, 0x36) & 0xFF00) == 0x500 && FLD16(att, 0x10) == 4) {
                s16 out[2];

                func_800B67AC((FileSlot *)D_800D26F8[0], 0x55, 0x84, &out[0], &out[1]);
            }
            func_800C8E50(attacker, vs, (u16)dmg, 5);
        }
        if (isEnemy && (FLD16(att, 0xC) & 0x100)) {
            s32 p[3];

            func_800C9120(vs, vo, 0xA00, (u16)dmg, 0);
            p[0] = FLD32(vo, 0);
            p[1] = FLD32(vo, 4);
            p[2] = FLD32(vo, 8);
            func_800CC980(p, 0x40);
            p[1] = p[1] + 0x200;
            func_800CC980(p, 0x42);
            func_800CC980(p, 0x42);
        }
        if (rec[1] != 0) {
            if (FLD16(att, 0xC) & 0x40) {
                func_80034D9C(rec + 3, (s16)FLD16(att, 0x1C));
            }
            if (FLD16(att, 0xC) & 0x20) {
                if (FLD32(vo, 0x2C) != 0) {
                    func_800B5054((u32)vs, 0x100, 0, NULL, (u8 *)rec[1], (u8 *)FLD32(vo, 0x2C));
                }
            }
        }
    }
    if (flag6 == 0) {
        func_80041E4C(vo);
    }
    if (FLD16(att, 0x1E) != 0) {
        func_800CC980(rec + 3, FLD16(att, 0x1E));
    }
    if ((s16)FLD16(att, 0x20) != 0) {
        func_8004215C((const s32 *)vo, FLD16(att, 0x20), 0, 0x96);
    }
}

// 0x800B88B8
/* Particle update, grey puff: on the first frame (flag 4 of halfword 0x2A) sets colour 0x8C, a random angle (0xC), size 0x49 and
 * life 0xF; every frame turns by 0x12C, moves with the camera (x, y, z minus D_800D26A0 / A4 / A8) and darkens by 5.
 * Returns 1 (alive). */
u32 func_800B88B8(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x8C;
        p[0x19] = 0x8C;
        p[0x1A] = 0x8C;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = func_8004F924() & 0xFFF;
        FLD16(p, 0x10) = 0x49;
        FLD16(p, 0x12) = 0x49;
        p[0x28] = 0xF;
        p[0x29] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x12C) & 0xFFF;
    FLD16(p, 0) = FLD16(p, 0) - D_800D26A0;
    FLD16(p, 2) = FLD16(p, 2) - D_800D26A4;
    p[0x18] = p[0x18] - 5;
    p[0x19] = p[0x19] - 5;
    p[0x1A] = p[0x1A] - 5;
    FLD16(p, 4) = FLD16(p, 4) - D_800D26A8;
    return 1;
}

// 0x800B89B8
/* Particle update, bright spark: on the first frame sets a random yellowish colour (0xC4.. / 0x80.. + rand & 0x1F), size 0x55
 * and life 0x1F; every frame a random angle, moves with the camera and fades (-6, -4, -4). Returns 1. */
u32 func_800B89B8(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = (func_8004F924() & 0x1F) + 0xC4;
        p[0x19] = (func_8004F924() & 0x1F) + 0x80;
        p[0x1A] = (func_8004F924() & 0x1F) + 0x80;
        FLD16(p, 0x10) = 0x55;
        FLD16(p, 0x12) = 0x55;
        p[0x28] = 0x1F;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x29] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = func_8004F924() & 0xFFF;
    FLD16(p, 0) = FLD16(p, 0) - D_800D26A0;
    FLD16(p, 2) = FLD16(p, 2) - D_800D26A4;
    p[0x18] = p[0x18] - 6;
    p[0x19] = p[0x19] - 4;
    p[0x1A] = p[0x1A] - 4;
    FLD16(p, 4) = FLD16(p, 4) - D_800D26A8;
    return 1;
}

// 0x800B8AD0
/* Particle update, flash: the first frame only sets the flags 0xC; later it clears flag 8, darkens (-10, -5, -5) and moves with the
 * camera. Returns 1. */
u32 func_800B8AD0(u8 *p)
{
    u32 h = FLD16(p, 0x2A);

    if (!(h & 4)) {
        FLD16(p, 0x2A) = h | 0xC;
    } else {
        FLD16(p, 0x2A) = h & 0xFFF7;
        p[0x18] = p[0x18] - 10;
        p[0x1A] = p[0x1A] - 5;
        p[0x19] = p[0x19] - 5;
    }
    FLD16(p, 0) = FLD16(p, 0) - D_800D26A0;
    FLD16(p, 2) = FLD16(p, 2) - D_800D26A4;
    FLD16(p, 4) = FLD16(p, 4) - D_800D26A8;
    return 1;
}

// 0x800B8B6C
/* Particle update, shrinking smoke: the first frame only sets flag 4; later it darkens by 2, turns by 0x12C, sets the size from
 * the remaining life (0x20 - byte 0x28) * 16 and drifts with the camera plus a random jitter. Returns 1. */
u32 func_800B8B6C(u8 *p)
{
    u32 h = FLD16(p, 0x2A);

    if (!(h & 4)) {
        FLD16(p, 0x2A) = h | 4;
    } else {
        u32 v;
        int r;

        p[0x19] = p[0x19] - 2;
        p[0x18] = p[0x18] - 2;
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x12C) & 0xFFF;
        p[0x1A] = p[0x1A] - 2;
        v = (0x20 - p[0x28]) << 4;
        FLD16(p, 0x10) = v;
        FLD16(p, 0x12) = v;
        r = (func_8004F924() & 0x3F) - 0x1F;
        FLD16(p, 0) = FLD16(p, 0) - (D_800D26A0 - r);
        r = func_8004F924() & 0x3F;
        FLD16(p, 2) = FLD16(p, 2) - (D_800D26A4 + r);
        r = (func_8004F924() & 0x3F) - 0x1F;
        FLD16(p, 4) = FLD16(p, 4) - (D_800D26A8 - r);
    }
    return 1;
}

// 0x800B8C64
/* Particle update, glow: the first frame sets size 0x80, life 0xF and grey 0xA0, flags 5; later it sets flag 2, moves with the
 * camera and colours it with life * 8 + rand & 0xF per channel. Returns 1. */
u32 func_800B8C64(u8 *p)
{
    u32 h = FLD16(p, 0x2A);

    if (!(h & 4)) {
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x28] = 0xF;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x18] = 0xA0;
        p[0x19] = 0xA0;
        p[0x1A] = 0xA0;
        FLD16(p, 0x2A) = (FLD16(p, 0x2A) & 0xFFFD) | 5;
    } else {
        u32 s0;

        FLD16(p, 0x2A) = h | 2;
        FLD16(p, 0) = FLD16(p, 0) - D_800D26A0;
        FLD16(p, 2) = FLD16(p, 2) - D_800D26A4;
        s0 = p[0x28] << 3;
        FLD16(p, 4) = FLD16(p, 4) - D_800D26A8;
        p[0x18] = s0 + (func_8004F924() & 0xF);
        p[0x19] = s0 + (func_8004F924() & 0xF);
        p[0x1A] = s0 + (func_8004F924() & 0xF);
    }
    return 1;
}

// 0x800B8D68
/* Tests the 4 byte list for the byte 0x36 of the slot: returns 1 when it is in the list, else 1 only when no entry of the list
 * is free (0xFF), i.e. 0 when a free entry exists... (returns whether the list holds no free entry). */
u32 func_800B8D68(u8 *list, FileSlot *s)
{
    u32 key = *((u8 *)s + 0x36);
    u32 free = 0;
    u8 *p;

    for (p = list; p < list + 4; p++) {
        if (*p == key) {
            return 1;
        }
        if (*p == 0xFF) {
            free++;
        }
    }
    return free == 0;
}

// 0x800B8DB4
/* Particle set-up: takes the next angle of the running counter D_800D2FD8 (+0x100, 12 bit), clears the offsets, life 0xF, flag 4. */
void func_800B8DB4(u8 *p)
{
    D_800D2FD8 = (D_800D2FD8 + 0x100) & 0xFFF;
    FLD16(p, 0xC) = D_800D2FD8;
    FLD16(p, 0x1C) = 0;
    FLD16(p, 0x1E) = 0;
    FLD16(p, 0x20) = 0;
    p[0x28] = 0xF;
    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
}

// 0x800B8DF8
/* Particle update, expanding ring: moves with half the camera movement and sets the size to 0x200 / (0x10 - life). */
void func_800B8DF8(u8 *p)
{
    int a1 = 0x200 / (0x10 - p[0x28]);

    FLD16(p, 0) = FLD16(p, 0) - (D_800D26A0 >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (D_800D26A4 >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (D_800D26A8 >> 1);
    FLD16(p, 0x10) = a1;
    FLD16(p, 0x12) = a1;
}

// 0x800B8E88
/* Clears the counter D_800D2FDC. */
void func_800B8E88(void)
{
    D_800D2FDC = 0;
}

// 0x800B8E98
/* Returns the counter D_800D2FDC. */
s16 func_800B8E98(void)
{
    return D_800D2FDC;
}

// 0x800B8EA8
/* Counts D_800D2FDC up when it is below 2 and returns 1, else returns 0. */
u32 func_800B8EA8(void)
{
    if ((s16)func_800B8E98() < 2) {
        D_800D2FDC = D_800D2FDC + 1;
        return 1;
    }
    return 0;
}

// 0x800B8EFC
/* Counts D_800D2FDC down while it is positive. */
void func_800B8EFC(void)
{
    if ((s16)D_800D2FDC > 0) {
        D_800D2FDC = D_800D2FDC - 1;
    }
}

// 0x800B8F28
/* Clears the counter D_800D2FDC and the word D_800D15B8. */
void func_800B8F28(void)
{
    func_800B8E88();
    D_800D15B8 = 0;
}

// 0x800B8F50
/* Particle update, ring flash (colour variant 1): expands like func_800B8DF8; colours: red = life * 14 + rand & 0x1F, green and
 * blue = (life * 14 & 0xFF) / 4 + rand & 0x1F. Returns 1. */
u32 func_800B8F50(u8 *p)
{
    u32 s0;

    func_800B8DF8(p);
    s0 = (p[0x28] * 7) << 1;
    p[0x18] = s0 + (func_8004F924() & 0x1F);
    s0 = (u8)s0 >> 2;
    p[0x19] = s0 + (func_8004F924() & 0x1F);
    p[0x1A] = s0 + (func_8004F924() & 0x1F);
    return 1;
}

// 0x800B8FD0
/* Particle update, ring flash (colour variant 2): red and green = quarter of life * 14 + rand & 0x1F, blue = life * 14 + rand &
 * 0x1F. Returns 1. */
u32 func_800B8FD0(u8 *p)
{
    u32 s1, s0;

    func_800B8DF8(p);
    s1 = (p[0x28] * 7) << 1;
    s0 = (u8)s1 >> 2;
    p[0x18] = s0 + (func_8004F924() & 0x1F);
    p[0x19] = s0 + (func_8004F924() & 0x1F);
    p[0x1A] = s1 + (func_8004F924() & 0x1F);
    return 1;
}

// 0x800B905C
/* Particle update, ring flash (colour variant 3): red = half, green = full, blue = quarter of life * 12 plus rand & 0x3F. Returns 1. */
u32 func_800B905C(u8 *p)
{
    u32 s0, s1;

    func_800B8DF8(p);
    s0 = (p[0x28] * 3) << 2;
    s1 = (u8)s0;
    p[0x18] = (s1 >> 1) + (func_8004F924() & 0x3F);
    p[0x19] = s0 + (func_8004F924() & 0x3F);
    p[0x1A] = (s1 >> 2) + (func_8004F924() & 0x3F);
    return 1;
}

// 0x800B90EC
/* Particle update, ring flash (colour variant 4): red and green = life * 14 + rand & 0x1F, blue = quarter of it + rand & 0x1F.
 * Returns 1. */
u32 func_800B90EC(u8 *p)
{
    u32 s0;

    func_800B8DF8(p);
    s0 = (p[0x28] * 7) << 1;
    p[0x18] = s0 + (func_8004F924() & 0x1F);
    p[0x19] = s0 + (func_8004F924() & 0x1F);
    p[0x1A] = ((u8)s0 >> 2) + (func_8004F924() & 0x1F);
    return 1;
}

// 0x800B916C
/* Sets the particle colour D_800D1B84..86 from the three bytes at rgb. */
void func_800B916C(const u8 *rgb)
{
    D_800D1B84 = rgb[0];
    D_800D1B85 = rgb[1];
    D_800D1B86 = rgb[2];
}

// 0x800B9198
/* Copies the colour D_800D1B88..8A to the particle colour D_800D1B84..86 (the last store is in the following fragment
 * SsSetAutoKeyOffMode of the original, which is a mis-split label). */
void func_800B9198(void)
{
    D_800D1B84 = D_800D1B88;
    D_800D1B85 = D_800D1B89;
    D_800D1B86 = D_800D1B8A;
}

// 0x800B91C0
/* Tail of func_800B9198 (store of the blue byte); the symbol name is a wrong Ghidra label. */
void SsSetAutoKeyOffMode(u8 b)
{
    D_800D1B86 = b;
}

// 0x800B91D0
/* Particle update, sparkle: the first frame sets colour (the colour D_800D1B84..86 for flag 0x40, else 0x80, 0xA0, 0xFF), size
 * 0x80, a random angle and life 0xA; every frame turns the angle (by rand with flag 0x40, else 0xC8) and drifts with half the
 * camera movement. Returns 1. */
u32 func_800B91D0(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        if (FLD16(p, 0x2A) & 0x40) {
            p[0x18] = D_800D1B84;
            p[0x19] = D_800D1B85;
            p[0x1A] = D_800D1B86;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x44;
        } else {
            p[0x18] = 0x80;
            p[0x19] = 0xA0;
            p[0x1A] = 0xFF;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x43;
        }
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = func_8004F924() & 0xFFF;
        p[0x28] = 0xA;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + func_8004F924()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0) = FLD16(p, 0) - (D_800D26A0 >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (D_800D26A4 >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (D_800D26A8 >> 1);
    return 1;
}
