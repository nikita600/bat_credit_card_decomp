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
/* Counts down the "hit" timer of an object's slot: finds the object's slot in the list HitTimerSlotList, and by the kind
 * (GetObjectVisibility) decrements byte 7 of its block for kind 1; otherwise byte 6, and for the kinds 6 and 8 also the global
 * counters Var(0x60) / Var(0x5F) (each stops at 0). */
void DecrementObjectHitTimer(void *p)
{
    Fsm *s = RewindListCursor(P32_GET(HitTimerSlotList));
    HitTimerObj *o;
    u8 k;
    u8 *cnt;

    if (s == NULL) {
        return;
    }
    o = (HitTimerObj *)P32_GET(s->obj);
    k = GetObjectVisibility(p);
    if (k == 1) {
        if (o->count7 != 0) {
            o->count7--;
        }
        return;
    }
    if (o->count6 != 0) {
        o->count6--;
    }
    if (k == 6) {
        cnt = &GlobalByteTable[0x60];
    } else if (k == 8) {
        cnt = &GlobalByteTable[0x5F];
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
    Fsm *s = RewindListCursor(P32_GET(HitTimerSlotList));
    HitTimerObj *o;

    if (s != NULL) {
        o = (HitTimerObj *)P32_GET(s->obj);
        if ((u8)GetObjectVisibility(p) == 1) {
            o->count7++;
        } else {
            o->count6++;
        }
    }
}

// 0x800B3094
/* Finds the object in the list VisibleObjectList that is closest to the given slot's object (GetApproxDistanceXZ distance) and returns
 * the closest one that is also within 0x2800 units, nearer than the best so far in the plane (GetSVectorDistance) and has a free
 * line (IsFacingWithinLimit with 0xF74); *out receives the plain closest object (distance < 0x1600). */
FileSlot *FindNearestVisibleObject(Fsm *slot, FileSlot **out)
{
    Actor *me = (Actor *)P32_GET(slot->obj);
    int bestAny = 0x1600;
    int bestSee = 0x1600;
    s16 zero[3] = {0, 0, 0};
    s16 diff[3];
    s16 sub[3];
    FileSlot *res = NULL;
    Fsm *s;

    *out = NULL;
    for (s = RewindListCursor(P32_GET(VisibleObjectList)); s != NULL; s = AdvanceListCursor(P32_GET(VisibleObjectList))) {
        Actor *other = (Actor *)P32_GET(s->obj);
        int d;

        if (other == me) {
            continue;
        }
        d = GetApproxDistanceXZ((const s32 *)other, (const s32 *)me);
        if (d < bestAny) {
            bestAny = d;
            *out = s;
        }
        if (d < 0x2800) {
            int r;

            diff[0] = me->x - other->x;
            diff[1] = me->y - other->y;
            diff[2] = me->z - other->z;
            r = GetSVectorDistance(zero, diff, sub);
            if (r < bestSee) {
                if ((u16)IsFacingWithinLimit((const s32 *)me, (const s32 *)other, 0xF74) != 0) {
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
    Fsm *s = RewindListCursor(P32_GET(VisibleObjectList));
    Vehicle *o;
    int r;

    if (s == NULL) {
        return;
    }
    r = EffectModeBits[0] & 3;
    o = (Vehicle *)P32_GET(s->obj);
    if ((r == 2 && AreaVariant[0] != 2) || (r != 2 && r == 1) || (u8)GetObjectVisibility(o) == 6 || (u8)GetObjectVisibility(o) == 2 ||
        (u8)GetObjectVisibility(o) == 8) {
        o->flags |= 1;
    } else {
        o->flags &= 0xFFFE;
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
    int x;
    int z;
    TileRec *r;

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
    r = (TileRec *)GetObjectRecordAtPos(x, z);
    if (r == NULL) {
        return 0;
    }
    if (r->b3 == 0xD3) {
        return 1;
    }
    if (r->b3 == 0xF3 && (u16)flag != 0) {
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
 * the object block gets state 0x1D in its slot, the start values from the kind table ObjectKindStartTable (speed 'x << 9 / 20 << 12'),
 * the position and angle, the model index from AngleToDirectionNumber and cleared timers, runs the set-up calls (RegisterActorInCell,
 * ComputeVehicleSidePoints, TestObjectCollisions) and finally the ground height at that position. */
void PlaceObjectOnSpawnPoint(Fsm *s1, Fsm *unused)
{
    s32 pos[3];
    s16 aux[6];
    Vehicle *o = (Vehicle *)P32_GET(s1->obj);
    u8 k;
    int v1;
    int t;
    int r;

    if ((u16)PickVehicleSpawnPoint(pos, aux, 1) == 0) {
        return;
    }
    s1->state = 0x1D;
    k = o->bDD;
    v1 = ObjectKindStartTable[k * 16] << 9;
    o->bumped = 0;
    o->b104 = 0;
    o->flags &= 0xFFF9;
    o->b105 = 1;
    t = (v1 / 20) << 12;
    o->targetSpeed = t;
    o->speed = t;
    o->x = pos[0];
    o->y = pos[1];
    o->rotX = 0;
    o->rotY = 0;
    o->rotZ = 0;
    o->velX = 0;
    o->velY = 0;
    o->velZ = 0;
    o->pushX = 0;
    o->pushY = 0;
    o->pushZ = 0;
    o->pushY = -8;
    o->rotY = aux[0];
    (o->z = pos[2]);
    r = AngleToDirectionNumber(aux[0]);
    o->b109 = r;
    o->b10A = r;
    o->pitch = 0;
    o->yaw = 0;
    o->roll = 0;
    o->steer = 0;
    o->steer2 = 0;
    o->moveYaw = o->rotY;
    o->bodyYaw = o->rotY;
    o->b108 = o->b109;
    LookupActorCell(NULL, (Actor *)o, SendBatCarToPlayerName);
    RegisterActorInCell2((Actor *)o, 0xB);
    ComputeVehicleSidePoints(o, o);
    TestObjectCollisions(s1, 0);
    o->y = GetMessageVerticalOffset(P32_GET(o->tile), o->x, o->z);
}

// 0x800B36EC
/* Starts the sound of an object's kind (ObjectKindSounds[kind] for kinds 0..6, buffer SteeringInputMask); returns 1, or 0 for other kinds. */
u32 StartObjectKindSound(Vehicle *o)
{
    u8 k = o->bDD;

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
void NotifyPlayerOfSlotTarget(const ContactRec *rec, u32 flag)
{
    Fsm *target;
    Vehicle *o;
    int a2;

    if (rec->kind != 0xA) {
        return;
    }
    target = P32_GET(rec->who);
    if (target == NULL) {
        return;
    }
    o = (Vehicle *)P32_GET(target->obj);
    if ((u16)flag != 1 && (u8)GetObjectVisibility(o) != 1) {
        return;
    }
    a2 = o->model == 0x26 ? 5 : 3;
    if (MarkedBitSet[0] & 2) {
        FileSlot *q = (FileSlot *)(uptr)(u32)((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->attacker;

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
        UnlinkSlot(GameSlotQueue[0], (void *)(uptr)(u32)HelperObject);
        HelperObject = 0;
    }
}

// 0x800B38A4
/* Draws / updates the helper object HelperObject (UpdateCapeSimulation, then StartShapeEffect with 0) when it exists. */
void UpdateHelperObject(void)
{
    if (HelperObject != 0) {
        UpdateCapeSimulation(P32_GET(((FileSlot *)(uptr)(u32)HelperObject)->obj));
        StartShapeEffect(P32_GET(((FileSlot *)(uptr)(u32)HelperObject)->obj), 0);
    }
}

// 0x800B38FC
/* Creates the helper object slot (state function ClothHelperState, 0x65C bytes) as a copy of the given actor's placement:
 * position, angles (0x10, 0x12, 0x14), halfword 0x28 and words 0x2C, 0x30; the actor itself is kept at 0x34, the rotation
 * speeds are cleared; the slot is put into the list GameSlotQueue. Returns the slot or NULL. */
u32 CreateHelperObject(Actor *a)
{
    Fsm *s1 = AllocFileSlot((FileCb)ClothHelperState, 0x65C);
    CapeObj *o;
    u32 v;

    if (s1 != NULL) {
        s1->flags = (u8)s1->flags | 0xB00;
        o = (CapeObj *)P32_GET(s1->obj);
        o->x = a->x;
        o->y = a->y;
        (o->z = a->z);
        o->rotX = a->rotX;
        o->rotY = a->rotY;
        v = (u16)a->rotZ;
        o->pushX = 0;
        o->pushY = 0;
        o->pushZ = 0;
        o->velX = 0;
        o->velY = 0;
        o->velZ = 0;
        o->rotZ = v;
        o->cell = a->cell;
        P32_SET(o->map, P32_GET(a->map));
        v = (u32)(uptr)P32_GET(a->tile);
        P32_SET(o->parent, a);
        o->attached = 0;
        P32_SET(o->tile, (const u8 *)(uptr)(u32)v);
        InsertSlotAtFront((void *)(uptr)(u32)GameSlotQueue[0], s1);
    }
    return (u32)(uptr)s1;
}

// 0x800B39E8
/* Looks up the three model data pointers of the player: for the helper object (or the player when there is none, by flag
 * bit 2) the entry 0 of the model table gives words 0x10, 0x14 to *a1, *a2; otherwise the entry 6 and the player's block at
 * 0x68 (+0x20, +0x5E8); word 0x18 of the entry goes to *a3. */
void GetPlayerModelTables(u32 id, u32 *a1, u32 *a2, u32 *a3)
{
    Actor *s0 = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    ModelEntry *m;
    int cond;

    if (HelperObject == 0) {
        cond = (s0->stateFlags >> 2) & 1;
    } else {
        cond = id == (u32)(uptr)P32_GET(((FileSlot *)(uptr)(u32)HelperObject)->obj);
    }
    if ((u16)cond != 0) {
        m = GetModelEntry(0);
        *a1 = (u32)(uptr)P32_GET(m->verts);
        *a2 = (u32)(uptr)P32_GET(m->arr5);
    } else {
        m = GetModelEntry(6);
        *a1 = (u32)(uptr)P32_GET(s0->mocap)->vxy;
        __asm__ volatile("" ::: "memory");   /* the original reloads the pointer: *a1 may alias it */
        *a2 = (u32)(uptr)P32_GET(s0->mocap)->vz;
    }
    __asm__ volatile("" ::: "memory");   /* keep the order of the stores and the load of the original */
    *a3 = (u32)(uptr)P32_GET(m->arr6);
}
