/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp */
/* OVERLAY2.OVL 0x800B2F4C-0x800C604C: object helpers, path finding, cheats and misc game code. */
#include "ovl2.h"

// 0x800B2F4C
/* Counts down the "hit" timer of an object's slot: finds the object's slot in the list D_800D2AB8, and by the kind
 * (GetObjectVisibility) decrements byte 7 of its block for kind 1; otherwise byte 6, and for the kinds 6 and 8 also the global
 * counters D_800D2900 / D_800D28FF (each stops at 0). */
void DecrementObjectHitTimer(void *p)
{
    FileSlot *s = RewindListCursor(D_800D2AB8);
    u8 *o;
    u8 k;
    u8 *cnt;

    if (s == NULL) {
        return;
    }
    o = (u8 *)FLD32(s, 0x38);
    k = GetObjectVisibility(p);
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
/* Counts up the timer of an object's slot (the counterpart of DecrementObjectHitTimer): byte 7 of the block for kind 1, else byte 6. */
void IncrementObjectHitTimer(void *p)
{
    FileSlot *s = RewindListCursor(D_800D2AB8);
    u8 *o;

    if (s != NULL) {
        o = (u8 *)FLD32(s, 0x38);
        if ((u8)GetObjectVisibility(p) == 1) {
            o[7]++;
        } else {
            o[6]++;
        }
    }
}

// 0x800B3094
/* Finds the object in the list VisibleObjectList that is closest to the given slot's object (GetApproxDistanceXZ distance) and returns
 * the closest one that is also within 0x2800 units, nearer than the best so far in the plane (GetSVectorDistance) and has a free
 * line (IsFacingWithinLimit with 0xF74); *out receives the plain closest object (distance < 0x1600). */
FileSlot *FindNearestVisibleObject(FileSlot *slot, FileSlot **out)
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
    for (s = RewindListCursor(VisibleObjectList); s != NULL; s = AdvanceListCursor(VisibleObjectList)) {
        s32 *other = (s32 *)FLD32(s, 0x38);
        int d;

        if (other == me) {
            continue;
        }
        d = GetApproxDistanceXZ(other, me);
        if (d < bestAny) {
            bestAny = d;
            *out = s;
        }
        if (d < 0x2800) {
            int r;

            diff[0] = me[0] - other[0];
            diff[1] = me[1] - other[1];
            diff[2] = me[2] - other[2];
            r = GetSVectorDistance(zero, diff, sub);
            if (r < bestSee) {
                if ((u16)IsFacingWithinLimit(me, other, 0xF74) != 0) {
                    res = s;
                    bestSee = r;
                }
            }
        }
    }
    return res;
}

// 0x800B31FC
/* Sets or clears bit 0 of the halfword 0x116 of the first object of the list VisibleObjectList: set for the difficulty
 * EffectModeBits & 3 == 1, or == 2 in a round other than 2, or when the object kind (GetObjectVisibility) is 6, 2 or 8. */
void UpdateObjectDifficultyFlag(void)
{
    FileSlot *s = RewindListCursor(VisibleObjectList);
    u8 *o;
    int r;

    if (s == NULL) {
        return;
    }
    r = EffectModeBits[0] & 3;
    o = (u8 *)FLD32(s, 0x38);
    if ((r == 2 && AreaVariant[0] != 2) || (r != 2 && r == 1) || (u8)GetObjectVisibility(o) == 6 || (u8)GetObjectVisibility(o) == 2 ||
        (u8)GetObjectVisibility(o) == 8) {
        FLD16(o, 0x116) |= 1;
    } else {
        FLD16(o, 0x116) &= 0xFFFE;
    }
}

// 0x800B32D4
/* Tests the map cell next to a position in the direction dir (0, 2, 4, 6): the position / 0x8000 * 0x40 is shifted by
 * the direction's offsets, GetObjectRecordAtPos returns the block there; returns 1 when the block type (byte 3) is 0xD3, or 0xF3
 * with `flag` set, else 0 (also for odd directions). */
u16 IsCellTypeInDirection(u32 dir, s32 *pos, u32 flag)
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
    r = (u8 *)GetObjectRecordAtPos(x, z);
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
u32 AppendByteToBuffer(u8 *buf, u8 v, u32 n, u32 max)
{
    if ((u8)n == (u8)max) {
        return (u8)n;
    }
    buf[(u8)n] = v;
    return (u8)(n + 1);
}

// 0x800B33F0
/* Looks the byte key up in the first n bytes of the buffer; returns its index or -1. */
int FindByteInBuffer(u32 key, u8 *buf, u32 n)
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
/* Collects the directions (0, 2, 4, 6) in which IsCellTypeInDirection finds a door block next to the position into the buffer
 * (at most 4); returns how many. */
u32 CollectDoorDirections(u8 *buf, s32 *pos)
{
    u32 n = 0;
    u32 d;

    for (d = 0; d < 8; d += 2) {
        if ((u16)IsCellTypeInDirection(d, pos, 1) == 1) {
            n = AppendByteToBuffer(buf, d, n, 4);
        }
    }
    return (u8)n;
}

// 0x800B3560
/* Places a freshly picked object on a free spot: PickVehicleSpawnPoint finds the position (sp+0x10) and the angle (sp+0x20); then
 * the object block gets state 0x1D in its slot, the start values from the kind table D_800D2B3A (speed 'x << 9 / 20 << 12'),
 * the position and angle, the model index from AngleToDirectionNumber and cleared timers, runs the set-up calls (RegisterActorInCell,
 * ComputeVehicleSidePoints, TestObjectCollisions) and finally the ground height at that position. */
void PlaceObjectOnSpawnPoint(FileSlot *s1, Fsm *unused)
{
    s32 pos[3];
    s32 aux[3];
    u8 *o = (u8 *)FLD32(s1, 0x38);
    u8 k;
    int v1, t, r;

    if ((u16)PickVehicleSpawnPoint(pos, (s16 *)aux, 1) == 0) {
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
    r = AngleToDirectionNumber((s16)aux[0]);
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
    LookupActorCell(NULL, (Actor *)o, D_8008ED10);
    RegisterActorInCell2((Actor *)o, 0xB);
    ComputeVehicleSidePoints(o, o);
    TestObjectCollisions(s1, 0);
    FLD32(o, 4) = GetMessageVerticalOffset((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
}

// 0x800B36EC
/* Starts the sound of an object's kind (ObjectKindSounds[kind] for kinds 0..6, buffer SteeringInputMask); returns 1, or 0 for other kinds. */
u32 StartObjectKindSound(u8 *o)
{
    u8 k = o[0xDD];

    if (k < 7) {
        StartMusic(ObjectKindSounds[k], &SteeringInputMask);
        return 1;
    }
    return 0;
}

// 0x800B3740
/* Camera shake / hint reaction to a slot of state 0xA with a target: when the target's object is the player (flag == 1) or
 * of kind 1 and the level flag bit 1 is set, tells the player's object (ApplyHit) with strength 3, or 5 when the
 * target's halfword 0xE4 is 0x26. */
void NotifyPlayerOfSlotTarget(FileSlot *slot, u32 flag)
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
    if ((u16)flag != 1 && (u8)GetObjectVisibility(o) != 1) {
        return;
    }
    a2 = FLD16(o, 0xE4) == 0x26 ? 5 : 3;
    if (MarkedBitSet[0] & 2) {
        FileSlot *q = (FileSlot *)FLD32(FLD32(CurrentScene[0], 0x38), 0x4C);

        if (q != NULL) {
            ApplyHit(q, NULL, a2, 5);
        }
    }
}

// 0x800B3804
/* Replaces the helper object HelperObject: frees the old one (FreeHelperObject), creates a new one from the given actor
 * (CreateHelperObject). */
void ReplaceHelperObject(Actor *a)
{
    if (HelperObject != 0) {
        FreeHelperObject();
    }
    HelperObject = CreateHelperObject(a);
}

// 0x800B3858
/* Frees the helper object HelperObject from the list GameSlotQueue and clears the pointer. */
void FreeHelperObject(void)
{
    if (HelperObject != 0) {
        UnlinkSlot(GameSlotQueue[0], (void *)HelperObject);
        HelperObject = 0;
    }
}

// 0x800B38A4
/* Draws / updates the helper object HelperObject (UpdateCapeSimulation, then StartShapeEffect with 0) when it exists. */
void UpdateHelperObject(void)
{
    if (HelperObject != 0) {
        UpdateCapeSimulation((void *)FLD32(HelperObject, 0x38));
        StartShapeEffect((u8 *)FLD32(HelperObject, 0x38), 0);
    }
}

// 0x800B38FC
/* Creates the helper object slot (state function ClothHelperState, 0x65C bytes) as a copy of the given actor's placement:
 * position, angles (0x10, 0x12, 0x14), halfword 0x28 and words 0x2C, 0x30; the actor itself is kept at 0x34, the rotation
 * speeds are cleared; the slot is put into the list GameSlotQueue. Returns the slot or NULL. */
u32 CreateHelperObject(Actor *a)
{
    FileSlot *s1 = AllocFileSlot((FileCb)ClothHelperState, 0x65C);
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
        InsertSlotAtFront(GameSlotQueue, s1);
    }
    return (u32)s1;
}

// 0x800B39E8
/* Looks up the three model data pointers of the player: for the helper object (or the player when there is none, by flag
 * bit 2) the entry 0 of the model table gives words 0x10, 0x14 to *a1, *a2; otherwise the entry 6 and the player's block at
 * 0x68 (+0x20, +0x5E8); word 0x18 of the entry goes to *a3. */
void GetPlayerModelTables(u32 id, u32 *a1, u32 *a2, u32 *a3)
{
    u8 *s0 = (u8 *)FLD32(CurrentScene[0], 0x38);
    u8 *m;
    int cond;

    if (HelperObject == 0) {
        cond = (FLD32(s0, 0x58) >> 2) & 1;
    } else {
        cond = id == FLD32(HelperObject, 0x38);
    }
    if ((u16)cond != 0) {
        m = (u8 *)GetModelEntry(0);
        *a1 = FLD32(m, 0x10);
        *a2 = FLD32(m, 0x14);
    } else {
        m = (u8 *)GetModelEntry(6);
        *a1 = FLD32(s0, 0x68) + 0x20;
        *a2 = FLD32(s0, 0x68) + 0x5E8;
    }
    *a3 = FLD32(m, 0x18);
}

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

// 0x800B5054
/* Map trigger test between two records: looks up the trigger entries (6 bytes in the table at piece + 0x254, index in
 * byte 7 of a3 and a4; the default DefaultTriggerEntry) and, for the entry whose flags match the mask (bits & 0x2AA for the first,
 * & 0x555 for the second; the 0x7000 group must agree) and whose level byte passes, counts its repeat byte down and starts
 * the script of the entry (StartPieceScript). Returns 1 when any entry fired, else 0. */
u32 FireTriggerPair(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *a4, u8 *piece)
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
        a4 = DefaultTriggerEntry;
    }
    if (a3 == NULL) {
        a3 = DefaultTriggerEntry;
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
        StartPieceScript(piece, ScriptSlotList, t0[2], 0, 0);
    }
    if (s2 != 0) {
        if (s0[4] != 0xFF) {
            s0[4]--;
        }
        StartPieceScript(piece, ScriptSlotList, s0[2], 0, 0);
    }
    return s1 != 0 || s2 != 0;
}

// 0x800B52C0
/* Single record version of FireTriggerPair: tests the trigger entry of a3 (index in byte 7, entry byte 5 must be non-zero)
 * against the mask (bits 0x40 etc., the 0x7000 group must agree), counts the repeat byte down and starts the entry's script
 * (byte 5). Returns 1 when it fired. */
u32 FireTrigger(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *piece)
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
        StartPieceScript(piece, ScriptSlotList, ent[5], 0, 0);
    }
    return s0;
}

// 0x800B53CC
/* Script command: sets the repeat counter (byte 4) of the trigger entry command[1] of the map piece of the slot's object to
 * command[2]; returns 3. */
int ScriptSetTriggerRepeat(const u8 *cmd, Fsm *f)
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
void SwitchOnMapLight(u32 idx, u8 *piece)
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
        FLD16(rec, 8) = GlobalByteTable[0];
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
 * the piece's colour table like SwitchOnMapLight. */
void SwitchOffMapLight(u32 idx, u8 *piece)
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
 * (ResolveAnimPower) and applies the switch on / off transition for power >= 0x80 or below. */
void UpdatePieceLights(u8 *piece)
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
        FLD16(rec, 0x12) = ResolveAnimPower(FLD16(rec, 0x12));
        if (FLD16(rec, 0x12) >= 0x80) {
            SwitchOnMapLight((u16)i, piece);
        } else {
            SwitchOffMapLight((u16)i, piece);
        }
    }
}

// 0x800B56FC
/* Script command: adds command[2] to the power of light record command[1] of the map piece; when it crosses 0x80 upwards
 * the switch on transition runs (SwitchOnMapLight). Returns 3. */
int ScriptMapLightPowerAdd(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = old + cmd[2];
    if (FLD16(rec, 0x12) >= 0x80 && old < 0x80) {
        SwitchOnMapLight(cmd[1], piece);
    }
    return 3;
}

// 0x800B5774
/* Script command: subtracts command[2] from the power of light record command[1]; when it falls below 0x80 the switch off
 * transition runs (SwitchOffMapLight). Returns 3. */
int ScriptMapLightPowerSub(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = old - cmd[2];
    if (FLD16(rec, 0x12) < 0x80 && old >= 0x80) {
        SwitchOffMapLight(cmd[1], piece);
    }
    return 3;
}

// 0x800B57EC
/* Script command: sets the power of light record command[1] to ResolveAnimPower(command[2]) and runs the switch on / off
 * transition when it crosses 0x80. Returns 3. */
int ScriptMapLightPowerSet(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = ResolveAnimPower(cmd[2]);
    if (FLD16(rec, 0x12) >= 0x80) {
        if (old < 0x80) {
            SwitchOnMapLight(cmd[1], piece);
        }
    } else if (old >= 0x80) {
        SwitchOffMapLight(cmd[1], piece);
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
void StepLightRecords(u8 *rec, u8 *out, int n)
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
            FLD16(rec, 0xA) = GlobalByteTable[0] + 1;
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
                FLD16(rec, 8) = GlobalByteTable[0];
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
                v = GlobalByteTable[0];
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
 * WorldObjects) that is not hidden (halfwords 4 and 6 zero) with StepLightRecords, writing the colours to the piece's colour table at
 * +0xC, then updates the global lights (UpdateLightFlashes). */
void UpdateMapLights(void)
{
    int i;
    u8 *piece = (u8 *)WorldObjects;
    u8 *out = piece + 0xC;

    for (i = 0; i < (int)WorldObjectCount; i++, piece += 0x6A8, out += 0x6A8) {
        if (FLD16(piece, 4) == 0 && FLD16(piece, 6) == 0) {
            StepLightRecords((u8 *)FLD32(piece, 0x664), out, FLD16(piece, 0x224));
        }
    }
    UpdateLightFlashes();
}

// 0x800B5E50
/* Steps the 24 global light records GlobalLightRecords into the colour table LightColourTable, sets LastBlendAmount to 0x4000 and derives the
 * two light state bytes D_800D28FB / D_800D28FA (0 = off, 1, 2) from the record flags D_800D1489 / D_800D14D9 and
 * D_800D149D / D_800D14ED. */
void UpdateGlobalLights(void)
{
    StepLightRecords(GlobalLightRecords, LightColourTable, 0x18);
    LastBlendAmount = 0x4000;
    D_800D28FB = D_800D1489 ? (D_800D14D9 ? 1 : 2) : 0;
    D_800D28FA = D_800D149D ? (D_800D14ED ? 1 : 2) : 0;
}

// 0x800B5EFC
/* Resets the 24 global light records: copies colour A of each into the colour table LightColourTable, sets the state byte to 1 and
 * clears the timer that the mode starts from (0xE for mode 0, 0xA for modes 1, 6, 7, 8 for modes 2, 5, 0xC for mode 3); then
 * runs ClearLightFlashes. */
void ResetGlobalLights(void)
{
    s16 i;

    for (i = 0; i < 0x18; i++) {
        u8 *rec = GlobalLightRecords + i * 20;
        u8 *out = LightColourTable + i * 4;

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
    ClearLightFlashes();
}

// 0x800B6040
/* Blends the 24 global light colours towards the colour col by t / 0x1000 into the table BlendedLightColours (records with bit 0x80
 * of the mode byte are copied unchanged); remembers col and t in LastBlendColour / LastBlendAmount and skips the work when they are the
 * same as last time. Returns the table BlendedLightColours. */
u8 *BlendGlobalLights(u8 *col, u32 t)
{
    u32 same = 0;
    s16 i;

    if (col[0] == LastBlendColour[0] && col[1] == LastBlendColour[1]) {
        same = col[2] == LastBlendColour[2];
    }
    if (same) {
        same = LastBlendAmount == (u16)t;
    }
    if (!same) {
        u32 s2 = (u16)t;

        LastBlendColour[0] = col[0];
        LastBlendColour[1] = col[1];
        LastBlendAmount = t;
        LastBlendColour[2] = col[2];
        for (i = 0; i < 0x18; i++) {
            u8 *rec = GlobalLightRecords + i * 20;
            u8 *a = LightColourTable + i * 4;
            u8 *o = BlendedLightColours + i * 4;

            if (!(rec[0x10] & 0x80)) {
                LoadAverageCol(a, col, ONE - s2, s2, o);
            } else {
                o[0] = a[0];
                o[1] = a[1];
                o[2] = a[2];
            }
        }
    }
    return BlendedLightColours;
}

// 0x800B61EC
/* Finds a free entry (timer byte 3 zero) in the 64 entry light table LightFlashTable, searching on from the last used index
 * LightFlashCursor, and initialises it (colour 0xFF, 0x7F, 0x7F, timer 0x7F); returns its index or -1 when all are busy. */
int AllocLightFlash(void)
{
    u32 start = LightFlashCursor;

    for (;;) {
        LightFlashCursor = LightFlashCursor + 1;
        if (!(LightFlashCursor < 0x41)) {
            LightFlashCursor = 0;
        }
        if (LightFlashTable[LightFlashCursor * 4 + 3] == 0) {
            break;
        }
        if (start == LightFlashCursor) {
            return -1;
        }
    }
    LightFlashTable[LightFlashCursor * 4 + 3] = 0x7F;
    LightFlashTable[LightFlashCursor * 4] = 0xFF;
    LightFlashTable[LightFlashCursor * 4 + 1] = 0x7F;
    LightFlashTable[LightFlashCursor * 4 + 2] = 0x7F;
    return (s16)LightFlashCursor;
}

// 0x800B62D0
/* Per frame update of the 64 light flash entries LightFlashTable: an entry with a timer (byte 3) of 3..0x7F counts it down and
 * fades its colour by one per frame; when the timer reaches 1 it is replaced by the saved value of LightFlashSaved with bit 0x80. */
void UpdateLightFlashes(void)
{
    int i;
    u8 *e = LightFlashTable;

    for (i = 0; i < 0x40; i++, e += 4) {
        u8 t = e[3];

        if ((u32)(t - 3) < 0x7D) {
            e[3] = t - 1;
            if ((u8)(t - 1) == 1) {
                e[3] = LightFlashSaved[i] | 0x80;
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
void ClearLightFlashes(void)
{
    int i;
    u8 *e = LightFlashTable;

    for (i = 0; i < 0x40; i++, e += 4) {
        e[0] = 0x80;
        e[1] = 0x80;
        e[2] = 0x80;
        e[3] = 0;
    }
}

// 0x800B63B4
/* Starts light flashes on the map cell around the position: looks up the cell's piece (GetMapObjectAtPos), walks the list of
 * light spots of the cell block and for every spot (not yet started: bit 0x8000 of its halfword) whose midpoint is closer than
 * the limit starts a flash entry (AllocLightFlash); the entry number goes into the spot's byte (with bit 0x80 kept) and the
 * spot is marked started, the previous byte is saved in LightFlashSaved. Stops when no entry is free. */
void StartCellLightFlashes(s32 *pos, u32 limit)
{
    u8 *c = (u8 *)GetMapObjectAtPos(pos[0], pos[2]);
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
            d = ApproxDistance3D(pos, p);
            if (d < lim) {
                slot = AllocLightFlash();
                if ((s16)slot == -1) {
                    return;
                }
                LightFlashSaved[(s16)slot] = s0[0];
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
u32 IsPointInBox(s32 *a, s32 *b, s16 *box)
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
void *GetPlayerIfInHitBox(s32 *pos)
{
    s16 box[3];
    u8 *p;
    int v1;

    if (CurrentScene[0] == NULL) {
        return NULL;
    }
    p = (u8 *)FLD32(CurrentScene[0], 0x38);
    v1 = FLD32(p, 0x4C) != 0 ? 0x400 : 0x200;
    box[0] = v1;
    box[1] = 0x300;
    box[2] = v1;
    if ((u16)IsPointInBox(pos, (s32 *)p, box) != 0) {
        return CurrentScene[0];
    }
    return NULL;
}

// 0x800B66AC
/* Adds `step` to the counter cnt[id] of a status effect (ids below 0x20; 0x15 only when the difficulty EffectModeBits & 3 is
 * non-zero, 0x14 only when it is 1) and sets the bit in the flag word *flags. The cap is 1 for the ids 0xF and 0x12, else
 * 10. Returns 1 when the counter was raised, else 0 (it is clamped to the cap when it overflows it). */
u32 AddStatusEffect(s32 step, u32 id, u32 *flags, u8 *cnt)
{
    u32 cap;
    int bit;

    if ((u16)id >= 0x20) {
        return 0;
    }
    if ((s16)id == 0x15 && (EffectModeBits[0] & 3) == 0) {
        return 0;
    }
    if ((s16)id == 0x14 && (EffectModeBits[0] & 3) != 1) {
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

// 0x800B67AC
/* Applies a pickup / reward `id` (0..0x59) of the amount `amount` to the player of the slot (probably): health and meter bytes of
 * the player record (+0x1C..0x26, +0x22 / +0x23 counters, +0x24 halfword), collectable bits through AddStatusEffect (ids
 * 0x10..0x1F, 0x20 / 0x21 / 0x39 by difficulty, 0x30..0x38) and the mission / gadget reward routines FireKind1EventForSlot..FireNextKind0Event
 * (ids 0x50..0x59, the game mode CurrentLevelNumber chooses the message of the shared reward 0x55 sub cases). Outputs: *o1 receives the
 * pickup icon / sound (-1 none, -2, 0x48..0x4B), *o2 the effect code; on success it plays the sound ShowMessageFor (ids 0x28 volume)
 * and shows the message StartSpinningModel. Returns non-zero when the pickup was used. */
u16 ApplyPickupToPlayer(FileSlot *slot, u32 id_, u32 amount, s16 *o1, s16 *o2)
{
    u8 *s4 = (u8 *)FLD32(slot, 0x38);
    u8 *s0 = (u8 *)FLD32(s4, 0x64);
    u32 id = id_ & 0xFFFF;
    u32 s2 = 0;
    s32 s1 = -1;
    s32 s5 = -1;
    u32 restricted;
    u32 a1;
    u32 diff;
    s32 step;
    u32 *flags;
    u8 *cnt;
    u32 c;

    *o1 = -1;
    *o2 = 0;
    restricted = (FLD32(s4, 0x58) & 0x18) != 0;
    if (id >= 0x5A) {
        goto end;
    }
    switch (id) {
    case 32:
        diff = EffectModeBits[0] & 3;
        if (diff == 1) {
            a1 = 0xC;
            *o1 = 0x4A;
            s1 = 0xC;
        } else if (diff == 2) {
            a1 = 0xA;
            *o1 = 0x49;
            s1 = 0xA;
        } else {
            a1 = 8;
            *o1 = 0x48;
            s1 = 0xA;
        }
        flags = (u32 *)(s0 + 0x28);
        cnt = s0 + 0x38;
        goto collect;
    case 33:
        diff = EffectModeBits[0] & 3;
        if (diff == 1) {
            a1 = 0xD;
            *o1 = 0x4A;
            s1 = 0xC;
        } else if (diff == 2) {
            a1 = 0xB;
            *o1 = 0x49;
            s1 = 0x19;
        } else {
            a1 = 9;
            *o1 = 0x48;
            s1 = 0xC;
        }
        flags = (u32 *)(s0 + 0x28);
        cnt = s0 + 0x38;
        goto collect;
    case 57:
        diff = EffectModeBits[0] & 3;
        if (diff == 1) {
            a1 = 7;
            *o1 = 0x4A;
        } else if (diff == 2) {
            a1 = 6;
            *o1 = 0x49;
        } else {
            a1 = 5;
            *o1 = 0x48;
        }
        s1 = 0xB;
        flags = (u32 *)(s0 + 0x2C);
        cnt = s0 + 0x4E;
    collect:
        step = (s16)amount;
        s2 = AddStatusEffect(step, a1, flags, cnt);
        if ((u16)s2 == 0) {
            return 0;
        }
        *o2 = 0xD;
        s5 = 1;
        goto end;
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23:
    case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31:
    case 34: case 36: case 37:
        s2 = AddStatusEffect((s16)amount, (s16)(id - 0x10), (u32 *)(s0 + 0x28), s0 + 0x38);
        if ((u16)s2 == 0) {
            return 0;
        }
        s1 = *(u16 *)(ProjectileKinds + (id - 0x10) * 40 + 0x10);
        s5 = 1;
        goto set_m2;
    case 48: case 49: case 51: case 52: case 53: case 54: case 55: case 56:
        s2 = AddStatusEffect((s16)amount, (s16)(id - 0x30), (u32 *)(s0 + 0x2C), s0 + 0x4E);
        if ((u16)s2 == 0) {
            return 0;
        }
        s5 = 1;
        goto set_m2;
    case 12:
        s2 = 1;
        s5 = 1;
        s1 = 0x7B;
        goto set_m2;
    case 0:
        s2 = 0;
        if (!restricted) {
            s2 = s0[0x26] < 0x64;
        }
        if ((u16)s2 != 0) {
            if ((amount & 0xFFFF) == 0xA) {
                amount <<= 1;
            }
            s0[0x26] = s0[0x26] + amount;
            if (s0[0x26] > 0x64) {
                s0[0x26] = 0x64;
            }
            FLD32(s4, 0x58) = FLD32(s4, 0x58) & 0xFFDFFFFF;
        }
        c = amount & 0xFFFF;
        if (c < 0xA) {
            s1 = 0x7E;
        } else if (c < 0x51) {
            s1 = 0x68;
        } else {
            s1 = 0x69;
        }
        s5 = 4;
        *o1 = -2;
        *o2 = 0xE;
        goto end;
    case 1:
        s2 = s0[0x1C] < 0x64;
        if ((u16)s2 != 0) {
            s0[0x1C] = amount + s0[0x1C];
            if (s0[0x1C] > 0x64) {
                s0[0x1C] = 0x64;
            }
            if (!restricted && s4[0x5C] == 0) {
                s0[0x1F] = s0[0x1C];
            }
            SelectHudMessageColours(1);
        }
        s1 = 0x67;
        goto bar;
    case 2:
        s2 = s0[0x1D] < 0x64;
        if ((u16)s2 != 0) {
            s0[0x1D] = amount + s0[0x1D];
            if (s0[0x1D] > 0x64) {
                s0[0x1D] = 0x64;
            }
            if (!restricted && s4[0x5D] == 0) {
                s0[0x20] = s0[0x1D];
            }
            SelectHudMessageColours(2);
        }
        s1 = 0x66;
        goto bar;
    case 3:
        s2 = s0[0x1E] < 0x64;
        if ((u16)s2 != 0) {
            s0[0x1E] = amount + s0[0x1E];
            if (s0[0x1E] > 0x64) {
                s0[0x1E] = 0x64;
            }
            if (!restricted && s4[0x5E] == 0) {
                s0[0x21] = s0[0x1E];
            }
            SelectHudMessageColours(3);
        }
        s1 = 0x65;
    bar:
        s5 = 3;
        *o1 = 0x4B;
        *o2 = 0xF;
        goto end;
    case 4:
        s2 = 0;
        if (!restricted) {
            s2 = s0[0x1F] < 0x96;
        }
        if ((u16)s2 != 0) {
            s4[0x5C] = 0x3C;
            s0[0x1F] = s0[0x1F] + (s0[0x1C] * (amount & 0xFFFF)) / 100;
            if (s0[0x1F] > 0x96) {
                s0[0x1F] = 0x96;
            }
        }
        s1 = 0x64;
        goto bar2;
    case 5:
        s2 = 0;
        if (!restricted) {
            s2 = s0[0x20] < 0x96;
        }
        if ((u16)s2 != 0) {
            s4[0x5D] = 0x3C;
            s0[0x20] = s0[0x20] + (s0[0x1D] * (amount & 0xFFFF)) / 100;
            if (s0[0x20] > 0x96) {
                s0[0x20] = 0x96;
            }
        }
        s1 = 0x63;
        goto bar2;
    case 6:
        s2 = 0;
        if (!restricted) {
            s2 = s0[0x21] < 0x96;
        }
        if ((u16)s2 != 0) {
            s4[0x5E] = 0x3C;
            s0[0x21] = s0[0x21] + (s0[0x1E] * (amount & 0xFFFF)) / 100;
            if (s0[0x21] > 0x96) {
                s0[0x21] = 0x96;
            }
        }
        s1 = 0x62;
    bar2:
        s5 = 2;
        *o1 = 0x4B;
        *o2 = 0x10;
        goto end;
    case 7:
        c = (s16)FLD16(s0, 0x24);
        s2 = (s32)c < 0x168;
        s1 = 0x60;
        if ((u16)s2 != 0) {
            if (c == 0) {
                FLD32(s0, 0x30) = FLD32(s0, 0x34);
            }
            FLD16(s0, 0x24) = FLD16(s0, 0x24) + (amount & 0xFFFF) * 60;
            if ((s16)FLD16(s0, 0x24) > 0x168) {
                FLD16(s0, 0x24) = 0x168;
            }
        }
        s5 = 5;
        goto set_m2;
    case 8:
        s2 = s0[0x22] < 6;
        if ((u16)s2 != 0) {
            s0[0x22] = amount + s0[0x22];
            if (s0[0x22] > 6) {
                s0[0x22] = 6;
            }
        }
        s1 = 0x61;
        goto set_m12;
    case 11:
        s2 = s0[0x23] < 6;
        if ((u16)s2 != 0) {
            s0[0x23] = s0[0x23] + 1;
            if (s0[0x23] > 6) {
                s0[0x23] = 6;
            }
        }
        s1 = 0x7C;
    set_m12:
        *o1 = -2;
        *o2 = 0xC;
        goto end;
    case 9:
        if (FLD32(s4, 0x58) & 0x10) {
            return 0;
        }
        FLD32(s4, 0x58) = FLD32(s4, 0x58) | 8;
        s0[0x26] = 0x96;
        s2 = 1;
        s4[0x5E] = 0;
        s4[0x5D] = 0;
        s4[0x5C] = 0;
        FLD32(s4, 0x58) = FLD32(s4, 0x58) & 0xFFDFFFFF;
        s0[0x1F] = s0[0x1C];
        s0[0x20] = s0[0x1D];
        s0[0x21] = s0[0x1E];
        s1 = 0x6A;
        *o1 = 0x4B;
        *o2 = 0x11;
        goto end;
    case 10:
        s2 = 1;
        FLD32(s4, 0x58) = FLD32(s4, 0x58) | 0x10;
        s1 = 0x6B;
        s0[0x1F] = 0x96;
        s0[0x20] = 0x96;
        s0[0x21] = 0x96;
        s0[0x26] = 0x96;
        s4[0x5E] = 0;
        s4[0x5D] = 0;
        s4[0x5C] = 0;
        FLD32(s4, 0x58) = FLD32(s4, 0x58) & ~8 & 0xFFDFFFFF;
        *o1 = 0x4B;
        *o2 = 0x12;
        goto end;
    case 80: case 81: case 82: case 83: case 84: case 85: case 86: case 87: case 88: case 89:
        s1 = 0x6C;
        switch (id - 0x50) {
        case 0:
            s2 = CheckKind2Kind3Events();
            goto reward;
        case 1:
            s2 = FireKind1EventForSlot();
            goto reward;
        case 2:
            s2 = FireNextKind2Event();
            goto reward;
        case 3:
            s2 = FireRandomKind4Event();
            goto reward;
        case 4:
            s2 = FireRandomKind5Event();
            goto reward;
        case 5:
            s2 = CheckKind6Event(amount - 0x82);
            if ((u16)s2 == 0) {
                goto fail;
            }
            c = (amount & 0xFFFF) - 0x83;
            if (c >= 0x19) {
                goto reward;
            }
            switch (c) {
            case 0:
                s5 = 7;
                break;
            case 1:
                s5 = 6;
                s1 = 0x7F;
                break;
            case 10:
                c = CurrentLevelNumber[0] - 3;
                if (c < 0x1A) {
                    if (c == 0 || c == 25) {
                        s1 = 0x86;
                    } else if (c == 9 || c == 16 || c == 17 || c == 18) {
                        s1 = 0x72;
                    }
                }
                break;
            case 11:
                c = CurrentLevelNumber[0] - 3;
                if (c < 0x1A) {
                    if (c == 0 || c == 25) {
                        s1 = 0x87;
                    } else if (c == 4 || c == 24) {
                        s1 = 0x88;
                    } else if (c == 1) {
                        s1 = 0x99;
                    }
                }
                break;
            case 24:
                c = CurrentLevelNumber[0];
                if (c == 0xA) {
                    s1 = 0x89;
                } else if (c == 5) {
                    s1 = 0x8F;
                } else if (c == 0xD) {
                    s1 = 0x8B;
                } else if (c == 0x19) {
                    s1 = 0x8D;
                } else {
                    goto reward_nocheck;
                }
                break;
            case 12:
                c = CurrentLevelNumber[0];
                if (c == 0xA) {
                    s1 = 0x8A;
                } else if (c == 5) {
                    s1 = 0x90;
                } else if (c == 0xD) {
                    s1 = 0x8C;
                } else if (c == 0x19) {
                    s1 = 0x8E;
                } else {
                    goto reward_nocheck;
                }
                break;
            case 15:
                c = CurrentLevelNumber[0];
                if (c == 0xF) {
                    s1 = 0x91;
                } else if (c == 6) {
                    s1 = 0x92;
                } else if (c == 0x1B) {
                    s1 = 0x93;
                } else if (c == 0x1C) {
                    s1 = 0x94;
                } else {
                    goto reward_nocheck;
                }
                break;
            case 22:
                c = CurrentLevelNumber[0];
                if (c == 0xE) {
                    s1 = 0x95;
                } else if (c == 5) {
                    s1 = 0x98;
                } else if (c == 0x16) {
                    s1 = 0x96;
                } else if (c == 0x17) {
                    s1 = 0x97;
                } else {
                    goto reward_nocheck;
                }
                break;
            default:
                break;
            }
            goto reward;
        case 6:
            s2 = FireKind7Event(amount);
            goto reward;
        case 7:
            s2 = FireKind1EventMarker();
            goto reward;
        case 8:
            s2 = FireRandomKind0Event();
            goto reward;
        default:
            s2 = FireNextKind0Event();
            if ((u16)s2 == 0) {
                goto fail;
            }
            c = CurrentLevelNumber[0];
            if (c == 2 || c == 9) {
                s1 = 0x81;
            } else {
                goto reward_nocheck;
            }
            goto reward;
        }
    reward:
        if ((u16)s2 == 0) {
            goto fail;
        }
    reward_nocheck:
        if ((u16)s2 == 0) {
            goto fail;
        }
        *o1 = 0x4B;
        *o2 = 0xD;
        if ((s16)s5 == -1) {
            s5 = 0;
        }
        goto done;
    fail:
        if (id == 0x59) {
            goto end;
        }
        *o2 = 0xE;
        s2 = 1;
        s1 = 0x68;
        s0[0x26] = s0[0x26] + 5;
        s5 = 4;
        if (s0[0x26] > 0x64) {
            s0[0x26] = 0x64;
        }
        FLD32(s4, 0x58) = FLD32(s4, 0x58) & 0xFFDFFFFF;
        goto end;
    set_m2:
        *o1 = -2;
        *o2 = 0xD;
        goto end;
    default:
        break;
    }
end:
done:
    if ((u16)s2 == 0) {
        return 0;
    }
    if ((s16)s5 != -1) {
        ShowMessageFor((u16)s5, 0x28);
    }
    if ((s16)s1 != -1) {
        StartSpinningModel((u16)s1);
    }
    return s2 & 0xFFFF;
}

// 0x800B7448
/* Remaps a pickup id by the round: ids 16 and 19 become 0x20 (when the round is 0 only while MissionsDone < 5), 21, 34, 53..55, 57
 * become 0x20 in rounds 0 and up, 20, 22, 23, 25, 27, 29, 33 become 0x20 from round 1, 9 becomes 7 (round 0 up) and 10 becomes 7
 * (from round 1); when the id was remapped and a slot p is given, ids 7 and 0x20 are stored there (halfword 0x12 = 1, byte 0xF =
 * the id). Returns the (possibly new) id. */
u32 RemapPickupIdByRound(u8 *p, u32 id)
{
    int a2 = -1;
    int v1 = -1;
    u16 changed = 0;
    u32 a1 = id;

    switch ((u16)id < 0x5A ? (u16)id : -1) {
    case 16:
    case 19:
        if (AreaVariant[0] == 0) {
            a2 = MissionsDone < 5;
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
        if (a2 != -1 && AreaVariant[0] < a2) {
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
/* Applies the pickup record rec (id in byte 0xF, amount in halfword 0x12) to the player slot with ApplyPickupToPlayer; when it takes
 * effect stores the two result halfwords (message sprite and sound) in the object block o at 0x40 and 0x3C. Returns the result. */
u32 GivePickupRecord(FileSlot *player, u8 *unused, u8 *o, u8 *rec)
{
    s16 sound[2];
    u32 r = (u16)ApplyPickupToPlayer(player, rec[0xF], FLD16(rec, 0x12), &sound[0], &sound[1]);

    if (r != 0) {
        FLD16(o, 0x40) = sound[0];
        FLD16(o, 0x3C) = sound[1];
    }
    return r;
}

// 0x800B75A8
/* Keeps the object's height (word 4) at or below the ground: raises it to GetMessageVerticalOffset's floor when it is under it, else
 * lowers it to the ceiling GetMessageOffset - 0x200 when it is above that. */
void ClampObjectHeight(u8 *o)
{
    int h = GetMessageVerticalOffset((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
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
 * GetPlayerIfInHitBox finds the player inside and GivePickupRecord applies it the script of the record runs and the item turns into
 * state 0x1C), and 0x1C plays the spin-away animation for 21 frames (rises, rotates), then plays the sound, starts the sprite
 * message and finishes. While in a pick-up state the item is drawn (StartModelEffectThunk). */
int PickupLogicState(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    u8 *rec = (u8 *)FLD32(o, 0x34);
    u16 drawn = 0;
    u16 st;
    FileSlot *player;

    if ((FLD32(OverlayLoadArea, (s16)FLD16(o, 0x2A) * 4) & 0xF) == 0xF) {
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
        player = (FileSlot *)GetPlayerIfInHitBox((s32 *)o);
        if (player != NULL) {
            if ((u16)GivePickupRecord(player, o, o, rec) != 0) {
                StartObjectScript(o, ScriptSlotList, rec[0xC]);
                FLD16(o, 0x3E) = 0;
                FLD16(s, 0x32) = 0x1C;
            }
        }
        ClampObjectHeight(o);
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
                PlaySoundFlat(FLD16(o, 0x3C));
            }
            v = FLD16(o, 0x40);
            if (v == -2) {
                BreakModelIntoDebris(o, FLD32(o, 0x38));
                FLD32(rec, 0) = 0;
            } else {
                if (v != -1) {
                    CreateEffectEmitter(o, (u16)v);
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
        StartModelEffectThunk((u32)o, o, FLD16(rec, 0x10), 0);
    }
    return 0;
}

// 0x800B784C
/* State function of a hovering pickup: in state 3 remembers the height (halfword 0x40) and resets the phase (0x3E); runs the
 * pickup logic PickupLogicState; while idle spins the item (angles +0xC, +0x18, +0x10) and bobs it on a sine of the phase
 * (sine / 24 around the remembered height + 0x255). Returns the result of PickupLogicState (non-zero ends the item). */
int HoveringPickupState(FileSlot *s)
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
    r = PickupLogicState(s);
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
    sinv = (s16)SineTable[FLD16(o, 0x3E) & 0xFFF];
    FLD16(o, 0x3E) = (FLD16(o, 0x3E) + 0x1E) & 0xFFF;
    t = (s16)(sinv / 24);
    FLD32(o, 4) = (s16)FLD16(o, 0x40) + t + 0x255;
    return a2;
}

// 0x800B7960
/* State function of a falling pickup: lowers the item by a speed that depends on its height above the floor (GetMessageVerticalOffset:
 * 0x4C, 0x80, 0x99 or 0xCC per frame), runs the pickup logic, and when the item stopped (height unchanged) switches to the
 * hovering state function HoveringPickupState (state 3). Returns the result of PickupLogicState. */
int FallingPickupState(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    s32 y0 = FLD32(o, 4);
    int h = GetMessageVerticalOffset((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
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
    r = PickupLogicState(s);
    if ((s16)r != 0) {
        return (s16)r;
    }
    if (y0 == (s32)FLD32(o, 4)) {
        FLD16(s, 0x32) = 3;
        FLD32(s, 8) = (u32)HoveringPickupState;
    }
    return (s16)r;
}

// 0x800B7A40
/* Creates the pickup object for entry `idx` of the pickup table of a map piece (20 bytes per entry at piece + 0x248; the
 * entry must be active (byte 0xA >= 0x80) and pass IsInMissionProgressWindow on bytes 0xD / 0xE): allocates a slot with the state function
 * PickupStateFunctions[entry byte 9], links entry and slot, places the object in the map cell from the entry's offsets (halfwords 4 and
 * 6), puts it on the floor (or 0x500 below the ceiling when byte 0xB has bit 0x40), loads the model (halfword 0x10) and
 * puts the slot into the list. Returns the slot or NULL. */
FileSlot *CreatePickupObject(void *list, u8 *piece, u32 idx)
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
    if ((u16)IsInMissionProgressWindow(e[0xD], e[0xE]) == 0) {
        return NULL;
    }
    RemapPickupIdByRound(e, e[0xF]);
    slot = AllocFileSlot((FileCb)PickupStateFunctions[e[9]], -1);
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
    cell = GetObjectRecordAtPos(FLD32(o, 0), FLD32(o, 8));
    if (cell == NULL) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    if (e[0xB] & 0x40) {
        y = MsgOffset3(cell, FLD32(o, 0), FLD32(o, 8)) - 0x500;
    } else {
        y = GetMessageVerticalOffset(cell, FLD32(o, 0), FLD32(o, 8));
    }
    FLD32(o, 4) = y;
    FLD32(o, 0x38) = (u32)GetModelEntry(FLD16(e, 0x10));
    SetupModelPlacement(FLD16(e, 0x10), o);
    LookupActorCell(NULL, (Actor *)o, D_8008F320);
    RegisterActorInCell2((Actor *)o, FLD16(o, 0x3C));
    ClampObjectHeight(o);
    FLD16(o, 0x20) = 0;
    FLD16(o, 0x22) = 0;
    FLD16(o, 0x24) = 0;
    FLD16(o, 0x18) = 0;
    FLD16(o, 0x1A) = 0;
    FLD16(o, 0x1C) = 0;
    if (list != NULL) {
        InsertSlotAtFront(list, slot);
    }
    return slot;
}

// 0x800B7C9C
/* Spawns all pickups of a map piece: refreshes the level state (UpdateLevelState), then creates the object of every entry of
 * the piece's pickup table, from the last to the first (CreatePickupObject with the list D_800D2AA4). */
void SpawnPiecePickups(u8 *piece)
{
    s16 i;

    UpdateLevelState();
    i = (s16)FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A);
    if (i <= 0) {
        return;
    }
    i--;
    for (;;) {
        s16 cur = i;

        CreatePickupObject(D_800D2AA4, piece, (u16)cur);
        if (!(cur > 0)) {
            break;
        }
        i = cur - 1;
    }
}

// 0x800B7D14
/* Looks for a pickup entry of kind 2 in the piece's table (from the last to the first), turns it into a normal active entry
 * (kind 0, flags 0x80), spawns its object (CreatePickupObject) and puts it at the position pos. Returns 1 when one was placed. */
u32 SpawnDeferredPickup(u8 *piece, s32 *pos)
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
            slot = CreatePickupObject(D_800D2AA4, piece, (u16)i);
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
u32 IsValidPickupIndex(void *unused, u8 *obj, u32 idx, const void *name)
{
    return (u16)idx < FLD16(FLD32(FLD32(FLD32(obj, 0x10), 0x228), 4), 0x5A);
}

// 0x800B7E40
/* Script command: adds command[2] to the activity byte (0xA) of pickup entry command[1] of the map piece; when it reaches
 * 0x80 the entry's object is woken (state 0x1A) or created (CreatePickupObject). Returns 3. */
int ScriptPickupActivityAdd(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F330) == 0) {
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
    CreatePickupObject(D_800D2AA4, piece, cmd[1]);
    return 3;
}

// 0x800B7F14
/* Script command: subtracts command[2] from the activity byte of pickup entry command[1]; when it falls below 0x80 the entry's
 * object (if any) goes to state 0x19. Returns 3. */
int ScriptPickupActivitySub(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F33C) == 0) {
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
int ScriptPickupActivitySet(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F348) == 0) {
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
                CreatePickupObject(D_800D2AA4, piece, cmd[1]);
            }
        }
    } else if (old >= 0x80 && slot != 0) {
        FLD16(slot, 0x32) = 0x19;
    }
    return 3;
}

// 0x800B80A0
/* Script command: moves the object of pickup entry command[1] (if it exists) to a random spot near the script's object
 * (x, z within 450 units from -0xDE, y + 0x200) and refreshes it (LookupActorCell, RegisterActorInCell). Returns 3. */
int ScriptMovePickupNearby(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u32 slot;
    u8 *t;
    u16 r1, r2;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F354) == 0) {
        return 3;
    }
    slot = FLD32((u8 *)FLD32(piece, 0x248) + cmd[1] * 20, 0);
    if (slot == 0) {
        return 3;
    }
    t = (u8 *)FLD32(slot, 0x38);
    r1 = GetRandomNumber();
    FLD32(t, 0) = FLD32(obj, 0x14) - 0xDE + (u16)(r1 % 450);
    FLD32(t, 4) = FLD32(obj, 0x18) + 0x200;
    r2 = GetRandomNumber();
    FLD32(t, 8) = FLD32(obj, 0x1C) - 0xDE + (u16)(r2 % 450);
    LookupActorCell(NULL, (Actor *)t, D_8008F364);
    RegisterActorInCell2((Actor *)t, 0);
    return 3;
}

// 0x800B81F8
/* Condition of a script test on a pickup entry: mode 0 = value non-zero, 1 = value zero, 2 = the entry is active (byte 0xA
 * >= 0x80), 3 = it is inactive; any other mode is true. */
u32 TestPickupEntry(u32 mode, u32 value, u8 *e)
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
/* Script condition: tests pickup entry command[1] with the mode command[2] (TestPickupEntry on the entry's slot pointer);
 * returns 3 (go on) when it holds or the entry does not exist, else 1 (wait). */
int ScriptWaitPickupTest(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F378) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    if ((u16)TestPickupEntry(cmd[2], FLD32(e, 0), e) == 0) {
        return 1;
    }
    return 3;
}

// 0x800B82F4
/* Script condition like ScriptWaitPickupTest but returns 2 (branch) when the test holds, else 3 (go on). */
int ScriptBranchPickupTest(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F384) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    if ((u16)TestPickupEntry(cmd[2], FLD32(e, 0), e) == 0) {
        return 3;
    }
    return 2;
}

// 0x800B8388
/* Script command: gives the player the pickup with the id command[1] (remapped by the round, RemapPickupIdByRound) and the amount
 * command[2] (ApplyPickupToPlayer), when a player exists. Returns 3. */
int ScriptGivePickup(const u8 *cmd, Fsm *f)
{
    s16 out[2];

    if (CurrentScene[0] != NULL) {
        u32 id = RemapPickupIdByRound(NULL, cmd[1]);

        ApplyPickupToPlayer((FileSlot *)CurrentScene[0], (u16)id, cmd[2], &out[0], &out[1]);
    }
    return 3;
}

// 0x800B83F4
/* Script command: switches the game flag bit cmd[1] of GameFlags off (cmd[2] == 0) or on. Flag 0x40 in game mode 9 re-sets
 * the player up (SetupPlayer with the difficulty EffectModeBits & 3); a pending flag 0x1000 runs ResetActorKindRecord for the player object
 * and is cleared. Returns 3. */
int ScriptSetGameFlag(const u8 *cmd, Fsm *f)
{
    if (cmd[2] == 0) {
        GameFlags = GameFlags & ~(1 << cmd[1]);
    } else {
        GameFlags = GameFlags | (1 << cmd[1]);
    }
    if ((1 << cmd[1]) == 0x40 && CurrentLevelNumber[0] == 9) {
        SetupPlayer(CurrentScene[0], EffectModeBits[0] & 3);
    }
    if (GameFlags & 0x1000) {
        ResetActorKindRecord((Actor *)FLD32((u8 *)CurrentScene[0], 0x38));
        GameFlags = GameFlags & ~0x1000;
    }
    return 3;
}

// 0x800B84F8
/* Halfword 0 of the 40 byte record idx of the table ShotDamageRecords. */
s16 GetShotDamageIndex(s16 idx)
{
    return *(s16 *)((u8 *)ShotDamageRecords + idx * 40);
}

// 0x800B8520
/* Initialises a slot's object: clears the words 0x48 and the halfwords 0x3C / 0x3E and points word 0x44 at the 40 byte record
 * ProjectileKinds[slot byte 0x36]. */
void InitSlotObject(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);

    FLD32(o, 0x48) = 0;
    FLD16(o, 0x3C) = 0;
    FLD16(o, 0x3E) = 0;
    FLD32(o, 0x44) = (u32)ProjectileKinds + *((u8 *)s + 0x36) * 40;
}

// 0x800B8558
/* Applies a hit (record rec: type halfword 0, words 4 and 8 = attacker slot data, offset 0xC = position) with the attack
 * definition `att` to the victim slot `vs` (object vo): the damage is byte 0x13 of the attack for enemies (slot class 0x12xx),
 * else halfword 0xE; against enemies the id 0x77 / 0x79 / 0x78 / 0x7A weapons add a quarter when the attacker's flags
 * match. Tells the attacker (ApplyHit, with a bonus pickup in some cases), spawns hit effects (ApplyAreaDamage,
 * CreateEffectEmitter) for enemies, plays the attack sound / sprite and script triggers (CheckEdgeModelRecords, FireTriggerPair), and
 * starts the victim's hit reaction (StopAllSourceSounds, CreateEffectEmitter, PlaySoundWithPitchSpread). */
void ApplyHitRecord(u32 *rec, FileSlot *vs, u8 *vo, u8 *att)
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
            if ((GameFlags & 0x100) && (FLD16(attacker, 0x36) & 0xFF00) == 0x500 && FLD16(att, 0x10) == 4) {
                s16 out[2];

                ApplyPickupToPlayer((FileSlot *)CurrentScene[0], 0x55, 0x84, &out[0], &out[1]);
            }
            ApplyHit(attacker, vs, (u16)dmg, 5);
        }
        if (isEnemy && (FLD16(att, 0xC) & 0x100)) {
            s32 p[3];

            ApplyAreaDamage(vs, vo, 0xA00, (u16)dmg, 0);
            p[0] = FLD32(vo, 0);
            p[1] = FLD32(vo, 4);
            p[2] = FLD32(vo, 8);
            CreateEffectEmitter(p, 0x40);
            p[1] = p[1] + 0x200;
            CreateEffectEmitter(p, 0x42);
            CreateEffectEmitter(p, 0x42);
        }
        if (rec[1] != 0) {
            if (FLD16(att, 0xC) & 0x40) {
                CheckEdgeModelRecords(rec + 3, (s16)FLD16(att, 0x1C));
            }
            if (FLD16(att, 0xC) & 0x20) {
                if (FLD32(vo, 0x2C) != 0) {
                    FireTriggerPair((u32)vs, 0x100, 0, NULL, (u8 *)rec[1], (u8 *)FLD32(vo, 0x2C));
                }
            }
        }
    }
    if (flag6 == 0) {
        StopAllSourceSounds(vo);
    }
    if (FLD16(att, 0x1E) != 0) {
        CreateEffectEmitter(rec + 3, FLD16(att, 0x1E));
    }
    if ((s16)FLD16(att, 0x20) != 0) {
        PlaySoundWithPitchSpread((const s32 *)vo, FLD16(att, 0x20), 0, 0x96);
    }
}

// 0x800B88B8
/* Particle update, grey puff: on the first frame (flag 4 of halfword 0x2A) sets colour 0x8C, a random angle (0xC), size 0x49 and
 * life 0xF; every frame turns by 0x12C, moves with the camera (x, y, z minus MoveStepX / A4 / A8) and darkens by 5.
 * Returns 1 (alive). */
u32 ParticleGreyPuff(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x8C;
        p[0x19] = 0x8C;
        p[0x1A] = 0x8C;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x49;
        FLD16(p, 0x12) = 0x49;
        p[0x28] = 0xF;
        p[0x29] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x12C) & 0xFFF;
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    p[0x18] = p[0x18] - 5;
    p[0x19] = p[0x19] - 5;
    p[0x1A] = p[0x1A] - 5;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B89B8
/* Particle update, bright spark: on the first frame sets a random yellowish colour (0xC4.. / 0x80.. + rand & 0x1F), size 0x55
 * and life 0x1F; every frame a random angle, moves with the camera and fades (-6, -4, -4). Returns 1. */
u32 ParticleBrightSpark(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = (GetRandomNumber() & 0x1F) + 0xC4;
        p[0x19] = (GetRandomNumber() & 0x1F) + 0x80;
        p[0x1A] = (GetRandomNumber() & 0x1F) + 0x80;
        FLD16(p, 0x10) = 0x55;
        FLD16(p, 0x12) = 0x55;
        p[0x28] = 0x1F;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x29] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    p[0x18] = p[0x18] - 6;
    p[0x19] = p[0x19] - 4;
    p[0x1A] = p[0x1A] - 4;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B8AD0
/* Particle update, flash: the first frame only sets the flags 0xC; later it clears flag 8, darkens (-10, -5, -5) and moves with the
 * camera. Returns 1. */
u32 ParticleFlash(u8 *p)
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
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B8B6C
/* Particle update, shrinking smoke: the first frame only sets flag 4; later it darkens by 2, turns by 0x12C, sets the size from
 * the remaining life (0x20 - byte 0x28) * 16 and drifts with the camera plus a random jitter. Returns 1. */
u32 ParticleShrinkingSmoke(u8 *p)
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
        r = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 0) = FLD16(p, 0) - (MoveStepX - r);
        r = GetRandomNumber() & 0x3F;
        FLD16(p, 2) = FLD16(p, 2) - (MoveStepY + r);
        r = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ - r);
    }
    return 1;
}

// 0x800B8C64
/* Particle update, glow: the first frame sets size 0x80, life 0xF and grey 0xA0, flags 5; later it sets flag 2, moves with the
 * camera and colours it with life * 8 + rand & 0xF per channel. Returns 1. */
u32 ParticleGlow(u8 *p)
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
        FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
        FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
        s0 = p[0x28] << 3;
        FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
        p[0x18] = s0 + (GetRandomNumber() & 0xF);
        p[0x19] = s0 + (GetRandomNumber() & 0xF);
        p[0x1A] = s0 + (GetRandomNumber() & 0xF);
    }
    return 1;
}

// 0x800B8D68
/* Tests the 4 byte list for the byte 0x36 of the slot: returns 1 when it is in the list, else 1 only when no entry of the list
 * is free (0xFF), i.e. 0 when a free entry exists... (returns whether the list holds no free entry). */
u32 IsSlotKindListed(u8 *list, FileSlot *s)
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
/* Particle set-up: takes the next angle of the running counter ParticleAngleCounter (+0x100, 12 bit), clears the offsets, life 0xF, flag 4. */
void InitParticleAngle(u8 *p)
{
    ParticleAngleCounter = (ParticleAngleCounter + 0x100) & 0xFFF;
    FLD16(p, 0xC) = ParticleAngleCounter;
    FLD16(p, 0x1C) = 0;
    FLD16(p, 0x1E) = 0;
    FLD16(p, 0x20) = 0;
    p[0x28] = 0xF;
    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
}

// 0x800B8DF8
/* Particle update, expanding ring: moves with half the camera movement and sets the size to 0x200 / (0x10 - life). */
void ParticleExpandingRing(u8 *p)
{
    int a1 = 0x200 / (0x10 - p[0x28]);

    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 1);
    FLD16(p, 0x10) = a1;
    FLD16(p, 0x12) = a1;
}

// 0x800B8E88
/* Clears the counter EffectCounter. */
void ResetEffectCounter(void)
{
    EffectCounter = 0;
}

// 0x800B8E98
/* Returns the counter EffectCounter. */
s16 GetEffectCounter(void)
{
    return EffectCounter;
}

// 0x800B8EA8
/* Counts EffectCounter up when it is below 2 and returns 1, else returns 0. */
u32 TryIncrementEffectCounter(void)
{
    if ((s16)GetEffectCounter() < 2) {
        EffectCounter = EffectCounter + 1;
        return 1;
    }
    return 0;
}

// 0x800B8EFC
/* Counts EffectCounter down while it is positive. */
void DecrementEffectCounter(void)
{
    if ((s16)EffectCounter > 0) {
        EffectCounter = EffectCounter - 1;
    }
}

// 0x800B8F28
/* Clears the counter EffectCounter and the word D_800D15B8. */
void ResetEffectCounters(void)
{
    ResetEffectCounter();
    D_800D15B8 = 0;
}

// 0x800B8F50
/* Particle update, ring flash (colour variant 1): expands like ParticleExpandingRing; colours: red = life * 14 + rand & 0x1F, green and
 * blue = (life * 14 & 0xFF) / 4 + rand & 0x1F. Returns 1. */
u32 ParticleRingFlash1(u8 *p)
{
    u32 s0;

    ParticleExpandingRing(p);
    s0 = (p[0x28] * 7) << 1;
    p[0x18] = s0 + (GetRandomNumber() & 0x1F);
    s0 = (u8)s0 >> 2;
    p[0x19] = s0 + (GetRandomNumber() & 0x1F);
    p[0x1A] = s0 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B8FD0
/* Particle update, ring flash (colour variant 2): red and green = quarter of life * 14 + rand & 0x1F, blue = life * 14 + rand &
 * 0x1F. Returns 1. */
u32 ParticleRingFlash2(u8 *p)
{
    u32 s1, s0;

    ParticleExpandingRing(p);
    s1 = (p[0x28] * 7) << 1;
    s0 = (u8)s1 >> 2;
    p[0x18] = s0 + (GetRandomNumber() & 0x1F);
    p[0x19] = s0 + (GetRandomNumber() & 0x1F);
    p[0x1A] = s1 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B905C
/* Particle update, ring flash (colour variant 3): red = half, green = full, blue = quarter of life * 12 plus rand & 0x3F. Returns 1. */
u32 ParticleRingFlash3(u8 *p)
{
    u32 s0, s1;

    ParticleExpandingRing(p);
    s0 = (p[0x28] * 3) << 2;
    s1 = (u8)s0;
    p[0x18] = (s1 >> 1) + (GetRandomNumber() & 0x3F);
    p[0x19] = s0 + (GetRandomNumber() & 0x3F);
    p[0x1A] = (s1 >> 2) + (GetRandomNumber() & 0x3F);
    return 1;
}

// 0x800B90EC
/* Particle update, ring flash (colour variant 4): red and green = life * 14 + rand & 0x1F, blue = quarter of it + rand & 0x1F.
 * Returns 1. */
u32 ParticleRingFlash4(u8 *p)
{
    u32 s0;

    ParticleExpandingRing(p);
    s0 = (p[0x28] * 7) << 1;
    p[0x18] = s0 + (GetRandomNumber() & 0x1F);
    p[0x19] = s0 + (GetRandomNumber() & 0x1F);
    p[0x1A] = ((u8)s0 >> 2) + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B916C
/* Sets the particle colour D_800D1B84..86 from the three bytes at rgb. */
void SetParticleColour(const u8 *rgb)
{
    D_800D1B84 = rgb[0];
    D_800D1B85 = rgb[1];
    D_800D1B86 = rgb[2];
}

// 0x800B9198
/* Copies the colour D_800D1B88..8A to the particle colour D_800D1B84..86 (the last store is in the following fragment
 * SetColourBlue of the original, which is a mis-split label). */
void CopyParticleColour(void)
{
    D_800D1B84 = D_800D1B88;
    D_800D1B85 = D_800D1B89;
    D_800D1B86 = D_800D1B8A;
}

// 0x800B91C0
/* Tail of CopyParticleColour (store of the blue byte); the symbol name is a wrong Ghidra label. */
void SetColourBlue(u8 b)
{
    D_800D1B86 = b;
}

// 0x800B91D0
/* Particle update, sparkle: the first frame sets colour (the colour D_800D1B84..86 for flag 0x40, else 0x80, 0xA0, 0xFF), size
 * 0x80, a random angle and life 0xA; every frame turns the angle (by rand with flag 0x40, else 0xC8) and drifts with half the
 * camera movement. Returns 1. */
u32 ParticleSparkle(u8 *p)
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
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x28] = 0xA;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 1);
    return 1;
}

// 0x800B933C
/* Particle update, burst flash: the first frame sets colour (0xFF, 0x50, 0x50), size 0x200, texture 0x3E, angle 0x400 and life 2;
 * every frame the angle 0xC is randomised. Returns 1. */
u32 ParticleBurstFlash(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xFF;
        p[0x19] = 0x50;
        p[0x1A] = 0x50;
        FLD16(p, 0x10) = 0x200;
        FLD16(p, 0x12) = 0x200;
        p[0x29] = 0x3E;
        FLD16(p, 8) = 0x400;
        p[0x28] = 2;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800B93C8
/* Particle update, sparkle with slow drift (like ParticleSparkle, flag 0x40 colour (0x80, 0xC8, 0xFF)); every frame turns the
 * angle and drifts with a quarter of the camera movement. Returns 1. */
u32 ParticleSparkleDrift(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        if (FLD16(p, 0x2A) & 0x40) {
            p[0x18] = 0x80;
            p[0x19] = 0xC8;
            p[0x1A] = 0xFF;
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
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x28] = 0xA;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 2);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 2);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 2);
    return 1;
}

// 0x800B9518
/* Particle update, sparkle with a short life: runs ParticleSparkle and on the first frame sets size 0x80 and life 0x20.
 * Returns 1. */
u32 ParticleSparkleShortLife(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkle(p);
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x28] = 0x20;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B957C
/* Particle update, sparkle: ParticleSparkle with size 0x200 and life 0x1C on the first frame. Returns 1. */
u32 ParticleSparkleLarge(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkle(p);
        FLD16(p, 0x10) = 0x200;
        FLD16(p, 0x12) = 0x200;
        p[0x28] = 0x1C;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B95E0
/* Particle update, sparkle: ParticleSparkle with size 0x80 and life 0x18 on the first frame. Returns 1. */
u32 ParticleSparkleSmall(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkle(p);
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x28] = 0x18;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B9644
/* Particle update, shrinking sparkle (life 7): colour and angle like ParticleSparkleDrift; every frame halves the size, adds 1 and drifts
 * with half the camera movement. Returns 1. */
u32 ParticleShrinkingSparkle(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        if (FLD16(p, 0x2A) & 0x40) {
            p[0x18] = 0x80;
            p[0x19] = 0xC8;
            p[0x1A] = 0xFF;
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
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x28] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0x10) = ((s16)FLD16(p, 0x10) >> 1);
    FLD16(p, 0x12) = ((s16)FLD16(p, 0x12) >> 1);
    FLD16(p, 0x10) = FLD16(p, 0x10) + 1;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 1;
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 1);
    return 1;
}

// 0x800B97CC
/* Particle update, fading spark: the first frame sets colour (0x80, 0xA0, 0xFF), size 0x80, texture 0x43 and life 0x10; in the
 * last 9 frames the colour fades (red -12, green -16, blue -25); the angle turns by rand. Returns 1. */
u32 ParticleFadingSpark(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x80;
        p[0x19] = 0xA0;
        p[0x1A] = 0xFF;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x29] = 0x43;
        p[0x28] = 0x10;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (p[0x28] < 0xA) {
        p[0x18] = p[0x18] - 0xC;
        p[0x1A] = p[0x1A] - 0x19;
        p[0x19] = p[0x19] - 0x10;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    return 1;
}

// 0x800B9898
/* Particle update, falling ember (life 0x10): the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F),
 * a random angle, size 0x1A and texture 6; every frame the angle turns by 0x190, the spin by 0xC8, the y velocity drops by 4
 * (down to -39) and the colour is life * 3 / life * 4 / life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingEmber(u8 *p)
{
    s32 t;

    if (!(FLD16(p, 0x2A) & 4)) {
        t = 0xF;
        FLD16(p, 0x1C) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x3C - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x20) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x1A;
        FLD16(p, 0x12) = 0x1A;
        p[0x28] = 0x10;
        p[0x29] = 6;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if ((s16)FLD16(p, 0x1E) >= -0x27) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 4;
    }
    p[0x18] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x19] = (p[0x28] << 2) + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B99D0
/* Particle update, large falling ember (life 0x10, size 0x2A, texture 0x33): random velocities in -16..15, random angles; every
 * frame the angle turns by 0x190, the spin by 0xC8, the y velocity drops by 2 (down to -20), the particle follows the camera
 * and the colour is life * 12 / life * 12 / life * 14 plus rand & 0x1F. Returns 1. */
u32 ParticleLargeFallingEmber(u8 *p)
{
    s32 t;

    if (!(FLD16(p, 0x2A) & 4)) {
        t = 0xF;
        FLD16(p, 0x1C) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x20) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 8) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x28] = 0x10;
        p[0x29] = 0x33;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if ((s16)FLD16(p, 0x1E) >= -0x13) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 2;
    }
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    p[0x18] = p[0x28] * 12 + (GetRandomNumber() & 0x1F);
    p[0x19] = p[0x28] * 12 + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 14 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B9B68
/* Particle update, animated 4 frame sprite: the first frame sets angles 0x400, size 0x80 x 0x40, life 4, flags 4 and remembers the
 * global frame phase D_800D28AA in the halfword 0x22; every frame the texture is 0x46 + ((D_800D28AA + phase) & 3) and the
 * particle follows the camera movement. Returns 1. */
u32 ParticleAnimatedSprite(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 8) = 0x400;
        FLD16(p, 0xC) = 0x400;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 4;
        FLD16(p, 0x2A) = 0;
        p[0x29] = D_800D28AA + 0x46;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        FLD16(p, 0x22) = D_800D28AA;
    }
    p[0x29] = ((D_800D28AA + p[0x22]) & 3) + 0x46;
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B9C3C
/* Particle update: only sets the "initialised" flag 4 on the first frame. Returns 1. */
u32 ParticleInitOnly(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    return 1;
}

// 0x800B9C60
/* Particle update, spinning white sprite: the first frame sets size 0x100, texture 1, white colour and flags 6; every frame the
 * angle turns by 0x80 and the particle drifts with a quarter of the camera movement. Returns 1. */
u32 ParticleSpinningSprite(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x29] = 1;
        p[0x18] = 0xFF;
        p[0x19] = 0xFF;
        p[0x1A] = 0xFF;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 6;
    }
    FLD16(p, 0xC) = FLD16(p, 0xC) + 0x80;
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 2);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 2);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 2);
    return 1;
}

// 0x800B9D00
/* Allocates a particle of the actor particle list (AllocParticle, arguments passed through) and initialises it: colour grey 0x80,
 * position, angles and velocities zero, flags 2. Returns the particle (NULL when none is free). */
u8 *AllocActorParticle(Actor *a, void *list)
{
    u8 *p = (u8 *)AllocParticle(a, list);

    if (p != NULL) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 2;
    }
    return p;
}

// 0x800B9D68
/* Draws an actor particle list (probably): without a texture asks for the unknown offset of texture page 6, lets
 * UpdateParticleChain run the particle function of the descriptor behind desc+0x44, draws the particles (DrawParticleChain) and clears
 * the camera movement MoveStepX..A8. */
void DrawActorParticles(Actor *a, void *tex, void *list, u8 *desc)
{
    if (tex == NULL) {
        tex = GetTextureOffset(6);
    }
    UpdateParticleChain(list, *(u32 (**)(Particle *))((u8 *)FLD32(desc, 0x44) + 8));
    DrawParticleChain(a, tex, list);
    MoveStepX = 0;
    MoveStepY = 0;
    MoveStepZ = 0;
}

// 0x800B9DFC
/* State function of a thrown projectile / spark object (probably): states 3 -> 0x1B (flight, timer 0x28), 0x1B counts the timer
 * D_3E down while the velocity halfwords 0x1C / 0x18 settle to zero, then 0x1F (hit result handling through MoveActorOfSlot and
 * ApplyHitRecord; hitting the player's object sets the stun timer 0x90 to 0xC8 unless in the cutscene modes) and finally returns 2
 * from state 0x1F when the particle list is empty. Draws the particle list with DrawActorParticles. Returns 0 (running) or 2 (done). */
u32 ThrownProjectileState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s1;
    u8 *s2 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    s32 v;

    if (st == 0x1B) {
        goto timer;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        goto start;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) != 0) {
            goto draw;
        }
        return 2;
    }
    goto draw;

start:
    FLD16(s1, 0x3E) = 0x28;
    FLD16(f, 0x32) = 0x1B;
    ClearParticleList(s4);
timer:
    if ((s16)FLD16(s1, 0x3E) > 0) {
        FLD16(s1, 0x3E) = FLD16(s1, 0x3E) - 1;
    }
    v = (s16)FLD16(s0, 0x1C);
    if (v != 0) {
        if (v < 0) {
            FLD16(s0, 0x1C) = v + 1;
            if ((s16)(v + 1) > 0) {
                FLD16(s0, 0x1C) = 0;
            }
        } else {
            FLD16(s0, 0x1C) = v - 1;
            if ((s16)(v - 1) < 0) {
                FLD16(s0, 0x1C) = 0;
            }
        }
    }
    v = (s16)FLD16(s0, 0x18);
    if (v != 0) {
        if (v < 0) {
            FLD16(s0, 0x18) = v + 1;
            if ((s16)(v + 1) > 0) {
                FLD16(s0, 0x18) = 0;
            }
        } else {
            FLD16(s0, 0x18) = v - 1;
            if ((s16)(v - 1) < 0) {
                FLD16(s0, 0x18) = 0;
            }
        }
    }
    if ((s16)FLD16(s1, 0x3E) <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
    MoveActorOfSlot(f, (Actor *)s0, &out);
    AllocActorParticle((Actor *)s0, s4);
    AllocActorParticle((Actor *)s0, s4);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s0, s2);
        if ((void *)out.f08 == (void *)CurrentScene[0]) {
            s2 = (u8 *)FLD32(out.f08, 0x38);
            if (D_800D2927 == 0 && (EffectModeBits[0] & 3) != 1) {
                if (FLD16(s2, 0x90) == 0) {
                    CreatePlayerGlow();
                }
                FLD16(s2, 0x90) = 0xC8;
            }
        }
        FLD16(f, 0x32) = 0x1F;
    }
    FLD16(s0, 0x20) = 0;
    FLD16(s0, 0x22) = 0;
    FLD16(s0, 0x24) = 0;
draw:
    DrawActorParticles((Actor *)s0, NULL, s4, s1);
    return 0;
}

// 0x800BA058
/* Homing steering for a projectile (probably): finds the target position of the slot s (player object field 0x68 for class
 * 0x100, field 0x38 of the block for class 0x500; position at +0x1178), builds the direction p -> target scaled to length 204
 * (largest component), clamps the correction against the current velocity (halfwords 0x18..0x1C) to +-16 per axis, adds it and
 * clamps the velocity to +-0xCC. p is the position (3 words). */
void SteerHomingProjectile(u8 *p, FileSlot *s)
{
    s32 d[3];
    s32 t[3];
    s32 q[3];
    s32 m, ax, ay, az, k;
    u8 *rec;
    s32 c;

    switch (FLD16(s, 0x36) & 0xFF00) {
    case 0x100:
        rec = (u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x68);
        break;
    case 0x500:
        rec = (u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x38);
        break;
    default:
        return;
    }
    d[0] = (s32)FLD32(rec, 0x1178) - (s32)FLD32(p, 0);
    d[1] = (s32)FLD32(rec, 0x117C) - (s32)FLD32(p, 4);
    d[2] = (s32)FLD32(rec, 0x1180) - (s32)FLD32(p, 8);

    ax = d[0] < 0 ? -d[0] : d[0];
    ay = d[1];
    if (ay < 0 ? -ay >= ax : ay >= ax) {
        m = d[1];
    } else {
        m = d[0];
    }
    if (m < 0) {
        m = -m;
    }
    az = d[2];
    if (az < 0 ? -az >= m : az >= m) {
        m = az;
    } else {
        ax = d[0] < 0 ? -d[0] : d[0];
        ay = d[1];
        if (ay < 0 ? -ay >= ax : ay >= ax) {
            m = d[1];
        } else {
            m = d[0];
        }
    }
    if (m < 0) {
        m = -m;
    }
    if (m == 0) {
        return;
    }
    for (k = 0; k < 3; k++) {
        t[k] = (s32)FLD32(p, k * 4) + d[k] * 204 / m;
    }
    q[0] = (s32)FLD32(p, 0) + (s16)FLD16(p, 0x18);
    q[1] = (s32)FLD32(p, 4) + (s16)FLD16(p, 0x1A);
    q[2] = (s32)FLD32(p, 8) + (s16)FLD16(p, 0x1C);
    for (k = 0; k < 3; k++) {
        c = t[k] - q[k];
        if (c > 16) {
            c = 16;
        } else if (c < -16) {
            c = -16;
        }
        FLD16(p, 0x18 + k * 2) = FLD16(p, 0x18 + k * 2) + c;
    }
    for (k = 0; k < 3; k++) {
        c = (s16)FLD16(p, 0x18 + k * 2);
        if (c < -0xCC) {
            c = -0xCC;
        } else if (c > 0xCC) {
            c = 0xCC;
        }
        FLD16(p, 0x18 + k * 2) = c;
    }
}

// 0x800BA4CC
/* Calls AddStatusEffect (step 1) for the id x with the flag word and the counter byte block (+0x28 / +0x38) of the player record
 * (field 0x64 of the current scene object block). */
void AddPlayerStatusEffect(s16 x)
{
    u8 *rec = (u8 *)FLD32((u8 *)CurrentScene[0]->field38, 0x64);

    AddStatusEffect(1, x, (u32 *)(rec + 0x28), rec + 0x38);
}

// 0x800BA50C
/* State function of a homing missile object (probably): state 3 sets the colour bytes 0x4C..0x4F (0xFE/0xFF by the player's
 * flag 0x40), starts the particle list and pushes the lifetime 0x14; state 0x1B counts the lifetime down (-> 0x1F), steers to the
 * target found by FindTargetForObject (SteerHomingProjectile) or to the player and detonates within a distance of 0x200 of him; it moves with
 * MoveActorOfSlot, leaves a trail particle, and on a hit reacts by the hit object class (0x500 enemy object list, 0x300 / 0x900
 * blocks hit with ApplyHit, otherwise a wall: reflects half of the speed, snaps to the floor / ceiling with GetMessageOffset /
 * GetMessageTargetHeight). State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 HomingMissileState(FileSlot *f)
{
    u8 *s2 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s2;
    u8 *fp = s2 + 0x48;
    u8 *s6 = (u8 *)FLD32(s2, 0x44);
    u8 *s3 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *s4 = s3;
    u16 flagB = (FLD16(s6, 0xC) >> 9) & 1;
    u16 s7 = (FLD16(f, 0x36) & 0xFF00) == 0x1200;
    u8 *s5;
    u16 hit, tmp;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *a;
    s32 t, cur, r;
    u32 i;

    if (st == 0x1B) {
        goto life;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        goto start;
    }
    if (st == 0x1F) {
        goto finish;
    }
    goto draw;

start:
    FLD16(f, 0x32) = 0x1B;
    s2[0x4C] = (FLD32(s3, 0x58) & 0x40) ? 0xFE : 0xFF;
    s2[0x4D] = 0xFF;
    s2[0x4E] = 0xFF;
    s2[0x4F] = 0xFF;
    ClearParticleList(fp);
    if (s7) {
        CreateOrbitingSparks(s0);
        FLD16(s2, 0x3E) = 0;
    }
    FLD32(f, 0xC + FLD16(f, 0x30) * 4) = 0x14;
    FLD16(f, 0x30) = FLD16(f, 0x30) + 1;
life:
    tmp = FLD16(f, 0x30);
    FLD16(f, 0x30) = tmp - 1;
    t = (s32)FLD32(f, 0xC + (u16)(tmp - 1) * 4);
    if (t > 0) {
        t = t - 1;
    }
    FLD16(f, 0x30) = tmp;
    FLD32(f, 0xC + (u16)(tmp - 1) * 4) = t;
    if (t <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
    if (s2[0x4C] == 0xFE) {
        s5 = NULL;
    } else {
        s5 = (u8 *)FindTargetForObject(s0, 0, s2 + 0x4C, 0x2800);
    }
    if (s5 != NULL) {
        SteerHomingProjectile(s0, (FileSlot *)s5);
    } else {
        if (FLD16(s2, 0x3E) != 0) {
            SteerHomingProjectile(s0, (FileSlot *)CurrentScene[0]);
            if (ApproxDistanceXZ(s4, s0) < 0x200) {
                AddPlayerStatusEffect((u8)FLD16(f, 0x36));
                FLD16(f, 0x32) = 0x1F;
                FLD16(s3, 0x20) = (s16)FLD16(s0, 0x18) / 5;
                FLD16(s3, 0x24) = (s16)FLD16(s0, 0x1C) / 5;
                goto draw;
            }
        }
    }
    MoveActorOfSlot(f, (Actor *)s0, &out);
    if (MoveStepX != 0 && MoveStepZ != 0) {
        FLD16(s2, 0x50) = (FLD16(s2, 0x50) + 0x12C) & 0xFFF;
        tmp = FLD16(f, 0x30);
        FLD32(f, 0xC + (u16)(tmp - 1) * 4) = 0x14;
    }
    a = AllocActorParticle((Actor *)s0, fp);
    if (a != NULL) {
        FLD16(a, 8) = 0x3EC;
        FLD16(a, 0xA) = 0;
        a[0x29] = s6[0x12];
        FLD16(a, 0xC) = FLD16(s2, 0x50);
    }
    if (out.h0 != 0) {
        u16 bounce = 0;
        u16 mark = 0;

        FLD16(s2, 0x3E) = 1;
        if (out.f08 != NULL) {
            switch (FLD16(out.f08, 0x36) & 0xFF00) {
            case 0x500:
                if (IsSlotKindListed(s2 + 0x4C, (FileSlot *)out.f08) == 0) {
                    ApplyHitRecord((u32 *)&out, f, s0, s6);
                    mark = 1;
                    if (!s7 || flagB == 0) {
                        FLD16(f, 0x32) = 0x1F;
                    }
                }
                break;
            case 0x300:
            case 0x900:
                ApplyHitRecord((u32 *)&out, f, s0, s6);
                ApplyHit((FileSlot *)out.f08, f, 0xF, 5);
                mark = 1;
                bounce = 1;
                break;
            default:
                break;
            }
        } else if (out.f14 != 0) {
            ApplyHitRecord((u32 *)&out, f, s0, s6);
            mark = 1;
            bounce = 1;
        }
        if (bounce) {
            FLD16(s0, 0x18) = -(s16)FLD16(s0, 0x18) >> 1;
            FLD16(s0, 0x1C) = -(s16)FLD16(s0, 0x1C) >> 1;
        }
        if (mark) {
            for (i = 0; i < 4; i++) {
                if (s2[0x4C + i] == 0xFF) {
                    s2[0x4C + i] = (u8)FLD16(s5, 0x36);
                    break;
                }
            }
        }
        if (out.h0 == 3) {
            cur = (s32)FLD32(s0, 4);
            r = MsgOffset3((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
            if (!(cur < r)) {
                FLD32(s0, 4) = r - 0x20;
                FLD16(s0, 0x1A) = -0x80;
            }
        }
        if (out.h0 == 2) {
            cur = (s32)FLD32(s0, 4);
            r = GetMessageTargetHeight((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
            if (!(r < cur)) {
                FLD32(s0, 4) = r + 0x20;
                FLD16(s0, 0x1A) = 0x80;
            }
        }
    }
    FLD16(s0, 0x20) = 0;
    FLD16(s0, 0x22) = 0;
    FLD16(s0, 0x24) = 0;
    goto draw;

finish:
    if (FLD32(s2, 0x48) == 0) {
        if (s7) {
            EndOrbitingSparks(s2);
        }
        StopAllSourceSounds(s2);
        return 2;
    }
draw:
    DrawActorParticles((Actor *)s0, NULL, fp, s2);
    return 0;
}

// 0x800BAA8C
/* State function of a simple projectile object (probably): state 3 starts the particle list (and CreateOrbitingSparks for class
 * 0x1200); the object moves with MoveActorOfSlot and leaves a trail particle; a hit sets state 0x1F; when the descriptor has an
 * effect id (halfword 0x10) the effect is spawned (StartModelEffectThunk). State 0x1F waits for the particle list to run out and
 * returns 2. Returns 0 (running) or 2 (done). */
u32 SimpleProjectileState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *s4 = (u8 *)FLD32(s1, 0x44);
    u8 *s3 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u32 id;

    if (st == 0x1B) {
        goto move;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s3);
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        goto move;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            StopAllSourceSounds(s1);
            if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s1);
            }
            return 2;
        }
    }
    goto draw;

move:
    MoveActorOfSlot(f, (Actor *)s2, &out);
    AllocActorParticle((Actor *)s2, s3);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s2, s4);
        FLD16(f, 0x32) = 0x1F;
    }
    id = FLD16(s4, 0x10);
    if (id != 0) {
        StartModelEffectThunk((u32)s1, s2, id, 0);
        goto draw;
    }
draw:
    DrawActorParticles((Actor *)s2, NULL, s3, s1);
    return 0;
}

// 0x800BAC00
/* State function of a rotating three particle burst (probably): state 3 starts the particle list; every frame the angle (halfword
 * 0x3E) grows by 0x12C and three particles are emitted on a circle (120 degrees apart, radius angle / 16 up to 0x100) with
 * colour (0xC8, 0x50, 0x50); the object moves with MoveActorOfSlot and a hit ends it (state 0x1F, StopAllSourceSounds). State 0x1F waits
 * for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 SparkBurstState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *s6 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *a;
    s32 i, ang, rad;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s4);
        FLD16(s1, 0x3E) = 0;
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s1);
            }
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s1, 0x3E) = FLD16(s1, 0x3E) + 0x12C;
    for (i = 0; i < 3; i++) {
        a = AllocActorParticle((Actor *)s2, s4);
        if (a != NULL) {
            s32 w = (s16)FLD16(s1, 0x3E);

            ang = (((i << 12) / 3) + w) & 0xFFF;
            rad = w < 0x1000 ? w >> 4 : 0x100;
            FLD16(a, 0) = (rad * SineTable[ang]) >> 12;
            a[0x18] = 0xC8;
            a[0x19] = 0x50;
            a[0x1A] = 0x50;
            a[0x29] = 0x45;
            FLD16(a, 0x10) = 0x2A;
            FLD16(a, 0x12) = 0x2A;
            a[0x28] = 0xF;
            FLD16(a, 4) = (rad * SineTable[(ang + 0x400) & 0xFFF]) >> 12;
        }
    }
    MoveActorOfSlot(f, (Actor *)s2, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s2, s6);
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s2);
    }
    FLD16(s2, 0x20) = 0;
    FLD16(s2, 0x22) = 0;
    FLD16(s2, 0x24) = 0;
draw:
    DrawActorParticles((Actor *)s2, NULL, s4, s1);
    return 0;
}

// 0x800BAE50
/* State function of the player's energy aura / charge effect (probably): state 3 starts the particle list, sets the player's
 * flags 0x8200 and calls StartActorAnimation for the player record (id 2); every frame the timer D_40 counts and, while the player
 * flag 0x8000 stays set (cleared on the pad mask), two particle pairs per frame are emitted at the player's hand positions
 * (+0x1118 / +0x1128): a small textured one (texture 0x20 + phase) and a growing glow; the effect follows the player position.
 * When the flag is gone it ends (state 0x1F, StopAllSourceSounds). State 0x1F waits for the list to run out and returns 2.
 * Returns 0 (running) or 2 (done). */
u32 PlayerChargeAuraState(FileSlot *f)
{
    u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s3;
    u8 *s5 = s3 + 0x48;
    u8 *rec = (u8 *)FLD32(pl, 0x68);
    u32 st = FLD16(f, 0x32);
    s16 v[3];
    u8 *a1;
    u8 *p;
    s32 i, d;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(s5);
        FLD16(f, 0x32) = 0x1B;
        FLD32(pl, 0x58) = FLD32(pl, 0x58) | 0x8200;
        StartActorAnimation(rec, 2);
        FLD16(s3, 0x20) = 0;
        FLD16(s3, 0x22) = 0;
        FLD16(s3, 0x24) = 0;
        FLD16(s3, 0x3E) = 0x14;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s3, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s3, 0x40) = FLD16(s3, 0x40) + 1;
    if ((s16)FLD16(s3, 0x3E) > 0) {
        FLD16(s3, 0x3E) = FLD16(s3, 0x3E) - 1;
    } else if (PadHeldState[0] & D_80082B60) {
        FLD32(pl, 0x58) = FLD32(pl, 0x58) & 0xFFFF7FFF;
    }
    if (!(FLD32(pl, 0x58) & 0x8000)) {
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s1);
    }
    FLD32(s1, 0) = FLD32(pl, 0);
    FLD32(s1, 4) = FLD32(pl, 4);
    FLD32(s1, 8) = FLD32(pl, 8);
    for (i = 0; i < 2; i++) {
        a1 = i == 0 ? rec + 0x1118 : rec + 0x1128;
        v[0] = FLD32(a1, 0) - FLD32(s1, 0);
        v[1] = FLD32(a1, 4) - FLD32(s1, 4) - 0x100;
        v[2] = FLD32(a1, 8) - FLD32(s1, 8);
        p = AllocActorParticle((Actor *)s1, s5);
        if (p != NULL) {
            FLD16(p, 0) = v[0];
            FLD16(p, 2) = v[1];
            FLD16(p, 4) = v[2];
            p[0x28] = 2;
            FLD16(p, 0x10) = 0x40;
            FLD16(p, 0x12) = 0x100;
            FLD16(p, 0xC) = 0x800;
            p[0x29] = ((s3[0x40] + (i << 2)) & 7) + 0x20;
        }
        p = AllocActorParticle((Actor *)s1, s5);
        if (p != NULL) {
            FLD16(p, 0) = v[0];
            FLD16(p, 2) = v[1];
            p[0x28] = 0x20;
            d = 0x200;
            FLD16(p, 0x10) = d / p[0x28];
            FLD16(p, 0x12) = d / p[0x28];
            p[0x29] = 2;
            FLD16(p, 4) = v[2];
            FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
            p[0x18] = 0x50;
            p[0x19] = 0x50;
            p[0x1A] = 0x50;
        }
    }
draw:
    DrawActorParticles((Actor *)s1, NULL, s5, s3);
    return 0;
}

// 0x800BB1A0
/* State function of a seeking projectile (probably): runs for 0xFB frames (then state 0x1F, StopAllSourceSounds); the descriptor id
 * (halfword 0x10, 0x77..0x7A) selects a target class for FindTargetForObject (0x78 -> 4, 0x77 -> 3, 0x79 -> 1, 0x7A -> 2, else 0)
 * and a found target steers the object (SteerHomingProjectile); id 0x79 without target slows down by 16 per axis and drops a
 * PlayEffectSound13 effect every 16 frames once stopped. Leaves a trail particle (InitParticleAngle), moves with MoveActorOfSlot, a hit sets
 * state 0x1F, turns the model to the velocity (ratan2) and spawns the effect with the descriptor id. State 0x1F clears
 * D_800D15B8, waits for the list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 SeekingProjectileState(FileSlot *f)
{
    u8 *s2 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s2;
    u8 *s4 = (u8 *)FLD32(s2, 0x44);
    u8 *s5 = s2 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *a;
    u32 kind;
    void *tgt;
    s32 v;
    s32 k;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s5);
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s2);
        }
        FLD16(s2, 0x3E) = 0;
        goto run;
    }
    if (st == 0x1F) {
        if (D_800D15B8 == (u32)s2) {
            D_800D15B8 = 0;
        }
        if (FLD32(s2, 0x48) == 0) {
            if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s2);
            }
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s2, 0x3E) = FLD16(s2, 0x3E) + 1;
    if ((s16)FLD16(s2, 0x3E) >= 0xFB) {
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s1);
    }
    switch (FLD16(s4, 0x10)) {
    case 0x78:
        kind = 4;
        break;
    case 0x77:
        kind = 3;
        break;
    case 0x79:
        kind = 1;
        break;
    case 0x7A:
        kind = 2;
        break;
    default:
        kind = 0;
        break;
    }
    tgt = FindTargetForObject(s1, kind, NULL, 0x2800);
    if (tgt != NULL) {
        SteerHomingProjectile(s1, (FileSlot *)tgt);
    } else if (FLD16(s4, 0x10) == 0x79) {
        for (k = 0; k < 3; k++) {
            v = (s16)FLD16(s1, 0x18 + k * 2);
            if (v < 0) {
                FLD16(s1, 0x18 + k * 2) = -v < 0x11 ? 0 : v + 0x10;
            }
        }
        for (k = 0; k < 3; k++) {
            v = (s16)FLD16(s1, 0x18 + k * 2);
            if (v > 0) {
                FLD16(s1, 0x18 + k * 2) = v < 0x11 ? 0 : v - 0x10;
            }
        }
        if ((FLD16(s2, 0x3E) & 0xF) == 0 && FLD32(s1, 0x18) == 0 && (s16)FLD16(s1, 0x1C) == 0) {
            PlayEffectSound13(s1, 0);
        }
    }
    DrawFlareAtWorldPos(s1, 0x1000);
    a = AllocActorParticle((Actor *)s1, s5);
    if (a != NULL) {
        InitParticleAngle(a);
        a[0x29] = s4[0x12];
    }
    MoveActorOfSlot(f, (Actor *)s1, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s1, s4);
        FLD16(f, 0x32) = 0x1F;
    }
    FLD16(s1, 0x20) = 0;
    FLD16(s1, 0x22) = 0;
    FLD16(s1, 0x24) = 0;
    FLD16(s1, 0x12) = ratan2((s16)FLD16(s1, 0x18), (s16)FLD16(s1, 0x1C)) & 0xFFF;
    FLD16(s1, 0x10) = 0;
    FLD16(s1, 0x14) = 0;
    StartModelEffectThunk((u32)s2, s1, FLD16(s4, 0x10), 0);
draw:
    DrawActorParticles((Actor *)s1, NULL, s5, s2);
    return 0;
}

// 0x800BB554
/* State function of a falling / sinking lightning-like object (probably): runs for 0x51 frames (then state 0x1F); with the
 * descriptor flag 0x80 it is a falling object attached to the helper GetBossObject position (SetBossCounter / SetBossValue raise
 * and lower the global marker; it sinks by its y speed and lands within 0x200 above the ground (GetMessageVerticalOffset) or hits the ceiling
 * GetMessageOffset), otherwise it moves with MoveActorOfSlot and a hit ends it (MarkObjectHitByExplosion for an obstacle). Draws a light
 * (DrawShadowQuad, colour from the height above the ground) and two particles (flag 0x40, 0xC0 on odd frame pairs). State 0x1F
 * stops the object, runs one more move for descriptor byte 0x16 on level 0x11, waits for the list to run out (DecrementEffectCounter /
 * CopyParticleColour) and returns 2. Returns 0 (running) or 2 (done). */
u32 LightningState(FileSlot *f)
{
    u8 *s2 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s2;
    u8 *s3 = (u8 *)FLD32(s2, 0x44);
    u8 *s6 = s2 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    s32 gy, gc, t;
    s32 vec[5];
    u8 col[4];
    u8 *p;
    u8 *v1;
    u16 old;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        FLD16(s2, 0x3E) = 0;
        ClearParticleList(s6);
        goto run;
    }
    if (st == 0x1F) {
        goto finish;
    }
    goto draw;

run:
    FLD16(s2, 0x3E) = FLD16(s2, 0x3E) + 1;
    if ((s16)FLD16(s2, 0x3E) >= 0x51) {
        FLD16(f, 0x32) = 0x1F;
        if (FLD16(s3, 0xC) & 0x80) {
            SetBossCounter(1);
            SetBossValue(0);
        }
    }
    if (FLD16(s3, 0xC) & 0x80) {
        FLD32(s0, 4) = FLD32(s0, 4) + (s16)FLD16(s0, 0x1A);
        MoveStepY = (s16)FLD16(s0, 0x1A);
        RegisterActorInCell2((Actor *)s0, 0);
    } else {
        MoveActorOfSlot(f, (Actor *)s0, &out);
    }
    gc = GetMessageVerticalOffset((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
    gy = MsgOffset3((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
    vec[0] = FLD32(s0, 0);
    vec[2] = FLD32(s0, 8);
    t = (((gy - (s32)FLD32(s0, 4)) * 255) / (gy - gc)) & 0xFF;
    col[0] = (t * 100) / 255;
    col[1] = (t * 100) / 255;
    col[2] = (t * 180) / 255;
    DrawShadowQuad(s0, vec, 0x1E0, col);
    AllocActorParticle((Actor *)s0, s6);
    p = AllocActorParticle((Actor *)s0, s6);
    if (p != NULL) {
        old = FLD16(p, 0x2A);
        FLD16(p, 0x2A) = old | 0x40;
        if (FLD16(s2, 0x3E) & 2) {
            FLD16(p, 0x2A) = old | 0xC0;
        }
    }
    if (FLD16(s3, 0xC) & 0x80) {
        v1 = GetBossObject();
        if (v1 != NULL) {
            FLD32(s0, 0) = FLD32(v1, 0);
            FLD32(s0, 8) = FLD32(v1, 8);
        }
        if ((s32)FLD32(s0, 4) < gc + 0x200) {
            if (v1 == NULL) {
                D_800D29AC = D_800D29AC | 0x80000000;
                FLD16(f, 0x32) = 0x1F;
                goto draw;
            }
            if ((s16)FLD16(s0, 0x1A) >= 0) {
                goto draw;
            }
            FLD16(s0, 0x1A) = -(s16)FLD16(s0, 0x1A);
            SetBossValue((s16)FLD16(s0, 0x1A));
            goto draw;
        }
        if ((s32)FLD32(s0, 4) < gy) {
            goto draw;
        }
        SetBossCounter(1);
        FLD16(f, 0x32) = 0x1F;
        SetBossValue(0);
        goto draw;
    }
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s0, s3);
        FLD16(f, 0x32) = 0x1F;
        if (out.f08 != NULL) {
            MarkObjectHitByExplosion(out.f08);
        }
    }
    goto draw;

finish:
    FLD16(s2, 0x18) = 0;
    FLD16(s2, 0x1A) = 0;
    FLD16(s2, 0x1C) = 0;
    if (CurrentLevelNumber[0] == 0x11 && (s16)FLD16(s3, 0x16) != 0) {
        MoveActorOfSlot(f, (Actor *)s2, &out);
        if (out.h0 != 0) {
            ApplyHitRecord((u32 *)&out, f, s2, s3);
            if (out.f08 != NULL) {
                MarkObjectHitByExplosion(out.f08);
            }
        }
    }
    if (FLD32(s6, 0) == 0) {
        DecrementEffectCounter();
        CopyParticleColour();
        if (FLD16(s3, 0xC) & 0x80) {
            SetBossCounter(1);
            SetBossValue(0);
        }
        return 2;
    }
draw:
    DrawActorParticles((Actor *)s0, NULL, s6, s2);
    return 0;
}

// 0x800BB9E4
/* State function of a short lived projectile (probably): state 3 starts the particle list with one particle; every frame it
 * counts (0x51 frames, then state 0x1F), moves with MoveActorOfSlot and on a hit reacts (ApplyHitRecord; hit type 7 sets the
 * player's flag 0x200000) and ends (state 0x1F); without a hit the first particle's life is reset to 4. State 0x1F waits for the
 * list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 ShortLivedProjectileState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s3 = s1;
    u8 *s4 = (u8 *)FLD32(s1, 0x44);
    u8 *s2 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *pl;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s2);
        AllocActorParticle((Actor *)s1, s2);
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s1, 0x3E) = FLD16(s1, 0x3E) + 1;
    if ((s16)FLD16(s1, 0x3E) >= 0x51) {
        FLD16(f, 0x32) = 0x1F;
    }
    MoveActorOfSlot(f, (Actor *)s3, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s3, s4);
        if (out.h0 == 7) {
            pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
            FLD32(pl, 0x58) = FLD32(pl, 0x58) | 0x200000;
        }
        FLD16(f, 0x32) = 0x1F;
    } else {
        (*(u8 **)s2)[0x28] = 4;
    }
draw:
    DrawActorParticles((Actor *)s3, NULL, s2, s1);
    return 0;
}

// 0x800BBB64
/* Plays the effect 0x27 for the object p (PlaySoundWithPitchSpread) at most once per game tick: when ThrowSoundTick is below the game tick
 * counter RandomTimeStamp it is set to RandomTimeStamp + 15 first. */
void PlayThrowSoundOncePerTick(const s32 *p)
{
    if (ThrowSoundTick < RandomTimeStamp) {
        ThrowSoundTick = RandomTimeStamp + 0xF;
        PlaySoundWithPitchSpread(p, 0x27, 0, 0x32);
    }
}

// 0x800BBBB4
/* Bouncing physics step for a thrown object (probably): gravity -16 on the y speed (down to -0xCA), movement with MoveActorOfSlot
 * (out), then the reaction to the hit type out->h0: with the descriptor flag 2 the object just stops; types 2 and 3 bounce on
 * the ceiling / floor (GetMessageTargetHeight / GetMessageOffset, speeds halved), types 1, 4, 8, 9 on a wall (the x / z cell changed: the
 * speed is reversed and divided by 4), types 5, 6, 10 hit an object (type 10 of class 0x1000 and a visible object stops the
 * object) and types 0, 7 do nothing. When all speeds are below 8 and the object is within 8 of the floor it stops. Plays the
 * hit sound (PlayThrowSoundOncePerTick). Returns 0 (still moving), 1 (came to rest) or 2 (stopped by a hit). */
u32 StepBouncingObject(FileSlot *f, u8 *a, u8 *desc, MoveOut *out)
{
    s32 floor_, ceil_;
    u16 wall = 1;
    u16 cx;
    s32 v;

    v = (s16)FLD16(a, 0x1A);
    if (!(v < -0xCB)) {
        FLD16(a, 0x1A) = v - 0x10;
    }
    MoveActorOfSlot(f, (Actor *)a, out);
    floor_ = GetMessageTargetHeight((const u8 *)FLD32(a, 0x30), FLD32(a, 0), FLD32(a, 8));
    ceil_ = MsgOffset3((const u8 *)FLD32(a, 0x30), FLD32(a, 0), FLD32(a, 8));
    FLD16(a, 0x20) = 0;
    FLD16(a, 0x22) = 0;
    FLD16(a, 0x24) = 0;
    if (out->h0 == 0) {
        goto rest;
    }
    if (FLD16(desc, 0xC) & 2) {
        goto stop;
    }
    PlayThrowSoundOncePerTick((const s32 *)a);
    wall = 0;
    switch (out->h0) {
    case 0:
    case 7:
        wall = 0;
        break;
    case 1:
    case 4:
    case 8:
    case 9:
        wall = 1;
        break;
    case 2:
        if ((s32)FLD32(a, 4) < floor_) {
            MoveStepY = MoveStepY + (floor_ - (s32)FLD32(a, 4));
            FLD32(a, 4) = floor_;
            FLD16(a, 0x18) = (s16)FLD16(a, 0x18) / 2;
            FLD16(a, 0x1A) = -((s16)FLD16(a, 0x1A) / 2);
            FLD16(a, 0x1C) = (s16)FLD16(a, 0x1C) / 2;
            wall = 0;
        } else {
            wall = 1;
        }
        break;
    case 3:
        if (ceil_ < (s32)FLD32(a, 4)) {
            FLD16(a, 0x1A) = -0x14;
            FLD32(a, 4) = FLD32(a, 4) - 0x14;
            MoveStepY = MoveStepY - 0x14;
            wall = 0;
        } else {
            wall = 1;
        }
        break;
    case 5:
    case 6:
    case 10:
        if (!(FLD16(desc, 0xC) & 4)) {
            wall = 1;
            break;
        }
        if (out->h0 != 10) {
            goto stop;
        }
        if ((FLD16(f, 0x36) & 0xFF00) != 0x1000) {
            goto stop;
        }
        if ((u8)GetObjectVisibility((void *)FLD32((u8 *)out->f08, 0x38)) == 0) {
            wall = 1;
            break;
        }
        FLD16(a, 0x18) = 0;
        goto stop_keep;
    default:
        wall = 0;
        break;
    }
    if (wall) {
        u16 changed = 0;

        if (((s32)(FLD32(a, 0) << 7) >> 16) != ((s32)(out->f0C << 7) >> 16)) {
            FLD16(a, 0x18) = -((s16)FLD16(a, 0x18) / 4);
            changed = 1;
        }
        if (((s32)(FLD32(a, 8) << 7) >> 16) != ((s32)(out->f14 << 7) >> 16)) {
            FLD16(a, 0x1C) = -((s16)FLD16(a, 0x1C) / 4);
            changed = 1;
        }
        if (!changed) {
            FLD16(a, 0x18) = -((s16)FLD16(a, 0x18) / 4);
            FLD16(a, 0x1C) = -((s16)FLD16(a, 0x1C) / 4);
        }
    }
rest:
    {
        s32 ax = (s16)FLD16(a, 0x18);
        s32 ay = (s16)FLD16(a, 0x1A);
        s32 az = (s16)FLD16(a, 0x1C);
        s32 dy = floor_ - (s32)FLD32(a, 4);

        if ((ax < 0 ? -ax : ax) < 8 && (ay < 0 ? -ay : ay) < 8 && (az < 0 ? -az : az) < 8 &&
            (dy < 0 ? -dy : dy) < 8) {
            FLD16(a, 0x18) = 0;
            FLD16(a, 0x1A) = 0;
            FLD16(a, 0x1C) = 0;
            FLD16(a, 0x10) = 0;
            FLD16(a, 0x12) = 0;
            FLD16(a, 0x14) = 0;
            return 1;
        }
        return 0;
    }
stop:
    FLD16(a, 0x18) = 0;
stop_keep:
    FLD16(a, 0x1A) = 0;
    FLD16(a, 0x1C) = 0;
    FLD16(a, 0x10) = 0;
    FLD16(a, 0x12) = 0;
    FLD16(a, 0x14) = 0;
    return 2;
}

// 0x800BBFD0
/* State function of a timed explosion / area damage object (probably): state 3 lifts it by 0x40, calls CreateEffectEmitter with the
 * descriptor halfword 0x1E and sets a countdown (0x78 and state 0x20 for descriptor id 0x6E, else 0xA and state 0x1E). State 0x1E
 * waits for the countdown and then deals the area damage (ApplyAreaDamage with the descriptor damage, flags 0x10; the damage is
 * descriptor byte 0x13 for class 0x1200, else halfword 0xE), then 0x1F (StopAllSourceSounds). State 0x20 deals the damage every 20
 * frames (flags 0x10001001; 0x10001101 for id 0x6E when bit 1 of the player record word 0x30 is set) until the countdown is over.
 * State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 TimedExplosionState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s3 = s0;
    u8 *s1 = (u8 *)FLD32(s0, 0x44);
    u8 *s4 = s0 + 0x48;
    u32 st = FLD16(f, 0x32);
    u32 t0 = 0;
    s32 n;
    u32 dmg;

    if (st == 0x1E) {
        goto wait;
    }
    if (st < 0x1F) {
        if (st != 3) {
            goto draw;
        }
        FLD32(s0, 4) = FLD32(s0, 4) + 0x40;
        CreateEffectEmitter(s0, FLD16(s1, 0x1E));
        if (FLD16(s1, 0x10) == 0x6E) {
            FLD16(s0, 0x3E) = 0x78;
            FLD16(f, 0x32) = 0x20;
        } else {
            FLD16(s0, 0x3E) = 0xA;
            FLD16(f, 0x32) = 0x1E;
        }
        goto draw;
    }
    if (st == 0x1F) {
        if (FLD32(s0, 0x48) == 0) {
            return 2;
        }
        goto draw;
    }
    if (st == 0x20) {
        goto repeat;
    }
    goto draw;

wait:
    if ((s16)FLD16(s0, 0x3E) > 0) {
        FLD16(s0, 0x3E) = FLD16(s0, 0x3E) - 1;
    }
    if (FLD16(s1, 0x10) == 0x9A) {
        t0 = 0x10;
    }
    if ((s16)FLD16(s0, 0x3E) > 0) {
        goto draw;
    }
    dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s1[0x13] : FLD16(s1, 0xE);
    ApplyAreaDamage(f, s3, FLD16(s1, 0x1C), dmg, t0);
    FLD16(f, 0x32) = 0x1F;
    StopAllSourceSounds(s3);
    goto draw;

repeat:
    n = (s16)(FLD16(s0, 0x3E) - 1);
    FLD16(s0, 0x3E) = FLD16(s0, 0x3E) - 1;
    if ((s16)(n % 20) == 0) {
        t0 = 0x10001001;
        if (FLD16(s1, 0x10) == 0x6E) {
            if (FLD32((u8 *)FLD32((u8 *)FLD32((u8 *)CurrentScene[0], 0x38), 0x64), 0x30) & 1) {
                t0 = 0x10001101;
            }
        }
        dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s1[0x13] : FLD16(s1, 0xE);
        ApplyAreaDamage(f, s3, FLD16(s1, 0x1C), dmg, t0);
    }
    if ((s16)FLD16(s0, 0x3E) <= 0) {
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s3);
    }
draw:
    DrawActorParticles((Actor *)s3, NULL, s4, s0);
    return 0;
}

// 0x800BC264
/* State function of a ring of sparks (probably): state 3 starts the particle list (FreeParticleChain), lifts the object by 0x40,
 * sets a countdown of 5 and emits 16 particles on a circle (velocity sin / cos * 51 / 4096 in x and z, flag 0x40), plays the effect
 * of the descriptor halfword 0x20; state 0x1E counts the countdown down and then deals the area damage (ApplyAreaDamage, flags 0x10;
 * damage as in TimedExplosionState), then 0x1F (StopAllSourceSounds). State 0x1F waits for the list to run out and returns 2. The particles are
 * drawn with the function ParticleFadingSpark. Returns 0 (running) or 2 (done). */
u32 SparkRingState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s3 = (u8 *)FLD32(s0, 0x44);
    u8 *s5 = s0 + 0x48;
    u32 st = FLD16(f, 0x32);
    s32 i;
    u8 *p;
    s32 ang;
    s32 v;
    u32 dmg;

    if (st == 0x1E) {
        v = (s16)FLD16(s0, 0x3E);
        if (v > 0) {
            FLD16(s0, 0x3E) = v - 1;
            if ((s16)(v - 1) > 0) {
                goto draw;
            }
        }
        dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s3[0x13] : FLD16(s3, 0xE);
        ApplyAreaDamage(f, s0, FLD16(s3, 0x1C), dmg, 0x10);
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s0);
        goto draw;
    }
    if (st < 0x1F) {
        if (st == 3) {
            FreeParticleChain(s5);
            FLD16(s0, 0x3E) = 5;
            FLD32(s0, 4) = FLD32(s0, 4) + 0x40;
            for (i = 0; i < 0x10; i++) {
                p = AllocActorParticle((Actor *)s0, s5);
                if (p != NULL) {
                    ang = (s16)(i << 16 >> 8);
                    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x40;
                    FLD16(p, 0x1C) = (SineTable[ang & 0xFFF] * 51) >> 12;
                    FLD16(p, 0x1E) = 0;
                    FLD16(p, 0x20) = (SineTable[(ang + 0x400) & 0xFFF] * 51) >> 12;
                }
            }
            PlaySoundWithPitchSpread((const s32 *)s0, FLD16(s3, 0x20), 0, 0x32);
            FLD16(f, 0x32) = 0x1E;
        }
        goto draw;
    }
    if (st == 0x1F) {
        if (FLD32(s0, 0x48) == 0) {
            return 2;
        }
    }
draw:
    UpdateParticleChain(s5, (u32 (*)(Particle *))ParticleFadingSpark);
    DrawParticleChain((Actor *)s0, GetTextureOffset(6), s5);
    return 0;
}

// 0x800BC48C
/* Particle update, random coloured speck: the first frame sets size 0x100 and texture 0x3F; every frame the colour is random:
 * red 0xB4 + rand & 0x3F, green and blue rand & 0x3F. Returns 1. */
u32 ParticleRandomSpeck(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x29] = 0x3F;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    p[0x18] = (GetRandomNumber() & 0x3F) + 0xB4;
    p[0x19] = GetRandomNumber() & 0x3F;
    p[0x1A] = GetRandomNumber() & 0x3F;
    return 1;
}

// 0x800BC510
/* State function of a spiralling spark emitter (probably): state 3 starts the particle list and sets a countdown of 0x12C; every
 * frame it emits one particle on a double spiral (velocities from the wave table by the countdown, life 0x10), counts down, deals
 * area damage every 10 frames (ApplyAreaDamage, flags 0x30001100; damage as in TimedExplosionState) and ends at state 0x1F. Spawns the
 * effect of the descriptor id (StartModelEffectThunk) and draws the particles with ParticleRandomSpeck. State 0x1F waits for the list to run
 * out and returns 2. Returns 0 (running) or 2 (done). */
u32 SpiralSparkEmitterState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s0;
    u8 *s3 = (u8 *)FLD32(s0, 0x44);
    u8 *s4 = s0 + 0x48;
    u32 st = FLD16(f, 0x32);
    u8 *p;
    s32 n, v;
    u32 dmg;

    if (st == 0x1E) {
        goto run;
    }
    if (st < 0x1F) {
        if (st != 3) {
            goto tail;
        }
        ClearParticleList(s4);
        FLD16(s0, 0x3E) = 0x12C;
        FLD16(f, 0x32) = 0x1E;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s0, 0x48) == 0) {
            return 2;
        }
    }
    goto tail;

run:
    p = AllocActorParticle((Actor *)s0, s4);
    if (p != NULL) {
        n = (s16)FLD16(s1, 0x3E);
        FLD16(p, 0x1C) = (SineTable[((n * 760) & 0x1FF8) >> 1] * 19) >> 10;
        FLD16(p, 0x1E) = 0x4C;
        p[0x28] = 0x10;
        FLD16(p, 0x2A) = 2;
        n = (s16)FLD16(s1, 0x3E);
        FLD16(p, 0x20) = (SineTable[(n * 380 + 0x400) & 0xFFF] * 19) >> 10;
    }
    v = (s16)FLD16(s1, 0x3E);
    if (v > 0) {
        FLD16(s1, 0x3E) = v - 1;
    }
    n = (s16)FLD16(s1, 0x3E);
    if (n % 10 == 0) {
        dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s3[0x13] : FLD16(s3, 0xE);
        ApplyAreaDamage(f, s0, FLD16(s3, 0x1C), dmg, 0x30001100);
    }
    if ((s16)FLD16(s1, 0x3E) <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
tail:
    StartModelEffectThunk((u32)s1, s0, FLD16(s3, 0x10), 0);
    UpdateParticleChain(s4, (u32 (*)(Particle *))ParticleRandomSpeck);
    DrawParticleChain((Actor *)s0, GetTextureOffset(6), s4);
    return 0;
}

// 0x800BC780
/* State function of a draining beam towards the player (probably): state 3 (only while the player flag 4 is set) puts the object
 * at the player's target, a bit in front (3/8 of the wave table at the target angle), costs the target record 10 points
 * (halfword 0x24; at 10 or less it ends at once) and starts the countdown 0x50 + rand & 0x1F, state 0x1B looks for a visible
 * object within 0x200 in the list VisibleObjectList (then countdown 1). Each frame it spins (angles +0x40 / +0x4A / +0x5E), counts down
 * and then deals damage (ApplyAreaDamage, flags 0x100) with the effect CreateEffectEmitter, state 0x1F; it spawns the descriptor effect
 * every frame (StartModelEffectThunk). State 0x1F waits for the list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 DrainBeamState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *s5 = (u8 *)FLD32(s1, 0x44);
    u8 *s6 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    u8 *s3, *s0, *node, *lst, *rec;
    s32 hp, n, ang, sv;
    s32 ang2;

    if (st == 0x1B) {
        goto scan;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto generic;
        }
        goto start;
    }
    if (st == 0x1D) {
        goto generic;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            return 2;
        }
    }
    goto generic;

start:
    ClearParticleList(s6);
    s3 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    if (!(FLD32(s3, 0x58) & 4)) {
        return 2;
    }
    s0 = (u8 *)FLD32((u8 *)FLD32(s3, 0x4C), 0x38);
    FLD16(s1, 0x3E) = (GetRandomNumber() & 0x1F) + 0x50;
    ang = FLD16(s0, 0x12);
    FLD16(s1, 0x18) = 0;
    FLD16(s1, 0x1A) = 0;
    FLD16(s1, 0x1C) = 0;
    FLD32(s1, 0) = FLD32(s0, 0);
    FLD32(s1, 4) = FLD32(s0, 4);
    FLD32(s1, 8) = FLD32(s0, 8);
    sv = SineTable[ang & 0xFFF];
    ang2 = (s16)ang + 0x400;
    FLD32(s1, 0) = FLD32(s1, 0) - ((sv * 3) >> 3);
    sv = SineTable[ang2 & 0xFFF];
    FLD32(s1, 8) = FLD32(s1, 8) - ((sv * 3) >> 3);
    rec = (u8 *)FLD32(s3, 0x64);
    hp = (s16)FLD16(rec, 0x24);
    if (hp < 0xB) {
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            EndOrbitingSparks(s1);
        }
        return 2;
    }
    FLD16(rec, 0x24) = hp - 10;
    FLD16(f, 0x32) = 0x1B;

scan:
    lst = (u8 *)VisibleObjectList;
    node = (u8 *)FLD32(lst, 0);
    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        s0 = (u8 *)FLD32(node, 0x38);
        if ((u8)GetObjectVisibility(s0) != 0 && (u32)ApproxDistanceXZ(s2, s0) < 0x200) {
            FLD16(s1, 0x3E) = 1;
            break;
        }
        lst = (u8 *)VisibleObjectList;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)VisibleObjectList, 8);
    }
    AllocActorParticle((Actor *)s2, s6);
    FLD16(s2, 0x10) = (FLD16(s2, 0x10) + 0x40) & 0xFFF;
    FLD16(s2, 0x12) = (FLD16(s2, 0x12) + 0x4A) & 0xFFF;
    FLD16(s2, 0x14) = (FLD16(s2, 0x14) + 0x5E) & 0xFFF;

generic:
    if (FLD16(f, 0x32) == 0x1F) {
        goto draw;
    }
    n = (s16)FLD16(s1, 0x3E);
    if (n > 0) {
        FLD16(s1, 0x3E) = n - 1;
        if ((s16)(n - 1) > 0) {
            goto spawn;
        }
    }
    ApplyAreaDamage(f, s2, FLD16(s5, 0x1C), FLD16(s5, 0xE), 0x100);
    CreateEffectEmitter(s2, FLD16(s5, 0x1E));
    FLD16(f, 0x32) = 0x1F;
spawn:
    StartModelEffectThunk((u32)s1, s2, FLD16(s5, 0x10), 0);
draw:
    DrawActorParticles((Actor *)s2, NULL, s6, s1);
    return 0;
}

// 0x800BCADC
/* Finds the nearest visible object (GetObjectVisibility of at least 2) of the list VisibleObjectList to the actor `a` within a distance of 0x3C00
 * and a viewing cone of +-0xAA around the actor's angle (halfword 0x12). Stores the angle to it in *ang and the object in
 * *obj. Returns 1 when one was found, else 0. */
u32 FindObjectInViewCone(u8 *a, u16 *ang, u8 **obj)
{
    u32 best = (u32)-1;
    u32 found = 0;
    u8 *lst = (u8 *)VisibleObjectList;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *o;
    u32 d;
    s32 an, df;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        o = (u8 *)FLD32(node, 0x38);
        if ((u8)GetObjectVisibility(o) >= 2) {
            d = ApproxDistanceXZ(a, o);
            if (d < 0x3C00 && d < best) {
                an = GetDirectionAngleXZ(a, o);
                df = GetAngleDifference((s16)an, (s16)FLD16(a, 0x12));
                if ((df < 0 ? -df : df) < 0xAA) {
                    best = d;
                    found = 1;
                    *ang = an;
                    *obj = o;
                }
            }
        }
        lst = (u8 *)VisibleObjectList;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)VisibleObjectList, 8);
    }
    return found;
}

// 0x800BCC48
/* State function of the player's guided projectile / "smart" throw (probably): the object follows the player's target
 * (pl+0x4C) record: state 3 starts the particle list and the heading GuidedHeading (zero), state 0x1B copies the target block
 * (0x34 bytes) onto itself each frame, moves 13/32 of the sine table in front of the target, looks for the nearest visible object
 * in its viewing cone (FindObjectInViewCone) and turns the steering heading GuidedHeading towards it by 16 per frame (or back to zero), then
 * flies 32 steps of MoveActorOfSlot per frame at the speed of the heading (homing speed 512 towards the object), leaving a particle
 * every 8th step (D_800D1B90), and reacts to a hit (ApplyHitRecord; hit class 0x900 starts NotifyPlayerOfSlotTarget). The player pays one
 * point of the record halfword 0x24 each time the countdown 2 ends; it ends when the pad mask in D_80082B60 is pressed or the
 * points are used up (state 0x1F). Returns 0 (running) or 2 (done, or the player has no target). */
u32 GuidedProjectileState(FileSlot *f)
{
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s3;
    u8 *s7 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *tslot = (u8 *)FLD32(s7, 0x4C);
    u8 *fp = (u8 *)FLD32(s3, 0x44);
    u8 *s1;
    u8 *s6 = s3 + 0x48;
    s32 pos[3];
    s16 heading;
    u8 *near_obj;
    u32 st;
    s32 i, cur, dx, dz, dist, d, mask;
    MoveOut out;
    u8 *p;
    s32 sv;

    if (tslot == NULL) {
        return 2;
    }
    st = FLD16(f, 0x32);
    s1 = (u8 *)FLD32(tslot, 0x38);
    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(s6);
        FLD16(s3, 0x3E) = 1;
        GuidedHeading = 0;
        if ((s16)FLD16((u8 *)FLD32(s7, 0x64), 0x24) <= 0) {
            return 2;
        }
        FLD16(f, 0x32) = 0x1B;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s3, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    CopyBytes(s0, s1, 0x34);
    FLD16(s0, 0x20) = 0;
    FLD16(s0, 0x22) = 0;
    FLD16(s0, 0x24) = 0;
    D_800D1B91 = D_800D1B91 + 1;
    if ((D_800D1B91 & 3) == 0) {
        PlaySoundAtPosition((const s32 *)s0, 0x52);
    }
    {
        u16 a3 = FLD16(s0, 0x12);

        sv = SineTable[a3 & 0xFFF];
        FLD32(s0, 0) = FLD32(s0, 0) + ((sv * 13) >> 5);
        FLD32(s0, 4) = FLD32(s0, 4) + 0x100;
        sv = SineTable[((s16)a3 + 0x400) & 0xFFF];
        FLD32(s0, 8) = FLD32(s0, 8) + ((sv * 13) >> 5);
        pos[0] = FLD32(s0, 0);
        pos[1] = FLD32(s0, 4);
        pos[2] = FLD32(s0, 8);
        heading = a3;
    }
    near_obj = NULL;
    if ((u16)FindObjectInViewCone(s0, (u16 *)&heading, &near_obj) != 0) {
        d = GetAngleDifference(heading, (s16)FLD16(s0, 0x12));
        cur = GuidedHeading;
        heading = d;
        if (cur < (s16)d - 0x10) {
            GuidedHeading = cur + 0x10;
        } else if ((s16)d + 0x10 < cur) {
            GuidedHeading = cur - 0x10;
        } else {
            GuidedHeading = d;
        }
    } else {
        u16 v = (u16)GuidedHeading;

        if ((u16)(v - 0x801) < 0x7FF) {
            GuidedHeading = v + 0x10;
        } else if ((u16)(v - 1) < 0x7FF) {
            GuidedHeading = v - 0x10;
        }
    }
    if (heading == GuidedHeading && near_obj != NULL) {
        dx = (s32)FLD32(near_obj, 0) - (s32)FLD32(s0, 0);
        dz = (s32)FLD32(near_obj, 8) - (s32)FLD32(s0, 8);
        dist = SquareRoot0(dx * dx + dz * dz);
        if (dist == 0) {
            dist = 1;
        }
        FLD16(s0, 0x1C) = (dz << 9) / dist;
        FLD16(s0, 0x1A) = 0;
        FLD16(s0, 0x18) = (dx << 9) / dist;
        heading = FLD16(s0, 0x12) - (u16)GuidedHeading;
    } else {
        u16 v1 = FLD16(s0, 0x12) - (u16)GuidedHeading;

        FLD16(s0, 0x18) = SineTable[v1 & 0xFFF] >> 3;
        heading = v1;
        FLD16(s0, 0x1A) = 0;
        FLD16(s0, 0x1C) = SineTable[((s16)v1 + 0x400) & 0xFFF] >> 3;
    }
    for (i = 0; i < 0x20; i++) {
        MoveActorOfSlot(f, (Actor *)s0, &out);
        if (D_800D1B90 == 7) {
            p = AllocActorParticle((Actor *)s0, s6);
            if (p != NULL) {
                p[0x28] = 2;
                p[0x29] = 0x54;
                FLD16(p, 0) = FLD32(s0, 0) - pos[0];
                FLD16(p, 2) = 0;
                FLD16(p, 8) = 0x400;
                FLD16(p, 0xA) = 0;
                FLD16(p, 0xC) = 0x1800 - (u16)heading;
                FLD16(p, 0x10) = 0x40;
                FLD16(p, 0x12) = 0x200;
                FLD16(p, 0x2A) = 0xD;
                FLD16(p, 4) = FLD32(s0, 8) - pos[2];
            }
            D_800D1B90 = 0;
        }
        D_800D1B90 = D_800D1B90 + 1;
        if (out.h0 != 0) {
            ApplyHitRecord((u32 *)&out, f, s0, fp);
            if (out.f08 != NULL && (FLD16(out.f08, 0x36) & 0xFF00) == 0x900) {
                NotifyPlayerOfSlotTarget((FileSlot *)&out, 0);
            }
            break;
        }
    }
    if ((s16)FLD16(s3, 0x3E) > 0) {
        FLD16(s3, 0x3E) = FLD16(s3, 0x3E) - 1;
    }
    if ((s16)FLD16(s3, 0x3E) == 0) {
        u8 *rec = (u8 *)FLD32(s7, 0x64);

        FLD16(rec, 0x24) = FLD16(rec, 0x24) - 1;
        FLD16(s3, 0x3E) = 2;
    }
    mask = PadHeldState[0] & D_80082B60;
    if (mask != 0 || (s16)FLD16((u8 *)FLD32(s7, 0x64), 0x24) <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
draw:
    AgeParticleChain(s6);
    DrawParticleChain((Actor *)pos, GetTextureOffset(6), s6);
    return 0;
}

// 0x800BD238
/* State function of a bouncing thrown object (probably): state 3 starts the particle list (CreateOrbitingSparks for class 0x1200) and a
 * countdown of 0x50 + rand & 0x1F; state 0x1B moves it with the bounce physics StepBouncingObject (result 1 or 2: it came to rest
 * or stopped, result 2 also resets the countdown to 1, state 0x1D) and leaves a trail particle while the angles spin; state 0x1D
 * only emits particles when the descriptor id is 0. When the countdown ends it restarts (state 3, pending argument = descriptor
 * word 4). Spawns the descriptor effect (StartModelEffectThunk) when the id is set. Returns 0. */
u32 BouncingThrownObjectState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s1;
    u8 *s3 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u32 r;

    if (st == 0x1B) {
        goto move;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto count;
        }
        ClearParticleList(s4);
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        FLD16(s1, 0x3E) = (GetRandomNumber() & 0x1F) + 0x50;
        FLD16(f, 0x32) = 0x1B;
        goto move;
    }
    if (st == 0x1D) {
        if (FLD16(s3, 0x10) == 0) {
            AllocActorParticle((Actor *)s1, s4);
        }
    }
    goto count;

move:
    r = StepBouncingObject(f, s0, s3, &out) & 0xFFFF;
    if (r == 1) {
        FLD16(f, 0x32) = 0x1D;
    } else if (r == 2) {
        FLD16(s1, 0x3E) = 1;
        FLD16(f, 0x32) = 0x1D;
    }
    AllocActorParticle((Actor *)s0, s4);
    FLD16(s0, 0x10) = (FLD16(s0, 0x10) + 0x40) & 0xFFF;
    FLD16(s0, 0x12) = (FLD16(s0, 0x12) + 0x4A) & 0xFFF;
    FLD16(s0, 0x14) = (FLD16(s0, 0x14) + 0x5E) & 0xFFF;
count:
    if ((s16)FLD16(s1, 0x3E) > 0) {
        FLD16(s1, 0x3E) = FLD16(s1, 0x3E) - 1;
        if ((s16)FLD16(s1, 0x3E) > 0) {
            goto spawn;
        }
    }
    if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
        EndOrbitingSparks(s0);
    }
    FLD16(f, 0x32) = 3;
    FLD32(f, 8) = FLD32(s3, 4);
spawn:
    if (FLD16(s3, 0x10) != 0) {
        StartModelEffectThunk((u32)s1, s0, FLD16(s3, 0x10), 0);
    }
    DrawActorParticles((Actor *)s0, NULL, s4, s1);
    return 0;
}

// 0x800BD428
/* Goes through the list ObjectQueue and for every entry of class 0x500 that is not in state 0x19 and has a block record (object
 * +0x38): mode 1 hits it with ApplyHit (0x200, 0xC), any other mode sets the byte 0xA of that record to 8. */
void HitOrAlertAllEnemies(u32 mode)
{
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *next, *rec;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        next = (u8 *)FLD32(node, 0);
        if ((FLD16(node, 0x36) & 0xFF00) == 0x500 && FLD16(node, 0x32) != 0x19) {
            rec = (u8 *)FLD32((u8 *)FLD32(node, 0x38), 0x38);
            if (rec != NULL) {
                if ((mode & 0xFFFF) == 1) {
                    ApplyHit((FileSlot *)node, NULL, 0x200, 0xC);
                } else {
                    rec[0xA] = 8;
                }
            }
        }
        node = next;
    }
}

// 0x800BD4EC
/* State function of the screen colour sweep (probably): state 3 sets the flag 0x200 in GameStateFlags, a timer of 0x1E, applies
 * HitOrAlertAllEnemies(0), copies the three words ScaleVectors..78 into ScaleVectors[24]..D8 and goes to state 0x1C; state 0x1C counts the timer
 * down and adds 0xFA / 0x50 / 0xFA to the three words every frame; when the timer is over it applies HitOrAlertAllEnemies(1), clears
 * the flag again and returns 2. Returns 0 (running) or 2 (done). */
u32 ScreenColourSweepState(FileSlot *f)
{
    u8 *o = (u8 *)FLD32(f, 0x38);
    u32 st = FLD16(f, 0x32);

    if (st == 0x1C) {
        if ((s16)FLD16(o, 0x3E) > 0) {
            FLD16(o, 0x3E) = FLD16(o, 0x3E) - 1;
        }
        ScaleVectors[24] = ScaleVectors[24] + 0xFA;
        ScaleVectors[26] = ScaleVectors[26] + 0xFA;
        ScaleVectors[25] = ScaleVectors[25] + 0x50;
        if ((s16)FLD16(o, 0x3E) > 0) {
            return 0;
        }
        HitOrAlertAllEnemies(1);
        GameStateFlags[0] = GameStateFlags[0] & ~0x200;
        return 2;
    }
    if (st == 3) {
        GameStateFlags[0] = GameStateFlags[0] | 0x200;
        FLD16(o, 0x3E) = 0x1E;
        HitOrAlertAllEnemies(0);
        ScaleVectors[24] = ScaleVectors[0];
        ScaleVectors[25] = ScaleVectors[1];
        ScaleVectors[26] = ScaleVectors[2];
        FLD16(f, 0x32) = 0x1C;
    }
    return 0;
}

// 0x800BD624
/* State function of a bouncing thrown object, variant of BouncingThrownObjectState without the class hook and the id check: state 3 sets a
 * countdown of 0x14 (state 0x1B), the bounce physics StepBouncingObject (result 1 / 2 -> state 0x1D, result 2 also countdown 1), a trail
 * particle and the spinning angles; when the countdown ends it restarts (state 3, pending argument = descriptor word 4). Spawns
 * the descriptor effect (StartModelEffectThunk) every frame. Returns 0. */
u32 BouncingThrownObjectState2(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s1;
    u8 *s3 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u32 r;

    if (st == 3) {
        FLD16(s1, 0x3E) = 0x14;
        FLD16(f, 0x32) = 0x1B;
        goto move;
    }
    if (st == 0x1B) {
        goto move;
    }
    goto count;

move:
    r = StepBouncingObject(f, s0, s3, &out) & 0xFFFF;
    if (r == 1) {
        FLD16(f, 0x32) = 0x1D;
    } else if (r == 2) {
        FLD16(s1, 0x3E) = 1;
        FLD16(f, 0x32) = 0x1D;
    }
    FLD16(s0, 0x10) = (FLD16(s0, 0x10) + 0x40) & 0xFFF;
    FLD16(s0, 0x12) = (FLD16(s0, 0x12) + 0x4A) & 0xFFF;
    FLD16(s0, 0x14) = (FLD16(s0, 0x14) + 0x5E) & 0xFFF;
    AllocActorParticle((Actor *)s0, s4);
count:
    if ((s16)FLD16(s1, 0x3E) > 0) {
        FLD16(s1, 0x3E) = FLD16(s1, 0x3E) - 1;
        if ((s16)FLD16(s1, 0x3E) > 0) {
            goto spawn;
        }
    }
    FLD16(f, 0x32) = 3;
    FLD32(f, 8) = FLD32(s3, 4);
spawn:
    StartModelEffectThunk((u32)s1, s0, FLD16(s3, 0x10), 0);
    DrawActorParticles((Actor *)s0, NULL, s4, s1);
    return 0;
}

// 0x800BD78C
/* State function of the player's held beam weapon (probably): every frame the object is put at the player's hand
 * (player record +0x1108) with the player's angles, a direction is built (in the special camera mode 0x4B a point 0x3C0 in front of
 * the camera, otherwise 0x1E in front of the player's view) and the beam is traced in 33 steps of MoveActorOfSlot from the start
 * position, leaving one particle per free step (green with descriptor id 0x73, red otherwise). A hit object gets ApplyHit
 * (every 160 frames for hit type 6, or - depending on the game mode CurrentLevelNumber / AreaVariant - with kind 0xD), then the start
 * position is restored. The beam ends when the pad mask D_80082B60 was held for 0x3C frames or the player's state flags 0x20 /
 * 0x2000 are set or his halfword 0x46 is below 2 (clears the flags 0x88 of the record halfword 0, state 0x1F); every 6th frame it calls
 * ApplyPlayerDamageOrHeal(1). State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 HeldBeamWeaponState(FileSlot *f)
{
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *fp = s3;
    u8 *list = s3 + 0x48;
    u8 *s7 = (u8 *)FLD32(s3, 0x44);
    u32 st = FLD16(f, 0x32);
    u8 *s4, *rec, *cam;
    s16 ang[4], vb[4];
    s32 tgt[3], start[3];
    MoveOut out;
    u16 i;
    u8 *p, *hit;
    s32 n, c, a2;
    void *tex;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(list);
        FLD16(s3, 0x3E) = 0;
        FLD16(f, 0x32) = 0x1B;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s3, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    s4 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    rec = (u8 *)FLD32(s4, 0x68);
    FLD32(s3, 0) = FLD32(rec, 0x1108);
    FLD32(s3, 4) = FLD32(rec, 0x110C);
    FLD32(s3, 8) = FLD32(rec, 0x1110);
    FLD16(s3, 0x10) = FLD16(s4, 0x10);
    FLD16(s3, 0x12) = FLD16(s4, 0x12);
    FLD16(s3, 0x14) = FLD16(s4, 0x14);
    cam = (u8 *)GetCameraBlock();
    if (FLD16(cam, 0x86) == 0x4B) {
        vb[0] = 0;
        vb[1] = 0;
        vb[2] = 0x3C0;
        ang[1] = 0;
        ang[2] = 0;
        ang[0] = FLD16(cam, 0x10) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        ang[0] = 0;
        ang[1] = FLD16(cam, 0x12) & 0xFFF;
        ang[2] = FLD16(cam, 0x14) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        tgt[0] = FLD32(cam, 0) + vb[0];
        tgt[1] = FLD32(cam, 4) + vb[1];
        tgt[2] = FLD32(cam, 8) + vb[2];
        vb[0] = (tgt[0] - (s32)FLD32(s3, 0)) >> 5;
        vb[1] = (tgt[1] - (s32)FLD32(s3, 4)) >> 5;
        vb[2] = (tgt[2] - (s32)FLD32(s3, 8)) >> 5;
        FLD16(s3, 0x18) = vb[0];
        FLD16(s3, 0x1A) = vb[1];
        FLD16(s3, 0x1C) = vb[2];
    } else {
        vb[0] = 0;
        vb[1] = 0;
        vb[2] = 0x1E;
        ang[1] = 0;
        ang[2] = 0;
        ang[0] = (FLD16(s4, 0x34) + FLD16(s4, 0x10) - 0x800) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        ang[0] = 0;
        ang[2] = 0;
        ang[1] = (FLD16(s4, 0x36) + FLD16(s4, 0x12) - 0x800) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
    }
    start[0] = FLD32(s3, 0);
    start[1] = FLD32(s3, 4);
    start[2] = FLD32(s3, 8);
    for (i = 0; i < 0x21; i++) {
        MoveActorOfSlot(f, (Actor *)s3, &out);
        if (out.h0 == 0) {
            p = AllocActorParticle((Actor *)s3, list);
            if (p != NULL) {
                FLD16(p, 0) = FLD32(s3, 0) - start[0];
                FLD16(p, 2) = FLD32(s3, 4) - start[1];
                FLD16(p, 0x10) = 0x20;
                FLD16(p, 0x12) = 0x20;
                FLD16(p, 4) = FLD32(s3, 8) - start[2];
                if (FLD16(s7, 0x10) == 0x73) {
                    p[0x18] = 0;
                    p[0x19] = (GetRandomNumber() & 0x7F) + 0x64;
                } else {
                    p[0x18] = (GetRandomNumber() & 0x7F) + 0x64;
                    p[0x19] = 0;
                }
                p[0x1A] = 0;
            }
            continue;
        }
        hit = (u8 *)out.f08;
        if (hit == NULL) {
            break;
        }
        n = (s16)FLD16(fp, 0x3E);
        if (out.h0 == 6 && n % 160 == 0) {
            u8 *hrec = (u8 *)FLD32(hit, 0x38);

            if (FLD16(s7, 0x10) == 0x73) {
                a2 = 1;
                if (FLD16((u8 *)FLD32(hrec, 0x34), 0x16) & 0x80) {
                    a2 = 2;
                }
            } else {
                a2 = 2;
            }
            ApplyHit((FileSlot *)hit, f, a2, 5);
            break;
        }
        c = CurrentLevelNumber[0];
        if (FLD16(s7, 0x10) == 0x73) {
            if (c == 0 || (u32)(c - 0x10) < 2 || AreaVariant[0] != 1) {
                break;
            }
        } else {
            if (c != 0 && !((u32)(c - 0x10) < 2) && AreaVariant[0] == 1) {
                break;
            }
        }
        ApplyHit((FileSlot *)hit, f, 0, 0xD);
        break;
    }
    FLD32(s3, 0) = start[0];
    FLD32(s3, 4) = start[1];
    FLD32(s3, 8) = start[2];
    n = FLD16(fp, 0x3E) + 1;
    FLD16(fp, 0x3E) = n;
    if ((D_80082B60 & PadHeldState[0]) == 0 || (s16)n < 0x3C) {
        c = FLD32(s4, 0x58) & 0x2020;
        if (!(c == 0x20 || c == 0x2000 || FLD16(s4, 0x46) < 2)) {
            goto tick;
        }
    }
    {
        u8 *r2 = (u8 *)FLD32(s4, 0x68);

        FLD16(r2, 0) = FLD16(r2, 0) & 0xFF77;
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s3);
    }
tick:
    if ((s16)FLD16(fp, 0x3E) % 6 == 0) {
        ApplyPlayerDamageOrHeal(1);
    }
draw:
    tex = GetTextureOffset(6);
    UpdateParticleChain(list, *(u32 (**)(Particle *))(s7 + 8));
    DrawParticleChain((Actor *)s3, tex, list);
    return 0;
}

// 0x800BDDD4
/* Spawns a projectile of the kind `kind` (kinds from 0x18 on are shifted by 2) for the owner actor `owner` at position `pos`: takes
 * the kind record of the table ProjectileKinds (40 bytes each: state function at +0, flags +0xC, velocity +0x14..0x18, speed +0x18,
 * sound +0x22), creates the slot (class 0x1000 | kind, 0x1200 for an owner with halfword 0x8C > 0, or 0x400 without a target),
 * copies position, angles and the owner's words 0x28..0x30 and builds the start velocity: towards the target slot's object
 * (target +0x60) or along the owner's view (rotated by the camera in mode 0x4B), towards the player (flags 8 / 0x100 / 0x200) or
 * along the owner's yaw with the record velocity. A velocity of 1000 or more in x / z frees the slot again and returns NULL. Returns
 * the new slot, or NULL. */
FileSlot *SpawnProjectile(Vehicle *owner_, int tgt_, s32 *pos, int kind_)
{
    u8 *owner = (u8 *)owner_;
    u8 *tgt_slot = (u8 *)(u32)tgt_;
    u32 kind = kind_;
    u8 *rec;
    FileSlot *slot;
    u8 *obj;
    s16 vel[4];
    s16 ang[4];
    Vec3 d;
    u8 *cam;
    u8 *tobj;
    s32 m;

    if ((kind & 0xFFFF) >= 0x18) {
        kind = kind_ - 2;
    }
    rec = ProjectileKinds + (kind & 0xFFFF) * 40;
    slot = AllocFileSlot((FileCb)FLD32(rec, 0), -1);
    if (slot == NULL) {
        return NULL;
    }
    FLD16(slot, 0x36) = kind | 0x1000;
    if (FLD16(rec, 0xC) & 1) {
        InitSlotObject(slot);
    }
    obj = (u8 *)FLD32(slot, 0x38);
    FLD32(obj, 0) = pos[0];
    FLD32(obj, 4) = pos[1];
    FLD32(obj, 8) = pos[2];
    FLD16(obj, 0x10) = FLD16(owner, 0x10);
    FLD16(obj, 0x12) = FLD16(owner, 0x12);
    FLD16(obj, 0x20) = 0;
    FLD16(obj, 0x22) = 0;
    FLD16(obj, 0x24) = 0;
    FLD16(obj, 0x18) = 0;
    FLD16(obj, 0x1A) = 0;
    FLD16(obj, 0x1C) = 0;
    FLD16(obj, 0x14) = FLD16(owner, 0x14);
    vel[0] = FLD16(rec, 0x14);
    vel[1] = FLD16(rec, 0x16);
    vel[2] = FLD16(rec, 0x18);

    if (tgt_slot != NULL) {
        if ((s16)FLD16(tgt_slot, 0x8C) > 0) {
            FLD16(slot, 0x36) = (u8)FLD16(slot, 0x36) | 0x1200;
            EmptyPlayerEnergy((Actor *)tgt_slot);
        }
        if (FLD16(rec, 0xC) & 0x10) {
            if ((D_80082B60 & PadHeldState[0]) == 0) {
                D_800D2FDA = D_80082B4C;
            }
            m = D_800D2FDA;
            vel[0] = m < 9 ? (u32)(m * vel[0]) >> 3 : vel[0];
            vel[1] = m < 9 ? (u32)(m * vel[1]) >> 3 : vel[1];
            vel[2] = m < 9 ? (u32)(m * vel[2]) >> 3 : vel[2];
        }
        if (FLD32(tgt_slot, 0x60) != 0 && !(FLD32(rec, 0xC) & 0x18)) {
            tobj = (u8 *)FLD32((u8 *)FLD32(tgt_slot, 0x60), 0x38);
            d.x = FLD32(tobj, 0) - FLD32(owner, 0);
            d.y = FLD32(tobj, 4) - FLD32(owner, 4);
            d.z = FLD32(tobj, 8) - FLD32(owner, 8);
            goto aim;
        }
        cam = (u8 *)GetCameraBlock();
        if (FLD16(cam, 0x86) == 0x4B) {
            ang[1] = 0;
            ang[2] = 0;
            ang[0] = FLD16(cam, 0x10) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
            ang[0] = 0;
            ang[2] = 0;
            ang[1] = FLD16(cam, 0x12) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
        } else {
            ang[1] = 0;
            ang[2] = 0;
            ang[0] = (FLD16(tgt_slot, 0x34) + FLD16(owner, 0x10) - 0x800) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
            ang[0] = 0;
            ang[2] = 0;
            ang[1] = (FLD16(tgt_slot, 0x36) + FLD16(owner, 0x12) - 0x800) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
        }
    } else {
        u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);

        FLD16(slot, 0x36) = (u8)FLD16(slot, 0x36) | 0x400;
        if (!(FLD16(rec, 0xC) & 8)) {
            s32 up = (FLD32(pl, 0x58) & 4) ? 0x100 : 0x200;

            d.x = FLD32(pl, 0) - pos[0];
            d.y = FLD32(pl, 4) - pos[1] + up;
            d.z = FLD32(pl, 8) - pos[2];
            goto aim;
        } else {
            s32 sp_ = (s16)FLD16(rec, 0x18);
            s32 s1 = SineTable[FLD16(owner, 0x12) & 0xFFF];
            s32 c1 = SineTable[((s16)FLD16(owner, 0x12) + 0x400) & 0xFFF];
            s32 w = (s16)FLD16(rec, 0x14);

            vel[0] = ((sp_ * s1) >> 12) + ((w * c1) >> 12);
            vel[2] = ((sp_ * c1) >> 12) + ((w * s1) >> 12);
            vel[1] = FLD16(rec, 0x16);
        }
    }
    goto check;

aim:
    NormalizeAndClampVector(&d);
    vel[0] = (d.x * (s16)FLD16(rec, 0x18)) / 4096;
    vel[1] = (d.y * (s16)FLD16(rec, 0x18)) / 4096;
    vel[2] = (d.z * (s16)FLD16(rec, 0x18)) / 4096;

check:
    if ((vel[0] < 0 ? -vel[0] : vel[0]) >= 0x3E8 || (vel[2] < 0 ? -vel[2] : vel[2]) >= 0x3E8) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    FLD16(obj, 0x18) = vel[0];
    FLD16(obj, 0x1A) = vel[1];
    FLD16(obj, 0x1C) = vel[2];
    FLD16(obj, 0x28) = FLD16(owner, 0x28);
    FLD32(obj, 0x2C) = FLD32(owner, 0x2C);
    FLD32(obj, 0x30) = FLD32(owner, 0x30);
    if ((s16)FLD16(rec, 0x22) != 0) {
        PlaySoundAtPosition((const s32 *)obj, FLD16(rec, 0x22) & 0xFFFF);
    }
    return slot;
}

// 0x800BE3E4
/* Finds the nearest suitable target in the object list ObjectQueue for the object `obj` within the distance `range`: the entry's
 * distance (ApproxDistanceXZ) must be below range and below the best so far, the kind `kind` (0..4) picks a test on the entry (0: any;
 * 1: IsValidMeleeTarget; 2: bit 7 of the type byte 0x16 of its record; 3: bit 0 of the type word; 4: bits 0x81 clear), entries whose
 * halfword 0x52 lies in 0x400..0xC00, that IsEnemyDeadOrMissing rejects, in state 0x19, or that are listed in the exclusion bytes
 * `excl` (IsSlotKindListed, may be NULL) are skipped. Returns the entry, or NULL. */
void *FindTargetForObject(u8 *obj, u32 kind_, u8 *excl, u32 range)
{
    u32 best = (u32)-1;
    u8 *res = NULL;
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u32 kind = kind_ & 0xFFFF;
    u8 *o;
    u32 d;
    u32 ok;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        o = (u8 *)FLD32(node, 0x38);
        d = ApproxDistanceXZ(o, obj);
        if (d < (u16)range && d < best) {
            u8 *rec = (u8 *)FLD32(o, 0x34);

            ok = 1;
            switch (kind) {
            case 0:
                ok = 1;
                break;
            case 1:
                ok = IsValidMeleeTarget((FileSlot *)node);
                break;
            case 2:
                ok = rec[0x16] >> 7;
                break;
            case 3:
                ok = FLD16(rec, 0x16) & 1;
                break;
            case 4:
                ok = (FLD16(rec, 0x16) & 0x81) == 0;
                break;
            default:
                ok = 1;
                break;
            }
            if ((u16)(FLD16(o, 0x52) - 0x400) < 0x801) {
                ok = 0;
            }
            if ((u16)IsEnemyDeadOrMissing((FileSlot *)node) != 0) {
                ok = 0;
            }
            if (FLD16(node, 0x32) == 0x19) {
                ok = 0;
            }
            if (excl != NULL) {
                if ((u16)IsSlotKindListed(excl, (FileSlot *)node) != 0) {
                    ok = 0;
                }
            }
            if ((u16)ok != 0) {
                best = d;
                res = node;
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    return res;
}

// 0x800BE5E0
/* Maps an id: 0x19 -> 0x77, 0x1B -> 0x100, anything else -> id + 0x78 (16 bit). */
u16 MapEventIdToIndex(u32 id)
{
    u32 v = id & 0xFFFF;

    if (v == 0x19) {
        return 0x77;
    }
    if (v == 0x1B) {
        return 0x100;
    }
    return (id + 0x78) & 0xFFFF;
}

// 0x800BE614
/* Empty function. */
void EmptyOvl2Function(void)
{
}

// 0x800BE61C
/* Event counter access: maps the id with MapEventIdToIndex to an index into the byte table GlobalByteTable (ids of 0x100 and more give 0)
 * and, for the ids below 0x1A, changes the counter by the sign of `delta` by the kind of the id: ids 0, 6..10, 14, 15, 17..22,
 * 24 set the flag to 1 (delta > 0); ids 1..5 count up (below 0xFE) or down (above 0); ids 11, 12, 16, 23, 25 count up below 4 and id
 * 13 up below 6. Returns the counter value. */
u16 ChangeEventCounter(u32 id_, int delta, int unused)
{
    u32 id = id_ & 0xFFFF;
    u32 idx = MapEventIdToIndex(id);
    u8 *t = GlobalByteTable;

    if ((idx & 0xFFFF) >= 0x100) {
        return 0;
    }
    if (id >= 0x1A) {
        return 0;
    }
    switch (id) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if ((s16)delta > 0) {
            if (t[idx & 0xFFFF] < 0xFE) {
                t[idx & 0xFFFF] = t[idx & 0xFFFF] + 1;
            }
        } else if ((s16)delta < 0) {
            if (t[idx & 0xFFFF] != 0) {
                t[idx & 0xFFFF] = t[idx & 0xFFFF] - 1;
            }
        }
        break;
    case 11:
    case 12:
    case 16:
    case 23:
    case 25:
        if ((s16)delta > 0 && t[idx & 0xFFFF] < 4) {
            t[idx & 0xFFFF] = t[idx & 0xFFFF] + 1;
        }
        break;
    case 13:
        if ((s16)delta > 0 && t[idx & 0xFFFF] < 6) {
            t[idx & 0xFFFF] = t[idx & 0xFFFF] + 1;
        }
        break;
    default:
        if ((s16)delta > 0) {
            t[idx & 0xFFFF] = 1;
        }
        break;
    }
    return t[idx & 0xFFFF];
}

// 0x800BE754
/* Event counter access for the event record r (type byte at +2): ChangeEventCounter with the signed step `dir`. */
u16 ChangeEventRecordCounter(EventRecord *r, int dir)
{
    return ChangeEventCounter(((u8 *)r)[2], (s16)dir, 0) & 0xFFFF;
}
