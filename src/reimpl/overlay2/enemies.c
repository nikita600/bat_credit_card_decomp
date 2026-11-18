/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion -fno-tree-loop-distribute-patterns -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C1914-0x800C604C: hypothetical source file overlay2/enemies.c (anchored by an assert string; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/enemies.h"
#include "core/mapquery.h"
#include "core/maths.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/slots.h"
#include "core/unpack.h"
#include "overlay2/batcomp.h"
#include "overlay2/boss_ai.h"
#include "overlay2/enemies2.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/enemyscript.h"
#include "overlay2/player.h"
#include "core/debug.h"

#define ABS_(x) ((x) < 0 ? -(x) : (x))

#define COPY_BYTES(dst, src, n) \
    do { \
        u8 *d_ = (u8 *)(dst); \
        const u8 *s_ = (const u8 *)(src); \
        u32 k_; \
        for (k_ = 0; k_ < (n); k_++) { \
            d_[k_] = s_[k_]; \
        } \
    } while (0)

// 0x800C1914
/* Moves the element `from` of the word array to the place `to` (to < from < count), shifting the elements in between up by
 * one; stops the game with an assert message when the indices are out of order. */
void MoveArrayElement(u32 *arr, int from, int to, int count)
{
    u8 i;
    u32 item;

    if (!(from < count)) {
        CORE_FAIL(EnemySourceName, 0xA7E);
    }
    if (!(to < count)) {
        CORE_FAIL(EnemySourceName, 0xA7F);
    }
    if (!(to < from)) {
        CORE_FAIL(EnemySourceName, 0xA80);
    }
    i = from;
    item = arr[from];
    while (to < i) {
        arr[i] = arr[i - 1];
        i--;
    }
    arr[i] = item;
}

// 0x800C1A7C
/* Insertion sort of `count` words with the comparison function `cmp` (a negative result = first argument goes before). */
void InsertionSortWords(u32 *arr, u16 count, EnemyCmp cmp)
{
    u8 i;
    u8 j;

    for (i = 1; i < count; i++) {
        for (j = 0; j < i; j++) {
            if (cmp(arr[i], arr[j]) < 0) {
                MoveArrayElement(arr, i, j, count);
                break;
            }
        }
    }
}

// 0x800C1B78
/* Comparison of two scene objects for the sort: by the step number of their node (GetPartnerNodeStep), then by word 0x4C of
 * their objects. Returns -1, 0 or 1. */
s8 CompareSceneObjects(FileSlot *a, FileSlot *b)
{
    u8 *oa = (u8 *)a->request;
    u8 *ob = (u8 *)b->request;
    u8 sa = GetPartnerNodeStep(a);
    u8 sb = GetPartnerNodeStep(b);

    if (sa < sb) {
        return -1;
    }
    if (sb < sa) {
        return 1;
    }
    if (FLD32(oa, 0x4C) == FLD32(ob, 0x4C)) {
        return 0;
    }
    return FLD32(oa, 0x4C) < FLD32(ob, 0x4C) ? -1 : 1;
}

// 0x800C1C10
/* Walks the object list ObjectQueue: every object of class 5 (flags high byte) that passes IsEnemyDeadOrMissing / GetEnemyActivityFlag
 * and stands on a node graph (IsKnownGraph == 1) is handed to AppendEncounterEntry; when that collected something
 * (D_800D2122), the table EncounterTable is sorted with CompareSceneObjects. */
void ArrangeObjectsByNode(void)
{
    SlotList *list = (SlotList *)ObjectQueue;
    FileSlot *s;

    s = list->head;
    D_800D2122 = 0;
    list->cur = s;
    while (s != 0) {
        if ((s->flags & 0xFF00) == 0x500 && (u16)IsEnemyDeadOrMissing(s) == 0 && (u16)GetEnemyActivityFlag(s) != 0 &&
            (u16)IsKnownGraph(FLDP(s->request, 0x2C)) == 1) {
            AppendEncounterEntry((u32)s);
        }
        list = (SlotList *)ObjectQueue;
        if (list->cur != 0) {
            list->cur = list->cur->next;
        }
        s = ((SlotList *)ObjectQueue)->cur;
    }
    if (D_800D2122 != 0) {
        InsertionSortWords(EncounterTable, D_800D2122, (EnemyCmp)CompareSceneObjects);
    }
}

// 0x800C1D30
/* Returns 0 when `v` is one of the two words of EncounterTable, otherwise 1. */
u32 IsNotInEncounterTable(u32 v)
{
    u8 i;

    for (i = 0; i < 2; i++) {
        if (EncounterTable[i] == v) {
            return 0;
        }
    }
    return 1;
}

// 0x800C1D78
/* Clears the three halfwords at 0xAE.. of the object and the flag bit 0x40000 of its word 0x58. */
void ClearObjectHalfwords(void *obj)
{
    FLD32(obj, 0x58) &= 0xFFFBFFFF;
    FLD16(obj, 0xAE) = 0;
    FLD16(obj, 0xB0) = 0;
    FLD16(obj, 0xB2) = 0;
}

// 0x800C1D9C
/* Reads halfword `a` of the 210 byte record `b` of EnemyRecordTable (offset 0x8C); -1 there means the default DefaultEnemyValues[a]. */
s16 GetKindRecordHalfword(u8 a, u8 b)
{
    u16 v = *(u16 *)(EnemyRecordTable + b * 210 + 0x8C + a * 2);

    if ((s16)v == -1) {
        v = DefaultEnemyValues[a];
    }
    return v;
}

// 0x800C1E04
/* Classifies the position (two words, units of 512) at `p`: x column 0 gives -1, x column 0x3F gives 1; otherwise the z
 * column 0 gives -0x80 and 0x3F gives 0x80, anything else 0. */
int ClassifyEdgeColumn(s32 *p)
{
    int x = p[0] / 512;

    if (x == 0) {
        return -1;
    }
    if (x == 0x3F) {
        return 1;
    }
    {
        int z = p[1] / 512;

        if (z == 0) {
            return -0x80;
        }
        return (z == 0x3F) << 7;
    }
}

// 0x800C1E74
/* Turns the angle (halfword 0x12) of the object `a` towards the relative angle `b` (0..0xFFF, above 0x800 = a turn to the
 * other side) by at most the step `c`; returns 1 when the target angle is reached (or there is nothing to do), 0 while it
 * is still turning. */
int TurnObjectTowards(int a, int b, int c)
{
    void *obj = (void *)a;
    u32 t = b & 0xFFF;
    s16 step = c;
    int r;
    u32 v;

    if (obj == 0 || t == 0) {
        return 1;
    }
    if (t < 0x800) {
        if (step < (int)t) {
            r = 0;
            v = FLD16(obj, 0x12) + step;
        } else {
            r = 1;
            v = FLD16(obj, 0x12) + t;
        }
    } else if (t > 0x800 && (int)t < 0x1000 - step) {
        r = 0;
        v = FLD16(obj, 0x12) - step;
    } else {
        r = 1;
        v = FLD16(obj, 0x12) + t - 0x1000;
    }
    FLD16(obj, 0x12) = v & 0xFFF;
    return r;
}

// 0x800C1F28
/* Chooses the next node for an object walking on a path graph: looks at the neighbours of its node (byte 0x55 of the object;
 * their step numbers are the low 7 bits of byte 0xF) and, for mode 1, picks the neighbour with the lowest step number when it
 * is below the own number and below that of the extra link (byte 0xE, resolved through FindExtraLinkTarget), for mode 0 the one with
 * the highest number; when the extra link wins instead, its node is returned and *out gets the direction of the node edge
 * (ClassifyEdgeColumn). Returns the chosen node number or 0xFF (also for a mode above 1 or an object outside a graph cell). */
u8 ChooseNextNode(void *obj, s16 *out, u8 mode)
{
    u8 minStep = 0xFF, minNode = 0xFF, maxStep = 0, maxNode = 0xFF, eStep = 0xFF, res = 0xFF;
    u8 list[4];
    u8 n = 0, k, cur;
    PathGraph *g;
    PathNode *node;
    PathGraph *g2;
    PathNode *n2;
    u32 cell;
    u8 *links;

    if (mode >= 2) {
        return 0xFF;
    }
    *out = 0;
    cell = ((u32 *)OverlayLoadArea)[(s16)FLD16(obj, 0x60)] & 0xF;
    if (cell == 0xF) {
        return 0xFF;
    }
    g = (PathGraph *)MAP_OBJ(cell);
    node = g->nodes + FLD8(obj, 0x55);
    cur = node->b0F & 0x7F;
    links = node->link;
    for (k = 0; k < 4; k++) {
        if (links[k] < 0xFF) {
            list[n] = k;
            n++;
        }
    }
    for (k = 0; k < n; k++) {
        u8 nb = links[list[k]];
        u8 step = g->nodes[nb].b0F & 0x7F;

        if (step < minStep) {
            minStep = step;
            minNode = nb;
        }
        if (maxStep < step) {
            maxStep = step;
            maxNode = nb;
        }
    }
    if (node->b0E < 0xFF) {
        FindExtraLinkTarget(FLD8(obj, 0x55), g, &g2, &n2);
        eStep = n2->b0F & 0x7F;
    }
    if (mode == 1) {
        if (minStep < cur && minStep < eStep) {
            return minNode;
        }
        if (eStep < cur) {
            res = node->b0E;
            *out = ClassifyEdgeColumn((s32 *)node);
        }
    } else {
        if (eStep == 0xFF) {
            eStep = 0;
        }
        if (cur < maxStep && eStep < maxStep) {
            return maxNode;
        }
        if (cur < eStep) {
            res = node->b0E;
            *out = ClassifyEdgeColumn((s32 *)node);
        }
    }
    return res;
}

// 0x800C2204
/* Picks a random neighbour of the object's node on its path graph (the four links and the extra link 0xE when they are
 * not 0xFF; when `noBack` is set the node the object came from, byte 0x54, is left out). The extra link also stores the
 * direction of the node edge (ClassifyEdgeColumn) into *out. Returns the node number or 0xFF. */
u8 PickRandomNeighbourNode(void *obj, u16 noBack, s16 *out)
{
    PathGraph *g;
    PathNode *node;
    u8 list[5];
    u8 n = 0, k;
    u8 prev = FLD8(obj, 0x54);
    u32 cell = ((u32 *)OverlayLoadArea)[(s16)FLD16(obj, 0x60)] & 0xF;
    u8 pick;

    if (cell == 0xF) {
        return 0xFF;
    }
    g = (PathGraph *)MAP_OBJ(cell);
    node = g->nodes + FLD8(obj, 0x55);
    *out = 0;
    for (k = 0; k < 4; k++) {
        if (node->link[k] < 0xFF && (noBack == 0 || node->link[k] != prev)) {
            list[n] = k;
            n++;
        }
    }
    if (node->b0E < 0xFF && (noBack == 0 || node->b0E != prev)) {
        list[n] = 4;
        n++;
    }
    if (n == 0) {
        return 0xFF;
    }
    pick = list[(u16)GetRandomNumber() % n];
    if (pick < 4) {
        return node->link[pick];
    }
    if (pick == 4) {
        *out = ClassifyEdgeColumn((s32 *)node);
        return node->b0E;
    }
    return 0xFF;
}

// 0x800C24F8
/* Offset (in position units) from the middle of cell `b` to the neighbouring cell `a`: *x is -0x8000 / 0x8000 for the cell
 * left / right of it, *z is 0x8000 / -0x8000 for the cell 0x80 indices after / before it, 0 for the same cell; any other
 * pair leaves both outputs untouched. */
void GetNeighbourCellOffset(s32 *x, s32 *z, s16 a, s16 b)
{
    if (a == b) {
        *x = 0;
        *z = 0;
    } else if (a == b - 1) {
        *x = -0x8000;
        *z = 0;
    } else if (a == b + 1) {
        *x = 0x8000;
        *z = 0;
    } else if (a == b - 0x80) {
        *x = 0;
        *z = 0x8000;
    } else if (a == b + 0x80) {
        *x = 0;
        *z = -0x8000;
    }
}

// 0x800C256C
/* Squared distance from the object's position (inside its cell) to the node `idx` of the path graph of the object `other`
 * (when that stands in another cell, the node is moved by the cell offset from GetNeighbourCellOffset). *outA / *outB receive the
 * x / z difference; returns the sum of their squares, or 0 for the screen kinds 0, 0x10, 0x11 and a cell without a graph. */
int GetSquaredDistanceToNode(void *obj, u8 idx, s16 *outA, s16 *outB, void *other)
{
    PathGraph *g = (PathGraph *)FLDP(obj, 0x2C);
    s32 dx, dz;
    PathNode *node;
    s32 a, b;

    if ((s16)FLD16(other, 0x60) == g->cell) {
        dx = 0;
        dz = 0;
        node = g->nodes + idx;
    } else {
        u32 cell;

        if (CurrentLevelNumber[0] == 0) {
            return 0;
        }
        if ((u8)(CurrentLevelNumber[0] - 0x10) < 2) {
            return 0;
        }
        cell = ((u32 *)OverlayLoadArea)[(s16)FLD16(other, 0x60)] & 0xF;
        if (cell == 0xF) {
            return 0;
        }
        node = ((PathGraph *)MAP_OBJ(cell))->nodes + idx;
        GetNeighbourCellOffset(&dx, &dz, g->cell, (s16)FLD16(other, 0x60));
    }
    a = *(s32 *)node + dx - (*(s32 *)obj % 0x8000);
    b = *((s32 *)node + 1) + dz - (((s32 *)obj)[2] % 0x8000);
    *outA = a;
    *outB = b;
    return (s16)a * (s16)a + (s16)b * (s16)b;
}

// 0x800C26F0
/* Returns byte 1 of the 8 byte map block record under the position (words 0 and 2) of the object. */
u32 GetBlockRecordByte1(void *obj)
{
    return GetObjectRecordAtPos(((s32 *)obj)[0], ((s32 *)obj)[2])[1];
}

// 0x800C2720
/* Hit reaction of an enemy: the object of `slot` is hit by `src` (a file slot of the attacker, or 0 for a plain push away
 * from the position `from`, an Actor) with the strength `power`. It stores the hit position (words 0x6C..), the reaction
 * animation (halfword 0x84: -1 when IsSlotEnemyType37 reports 1, else `anim`) and the knock-back speed (halfwords 0x7C / 0x7E /
 * 0x80). Without `src` the speed points away from `from` (scaled by the strength); with an attacker of class 5 (flags high
 * byte) that is already in a hit (IsEnemyType21Or22) the speed is cleared and the animation is 0xE5; class 1 knocks it back
 * from the attacker (or plays a random animation 7..11 when CountRepeatedMoves is 4 or more); class 9 uses the attacker's
 * rotation and shrinks the speed below 0x80 (animation 0xE5, bit 0x1000); other attackers use the velocity of `from`.
 * At the end a strong hit (power at least halfword 0x18 of the kind) on a dying enemy sets bit 0x400000. */
void EnemyHitReaction(Actor *from, FileSlot *slot, FileSlot *src, int anim, u16 power)
{
    u8 *obj = (u8 *)slot->request;
    u8 *data = FLDP(obj, 0x34);
    Vec3 v;
    s16 vel[3];
    s16 rot[3];
    s16 out[3];
    s32 k;
    s32 scale;
    u32 cls;
    u32 w;

    if ((u16)IsSlotEnemyType37(slot) == 1) {
        FLD16(obj, 0x84) = 0xFFFF;
    } else {
        FLD16(obj, 0x84) = anim;
    }
    if (src == 0) {
        FLD32(obj, 0x6C) = 0;
        FLD32(obj, 0x70) = 0;
        FLD32(obj, 0x74) = 0;
    }
    if (from == 0) {
        return;
    }
    FLD32(obj, 0x6C) = from->x;
    FLD32(obj, 0x70) = from->y;
    FLD32(obj, 0x74) = from->z;
    if (src == 0) {
        GetDistance3DExact((const Vec3 *)from, obj, (int)&v);
        NormalizeAndClampVector(&v);
        k = (u16)(power / 10) + 3;
        if (k < 2) {
            k = 2;
        }
        if (k >= 4) {
            k = 3;
        }
        scale = (k << 9) / 20;
        FLD16(obj, 0x7C) = (-v.x * scale) / 4096;
        FLD16(obj, 0x7E) = (-v.y * scale) / 4096;
        FLD16(obj, 0x80) = (-v.z * scale) / 4096;
        return;
    }
    cls = src->flags & 0xFF00;
    if (cls == 0x500 && (u16)IsEnemyType21Or22(slot) == 1) {
        FLD16(obj, 0x84) = 0xE5;
        FLD16(obj, 0x7C) = 0;
        FLD16(obj, 0x7E) = 0;
        FLD16(obj, 0x80) = 0;
        FLD16(obj, 0xB8) = 0x258;
        return;
    }
    if (cls == 0x100) {
        if ((s8)CountRepeatedMoves() >= 4) {
            FLD16(obj, 0x84) = GetKindRecordHalfword((u8)((u16)GetRandomNumber() % 5 + 7), data[0x1A]);
            FLD16(obj, 0x7C) = 0;
            FLD16(obj, 0x80) = 0;
            return;
        }
        GetDistance3DExact((const Vec3 *)src->request, obj, (int)&v);
        NormalizeAndClampVector(&v);
        k = (u16)(power / 5);
        if (k < 2) {
            k = 2;
        }
        if (k >= 6) {
            k = 5;
        }
        scale = (k << 9) / 20;
        FLD16(obj, 0x7C) = (-v.x * scale) / 4096;
        FLD16(obj, 0x80) = (-v.z * scale) / 4096;
        return;
    }
    if (cls == 0x900) {
        u8 *so = (u8 *)src->request;

        rot[0] = 0;
        rot[1] = FLD16(so, 0x12) & 0xFFF;
        rot[2] = 0;
        RotateVectorByAngles(rot, (const s16 *)(so + 0x18), out);
        FLD16(obj, 0x7E) = 0x32;
        FLD16(obj, 0x7C) = out[0] >> 1;
        FLD16(obj, 0x80) = out[2] >> 1;
        while (!(ABS_((s16)FLD16(obj, 0x7C)) <= 0x80 && ABS_((s16)FLD16(obj, 0x80)) <= 0x80)) {
            FLD16(obj, 0x7C) = ((s16)FLD16(obj, 0x7C) * 20) / 32;
            FLD16(obj, 0x80) = ((s16)FLD16(obj, 0x80) * 20) / 32;
        }
        FLD16(obj, 0x84) = 0xE5;
        FLD32(obj, 0x58) |= 0x1000;
        return;
    }
    w = FLD32(obj, 0x58) | 0x10000000;
    FLD32(obj, 0x58) = w;
    if (w & 0x4000000) {
        FLD32(obj, 0x58) = w & 0xFBFFFFFF;
        InitRingEntries(EnemyRecordTable + FLD16(data, 0x1A) * 210);
    }
    if (FLD32(obj, 0x58) & 0x2000000) {
        CreateEffectEmitter(from, 0x50);
        FLD16(obj, 0x84) = 0xFFFF;
    }
    vel[1] = from->f1A;
    vel[0] = from->f18;
    vel[2] = from->f1C;
    while (!(ABS_(vel[0]) <= 0x80 && ABS_(vel[2]) <= 0x80)) {
        vel[0] = (vel[0] * 24) / 32;
        vel[2] = (vel[2] * 24) / 32;
    }
    {
        s16 in[3];

        in[0] = vel[0];
        in[1] = 0;
        in[2] = vel[2];
        rot[0] = 0;
        rot[2] = 0;
        rot[1] = (-FLD16(obj, 0x12)) & 0xFFF;
        RotateVectorByAngles(rot, in, out);
    }
    FLD16(obj, 0x7E) = 0x64;
    FLD16(obj, 0x7C) = out[0];
    FLD16(obj, 0x80) = out[2];
    if ((s16)anim == 0xED) {
        FLD16(obj, 0x7C) = 0;
        FLD16(obj, 0x7E) = 0;
        FLD16(obj, 0x80) = 0;
    }
    if (!(power < FLD16(data, 0x18))) {
        if ((u16)IsEnemyRecordMarkNot27(slot) == 1 && (u16)IsBossType(obj) == 0) {
            FLD32(obj, 0x58) |= 0x400000;
        }
    }
}

// 0x800C2D54
/* Distance between two 3D points (square root of the sum of squares of the differences); when `c` is not 0 it is the
 * address of a vector that receives the three differences. */
int GetDistance3DExact(const Vec3 *a, const void *obj, int c)
{
    const Vec3 *b = (const Vec3 *)obj;
    s32 *out = (s32 *)c;
    s32 dx = a->x - b->x;
    s32 dy;
    s32 dz;

    if (out != 0) {
        out[0] = dx;
    }
    dy = a->y - b->y;
    if (out != 0) {
        out[1] = dy;
    }
    dz = a->z - b->z;
    if (out != 0) {
        out[2] = dz;
    }
    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

// 0x800C2DD0
/* Distance on the ground plane between two points (x and z); `out` (when not 0) receives (dx, 0, dz). */
int GetGroundDistance(const Vec3 *a, const Vec3 *b, Vec3 *out)
{
    s32 dx = a->x - b->x;
    s32 dz;

    if (out != 0) {
        out->x = dx;
        out->y = 0;
    }
    dz = a->z - b->z;
    if (out != 0) {
        out->z = dz;
    }
    return SquareRoot0(dx * dx + dz * dz);
}

// 0x800C2E30
/* Ground distance between two points computed on values shifted down by 7 bits, scaled back up (no overflow for far points). */
int GetGroundDistanceShifted(const void *a, const void *b)
{
    s32 dx = (((const s32 *)a)[0] - ((const s32 *)b)[0]) >> 7;
    s32 dz = (((const s32 *)a)[2] - ((const s32 *)b)[2]) >> 7;

    return SquareRoot0(dx * dx + dz * dz) << 7;
}

// 0x800C2E84
/* Returns 1 when the position is within 0xA00 units of a cell edge in x or z (the position inside the 0x8000 cell is folded
 * at the middle), otherwise 0. */
int IsNearCellEdge(const s32 *p)
{
    s32 v = p[0] & 0x7FFF;

    if (v > 0x4000) {
        v = 0x8000 - v;
    }
    if (v < 0xA00) {
        return 1;
    }
    v = p[2] & 0x7FFF;
    if (v > 0x4000) {
        v = 0x8000 - v;
    }
    return v < 0xA00;
}

// 0x800C2EDC
/* Cosine (ONE = 1.0) between the facing direction of `a` (rotation angles at 0x10, applied to the vector (0, 0, ONE)) and the
 * direction from `a` to `b`. */
int GetFacingCosine(const s32 *a, const s32 *b)
{
    s16 fwd[3];
    Matrix m;
    Vec3 d;
    Vec3 f;

    fwd[0] = 0;
    fwd[1] = 0;
    fwd[2] = ONE;
    BuildRotationMatrix((const u8 *)a + 0x10, &m);
    ApplyMatrix(&m, fwd, &f);
    d.x = b[0] - a[0];
    d.y = b[1] - a[1];
    d.z = b[2] - a[2];
    NormalizeAndClampVector(&d);
    NormalizeAndClampVector(&f);
    return (d.x * f.x + d.y * f.y + d.z * f.z) >> 12;
}

// 0x800C2FD8
/* Angle (0..0xFFF) from the halfword at 0x12 of the object to the direction GetDirectionAngleXZ gives for it. */
u32 GetAngleToTarget(void *obj, const void *pos)
{
    return (GetDirectionAngleXZ2(obj, pos) - FLD16(obj, 0x12)) & 0xFFF;
}

// 0x800C3010
/* Returns 1 when `limit` is below the cosine GetFacingCosine of the two points. */
int IsFacingWithinLimit(const s32 *a, const s32 *b, int limit)
{
    return limit < GetFacingCosine(a, b);
}

// 0x800C303C
/* Picks a random value from a weighted table of the enemy record of the object (`id` 0x1D..0x28 selects one of 12 sub tables
 * of the 210 byte record of EnemyRecordTable indexed by the halfword at 0x1A of the object's data): the random number 1..255 is
 * looked up in the cumulative thresholds (byte pairs value / limit) for mode 0, mode 1 takes the first value. Clears byte
 * 0x64 of the object and sets the state of the slot to 0x29 (mode 1) or 0x1C. Returns the value, or 0xFF for another id. */
u32 PickWeightedValue(FileSlot *s, s16 id, u16 mode)
{
    u8 *obj = (u8 *)s->request;
    u8 *rec;
    u32 r;
    u8 k;
    u32 off;

    switch ((u32)(s16)(id - 0x1D)) {
    case 0: off = 0x4; break;
    case 1: off = 0xC; break;
    case 2: off = 0x1E; break;
    case 3: off = 0x2E; break;
    case 4: off = 0x3E; break;
    case 5: off = 0x4C; break;
    case 6: off = 0x58; break;
    case 7: off = 0x60; break;
    case 8: off = 0x6C; break;
    case 9: off = 0x78; break;
    case 10: off = 0x7E; break;
    case 11: off = 0x84; break;
    default:
        return 0xFF;
    }
    rec = EnemyRecordTable + FLD16(FLDP(obj, 0x34), 0x1A) * 210 + off;
    r = (u16)GetRandomNumber() % 255 + 1;
    obj[0x64] = 0;
    if (mode == 1) {
        s->state = 0x29;
        return rec[0];
    }
    s->state = 0x1C;
    k = 0;
    while (rec[1 + k * 2] < r) {
        k++;
    }
    return rec[k * 2];
}

// 0x800C33A4
/* Stores `val` as the step number (byte 0xF) of node `idx` when it exists in the graph. */
void SetNodeStepNumber(u8 idx, u8 val, PathGraph *g)
{
    if (idx < g->count) {
        g->nodes[idx].b0F = val;
    }
}

// 0x800C33D0
/* Returns 1 when the node already has a step number (byte 0xF below 0xFF). */
u32 HasStepNumber(const PathNode *n)
{
    return n->b0F < 0xFF;
}

// 0x800C33DC
/* Numbers the nodes of the graph recursively from node `id`: every unnumbered node gets the depth `depth` as its step
 * number and its four links are followed with depth + 1 (the fourth call repeats link 2, as the original does); stops at
 * depth 0x14 and at node 0xFF. */
void NumberGraphNodes(u8 id, u8 depth, PathGraph *g)
{
    PathNode *n;
    u8 next;

    if (depth == 0x14) {
        return;
    }
    n = g->nodes + id;
    if (id == 0xFF) {
        return;
    }
    if ((u8)HasStepNumber(n) != 0) {
        return;
    }
    SetNodeStepNumber(id, depth, g);
    next = depth + 1;
    NumberGraphNodes(n->link[0], next, g);
    NumberGraphNodes(n->link[1], next, g);
    NumberGraphNodes(n->link[2], next, g);
    NumberGraphNodes(n->link[2], next, g);
}

// 0x800C34B4
/* Moves the walker to the node `node` of the cell `cell`: the old node (byte 0x55) becomes the previous one (0x54), the
 * new node goes to byte 0x55, the cell to halfword 0x60, and halfword 0xB6 is set to 0x8C. */
void MoveWalkerToNode(void *obj, s16 cell, u8 node)
{
    u8 old = FLD8(obj, 0x55);

    FLD8(obj, 0x55) = node;
    FLD16(obj, 0x60) = cell;
    FLD16(obj, 0xB6) = 0x8C;
    FLD8(obj, 0x54) = old;
}

// 0x800C34D0
/* Clears the walker's nodes (bytes 0x54 / 0x55 = 0xFF) and its cell (halfword 0x60). */
void ClearWalkerNodes(void *obj)
{
    FLD8(obj, 0x54) = 0xFF;
    FLD8(obj, 0x55) = 0xFF;
    FLD16(obj, 0x60) = 0;
}

// 0x800C34E4
/* Finds where the extra link (byte 0xE) of node `idx` leads: the node lies in the neighbouring cell on the side where the
 * node touches the cell border (x column 0 / 0x3F, z row 0 / 0x3F). *outGraph / *outNode receive the graph and the node
 * there; returns 1 (left), 0 (right), 2 (top), 3 (bottom) or 4 (no border). Stops with an assert when the cell does not exist. */
int FindExtraLinkTarget(u32 idx, PathGraph *g, PathGraph **outGraph, PathNode **outNode)
{
    PathNode *node = g->nodes + (u8)idx;
    int dir = 0;
    int dc;
    u32 cell;
    PathGraph *g2;
    int col = ((s32 *)node)[0] / 512;

    if (col == 0) {
        dir = 1;
        dc = -1;
    } else if (col == 0x3F) {
        dc = 1;
    } else {
        int row = ((s32 *)node)[1] / 512;

        if (row == 0) {
            dir = 2;
            dc = -0x80;
        } else {
            dir = 4;
            if (row == 0x3F) {
                dir = 3;
                dc = 0x80;
            } else {
                dc = 0;
            }
        }
    }
    cell = ((u32 *)OverlayLoadArea)[(s16)(dc + g->cell)] & 0xF;
    if (cell == 0xF) {
        CORE_FAIL(EnemySourceName, 0x1318);
    }
    g2 = (PathGraph *)MAP_OBJ(cell);
    *outGraph = g2;
    *outNode = g2->nodes + g->nodes[(u8)idx].b0E;
    return dir;
}

// 0x800C3688
/* Rebuilds the node numbering of the scene's path graph: when the graph changed, resets the cached one (ResetPathGraph,
 * LastNumberedGraph) and rebuilds it (RebuildGraphList); then numbers it from the node the scene object stands on (StepNodeMarking)
 * and runs MarkNeighbourNodes for each of the GraphCount graphs of GraphList. Returns 0. */
int RebuildNodeNumbering(void)
{
    u8 *scene = (u8 *)CurrentScene[0]->field38;
    PathGraph *g = (PathGraph *)FLDP(scene, 0x2C);
    u32 start;
    u8 i;

    if (g == 0) {
        return 0;
    }
    start = GetBlockRecordByte1(scene);
    if ((u8)start == 0xFF) {
        start = 0;
    }
    if (LastNumberedGraph != g) {
        ResetPathGraph(g);
        LastNumberedGraph = g;
        RebuildGraphList(g);
    }
    StepNodeMarking(g, (u8)start);
    for (i = 0; i < GraphCount; i++) {
        MarkNeighbourNodes((PathGraph *)GraphList[i]);
    }
    return 0;
}

// 0x800C3780
/* Enemy state function "walk along the path" (`mode` 0 or 1 selects the animation of the kind, `dirIn` the side of the
 * object's heading flags the step must come from): the first call (byte 0x64 is 0) takes the animation from GetKindRecordHalfword
 * into halfword 0x5E; once the object is flagged done (bit 0x100 of word 0x58) it returns 0x1B. Otherwise it puts the object
 * on its path node when it has none, picks the next node (ChooseNextNode), and when the node is far (squared distance above
 * 0x10000) turns towards it (TurnObjectTowards) or else moves on to the next node (MoveWalkerToNode). Returns 0x1C (go on),
 * 0x1B (finished) or 0x29 (no way on). */
int WalkAlongPathState(void *obj, u8 dirIn, u8 mode)
{
    s16 dx, dz;
    s16 stepOut;
    s16 ang;
    u32 cell;
    u32 cur;
    u8 dir;
    u8 n;
    int d;
    PathGraph *g;
    struct {
        s32 x, y, z;
    } p;

    if (mode >= 2) {
        CORE_FAIL(EnemySourceName, 0x145E);
    }
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        if (mode == 0) {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(0, FLD8(FLDP(obj, 0x34), 0x1A));
        } else if (mode == 1) {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(1, FLD8(FLDP(obj, 0x34), 0x1A));
            FLD32(obj, 0x58) |= 0x8000;
        }
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    if (FLD8(obj, 0x55) == 0xFF) {
        MoveWalkerToNode(obj, ((PathGraph *)FLDP(obj, 0x2C))->cell, GetBlockRecordByte1(obj));
    }
    cur = (FLD32(obj, 0x58) & 0xB0) >> 5;
    if (cur == dirIn) {
        return 0x29;
    }
    dir = !(cur < dirIn);
    d = GetSquaredDistanceToNode(obj, FLD8(obj, 0x55), &dx, &dz, obj);
    if ((u32)d > 0x10000) {
        p.x = ((s32 *)obj)[0] + dx;
        p.z = ((s32 *)obj)[2] + dz;
        p.y = ((s32 *)obj)[1];
        ang = GetAngleToTarget(obj, &p);
        if ((u32)(ang - 0xBB) >= 0xE8B) {
            return 0x1C;
        }
        TurnObjectTowards((int)obj, ang, (s16)FLD16(obj, 0x4A));
        FLD32(obj, 0x58) |= 0x800;
        return 0x1C;
    }
    cell = ((u32 *)OverlayLoadArea)[(s16)FLD16(obj, 0x60)] & 0xF;
    if (cell == 0xF) {
        CORE_FAIL(EnemySourceName, 0x14B2);
    }
    g = (PathGraph *)MAP_OBJ(cell);
    n = ChooseNextNode(obj, &stepOut, dir);
    if (FLD8(obj, 0x55) == n && stepOut == 0) {
        return 0x29;
    }
    if (n == 0xFF) {
        return 0x29;
    }
    MoveWalkerToNode(obj, g->cell + (u16)stepOut, n);
    return 0x1C;
}

// 0x800C3A48
/* Enemy state function: on the first call (byte 0x64 is 0) takes the animation `anim` of the kind (GetKindRecordHalfword) into
 * halfword 0x5E and returns 0x1C; afterwards returns 0x1B once bit 0x100 of word 0x58 is set, else 0x1C. */
int PlayAnimationState(void *obj, u8 anim, u16 unused)
{
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(anim, FLD8(FLDP(obj, 0x34), 0x1A));
        return 0x1C;
    }
    if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    return 0x1C;
}

// 0x800C3AB0
/* Enemy state function: on the first call stores `anim` as halfword 0x5E (and sets bit 0x8000 of word 0x58 when `flag`
 * is not 0); afterwards returns 0x1B once bit 0x100 of word 0x58 is set. Returns 0x1C while going on. */
int PlayAnimationOnceState(void *obj, s16 anim, u16 flag)
{
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = anim;
        if (flag != 0) {
            FLD32(obj, 0x58) |= 0x8000;
        }
        return 0x1C;
    }
    if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    return 0x1C;
}

// 0x800C3B08
/* Like PlayAnimationOnceState, but the first call also sets bits 0x300 of word 0x58 (0x8300 with `flag`). */
int PlayAnimationOnceStateAlt(void *obj, s16 anim, u16 flag)
{
    if (FLD8(obj, 0x64) == 0) {
        u32 w = FLD32(obj, 0x58);

        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = anim;
        FLD32(obj, 0x58) = w | 0x300;
        if (flag != 0) {
            FLD32(obj, 0x58) = w | 0x8300;
        }
        return 0x1C;
    }
    if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    return 0x1C;
}

// 0x800C3B64
/* Enemy state function (mislabelled SpuGetNoiseClock by Ghidra): plays animation 4 (PlayAnimationState) and, while that goes on
 * and word 0x58 bit 0x2000 is clear, turns the object towards halfword 0x50 by the step in halfword 0x4A. Returns the
 * state result. */
s16 EnemyTurnState(void *obj)
{
    int r = PlayAnimationState(obj, 4, 0);

    if ((s16)r == 0x1C && !(FLD32(obj, 0x58) & 0x2000)) {
        TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    }
    return r;
}

// 0x800C3BE0
/* Enemy state function: plays animation 5 (PlayAnimationState) and, while that goes on, turns the object towards halfword 0x50. */
s16 EnemyTurnAnim5State(void *obj)
{
    s16 r = PlayAnimationState(obj, 5, 0);

    if (r == 0x1C) {
        TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    }
    return r;
}

// 0x800C3C40
/* Enemy state function: plays animation 6 (PlayAnimationState) and, while that goes on, turns the object towards halfword 0x50. */
s16 EnemyTurnAnim6State(void *obj)
{
    s16 r = PlayAnimationState(obj, 6, 0);

    if (r == 0x1C) {
        TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    }
    return r;
}

// 0x800C3CA0
/* Enemy state function "wander": like WalkAlongPathState for the animation 0xE2, but when the object has a wander flag
 * (halfword 0x90) or is close to its node it picks a random neighbour node (PickRandomNeighbourNode, not going back) and moves
 * there; otherwise it turns towards the far node. Returns 0x1C (go on), 0x1B (finished) or 0x29 (no node). */
int WanderState(void *obj)
{
    s16 dx, dz;
    u16 stepOut;
    s16 ang;
    u32 cell;
    u8 n;
    u8 r;
    int d;
    PathGraph *g;
    struct {
        s32 x, y, z;
    } p;

    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = 0xE2;
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    r = GetBlockRecordByte1(obj);
    if (r == 0xFF) {
        return 0x29;
    }
    if (FLD8(obj, 0x55) == 0xFF) {
        MoveWalkerToNode(obj, ((PathGraph *)FLDP(obj, 0x2C))->cell, r);
    }
    if (FLD16(obj, 0x90) == 0) {
        d = GetSquaredDistanceToNode(obj, FLD8(obj, 0x55), &dx, &dz, obj);
        if ((u32)d > 0x10000) {
            p.x = ((s32 *)obj)[0] + dx;
            p.z = ((s32 *)obj)[2] + dz;
            p.y = ((s32 *)obj)[1];
            ang = GetAngleToTarget(obj, &p);
            if ((u32)(ang - 0xBB) >= 0xE8B) {
                return 0x1C;
            }
            TurnObjectTowards((int)obj, ang, (s16)FLD16(obj, 0x4A));
            FLD32(obj, 0x58) |= 0x800;
            return 0x1C;
        }
        cell = ((u32 *)OverlayLoadArea)[(s16)FLD16(obj, 0x60)] & 0xF;
        if (cell == 0xF) {
            CORE_FAIL(EnemySourceName, 0x1613);
        }
    } else {
        cell = ((u32 *)OverlayLoadArea)[(s16)FLD16(obj, 0x60)] & 0xF;
        if (cell == 0xF) {
            CORE_FAIL(EnemySourceName, 0x15F0);
        }
    }
    g = (PathGraph *)MAP_OBJ(cell);
    n = PickRandomNeighbourNode(obj, 1, (s16 *)&stepOut);
    MoveWalkerToNode(obj, g->cell + stepOut, n);
    return 0x1C;
}

// 0x800C3EFC
/* Enemy state function: the first call takes the animation 4 of the kind (GetKindRecordHalfword) into halfword 0x5E; afterwards it
 * turns the object towards halfword 0x50 and returns 0x1B once that is done (or bit 0x100 of word 0x58 is set), else 0x1C. */
int EnemyAnim4State(void *obj)
{
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(4, FLD8(FLDP(obj, 0x34), 0x1A));
        return 0x1C;
    }
    if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    if ((u16)TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A)) != 0) {
        return 0x1B;
    }
    return 0x1C;
}

// 0x800C3F84
/* State function wrapper: WalkAlongPathState with the arguments (0, 0). */
s16 WalkPathSide0Mode0State(void *obj)
{
    return WalkAlongPathState(obj, 0, 0);
}

// 0x800C3FAC
/* State function wrapper: WalkAlongPathState with the arguments (1, 0). */
s16 WalkPathSide1Mode0State(void *obj)
{
    return WalkAlongPathState(obj, 1, 0);
}

// 0x800C3FD4
/* State function wrapper: WalkAlongPathState with the arguments (2, 0). */
s16 WalkPathSide2Mode0State(void *obj)
{
    return WalkAlongPathState(obj, 2, 0);
}

// 0x800C3FFC
/* State function wrapper: WalkAlongPathState with the arguments (3, 0). */
s16 WalkPathSide3Mode0State(void *obj)
{
    return WalkAlongPathState(obj, 3, 0);
}

// 0x800C4024
/* State function wrapper: WalkAlongPathState with the arguments (0, 1). */
s16 WalkPathSide0Mode1State(void *obj)
{
    return WalkAlongPathState(obj, 0, 1);
}

// 0x800C404C
/* State function wrapper: WalkAlongPathState with the arguments (1, 1). */
s16 WalkPathSide1Mode1State(void *obj)
{
    return WalkAlongPathState(obj, 1, 1);
}

// 0x800C4074
/* State function wrapper: WalkAlongPathState with the arguments (2, 1). */
s16 WalkPathSide2Mode1State(void *obj)
{
    return WalkAlongPathState(obj, 2, 1);
}

// 0x800C409C
/* State function wrapper: WalkAlongPathState with the arguments (3, 1). */
s16 WalkPathSide3Mode1State(void *obj)
{
    return WalkAlongPathState(obj, 3, 1);
}

// 0x800C40C4
/* Enemy state function "attack on sight": returns 0x29 while the player is busy (GetVehicleMode not 0, or bit 0x20 of
 * D_800D29BC set); on the first call (byte 0x64 is 0) it needs byte 0x65 clear and the object close enough to its target
 * (word 0x4C against the table D_800D15D8 entry of GetEnemyRecordValue plus 0x200), then takes the animation 0x17 (GetKindRecordHalfword)
 * and sets bit 0x8000 of word 0x58; afterwards returns 0x1B once bit 0x100 is set. Otherwise turns the object towards
 * halfword 0x50 and returns 0x1C. */
int AttackOnSightState(void *obj)
{
    u8 *data = FLDP(obj, 0x34);
    u32 idx;

    if (GetVehicleModeOf(obj) != 0) {
        return 0x29;
    }
    if (D_800D29BC & 0x20) {
        return 0x29;
    }
    if (FLD8(obj, 0x64) == 0) {
        if (FLD8(obj, 0x65) != 0) {
            return 0x29;
        }
        idx = GetEnemyRecordValue(obj);
        if ((u16)idx >= 0x18) {
            idx = idx - 2;
        }
        idx = (u16)idx;
        if ((s32)FLD32(obj, 0x4C) < *(u16 *)(D_800D15D8 + idx * 40) + 0x200) {
            return 0x29;
        }
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(0x17, data[0x1A]);
        FLD32(obj, 0x58) |= 0x8000;
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return 0x1C;
}

// 0x800C41EC
/* Enemy state function "attack animation `anim`": returns 0x29 while the player is busy (GetVehicleMode not 0, or bit 0x20
 * of D_800D29BC set); hands over to EnemyTurnAnim6State when HasZeroKindLimit reports 1 for the scene and to WalkToPlayerAnim1State when the
 * object is far (word 0x4C above 0x300); otherwise the first call takes the animation `anim` (GetKindRecordHalfword), sometimes
 * (random & 0x3F above 0x10) starts the effect 0xB (PlaySoundFromSource), and sets bit 0x8000 of word 0x58; later calls return 0x1B once
 * bit 0x100 is set. The object is turned towards halfword 0x50; returns 0x1C while going on. */
int AttackAnimationState(void *obj, u8 anim)
{
    u8 *data = FLDP(obj, 0x34);

    if (GetVehicleModeOf(obj) != 0) {
        return 0x29;
    }
    if (D_800D29BC & 0x20) {
        return 0x29;
    }
    if ((u16)HasZeroKindLimit((FileSlot *)CurrentScene[0]) == 1) {
        return (s16)EnemyTurnAnim6State(obj);
    }
    if ((s32)FLD32(obj, 0x4C) > 0x300) {
        return (s16)WalkToPlayerAnim1State(obj);
    }
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(anim, data[0x1A]);
        if ((GetRandomNumber() & 0x3F) >= 0x11) {
            PlaySoundFromSource(obj, 0xB);
        }
        FLD32(obj, 0x58) |= 0x8000;
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return 0x1C;
}

// 0x800C432C
/* State function wrapper: AttackAnimationState with the animation 7. */
s16 AttackAnim07State(void *obj)
{
    return AttackAnimationState(obj, 7);
}

// 0x800C4350
/* State function wrapper: AttackAnimationState with the animation 8. */
s16 AttackAnim08State(void *obj)
{
    return AttackAnimationState(obj, 8);
}

// 0x800C4374
/* State function wrapper: AttackAnimationState with the animation 9. */
s16 AttackAnim09State(void *obj)
{
    return AttackAnimationState(obj, 9);
}

// 0x800C4398
/* State function wrapper: AttackAnimationState with the animation 0xA. */
s16 AttackAnim0AState(void *obj)
{
    return AttackAnimationState(obj, 0xA);
}

// 0x800C43BC
/* State function wrapper: AttackAnimationState with the animation 0xB. */
s16 AttackAnim0BState(void *obj)
{
    return AttackAnimationState(obj, 0xB);
}

// 0x800C43E0
/* State function wrapper: AttackAnimationState with the animation 0xC. */
s16 AttackAnim0CState(void *obj)
{
    return AttackAnimationState(obj, 0xC);
}

// 0x800C4404
/* State function wrapper: AttackAnimationState with the animation 0xD. */
s16 AttackAnim0DState(void *obj)
{
    return AttackAnimationState(obj, 0xD);
}

// 0x800C4428
/* State function wrapper: AttackAnimationState with the animation 0xE. */
s16 AttackAnim0EState(void *obj)
{
    return AttackAnimationState(obj, 0xE);
}

// 0x800C444C
/* State function wrapper: AttackAnimationState with the animation 0xF. */
s16 AttackAnim0FState(void *obj)
{
    return AttackAnimationState(obj, 0xF);
}

// 0x800C4470
/* State function wrapper: AttackAnimationState with the animation 0x10. */
s16 AttackAnim10State(void *obj)
{
    return AttackAnimationState(obj, 0x10);
}

// 0x800C4494
/* State function wrapper: AttackAnimationState with the animation 0x11. */
s16 AttackAnim11State(void *obj)
{
    return AttackAnimationState(obj, 0x11);
}

// 0x800C44B8
/* State function wrapper: AttackAnimationState with the animation 0x12. */
s16 AttackAnim12State(void *obj)
{
    return AttackAnimationState(obj, 0x12);
}

// 0x800C44DC
/* State function wrapper: AttackAnimationState with the animation 0x13. */
s16 AttackAnim13State(void *obj)
{
    return AttackAnimationState(obj, 0x13);
}

// 0x800C4500
/* State function wrapper: AttackAnimationState with the animation 0x14. */
s16 AttackAnim14State(void *obj)
{
    return AttackAnimationState(obj, 0x14);
}

// 0x800C4524
/* State function wrapper: AttackAnimationState with the animation 0x15. */
s16 AttackAnim15State(void *obj)
{
    return AttackAnimationState(obj, 0x15);
}

// 0x800C4548
/* State function wrapper: AttackAnimationState with the animation 0x16. */
s16 AttackAnim16State(void *obj)
{
    return AttackAnimationState(obj, 0x16);
}

// 0x800C456C
/* Enemy state function "get hit": the first call sets bit 0x10 of word 0x58, takes the animation 0x19 (when EnemyAlertMode is 1,
 * with bit 0x200000) or 0x1A (with bit 0x80000), sets D_800D2110 and the bits 0x300 on the object, then turns it towards
 * halfword 0x50 and returns 0x1C; later calls return 0x1B (clearing bits 0x280000 of word 0x58 and byte 0x56) once bit 0x100
 * is set, else turn and return 0x1C. */
int EnemyGetHitState(void *obj)
{
    u8 *data = FLDP(obj, 0x34);

    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD32(obj, 0x58) |= 0x10;
        if (EnemyAlertMode == 1) {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(0x19, data[0x1A]);
            D_800D2110 = 1;
            FLD32(obj, 0x58) |= 0x200000;
        } else {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(0x1A, data[0x1A]);
            D_800D2110 = 1;
            FLD32(obj, 0x58) |= 0x80000;
        }
        FLD32(obj, 0x58) |= 0x300;
    } else if (FLD32(obj, 0x58) & 0x100) {
        FLD32(obj, 0x58) = FLD32(obj, 0x58) & 0xFFDFFFFF & 0xFFF7FFFF;
        FLD8(obj, 0x56) = 0;
        return 0x1B;
    }
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return 0x1C;
}

// 0x800C468C
/* State function wrapper: the state of EnemyTurnState (animation 4). */
s16 EnemyTurnStateThunk(void *obj)
{
    return EnemyTurnState(obj);
}

// 0x800C46B0
/* Enemy state function "stunned": on the first call lets StartObjectScript start the effect of the kind byte 0xC when the
 * player's object has no word 0x4C and the byte is below 0x80; clears the rotation halfwords 0x20..0x24; returns 2 when
 * flags 0x402000 are set; the first call then takes the animation 0x1D and sets 0x4200, later calls set bit 0x400. A counter
 * (byte 0x56) runs up to 0x1E; at 0x1E IsBossType decides: 1 keeps it waiting (counter back by one, 0x1C), otherwise it
 * returns 2. Returns 0x1C while going on. */
int EnemyStunnedState(void *obj)
{
    u8 *data = FLDP(obj, 0x34);

    if (FLD8(obj, 0x64) == 0) {
        if (FLD32(((u8 *)CurrentScene[0]->field38), 0x4C) == 0) {
            u8 k = data[0xC];

            if (k != 0 && k < 0x80) {
                StartObjectScript(obj, ScriptSlotList, k);
            }
        }
        FLD16(obj, 0x20) = 0;
        FLD16(obj, 0x22) = 0;
        FLD16(obj, 0x24) = 0;
        if (FLD32(obj, 0x58) & 0x402000) {
            return 2;
        }
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(0x1D, data[0x1A]);
        FLD32(obj, 0x58) |= 0x4200;
    } else {
        FLD32(obj, 0x58) |= 0x400;
    }
    FLD8(obj, 0x56) = FLD8(obj, 0x56) + 1;
    if (FLD8(obj, 0x56) != 0x1E) {
        return 0x1C;
    }
    if ((u16)IsBossType(obj) != 1) {
        return 2;
    }
    FLD8(obj, 0x56) = FLD8(obj, 0x56) - 1;
    return 0x1C;
}

// 0x800C47F0
/* Enemy state function "hit reaction": while the kind has no hit points (halfword 0x18 of its data is 0) and IsBossType
 * reports 0 the object dies (byte 0x56 = 2, bit 0x400000, animation 0x1D, returns 0x1B). Clears bits 0x280000 of word 0x58;
 * when bit 0x40000 was set it resets the object (ClearObjectHalfwords, byte 0x57 = 0x3A, byte 0x64 = 0) and returns 0x1C. The first
 * call sets bit 0x10, takes the animation from halfword 0x84 (when it is -1, first formats a debug message and uses 0xE4) and
 * sets 0x300 (not for the kind 0xEE) and 0x8000; later calls return 0x1B once bit 0x100 was set (animation 0xE5 only
 * switches to 0xE0). Returns 0x1C while going on. */
int EnemyHitReactionState(void *obj)
{
    u8 *data = FLDP(obj, 0x34);
    u32 old;
    u32 w;
    char buf[0x68];

    if (FLD16(data, 0x18) == 0 && (u16)IsBossType(obj) == 0) {
        FLD8(obj, 0x56) = 2;
        FLD32(obj, 0x58) |= 0x400000;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(0x1D, data[0x1A]);
        return 0x1B;
    }
    old = FLD32(obj, 0x58);
    w = old & 0xFFDFFFFF & 0xFFF7FFFF;
    FLD32(obj, 0x58) = w;
    if (w & 0x40000) {
        ClearObjectHalfwords(obj);
        FLD8(obj, 0x57) = 0x3A;
        FLD8(obj, 0x64) = 0;
        return 0x1C;
    }
    if (FLD8(obj, 0x64) == 0) {
        FLD32(obj, 0x58) = w | 0x10;
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        if ((s16)FLD16(obj, 0x84) == -1) {
            sprintf(buf, (const char *)D_8008F6CC, FLD16(FLDP(obj, 0x38), 2), FLD16(data, 0x1A), FLD16(data, 0x18));
            FLD16(obj, 0x84) = 0xE4;
        }
        {
            u16 anim = FLD16(obj, 0x84);

            FLD16(obj, 0x84) = 0xFFFF;
            FLD16(obj, 0x5E) = anim;
        }
        if (FLD16(FLDP(obj, 0x38), 2) != 0xEE) {
            FLD32(obj, 0x58) |= 0x300;
        }
        FLD32(obj, 0x58) |= 0x8000;
    } else if (old & 0x100) {
        FLD32(obj, 0x58) = w & 0xFFFDFFFF;
        if ((s16)FLD16(obj, 0x5E) != 0xE5) {
            FLD8(obj, 0x56) = 0;
            FLD32(obj, 0x58) &= ~0x1000;
            return 0x1B;
        }
        FLD16(obj, 0x5E) = 0xE0;
    }
    return 0x1C;
}

// 0x800C49A8
/* State function that finishes at once (returns 0x1B). */
int FinishAtOnceState(void *obj)
{
    return 0x1B;
}

// 0x800C49B0
/* State function that finishes at once (returns 0x1B). */
int FinishAtOnceState2(void *obj)
{
    return 0x1B;
}

// 0x800C49B8
/* State function that finishes at once (returns 0x1B). */
int FinishAtOnceState3(void *obj)
{
    return 0x1B;
}

// 0x800C49C0
/* State function wrapper: PlayAnimationState with the animation 0x1E. */
s16 PlayAnim1EState(void *obj)
{
    return PlayAnimationState(obj, 0x1E, 0);
}

// 0x800C49E8
/* State function wrapper: PlayAnimationState with the animation 0x1F. */
s16 PlayAnim1FState(void *obj)
{
    return PlayAnimationState(obj, 0x1F, 0);
}

// 0x800C4A10
/* State function wrapper: PlayAnimationState with the animation 0x20. */
s16 PlayAnim20State(void *obj)
{
    return PlayAnimationState(obj, 0x20, 0);
}

// 0x800C4A38
/* State function wrapper: PlayAnimationState with the animation 0x21. */
s16 PlayAnim21State(void *obj)
{
    return PlayAnimationState(obj, 0x21, 0);
}

// 0x800C4A60
/* State function wrapper: PlayAnimationState with the animation 0x22. */
s16 PlayAnim22State(void *obj)
{
    return PlayAnimationState(obj, 0x22, 0);
}

// 0x800C4A88
/* State function that finishes at once (returns 0x1B). */
int FinishAtOnceState4(void *obj)
{
    return 0x1B;
}

// 0x800C4A90
/* Enemy state function: plays animation 6 (PlayAnimationState); when that is finished (0x1B) the object starts over (byte 0x64
 * = 0) and keeps going (0x1C). */
s16 PlayAnim6State(void *obj)
{
    s16 r = PlayAnimationState(obj, 6, 0);

    if (r == 0x1B) {
        FLD8(obj, 0x64) = 0;
        return 0x1C;
    }
    return r;
}

// 0x800C4ADC
/* Enemy state function: the first call takes the animation 0x15C; afterwards returns 0x1B once bit 0x100 of word 0x58 is
 * set, else 0x1C. */
int EnemyAnim15CState(void *obj)
{
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = 0x15C;
        return 0x1C;
    }
    if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    return 0x1C;
}

// 0x800C4B20
/* Switches the object to the next state: byte 0x57 = low byte of halfword 0x68; returns halfword 0x66 (the state to go to). */
s16 NextStateFromHalfword68(void *obj)
{
    FLD8(obj, 0x57) = FLD16(obj, 0x68);
    return FLD16(obj, 0x66);
}

// 0x800C4B38
/* Enemy state function "face the player": returns 0x29 when the object is far (word 0x4C at least 0x1A00) or
 * IsEnemyRecordMark39 reports 1; the first call takes the animation 0x1A (through GetKindRecordHalfword when IsObjectType37 reports 1);
 * once bit 0x100 of word 0x58 is set returns 0x1B. Otherwise turns the object towards halfword 0x50 and returns 0x29 when
 * halfword 0x90 is not 0, else 0x1C. */
int FaceThePlayerState(void *obj)
{
    u8 *data = FLDP(obj, 0x34);

    if ((s32)FLD32(obj, 0x4C) >= 0x1A00 || (u16)IsEnemyRecordMark39(obj) == 1) {
        return 0x29;
    }
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        if ((u16)IsObjectType37(obj) == 1) {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(0x1A, data[0x1A]);
        } else {
            FLD16(obj, 0x5E) = 0x1A;
        }
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    if (FLD16(obj, 0x90) != 0) {
        return 0x29;
    }
    return 0x1C;
}

// 0x800C4C2C
/* Enemy state function: the first call picks the animation 0x46 or 0x45 at random (GetRandomNumber & 0xFFF above 0x800),
 * copies word 0x88 to 0x8C and sets bits 0x8300 of word 0x58; afterwards clears bit 8 and returns 0x1B once bit 0x100 is
 * set, else 0x1C. */
int RandomAnimState(void *obj)
{
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = (GetRandomNumber() & 0xFFF) <= 0x800 ? 0x46 : 0x45;
        FLD32(obj, 0x8C) = FLD32(obj, 0x88);
        FLD32(obj, 0x58) |= 0x8300;
        return 0x1C;
    }
    if (FLD32(obj, 0x58) & 0x100) {
        FLD32(obj, 0x58) &= ~8;
        return 0x1B;
    }
    return 0x1C;
}

// 0x800C4CC0
/* Switches the object to the next state: word 0x8C = word 0x88, byte 0x57 = low byte of halfword 0x68, clears bit 8 of
 * word 0x58; returns halfword 0x66. */
s16 NextStateKeepWord88(void *obj)
{
    FLD32(obj, 0x8C) = FLD32(obj, 0x88);
    FLD8(obj, 0x57) = FLD16(obj, 0x68);
    FLD32(obj, 0x58) &= ~8;
    return FLD16(obj, 0x66);
}

// 0x800C4CEC
/* Enemy state function: the first call takes the animation 0x1F and copies word 0x88 to 0x8C; afterwards clears bit 8 of
 * word 0x58 and returns 0x1B once bit 0x100 is set, else 0x1C. */
int EnemyAnim1FState(void *obj)
{
    if (FLD8(obj, 0x64) != 0) {
        if (FLD32(obj, 0x58) & 0x100) {
            FLD32(obj, 0x58) &= ~8;
            return 0x1B;
        }
        return 0x1C;
    }
    FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
    FLD16(obj, 0x5E) = 0x1F;
    FLD32(obj, 0x8C) = FLD32(obj, 0x88);
    return 0x1C;
}

// 0x800C4D40
/* Enemy state function "get hit" (variant of EnemyGetHitState without D_800D2110): the first call sets bit 0x10 of word 0x58,
 * takes the animation 0x1A (EnemyAlertMode is 1) or 0x19 and sets bits 0x300; later calls clear bits 0x280000 and byte 0x56
 * and return 0x1B once bit 0x100 is set. Turns the object towards halfword 0x50, returns 0x1C while going on. */
int EnemyGetHitStateVariant(void *obj)
{
    u8 *data = FLDP(obj, 0x34);

    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD32(obj, 0x58) |= 0x10;
        if (EnemyAlertMode == 1) {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(0x1A, data[0x1A]);
        } else {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(0x19, data[0x1A]);
        }
        FLD32(obj, 0x58) |= 0x300;
    } else if (FLD32(obj, 0x58) & 0x100) {
        FLD32(obj, 0x58) = FLD32(obj, 0x58) & 0xFFDFFFFF & 0xFFF7FFFF;
        FLD8(obj, 0x56) = 0;
        return 0x1B;
    }
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return 0x1C;
}

// 0x800C4E2C
/* State function: turns the object towards halfword 0x50, then PlayAnimationOnceState with the animation 0x45 and the flag. */
s16 TurnThenAnim45State(void *obj)
{
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return PlayAnimationOnceState(obj, 0x45, 1);
}

// 0x800C4E78
/* State function: turns the object towards halfword 0x50, then PlayAnimationOnceState with the animation 0x46 and the flag. */
s16 TurnThenAnim46State(void *obj)
{
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return PlayAnimationOnceState(obj, 0x46, 1);
}

// 0x800C4EC4
/* State function: turns the object towards halfword 0x50, then PlayAnimationOnceState with the animation held in halfword 0x84
 * (which is reset to -1 afterwards). */
s16 TurnThenStoredAnimState(void *obj)
{
    s16 r;

    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    r = PlayAnimationOnceState(obj, FLD16(obj, 0x84), 1);
    FLD16(obj, 0x84) = 0xFFFF;
    return r;
}

// 0x800C4F18
/* State function wrapper: PlayAnimationOnceStateAlt with the animation 0x154 and the flag. */
s16 PlayAnim154OnceStateA(void *obj)
{
    return PlayAnimationOnceStateAlt(obj, 0x154, 1);
}

// 0x800C4F40
/* State function wrapper: PlayAnimationOnceStateAlt with the animation 0x154 and the flag. */
s16 PlayAnim154OnceStateB(void *obj)
{
    return PlayAnimationOnceStateAlt(obj, 0x154, 1);
}

// 0x800C4F68
/* State function wrapper: PlayAnimationOnceStateAlt with the animation 0x154 and the flag. */
s16 PlayAnim154OnceStateC(void *obj)
{
    return PlayAnimationOnceStateAlt(obj, 0x154, 1);
}

// 0x800C4F90
/* State function wrapper: PlayAnimationOnceStateAlt with the animation 0x154 and the flag. */
s16 PlayAnim154OnceStateD(void *obj)
{
    return PlayAnimationOnceStateAlt(obj, 0x154, 1);
}

// 0x800C4FB8
/* State function wrapper: WalkToPlayerState with the animation 0. */
s16 WalkToPlayerAnim0State(void *obj)
{
    return WalkToPlayerState(obj, 0);
}

// 0x800C4FDC
/* State function wrapper: WalkToPlayerState with the animation 1. */
s16 WalkToPlayerAnim1State(void *obj)
{
    return WalkToPlayerState(obj, 1);
}

// 0x800C5000
/* Enemy state function "walk to the player" with the animation `anim`: while the level kind is 0, 0x10 or 0x11 and the
 * object is near a cell edge (IsNearCellEdge) it returns 0x29. The first call takes the animation (GetKindRecordHalfword); once bit
 * 0x100 of word 0x58 is set returns 0x1B. Otherwise turns the object towards halfword 0x50 and returns 0x29 when halfword
 * 0x90 is not 0, else 0x1C. */
int WalkToPlayerState(void *obj, u8 anim)
{
    u8 *data = FLDP(obj, 0x34);
    u8 k = CurrentLevelNumber[0];

    if (k == 0 || (u8)(k - 0x10) < 2) {
        if ((u16)IsNearCellEdge((const s32 *)obj) == 1) {
            return 0x29;
        }
    }
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        FLD16(obj, 0x5E) = GetKindRecordHalfword(anim, data[0x1A]);
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    if (FLD16(obj, 0x90) != 0) {
        return 0x29;
    }
    return 0x1C;
}

// 0x800C50E0
/* State function: turns the object towards halfword 0x50, then PlayAnimationState with the animation 2. */
s16 TurnThenAnim2State(void *obj)
{
    TurnObjectTowards((int)obj, (s16)FLD16(obj, 0x50), (s16)FLD16(obj, 0x4A));
    return PlayAnimationState(obj, 2, 0);
}

// 0x800C512C
/* Enemy state function "stalk the player": FindNearestOtherEnemy reports the distance to the target, the angle to it and a flag.
 * When the target is close (flag 1 and distance below 0x300, or word 0x4C below 0x1000) the kind's halfword 0x1A is set from
 * its type in halfword 0x14 (0x31 gives 4, 0x33 gives 3, others 2). Returns 0x29 when the target is farther than 0xA00. The
 * first call takes the animation 1 for a distance above 0x300, otherwise a random animation 7..11 (+5 for the type 0x33,
 * +10 for 0x31; the random part is kept in D_800D3DD8) with bit 0x8000 of word 0x58; later calls return 0x1B once bit 0x100
 * is set. Turns the object towards the target angle and returns 0x1C while going on. */
int StalkPlayerState(void *obj)
{
    u8 *data = FLDP(obj, 0x34);
    s32 dist;
    s16 ang;
    u16 flag;
    u32 type;
    u32 r;
    u32 k;

    FindNearestOtherEnemy(&dist, &ang, obj, &flag);
    if ((flag == 1 && dist < 0x300) || (s32)FLD32(obj, 0x4C) < 0x1000) {
        u32 t = FLD16(data, 0x14);

        if (t == 0x32) {
            k = 2;
        } else if (t < 0x33) {
            k = t == 0x31 ? 4 : 2;
        } else {
            k = t == 0x33 ? 3 : 2;
        }
        FLD16(data, 0x1A) = k;
    }
    type = FLD16(data, 0x14);
    if (type == 0x32) {
        k = 0;
    } else if (type < 0x33) {
        k = type == 0x31 ? 2 : 0;
    } else {
        k = type == 0x33 ? 1 : 0;
    }
    if (dist >= 0xA01) {
        return 0x29;
    }
    if (FLD8(obj, 0x64) == 0) {
        FLD8(obj, 0x64) = FLD8(obj, 0x64) + 1;
        if (dist > 0x300) {
            FLD16(obj, 0x5E) = GetKindRecordHalfword(1, data[0x1A]);
        } else {
            r = (u16)GetRandomNumber() % 5;
            D_800D3DD8 = r;
            FLD16(obj, 0x5E) = GetKindRecordHalfword((u8)(r + k * 5 + 7), data[0x1A]);
            FLD32(obj, 0x58) |= 0x8000;
        }
    } else if (FLD32(obj, 0x58) & 0x100) {
        return 0x1B;
    }
    TurnObjectTowards((int)obj, ang, (s16)FLD16(obj, 0x4A));
    return 0x1C;
}

// 0x800C530C
/* State function wrapper: PlayAnimationOnceState with the animation 0x134 and no flag. */
s16 PlayAnim134OnceState(void *obj)
{
    return PlayAnimationOnceState(obj, 0x134, 0);
}

// 0x800C5334
/* State function: PlayAnimationOnceState with the animation 0x104 when halfword 0x14 of the kind data is 0x20, else 0x7C. */
s16 PlayAnim104Or7CState(void *obj)
{
    return PlayAnimationOnceState(obj, FLD16(FLDP(obj, 0x34), 0x14) == 0x20 ? 0x104 : 0x7C, 1);
}

// 0x800C5374
/* State function: PlayAnimationOnceState with the animation 0x105 when halfword 0x14 of the kind data is 0x20, else 0x7D. */
s16 PlayAnim105Or7DState(void *obj)
{
    return PlayAnimationOnceState(obj, FLD16(FLDP(obj, 0x34), 0x14) == 0x20 ? 0x105 : 0x7D, 1);
}

// 0x800C53B4
/* Creates the enemy `idx` of the world object `world` (a record of 0x24 bytes in the table at 0x238): the record must be
 * active (flag 4 of halfword 0x16 or byte 9 at least 0x80) and IsInMissionProgressWindow must allow its kind. It allocates a file slot
 * with the state function EnemyAiHub, links it with the record and the world object, puts the object in the middle of
 * its block (position from the world index and the record offsets), gives it its rotation and an optional extra object
 * (flag 2), looks up the model and sets the object up (SetupModelPlacement, RegisterActorInCell, ...). The slot is queued in `list`
 * (when not 0). Returns the slot or 0 (also when the block under it is not valid: the slot is freed again). */
FileSlot *CreateEnemyFromChunk(void *list, MapObj *world, u16 idx)
{
    u8 *rec;
    FileSlot *slot;
    u8 *obj;
    u16 model;
    s32 cell;
    u8 *extra;

    if (world == 0) {
        return 0;
    }
    if (!(idx < *(u16 *)((u8 *)world + 0x212))) {
        return 0;
    }
    rec = *(u8 **)((u8 *)world + 0x238) + idx * 36;
    if (!(FLD16(rec, 0x16) & 4)) {
        if (rec[9] < 0x80) {
            return 0;
        }
    }
    if ((u16)IsInMissionProgressWindow(rec[0xB], FLD16(rec, 0x1C)) == 0) {
        return 0;
    }
    slot = AllocFileSlot((FileCb)EnemyAiHub, 0xC0);
    if (slot == 0) {
        return 0;
    }
    obj = (u8 *)slot->request;
    FLDP(obj, 0x34) = rec;
    model = FLD16(rec, 0x14);
    FLDP(rec, 0) = slot;
    slot->flags = idx | 0x500;
    FLDP(obj, 0x2C) = world;
    FLD16(obj, 0x2A) = world->f02;
    FLD16(obj, 0x28) = world->f02;
    cell = world->f02;
    ((s32 *)obj)[0] = (((s32)((cell % 128) << 16)) >> 1) + FLD16(rec, 4);
    ((s32 *)obj)[2] = ((cell / 128) << 15) + FLD16(rec, 6);
    ((s32 *)obj)[0] = (((s32 *)obj)[0] & -0x200) + 0x100;
    ((s32 *)obj)[2] = (((s32 *)obj)[2] & -0x200) + 0x100;
    if (FLD16(rec, 0x16) & 2) {
        extra = ReleaseFirstActiveActor();
        FLDP(obj, 0x38) = extra;
        if (extra == 0) {
            ReleaseFileSlot(slot);
            return 0;
        }
        extra[0xA] = MapCommandCodeToValue(model);
    } else {
        FLDP(obj, 0x38) = 0;
    }
    FLD16(obj, 0x10) = 0;
    FLD16(obj, 0x12) = 0;
    FLD16(obj, 0x14) = 0;
    FLD16(obj, 0x12) = ((0x30 - rec[0xA]) & 0x1F) << 7;
    if (GetObjectRecordAtPos(((s32 *)obj)[0], ((s32 *)obj)[2]) == 0) {
        ReleaseFileSlot(slot);
        return 0;
    }
    FLDP(obj, 0x3C) = GetModelEntry(model);
    FLD16(obj, 0x86) = 0xFFFF;
    SetupModelPlacement(model, obj);
    LookupActorCell(0, (Actor *)obj, D_8008F708);
    RegisterActorInCell2((Actor *)obj, rec[0xD]);
    FLD16(obj, 0x20) = 0;
    FLD16(obj, 0x22) = 0;
    FLD16(obj, 0x24) = 0;
    FLD16(obj, 0x18) = 0;
    FLD16(obj, 0x1A) = 0;
    FLD16(obj, 0x1C) = 0;
    if (list != 0) {
        InsertSlotAtFront(list, slot);
    }
    FLD32(obj, 0x58) &= ~1;
    return slot;
}

// 0x800C5644
/* Adds the value `v` to the byte list `list` of `count` entries when it is not in it yet (it goes to list[count]);
 * returns 1 when added, 0 when it was there. */
u32 AddToByteList(u8 v, u8 *list, u8 count)
{
    u8 i;

    for (i = 0; i < count; i++) {
        if (list[i] == v) {
            return 0;
        }
    }
    list[i] = v;
    return 1;
}

// 0x800C569C
/* Frees the table EnemyRecordTable (if any) and clears the pointer. */
void FreeEnemyTable(void)
{
    if (EnemyRecordTable != 0) {
        FreeMemory(EnemyRecordTable);
    }
    EnemyRecordTable = 0;
}

// 0x800C56E0
/* Index of the byte `v` in the list `list` of `count` entries, or 0xFF when it is not in it. */
u32 FindInByteList(u8 v, const u8 *list, u8 count)
{
    u8 i;

    for (i = 0; i < count; i++) {
        if (list[i] == v) {
            return i;
        }
    }
    return 0xFF;
}

// 0x800C5728
/* Loads the enemy data file of the level (a sub file of AssetTable of at most 0x2800 bytes, set up behind the level data at
 * LevelDataBase + 0x9800) and builds the table EnemyRecordTable of 210 byte enemy records: for the screen kinds 0, 0x10, 0x11 the
 * first 10 records of the file are copied; otherwise only the records of the enemy kinds that occur in the world objects
 * (a list of distinct kinds, byte 0x1A of the 0x24 byte records) are copied and each record's kind is replaced by its
 * index in that list. Finally resets three overlay state variables (SetBossValue / 7594 / 75C4). */
void LoadEnemyData(u32 level)
{
    u8 list[0x100];
    u8 *base;
    u32 n = 0;
    u32 count;
    u8 k;
    u8 w;
    u8 i;
    int size;

    D_800D2110 = 0;
    size = GetSubFileSize((u32)AssetTable, D_8008F720);
    if (size == 0 || size > 0x2800) {
        CORE_FAIL(EnemySourceName, 0x1CBF);
    }
    base = (u8 *)LevelDataBase + 0x9800;
    if (LoadSubFile(AssetTable, base, D_8008F720) != 0) {
        CORE_FAIL(EnemySourceName, 0x1CCB);
    }
    k = CurrentLevelNumber[0];
    if (k == 0 || (u8)(k - 0x10) < 2) {
        n = 10;
    } else if (WorldObjectCount != 0) {
        for (w = 0; w < WorldObjectCount; w++) {
            MapObj *m = MAP_OBJ(w);

            if (m->f04 == 0) {
                u8 *recs = *(u8 **)((u8 *)m + 0x238);

                for (i = 0; i < *(u16 *)((u8 *)m + 0x212); i++) {
                    n += AddToByteList(recs[i * 36 + 0x1A], list, (u8)n);
                }
            }
        }
    }
    count = (u8)n;
    if (count != 0) {
        EnemyRecordTable = AllocMemory(count * 210);
        if (EnemyRecordTable == 0) {
            CORE_FAIL(EnemySourceName, 0x1CE8);
        }
        k = CurrentLevelNumber[0];
        if (k != 0 && (u8)(k - 0x10) >= 2) {
            for (w = 0; w < count; w++) {
                COPY_BYTES(EnemyRecordTable + w * 210, base + list[w] * 210, 210);
            }
            for (w = 0; w < WorldObjectCount; w++) {
                MapObj *m = MAP_OBJ(w);

                if (m->f04 == 0) {
                    u8 *recs = *(u8 **)((u8 *)m + 0x238);

                    for (i = 0; i < *(u16 *)((u8 *)m + 0x212); i++) {
                        u8 *rec = recs + i * 36;

                        FLD16(rec, 0x1A) = (u8)FindInByteList(rec[0x1A], list, (u8)n);
                    }
                }
            }
        } else {
            COPY_BYTES(EnemyRecordTable, base + 0x1554, 0x834);
        }
    }
    SetBossValue(0);
    SetBossCounter(0);
    SetBossObject(0);
}

// 0x800C5C54
/* Finds the node of the path graph that lies on the block column `col` / row `row` (position words divided by 512);
 * returns its index or 0xFF. */
u32 FindGraphNodeAt(u8 col, u8 row, PathGraph *g)
{
    u8 i;

    for (i = 0; i < g->count; i++) {
        PathNode *n = g->nodes + i;

        if (((s32 *)n)[0] / 512 == col && ((s32 *)n)[1] / 512 == row) {
            return i;
        }
    }
    return 0xFF;
}

// 0x800C5CE0
/* Joins node `idx` of graph `g1` with the node of the neighbouring graph `g2` that lies across the border: `side` is the
 * border (1 = left, 2 = right, 4 = bottom, 8 = top) and (col, row) the block position of the node; the opposite
 * column / row is looked up with FindGraphNodeAt, and when found both nodes get each other's index as the extra link (byte 0xE). */
void JoinNodeWithNeighbourGraph(u8 idx, u8 side, PathGraph *g1, PathGraph *g2, u8 col, u8 row)
{
    u32 r = 0xFF;

    if (col == 0x3F && side == 2) {
        r = FindGraphNodeAt(0, row, g2);
    } else if (col == 0 && side == 1) {
        r = FindGraphNodeAt(0x3F, row, g2);
    } else if (row == 0x3F && side == 8) {
        r = FindGraphNodeAt(col, 0, g2);
    } else if (row == 0 && side == 4) {
        r = FindGraphNodeAt(col, 0x3F, g2);
    }
    if ((u8)r < 0xFF) {
        g1->nodes[idx].b0E = r;
        g2->nodes[(u8)r].b0E = idx;
    }
}

// 0x800C5DE4
/* Joins the border nodes of a path graph with the nodes of the neighbouring graphs: first clears the extra link (byte
 * 0xE) of all nodes; then, for each of the four sides whose bit is set in the cell's flags (D_80010002 of the map table,
 * low 4 bits) and which has a graph in the neighbouring map cell (offsets in GraphNeighbourOffsets), every node on a border column /
 * row is offered to JoinNodeWithNeighbourGraph together with that graph. */
void JoinBorderNodes(PathGraph *g)
{
    u8 count = *(u8 *)((u8 *)g + 0x210);
    u8 i;
    u8 side;
    u8 mask;
    s16 cell;

    if (count == 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        g->nodes[i].b0E = 0xFF;
    }
    cell = g->cell;
    mask = (*(u16 *)(OverlayLoadArea + cell * 4 + 2) & 0xF) | 0x10;
    for (side = 0; side < 4; side++) {
        u32 bit = 1 << side;
        u32 w = *(u32 *)(OverlayLoadArea + (s16)(cell + GraphNeighbourOffsets[side]) * 4);

        __asm__ volatile("" : "+r"(w)); /* the original reads the cell word before testing the side bit */
        if ((mask & bit) == bit && (w & 0xFFF0) != 0 && (w & 0xF) != 0xF) {
            PathGraph *g2 = (PathGraph *)MAP_OBJ(w & 0xF);

            for (i = 0; i < count; i++) {
                PathNode *n = g->nodes + i;
                u8 col = ((s32 *)n)[0] / 512;
                u8 row = ((s32 *)n)[1] / 512;

                if (col == 0x3F || row == 0x3F || col == 0 || row == 0) {
                    JoinNodeWithNeighbourGraph(i, mask & bit, g, g2, col, row);
                }
            }
        }
    }
}
