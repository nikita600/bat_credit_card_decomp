/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800AA59C-0x800B2F4C: hypothetical source file overlay2/vehicle.c (anchored by an assert string; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/vehicle.h"
#include "core/map.h"
#include "core/mapquery.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/models.h"
#include "core/slots.h"
#include "core/unpack.h"
#include "overlay2/cameras.h"
#include "overlay2/cape.h"
#include "overlay2/objhelp.h"
#include "overlay2/pickups.h"
#include "overlay2/player.h"
#include "overlay2/script.h"
#include "overlay2/triggers_lights.h"
#include "overlay2/weaponfx.h"
#include "core/debug.h"

/* The level object `L` that a platform handler reaches through its file slot: slot->request (0x38) -> 0x10. */
#define PLAT_LEVEL(obj) ((MapObj *)P32_GET(((EvScript *)P32_GET(((Fsm *)(obj))->obj))->piece))

/* Number of platform entries of the level object (halfword 0x60 of the block behind 0x228 -> 4). */
#define PLAT_COUNT(L) (MAP_HEADER(L)->numPlats)

#define PLAT_ENT(L, k) (&P32_GET((L)->plats)[(k)]) /* L: MapObj * */

typedef struct Q4 {
    s16 h[4];
} Q4;

int Veh_HitTest(void *a, const Vec3 *b, FileSlot *owner) PLAT_LABEL("TestHitAgainstActiveObjects");

void Veh_Probe(void *self, Actor *t, void *owner, void *out) PLAT_LABEL("TestHitPointsAgainstMap");
/* forward declarations: the functions are in address order */
int GetSceneDirectionCode(void);

// 0x800AA59C
/* State function of a lift / moving platform (request = platform object, 0x34 = its definition): plays its start and
 * end animations (model entry 0x11 + 0x160), moves its height 0x4 by the speed 0x1A towards the target 0x40, carries the
 * player along while he stands on it (definition flag 0x40) and hands over to ApplyHit at the end (flag 1). */
int PlatformState(FileSlot *slot)
{
    PlatObj *o = (PlatObj *)P32_GET(slot->obj);
    PlatEnt *def = P32_GET(o->ent);
    Actor *pl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u16 st;
    int anim = 0x100;
    int carry = 0;
    int a1;

    if (def->model != 0xFF) {
        u8 *e = (u8 *)GetModelEntry(def->model + 0x160);
#ifdef PLATFORM_PC
        u32 v = e != NULL ? (e[0] >> 2) & 0xF : 0;   /* the PS1 reads zeros through NULL */
#else
        u32 v = (e[0] >> 2) & 0xF;
#endif

        if (v != 0) {
            anim = (v - 1) * 3 + 0x5E;
        }
    }
    st = slot->state;
    if (st == 3) {
        ClearSoundSlot(o->snd);
        slot->state = 0x1B;
        goto finish;
    }
    if (st == 0x1B) {
        goto idle;
    }
    if (st == 0x1C) {
        goto run;
    }
    if (st == 0x1D) {
        if ((u16)anim != 0x100) {
            PlaySoundAtPosition((s32 *)o, (u16)anim);
            PlaySoundAtSource((s32 *)o, (s16)(anim + 1), o->snd, 0);
        }
        slot->state = 0x1C;
        goto run;
    }
idle:
    if (o->y != o->target) {
        slot->state = 0x1D;
    }
    goto finish;
run:
    if (def->flags & 0x40) {
        s32 d = (u32)pl->y - o->y;

        if (d < 0) {
            d = -d;
        }
        if (d < 0x28) {
            carry = 1;
        }
    }
    {
        s32 y = o->y;
        s32 tgt = o->target;
        int s0 = y == tgt ? 0 : (y - tgt > 0 ? 1 : -1);
        int s1;

        o->y = y + o->speed;
        if (carry) {
            pl->y = o->y;
        }
        y = o->y;
        s1 = y == tgt ? 0 : (y - tgt > 0 ? 1 : -1);
        if (s0 != s1) {
            if ((u16)anim != 0x100) {
                StopSourceSoundInSlot((s32 *)o, -1, (s16 *)o->snd);
                PlaySoundAtPosition((s32 *)o, (u16)(anim + 2));
            }
            slot->state = 0x1B;
            o->speed = 0;
            o->y = o->target;
            if (carry) {
                pl->y = o->y;
            }
        }
    }
    if (def->flags & 1) {
        ApplyHit((FileSlot *)P32_GET(CurrentScene[0]), slot, def->dmg, 0xC);
    }
finish:
    a1 = def->model;
    if (a1 != 0xFF) {
        StartModelEffect((u8 *)o, a1 + 0x160, 0);
    }
    def->flags &= 0xBE;
    return 0;
}

// 0x800AA86C
/* Lifts a platform that the actor `a` stands under: when the block under the actor refers to a moving platform
 * object (kind byte 5 / 4) whose state is 0x1C..0x1D and which moves up (speed 0x1A negative), the platform's target
 * height 0x40 is set above the actor (+0x280 / +0x480, or by the ceiling-side rules) and its flags are marked (1 or 0x40
 * in byte 0xF of the table entry). `p` is the player's file (flags 0x58). */
void LiftPlatformUnderActor(Actor *p, Actor *a)
{
    TileRec *t = P32_GET(a->tile);
    PlatEnt *ent;
    FileSlot *e;
    PlatObj *def;
    u32 k;
    s32 limit;
    u16 st;

    if (t == 0) {
        return;
    }
    if (t->b2 & 8) {
        k = t->b5;
    } else if (t->b2 & 4) {
        k = t->b4;
    } else {
        return;
    }
    ent = PLAT_ENT(P32_GET(a->map), k);
    e = P32_GET(ent->slot);
    if (e == 0) {
        return;
    }
    def = (PlatObj *)P32_GET(e->obj);
    limit = a->y + ((p->stateFlags & 3) ? 0x280 : 0x480);
    st = e->state;
    if (st >= 0x1E || st < 0x1C) {
        return;
    }
    if (def->speed >= 0) {
        return;
    }
    if (P32_GET(a->tile)->b2 & 8) {
        if ((u32)def->y >= (u32)limit) {
            return;
        }
        limit += 0x32;
        (def->target = limit);
        if ((u32)def->y < (u32)limit) {
            s16 s = def->speed;

            if (s < 0) {
                s = -s;
            }
            def->speed = s;
        }
        ent->flags |= 1;
    } else {
        ent->flags |= 0x40;
    }
}

// 0x800AA9A8
/* Creates the moving platform number `idx` of the level object `L` (an entry of the 20 byte platform table at 0x250): a
 * file slot with the state function PlatformState and its request block, placed at the entry's start position, with its
 * map block record looked up and the cells it covers marked by MarkMapCellBlock. Returns the new slot or NULL (no such
 * entry, no free slot, no block under the platform). */
FileSlot *CreateLift(MapObj *L, int idx)
{
    u16 id = idx;
    PlatEnt *ent;
    FileSlot *slot;
    PlatObj *o;
    int hh;
    TileRec *rec;

    if (!(id < PLAT_COUNT(L))) {
        return 0;
    }
    ent = PLAT_ENT(L, id);
    slot = AllocFileSlot((FileCb)PlatformState, -1);
    if (slot == 0) {
        return slot;
    }
    o = (PlatObj *)P32_GET(slot->obj);
    P32_SET(o->ent, ent);
    P32_SET(ent->slot, slot);
    slot->flags = idx | 0x700;
    P32_SET(o->map, L);
    o->prevCell = L->cell;
    o->cell = L->cell;
    hh = L->cell;
    o->x = ((s16)(hh - (hh / 128) * 128) << 15) + ent->x;
    (o->z = ((hh / 128) << 15) + ent->z);
    o->y = ent->height << 5;
    o->unused18 = 0;
    o->speed = 0;
    o->unused1C = 0;
    (o->target = o->y);
    LookupActorCell(0, (Actor *)o, CreateLiftName);
    RegisterActorInCell2((Actor *)o, 0);
    o->pushX = 0;
    o->pushY = 0;
    o->pushZ = 0;
    o->rotX = 0;
    o->rotY = 0;
    o->rotZ = 0;
    rec = GetObjectRecordAtPos(o->x - (ent->bx << 8), o->z - (ent->bz << 8));
    P32_SET(o->rec, rec);
    if (rec == 0) {
        ReleaseFileSlot(slot);
        return 0;
    }
    if (ent->model != 0xFF) {
        SetupModelPlacement(ent->model + 0x160, (u8 *)o);
    }
    MarkMapCellBlock(id, (TileRec *)P32_GET(o->rec), ent->bx, ent->bz, (ent->flags >> 5) & 1);
    return slot;
}

// 0x800AABA4
/* Creates all platforms of the level object `L` (from the last entry down to 0) and puts each new slot into the game
 * slot list GameSlotList. */
void CreatePlatforms(MapObj *L)
{
    u16 n = PLAT_COUNT(L);

    if (n != 0) {
        do {
            u16 k = n - 1;
            FileSlot *s = CreateLift(L, k);

            if (s != 0) {
                InsertSlotAtFront(P32_GET(GameSlotList), s);
            }
            n = k;
        } while (n != 0);
    }
}

// 0x800AAC24
/* Event handler: adds rec[2] to the counter byte 0x10 of platform entry rec[1] of the level object (the entry must
 * exist); returns 3. */
int HandleAddPlatformCounterEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *e = PLAT_ENT(L, k);

        e->counter += rec->b;
    }
    return 3;
}

// 0x800AAC88
/* Event handler: subtracts rec[2] from the counter byte 0x10 of platform entry rec[1]; returns 3. */
int HandleSubPlatformCounterEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *e = PLAT_ENT(L, k);

        e->counter -= rec->b;
    }
    return 3;
}

// 0x800AACEC
/* Event handler: sets the counter byte 0x10 of platform entry rec[1] to rec[2]; returns 3. */
int HandleSetPlatformCounterEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *e = PLAT_ENT(L, k);

        e->counter = rec->b;
    }
    return 3;
}

// 0x800AAD44
/* Event condition: 3 (true) when the counter byte 0x10 of platform entry rec[1] is at least 0x80, else 2 (also when
 * the entry does not exist). */
int CheckPlatformCounterEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *e = PLAT_ENT(L, k);

        if (e->counter >= 0x80) {
            return 3;
        }
    }
    return 2;
}

// 0x800AADAC
/* Event condition on platform entry rec[1]: 3 when the entry does not exist or its platform is in state 0x1B (at
 * rest), 2 when it has no platform yet, else 1. */
int CheckPlatformAtRestEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        FileSlot *p = P32_GET(PLAT_ENT(L, k)->slot);

        if (p == 0) {
            return 2;
        }
        if (p->state == 0x1B) {
            return 3;
        }
        return 1;
    }
    return 3;
}

// 0x800AAE2C
/* Starts a platform move to its target height 0x40 (definition `def`): sets the speed 0x1A to the table speed
 * PlatformSpeeds[kind - 1] (kind 0 uses the entry's own speed byte 0x12; kind 0xFF jumps to the target at once) with the
 * direction of the move; returns the speed (0 when already there). */
int StartPlatformMove(int kind, const PlatEnt *ent, FileSlot *plat, PlatObj *def)
{
    s32 y = def->y;
    s32 tgt = def->target;
    int dir;
    int idx;
    u8 k;

    def->speed = 0;
    if (y == tgt) {
        return def->speed;
    }
    dir = tgt < y ? -1 : 1;
    k = kind;
    if (k == 0) {
        idx = ent->speedIdx;
    } else if (k == 0xFF) {
        def->y = tgt;
        return def->speed;
    } else {
        idx = (k - 1) & 0xF;
    }
    def->speed = dir * PlatformSpeeds[idx];
    return def->speed;
}

// 0x800AAEB4
/* Event action on platform entry rec[1]: rec[2] chooses the target (0 = lower position 0x8, 1 = upper position 0xA,
 * 0xFF = toggle between them), rec[3] the speed kind; a moving platform is switched to the move state 0x1D. Returns
 * 3. */
int HandleMovePlatformEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *ent = PLAT_ENT(L, k);
        FileSlot *p = P32_GET(ent->slot);

        if (p != 0) {
            u8 sub = rec->b;
            PlatObj *def = (PlatObj *)P32_GET(p->obj);
            int v = 0;

            if (sub == 1) {
                (def->target = ent->hi);
                v = StartPlatformMove(rec->c, ent, p, def);
            } else if (sub == 0) {
                (def->target = ent->lo);
                v = StartPlatformMove(rec->c, ent, p, def);
            } else if (sub == 0xFF) {
                u32 a = ent->hi;

                if (def->target != a) {
                    (def->target = a);
                } else {
                    (def->target = ent->lo);
                }
                v = StartPlatformMove(rec->c, ent, p, def);
            }
            if (v != 0) {
                p->state = 0x1D;
            }
        }
    }
    return 3;
}

// 0x800AAFB8
/* Event action on platform entry rec[1]: sets the target height 0x40 to the point rec[2] / 256 of the way between the
 * lower (0x8) and upper (0xA) position and starts the move (speed kind rec[3]). Returns 3. */
int HandleMovePlatformFractionEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *ent = PLAT_ENT(L, k);
        FileSlot *p = P32_GET(ent->slot);

        if (p != 0) {
            int t = (int)(ent->hi - ent->lo) * rec->b;
            PlatObj *def = (PlatObj *)P32_GET(p->obj);

            (def->target = t / 256);
            (def->target = (t / 256) + ent->lo);
            if (StartPlatformMove(rec->c, ent, p, def) != 0) {
                p->state = 0x1D;
            }
        }
    }
    return 3;
}

// 0x800AB088
/* Event action: stores the model number rec[2] in byte 0x11 of platform entry rec[1] and, unless it is 0xFF and the
 * platform exists, starts that model's animation on it (SetupModelPlacement). Returns 3. */
int HandleSetPlatformModelEvent(const ScriptCmd *rec, void *obj)
{
    MapObj *L = PLAT_LEVEL(obj);
    u32 k = rec->a;

    if (k < PLAT_COUNT(L)) {
        PlatEnt *ent = PLAT_ENT(L, k);
        u8 v = rec->b;

        (ent->model = v);
        if (v != 0xFF) {
            FileSlot *p = P32_GET(ent->slot);

            if (p != 0) {
                SetupModelPlacement(v + 0x160, P32_GET(p->obj));
            }
        }
    }
    return 3;
}

// 0x800AB118
/* Copies the five saved words of a save block `a` (0x12C8.. 0x12D4) into the globals SavedStartPositionX.. . */
void LoadStartPositionFromSave(SaveSlot *a)
{
    SavedStartPositionX = a->startX;
    SavedStartPositionY = a->startY;
    SavedStartPositionZ = a->startZ;
    SavedStartYaw = a->startYaw;
}

// 0x800AB150
/* The reverse of LoadStartPositionFromSave: stores the globals SavedStartPositionX.. into the save block `a`. */
void StoreStartPositionToSave(SaveSlot *a)
{
    a->startX = SavedStartPositionX;
    a->startY = SavedStartPositionY;
    a->startYaw = SavedStartYaw;
    a->startZ = SavedStartPositionZ;
}

// 0x800AB18C
/* Moves the 16 bit value `a` towards `b` by at most `step` and returns the result (halfword). */
int MoveValueTowards(int a, int b, int step)
{
    int v;
    int stop;

    if ((s16)b < (s16)a) {
        v = a - step;
        stop = (s16)v < (s16)b;
    } else {
        v = a + step;
        stop = (s16)b < (s16)v;
    }
    if (stop) {
        v = b;
    }
    return (s16)v;
}

// 0x800AB1EC
/* Moves `a` down towards `b` by `step` (never below `b`); a value that is not above `b` is returned unchanged. */
int MoveValueDownTowards(int a, int b, int step)
{
    if (b < a) {
        a = a - step;
        if (a < b) {
            a = b;
        }
    }
    return a;
}

// 0x800AB214
/* Fills the globals that describe where the player is relative to the actor `a`: distance PlayerDistance, angle PlayerAngle
 * and its difference to the actor's yaw PlayerAngleDifference, and the direction codes of these angles (PlayerAngleDirection / 1 / 2). */
void UpdatePlayerRelativeInfo(Actor *a)
{
    Actor *p = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;

    PlayerDistance = ApproxDistanceXZ(a, p);
    PlayerAngle = GetDirectionAngleXZ(a, p);
    PlayerAngleDifference = GetAngleDifference(PlayerAngle, (s16)a->rotY);
    PlayerAngleDirection = AngleToDirectionNumber(PlayerAngle);
    ObjectYawDirection = AngleToDirectionNumber(p->rotY);
    ActorYawDirection = AngleToDirectionNumber((s16)a->rotY);
}

// 0x800AB2C8
/* Picks a random result 6 + i for the table row `row` of CumulativeChanceRows (7 byte cumulative chances per row, in percent): the
 * first column whose limit is at least a random number in 0..99. */
int PickRandomResultByRow(int row)
{
    u32 r = (u16)GetRandomNumber() % 100;
    const u8 *t = &CumulativeChanceRows[(row & 0xFF) * 14];
    u8 i = 0;

    if (t[0] < r) {
        i = 1;
        while (t[i] < r) {
            i++;
        }
    }
    return (u8)(i + 6);
}

// 0x800AB384
/* Halfword at 0 of the 32 byte record VehicleRecordTable[obj[0xDD]]. */
s16 GetObjectRecordHalfword(Vehicle *obj)
{
    return *(s16 *)((u8 *)VehicleRecordTable + (obj->bDD << 5));
}

// 0x800AB3A4
/* Clears the saved start position SavedStartPositionX / F4 / F8 and sets its yaw SavedStartYaw to 0x400. */
void ClearSavedStartPosition(void)
{
    SavedStartPositionX = 0;
    SavedStartPositionY = 0;
    SavedStartPositionZ = 0;
    SavedStartYaw = 0x400;
}

// 0x800AB3D0
/* Places the player for the level `level` (0xFF and 0x12 do nothing; only 0, 0x10 and 0x11 place anything): uses the saved
 * position SavedStartPositionX.. when it is valid (or is forced by MarkedBitSet[3] bit 4), else snaps the player to the middle of its
 * map cell; the fixed spot of cell (0x40, 0x42) gets a special start; then creates the player object with CreateNewVehicle
 * and remembers its position, hands it to the slot list VisibleObjectList and, for levels 0 / 0x10 / 0x11, also creates the
 * object of CreateVehicleSpawner in the list HitTimerSlotList. */
void PlacePlayerForLevel(u32 level)
{
    u8 *scene = (u8 *)P32_GET(CurrentScene[0]);
    Actor *P = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u16 lv = level;
    int have = 0;
    int snap = 0;
    u16 yaw;
    s32 save[3];

    if (lv == 0xFF || lv == 0x12) {
        return;
    }
    yaw = (u16)P->rotY;
    if (lv == 0 || (u16)(lv - 0x10) < 2) {
        Fsm *o;
        TileRec *q;
        SpawnerRec v;
        FileSlot *s;

        if (SavedStartPositionX != 0) {
            have = 1;
        }
        q = GetObjectRecordAtPos(SavedStartPositionX, SavedStartPositionZ);
        if ((MarkedBitSet[3] & 0x10) || q == 0) {
            if ((u16)have == 1) {
                snap = 1;
            } else {
                P->rotY = 0;
            }
            have = 0;
        }
        save[0] = (u32)P->x;
        save[1] = (u32)P->y;
        save[2] = (u32)P->z;
        if ((u16)have != 0) {
            P->x = SavedStartPositionX;
            P->y = SavedStartPositionY;
            P->rotY = SavedStartYaw;
            (P->z = SavedStartPositionZ);
        } else if ((u16)snap == 1) {
            s32 x = P->x;
            s32 z = P->z;

            have = 1;
            P->x = (x / 0x8000) * 0x8000 + 0x4000;
            (P->z = (z / 0x8000) * 0x8000 + 0x4000);
        }
        if (P->x / 0x8000 == 0x40 && P->z / 0x8000 == 0x42) {
            P->x = 0x204223;
            P->y = 0x400;
            (P->z = 0x219CE4);
            P->rotY = 0x304;
        }
        o = CreateNewVehicle(GetStartVariant() & 0xFF, (void *)P, 0, 0, 0, 0x400);
        if ((u16)have != 0) {
            P->x = save[0];
            P->y = save[1];
            P->rotY = yaw;
            (P->z = save[2]);
        }
        if (o != 0) {
            Vehicle *obj = (Vehicle *)P32_GET(o->obj);
            VehicleSub *def;

            SavedStartPositionX = (u32)obj->x;
            SavedStartPositionY = (u32)obj->y;
            SavedStartPositionZ = (u32)obj->z;
            def = P32_GET(obj->sub);
            def->flags &= 0xFEFF;
            def = P32_GET(obj->sub);
            SavedStartYaw = (u16)obj->rotY;
            def->flags |= 0x200;
            if ((u16)have != 0) {
                obj->bodyYaw = (u16)obj->rotY;
            }
            InsertSlotAtFront(P32_GET(VisibleObjectList), o);
            if (P->attacker == 0) {
                TryGrabObject(P, P, scene, 0);
            }
        }
        v.lo = 0x19;
        v.hi = 0x37;
        v.b04 = 6;
        v.b05 = 0x13;
        s = CreateVehicleSpawner(&v);
        if (s != 0) {
            InsertSlotAtFront(P32_GET(HitTimerSlotList), s);
        }
    }
}

// 0x800AB75C
/* State function of the player's object slot: removes its sound (StopAllSourceSounds) and its shadow (DecrementObjectHitTimer) and, when
 * it is the player's current object (P + 0x4C), lets ReleaseCarriedObject reset the player. Returns 2. */
int PlayerObjectSlotState(Fsm *slot)
{
    Actor *P = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;

    StopAllSourceSounds(((void*)P32_GET(slot->obj)));
    DecrementObjectHitTimer(((void*)P32_GET(slot->obj)));
    if (P->attacker == (u32)(uptr)slot) {
        ReleaseCarriedObject(P, P, P32_GET(CurrentScene[0]), 0);
    }
    return 2;
}

// 0x800AB7E0
/* Distance helper of two positions: ApproxDistance2D of the x and z differences. */
int GetApproxDistanceXZ(const s32 *a, const s32 *b)
{
    return ApproxDistance2D(a[0] - b[0], a[2] - b[2]);
}

// 0x800AB814
/* Forwards its arguments to StartRotatingPartEffect with the halfword arguments masked to 16 bits. */
void ForwardRotatingPartEffect(u8 *who, u8 *obj, int kind, int unused, int arg5)
{
    StartRotatingPartEffect(who, obj, (u16)kind, (u16)unused, (u16)arg5);
}

// 0x800AB840
/* Address of the 0x200 byte row `i` of a table that starts 0x100 bytes after `base`. */
int GetTableRowAddress(int i, int base)
{
    return base + 0x100 + (i << 9);
}

// 0x800AB850
/* Base angle of the direction code `idx` (0..7): the halfword table DirectionBaseAngles (copied to the stack by the original; only
 * indices below 8 are valid). */
s16 GetDirectionBaseAngle(int idx)
{
    s16 t[8];
    int i;

    for (i = 0; i < 8; i++) {
        t[i] = DirectionBaseAngles[i];
    }
    return t[(u8)idx];
}

// 0x800AB8BC
/* Turn step of an angle difference: one eighth of min(d, 0x400), at least 1. */
int GetTurnStep(int d)
{
    int v = d > 0x400 ? 0x400 : d;
    int r = (s16)v / 8;

    if (r <= 0) {
        r = 1;
    }
    return (s16)r;
}

// 0x800AB8FC
/* Turns the yaw of object `obj` for the direction code `kind` (0, 2, 4, 6 = the four axis directions; others keep the
 * base angle): steps the base angle GetDirectionBaseAngle(kind) towards the wanted position in the cell grid (distance from
 * obj's x or z to a row of the 0x200 byte table around the cell edge) by GetTurnStep. Returns the new yaw & 0xFFF. */
u32 TurnObjectYaw(int kind, Vehicle *obj)
{
    u8 k = kind;
    s32 cx = obj->x & -0x8000;
    s32 cz = obj->z & -0x8000;
    int yaw = GetDirectionBaseAngle(k);
    int row;
    int along;
    int sgn;
    int ref;
    s32 rowpos;
    s32 d;

    if (k == 2) {
        ref = cz;
        row = 0x1E;
        along = obj->z;
        sgn = 1;
    } else if (k == 0) {
        ref = cx;
        row = 0x1E;
        along = obj->x;
        sgn = 1;
    } else if (k == 4) {
        ref = cx;
        along = obj->x;
        row = 0x21;
        sgn = -1;
    } else if (k == 6) {
        ref = cz;
        row = 0x21;
        along = obj->z;
        sgn = -1;
    } else {
        return yaw & 0xFFF;
    }
    if ((GetObjectVisibility(obj) & 0xFF) == 0xC) {
        row = ObjectFlickerRow + 0x20;
    }
    if (obj->flags & 0x200) {
        row += (s16)sgn * 4;
    }
    rowpos = GetTableRowAddress((s16)row, ref);
    d = along - rowpos;
    if (d < 0) {
        d = rowpos - along;
    }
    if (along < rowpos) {
        yaw += sgn * GetTurnStep(d);
    } else if (rowpos < along) {
        yaw -= sgn * GetTurnStep(d);
    }
    return yaw & 0xFFF;
}

// 0x800ABA94
/* Looks up the grid cell codes for the direction pair (a, b) in the tables CellCodeTableA / CellCodeTableB and stores the two
 * target cell numbers in the object (0x10C from t1, 0x110 from t2; -1 when the table entry is negative); then moves the
 * first valid one by 4 (down for the directions 0 and 3, up otherwise). */
void StoreGridCellCodes(int a, int b, Vehicle *obj, int t1, int t2, int unused)
{
    int ia = ((u8)a) >> 1;
    int ib = ((u8)b) >> 1;
    s32 v;

    v = CellCodeTableA[ib];
    obj->w10C = v < 0 ? -1 : t1 + v;
    v = CellCodeTableB[ib];
    obj->w110 = v < 0 ? -1 : t2 + v;
    if (ia == 0 || ia == 3) {
        if (obj->w10C == -1) {
            obj->w110 = (u32)obj->w110 - 4;
        } else {
            obj->w10C = (u32)obj->w10C - 4;
        }
    } else {
        if (obj->w10C == -1) {
            obj->w110 = (u32)obj->w110 + 4;
        } else {
            obj->w10C = (u32)obj->w10C + 4;
        }
    }
}

// 0x800ABBBC
/* Returns the byte Var(0x5A). */
u8 GetLevelVariantByte(void)
{
    return GlobalByteTable[0x5A];
}

// 0x800ABBCC
/* Computes the cell numbers of the position `pos` (x and z in units of 0x8000, times 64) and hands them to StoreGridCellCodes
 * for the direction pair (a, b); then copies the halfword 0x28 of pos into the object (0x114). */
void ComputeCellNumbers(int a, int b, Vehicle *obj, Vehicle *pos, int w)
{
    s32 x = pos->x / 0x8000;
    s32 z = pos->z / 0x8000;

    StoreGridCellCodes((u8)a, (u8)b, obj, x << 6, z << 6, (u16)w);
    obj->lastCell = (u16)pos->cell;
}

// 0x800ABC50
/* Sets the direction state of the object `obj` for the turn code `kind` (0 = +0x400, 1 = -0x400, 2 = +0x800 on the
 * yaw of `src`, 3+ = unchanged): stores the old and new direction codes (AngleToDirectionNumber of the angles) and calls
 * ComputeCellNumbers. */
void SetObjectDirectionState(int kind, int unused, Vehicle *obj, Vehicle *src, int w)
{
    int yaw = src->rotY;
    int newyaw = yaw;
    u8 oldcode;
    u8 newcode;
    u8 k = kind;

    obj->b104 = 1;
    oldcode = AngleToDirectionNumber(yaw);
    if (k == 1) {
        newyaw = yaw - 0x400;
        if ((s16)newyaw < 0) {
            newyaw = newyaw + 0x1000;
        }
    } else if (k == 0) {
        newyaw = yaw + 0x400;
        if ((s16)newyaw >= 0x1000) {
            newyaw = newyaw - 0x1000;
        }
    } else if (k == 2) {
        newyaw = yaw + 0x800;
        if ((s16)newyaw >= 0x1000) {
            newyaw = newyaw - 0x1000;
        }
    }
    newcode = AngleToDirectionNumber((s16)newyaw);
    obj->b10A = newcode;
    ComputeCellNumbers(oldcode, newcode, obj, src, (u16)w);
}

// 0x800ABD58
/* Start variant of the level: 4 for mode 1 of EffectModeBits, 2 for mode 2, else 0; one more when AreaVariant is 2. */
u8 GetStartVariant(void)
{
    int r;
    int m = EffectModeBits[0] & 3;

    if (m == 1) {
        r = 4;
    } else if (m == 2) {
        r = 2;
    } else {
        r = 0;
    }
    if (AreaVariant[0] == 2) {
        r++;
    }
    return r;
}

// 0x800ABDB4
/* Detaches the object of slot `s` from the one that carries it (clears word 0xD8 of the carrier) and marks the object
 * (flags 0x2008 in halfword 0x116). */
void DetachCarriedObject(Fsm *s)
{
    Vehicle *o = (Vehicle *)P32_GET(s->obj);
    Fsm *c = (Fsm *)(uptr)(u32)o->bumped;

    if (c != 0) {
        ((Vehicle *)P32_GET(c->obj))->bumped = 0;
    }
    o->flags |= 0x2008;
}

// 0x800ABDEC
/* Collision test of the object of slot `slot` against the other objects of the list VisibleObjectList that are closer than
 * 0x2800: when the squared radius sum is larger than the (squared) distance measured by TestHalvedDistance between the hit
 * points, returns 1 for a non-zero `stop`, else detaches the other object (DetachCarriedObject). Returns 0 when nothing is
 * hit. */
int TestObjectCollisions(Fsm *slot, int stop)
{
    Vehicle *O = (Vehicle *)P32_GET(slot->obj);
    int half = P32_GET(O->sub)->width / 2;
    Fsm *s = RewindListCursor(P32_GET(VisibleObjectList));

    if (s == 0) {
        return 0;
    }
    do {
        if (s != slot) {
            Vehicle *o = (Vehicle *)P32_GET(s->obj);

            if (ApproxDistanceXZ(O, o) < 0x2800) {
                s32 o1 = 0;
                s32 o2 = 0;
                s32 lim;
                int r = half + (P32_GET(o->sub)->width >> 1);

                lim = r * r;
                TestHalvedDistance(&O->pt[6], &o->pt[6], &o1, &o2, &lim);
                TestHalvedDistance(&O->pt[6], &o->pt[7], &o1, &o2, &lim);
                if (lim < r * r) {
                    if ((u8)stop != 0) {
                        return 1;
                    }
                    DetachCarriedObject(s);
                }
            }
        }
        s = AdvanceListCursor(P32_GET(VisibleObjectList));
    } while (s != 0);
    return 0;
}

// 0x800ABF60
/* Looks for a visible object in the list VisibleObjectList (flag byte 1 from GetObjectVisibility, halfword 0x120 at least 0x12D) that
 * is more than 0x3C00 away from the player; detaches the first one found (DetachCarriedObject) and returns 1, else 0. */
int FindFarVisibleObject(void)
{
    u8 *P = (u8 *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    Fsm *s = RewindListCursor(P32_GET(VisibleObjectList));

    while (s != 0) {
        Vehicle *o = (Vehicle *)P32_GET(s->obj);

        if ((GetObjectVisibility(o) & 0xFF) == 1 && o->timer >= 0x12D && GetGroundDistance((Vec3 *)P, (Vec3 *)o, 0) > 0x3C00) {
            DetachCarriedObject(s);
            return 1;
        }
        s = AdvanceListCursor(P32_GET(VisibleObjectList));
    }
    return 0;
}

// 0x800AC034
/* Creates an enemy / passer-by object of kind `kind` (0 = the default kind GetStartVariant() of the level; the 32 byte
 * record VehicleKindRecords[kind] holds its model, speeds, hit points, ...) as a new slot with the state function VehicleSlotState
 * and its 0x128 byte request block, placed next to the player object `P` (positions 0, 4, 8, yaw 0x12) or, when
 * (x, z) is given, at that spot with the yaw `yaw`. `mode` 1 = random spawn around the player (in the cell 0x40 away on a
 * random side, at most 4 attempts, each must land on a free cell with block kind 0xD3 and not collide: TestObjectCollisions),
 * 0 = placed at the player's yaw, 2+ = fixed place. Returns the slot, or NULL (no free slot, no valid spot, too close
 * to the player for mode 1 with a given position). */
FileSlot *CreateNewVehicle(int kind, Actor *P, int mode, int x, int z, int yaw)
{
    u8 m = mode;
    u16 k = kind;
    int fp = 0;
    u16 ang = 8;
    u16 y30 = yaw;
    VehKind *rec;
    FileSlot *slot;
    Vehicle *o;
    int v;
    s8 att = -1;
    u8 rnd;
    TileRec *rec1;

    if (x != 0 || z != 0) {
        if (m == 1) {
            Vec3 vv;

            vv.x = x;
            (vv.z = z);
            if (GetGroundDistance(&vv, (Vec3 *)P, 0) < 0x3C00) {
                return 0;
            }
        }
        fp = 1;
    }
    if (k != 0) {
        rec = (VehKind *)VehicleKindRecords + k;
    } else {
        rec = (VehKind *)VehicleKindRecords + (GetStartVariant() & 0xFF);
    }
    slot = AllocFileSlot((FileCb)VehicleSlotState, 0x128);
    if (slot == 0) {
        return 0;
    }
    o = (Vehicle *)P32_GET(slot->obj);
    slot->flags = (u8)slot->flags | 0x900;
    o->bDD = kind;
    (o->model = rec->model);
    o->speedLimit = rec->speedLimit;
    o->targetSpeed = ((rec->speed << 9) / 20) << 12;
    o->unusedEC = rec->unused14;
    o->fwdLimit = rec->fwdLimit;
    o->backLimit = rec->backLimit;
    o->weight = rec->weight;
    o->maxSteer = rec->maxSteer;
    o->hp = rec->hp;
    o->sideLimitA = rec->w00;
    o->sideLimitB = rec->w04;
    o->frictionA = rec->frictionA;
    o->flags = 8;
    o->w54 = 0;
    o->frictionB = rec->frictionB;
    if (m == 7 || m == 9) {
        o->idleStep = 0;
        o->flags |= 0x400;
    }
    o->bumped = 0;
    o->flags &= 0xEFFF;
    v = o->model;
    if (v == 0x28 || v == 0x29 || v == 0x2B) {
        o->flags |= 1;
    } else if (v == 0) {
        int m4 = EffectModeBits[0] & 3;

        if (m4 == 0 || (m4 == 2 && AreaVariant[0] == 2)) {
            o->flags &= 0xFFFE;
        } else {
            o->flags |= 1;
        }
    } else {
        o->flags &= 0xFFFE;
    }
    P32_SET_U32(o->sub, (u32)(uptr)GetModelEntry(rec->model));
    o->bDC = 0;
    o->idleFrames = 0;
    o->b104 = 0;
    o->b105 = 1;
    rnd = GetRandomNumber() & 7;
    if (m == 1) {
        ang = GetSceneDirectionCode() & 0xFF;
    }
    for (;;) {
        int a2;
        int a3;
        int X;
        int Z;
        int back;
        u8 b3;

        att++;
        if (att == 4) {
            ReleaseFileSlot(slot);
            return 0;
        }
        o->x = (u32)P->x;
        o->y = (u32)P->y;
        (o->z = (u32)P->z);
        a3 = (GetRandomNumber() & 0xFF) >= 0x81;
        if (ang == 8) {
            a2 = ((s8 *)CellDirectionCodes)[rnd * 4 + att];
        } else {
            a2 = ang;
            ang = 8;
        }
        o->rotX = 0;
        o->rotY = 0;
        o->rotZ = 0;
        o->velX = 0;
        o->velY = 0;
        o->velZ = 0;
        o->pushX = 0;
        o->pushY = 0;
        o->pushZ = 0;
        o->speed = 0;
        X = (o->x / 0x8000) << 6;
        Z = (o->z / 0x8000) << 6;
        if (m == 1 && fp == 0) {
            back = a3 == 1;
            switch ((u16)a2) {
            case 0:
                if (back) {
                    (o->z = (Z + 0x7F) << 9);
                    o->x = (X + 0x21) << 9;
                    o->rotY = 0x800;
                    o->b109 = 4;
                } else {
                    (o->z = (Z + 0x7F) << 9);
                    o->x = (X + 0x1E) << 9;
                    o->rotY = 0;
                    o->b109 = 0;
                }
                break;
            case 2:
                if (back) {
                    o->x = (X - 0x40) << 9;
                    o->rotY = 0x400;
                    (o->z = (Z + 0x21) << 9);
                    o->b109 = 6;
                } else {
                    o->x = (X - 0x40) << 9;
                    o->rotY = 0xC00;
                    (o->z = (Z + 0x1E) << 9);
                    o->b109 = 2;
                }
                break;
            case 4:
                if (back) {
                    (o->z = (Z - 0x40) << 9);
                    o->x = (X + 0x1E) << 9;
                    o->rotY = 0;
                    o->b109 = 0;
                } else {
                    (o->z = (Z - 0x40) << 9);
                    o->rotY = 0x800;
                    o->x = (X + 0x21) << 9;
                    o->b109 = 4;
                }
                break;
            case 6:
                if (back) {
                    o->x = (X + 0x7F) << 9;
                    o->rotY = 0xC00;
                    (o->z = (Z + 0x1E) << 9);
                    o->b109 = 2;
                } else {
                    o->x = (X + 0x7F) << 9;
                    o->rotY = 0x400;
                    (o->z = (Z + 0x21) << 9);
                    o->b109 = 6;
                }
                break;
            default:
                break;
            }
        } else if (m >= 2 || fp == 1) {
            o->x = x;
            o->rotY = y30;
            (o->z = z);
            o->b109 = AngleToDirectionNumber((s16)y30);
        } else if (m == 0) {
            o->rotY = (u16)P->rotY;
        }
        o->b10A = o->b109;
        o->moveYaw = (u16)o->rotY;
        o->b108 = o->b109;
        o->bodyYaw = (u16)o->rotY;
        o->pitch = 0;
        o->yaw = 0;
        o->roll = 0;
        o->bumpX = 0;
        o->bumpY = 0;
        o->bumpZ = 0;
        o->steer = 0;
        o->steer2 = 0;
        o->b10B = 0;
        o->timer = 0;
        o->cell = -1;
        LookupActorCell(0, (Actor *)o, CreateNewVehicleName);
        RegisterActorInCell2((Actor *)o, 0xB);
        ComputeVehicleSidePoints(o, o);
        rec1 = GetObjectRecordAtPos((u32)o->x, (u32)o->z);
        if ((TestObjectCollisions(slot, m) & 0xFF) == 1) {
            rec1 = 0;
        }
        /* the original reads byte 3 even when there is no block (address 3), so the load must stay */
        __asm__ volatile("" : "+r"(rec1));
#ifdef PLATFORM_PC
        /* host guard: byte 3 of address 0 reads as 0 (low RAM is zero) on the PS1, NULL cannot be read on Windows */
        b3 = rec1 != 0 ? rec1->b3 : 0;
#else
        b3 = rec1->b3;
#endif
        __asm__ volatile("" : "+r"(rec1));
        if (b3 != 0xD3 && m == 1 && fp == 0) {
            rec1 = 0;
        }
        if (rec1 != 0) {
            break;
        }
    }
    SetupModelPlacement(rec->model, o);
    if (P32_GET(o->sub)->w0C == 0 && o->model == 0) {
        ReleaseFileSlot(slot);
        return 0;
    }
    if (m == 0) {
        u16 h = o->flags;

        o->flags = h | 0x40;
        if ((EffectModeBits[0] & 3) == 0 && AreaVariant[0] != 2) {
            o->flags = h | 0xC0;
        }
    }
    o->y = GetMessageVerticalOffset(P32_GET(o->tile), (u32)o->x, (u32)o->z);
    GetObjectVisibility(o);
    return slot;
}

// 0x800AC780
/* Spawns the object of the type `type` (0..10, anything else is a fatal error) through CreateNewVehicle at (x, z) with the
 * yaw `yaw` on the scene actor: the type is first mapped to a row of VehicleSpawnRows (in the game mode AreaVariant == 2 the types
 * 4, 6, 8, 9, 10 give row 0 and 5, 7 give row 1; otherwise 0 gives row 4 and 1 gives row 5, other types keep their number).
 * Only rows 5 and 7, or any row while byte 0 of GetSpawnerByte is below 4, are spawned. The new slot is queued
 * (AppendSlot on VisibleObjectList) and prepared (IncrementObjectHitTimer); returns it, or 0. */
FileSlot *SpawnObjectOfType(int type, int x, int z, int yaw)
{
    u32 s0 = type;
    u32 s1 = (u16)type;
    FileSlot *slot;

    if (s1 >= 0xB) {
        CORE_FAIL(VehicleSourceName, 0xDC9);
    }
    if (AreaVariant[0] == 2) {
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
    if ((u8)GetSpawnerByte(0) < 4 || (u16)s0 == 5 || (u16)s0 == 7) {
        VehicleSpawn *row = &VehicleSpawnRows[(u16)s0];

        slot = CreateNewVehicle(row->kind, (void *)(uptr)(u32)P32_GET(CurrentScene[0])->field38, row->mode, x, z, (s16)yaw);
        if (slot == 0) {
            return 0;
        }
        AppendSlot((u32)(uptr)P32_GET(VisibleObjectList), slot);
        IncrementObjectHitTimer(P32_GET(slot->request));
        return slot;
    }
    return 0;
}

// 0x800AC914
/* Contact between two objects: when one of them (a `b`'s request block, or `d`) is of visibility class 10 it is the
 * `strong` one, and the one that equals the scene actor's f4C is the `hit` one; then ApplyHit is called for the pair
 * (hit with 0x14 and the strong one with 0x200, or hit alone with 1). */
void HandleObjectContact(FileSlot *a, FileSlot *b, int unused, void *d)
{
    Actor *scene = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    FileSlot *strong = 0;
    FileSlot *hit = 0;
    FileSlot *other = 0;

    if ((GetObjectVisibility(P32_GET(b->request)) & 0xFF) == 10) {
        strong = b;
    } else if ((GetObjectVisibility(d) & 0xFF) == 10) {
        strong = a;
    }
    if ((u32)(uptr)a == scene->attacker) {
        hit = a;
        other = b;
    } else if ((u32)(uptr)b == scene->attacker) {
        hit = b;
        other = a;
    }
    if (strong) {
        if (hit) {
            ApplyHit(strong, 0, 0x200, 5);
            ApplyHit(hit, other, 0x14, 5);
        }
    } else if (hit) {
        ApplyHit(hit, other, 1, 5);
    }
}

// 0x800ACA3C
/* Sets the halfword 0xDE of the vehicle to 30 * value / 512 (rounded towards zero). */
void SetVehicleScaledValue(Vehicle *v, int value)
{
    v->bumpTimer = (value * 30) / 512;
}

// 0x800ACA60
/* Distance test: takes the difference q - p in x and z, halves both until |dx| + |dz| fits 16 bits, and when dx * dx +
 * dz * dz is below *limit stores p and q in *outP / *outQ and the new square in *limit. Returns 1 for a hit, 0 otherwise. */
u32 TestHalvedDistance(const Vec3 *p, const Vec3 *q, s32 *outP, s32 *outQ, int *limit)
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
        *outP = (s32)(uptr)p;
        *outQ = (s32)(uptr)q;
        *limit = sq;
        return 1;
    }
    return 0;
}

// 0x800ACB14
/* Steering from a contact: the vector from `p1` to `p0`... in x and z is projected on the unit vector perpendicular
 * (OuterProduct0 with UpDirection, VectorNormal) to `dir`; the projection, scaled by `gain` and divided by fF2 * (the
 * dimension f20) + 1, is added to the steering f11A (halved when GetObjectVisibility is 0) and the result is clamped to +-0x12C. */
void SteerFromContact(Vehicle *v, const s32 *p2, const s32 *p1, Vec3 *dir, int gain)
{
    Vec3 n;
    int dx;
    int dz;
    int px;
    int pz;
    int den;
    int t;
    int s;

    OuterProduct0(dir, &UpDirection, &n);
    VectorNormal(&n, &n);
    dx = p1[0] - p2[0];
    px = dx * n.x;
    dz = p1[2] - p2[2];
    pz = dz * n.z;
    den = v->weight * P32_GET(v->sub)->length;
    t = (s16)((px >> 12) + (pz >> 12)) * 2;
    s = (s16)gain * t / (den + 1);
    if ((GetObjectVisibility(v) & 0xFF) == 0) {
        s = s >> 1;
    }
    s = v->steer + s;
    if (s >= 0x12D) {
        s = 0x12C;
    }
    if (s < -0x12C) {
        s = -0x12C;
    }
    v->steer = s;
}

// 0x800ACC6C
/* Collision response between two vehicles (the slots `a` and `b`): ignored when `b` is missing or in state 0x1F, when the two
 * are further apart than 0x2800 (ApproxDistanceXZ) or when their boxes (min / max of the corner records 0x48.. of the two
 * vehicles) are separated in both axes. The corner points of the two (records 0x88 .. 0xC8, 16 byte stride) are paired
 * with TestHalvedDistance, which keeps the closest pair below the sum of the half widths: the hit points p / q. The push is
 * split by the weights (flag 0x100 makes a vehicle immovable, else the halfword 0xF2): both vehicles are moved apart along
 * the normal (halfwords 0x40 / 0x44, and 8 times that into 0x20 / 0x24), steered away (SteerFromContact), b remembers a in
 * 0xD8, dust is made in the middle (CreateEffectEmitter), shake and sound start (SetVehicleScaledValue, StartObjectLoopSound) and depending on
 * the flag 0x4000 either the other vehicle is hurt (ApplyHit) or HandleObjectContact decides; a visible one gets the
 * contact record NotifyPlayerOfSlotTarget. */
void VehicleCollisionResponse(FileSlot *a, FileSlot *b)
{
    Vehicle *va;
    Vehicle *vb;
    s32 box[8];
    s32 *p = 0;
    s32 *q = 0;
    int lim;
    int half;
    int w1;
    int w2;
    Vec3 n;
    int len;
    int depth;
    int dx;
    int dz;
    int ax;
    int az;
    int bx;
    int bz;
    int g0;
    int g1;
    int a0;
    int a1;
    ContactRec rec;

    if (b == 0 || b->state == 0x1F) {
        return;
    }
    va = (Vehicle *)P32_GET(a->request);
    vb = (Vehicle *)P32_GET(b->request);
    if (ApproxDistanceXZ(va, vb) >= 0x2801) {
        return;
    }
#define MAX2(x, y) ((x) < (y) ? (y) : (x))
#define MIN2(x, y) ((y) < (x) ? (y) : (x))
    box[0] = MAX2(MAX2(va->pt[0].x, va->pt[1].x), MAX2(va->pt[2].x, va->pt[3].x));
    box[1] = MIN2(MIN2(va->pt[0].x, va->pt[1].x), MIN2(va->pt[2].x, va->pt[3].x));
    box[2] = MAX2(MAX2(va->pt[0].z, va->pt[1].z), MAX2(va->pt[2].z, va->pt[3].z));
    box[3] = MIN2(MIN2(va->pt[0].z, va->pt[1].z), MIN2(va->pt[2].z, va->pt[3].z));
    box[4] = MAX2(MAX2(vb->pt[0].x, va->pt[1].x), MAX2(vb->pt[2].x, va->pt[3].x));
    box[5] = MIN2(MIN2(vb->pt[0].x, va->pt[1].x), MIN2(vb->pt[2].x, va->pt[3].x));
    box[6] = MAX2(MAX2(vb->pt[0].z, va->pt[1].z), MAX2(vb->pt[2].z, va->pt[3].z));
    box[7] = MIN2(MIN2(vb->pt[0].z, va->pt[1].z), MIN2(vb->pt[2].z, va->pt[3].z));
    if (box[0] < box[5] || box[4] < box[1]) {
        if (box[2] < box[7] || box[6] < box[3]) {
            return;
        }
    }
    half = ((s16)P32_GET(va->sub)->width >> 1) + ((s16)P32_GET(vb->sub)->width >> 1);
    lim = half * half;
    TestHalvedDistance(&va->pt[6], &vb->pt[7], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[6], &vb->pt[6], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[6], &vb->pt[8], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[8], &vb->pt[6], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[8], &vb->pt[7], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[7], &vb->pt[6], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[7], &vb->pt[8], (s32 *)&p, (s32 *)&q, &lim);
    TestHalvedDistance(&va->pt[7], &vb->pt[7], (s32 *)&p, (s32 *)&q, &lim);
    if ((GetObjectVisibility(vb) & 0xFF) == 0) {
        TestHalvedDistance(&va->pt[6], &vb->pt[4], (s32 *)&p, (s32 *)&q, &lim);
        TestHalvedDistance(&va->pt[6], &vb->pt[5], (s32 *)&p, (s32 *)&q, &lim);
        TestHalvedDistance(&va->pt[7], &vb->pt[4], (s32 *)&p, (s32 *)&q, &lim);
        TestHalvedDistance(&va->pt[7], &vb->pt[5], (s32 *)&p, (s32 *)&q, &lim);
    } else if ((GetObjectVisibility(va) & 0xFF) == 0) {
        TestHalvedDistance(&va->pt[4], &vb->pt[6], (s32 *)&p, (s32 *)&q, &lim);
        TestHalvedDistance(&va->pt[5], &vb->pt[6], (s32 *)&p, (s32 *)&q, &lim);
        TestHalvedDistance(&va->pt[4], &vb->pt[7], (s32 *)&p, (s32 *)&q, &lim);
        TestHalvedDistance(&va->pt[5], &vb->pt[7], (s32 *)&p, (s32 *)&q, &lim);
    }
    if (p == 0) {
        return;
    }
    if (va->flags & 0x100) {
        a0 = 1;
        a1 = 0;
    } else if (vb->flags & 0x100) {
        a0 = 0;
        a1 = 1;
    } else {
        a0 = (u16)va->weight;
        a1 = (u16)vb->weight;
    }
    w2 = ((s16)a1 << 12) / (s16)(a0 + a1);
    n.x = q[0] - p[0];
    n.y = 0;
    (n.z = q[2] - p[2]);
    w1 = 0x1000 - w2;
    len = NormalizeVectorExact(&n);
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
    va->bumpX = va->bumpX - ax;
    va->bumpZ = va->bumpZ - az;
    vb->bumpX = vb->bumpX + bx;
    vb->bumpZ = vb->bumpZ + bz;
    SteerFromContact(va, p, (s32 *)va, &n, len);
    n.x = -n.x;
    n.y = -n.y;
    (n.z = -n.z);
    SteerFromContact(vb, q, (s32 *)vb, &n, len);
    va->pushX = va->pushX - (ax << 3);
    va->pushZ = va->pushZ - (az << 3);
    vb->pushX = vb->pushX + (bx << 3);
    vb->pushZ = vb->pushZ + (bz << 3);
    vb->bumped = (u32)(uptr)a;
    n.x = (q[0] + p[0]) >> 1;
    (n.z = (q[2] + p[2]) >> 1);
    n.y = vb->y + 0x200;
    CreateEffectEmitter(&n, 0xB);
    if (vb->bumpTimer != 0) {
        return;
    }
    SetVehicleScaledValue(vb, 0x100);
    SetVehicleScaledValue(va, 0x100);
    if (vb->w54 == 0) {
        StartObjectLoopSound(vb, 3);
        vb->w54 = 5;
    } else if (va->w54 == 0) {
        StartObjectLoopSound(va, 3);
        va->w54 = 5;
    }
    if (va->flags & 0x4000) {
        ApplyHit(b, 0, 0x201, 5);
    } else if (vb->flags & 0x4000) {
        ApplyHit(a, 0, 0x201, 5);
    } else {
        HandleObjectContact(b, a, (int)(uptr)vb, vb);
    }
    P32_SET(rec.who, 0);
    if ((GetObjectVisibility(vb) & 0xFF) == 0) {
        P32_SET(rec.who, a);
    }
    if ((GetObjectVisibility(va) & 0xFF) == 0) {
        P32_SET(rec.who, b);
    }
    if (P32_GET(rec.who) != 0) {
        rec.kind = 0xA;
        NotifyPlayerOfSlotTarget(&rec, 1);
    }
}

// 0x800AD570
/* Probably the check whether the vehicle is in a lane change at the edge of the road: if the block row / column of
 * `pos` is within 0x14..0x2C for the lane kind (b109) and the lane difference to ActorYawDirection is +-4, a fast enough vehicle
 * (speed > 0x99999) gets its steering f11A set from fF4 (sign by the side); then state 2 and the kind of b10A are set. */
void CheckLaneChangeAtEdge(Vehicle *v, const s32 *pos)
{
    int d = (s8)ActorYawDirection - v->b10A;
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
    if (v->speed > 0x99999) {
        int x = (v->x >> 9) & 0x3F;
        int z = (v->z >> 9) & 0x3F;
        int a = (u16)v->maxSteer;

        switch (v->b109) {
        case 0:
            v->steer = a;
            if (!(x < 0x20)) {
                v->steer = -a;
            }
            break;
        case 2:
            v->steer = a;
            if (!(z < 0x20)) {
                v->steer = -a;
            }
            break;
        case 4:
            v->steer = a;
            if (x < 0x20) {
                v->steer = -a;
            }
            break;
        case 6:
            v->steer = a;
            if (z < 0x20) {
                v->steer = -a;
            }
            break;
        default:
            v->steer = a;
            break;
        }
    }
done:
    v->b104 = 2;
    v->b109 = v->b10A;
}

// 0x800AD720
/* Picks a random number 0..29 and, by the block type (byte 3 of the block record under the vehicle: 0x13, 0x33, 0x53,
 * 0x73, 0x93, 0xB3), a kind / count pair, and spawns the matching objects through SetObjectDirectionState. Other block types do
 * nothing. */
void PickRandomLaneChoice(u8 *obj, Vehicle *v)
{
    u32 r = (u8)GetRandomNumber();
    u32 n = r % 30;
    int kind = 0;
    int w;

    switch (P32_GET(v->tile)->b3) {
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
    SetObjectDirectionState(kind, 0, obj, (u8 *)v, w);
}

// 0x800AD8AC
/* Looks up the upper halfword of map table word `cell` (OverlayLoadArea) and tests the bit that belongs to the direction
 * `dir` (0: 8, 2: 1, 4: 4, 6: 2); returns 1 when it is set. Odd directions always return 1. */
int TestCellDirectionBit(int cell, int dir)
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
    return (*(u16 *)((u8 *)MapCellFlagsWords + ((s16)cell << 2)) & mask) != 0;
}

// 0x800AD978
/* Looks through the four direction codes in row `row` of the table CellDirectionCodes (4 bytes per row) and returns the first
 * one that TestCellDirectionBit accepts for the map cell `cell`; 0 when none does. */
u8 FindOpenDirectionCode(int cell, int row)
{
    u8 *codes = CellDirectionCodes + ((u8)row << 2);
    u8 i = 0;
    u8 code;

    do {
        code = codes[i];
        if ((u16)TestCellDirectionBit((s16)cell, code) != 0) {
            return code;
        }
        i++;
    } while (i < 4);
    return 0;
}

// 0x800ADA0C
/* In the states 0, 4 and 7 with a low speed (PlayerDistance < 0x2800) and a small turn (|PlayerAngleDifference| < 0x300) takes the
 * point in front of the scene actor (offset 3 * sin / cos of SavedStartYaw scaled by its halfword 0x1C), stores the
 * angle to it (GetDirectionAngleXZ) in f106, enters state 7 and sets flag 0x20. Always returns 0. */
int CheckFrontPointState(Vehicle *v)
{
    s32 vec[3];
    Actor *a2;
    int s;
    int ang;

    if (!(v->b104 == 0 || v->b104 == 4 || v->b104 == 7)) {
        return 0;
    }
    if (PlayerDistance >= 0x2800) {
        return 0;
    }
    s = PlayerAngleDifference;
    if ((s < 0 ? -s : s) >= 0x300) {
        return 0;
    }
    ang = SavedStartYaw;
    a2 = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    vec[0] = a2->x + (a2->velZ * (SineTable[ang & 0xFFF] * 3) >> 12);
    vec[2] = a2->z + (a2->velZ * (SineTable[((s16)ang + 0x400) & 0xFFF] * 3) >> 12);
    vec[1] = a2->y;
    v->dirYaw = GetDirectionAngleXZ(v, vec);
    v->b104 = 7;
    v->flags |= 0x20;
    return 0;
}

// 0x800ADB74
/* Vehicle state handler (probably the first of the idle / driving states): sets fE8, lets PickRandomVehicleTarget look at the scene
 * actor, advances the counter f3E when 600 * (f3E + 1) is below f120 and SpawnDeferredPickup reports 1 for the world object, and
 * after f120 exceeds 0x960 switches fE8 to 0x233000 with the flag 0x10. Always returns 0. */
int VehicleIdleState(Vehicle *v)
{
    v->targetSpeed = 0x133000;
    PickRandomVehicleTarget((Vehicle *)(uptr)(u32)P32_GET(CurrentScene[0])->field38, v);
    if ((v->idleStep + 1) * 600 < v->timer) {
        if ((u16)SpawnDeferredPickup(P32_GET(v->map), (s32 *)v) == 1) {
            v->idleStep = v->idleStep + 1;
        }
    }
    if (v->timer > 0x960) {
        v->targetSpeed = 0x233000;
        v->flags |= 0x10;
    }
    return 0;
}

// 0x800ADC44
/* Vehicle state handler: runs SwitchVehicleStateIfIdle and SpawnVehicleDust(.., 0x1B); when the turn PlayerAngleDifference is near -0x800 (within
 * 0x200) and the lanes ObjectYawDirection / ActorYawDirection agree at a speed above 0x1400, a speed above 0x1E00 also sets the flag
 * 0x10 and a random fE8 (table VehicleTargetTable << 12, plus 0xFFFB4000); otherwise clears the flag 0x10. Always returns 0. */
int VehicleDriveStateA(Vehicle *v)
{
    int t;

    SwitchVehicleStateIfIdle(v);
    t = PlayerAngleDifference + 0x800;
    if ((t < 0 ? -t : t) < 0x200) {
        if ((s8)ObjectYawDirection == (s8)ActorYawDirection && PlayerDistance > 0x1400) {
            SpawnVehicleDust(v, 0x1B);
            if (PlayerDistance <= 0x1E00) {
                return 0;
            }
            v->flags |= 0x10;
            v->targetSpeed = (*(s16 *)(VehicleTargetTable + (u8)GetStartVariant() * 32) << 12) + 0xFFFB4000;
            return 0;
        }
    }
    v->flags &= 0xFFEF;
    return 0;
}

// 0x800ADD50
/* Vehicle state handler: runs SwitchVehicleStateIfIdle and SpawnVehicleDust(.., 0x23); with the turn PlayerAngleDifference within 0x200 of -0x800,
 * equal lanes and a speed above 0x1E00 enters state 8 (fE8 = 0, steering f11A = fF4) and returns 1; otherwise below the
 * speed 0xA00 sets the flag 0x10 and a random fE8 (plus 0x19000), else clears the flag. Returns 0 then. */
int VehicleDriveStateB(Vehicle *v)
{
    int t;

    SwitchVehicleStateIfIdle(v);
    SpawnVehicleDust(v, 0x23);
    t = PlayerAngleDifference + 0x800;
    if ((t < 0 ? -t : t) < 0x200) {
        if ((s8)ObjectYawDirection == (s8)ActorYawDirection && PlayerDistance > 0x1E00) {
            v->b104 = 8;
            v->targetSpeed = 0;
            v->steer = v->maxSteer;
            return 1;
        }
    }
    if (PlayerDistance < 0xA00) {
        v->flags |= 0x10;
        v->targetSpeed = (*(s16 *)(VehicleTargetTable + (u8)GetStartVariant() * 32) << 12) + 0x19000;
    } else {
        v->flags &= 0xFFEF;
    }
    return 0;
}

// 0x800ADE78
/* Maps the visibility class of the object (GetObjectVisibility: 2, 6 or 8 give 3, or 4 with the flag 0x400; 4 gives 2; 10 gives 1)
 * to a small code; everything else gives 0. */
int MapVisibilityToVehicleState(Vehicle *v)
{
    int r = 0;

    switch (GetObjectVisibility(v) & 0xFF) {
    case 2:
    case 6:
    case 8:
        r = 3;
        if (v->flags & 0x400) {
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
 * b109 is blocked there (TestCellDirectionBit == 0), in which case a free direction is searched (FindOpenDirectionCode); the lane
 * PlayerAngleDirection is taken when the lane of the road ActorYawDirection matches LookupDirectionByte and the speed is above 0x1400 with differing
 * lanes, or when that lane is open in the cell. A found lane (or a blocked direction) sets b10A, the state 5, clears the
 * words 0x10C / 0x110 and stores the cell in f114lo. */
void ChooseVehicleLane(Vehicle *v, Actor *a)
{
    int cell = a->cell;
    int blocked = (u16)TestCellDirectionBit(cell, v->b109) == 0;
    int lane = 0xFF;

    if (blocked) {
        lane = FindOpenDirectionCode(cell, v->b109);
    }
    if ((s8)ActorYawDirection == (u8)LookupDirectionByte(PlayerAngleDirection)) {
        if (PlayerDistance > 0x1400 && (s8)ObjectYawDirection != (s8)ActorYawDirection) {
            lane = PlayerAngleDirection;
        }
    } else if ((u16)TestCellDirectionBit(cell, PlayerAngleDirection) != 0) {
        lane = PlayerAngleDirection;
    }
    if (!blocked) {
        if ((u8)lane == 0xFF) {
            return;
        }
        if ((u8)lane == (s8)ActorYawDirection) {
            return;
        }
        if ((s8)ActorYawDirection == (s8)ObjectYawDirection) {
            return;
        }
    }
    v->b10A = lane;
    v->b104 = 5;
    v->w10C = -1;
    v->w110 = -1;
    v->lastCell = a->cell;
}

// 0x800AE07C
/* The per frame update of a vehicle (the state function of its slot): picks the driving state by the player flag 4 and
 * MapVisibilityToVehicleState (state handlers CheckFrontPointState / ADD50 / ADC44 / ADB74), starts the lane search in the states 0 (PickRandomLaneChoice)
 * and 4 (ChooseVehicleLane), turns the lane code b109 around on one way blocks (0x57, 0x77) in the state 1, runs CheckLaneChangeAtEdge in
 * the state 5, ends the state 1 at the block 0x17 or at the target block, handles the lane counter b105 on the blocks 0x37 /
 * 0xD7, resets the state when the map cell changed, follows the vehicle in front (FindNearestVisibleObject) by setting the target
 * speed fE8 from its speed and the distance (GetApproxDistanceXZ), checks GetObjectVisibility class and heading for the flag 0x200 and finally
 * sets or clears the flag 2 (stop) from the bits 0x04100000 of the word at 0x114, the states 6 / 8 and the slot state 0x20. */
void UpdateVehicleState(FileSlot *slot)
{
    Vehicle *v = (Vehicle *)P32_GET(slot->request);
    int s2 = GetLevelVariantByte();
    int bx = v->x / 512;
    int bz = v->z / 512;
    int s1 = 0;
    int r;
    FileSlot *other;
    FileSlot *front;
    Vehicle *ov;
    Vehicle *fv;

    if (((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->stateFlags & 4) {
        switch (MapVisibilityToVehicleState(v)) {
        case 1:
            CheckFrontPointState(v);
            break;
        case 2:
            s1 = VehicleDriveStateB(v);
            break;
        case 3:
            VehicleDriveStateA(v);
            break;
        case 4:
            VehicleIdleState(v);
            break;
        default:
            break;
        }
    } else if (v->b104 == 8) {
        v->b104 = 0;
    }
    if ((u16)s1 == 0) {
        if (v->b104 == 0) {
            PickRandomLaneChoice((u8 *)v, v);
        } else if (v->b104 == 4) {
            ChooseVehicleLane(v, (Actor *)v);
        }
    }
    if (v->b109 != v->b10A) {
        if (v->b104 == 1) {
            if (P32_GET(v->tile)->b3 == 0x57 && !(v->flags & 4)) {
                v->b109 = (v->b109 != 0) ? v->b109 - 1 : 7;
                v->flags |= 4;
            }
            if (v->b104 == 1) {
                if (P32_GET(v->tile)->b3 == 0x77 && !(v->flags & 4)) {
                    v->b109 = (v->b109 < 7) ? v->b109 + 1 : 0;
                    v->flags |= 4;
                }
            }
        }
    }
    if (v->b104 == 5) {
        CheckLaneChangeAtEdge(v, (const s32 *)v);
    }
    if (v->b104 == 1) {
        if (P32_GET(v->tile)->b3 == 0x17 || v->w110 == bz || v->w10C == bx) {
            u8 d = v->b109;
            u8 e = v->b10A;

            v->b104 = 2;
            v->b108 = d;
            v->b109 = e;
            v->flags = v->flags & 0xFFFB;
        }
    }
    if (!(v->flags & 0x20)) {
        if (P32_GET(v->tile)->b3 == 0x37 && v->b105 != 0) {
            v->b105 = ((s16)s2 != 0) ? 2 : 0;
        }
        if (P32_GET(v->tile)->b3 == 0xD7 && v->b105 != 0) {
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
            v->targetSpeed = ((*(s16 *)(VehicleTargetTable + 2 + v->bDD * 32) << 9) / 20) << 12;
        }
    }
    if ((s16)v->lastCell != v->cell) {
        v->lastCell = v->cell;
        v->b104 = 0;
        v->b105 = 1;
        v->flags = v->flags & 0xFFFB;
    }
    front = FindNearestVisibleObject(slot, &other);
    if (other != 0) {
        ov = (Vehicle *)P32_GET(other->request);
        if ((ov->flags & 8) || (v->flags & 8) || v->bumped == (u32)(uptr)other) {
            v->bumped = 0;
        } else {
            VehicleCollisionResponse(slot, other);
        }
    } else {
        ov = 0;
    }
    fv = 0;
    if (front) {
        fv = (Vehicle *)P32_GET(front->request);
    }
    LookupDirectionByte(v->b109);
    if ((u16)IsObjectVisibleInMode2(v) == 1) {
        v->targetSpeed = 0;
        v->flags |= 2;
        return;
    }
    if (fv != 0 && !(v->flags & 0x20)) {
        int rel = v->speed - fv->speed;

        r = GetApproxDistanceXZ((s32 *)v, (s32 *)fv);
        if (r < 0xA00) {
            int t;

            v->targetSpeed = fv->speed - 0x33000;
            t = ((*(s16 *)(VehicleTargetTable + 2 + v->bDD * 32) << 9) / 20) << 12;
            if (t < v->speed) {
                v->targetSpeed = t;
            }
        } else if (rel > 0 && r < 0x1400) {
            v->targetSpeed = fv->speed;
        }
        if (v->targetSpeed < 0) {
            v->targetSpeed = 0;
        }
        v->flags |= 2;
        return;
    }
    {
        int near = 0;
        int cls = GetObjectVisibility(v) & 0xFF;

        if (ov != 0) {
            if (cls == 6 || cls == 8 || cls == 2 || cls == 4) {
                if (ApproxDistanceXZ(v, ov) < 0xE00) {
                    int h = (s16)GetDirectionAngleXZ(v, ov);
                    int c = (s16)GetAngleDifference(((u16)v->rotY - 0x3F0) & 0xFFF, h);

                    if (c < 0) {
                        c = (s16)GetAngleDifference(((u16)v->rotY - 0x3F0) & 0xFFF, h);
                        if (-c < 0x400) {
                            near = 1;
                        }
                    } else {
                        c = (s16)GetAngleDifference(((u16)v->rotY - 0x3F0) & 0xFFF, h);
                        if (c < 0x400) {
                            near = 1;
                        }
                    }
                }
            }
        }
        if ((u16)near != 0) {
            v->flags |= 0x200;
        } else {
            v->flags &= 0xFDFF;
        }
    }
    if ((VEH_F114(v) & 0x04100000) != 0 || v->b104 == 6 || v->b104 == 8 || slot->state == 0x20) {
        v->flags |= 2;
    } else {
        v->flags &= 0xFFFD;
    }
}

// 0x800AE798
/* Ground probe at `pos`: looks up the map block record (GetObjectRecordAtPos), stores its type byte in *type and returns the
 * ground height of the block (GetMessageVerticalOffset); for most types (not the ones whose low 6 bits are 4 / 5) a ground more than
 * 0x200 above `h` is rejected. Without a block, or when rejected, *type is 0 and `h` is returned. */
int ProbeGroundType(void *unused, const s32 *pos, void *unused2, int h, u8 *type)
{
    const TileRec *blk = GetObjectRecordAtPos(pos[0], pos[2]);
    u32 y = 0;

    if (blk) {
        *type = blk->b3;
        y = GetMessageVerticalOffset(blk, pos[0], pos[2]);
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
 * (RotateVectorByAngles) and added to `base`; the result goes to `out`. A flag (0x80) adds a sixth of the second dimension; in the
 * mode AreaVariant == 2 without the bits 0..1 of EffectModeBits the first dimension is halved while it runs. */
void GetVehicleSidePoint(int mode, s32 *out, Vehicle *v, const s32 *base, int yaw)
{
    s16 rot[3];
    s16 vec[3];
    int t0 = 0;
    int s3;
    int A;
    int B;
    int C;

    rot[0] = 0;
    rot[2] = 0;
    rot[1] = (u16)yaw;
    s3 = (u16)P32_GET(v->sub)->width;
    if (v->flags & 0x80) {
        t0 = P32_GET(v->sub)->length / 6;
    }
    if ((EffectModeBits[0] & 3) == 0 && AreaVariant[0] == 2) {
        P32_GET(v->sub)->width = (s16)s3 / 2;
    }
    A = (P32_GET(v->sub)->width * 2) / 5;
    B = (P32_GET(v->sub)->length * 2) / 5;
    C = (-P32_GET(v->sub)->length) / 6;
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
    RotateVectorByAngles(rot, vec, vec);
    out[0] = base[0] + vec[0];
    out[1] = base[1] + vec[1];
    out[2] = base[2] + vec[2];
    P32_GET(v->sub)->width = s3;
}

// 0x800AEADC
/* Computes the nine side points of the vehicle (GetVehicleSidePoint for the modes 0..8 into the 16 byte records at 0x48, 0x58,
 * 0x68, 0x78, 0x88, 0x98, 0xA8, 0xB8, 0xC8 of the block) around `base`; when GetObjectVisibility reports non-zero the records of the
 * modes 4 and 5 are copies of the modes 0 and 1 instead. */
void ComputeVehicleSidePoints(void *a, void *base_)
{
    Vehicle *v = a;
    const s32 *base = base_;

    GetVehicleSidePoint(0, (s32 *)&v->pt[0], v, base, (s16)v->bodyYaw);
    GetVehicleSidePoint(1, (s32 *)&v->pt[1], v, base, (s16)v->bodyYaw);
    GetVehicleSidePoint(2, (s32 *)&v->pt[2], v, base, (s16)v->bodyYaw);
    GetVehicleSidePoint(3, (s32 *)&v->pt[3], v, base, (s16)v->bodyYaw);
    GetVehicleSidePoint(6, (s32 *)&v->pt[6], v, base, (s16)v->bodyYaw);
    GetVehicleSidePoint(7, (s32 *)&v->pt[7], v, base, (s16)v->bodyYaw);
    GetVehicleSidePoint(8, (s32 *)&v->pt[8], v, base, (s16)v->bodyYaw);
    if ((GetObjectVisibility(v) & 0xFF) == 0) {
        GetVehicleSidePoint(4, (s32 *)&v->pt[4], v, base, (s16)v->bodyYaw);
        GetVehicleSidePoint(5, (s32 *)&v->pt[5], v, base, (s16)v->bodyYaw);
    } else {
        v->pt[4].x = v->pt[0].x;
        v->pt[4].y = v->pt[0].y;
        (v->pt[4].z = v->pt[0].z);
        v->pt[5].x = v->pt[1].x;
        v->pt[5].y = v->pt[1].y;
        (v->pt[5].z = v->pt[1].z);
    }
}

// 0x800AEC50
/* Ground following of the vehicle at the record `r` (position x / y / z and the block record f30): samples the ground height
 * s7 under the record (GetMessageVerticalOffset); when GetObjectVisibility is 0 and the ground is above the record y the bit 0x10 of
 * SteeringInputMask is set, and y is lifted to the ground. The four corner heights (ProbeGroundType on the records 0x48, 0x58,
 * 0x68, 0x78 of the vehicle) give the pitch f38 (catan of the front / rear difference over the dimension f20, 0 when equal);
 * the roll f3C then follows the steering (f11A, or the speed against fE6 while the flag 1 is set, a quarter of it when
 * 0x800 is set) through GetAngleDifference and MoveValueTowards with the step 0x55. */
void FollowGround(Vehicle *v, Vehicle *r)
{
    u32 ground;
    u8 type;
    int r1;
    int r2;
    int r3;
    int r4;
    int a;
    int b;
    int in;

    ground = GetMessageVerticalOffset(P32_GET(r->tile), r->x, r->z);
    if ((GetObjectVisibility(v) & 0xFF) == 0 && ground < (u32)r->y) {
        SteeringInputMask |= 0x10;
    }
    if ((u32)r->y < ground) {
        r->y = ground;
    }
    r1 = ProbeGroundType(v, (s32 *)&v->pt[0], (u8 *)&v->pt[3], ground, &type);
    r2 = ProbeGroundType(v, (s32 *)&v->pt[1], (u8 *)&v->pt[2], ground, &type);
    r3 = ProbeGroundType(v, (s32 *)&v->pt[2], (u8 *)&v->pt[1], ground, &type);
    r4 = ProbeGroundType(v, (s32 *)&v->pt[3], (u8 *)&v->pt[0], ground, &type);
    a = (s16)(((r1 + r2) << 15) >> 16);
    b = (s16)(((r3 + r4) << 15) >> 16);
    if (a == b) {
        v->pitch = 0;
    } else {
        v->pitch = catan(((a - b) << 12) / P32_GET(v->sub)->length);
    }
    v->pitch = (u16)v->pitch & 0xFFF;
    if (v->flags & 1) {
        int steer = (-(v->steer << 9)) / v->maxSteer;
        int lim = ((v->speed >> 12) << 9) / v->speedLimit;

        steer = (s16)steer;
        if (steer < lim) {
            lim = steer;
        }
        in = lim;
        if (v->flags & 0x800) {
            in = -((s16)lim >> 2);
        }
    } else {
        in = (u16)v->steer & 0xFFF;
    }
    {
        int cur = v->roll;
        int d = GetAngleDifference(cur, (s16)in);

        v->roll = MoveValueTowards(cur, (s16)(cur + d), 0x55) & 0xFFF;
    }
}

// 0x800AEF10
/* Returns the low byte of the value GetObjectTableByteForMessage gives for the map block at the vehicle x / z, 0 without a block. */
u8 GetBlockTypeByte(Vehicle *v)
{
    const TileRec *blk = GetObjectRecordAtPos(v->x, v->z);

    if (blk) {
        return GetObjectTableByteForMessage(blk, v->x, v->z);
    }
    return 0;
}

// 0x800AEF68
/* Finds which edge of the 64 x 64 block map is nearest to `pos` (0 = z low side, 1 = x high side, 2 = z far side,
 * 3 = x low side; ties favour the later test) and sets the bit of that edge, rotated by 2 for mode 1, in *out; modes other
 * than 0 and 1 set nothing. */
void FindNearestMapEdge(u8 *out, int mode, const s32 *pos)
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
/* One step of the side probe (see ProbeVehicleSide): checks the map block under `pos` (GetBlockTypeByte attribute: 0x16, 0x76,
 * 0x56, 0x36, 0x96, 0xB6, 0xD6, 0xF6 mark which of the four edge directions of the block are walls, 0x19 / 0x39 take the
 * walls from FindNearestMapEdge), then moves the position by the vector `vec`: inside the same 512 unit cell the vector is copied
 * to `o1` and 0 returned. Otherwise the point where the path crosses the cell border (side code 0 = +z, 1 = -x, 2 = -z, 3 = +x
 * into *code, crossing point in a local record) is found with the slopes of the vector; *flag is 1 unless the crossed side
 * is a wall (then 0). `o2` receives the offset from `pos` to the crossing, `o1` the rest of the vector (negated on the
 * crossed axis when the way is free). Returns 1 when there is anything to report (a crossing that is free or a wall in
 * the mask), 0 with the code 8 (no crossing) or without a wall. */
int StepSideProbe(u16 *flag, u8 *code, s32 *pos, s16 *vec, s16 *o1, s16 *o2)
{
    u8 mask = 0;
    int s4 = 0;
    int s6 = 0;
    s32 hit[3];
    s32 np[3];
    int a0;
    int a1;
    int a2;
    int a3;
    int t0;
    int t1;
    int v1;

    hit[0] = 0;
    hit[1] = 0;
    hit[2] = 0;
    *code = 8;
    switch ((u8)GetBlockTypeByte((Vehicle *)pos)) {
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
        FindNearestMapEdge(&mask, 0, pos);
        break;
    case 0x39:
        FindNearestMapEdge(&mask, 1, pos);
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
 * the offset lies (GetVehicleSidePoint into `out`), then walks the probe through StepSideProbe step by step: every step that
 * reports a hit (result 1) with a direction code (not 8) moves the position by the returned offset and nudges it by one
 * unit along the direction (0: z + 1, 1: x - 1, 2: z - 1, 3: x + 1) while it is still blocked, a clear hit stores the
 * direction in VehicleContactSide; the walk ends at the first step without a hit. When any step hit, the offset `d` is the
 * distance from the side point to the final position and c[1] the yaw; returns 1, otherwise 0. */
int ProbeVehicleSide(void *veh_, void *base, void *c_, s16 *d, u16 side)
{
    Vehicle *v = veh_;
    s16 *c = c_;
    s32 *rec = (s32 *)&v->pt[side];
    s32 out[3];
    s32 pos[3];
    s16 vec[3];
    s16 o1[3];
    s16 o2[3];
    u16 a50;
    u8 b52;
    int hit = 0;
    int done = 0;

    GetVehicleSidePoint(side, out, v, base, c[1]);
    pos[0] = rec[0];
    pos[1] = rec[1];
    pos[2] = rec[2];
    vec[0] = (u16)d[0] + (out[0] - rec[0]);
    vec[1] = 0;
    vec[2] = (u16)d[2] + (out[2] - rec[2]);
    while (!done) {
        u16 r = StepSideProbe(&a50, &b52, pos, vec, o1, o2);

        if (r != 1) {
            done = 1;
            pos[0] += o1[0];
            pos[2] += o1[2];
        } else {
            u8 code = b52;
            int t0;
            int a3;
            int t1;
            int a2;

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
                VehicleContactSide = code;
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
    c[1] = v->bodyYaw;
    return 1;
}

// 0x800AF900
/* When the object `o` has a non-zero f4C and the speed is at most 0x2000: picks a random table entry (GetStartVariant,
 * VehicleTargetTable, 32 byte stride) and sets fE8 from its halfword (<< 12, plus 0x4C000) and the flag 0x10; otherwise clears
 * the flag 0x10 of the vehicle. */
void PickRandomVehicleTarget(Vehicle *o, Vehicle *v)
{
    if (o->f4C == 0 || PlayerDistance > 0x2000) {
        v->flags &= 0xFFEF;
        return;
    }
    v->targetSpeed = (*(s16 *)(VehicleTargetTable + (u8)GetStartVariant() * 32) << 12) + 0x4C000;
    v->flags |= 0x10;
}

// 0x800AF998
/* Per frame update of the vehicle lane change and steering: counts the lane switch (b10B reaches 4 in the state 6 when the
 * heading f106 has arrived at f118, then the state toggles between 0 and 6, fE8 flips its sign and a free direction b109 is
 * picked), decides the target speed fE8 (0x99999 for a lane change in state 2 that is not at its end, else 0 or a table
 * value), takes the heading f106 from TurnObjectYaw outside the state 7 and finally turns f118 / the steering f11A towards
 * it with MoveValueTowards (state 8: back to straight, otherwise by the speed scaled step). */
void UpdateLaneChangeAndSteering(Vehicle *v)
{
    int s2 = 0;
    int s1;
    int s3;
    int a0;
    int a1;
    int a2;
    int v1;
    int cond;

    if (v->b104 == 6 && (s16)v->dirYaw == (s16)v->bodyYaw) {
        v->b10B = 4;
    }
    if (v->b10B >= 4) {
        int cell;

        v->b10B = 0;
        if (v->b104 == 6) {
            v->b104 = 0;
            v->targetSpeed = -v->targetSpeed;
        } else {
            v->b104 = 6;
            v->targetSpeed = -v->targetSpeed;
            v->flags |= 2;
        }
        cell = v->cell;
        if ((u16)TestCellDirectionBit(cell, v->b109) == 0) {
            v->b109 = FindOpenDirectionCode(cell, v->b109);
        }
    }
    if (v->b104 == 2) {
        int d = (s16)v->dirYaw - (s16)v->moveYaw;

        if ((d < 0 ? -d : d) < 0x37 && v->b109 == v->b10A) {
            s2 = 1;
        }
    }
    if (v->b104 == 2 && (u16)s2 == 0) {
        if (!(v->flags & 0x20)) {
            v->targetSpeed = 0x99999;
        }
    } else {
        if (v->b105 < 2) {
            if (!(v->flags & 2)) {
                v->targetSpeed = ((*(s16 *)(VehicleTargetTable + 2 + v->bDD * 32) << 9) / 20) << 12;
            }
        } else {
            v->targetSpeed = 0;
        }
    }
    if (v->b104 != 7) {
        v->dirYaw = TurnObjectYaw(v->b109, (s32 *)v);
    }
    if (v->b104 == 8) {
        v->steer = MoveValueTowards(v->steer, 0, (s16)v->maxSteer >> 4);
        return;
    }
    if ((v->speed >> 12) < 0x1A) {
        return;
    }
    s3 = GetAngleDifference((s16)v->bodyYaw, (s16)v->dirYaw);
    if ((s16)s3 == 0) {
        return;
    }
    s1 = (s16)v->maxSteer >> 2;
    s2 = s1;
    if ((s16)GetAngleDifference((s16)v->bodyYaw, (s16)v->dirYaw) < 0) {
        cond = -(s16)GetAngleDifference((s16)v->bodyYaw, (s16)v->dirYaw) < s1;
    } else {
        cond = (s16)GetAngleDifference((s16)v->bodyYaw, (s16)v->dirYaw) < s1;
    }
    if (cond) {
        if (!((s16)s2 < v->steer)) {
            v->bodyYaw = v->dirYaw;
            v->steer = 0;
            return;
        }
    }
    a0 = v->speed >> 12;
    if (a0 < 0x19) {
        v1 = (s16)((s16)v->maxSteer * a0) / 25;
    } else {
        v1 = (u16)v->maxSteer;
    }
    a1 = v1;
    if (!((s16)s3 > 0)) {
        a1 = -a1;
    }
    a2 = (s16)v1 >> 2;
    v->steer = MoveValueTowards(v->steer, (s16)a1, a2);
}

// 0x800AFD1C
/* Steps the animation counter bDC (0..5) of the vehicle once or twice per call (twice when half of fE6 is below the
 * speed in whole units) in the direction of the speed sign; it wraps at both ends. Does nothing at speed 0. */
void StepVehicleAnimation(Vehicle *v)
{
    int n;

    if (v->speed == 0) {
        return;
    }
    n = 1;
    if ((v->speedLimit >> 1) < v->speed / 4096) {
        n = 2;
    }
    do {
        int sp = v->speed / 4096;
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
 * of f114 are set). With a driver input (f54) in range, moves the steering f11A towards it through MoveValueTowards by an
 * amount scaled with the product of limit and input / 100; otherwise decays f11A towards 0 by a step of at most fF4 / 8. */
void ReturnSteering(Vehicle *o, Vehicle *v)
{
    int sp = v->speed >> 12;
    int div = 0x80 - sp;
    int lim;
    int steer;
    int step;
    int in;

    if (div < 0x10) {
        div = 0x10;
    }
    lim = (v->maxSteer << 4) / div;
    if ((VEH_F114(v) & 0x08010000) == 0x08010000) {
        lim = lim << 1;
    }
    steer = v->steer;
    in = o->stickX;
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
        v->steer = MoveValueTowards(steer, (s16)(prod / 100), (s16)step);
        return;
    }
    {
        int a = steer < 0 ? -steer : steer;

        if (a < v->maxSteer && a < (s16)lim * 2) {
            step = (s16)lim >> 3;
            if (step <= 0) {
                step = 1;
            }
        } else {
            step = v->maxSteer >> 3;
        }
    }
    if (v->steer != 0) {
        if (v->steer < 0) {
            v->steer = v->steer + step;
            if (v->steer > 0) {
                v->steer = 0;
            }
        } else {
            v->steer = v->steer - step;
            if (v->steer < 0) {
                v->steer = 0;
            }
        }
    }
}

// 0x800AFFD8
/* Steering feedback of the vehicle: scales the halfword 0xEE of the vehicle by 512 / 400 and the input f56 of the driver
 * object, giving a strength; sets bits of SteeringInputMask (1 = moving, no input; 2 / 4 = input to one side, with `side` > 0 or
 * not; 0x40 = the other side) and halves the strength for the weaker side. An input of -0x65 while the flag 0x800 is set or
 * the vehicle stands still gives 0. Returns the strength. */
int ApplySteeringFeedback(Vehicle *o, Vehicle *v, int side)
{
    int in = o->stickY;
    int a = ((((s16)v->fwdLimit << 9) / 400) * in) / 100;

    if (in > 0) {
        if (side > 0) {
            SteeringInputMask |= 4;
        } else {
            a = a >> 1;
            SteeringInputMask |= 2;
        }
    } else if (in < 0) {
        if (side > 0) {
            SteeringInputMask |= 2;
        } else {
            a = a >> 1;
            SteeringInputMask |= 0x40;
        }
        if (o->stickY == -0x65) {
            if ((v->flags & 0x800) || v->speed == 0) {
                a = 0;
            }
        }
    } else if (v->speed != 0) {
        SteeringInputMask |= 1;
    }
    return a;
}

// 0x800B0108
/* Speed change of the vehicle towards the target speed fE8: nothing (0) while the speed f124 is within 7 whole units of
 * +-fE8; otherwise below the target the acceleration fEE * 512 / 400 << 12, above it minus the braking fF0 * 512 / 400 << 12
 * (the speed is negated first with the flag 0x800, and the result halved); with GetObjectVisibility >= 2, state 2 and a direction b109
 * different from ActorYawDirection it is divided by 16. */
int ChangeVehicleSpeed(Vehicle *v)
{
    int s1 = 0;
    int t = v->targetSpeed;
    int sp = v->speed;
    int diff;

    if (t >= 0 ? (sp - t < 0) : (sp + t >= 0 ? 0 : 1)) {
        int a = v->targetSpeed;

        if (a < 0) {
            a = -a;
        }
        diff = a - v->speed;
    } else if (v->targetSpeed < 0) {
        diff = v->speed + v->targetSpeed;
    } else {
        diff = v->speed - v->targetSpeed;
    }
    if ((diff >> 12) < 7) {
        return s1;
    }
    if (v->flags & 0x800) {
        sp = -sp;
    }
    if (sp < v->targetSpeed) {
        s1 = (((s16)v->fwdLimit << 9) / 400) << 12;
    } else if (v->targetSpeed < sp) {
        s1 = -((((s16)v->backLimit << 9) / 400) << 12);
    }
    if (v->flags & 0x800) {
        s1 = s1 >> 1;
    }
    if ((GetObjectVisibility(v) & 0xFF) < 2) {
        return s1;
    }
    if (v->b104 != 2) {
        return s1;
    }
    if (v->b109 == (s8)ActorYawDirection) {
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
void BuildVehiclePoints(Vehicle *v, Vec3 *out, int count)
{
    ModelEntry *e;
    u8 *t4;
    u8 *s1;
    int i;
    int n = (s16)count;

    if (n != 2 && n != 4) {
        CORE_FAIL(VehicleSourceName, 0x1AB4);
    }
    e = GetModelEntry(0);
    t4 = P32_GET(e->verts);
    s1 = P32_GET(e->arr5);
    for (i = 0; (i << 16) < (count << 16); i++) {
        s16 k = i;
        Vec3 *d = (Vec3 *)((u8 *)out + (k << 4));
        u16 idx = *(u16 *)((u8 *)P32_GET(e->arr6) + (k << 1));
        u16 hA = *(u16 *)(s1 + ((s16)idx << 1));
        s16 hB = *(s16 *)(t4 + ((s16)(idx * 2 + 1) << 1));
        s16 X = *(u16 *)(t4 + ((s16)(idx * 2) << 1));
        s16 Y;
        s16 sinv;
        s16 cosv;

        d->x = v->x;
        d->y = v->y;
        (d->z = v->z);
        d->y += hB;
        Y = hA - (P32_GET(v->sub)->length / 6);
        cosv = SineTable[(v->rotY + 0x400) & 0xFFF];
        sinv = SineTable[v->rotY & 0xFFF];
        d->x = d->x - ((X * cosv - Y * sinv) >> 12);
        (d->z = d->z + ((X * sinv + Y * cosv) >> 12));
    }
}

// 0x800B04A8
/* Picks a random vehicle shape (GetStartVariant & 0xFF: 0, 1, 3 give four points, 2, 4, 5 two points; others do nothing),
 * builds the points with BuildVehiclePoints, transforms them with AddTrailSegment into CornerPoints when only the flag bit 0x80000000
 * (not 0x00080000) of the word at 0x114 is set, and copies the (untransformed) points to CornerPoints. */
void PickRandomVehicleShape(Vehicle *v)
{
    s32 pts[16];
    int i;

    switch ((u8)GetStartVariant()) {
    case 0:
    case 1:
    case 3:
        BuildVehiclePoints(v, (Vec3 *)pts, 4);
        if ((VEH_F114(v) & 0x80080000) == 0x80000000) {
            for (i = 0; i < 4; i++) {
                AddTrailSegment(CornerPoints + i * 0x10, pts + i * 4);
            }
        }
        CopyBytes(CornerPoints, pts, 0x40);
        break;
    case 2:
    case 4:
    case 5:
        BuildVehiclePoints(v, (Vec3 *)pts, 2);
        if ((VEH_F114(v) & 0x80080000) == 0x80000000) {
            AddTrailSegment(CornerPoints, pts);
            AddTrailSegment(CornerPoints + 0x10, pts + 4);
        }
        CopyBytes(CornerPoints, pts, 0x20);
        break;
    default:
        break;
    }
}

// 0x800B05CC
/* Vehicle movement integration for one frame: the planar velocity (x, z halfwords 0x20 / 0x24 of the record `p`, which are
 * cleared) is rotated by the heading (f118 + f11A, negated) and combined with the driving direction f11C scaled by
 * the speed into a lateral part s0 and a forward part s1. Reverse motion (s1 < 0) sets the flag 0x800 and a slower
 * acceleration limit s4 (fE6 << 9 / << 10, else << 12), the driver object `o` (or ChangeVehicleSpeed without one) adds the
 * engine / brake force s3 (scaled up while the flag 0x4000 is set); friction (f100 on the forward part, f102 on the lateral part)
 * pulls both towards zero, the lateral limit fE0 is switched between fF8 and fFC and the lateral part clamped to it.
 * The result is the new direction f11C (ratan2 of the clamped values, 0x1400 based) and the new speed f124
 * (MoveValueDownTowards towards the length of the vector, stepped by |2 * s3|). */
void IntegrateVehicleMovement(Vehicle *o, Vehicle *v, Vehicle *p)
{
    int ang = -((u16)v->bodyYaw + (u16)v->steer);
    int X = (s16)p->pushX;
    int Z = (s16)p->pushZ;
    int C;
    int S;
    int idx;
    int spd;
    int s0;
    int s1;
    int s3;
    int s4;
    int v1;
    int a0;
    int fr;
    int lim;
    int clamp;
    int s5;

    p->pushX = 0;
    p->pushZ = 0;
    C = SineTable[((s16)ang + 0x400) & 0xFFF];
    S = SineTable[ang & 0xFFF];
    idx = ((u16)v->moveYaw + ang) & 0xFFF;
    spd = v->speed >> 12;
    s0 = ((X * C - Z * S) >> 12) + SineTable[idx] * spd;
    s1 = ((X * S + Z * C) >> 12) + SineTable[(idx + 0x400) & 0xFFF] * spd;
    if (s1 >= 0) {
        s4 = v->speedLimit << 12;
        v->flags = v->flags & 0xF7FF;
    } else {
        if (v->flags & 1) {
            s4 = v->speedLimit << 9;
        } else {
            s4 = v->speedLimit << 10;
        }
        v->flags = v->flags | 0x800;
    }
    if (o != 0) {
        int r = ApplySteeringFeedback(o, v, s1);

        s3 = r << 12;
        if (v->flags & 0x4000) {
            int t;

            s4 = (s4 * 315) >> 8;
            t = (r << 14) + s3;
            t = ((t << 6) - t) << 3;
            t = (t - s3) << 1;
            s3 = t >> 12;
        }
    } else {
        s3 = ChangeVehicleSpeed(v);
    }
    s1 += s3 * 3;
    fr = ((s1 < 0 ? -s1 : s1) * v->frictionA) >> 12;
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
    lim = v->sideLimit;
    {
        int over = s0 >= 0 ? lim < s0 : lim < -s0;

        fr = (((s0 < 0 ? -s0 : s0) * v->frictionB) >> 12) * 3;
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
        v->sideLimit = over ? v->sideLimitB : v->sideLimitA;
    }
    if (s0 >= 0) {
        a0 = v->sideLimit;
        v1 = s0;
        if (a0 < s0) {
            v1 = a0;
        }
    } else {
        a0 = -v->sideLimit;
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
        v->moveYaw = (s5 + ((u16)v->bodyYaw + (u16)v->steer)) & 0xFFF;
    } else {
        v->moveYaw = (u16)v->bodyYaw + (u16)v->steer;
    }
    fr = s3 * 2;
    if (fr < 0) {
        fr = -fr;
    }
    v->speed = MoveValueDownTowards(a0, s4, fr);
}

// 0x800B0A28
/* Fills two halfword triples for the vehicle: `rot` = (0, f118 + f11A, 0) masked to 12 bits and `vec` = (sin, 0, cos) of the
 * angle f11C scaled by the speed (f124 >> 12) and shifted right by 12, plus the offset halfwords f40 / f42 / f44. */
void FillVehicleRotationVectors(Vehicle *v, int unused, u16 *rot, u16 *vec)
{
    int speed;

    rot[0] = 0;
    rot[2] = 0;
    rot[1] = (v->bodyYaw + v->steer) & 0xFFF;
    speed = v->speed >> 12;
    vec[1] = 0;
    vec[0] = (u32)(SineTable[v->moveYaw & 0xFFF] * speed) >> 12;
    vec[2] = (u32)(SineTable[(v->moveYaw + 0x400) & 0xFFF] * speed) >> 12;
    vec[0] = vec[0] + v->bumpX;
    vec[1] = vec[1] + v->bumpY;
    vec[2] = vec[2] + v->bumpZ;
}

// 0x800B0AEC
/* Tries up to 4 (6 when GetObjectVisibility is 0) directions s1 = 0, 1, 2, 3 (turning on after each failure) with ProbeVehicleSide;
 * a success sets the result to 1 and, if the output vector `vec` has a non-zero x or z, resets the try count to 4, counts the
 * successes and stores the direction in *dir; more than 16 successes end with the result 2. Returns 0 when nothing worked,
 * 1 for a success with a zero vector, 2 as described. */
int TryVehicleDirections(void *obj, void *b, void *c, s16 *vec, u16 *dir)
{
    int s1 = 0;
    int res = 0;
    int cnt = 0;
    int tries = 4;

    if ((GetObjectVisibility(obj) & 0xFF) == 0) {
        tries = 6;
    }
    do {
        if ((u16)ProbeVehicleSide(obj, b, c, vec, s1) != 1) {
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
/* Puts the vehicle on the ground of its block: y = ground height at (x, z) (GetMessageVerticalOffset) and clears the vertical speed;
 * does nothing without a block record. */
void PlaceVehicleOnGround(Vehicle *v)
{
    if (P32_GET(v->tile)) {
        v->y = GetMessageVerticalOffset(P32_GET(v->tile), v->x, v->z);
        v->pushY = 0;
    }
}

// 0x800B0C50
/* Contact response of the vehicle against a surface: normalises the vectors `n1` and `dir` (VectorNormalSS) and scales
 * the speed f124 by ((their dot product >> 14) + 0x800) / 4096, hands the corner point `idx` (16 byte records from
 * offset 0x48 of the block) to SteerFromContact with a gain from the new speed and a unit vector for the side VehicleContactSide
 * (0: +z, 1: -x, 2: -z, 3: +x), and sets the angle f11C from the direction `dir` (ratan2). */
void RespondToSurfaceContact(Vehicle *v, s32 *p1, SVec *n1, SVec *dir, int idx)
{
    SVec a;
    SVec b;
    Vec3 side;
    int dot;
    int spd;
    int gain;

    side.x = 0;
    side.y = 0;
    (side.z = 0);
    switch (VehicleContactSide) {
    case 1:
        side.x = -ONE;
        break;
    case 0:
        (side.z = ONE);
        break;
    case 2:
        (side.z = -ONE);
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
    spd = (v->speed >> 12) * ((dot >> 14) + 0x800);
    v->speed = spd;
    gain = (int)((u32)(spd >> 12) << 19) >> 16;
    SteerFromContact(v, (s32 *)&v->pt[(s16)idx], p1, &side, gain);
    v->moveYaw = (0x1400 - ratan2(dir->vz, dir->vx)) & 0xFFF;
}

// 0x800B0DD0
/* Like RegisterActorInCell for the vehicle actor: looks up the world object of the map cell the actor stands in; an empty cell
 * (object nibble 0xF) clears the cell, object and tile, and an out of range nibble clears cell and object; otherwise the
 * tile pointer is set to the 8 byte record under the actor. */
void RegisterVehicleInCell(Actor *a)
{
    s32 x = a->x;
    s32 z = a->z;
    int idx = (x >> 15) + ((z >> 15) << 7);

    if ((((u32 *)OverlayLoadArea)[(s16)idx] & 0xF) == 0xF) {
        a->cell = -1;
        P32_SET(a->map, NULL);
        P32_SET(a->tile, NULL);
        return;
    }
    if ((s16)idx != a->cell) {
        u32 obj;

        a->cell = idx;
        obj = ((u32 *)OverlayLoadArea)[(s16)idx] & 0xF;
        if (obj < 8) {
            P32_SET(a->map, MAP_OBJ(obj));
        } else {
            a->cell = -1;
            P32_SET(a->map, NULL);
        }
    }
    if (P32_GET(a->map) != NULL) {
        P32_SET(a->tile, P32_GET(P32_GET(a->map)->table) + P32_GET(a->map)->width * ((z & 0x7FFF) >> 9) + (((u32)x >> 9) & 0x3F));
    }
}

// 0x800B0EE4
/* The per frame physics of one vehicle (called with the driver object `o`, the slot, the vehicle block and the actor that
 * represents it on the map). Returns 2 when the map cell under the actor is empty (cell nibble 0xF) or has no tile, 0 when the
 * vehicle is skipped this frame (far away and not its turn in the round robin of six), otherwise 0 after: the idle counter
 * f122 (flag 0x20 after 0x12D idle frames), the steering / speed update (ReturnSteering or UpdateLaneChangeAndSteering, IntegrateVehicleMovement),
 * the move vector (FillVehicleRotationVectors) tested against the walls (TryVehicleDirections: a crash gives the bump response RespondToSurfaceContact and
 * sounds, a clear way takes the new heading), the actor position / ground (RegisterVehicleInCell, ComputeVehicleSidePoints, TestHitAgainstActiveObjects,
 * TestHitPointsAgainstMap, FollowGround), the skid flag 0x8000 with its sounds when the heading differs from the move direction
 * by more than 0x174, the fall speed of the actor and the rest (PlaceVehicleOnGround, PickRandomVehicleShape). */
int UpdateVehiclePhysics(void *o, FileSlot *slot, Vehicle *v, Actor *act)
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

    cellw = ((u32 *)OverlayLoadArea)[(s16)act->cell];
    if ((cellw & 0xF) == 0xF) {
        return 2;
    }
    s4 = GetObjectVisibility(v);
    if ((u8)s4 != 0) {
        if ((u8)s4 < 2 || !(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->stateFlags & 4)) {
            if (GetGroundDistanceShifted((const Vec3 *)o, (const Vec3 *)act) > 0x3C00) {
                u32 *n = (u32 *)(uptr)*(u32 *)P32_GET(VisibleObjectList);
                int idx = 0;

                if ((FileSlot *)n != slot) {
                    do {
                        n = (u32 *)(uptr)(u32)*n;
                        idx++;
                    } while ((FileSlot *)n != slot);
                }
                if ((u8)idx % 6 != ProfileFrameIndex) {
                    return 0;
                }
            }
        }
        if (v->targetSpeed == 0 && v->b105 < 2) {
            v->idleFrames = v->idleFrames + 1;
            if (v->idleFrames >= 0x12D) {
                if ((u16)IsObjectVisibleInMode2(v) == 0) {
                    v->flags |= 0x20;
                }
            }
        } else if (v->idleFrames != 0) {
            v->idleFrames = v->idleFrames - 1;
        }
    }
    if ((u8)s4 == 0 && (v->flags & 0x1000)) {
        ReturnSteering((Vehicle *)o, v);
        IntegrateVehicleMovement((Vehicle *)o, v, (Vehicle *)act);
    } else {
        UpdateLaneChangeAndSteering(v);
        IntegrateVehicleMovement(0, v, (Vehicle *)act);
    }
    FillVehicleRotationVectors(v, (int)(uptr)act, rot, vec);
    vec2[0] = vec[0];
    vec2[1] = vec[1];
    vec2[2] = vec[2];
    r = (u16)TryVehicleDirections(v, act, rot, (s16 *)vec, &dir);
    if (r == 2) {
        vec[0] = 0;
        vec[1] = 0;
        vec[2] = 0;
    } else if (r == 1) {
        spd = v->speed >> 12;
        RespondToSurfaceContact(v, (s32 *)act, (SVec *)vec2, (SVec *)vec, (s16)dir);
        if (v->w54 == 0) {
            StartObjectLoopSound(v, 3);
            v->w54 = 5;
        }
        v->b10B = v->b10B + 1;
        v->flags |= 0x100;
        if ((u8)s4 == 0) {
            SteeringInputMask |= 0x20;
        } else if (spd - (v->speed >> 12) >= 0x81) {
            ApplyHit(slot, 0, 0x201, 5);
        }
    } else {
        v->flags = v->flags & 0xFEFF;
        v->bodyYaw = (v->bodyYaw + v->steer) & 0xFFF;
        act->rotY = v->bodyYaw;
    }
    act->velZ = v->speed / 4096;
    StepVehicleAnimation(v);
    act->x += (s16)vec[0];
    act->y += (s16)vec[1];
    (act->z += (s16)vec[2]);
    if ((u8)s4 != 0) {
        int t = v->steer;

        if (t != 0) {
            if (t < 0) {
                v->steer = t + 7;
                if (v->steer > 0) {
                    v->steer = 0;
                }
            } else {
                v->steer = t - 7;
                if (v->steer < 0) {
                    v->steer = 0;
                }
            }
        }
        t = v->steer2;
        if (t != 0) {
            if (t < 0) {
                v->steer2 = t + 7;
                if (v->steer2 > 0) {
                    v->steer2 = 0;
                }
            } else {
                v->steer2 = t - 7;
                if (v->steer2 < 0) {
                    v->steer2 = 0;
                }
            }
        }
    }
    RegisterVehicleInCell(act);
    if (P32_GET(act->tile) == 0) {
        return 2;
    }
    ComputeVehicleSidePoints(v, act);
    if (v->speed != 0) {
        Veh_HitTest(v, (Vec3 *)act, slot);
    }
    if (v->bumpTimer == 0 && v->speed != 0) {
        Veh_Probe(v, act, slot, &hit);
        if (hit.flag != 0) {
            if (v->w54 == 0) {
                StartObjectLoopSound(v, 3);
                v->w54 = 5;
            }
            SetVehicleScaledValue(v, 0x100);
            if (hit.target != 0) {
                ApplyHit(hit.target, slot, 0x4B, 0xE);
            }
        }
    }
    FollowGround(v, (Vehicle *)act);
    if ((v->speed >> 12) > 0x80) {
        int skid = 0;

        c = (s16)GetAngleDifference((s16)v->moveYaw, (s16)v->bodyYaw);
        if (c < 0) {
            c = (s16)GetAngleDifference((s16)v->moveYaw, (s16)v->bodyYaw);
            if (!(-c < 0x175)) {
                skid = 1;
            }
        } else {
            c = (s16)GetAngleDifference((s16)v->moveYaw, (s16)v->bodyYaw);
            if (!(c < 0x175)) {
                skid = 1;
            }
        }
        if (skid) {
            skid = 0;
            c = (s16)GetAngleDifference((s16)v->moveYaw, ((u16)v->bodyYaw + 0x800) & 0xFFF);
            if (c < 0) {
                c = (s16)GetAngleDifference((s16)v->moveYaw, ((u16)v->bodyYaw + 0x800) & 0xFFF);
                if (!(-c < 0x175)) {
                    skid = 1;
                }
            } else {
                c = (s16)GetAngleDifference((s16)v->moveYaw, ((u16)v->bodyYaw + 0x800) & 0xFFF);
                if (!(c < 0x175)) {
                    skid = 1;
                }
            }
        }
        if (skid) {
            if (!(v->flags & 0x8000)) {
                if ((u8)s4 == 0) {
                    if (v->speed > 0x180000) {
                        PlayEffectSound3C(v);
                    } else {
                        PlayEffectSound3B(v);
                    }
                } else {
                    PlayEffectSound3A(v);
                }
            }
            v->flags = v->flags | 0x8000;
        } else {
            v->flags = v->flags & 0x7FFF;
        }
    } else {
        v->flags = v->flags & 0x7FFF;
    }
    if (act->pushY >= -0x7F) {
        act->pushY = act->pushY - 8;
    }
    if (act->pushY < -0x80) {
        act->pushY = -0x80;
    }
    if (slot->state != 0x27) {
        PlaceVehicleOnGround((Vehicle *)act);
    }
    v->bumpX = 0;
    v->bumpY = 0;
    v->bumpZ = 0;
    if ((u8)s4 == 0) {
        PickRandomVehicleShape(v);
    }
    v->flags = v->flags & 0xFFF7;
    return 0;
}

// 0x800B15F8
/* Damage handling of the vehicle: pops two entries of the value stack `stk` (count at 0x30, entries from 0xC; the second
 * one is kept in the halfword 0x32) and takes the first, a damage value, off the hit points fF6 of the vehicle: when it is
 * below fF6, only if GetObjectVisibility is non-zero or the player is flagged (bit 4 of Actor.stateFlags, no 0x4000 flag, GameFlags bit 0
 * clear); otherwise fF6 becomes 1 (GetObjectVisibility class 12) or 0. With fF6 at 0 the vehicle is destroyed: effect calls for
 * `obj` (BreakModelIntoDebris, CreateEffectEmitter) and, when GetObjectVisibility is 0, the player is stopped (speed and angles cleared,
 * ReleaseCarriedObject / ApplyHit, def byte 0x26 = 0xFE) and the scene switches to state 0xF with PlayerSlotState. Returns 1 when
 * destroyed, otherwise 0 (also at once when flag 0x400 is set). */
int HandleVehicleDamage(Fsm *stk, s32 *obj, Vehicle *v)
{
    u32 dmg;
    u16 cnt = stk->sp;
    FileSlot *scene;
    Actor *actor;
    ActorDef *def;
    s32 pos[3];

    stk->sp = cnt - 1;
    dmg = *(u32 *)&stk->stack[(u16)(cnt - 1)];
    stk->sp = cnt - 2;
    stk->state = stk->stack[(u16)(cnt - 2)].value;
    if (v->flags & 0x400) {
        return 0;
    }
    scene = (FileSlot *)P32_GET(CurrentScene[0]);
    actor = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    def = P32_GET(actor->def);
    if ((s32)(u16)dmg < v->hp) {
        if ((GetObjectVisibility(v) & 0xFF) != 0 ||
            ((actor->stateFlags & 4) && !(v->flags & 0x4000) && !(GameFlags & 1))) {
            v->hp = (u16)v->hp - dmg;
        }
    } else if ((GetObjectVisibility(v) & 0xFF) == 0xC) {
        v->hp = 1;
    } else {
        v->hp = 0;
    }
    if (v->hp != 0) {
        return 0;
    }
    pos[0] = obj[0];
    pos[1] = obj[1];
    pos[2] = obj[2];
    BreakModelIntoDebris(obj, P32_GET(v->sub));
    pos[1] += 0x200;
    CreateEffectEmitter(obj, 0x12);
    CreateEffectEmitter(obj, 4);
    CreateEffectEmitter(obj, 0x13);
    CreateEffectEmitter(pos, 0x42);
    if ((GetObjectVisibility(v) & 0xFF) == 0) {
        v->speed = 0;
        v->pushX = 0;
        v->pushY = 0;
        v->pushZ = 0;
        ReleaseCarriedObject(actor, actor, P32_GET(CurrentScene[0]), (uptr)obj);
        ApplyHit((FileSlot *)P32_GET(CurrentScene[0]), 0, 0x200, 5);
        def->b26 = 0xFE;
        scene->state = 0xF;
        P32_SET(scene->callback, PlayerSlotState);
    }
    return 1;
}

// 0x800B1838
/* Probably spawns a dust / spark effect behind the vehicle: every 32nd frame (f120 & 0x1F == 0) while GetVehicleMode's flag is
 * clear and, when not in state 8, the speed is below 0x3200 and (above 0x2800 or `kind` is 0x1B) and (the turn PlayerAngleDifference
 * is at least 0x155 or `kind` is not 0x23), a point 3/16 of the sine / cosine of PlayerAngle away from the vehicle (and
 * 0x100 above it) is handed to SpawnProjectile; the slot it returns is queued on GameSlotList. */
void SpawnVehicleDust(Vehicle *v, int kind)
{
    int go = 0;

    if (GetVehicleMode() != 0) {
        return;
    }
    if ((v->timer & 0x1F) != 0) {
        return;
    }
    if (v->b104 == 8) {
        go = 1;
    } else {
        int sp = PlayerDistance;

        if (sp >= 0x3200) {
            return;
        }
        if (sp > 0x2800 || (u16)kind == 0x1B) {
            int t = PlayerAngleDifference;

            if ((t < 0 ? -t : t) < 0x155 || (u16)kind != 0x23) {
                go = 1;
            }
        }
    }
    if (go) {
        s32 pos[3];
        FileSlot *s;
        u16 ang = PlayerAngle;

        pos[0] = v->x + (SineTable[ang & 0xFFF] * 3 >> 4);
        pos[2] = v->z + (SineTable[((s16)ang + 0x400) & 0xFFF] * 3 >> 4);
        pos[1] = v->y + 0x100;
        s = SpawnProjectile(v, 0, pos, (u16)kind);
        if (s) {
            InsertSlotAtFront(P32_GET(GameSlotList), s);
        }
    }
}

// 0x800B19B0
/* Switches the state b104 to 4 when it is 0 or 1, or when it is 8 and the speed PlayerDistance is above 0x3200. */
void SwitchVehicleStateIfIdle(Vehicle *v)
{
    u8 s = v->b104;

    if (s < 2 || (s == 8 && PlayerDistance > 0x3200)) {
        v->b104 = 4;
    }
}

// 0x800B19F4
/* Classifies a position against the middle area of the 64 x 64 block map (blocks 0x18..0x2E in both axes): returns 4
 * or 0 when x is in the middle and z is outside it (below 0x17 / from 0x30), 6 or 2 when z is in the middle and x is
 * outside (from 0x30 / below 0x17), otherwise 8 (0 for z and x in the middle but z from 0x30). */
u16 ClassifyMapMiddleArea(const s32 *pos)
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
/* When GetObjectVisibility(obj) is non-zero returns the (halfword) result of PlayerObjectSlotState for the slot, otherwise sets the slot
 * state to 0x1F and returns 0. */
int VehicleObjectVisibleState(FileSlot *slot, void *obj)
{
    if ((GetObjectVisibility(obj) & 0xFF) != 0) {
        return (s16)PlayerObjectSlotState(slot);
    }
    slot->state = 0x1F;
    return 0;
}

// 0x800B1B08
/* Direction code for the scene actor by its position class (ClassifyMapMiddleArea): 0 gives 4, 2 gives 6, 4 gives 0, 6 gives 2; any other class gives a random even code 0..6. */
int GetSceneDirectionCode(void)
{
    switch ((u8)ClassifyMapMiddleArea((const s32 *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)) {
    case 0:
        return 4;
    case 2:
        return 6;
    case 4:
        return 0;
    case 6:
        return 2;
    default:
        return (GetRandomNumber() & 3) << 1;
    }
}

// 0x800B1B98
/* Falling: the vertical speed f22 changes by -0x1C per call while it is -0x7F or more, is clamped at -0x80, is added to y,
 * and f12 is reduced by 0x9B. */
void VehicleFall(Vehicle *v)
{
    if (v->pushY >= -0x7F) {
        v->pushY = v->pushY - 0x1C;
    }
    if (v->pushY < -0x80) {
        v->pushY = -0x80;
    }
    v->y += v->pushY;
    v->rotY = v->rotY - 0x9B;
}

// 0x800B1BFC
/* Places the actor `out` where the actor `src` is, moved by the vector RelativePlacementOffset rotated by the rotation of `src`
 * (at offset 0x10), clears the angle halfwords 0x20..0x24 and sets the yaw to that of `src` turned by 0xC00 (a quarter
 * turn). */
void PlaceActorRelativeTo(Actor *out, Actor *src)
{
    Q4 loc;
    s16 vec[3];

    loc.h[0] = RelativePlacementOffset[0];
    loc.h[1] = RelativePlacementOffset[1];
    loc.h[2] = RelativePlacementOffset[2];
    loc.h[3] = RelativePlacementOffset[3];

    out->x = src->x;
    out->y = src->y;
    (out->z = src->z);
    RotateVectorByAngles(&src->rotX, loc.h, vec);
    out->x += vec[0];
    out->y += vec[1];
    out->pushX = 0;
    out->pushY = 0;
    out->pushZ = 0;
    (out->z += vec[2]);
    out->rotY = (src->rotY + 0xC00) & 0xFFF;
}

// 0x800B1CD4
/* Returns 1 in the game mode AreaVariant == 2 when GetObjectVisibility reports 1 for the object, otherwise 0. */
int IsObjectVisibleInMode2(void *obj)
{
    if (AreaVariant[0] != 2) {
        return 0;
    }
    return (GetObjectVisibility(obj) & 0xFF) == 1;
}

// 0x800B1D18
/* Returns the global CurrentVehicleMode (vehicle mode). */
int GetVehicleMode(void)
{
    return CurrentVehicleMode;
}

// 0x800B1D28
/* Sets the global CurrentVehicleMode (vehicle mode). */
void SetVehicleMode(int a)
{
    CurrentVehicleMode = a;
}

// 0x800B1D38
/* The state function of a vehicle slot (one call per frame; the slot state is 3..0x29): decrements the timers f54 / fDE,
 * counts f120, then runs the handler of the state: 3 picks the next state from the GetObjectVisibility class; 5..0xB and 0xE
 * (damage states: HandleVehicleDamage first) and 0x1D wait; 0x1B follows the player (copies the actor to the player, UpdateCapeSimulation /
 * StartShapeEffect, globals SavedStartPositionX..FC / ObjectYawDirection); 0x1C, 0x22, 0x23, 0x25 run UpdateVehicleState / UpdateVehiclePhysics with the
 * contact check FireTriggerPair; 0x20 and 0x27 are the driven state with the stopped speed; 0x21 makes smoke / sparks; 0x28 and
 * 0x29 count down the crash scene (CrashSceneTimer) and end the level (GameState 7). UpdateVehiclePhysics returning 2 ends the slot
 * (VehicleObjectVisibleState / PlayerObjectSlotState). At the end the contact sound / damage record ForwardRotatingPartEffect is made when the slot was
 * not marked as handled (s6). Returns 0 or the result of the end call. */
int VehicleSlotState(FileSlot *slot)
{
    Vehicle *v = (Vehicle *)P32_GET(slot->request);
    Actor *act = (Actor *)v;
    Actor *pl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    int s6 = 1;
    int s7 = 0;
    int skip = 0;
    int r;
    FileSlot *other;
    void *tile;

    if (slot->state == 5 || slot->state == 0xE) {
        if ((u16)HandleVehicleDamage(slot, (s32 *)v, v) != 0) {
            return (s16)PlayerObjectSlotState(slot);
        }
        skip = 1;
    } else if (slot->state == 0x1D && (GetObjectVisibility(v) & 0xFF) == 0) {
        if (GetApproxDistanceXZ((s32 *)v, (s32 *)pl) < 0x2800) {
            v->flags = v->flags & 0xEFFF;
            slot->state = 0x20;
        }
        skip = 1;
    }
    if (!skip) {
        if (v->flags & 0x2000) {
            return (s16)PlayerObjectSlotState(slot);
        }
        if ((GetObjectVisibility(v) & 0xFF) == 0 && P32_GET(CurrentScene[0])->progress == 0x1C) {
            return (s16)PlayerObjectSlotState(slot);
        }
    }
    if (v->w54 > 0) {
        v->w54 = v->w54 - 1;
    }
    if (v->bumpTimer != 0) {
        v->bumpTimer = v->bumpTimer - 1;
    }
    v->timer = v->timer + 1;
    switch (slot->state) {
    case 3:
        v->unused46 = -1;
        s6 = 0;
        switch (GetObjectVisibility(v) & 0xFF) {
        case 0:
            slot->state = 0x20;
            break;
        case 12:
            slot->state = 0x21;
            v->flags |= 0x20;
            break;
        case 2:
        case 6:
        case 8:
            slot->state = 0x25;
            v->flags |= 0x20;
            break;
        case 4:
        case 5:
            slot->state = 0x22;
            v->flags |= 0x20;
            break;
        case 10:
            slot->state = 0x23;
            break;
        default:
            slot->state = 0x1D;
            if ((u16)IsObjectVisibleInMode2(v) == 1) {
                v->speedLimit = 0;
                v->targetSpeed = 0;
                v->flags |= 2;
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
        SteeringInputMask = 0;
        v->b109 = AngleToDirectionNumber((s16)v->moveYaw);
        v->b108 = v->b109;
        FindNearestVisibleObject(slot, &other);
        VehicleCollisionResponse(slot, other);
        if ((s16)UpdateVehiclePhysics(pl, slot, v, act) == 2) {
            return (s16)VehicleObjectVisibleState(slot, v);
        }
        if ((EffectModeBits[0] & 3) != 0) {
            int s5 = 0;
            Fsm *s3s;
            u8 *s3;

            if (pl->stateFlags & 0x10000) {
                s5 = pl->hitTimer << 8;
            }
            s3s = (Fsm *)(uptr)(u32)pl->helper;
            if (s3s == 0) {
                CORE_FAIL(VehicleSourceName, 0x20E2);
            }
            s3 = P32_GET(s3s->obj);
            if (s3 == 0) {
                CORE_FAIL(VehicleSourceName, 0x20E5);
            }
            pl->x = act->x;
            pl->y = act->y;
            (pl->z = act->z);
            pl->rotX = act->rotX;
            pl->rotY = act->rotY;
            pl->rotZ = act->rotZ;
            UpdateCapeSimulation(s3);
            StartShapeEffect(s3, s5);
        }
        if (v->flags & 0x4000) {
            ForwardRotatingPartEffect((u8 *)act, (u8 *)v, 5, 0, 0);
        }
        SavedStartPositionX = act->x;
        SavedStartPositionY = act->y;
        SavedStartPositionZ = act->z;
        SavedStartYaw = act->rotY;
        ObjectYawDirection = AngleToDirectionNumber(act->rotY);
        break;
    case 0x1D:
        UpdateObjectLoopSound(v);
        UpdateVehicleState(slot);
        if ((s16)UpdateVehiclePhysics(pl, slot, v, act) == 2) {
            return (s16)VehicleObjectVisibleState(slot, v);
        }
        break;
    case 0x1E:
        CORE_FAIL(VehicleSourceName, 0x2193);
        break;
    case 0x1F:
        s6 = 0;
        break;
    case 0x27:
        CrashSceneTimer = CrashSceneTimer - 1;
        if (CrashSceneTimer == 0) {
            CrashSceneTimer = 0x3C;
            slot->state = 0x28;
            StartPieceScript(P32_GET(act->map), P32_GET(ScriptSlotList), 0x50 | (GetRandomNumber() & 3), 0, 0);
            break;
        }
        /* fall through */
    case 0x20:
        v->targetSpeed = 0;
        v->flags = (v->flags | 2) & 0xEFFF;
        if ((s16)UpdateVehiclePhysics(pl, slot, v, act) == 2) {
            return (s16)VehicleObjectVisibleState(slot, v);
        }
        v->steer = MoveValueTowards(v->steer, 0, (s16)v->maxSteer >> 4);
        break;
    case 0x21:
        UpdateObjectLoopSound(v);
        MarkedBitSet[2] = MarkedBitSet[2] & -5;
        if ((GetRandomNumber() & 0x1F) == 0) {
            int t = GetRandomNumber() & 3;

            ObjectFlickerRow = t;
            if (t >= 0) {
                if (t < 2) {
                    ObjectFlickerRow = -1;
                } else if (t < 4) {
                    ObjectFlickerRow = 1;
                }
            }
        }
        if ((GetRandomNumber() & 0x1F) == 0) {
            FileSlot *e;

            if ((GetRandomNumber() & 0x3F) < 0x21) {
                s32 pos[3];

                pos[0] = act->x + (SineTable[(u16)act->rotY & 0xFFF] >> 3);
                pos[2] = act->z + (SineTable[(act->rotY + 0x400) & 0xFFF] >> 3);
                pos[1] = act->y + 0x200;
                e = SpawnProjectile((Vehicle *)act, 0, pos, 0x26);
            } else {
                e = SpawnProjectile((Vehicle *)act, 0, (s32 *)act, 0x22);
            }
            if (e) {
                InsertSlotAtFront(P32_GET(GameSlotList), e);
            }
        }
        UpdateVehicleState(slot);
        tile = P32_GET(act->tile);
        if ((s16)UpdateVehiclePhysics(pl, slot, v, act) != 2) {
            FireTriggerPair((u32)(uptr)slot, 4, 0, tile, P32_GET(act->tile), P32_GET(act->map));
        } else {
            MarkedBitSet[2] = MarkedBitSet[2] | 4;
            return (s16)PlayerObjectSlotState(slot);
        }
        break;
    case 0x1C:
    case 0x22:
    case 0x23:
    case 0x25:
        UpdateObjectLoopSound(v);
        UpdatePlayerRelativeInfo(act);
        UpdateVehicleState(slot);
        tile = P32_GET(act->tile);
        if ((s16)UpdateVehiclePhysics(pl, slot, v, act) == 2) {
            return (s16)VehicleObjectVisibleState(slot, v);
        }
        if (v->flags & 0x400) {
            FireTriggerPair((u32)(uptr)slot, 4, 0, tile, P32_GET(act->tile), P32_GET(act->map));
        }
        break;
    case 0x28:
        if (CrashSceneTimer == 0x3C) {
            PlaceActorRelativeTo(act, (Actor *)(uptr)(u32)GetVehicleMode());
        }
        CrashSceneTimer = CrashSceneTimer - 1;
        VehicleFall((Vehicle *)act);
        if (CrashSceneTimer == 0) {
            CrashSceneTimer = 0xA;
            slot->state = 0x29;
        }
        break;
    case 0x29:
        CrashSceneTimer = CrashSceneTimer - 1;
        if (CrashSceneTimer == 0) {
            GameState = 7;
            GameStateFlags[0] = GameStateFlags[0] | 0x22;
        }
        break;
    default:
        break;
    }
    if ((GetObjectVisibility(v) & 0xFF) == 0) {
        if (((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->stateFlags & 0x10000) {
            s7 = GetRandomNumber() & 0xFFF;
        }
    } else if (v->flags & 0x400) {
        s7 = 0x2FFF;
    }
    if (GameFlags & 2) {
        if ((GetObjectVisibility(v) & 0xFF) == 0 && pl->attacker == (u32)(uptr)slot) {
            s6 = 0;
        }
    }
    if ((u16)s6 != 0) {
        ForwardRotatingPartEffect((u8 *)act, (u8 *)v, v->model, 0, s7);
    }
    return 0;
}

// 0x800B26A0
/* Loads the sub file VcfgChunkName of the file AssetTable[0] (size at least 0x280) into a fresh block and copies its 0x280
 * bytes to VehicleKindRecords; fatal errors for a missing or small sub file, a failed allocation and a failed setup. */
void VehicleHandler(void)
{
    s32 size;
    u8 *buf;

    size = GetSubFileSize((u32)(uptr)AssetTable, VcfgChunkName);
    if (size == 0) {
        CORE_FAIL(VehicleSourceName, 0x2291);
    }
    if ((u32)size < 0x280) {
        CORE_FAIL(VehicleSourceName, 0x2292);
    }
    buf = AllocMemory(size);
    if (buf == 0) {
        CORE_FAIL(VehicleSourceName, 0x2295);
    }
    if (LoadSubFile(AssetTable, buf, VcfgChunkName) != 0) {
        CORE_FAIL(VehicleSourceName, 0x2298);
    }
    CopyBytes(VehicleKindRecords, buf, 0x280);
    FreeMemory(buf);
}

// 0x800B282C
/* Visibility class of an object by its byte 0xDD: 0..5 give 0, 14 gives 6, 15 gives 8, 16 gives 4, 17 gives 2, 18 gives
 * 12, 19 gives 10; 6..13 and anything from 20 give 1. */
u32 GetObjectVisibility(void *obj)
{
    switch (((Vehicle *)obj)->bDD) {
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
/* Creates a file slot with the state function VehicleSpawnerState (AllocFileSlot) and fills its request block: flags 0xA00, two
 * byte values 10 and 20, the halfwords 0 / 2 and bytes 4 / 5 copied from `rec`, 0xE10 at 0xA. Returns the slot, 0 when none
 * is free. */
FileSlot *CreateVehicleSpawner(void *p)
{
    const SpawnerRec *rec = p;
    FileSlot *slot = AllocFileSlot((FileCb)VehicleSpawnerState, -1);
    SpawnerObj *obj;

    if (!slot) {
        return 0;
    }
    obj = (SpawnerObj *)P32_GET(slot->obj);
    slot->flags = (u8)slot->flags | 0xA00;
    obj->b08 = 10;
    obj->budget = 20;
    obj->lo = rec->lo;
    obj->hi = rec->hi;
    obj->b04 = rec->b04;
    obj->b05 = rec->b05;
    obj->b06 = 0;
    obj->b07 = 0;
    obj->timer = 0xE10;
    return slot;
}

// 0x800B292C
/* Picks a spawn point for a vehicle object near the player (the scene actor): the position `pos` starts at the player
 * and is moved to the border of the 64 block cell the player stands in, on the side that ClassifyMapMiddleArea reports (or
 * LookupDirectionByte of the heading when the player is outside: the side code 0, 2, 4, 6), the side being mirrored when `mode` is
 * 0 and a random number from GetRandomNumber & 3 is 0; *aux gets the matching heading (0, 0x400, 0x800, 0xC00). The point is
 * checked with IsCellTypeInDirection for the side found at the new position; on failure x and z are cleared. Returns 1 for a usable
 * point, otherwise 0. */
int PickVehicleSpawnPoint(s32 *pos, s16 *aux, int mode)
{
    Actor *act = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u16 s3;
    u16 s4 = 0;
    u16 s5 = 0;
    u8 s1;
    int a0;
    int a1;
    int a2;
    int a3;
    int t0;
    int side;

    if ((u8)mode == 0) {
        s3 = (GetRandomNumber() & 3) != 0;
    } else {
        s3 = 1;
        s4 = 1;
    }
    pos[0] = act->x;
    pos[1] = act->y;
    pos[2] = act->z;
    s1 = AngleToDirectionNumber(act->rotY);
    a0 = ClassifyMapMiddleArea(pos);
    if ((u8)a0 == 8) {
        a0 = LookupDirectionByte(s1);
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
    side = (u8)ClassifyMapMiddleArea(pos);
    switch (side) {
    case 0:
    case 2:
    case 4:
    case 6:
        if ((u16)IsCellTypeInDirection(side, pos, s4) == 1) {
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
/* State function of the slot made by CreateVehicleSpawner (the spawn timer of vehicle objects): counts the halfword 0xA of the
 * request block down (reloading 0xE10 and the byte 9 = 20 at 0), moves the state 3 to 0x22 and in the state 0x22 waits for the
 * delay 0xC; then picks an object kind (6, or MapCellTypeToByte of the actor cell; above 6 is a fatal error), asks PickRandomResultByRow /
 * GetSpawnerByte / FindFarVisibleObject whether a spawn is allowed (the byte 9 counts the spawns for the big kinds), finds a point
 * (PickVehicleSpawnPoint) and creates the object with CreateNewVehicle, queueing it (AppendSlot, IncrementObjectHitTimer). The delay 0xC
 * is then set to a random value between the halfwords 0 and 2 of the block. Always returns 0. */
int VehicleSpawnerState(FileSlot *slot)
{
    SpawnerObj *obj = (SpawnerObj *)P32_GET(slot->obj);
    Actor *actor = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u16 t = obj->timer;
    int kind;
    int s0;
    FileSlot *n;
    s32 pos[3];
    s16 aux;

    if (t == 0) {
        obj->timer = 0xE10;
        obj->budget = 0x14;
    } else {
        obj->timer = t - 1;
        if ((u16)(t - 1) == 0) {
            obj->timer = 0xE10;
            obj->budget = 0x14;
        }
    }
    switch (slot->state) {
    case 0x21:
        return 0;
    case 3:
        obj->wait = 0;
        slot->state = 0x22;
        return 0;
    case 0x22:
        break;
    default:
        return 0;
    }
    if (obj->wait != 0) {
        obj->wait = obj->wait - 1;
        return 0;
    }
    if (AreaVariant[0] == 2) {
        kind = 6;
    } else {
        kind = MapCellTypeToByte(actor->cell);
    }
    kind = (u8)kind;
    if ((u32)kind >= 7) {
        CORE_FAIL(VehicleSourceName, 0x2423);
    }
    s0 = PickRandomResultByRow(kind);
    if ((u8)s0 >= 0xE) {
        if ((u8)GetSpawnerByte(0) >= 4) {
            return 0;
        }
        if (obj->budget == 0) {
            return 0;
        }
        obj->budget = obj->budget - 1;
    } else if ((u8)GetSpawnerByte(1) >= 6) {
        if ((u16)FindFarVisibleObject() == 0) {
            return 0;
        }
    }
    PickVehicleSpawnPoint(pos, &aux, 0);
    n = CreateNewVehicle((u8)s0, actor, 1, pos[0], pos[2], aux);
    if (n) {
        AppendSlot((u32)(uptr)P32_GET(VisibleObjectList), n);
        IncrementObjectHitTimer(P32_GET(n->obj));
    }
    {
        int r = (u16)GetRandomNumber();
        int d = obj->hi - obj->lo;
        u16 h0 = obj->lo;

        obj->wait = h0 + r % d;
        if ((u16)(h0 + r % d) == 0) {
            return 0;
        }
    }
    obj->wait = obj->wait - 1;
    return 0;
}

// 0x800B2EA8
/* Reads byte 6 (index 0) or 7 (index 1) of the request block of the slot found for HitTimerSlotList (RewindListCursor); 0 when
 * there is no slot. An index of 2 or more is a fatal error. */
u8 GetSpawnerByte(u8 idx)
{
    FileSlot *s;

    if (idx >= 2) {
        CORE_FAIL(VehicleSourceName, 0x2479);
    }
    s = RewindListCursor(P32_GET(HitTimerSlotList));
    if (s) {
        u8 *req = (u8 *)P32_GET(s->request);

        return idx ? req[7] : req[6];
    }
    return 0;
}
