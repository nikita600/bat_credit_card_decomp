/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80038A30-0x8003971C: hypothetical source file core/actorrec.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

/* Level table at LevelTable: start of the level in 1/512ths and a pointer to its data. */
typedef struct LevelRec {
    u16 x, z;
    u32 *data;
} LevelRec;

extern LevelRec LevelTable[];

/* Object that carries a position record at 0x38. */
typedef struct PosRec {
    s32 x;
    u32 pad4;
    s32 z;
    u8 padC[6];
    u16 rot;                     /* 0x12 */
} PosRec;

typedef struct PosObj {
    u8 pad0[0x38];
    PosRec *rec;
} PosObj;

FileSlot *FindObjectInBox(void *pos, void *list, int a, int b);

int IsEnemyDeadOrMissing(int a);        /* overlay function, TODO: name */

int CreateEffectEmitter(void *pos, int a);                  /* overlay function, TODO: name */

int ApproxDistance3D(const void *obj, void *pos);

void StartObjectScript(void *pos, u32 a, int b);              /* overlay function, TODO: name */

void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);

int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);

void PlaySoundAtSource(u32 *obj, int a, s16 *slot, int flag);

void StopSourceSoundInSlot(u32 *obj, int a, s16 *slot);

void BreakModelIntoDebris(u32 *obj, u32 a);                 /* overlay function, TODO: name */

void ApplyAreaDamage(Fsm *f, u32 *obj, int a, int b, int c);      /* overlay functions, TODO: names */

void ApplyHit(void *who, Fsm *f, int a, int b);

u32 GetGroundDistanceShifted(u32 *obj, u32 *level);                   /* overlay function, TODO: name */

void StopSourceSound(const void *pos, int sound);

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);

void SetEffectMode(int a);

void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */

void CreateMuzzleFlash(u32 *obj, int a);

void EndMuzzleFlash(u32 *obj);

extern u32 GameSlotList[], D_800D2AB4[];

/* The callers pass the table as a 4th argument that the function ignores: declared a second time under the asm label. */
int IsRecordIndexInRange4(void *host, void *obj, int index, const void *table) __asm__("IsRecordIndexInRange");

void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */

extern char D_80023F44[], D_80023F50[], D_80023F68[];

#define MSG_HOST(holder) ((u32 *)((u32 *)((u32 *)(holder))[0x38 / 4])[0x10 / 4])

#define HOST_REC(host, idx) ((u8 *)((u32 *)(host))[0x24C / 4] + (idx) * 28)

extern char D_80023F74[], D_80069E8C[];

extern char D_80023F5C[], D_80023F84[];

void ApplyRotMatrix(s16 *v, s32 *out);                  /* PsyQ: rotates the vector by the GTE rotation matrix */

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);

s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);

void DrawObjectShadow(u8 *who, u32 *shape);

s16 GetObjectFacingAngle(u8 *shape);                                /* overlay function, TODO: name */

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);

void LookupActorCell(Fsm *f, u8 *obj, const void *table);       /* overlay functions, TODO: names */

void RegisterActorInCell(u8 *obj, int a);

void SetupCameraFromActorAndJump(u32 a, u8 *obj, s16 *rot, s16 *pos);

void SetCurrentCameraBlock(u32 a);

void SetVehicleMode(u8 *obj);                                  /* overlay functions, TODO: names */

void ResetCameraModes(u32 a);

extern char D_80069E94[];

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */

u16 IsInMissionProgressWindow(u8 a, u8 b);

extern u32 RecordStateFunctions[];

extern char D_80023EE8[], D_80023F08[], D_80023F24[];

void SetupModelPlacement(int model, u8 *obj);

void MarkModelCells(int model, u8 *cell, u8 *obj, int a);

void InsertSlotAtFront(void *list, void *node);

u32 GetGroundDistance(u8 *obj, u8 *level, s32 *out);

FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);

extern u32 GameSlotList[];

int AngleToDirectionNumber(int angle);

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect { u16 x, y, w, h; } MapRect;

void SetDrawArea(void *p, Rect *r);                           /* PsyQ */

/* Creates the actor for record `index` of the host (see the record layout in HandleAddEnergyMessage): checks that the record
 * is alive or hidden (bit 2 of byte 9), picks the state function by the kind byte (0x58, 0x59, 0x65, 0x68, others
 * by table RecordStateFunctions of the type byte 0xA), fills the new object (cell, position from the host's half-word 2,
 * angle from byte 0x12, height from the cell, model and sound set-up) and queues it. Returns the new slot or NULL. */
// 0x80038A30
FileSlot *CreateActorFromRecord(u32 queue, u8 *host, u32 index)
{
    u8 *rec;
    int angle;
    u8 kind;
    FileSlot *slot;
    u8 *obj;
    int s0;
    int a, row;
    u8 *cell;

    if (!((u16)index < *(u16 *)(*(u8 **)(*(u8 **)(host + 0x228) + 4) + 0x5C))) {
        return NULL;
    }
    rec = (u8 *)((u32 *)host)[0x24C / 4] + (u16)index * 28;
    angle = ((0x30 - rec[0x12]) & 0x1F) << 7;
    if (!(rec[9] & 4) && rec[0x13] < 0x80) {
        return NULL;
    }
    kind = rec[8];
    a = *(s16 *)(host + 2);
    row = a / 128;
    if (kind == 0x65 || kind == 0x59) {
        goto create;
    }
    if (kind == 0x68) {
        slot = SpawnObjectOfType(*(u16 *)(rec + 0x1A),
                             (int)((u32)(a - (row << 7)) << 16) / 2 + *(u16 *)(rec + 4),
                             (row << 15) + *(u16 *)(rec + 6), angle);
        if (slot == NULL) {
            return NULL;
        }
        *(u16 *)((u8 *)slot->request + 0xF6) = *(u16 *)(rec + 0x16);
        return NULL;
    }
    if (!(u16)IsInMissionProgressWindow(rec[0x14], rec[0xB])) {
        return NULL;
    }
    if (rec[0xA] == 0xC) {
        if (AreaVariant[0] != 2 && CurrentLevelNumber[0] != 0x12) {
            return NULL;
        }
    }
create:
    if (!(rec[0xA] < 0xD)) {
        return NULL;
    }
    slot = AllocFileSlot((FileCb)RecordStateFunctions[rec[0xA]], -1);
    if (slot == NULL) {
        return NULL;
    }
    obj = (u8 *)slot->request;
    ((u32 *)obj)[0x34 / 4] = (u32)rec;
    *(FileSlot **)rec = slot;
    slot->flags = (u16)(index | 0x300);
    s0 = rec[0x11] + 0xA0;
    if ((u16)IsKindInEffectRange(rec[8])) {
        s0 = rec[0x11] + 0x1E0;
        slot->flags = (u8)slot->flags | 0x1900;
    } else if (rec[8] == 0x58) {
        s0 = rec[0x11];
    }
    ((u32 *)obj)[0x2C / 4] = (u32)host;
    *(u16 *)(obj + 0x2A) = *(u16 *)(host + 2);
    *(u16 *)(obj + 0x28) = *(u16 *)(host + 2);
    ((s32 *)obj)[0] = (int)((u32)(*(s16 *)(host + 2) - (row << 7)) << 16) / 2 + *(u16 *)(rec + 4);
    ((s32 *)obj)[2] = (row << 15) + *(u16 *)(rec + 6);
    if (rec[9] & 1) {
        ((s32 *)obj)[0] = (((s32 *)obj)[0] & -0x200) + 0x100;
        ((s32 *)obj)[2] = (((s32 *)obj)[2] & -0x200) + 0x100;
    }
    *(u16 *)(obj + 0x10) = 0;
    *(u16 *)(obj + 0x12) = 0;
    *(u16 *)(obj + 0x14) = 0;
    *(u16 *)(obj + 0x12) = angle;
    cell = GetObjectRecordAtPos(((s32 *)obj)[0], ((s32 *)obj)[2]);
    ((u8 **)obj)[0x30 / 4] = cell;
    if (cell == NULL) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    if (rec[9] & 0x40) {
        ((s32 *)obj)[1] = GetMessageOffset(cell);
    } else {
        ((s32 *)obj)[1] = GetMessageVerticalOffset(cell, ((s32 *)obj)[0], ((s32 *)obj)[2]);
    }
    if (CurrentLevelNumber[0] == 0x11) {
        rec[9] |= 0x10;
    }
    if (rec[8] == 0x59) {
        ((s32 *)obj)[1] = rec[0x11] << 5;
        LookupActorCell(NULL, obj, D_80023F08);
        RegisterActorInCell(obj, *(u16 *)(obj + 0x3C));
        *(u16 *)(obj + 0x20) = 0;
        *(u16 *)(obj + 0x22) = 0;
        *(u16 *)(obj + 0x24) = 0;
        *(u16 *)(obj + 0x18) = 0;
        *(u16 *)(obj + 0x1A) = 0;
        *(u16 *)(obj + 0x1C) = 0;
        ((u32 *)obj)[0x44 / 4] = 0;
        ((u32 *)obj)[0x48 / 4] = 0;
        ((u32 *)obj)[0x38 / 4] = 0x01010101;
    } else if (rec[8] == 0x65) {
        ((s32 *)obj)[1] = rec[0x11] << 5;
        LookupActorCell(NULL, obj, D_80023EE8);
        RegisterActorInCell(obj, 0);
        *(u16 *)(obj + 0x20) = 0;
        *(u16 *)(obj + 0x22) = 0;
        *(u16 *)(obj + 0x24) = 0;
        *(u16 *)(obj + 0x1C) = *(u16 *)(rec + 0x16);
        *(u16 *)(obj + 0x18) = 0;
        *(u16 *)(obj + 0x1A) = *(u16 *)(rec + 0x1A);
        *(u16 *)(obj + 0x40) = (s8)rec[0x10] - (s8)rec[0x10] * 12;
    } else {
        *(u16 *)(obj + 0x50) = 3;
        ((u32 *)obj)[0x4C / 4] = 0;
        *(u16 *)(obj + 0x3C) = rec[0x10];
        ((u32 *)obj)[0x38 / 4] = GetModelEntry((u16)s0);
        SetupModelPlacement((u16)s0, obj);
        LookupActorCell(NULL, obj, D_80023F24);
        RegisterActorInCell(obj, *(u16 *)(obj + 0x3C));
        *(u16 *)(obj + 0x20) = 0;
        *(u16 *)(obj + 0x22) = 0;
        *(u16 *)(obj + 0x24) = 0;
        *(u16 *)(obj + 0x18) = 0;
        *(u16 *)(obj + 0x1A) = 0;
        *(u16 *)(obj + 0x1C) = 0;
        MarkModelCells((u16)s0, ((u8 **)obj)[0x30 / 4], obj, 0);
    }
    if (queue != 0) {
        InsertSlotAtFront((rec[9] & 2) ? (void *)(host + 0x670) : (void *)queue, slot);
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
    n = *(s16 *)(*(u8 **)(*(u8 **)(obj + 0x228) + 4) + 0x5C);
    if (n > 0) {
        i = n - 1;
        for (;;) {
            s16 prev;

            CreateActorFromRecord(D_800D2AB4[0], obj, i);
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
int HandleAddEnergyMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F44)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    old = rec[0x13];
    rec[0x13] = old + msg[2];
    actor = *(FileSlot **)rec;
    if (rec[0x13] < 0x80) {
        return 3;
    }
    if (old < 0x80) {
        if (actor == NULL) {
            CreateActorFromRecord(D_800D2AB4[0], (u8 *)host, msg[1]);
            return 3;
        }
        actor->state = 0x1A;
    }
    return 3;
}

/* The opposite message: subtracts; a dead record that gets back to life (< 0x80) gets the state 0x19, or 0x23
 * when bit 2 of byte 9 is set. Always returns 3. */
// 0x800390B8
int HandleSubEnergyMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F50)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    old = rec[0x13];
    actor = *(FileSlot **)rec;
    rec[0x13] = old - msg[2];
    if (actor == NULL || rec[0x13] >= 0x80 || old < 0x80) {
        return 3;
    }
    actor->state = (rec[9] & 4) ? 0x23 : 0x19;
    return 3;
}

/* Message: sets the energy byte of record msg[1] to msg[2]: a record that dies (>= 0x80) gets state 0x1A (or is
 * cleared via CreateActorFromRecord when it has no actor), one that comes back to life gets 0x19 / 0x23 (bit 2 of byte 9).
 * Always returns 3. */
// 0x8003917C
int HandleSetEnergyMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F5C)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    old = rec[0x13];
    actor = *(FileSlot **)rec;
    rec[0x13] = msg[2];
    if (rec[0x13] >= 0x80) {
        if (old >= 0x80) {
            return 3;
        }
        if (actor == NULL) {
            CreateActorFromRecord(D_800D2AB4[0], (u8 *)host, msg[1]);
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
        actor->state = (rec[9] & 4) ? 0x23 : 0x19;
    }
    return 3;
}

/* 2 when the record does not exist, 3 when it exists and is dead (>= 0x80), else 2. */
// 0x80039270
int HandleQueryRecordMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);

    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F68)) {
        return 2;
    }
    if (HOST_REC(host, msg[1])[0x13] < 0x80) {
        return 2;
    }
    return 3;
}

/* Message: copies the three position words (0x14..0x1C) of the sender's object to the object of the actor of
 * record msg[1] of the host. Always returns 3. */
// 0x800392F8
int HandleCopyPositionMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u32 *actor;

    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F74)) {
        return 3;
    }
    actor = *(u32 **)HOST_REC(host, msg[1]);
    if (actor != NULL) {
        u32 *src = (u32 *)((u32 *)holder)[0x38 / 4];
        u32 *dst = (u32 *)actor[0x38 / 4];

        dst[0] = src[0x14 / 4];
        dst[1] = src[0x18 / 4];
        dst[2] = src[0x1C / 4];
    }
    return 3;
}

/* Condition message: asks something about record msg[1] depending on msg[2] (0 has an actor, 1 has none, 2 dead,
 * 3 alive, 4 actor busy, 5 actor not busy; others true); returns 3 when the condition holds, else 1. */
// 0x800393B4
int HandleRecordConditionMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u16 cond = 1;

    if ((u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F84)) {
        u8 *rec = HOST_REC(host, msg[1]);
        Fsm *actor = *(Fsm **)rec;

        switch (msg[2]) {
        case 0: cond = actor != NULL; break;
        case 1: cond = actor == NULL; break;
        case 2: cond = rec[0x13] >> 7; break;
        case 3: cond = rec[0x13] < 0x80; break;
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
int HandleHitActorMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    Fsm *actor;

    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80069E8C)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    actor = *(Fsm **)rec;
    if (actor == NULL || (u32)(actor->state - 0xF) < 0xA || rec[0x13] < 0x80) {
        return 3;
    }
    ReactToHit(actor, msg[3], msg[2]);
    return 3;
}

/* Message: starts the roll (state 0x1C -> 0x20, counter msg[2] * 2, flags msg[3]) or the stop of it (state 0x1D ->
 * 0x1C) of the actor of record msg[1] when its type byte (0xA) is 4. Returns 1 when the roll was started or the state
 * is not one of those handled, else 3. */
// 0x800395A0
int HandleRollActorMessage(const u8 *msg, void *holder)
{
    u32 *host;
    u8 *rec;
    Fsm *actor;
    u8 *obj;
    u32 *level;

    if (CurrentScene[0] == NULL) {
        return 3;
    }
    host = MSG_HOST(holder);
    level = (u32 *)CurrentScene[0]->field38;
    if (!(u16)IsRecordIndexInRange4(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80069E94)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    actor = *(Fsm **)rec;
    if (actor == NULL) {
        return 3;
    }
    obj = actor->obj;
    if (rec[0xA] != 4) {
        return 3;
    }
    switch (actor->state) {
    case 0x1C:
        *(u16 *)(obj + 0x3E) = msg[2] << 1;
        actor->state = 0x20;
        SetVehicleMode(obj);
        *(u16 *)(obj + 0x3C) = msg[3];
        PlayerRollState(actor);
        return 1;
    case 0x1D:
        actor->state = 0x1C;
        SetVehicleMode(NULL);
        SetCurrentCameraBlock((u32)CameraObjects[0]);
        GameStateFlags[0] |= 4;
        ResetCameraModes((u32)CameraObjects[0]);
        level[0x58 / 4] &= ~0x80u;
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
