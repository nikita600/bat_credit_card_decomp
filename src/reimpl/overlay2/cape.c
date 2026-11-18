/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800B3ACC-0x800B5054: hypothetical source file overlay2/cape.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/cape.h"
#include "core/maths.h"
#include "core/unpack.h"
#include "overlay2/objhelp.h"

// 0x800B3ACC
/* Fills the model vertex cache of an object (halfwords from 0x38 on, 4 values per vertex, 8 bytes each) from the player's
 * model tables (t1: x / y pairs, t2: z values, picked by GetPlayerModelTables) using the vertex indices stored in the model
 * header m (0x00 / 0x34 by the player flag, 0x36, 0x38, 0x3A, 0x3C, 0x3E); for a player with flag bit 2 the first 7 vertices
 * are rotated by the matrix of the inverse look angle of the helper object and moved by a sixth of its tilt. Returns 1 when
 * a model header was found. */
u32 FillObjectVertexCache(u8 *o)
{
    u16 *t1, *t2;
    u8 *m;
    u8 *s0 = (u8 *)FLD32(CurrentScene[0], 0x38);
    int i0, i1, i2, i3, i4, i5;

#define PX(i) t1[(i) * 2]
#define PY(i) t1[(i) * 2 + 1]
#define PZ(i) t2[(i)]
    GetPlayerModelTables((u32)o, (u32 *)&t1, (u32 *)&t2, (u32 *)&m);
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
        BuildRotationMatrix(ang, &mat);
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
/* Angle of the second vector (halfwords 0x60..0x64) as seen from the first (0x40..0x44) via GetDirectionAngleXZ, plus the angle at
 * 0x12 of the block at 0x34 and 0x400, masked to 12 bits. */
u32 GetObjectFacingAngle(u8 *o)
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
    r = GetDirectionAngleXZ2(v2, v1);
    return (FLD16(FLD32(o, 0x34), 0x12) + r + 0x400) & 0xFFF;
}

// 0x800B3F18
/* Clears the three halfwords at 0x38 of the records 7..55 (8 bytes each) of the object, when FillObjectVertexCache returns non-zero;
 * returns that result. */
u16 ClearObjectVertexCache(u8 *o)
{
    u16 n = FillObjectVertexCache(o);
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
/* Builds the 7 x 6 quad list of the player's cloth / cape mesh in the object block: for the difficulty EffectModeBits & 3
 * (0, 1, 2; 3 = nothing) and the round AreaVariant it picks a colour index table from CapeColourTables and the base value of the
 * byte 0x65A (100, 55, 80; two less with the player flag bit 2); every quad record (12 bytes at 0x1F8) gets four vertex
 * indices (mirrored order for the second half of a row), the colour byte from the table, then the 8 x 7 height table at
 * 0x498 is filled with a V shaped profile. */
u16 BuildCapeMesh(void *obj)
{
    u8 *o = (u8 *)obj;
    u16 n = ClearObjectVertexCache(o);
    u8 *tab;
    u32 t1, a1;
    int round = AreaVariant[0];

    if (n == 0) {
        return 0;
    }
    switch (EffectModeBits[0] & 3) {
    case 0:
        tab = (u8 *)CapeColourTables[round == 2 ? 3 : 0];
        o[0x65A] = 100;
        break;
    case 1:
        tab = (u8 *)CapeColourTables[round == 2 ? 5 : 2];
        o[0x65A] = 0x37;
        break;
    case 2:
        tab = (u8 *)CapeColourTables[round == 2 ? 4 : 1];
        o[0x65A] = 0x50;
        break;
    default:
        return 0;
    }
    if (FLD32(FLD32(CurrentScene[0], 0x38), 0x58) & 4) {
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
void CopyParentPlacement(u8 *o)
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
/* Copies the placement from the parent block (CopyParentPlacement) and switches the flag halfword 0x658 on. */
void AttachToParent(u8 *o)
{
    CopyParentPlacement(o);
    FLD16(o, 0x658) = 1;
}

// 0x800B42E8
/* Switches the flag halfword 0x658 off. */
void DetachFromParent(u8 *o)
{
    FLD16(o, 0x658) = 0;
}

// 0x800B42F0
/* Returns the index (9..55) of the vertex of the object's cache (8 byte records at 0x38) that is closest to the point v
 * (squared distance; later vertices win ties by going downwards). */
u32 FindNearestCacheVertex(u8 *o, s16 *v)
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
/* Pulls the point dst towards src when it is further away than `dist` (GetSVectorDistance gives the distance and the difference):
 * moves it along the difference by (distance - dist) / distance. */
void PullPointTowards(u16 *dst, s16 *src, u32 dist)
{
    s16 diff[3];
    int r = GetSVectorDistance(src, (s16 *)dst, diff);
    int k;

    if ((int)(dist & 0xFFFF) < r) {
        k = (s16)(r - dist);
        dst[0] += diff[0] * k / r;
        dst[1] += diff[1] * k / r;
        dst[2] += diff[2] * k / r;
    }
}

// 0x800B44EC
/* Rope / chain physics step for one vertex of the object's cache: finds the vertex nearest to v (FindNearestCacheVertex), refuses
 * when that vertex lies below v (z) or is in the first 8; drops its z to v.z - 0x1E, moves its x, y, z towards v by at most
 * 5 per axis and then drags its neighbours (previous / next in the row, the one in the previous row) along with
 * PullPointTowards. Returns 1 when something was moved, else 0. */
u32 StepRopeVertex(u8 *o, s16 *v)
{
    u32 s2 = (u8)FindNearestCacheVertex(o, v);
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
        PullPointTowards((u16 *)(o + s4 + 0x30), rec, (s2 >> 3) * 5 + 0x3A);
    }
    if (col != 6) {
        PullPointTowards((u16 *)(o + s4 + 0x40), rec, (s2 >> 3) * 5 + 0x3A);
    }
    if (s2 >= 0xF) {
        PullPointTowards((u16 *)(o + s4), rec, o[0x65A] + (s2 >> 3) * 5);
    }
    return 1;
}

// 0x800B46F0
/* Drags the rope vertices 12..21 of the object towards the points of the player's body model (entry 6 of the model table):
 * for every index k of the model's index list (word 0x18) the point is x, y = halfwords at p + 0x20 + 4k and z = the
 * halfword at p + 0x5E8 + 2k of the player block p; StepRopeVertex moves the nearest vertex of the object there. */
void DragRopeToBodyModel(u8 *o, u8 *player)
{
    u8 *p = (u8 *)FLD32(player, 0x68);
    u8 *m = (u8 *)GetModelEntry(6);
    s16 *idx = (s16 *)FLD32(m, 0x18);
    s16 i;
    s16 v[3];

    for (i = 0xC; i < 0x16; i++) {
        int k = idx[i];

        v[2] = FLD16(p, 0x5E8 + k * 2);
        v[0] = FLD16(p, 0x20 + k * 4);
        v[1] = FLD16(p, 0x20 + (k * 2 + 1) * 2);
        StepRopeVertex(o, v);
    }
}

// 0x800B47B4
/* The same for the model entry 0 of the table: x, y from the table at word 0x10 of the entry, z from the table at word
 * 0x14 minus a sixth of the halfword at 0x20 of the entry. */
void DragRopeToModelEntry0(u8 *o)
{
    u8 *m = (u8 *)GetModelEntry(0);
    s16 *idx = (s16 *)FLD32(m, 0x18);
    s16 i;
    s16 v[3];

    for (i = 0xC; i < 0x16; i++) {
        int k = idx[i];

        v[2] = FLD16(FLD32(m, 0x14), k * 2) - (s16)FLD16(m, 0x20) / 6;
        v[0] = FLD16(FLD32(m, 0x10), k * 4);
        v[1] = FLD16(FLD32(m, 0x10), (k * 2 + 1) * 2);
        StepRopeVertex(o, v);
    }
}

// 0x800B48AC
/* Updates the dangling cape / chain simulation of an object (probably): a 8 x 7 grid of points (8 byte nodes at +0x38, row 0 is
 * the fixed anchor row, the per node weights are the halfwords at +0x498) hangs from the parent object (+0x34). It copies the
 * parent's state words (0x28..0x30), rotates the nodes by the parent's yaw change and subtracts its movement, puts the object at
 * the parent and lets the player-specific helper run (DragRopeToModelEntry0 with the player flag 4, else DragRopeToBodyModel). Each node is then
 * moved: sideways by the wind (WindPhase is a wandering phase advanced by a random step each frame), downwards by the node weight
 * (halfword 0x498), pulled in x by its distance to the previous row, swinging by the wave table when the object moves, clamped by the
 * player flags 4 / 2 (his state) and finally constrained to the previous row by PullPointTowards (distance = byte +0x65A). When the
 * object moved it sometimes plays the sound PlayRandomSoundFromTable. Does nothing while the halfword at +0x658 is zero. */
void UpdateCapeSimulation(void *obj)
{
    u8 *b = (u8 *)obj;
    u8 *par, *pl;
    s16 d[4];        /* sp10 */
    s16 rv[4];       /* sp18 */
    s16 ang[4];      /* sp20 */
    s16 wind[2][2];  /* sp28, sp30 */
    u16 moved;
    s32 r, row, col, t3, fp, sum, w;
    u8 *node, *prev;
    u32 rnd;

    if (FLD16(b, 0x658) == 0) {
        return;
    }
    par = (u8 *)FLD32(b, 0x34);
    pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    FLD16(b, 0x28) = FLD16(par, 0x28);
    FLD16(b, 0x2A) = FLD16(par, 0x2A);
    FLD32(b, 0x2C) = FLD32(par, 0x2C);
    FLD32(b, 0x30) = FLD32(par, 0x30);
    FillObjectVertexCache(b);
    d[0] = FLD32(par, 0) - FLD32(b, 0);
    d[1] = FLD32(par, 4) - FLD32(b, 4);
    d[2] = FLD32(par, 8) - FLD32(b, 8);
    ang[0] = 0;
    moved = 0;
    ang[3] = 0;
    ang[2] = 0;
    ang[1] = FLD16(par, 0x12) - FLD16(b, 0x12);
    if (d[0] != 0 || d[1] != 0 || d[2] != 0 || ang[1] != 0) {
        moved = 1;
    }
    ang[1] = 0x1000 - ang[1];
    for (row = 1; row < 8; row++) {
        for (col = 0; col < 7; col++) {
            node = b + (row * 7 + col) * 8 + 0x38;
            RotateVectorByAngles(ang, (s16 *)node, (s16 *)node);
        }
    }
    ang[0] = 0;
    ang[2] = 0;
    ang[1] = 0x1000 - FLD16(par, 0x12);
    RotateVectorByAngles(ang, d, rv);
    for (row = 1; row < 8; row++) {
        for (col = 0; col < 7; col++) {
            node = b + (row * 7 + col) * 8 + 0x38;
            FLD16(node, 0) = FLD16(node, 0) - rv[0];
            FLD16(node, 2) = FLD16(node, 2) - rv[1];
            FLD16(node, 4) = FLD16(node, 4) - rv[2];
        }
    }
    FLD16(b, 0x10) = FLD16(par, 0x10);
    FLD16(b, 0x12) = FLD16(par, 0x12);
    FLD16(b, 0x14) = FLD16(par, 0x14);
    FLD32(b, 0) = FLD32(par, 0);
    FLD32(b, 4) = FLD32(par, 4);
    FLD32(b, 8) = FLD32(par, 8);
    if (FLD32(pl, 0x58) & 4) {
        DragRopeToModelEntry0(b);
    } else {
        DragRopeToBodyModel(b, pl);
    }
    rnd = GetRandomNumber() & 0xFFFF;
    WindPhase = WindPhase + (rnd % 420) + 0x1A4;
    {
        s32 yaw = (s16)FLD16(b, 0x12);
        s32 v20 = (s16)FLD16(par, 0x20);
        s32 v24 = (s16)FLD16(par, 0x24);
        s32 cs = SineTable[(yaw + 0x400) & 0xFFF];
        s32 sn = SineTable[yaw & 0xFFF];

        wind[0][0] = (u32)(v20 * cs - v24 * sn) >> 11;
        wind[1][0] = (u32)(v20 * sn + v24 * cs) >> 11;
    }
    fp = (s16)(FLD32(b, 0) - FLD32(b, 8));
    t3 = (FLD32(pl, 0x58) & 0x100000) ? 7 : 0x1E;
    for (row = 1; row < 8; row++) {
        for (col = 0; col < 7; col++) {
            s32 wt, dz, k, idx;

            node = b + (row * 7 + col) * 8 + 0x38;
            prev = b + ((row - 1) * 7 + col) * 8 + 0x38;
            wt = FLD16(b, 0x498 + (row * 7 + col) * 2);
            if (FLD32(pl, 0x58) & 2) {
                wt = (s16)wt >> 2;
                FLD16(node, 0) = FLD16(node, 0) + (u16)wind[0][0];
                FLD16(node, 4) = FLD16(node, 4) + (u16)wind[1][0];
            }
            w = (s16)FLD16(node, 2);
            if (w - (s16)wt >= 0) {
                FLD16(node, 2) = w - (s16)wt;
            } else {
                FLD16(node, 2) = 0;
            }
            dz = FLD16(prev, 4) - FLD16(node, 4);
            k = col - 3;
            if (k != 0) {
                FLD16(node, 0) = FLD16(node, 0) + ((s16)dz + row) / t3 * k;
            }
            if ((d[0] != 0 || d[2] != 0) && (s16)dz >= 0x15) {
                s32 w1, w2, w3;

                w1 = SineTable[(((s16)FLD16(node, 0) + fp) * 3) & 0xFFF];
                w2 = SineTable[(((s16)FLD16(node, 4) + fp) * 3) & 0xFFF];
                idx = ((s16)WindPhase + col * 512) & 0xFFF;
                w3 = SineTable[idx];
                sum = ((row * 4 * w1) >> 12) + ((row * 4 * w2) >> 12) + ((row * 4 * w3) >> 12);
                w = (s16)FLD16(node, 2);
                if (sum < -0x20) {
                    FLD16(node, 2) = w - 0x20;
                } else if (sum > 0x20) {
                    FLD16(node, 2) = w + 0x20;
                } else {
                    FLD16(node, 2) = w + sum;
                }
            }
            if (FLD32(pl, 0x58) & 4) {
                FLD16(node, 4) = -(row * 5 << 4) - 0x12C;
            }
            if (FLD32(pl, 0x58) & 2) {
                s32 a = k < 0 ? -k : k;

                FLD16(node, 2) = 0x190 - a * 5 * 8;
            }
            PullPointTowards((u16 *)node, (s16 *)prev, b[0x65A]);
        }
    }
    if (moved != 0 && (GetRandomNumber() & 0x1F) == 0) {
        PlayRandomSoundFromTable(b);
    }
}

// 0x800B4FD8
/* State function of the cloth helper object slot: in state 3 builds the mesh (BuildCapeMesh); when that worked switches to
 * state 0x23 and sets the flag halfword 0x658, else clears it. Always returns 0. */
int ClothHelperState(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    u16 st = FLD16(s, 0x32);

    if (st == 0x23 || st >= 0x24) {
        return 0;
    }
    if (st != 3) {
        return 0;
    }
    if ((u16)BuildCapeMesh(o) != 0) {
        FLD16(s, 0x32) = 0x23;
        FLD16(o, 0x658) = 1;
    } else {
        FLD16(o, 0x658) = 0;
    }
    return 0;
}
