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
u32 FillObjectVertexCache(CapeObj *o)
{
    u32 xyAddress;
    u32 zAddress;
    u32 indexAddress;
    u16 *t1;
    u16 *t2;
    PlayerVertIdx *m;
    Actor *s0 = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    int i0;
    int i1;
    int i2;
    int i3;
    int i4;
    int i5;

#define PX(i) t1[(i) * 2]
#define PY(i) t1[(i) * 2 + 1]
#define PZ(i) t2[(i)]
    GetPlayerModelTables((u32)(uptr)o, &xyAddress, &zAddress, &indexAddress);
    t1 = (u16 *)(uptr)xyAddress;
    t2 = (u16 *)(uptr)zAddress;
    m = (PlayerVertIdx *)(uptr)indexAddress;
    if (m != NULL) {
        i0 = (s0->stateFlags & 0x100000) ? m->w02 : m->w3E;
        (o->node[0].z = PZ(i0));
        o->node[0].x = PX(i0);
        o->node[0].y = PY(i0);
        i1 = m->w3C;
        (o->node[1].z = PZ(i1));
        o->node[1].x = PX(i1);
        o->node[1].y = PY(i1);
        i2 = m->w3A;
        (o->node[2].z = PZ(i2));
        o->node[2].x = PX(i2);
        o->node[2].y = PY(i2);
        i3 = m->w38;
        (o->node[3].z = (o->node[2].z + (s16)PZ(i3)) >> 1);
        o->node[3].x = (o->node[2].x + (s16)PX(i3)) >> 1;
        o->node[3].y = (o->node[2].y + (s16)PY(i3)) >> 1;
        i3 = m->w38;
        (o->node[4].z = PZ(i3));
        o->node[4].x = PX(i3);
        o->node[4].y = PY(i3);
        i4 = m->w36;
        (o->node[5].z = PZ(i4));
        o->node[5].x = PX(i4);
        o->node[5].y = PY(i4);
        i5 = (s0->stateFlags & 0x100000) ? m->w00 : m->w34;
        (o->node[6].z = PZ(i5));
        o->node[6].x = PX(i5);
        o->node[6].y = PY(i5);
    }
    if (s0->stateFlags & 4) {
        Vehicle *s4 = (Vehicle *)P32_GET(((Fsm *)(uptr)(u32)s0->attacker)->obj);
        s16 ang[3];
        Matrix mat;
        int i;

        ang[0] = s4->pitch;
        ang[1] = s4->yaw;
        ang[0] = (-(int)s4->pitch) & 0xFFF;
        ang[2] = s4->roll;
        BuildRotationMatrix(ang, &mat);
        for (i = 0; i < 7; i++) {
            ApplyMatrixSV(&mat, &o->node[i], &o->node[i]);
            (o->node[i].z = o->node[i].z - P32_GET(s4->sub)->length / 6);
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
u32 GetObjectFacingAngle(CapeObj *o)
{
    s32 v1[3];
    s32 v2[3];
    int r;

    v1[0] = o->node[1].x;
    v1[1] = o->node[1].y;
    v1[2] = o->node[1].z;
    v2[0] = o->node[5].x;
    v2[1] = o->node[5].y;
    v2[2] = o->node[5].z;
    r = GetDirectionAngleXZ2(v2, v1);
    return (P32_GET(o->parent)->rotY + r + 0x400) & 0xFFF;
}

// 0x800B3F18
/* Clears the three halfwords at 0x38 of the records 7..55 (8 bytes each) of the object, when FillObjectVertexCache returns non-zero;
 * returns that result. */
u16 ClearObjectVertexCache(CapeObj *o)
{
    u16 n = FillObjectVertexCache(o);
    u32 i;
    u32 j;

    if (n == 0) {
        return 0;
    }
    for (i = 1; i < 8; i++) {
        for (j = 0; j < 7; j++) {
            CapeNode *r = &o->node[(j + i * 7) & 0xFFFF];

            r->x = 0;
            r->y = 0;
            (r->z = 0);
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
    CapeObj *o = (CapeObj *)obj;
    u16 n = ClearObjectVertexCache(o);
    u8 *tab;
    u32 t1;
    u32 a1;
    int round = AreaVariant[0];

    if (n == 0) {
        return 0;
    }
    switch (EffectModeBits[0] & 3) {
    case 0:
        tab = (u8 *)(uptr)(u32)CapeColourTables[round == 2 ? 3 : 0];
        (o->base = 100);
        break;
    case 1:
        tab = (u8 *)(uptr)(u32)CapeColourTables[round == 2 ? 5 : 2];
        (o->base = 0x37);
        break;
    case 2:
        tab = (u8 *)(uptr)(u32)CapeColourTables[round == 2 ? 4 : 1];
        (o->base = 0x50);
        break;
    default:
        return 0;
    }
    if (((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->stateFlags & 4) {
        (o->base += -(2));
    }
    for (t1 = 0; (u8)t1 < 7; t1++) {
        u32 t2 = (u8)t1 * 3;

        for (a1 = 0; (u8)a1 < 6; a1++) {
            u32 idx = (u8)a1 + t2 * 2;
            u32 v = (u8)a1 + (u8)t1 * 7;
            u32 t0;
            CapeQuad *rec = &o->quad[idx];

            if ((u8)a1 < 3) {
                t0 = (u8)a1 + t2;
                rec->v[0] = v + 7;
                rec->v[1] = v + 8;
                rec->v[2] = v + 1;
                rec->v[3] = v;
            } else {
                t0 = t2 + 5 - (u8)a1;
                rec->v[0] = v + 8;
                rec->v[1] = v + 7;
                rec->v[2] = v;
                rec->v[3] = v + 1;
            }
            rec->b0B = 4;
            rec->b0A = 0;
            (rec->colour = tab[(u16)t0]);
        }
    }
    o->quad[41].b0A |= 0x80;
    for (t1 = 0; (u8)t1 < 8; t1++) {
        for (a1 = 0; (u8)a1 < 7; a1++) {
            int d = 3 - (int)(u8)a1;

            if (d < 0) {
                d = (u8)a1 - 3;
            }
            o->weight[((u8)a1 + (u8)t1 * 7) & 0xFFFF] = 0x4B - (u8)t1 * 3 - d * 4;
        }
    }
    
    return n;
}

// 0x800B4268
/* Copies the placement (position, three angles) from the block at 0x34 of the object into the object. */
void CopyParentPlacement(CapeObj *o)
{
    Actor *p = P32_GET(o->parent);

    o->x = p->x;
    o->y = p->y;
    (o->z = p->z);
    o->rotX = p->rotX;
    o->rotY = p->rotY;
    o->rotZ = p->rotZ;
}

// 0x800B42B8
/* Copies the placement from the parent block (CopyParentPlacement) and switches the flag halfword 0x658 on. */
void AttachToParent(CapeObj *o)
{
    CopyParentPlacement(o);
    o->attached = 1;
}

// 0x800B42E8
/* Switches the flag halfword 0x658 off. */
void DetachFromParent(CapeObj *o)
{
    o->attached = 0;
}

// 0x800B42F0
/* Returns the index (9..55) of the vertex of the object's cache (8 byte records at 0x38) that is closest to the point v
 * (squared distance; later vertices win ties by going downwards). */
u32 FindNearestCacheVertex(CapeObj *o, s16 *v)
{
    u32 best = 0xFFFFFFFF;
    u32 idx = 0x37;
    u32 i = 0x37;
    int x = v[0];
    int y = v[1];
    int z = v[2];

    do {
        CapeNode *r = &o->node[(u8)i];
        int dx = r->x - x;
        int dy = r->y - y;
        int dz = r->z - z;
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
u32 StepRopeVertex(CapeObj *o, s16 *v)
{
    u32 s2 = (u8)FindNearestCacheVertex(o, v);
    CapeNode *rec = &o->node[s2];
    u32 col;

    if (rec->z < v[2]) {
        return 0;
    }
    if (s2 < 8) {
        return 0;
    }
    (rec->z = v[2] - 0x1E);
    if (v[0] + 5 < rec->x) {
        rec->x = rec->x - 5;
    }
    if (rec->x < v[0] - 5) {
        rec->x = rec->x + 5;
    }
    if (v[1] + 5 < rec->y) {
        rec->y = rec->y - 5;
    }
    if (rec->y < v[1] - 5) {
        rec->y = rec->y + 5;
    }
    if (v[2] + 5 < rec->z) {
        (rec->z = rec->z - 5);
    }
    if (rec->z < v[2] - 5) {
        (rec->z = rec->z + 5);
    }
    col = (u8)(s2 - (s2 / 7) * 7);
    if (col != 0) {
        PullPointTowards((u16 *)&o->node[s2 - 1], (s16 *)rec, (s2 >> 3) * 5 + 0x3A);
    }
    if (col != 6) {
        PullPointTowards((u16 *)&o->node[s2 + 1], (s16 *)rec, (s2 >> 3) * 5 + 0x3A);
    }
    if (s2 >= 0xF) {
        PullPointTowards((u16 *)&o->node[s2 - 7], (s16 *)rec, o->base + (s2 >> 3) * 5);
    }
    return 1;
}

// 0x800B46F0
/* Drags the rope vertices 12..21 of the object towards the points of the player's body model (entry 6 of the model table):
 * for every index k of the model's index list (word 0x18) the point is x, y = halfwords at p + 0x20 + 4k and z = the
 * halfword at p + 0x5E8 + 2k of the player block p; StepRopeVertex moves the nearest vertex of the object there. */
void DragRopeToBodyModel(CapeObj *o, Actor *player)
{
    MocapObj *p = P32_GET(player->mocap);
    ModelEntry *m = GetModelEntry(6);
    s16 *idx = (s16 *)P32_GET(m->arr6);
    s16 i;
    s16 v[3];

#ifdef PLATFORM_PC
    if (idx == NULL) {
        return;   /* model not loaded yet: the PS1 reads low RAM through NULL */
    }
#endif
    for (i = 0xC; i < 0x16; i++) {
        int k = idx[i];

        v[2] = p->vz[k];
        v[0] = p->vxy[k * 2];
        v[1] = p->vxy[k * 2 + 1];
        StepRopeVertex(o, v);
    }
}

// 0x800B47B4
/* The same for the model entry 0 of the table: x, y from the table at word 0x10 of the entry, z from the table at word
 * 0x14 minus a sixth of the halfword at 0x20 of the entry. */
void DragRopeToModelEntry0(CapeObj *o)
{
    ModelEntry *m = GetModelEntry(0);
    s16 *idx = (s16 *)P32_GET(m->arr6);
    s16 i;
    s16 v[3];

    for (i = 0xC; i < 0x16; i++) {
        int k = idx[i];

        v[2] = ((u16 *)P32_GET(m->arr5))[k] - m->bound[2] / 6;
        v[0] = ((u16 *)P32_GET(m->verts))[k * 2];
        v[1] = ((u16 *)P32_GET(m->verts))[k * 2 + 1];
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
    CapeObj *b = (CapeObj *)obj;
    Actor *par;
    Actor *pl;
    s16 d[4];        /* sp10 */
    s16 rv[4];       /* sp18 */
    s16 ang[4];      /* sp20 */
    s16 wind[2][2];  /* sp28, sp30 */
    u16 moved;
    s32 r;
    s32 row;
    s32 col;
    s32 t3;
    s32 fp;
    s32 sum;
    s32 w;
    CapeNode *node;
    CapeNode *prev;
    u32 rnd;

    if (b->attached == 0) {
        return;
    }
    par = P32_GET(b->parent);
    pl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    b->cell = par->cell;
    b->prevCell = par->pad2A;
    P32_SET(b->map, P32_GET(par->map));
    P32_SET(b->tile, P32_GET(par->tile));
    FillObjectVertexCache(b);
    d[0] = par->x - b->x;
    d[1] = par->y - b->y;
    d[2] = par->z - b->z;
    ang[0] = 0;
    moved = 0;
    ang[3] = 0;
    ang[2] = 0;
    ang[1] = par->rotY - b->rotY;
    if (d[0] != 0 || d[1] != 0 || d[2] != 0 || ang[1] != 0) {
        moved = 1;
    }
    ang[1] = 0x1000 - ang[1];
    for (row = 1; row < 8; row++) {
        for (col = 0; col < 7; col++) {
            node = &b->node[row * 7 + col];
            RotateVectorByAngles(ang, (s16 *)node, (s16 *)node);
        }
    }
    ang[0] = 0;
    ang[2] = 0;
    ang[1] = 0x1000 - par->rotY;
    RotateVectorByAngles(ang, d, rv);
    for (row = 1; row < 8; row++) {
        for (col = 0; col < 7; col++) {
            node = &b->node[row * 7 + col];
            node->x = node->x - rv[0];
            node->y = node->y - rv[1];
            (node->z = node->z - rv[2]);
        }
    }
    b->rotX = par->rotX;
    b->rotY = par->rotY;
    b->rotZ = par->rotZ;
    b->x = par->x;
    b->y = par->y;
    (b->z = par->z);
    if (pl->stateFlags & 4) {
        DragRopeToModelEntry0(b);
    } else {
        DragRopeToBodyModel(b, pl);
    }
    rnd = GetRandomNumber() & 0xFFFF;
    WindPhase = WindPhase + (rnd % 420) + 0x1A4;
    {
        s32 yaw = (s16)b->rotY;
        s32 v20 = par->pushX;
        s32 v24 = par->pushZ;
        s32 cs = SineTable[(yaw + 0x400) & 0xFFF];
        s32 sn = SineTable[yaw & 0xFFF];

        wind[0][0] = (u32)(v20 * cs - v24 * sn) >> 11;
        wind[1][0] = (u32)(v20 * sn + v24 * cs) >> 11;
    }
    fp = (s16)(b->x - b->z);
    t3 = (pl->stateFlags & 0x100000) ? 7 : 0x1E;
    for (row = 1; row < 8; row++) {
        for (col = 0; col < 7; col++) {
            s32 wt;
            s32 dz;
            s32 k;
            s32 idx;

            node = &b->node[row * 7 + col];
            prev = &b->node[(row - 1) * 7 + col];
            wt = b->weight[row * 7 + col];
            if (pl->stateFlags & 2) {
                wt = (s16)wt >> 2;
                node->x = node->x + (u16)wind[0][0];
                (node->z = node->z + (u16)wind[1][0]);
            }
            w = node->y;
            if (w - (s16)wt >= 0) {
                node->y = w - (s16)wt;
            } else {
                node->y = 0;
            }
            dz = prev->z - node->z;
            k = col - 3;
            if (k != 0) {
                node->x = node->x + ((s16)dz + row) / t3 * k;
            }
            if ((d[0] != 0 || d[2] != 0) && (s16)dz >= 0x15) {
                s32 w1;
                s32 w2;
                s32 w3;

                w1 = SineTable[((node->x + fp) * 3) & 0xFFF];
                w2 = SineTable[((node->z + fp) * 3) & 0xFFF];
                idx = ((s16)WindPhase + col * 512) & 0xFFF;
                w3 = SineTable[idx];
                sum = ((row * 4 * w1) >> 12) + ((row * 4 * w2) >> 12) + ((row * 4 * w3) >> 12);
                w = node->y;
                if (sum < -0x20) {
                    node->y = w - 0x20;
                } else if (sum > 0x20) {
                    node->y = w + 0x20;
                } else {
                    node->y = w + sum;
                }
            }
            if (pl->stateFlags & 4) {
                (node->z = -(row * 5 << 4) - 0x12C);
            }
            if (pl->stateFlags & 2) {
                s32 a = k < 0 ? -k : k;

                node->y = 0x190 - a * 5 * 8;
            }
            PullPointTowards((u16 *)node, (s16 *)prev, b->base);
        }
    }
    if (moved != 0 && (GetRandomNumber() & 0x1F) == 0) {
        PlayRandomSoundFromTable(b);
    }
}

// 0x800B4FD8
/* State function of the cloth helper object slot: in state 3 builds the mesh (BuildCapeMesh); when that worked switches to
 * state 0x23 and sets the flag halfword 0x658, else clears it. Always returns 0. */
int ClothHelperState(Fsm *s)
{
    CapeObj *o = (CapeObj *)P32_GET(s->obj);
    u16 st = s->state;

    if (st == 0x23 || st >= 0x24) {
        return 0;
    }
    if (st != 3) {
        return 0;
    }
    if ((u16)BuildCapeMesh(o) != 0) {
        s->state = 0x23;
        o->attached = 1;
    } else {
        o->attached = 0;
    }
    return 0;
}
