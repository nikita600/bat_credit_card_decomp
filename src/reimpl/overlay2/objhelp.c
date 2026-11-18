/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800B2F4C-0x800B3ACC: hypothetical source file overlay2/objhelp.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/objhelp.h"
#include "core/mapquery.h"
#include "core/models.h"
#include "core/slots.h"
#include "overlay2/cape.h"
#include "overlay2/enemies.h"
#include "overlay2/vehicle.h"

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
