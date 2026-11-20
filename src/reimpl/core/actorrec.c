/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80038A30-0x8003971C: hypothetical source file core/actorrec.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/actorrec.h"
#include "core/mapquery.h"
#include "core/objreact.h"
#include "core/objreaction.h"
#include "core/slots.h"

GVAR(u32, GameSlotList, []); GVAR(u32, ActorSlotList, []);

/* The callers pass the table as a 4th argument that the function ignores: declared a second time under the asm label. */
int IsRecordIndexInRange4(void *host, void *obj, int index, const void *table) PLAT_LABEL("IsRecordIndexInRange");

GVAR(char, AddPowerName, []); GVAR(char, SubPowerName, []); GVAR(char, IsPoweredName, []);

/* The messages come from a script slot: Fsm.obj is its EvScript, whose `piece` is the host map object. */
#define MSG_SCRIPT(holder) ((EvScript *)P32_GET((holder)->obj))
#define MSG_HOST(holder) ((MapObj *)P32_GET(MSG_SCRIPT(holder)->piece))

#define HOST_REC(host, idx) (P32_GET((host)->actors) + (idx))

GVAR(char, GiveWorldPosName, []); GVAR(char, DamageName, []);

GVAR(char, SetPowerName, []); GVAR(char, WaitTillName, []);

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

GVAR(char, CameraName, []);

GVAR(u32, RecordStateFunctions, []);

GVAR(char, CreateObjFromChunkCameraName, []); GVAR(char, CreateObjFromChunkSmokeName, []); GVAR(char, CreateObjFromChunkDefaultName, []);

GVAR(u32, GameSlotList, []);

/* Creates the actor for record `index` of the host (see the record layout in HandleAddEnergyMessage): checks that the record
 * is alive or hidden (bit 2 of byte 9), picks the state function by the kind byte (0x58, 0x59, 0x65, 0x68, others
 * by table RecordStateFunctions of the type byte 0xA), fills the new object (cell, position from the host's half-word 2,
 * angle from byte 0x12, height from the cell, model and sound set-up) and queues it. Returns the new slot or NULL. */

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

// 0x80038A30
FileSlot *CreateActorFromRecord(u32 queue, MapObj *host, u32 index)
{
    FsmParams *rec;
    int angle;
    u8 kind;
    FileSlot *slot;
    FxObj *obj;
    int s0;
    int a, row;
    u8 *cell;

    if (!((u16)index < MAP_HEADER(host)->numActors)) {
        return NULL;
    }
    rec = HOST_REC(host, (u16)index);
    angle = ((0x30 - rec->b12) & 0x1F) << 7;
    if (!(rec->b9 & 4) && rec->b13 < 0x80) {
        return NULL;
    }
    kind = rec->b8;
    a = host->cell;
    row = a / 128;
    if (kind == 0x65 || kind == 0x59) {
        goto create;
    }
    if (kind == 0x68) {
        slot = SpawnObjectOfType(rec->h1A,
                             (int)((u32)(a - (row << 7)) << 16) / 2 + rec->x,
                             (row << 15) + rec->z, angle);
        if (slot == NULL) {
            return NULL;
        }
        *(u16 *)(P32_GET(slot->obj) + 0xF6) = rec->h16;      /* the spawned object is bigger than any known struct */
        return NULL;
    }
    if (!(u16)IsInMissionProgressWindow(rec->b14, rec->bB)) {
        return NULL;
    }
    if (rec->bA == 0xC) {
        if (AreaVariant[0] != 2 && CurrentLevelNumber[0] != 0x12) {
            return NULL;
        }
    }
create:
    if (!(rec->bA < 0xD)) {
        return NULL;
    }
    slot = AllocFileSlot((FileCb)(uptr)(u32)RecordStateFunctions[rec->bA], -1);
    if (slot == NULL) {
        return NULL;
    }
    obj = (FxObj *)P32_GET(slot->obj);
    (obj->rec = (u32)(uptr)rec);
    P32_SET(rec->slot, slot);
    slot->flags = (u16)(index | 0x300);
    s0 = rec->b11 + 0xA0;
    if ((u16)IsKindInEffectRange(rec->b8)) {
        s0 = rec->b11 + 0x1E0;
        slot->flags = (u8)slot->flags | 0x1900;
    } else if (rec->b8 == 0x58) {
        s0 = rec->b11;
    }
    (obj->map = (u32)(uptr)host);
    obj->prevCell = (u16)host->cell;
    obj->cell = (u16)host->cell;
    obj->x = (int)((u32)(host->cell - (row << 7)) << 16) / 2 + rec->x;
    (obj->z = (row << 15) + rec->z);
    if (rec->b9 & 1) {
        obj->x = (obj->x & -0x200) + 0x100;
        (obj->z = (obj->z & -0x200) + 0x100);
    }
    obj->rotX = 0;
    obj->rotY = 0;
    obj->rotZ = 0;
    obj->rotY = angle;
    cell = GetObjectRecordAtPos(obj->x, obj->z);
    (obj->tile = (u32)(uptr)cell);
    if (cell == NULL) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    if (rec->b9 & 0x40) {
        obj->y = GetMessageOffset(cell);
    } else {
        obj->y = GetMessageVerticalOffset(cell, obj->x, obj->z);
    }
    if (CurrentLevelNumber[0] == 0x11) {
        rec->b9 |= 0x10;
    }
    if (rec->b8 == 0x59) {
        obj->y = rec->b11 << 5;
        LookupActorCell(NULL, (u8 *)obj, CreateObjFromChunkSmokeName);
        RegisterActorInCell((u8 *)obj, obj->kind);
        obj->accX = 0;
        obj->accY = 0;
        obj->accZ = 0;
        obj->velX = 0;
        obj->velY = 0;
        obj->velZ = 0;
        obj->w44 = 0;
        obj->particles = 0;
        (obj->model = 0x01010101);
    } else if (rec->b8 == 0x65) {
        obj->y = rec->b11 << 5;
        LookupActorCell(NULL, (u8 *)obj, CreateObjFromChunkCameraName);
        RegisterActorInCell((u8 *)obj, 0);
        obj->accX = 0;
        obj->accY = 0;
        obj->accZ = 0;
        obj->velZ = rec->h16;
        obj->velX = 0;
        obj->velY = rec->h1A;
        obj->f40 = (s8)rec->b10 - (s8)rec->b10 * 12;
    } else {
        obj->spin = 3;
        obj->w4C = 0;
        obj->kind = rec->b10;
        (obj->model = (u32)GetModelEntry((u16)s0));
        SetupModelPlacement((u16)s0, (u8 *)obj);
        LookupActorCell(NULL, (u8 *)obj, CreateObjFromChunkDefaultName);
        RegisterActorInCell((u8 *)obj, obj->kind);
        obj->accX = 0;
        obj->accY = 0;
        obj->accZ = 0;
        obj->velX = 0;
        obj->velY = 0;
        obj->velZ = 0;
        MarkModelCells((u16)s0, (TileRec *)(uptr)(u32)obj->tile, obj, 0);
    }
    if (queue != 0) {
        InsertSlotAtFront((rec->b9 & 2) ? (void *)host->req670 : (void *)(uptr)(u32)queue, slot);
    }
    return slot;
}

// 0x80038F44
void ResetActorRecordState(void *a)
{
    u8 *obj = a;
    s16 n;
    u16 i;

    UpdateLevelState(obj);
    n = (s16)MAP_HEADER((MapObj *)obj)->numActors;
    if (n > 0) {
        i = n - 1;
        for (;;) {
            s16 prev;

            CreateActorFromRecord(ActorSlotList[0], (MapObj *)obj, i);
            prev = i;
            i = prev - 1;
            if (!(prev > 0)) {
                break;
            }
        }
    }
}

/* Is `index` below the size of the table that hangs four pointers deep off `obj`? (`unused` is not read.) */
// 0x80038FBC
int IsRecordIndexInRange(void *unused, HostObj *obj, int index)
{
    return (u16)index < obj->mid->holder->table->count;
}

/* Message: adds msg[2] to the energy byte (13) of record msg[1] of the host; when that brings a live record
 * (< 0x80) over the limit... i.e. kills it: a record with an actor gets state 0x1A, one without is cleared via
 * CreateActorFromRecord. Always returns 3. */
// 0x80038FE4
int HandleAddEnergyMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);
    FsmParams *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, AddPowerName)) {
        return 3;
    }
    rec = HOST_REC(host, msg->a);
    old = rec->b13;
    rec->b13 = old + msg->b;
    actor = P32_GET(rec->slot);
    if (rec->b13 < 0x80) {
        return 3;
    }
    if (old < 0x80) {
        if (actor == NULL) {
            CreateActorFromRecord(ActorSlotList[0], host, msg->a);
            return 3;
        }
        actor->state = 0x1A;
    }
    return 3;
}

/* The opposite message: subtracts; a dead record that gets back to life (< 0x80) gets the state 0x19, or 0x23
 * when bit 2 of byte 9 is set. Always returns 3. */
// 0x800390B8
int HandleSubEnergyMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);
    FsmParams *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, SubPowerName)) {
        return 3;
    }
    rec = HOST_REC(host, msg->a);
    old = rec->b13;
    actor = P32_GET(rec->slot);
    rec->b13 = old - msg->b;
    if (actor == NULL || rec->b13 >= 0x80 || old < 0x80) {
        return 3;
    }
    actor->state = (rec->b9 & 4) ? 0x23 : 0x19;
    return 3;
}

/* Message: sets the energy byte of record msg[1] to msg[2]: a record that dies (>= 0x80) gets state 0x1A (or is
 * cleared via CreateActorFromRecord when it has no actor), one that comes back to life gets 0x19 / 0x23 (bit 2 of byte 9).
 * Always returns 3. */
// 0x8003917C
int HandleSetEnergyMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);
    FsmParams *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, SetPowerName)) {
        return 3;
    }
    rec = HOST_REC(host, msg->a);
    old = rec->b13;
    actor = P32_GET(rec->slot);
    rec->b13 = msg->b;
    if (rec->b13 >= 0x80) {
        if (old >= 0x80) {
            return 3;
        }
        if (actor == NULL) {
            CreateActorFromRecord(ActorSlotList[0], host, msg->a);
            return 3;
        }
        actor->state = 0x1A;
    } else {
        if (old < 0x80) {
            return 3;
        }
        if (actor == NULL) {
            return 3;
        }
        actor->state = (rec->b9 & 4) ? 0x23 : 0x19;
    }
    return 3;
}

/* 2 when the record does not exist, 3 when it exists and is dead (>= 0x80), else 2. */
// 0x80039270
int HandleQueryRecordMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);

    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, IsPoweredName)) {
        return 2;
    }
    if (HOST_REC(host, msg->a)->b13 < 0x80) {
        return 2;
    }
    return 3;
}

/* Message: copies the three position words (0x14..0x1C) of the sender's object to the object of the actor of
 * record msg[1] of the host. Always returns 3. */
// 0x800392F8
int HandleCopyPositionMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, GiveWorldPosName)) {
        return 3;
    }
    actor = P32_GET(HOST_REC(host, msg->a)->slot);
    if (actor != NULL) {
        EvScript *src = MSG_SCRIPT(holder);
        FxObj *dst = (FxObj *)P32_GET(actor->obj);

        dst->x = src->pos[0];
        dst->y = src->pos[1];
        (dst->z = src->pos[2]);
    }
    return 3;
}

/* Condition message: asks something about record msg[1] depending on msg[2] (0 has an actor, 1 has none, 2 dead,
 * 3 alive, 4 actor busy, 5 actor not busy; others true); returns 3 when the condition holds, else 1. */
// 0x800393B4
int HandleRecordConditionMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);
    u16 cond = 1;

    if ((u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, WaitTillName)) {
        FsmParams *rec = HOST_REC(host, msg->a);
        Fsm *actor = P32_GET(rec->slot);

        switch (msg->b) {
        case 0: cond = actor != NULL; break;
        case 1: cond = actor == NULL; break;
        case 2: cond = rec->b13 >> 7; break;
        case 3: cond = rec->b13 < 0x80; break;
        case 4:
            cond = 0;
            if (actor != NULL) {
                cond = (u32)(actor->state - 0xF) < 0xA;
            }
            break;
        case 5:
            cond = 1;
            if (actor != NULL) {
                cond = !((u32)(actor->state - 0xF) < 0xA);
            }
            break;
        default:
            break;
        }
    }
    return cond ? 3 : 1;
}

/* Message: tells the actor of record msg[1] (when it is alive and not busy: state outside 0xF..0x18) to react to
 * a hit of strength msg[3] with the flags msg[2]. Always returns 3. */
// 0x800394E0
int HandleHitActorMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host = MSG_HOST(holder);
    FsmParams *rec;
    Fsm *actor;

    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, DamageName)) {
        return 3;
    }
    rec = HOST_REC(host, msg->a);
    actor = P32_GET(rec->slot);
    if (actor == NULL || (u32)(actor->state - 0xF) < 0xA || rec->b13 < 0x80) {
        return 3;
    }
    ReactToHit(actor, msg->c, msg->b);
    return 3;
}

/* Message: starts the roll (state 0x1C -> 0x20, counter msg[2] * 2, flags msg[3]) or the stop of it (state 0x1D ->
 * 0x1C) of the actor of record msg[1] when its type byte (0xA) is 4. Returns 1 when the roll was started or the state
 * is not one of those handled, else 3. */
// 0x800395A0
int HandleRollActorMessage(const ScriptCmd *msg, Fsm *holder)
{
    MapObj *host;
    FsmParams *rec;
    Fsm *actor;
    FxObj *obj;
    Actor *level;

    if (P32_GET(CurrentScene[0]) == NULL) {
        return 3;
    }
    host = MSG_HOST(holder);
    level = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    if (!(u16)IsRecordIndexInRange4(host, MSG_SCRIPT(holder), msg->a, CameraName)) {
        return 3;
    }
    rec = HOST_REC(host, msg->a);
    actor = P32_GET(rec->slot);
    if (actor == NULL) {
        return 3;
    }
    obj = (FxObj *)P32_GET(actor->obj);
    if (rec->bA != 4) {
        return 3;
    }
    switch (actor->state) {
    case 0x1C:
        obj->timer = msg->b << 1;
        actor->state = 0x20;
        SetVehicleMode((u8 *)obj);
        obj->kind = msg->c;
        PlayerRollState(actor);
        return 1;
    case 0x1D:
        actor->state = 0x1C;
        SetVehicleMode(NULL);
        SetCurrentCameraBlock((u32)(uptr)P32_GET(CameraObjects[0]));
        GameStateFlags[0] |= 4;
        ResetCameraModes((u32)(uptr)P32_GET(CameraObjects[0]));
        level->stateFlags &= ~0x80u;
        return 3;
    case 0x19:
    case 0x23:
        return 3;
    default:
        return 1;
    }
}

// 0x8003970C
int IsKindInEffectRange(int a)
{
    return (u16)(a - 0x5A) < 10;
}
