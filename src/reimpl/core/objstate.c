/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003513C-0x80038A30: hypothetical source file core/objstate.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u16 D_80069E84;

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

extern u16 WorldObjectCount[];         /* [0]: number of map objects in use */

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

/* Fsm, FsmParams and StateStack are in game.h. */
extern u32 ReactionStateTable[];         /* per reaction: state to switch to, 0 = none */

extern u32 MarkedBitSet[];

extern u32 ScriptSlotList[];

void StartObjectScript(void *pos, u32 a, int b);              /* overlay function, TODO: name */

#define FSM_SWITCH(f, obj, s3, s2)                                   \
    do {                                                             \
        if ((obj)[0x4C / 4] == 0) {                                  \
            *(u16 *)((u8 *)(obj) + 0x50) = (s3);                     \
            (obj)[0x4C / 4] = (f)->w08;                              \
        }                                                            \
        (f)->state = 0xF;                                            \
        (f)->w08 = ReactionStateTable[s2];                                   \
    } while (0)

void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);

int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);

int ApproxDistance2D(int dx, int dz);

void PlaySoundAtSource(u32 *obj, int a, s16 *slot, int flag);

void StopSourceSoundInSlot(u32 *obj, int a, s16 *slot);

void BreakModelIntoDebris(u32 *obj, u32 a);                 /* overlay function, TODO: name */

extern u32 RenderCameraPosition[], RenderCameraPositionZ[];               /* position of the player */

void ApplyAreaDamage(Fsm *f, u32 *obj, int a, int b, int c);      /* overlay functions, TODO: names */

void ApplyHit(void *who, Fsm *f, int a, int b);

u32 GetGroundDistanceShifted(u32 *obj, u32 *level);                   /* overlay function, TODO: name */

void StopSourceSound(const void *pos, int sound);

#define FSM_RESTORE(f, obj)                                          \
    do {                                                             \
        (f)->state = *(u16 *)((u8 *)(obj) + 0x50);                   \
        (f)->w08 = (obj)[0x4C / 4];                                  \
        (obj)[0x4C / 4] = 0;                                         \
        StartObjectModelEffect((f), (obj), (obj), 0);                         \
    } while (0)

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);

void PlayEffectSound14(void);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */

extern u16 PadButtons[], D_80082B7E[];

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);

extern u32 ObjectQueue[];

FileSlot *RewindListCursor(u32 cursor);                       /* (exe_small.c takes the cursor struct) */

void StartMusic(int mode, void *music);

void SetEffectMode(int a);

void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */

void UpdateHelperObject(void);

void FreeHelperObject(void);

void CreateMuzzleFlash(u32 *obj, int a);

void EndMuzzleFlash(u32 *obj);

extern u32 VisibleObjectList[];

extern u32 SteeringInputMask[];

extern u32 D_800D29B4[];

extern u16 D_80069E82;

extern u32 GameSlotList[], D_800D2AB4[];

extern u32 D_80069E88;

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */

void ApplyRotMatrix(s16 *v, s32 *out);                  /* PsyQ: rotates the vector by the GTE rotation matrix */

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);

s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);

s16 GetAngleDifference(int from, int to);

void DrawObjectShadow(u8 *who, u32 *shape);

s16 GetObjectFacingAngle(u8 *shape);                                /* overlay function, TODO: name */

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);

void LookupActorCell(Fsm *f, u8 *obj, const void *table);       /* overlay functions, TODO: names */

void RegisterActorInCell(u8 *obj, int a);

void SetupCameraFromActorAndJump(u32 a, u8 *obj, s16 *rot, s16 *pos);

void SetCurrentCameraBlock(u32 a);

extern char D_80023EB4[], D_80023ED0[];

extern u32 SecondCameraObject[];

extern u16 D_80082B5E[];

#define PUSHW(f, v) (*(u32 *)&(f)->stack[(f)->sp++] = (u32)(v))

void SetVehicleMode(u8 *obj);                                  /* overlay functions, TODO: names */

void ResetCameraModes(u32 a);

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */

u16 IsInMissionProgressWindow(u8 a, u8 b);

void SetupModelPlacement(int model, u8 *obj);

void MarkModelCells(int model, u8 *cell, u8 *obj, int a);

void InsertSlotAtFront(void *list, void *node);

u32 GetGroundDistance(u8 *obj, u8 *level, s32 *out);

u16 TryIncrementEffectCounter(void);

FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);

extern u32 GameSlotList[];

extern u8 D_800D2924[], D_800D28B0[];

extern u16 D_80062914[];

extern u16 D_800D1A00[];

extern u16 D_80069E7E, D_80069E80;

int AngleToDirectionNumber(int angle);

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect { u16 x, y, w, h; } MapRect;

void SetDrawArea(void *p, Rect *r);                           /* PsyQ */

/* Plays the effect at the position, raised by 0x200. */
// 0x8003513C
int PlayEffectAtPosition(const s32 *pos, int a)
{
    s32 p[3];

    p[0] = pos[0];
    p[1] = pos[1] + 0x200;
    p[2] = pos[2];
    return CreateEffectEmitter(p, (u16)a);
}

/* Plays the sound that is stored in bits 2..5 of the first byte of the second object's record (+ 0x3E). */
// 0x80035184
void PlayObjectRecordSound(const s32 *pos, const void *obj)
{
    const u8 *rec = (const u8 *)((const u32 *)obj)[0x38 / 4];

    if (rec != NULL) {
        PlaySoundAtPosition(pos, ((rec[0] >> 2) & 0xF) + 0x3E);
    }
}

/* One step of the reaction state machine: pops the last two states, handles the damage that the first one
 * carries (limit from the parameter block, lower energy), plays the effect and switches to the reaction state
 * of the table. Returns 1 when it switched. */
// 0x800351C4
int HitReactionState(Fsm *f, void *pos, u32 *obj, FsmParams *p)
{
    u32 a1, s3, lim, s0;
    u32 s2;

    f->sp--;
    a1 = f->stack[f->sp].value;
    f->sp--;
    s3 = f->stack[f->sp].value;
    if (s3 == 0x19 || s3 == 0x23) {
        f->state = s3;
        return 0;
    }
    s0 = 0;
    if (f->state == 0xD) {
        s0 = 3;
    } else {
        u32 amount;

        lim = ((p->b9 & 0x20) || (MarkedBitSet[0] & 2)) ? p->h16 : p->h18;
        amount = (u16)a1;
        if (amount < (lim >> 1)) {
            if (!(p->b9 & 0x10)) {
                s0 = p->bD;
            }
        } else if ((int)amount < (int)(lim * 3) / 4) {
            if (!(p->b9 & 0x10)) {
                s0 = p->bE;
            }
        } else {
            s0 = p->bF;
        }
        if (s0 & 0x40) {
            if (p->h16 < a1) {
                p->h16 = 0;
            } else {
                p->h16 = p->h16 - a1;
            }
        }
        if (p->b9 & 0x80) {
            u8 c = p->bC;

            if (c != 0 && c < 0x80) {
                StartObjectScript(pos, ScriptSlotList[0], c);
            }
        }
    }
    if (s0 & 0x80) {
        PlayObjectRecordSound((const s32 *)pos, obj);
    }
    s2 = s0 & 0x3F;
    if (s2 == 0) {
        f->state = s3;
        return 0;
    }
    if (ReactionStateTable[s2] == 0) {
        return 0;
    }
    FSM_SWITCH(f, obj, s3, s2);
    return 1;
}

/* Reaction of the actor of the state machine to a hit of strength `amount` with the flags `flags`. */
// 0x80035430
void ReactToHit(Fsm *f, u32 amount, u32 flags)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];
    u32 s2;

    if (f->state == 0x19 || f->state == 0x23 || (u32)(f->state - 0xF) < 5) {
        return;
    }
    if ((u16)amount != 0) {
        if (p->h16 < (u16)amount) {
            p->h16 = 0;
        } else {
            p->h16 = p->h16 - amount;
        }
    }
    s2 = flags & 0x3F;
    if (flags & 0x80) {
        PlayObjectRecordSound((s32 *)obj, obj);
    }
    if (ReactionStateTable[s2] != 0) {
        FSM_SWITCH(f, obj, f->state, s2);
    }
}

/* Applies the offsets `y1` / `y2` to the object's height word, plays the effect for each (unless its id is -1),
 * and returns the machine to the state that the object stored (clearing the stored one). Returns 0. */
// 0x80035534
int ApplyHeightOffsetEffects(Fsm *f, int y1, int id1, int y2, int id2)
{
    u32 *obj = (u32 *)f->obj;

    if ((s16)id1 != -1) {
        obj[1] += (s16)y1;
        PlayEffectAtPosition((s32 *)obj, (u16)id1);
        obj[1] -= (s16)y1;
    }
    if ((s16)id2 != -1) {
        obj[1] += (s16)y2;
        PlayEffectAtPosition((s32 *)obj, (u16)id2);
        obj[1] -= (s16)y2;
    }
    f->state = *(u16 *)((u8 *)obj + 0x50);
    f->w08 = obj[0x4C / 4];
    obj[0x4C / 4] = 0;
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Walks the machine of a moving object: reacts to the distance to the player (RenderCameraPosition/F0) with the
 * states 3, 0x19..0x1B, 0x22 and 0x23, plays the sound effects. Returns 2 when the object's cell is empty. */
// 0x80035654
int MovingObjectProximityState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    int e = p->bA == 0xB;
    int dist = ApproxDistance2D(RenderCameraPosition[0] - ((u32 *)obj)[0], RenderCameraPositionZ[0] - ((u32 *)obj)[2]);

    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    switch (f->state) {
    case 0x03:
        *(s16 *)(obj + 0x3E) = -1;
        f->state = p->b13 < 0x80 ? 0x22 : 0x1A;
        break;
    case 0x1A:
        if (dist < 0x2C00) {
            PlaySoundAtSource((u32 *)obj, p->h1A, (s16 *)(obj + 0x3E), e);
            f->state = 0x1B;
        }
        break;
    case 0x19:
    case 0x23:
        StopSourceSoundInSlot((u32 *)obj, -1, (s16 *)(obj + 0x3E));
        f->state = 0x22;
        break;
    case 0x22:
        if (p->b13 >= 0x80) {
            f->state = 0x1A;
        }
        break;
    case 0x1B:
        if (dist > 0x2C00) {
            StopSourceSoundInSlot((u32 *)obj, -1, (s16 *)(obj + 0x3E));
            f->state = 0x1A;
        }
        break;
    default:
        break;
    }
    return 0;
}

/* Calls the overlay for the attached effect if byte 0xC is a valid id, clears the first word of the parameters
 * and sets byte 0x13 to 0x7F. Returns 2. */
// 0x800357D8
s32 EffectDoneState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];

    if (p->bC != 0 && p->bC < 0x80) {
        StartObjectScript(obj, ScriptSlotList[0], p->bC);
    }
    p->w0 = 0;
    p->b13 = 0x7F;
    return 2;
}

/* Once the machine is in state 0xF, plays the effect of byte 0xC and marks it used (0xFF); then runs
 * CountdownState. */
// 0x80035844
int PlayStoredEffectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];

    if (f->state == 0xF && p->bC != 0 && p->bC < 0x80) {
        StartObjectScript(obj, ScriptSlotList[0], p->bC);
        p->bC = 0xFF;
    }
    return (s16)CountdownState(f, obj, p, obj, 5, 1);
}

// 0x800358F8
int ReleaseObjectEffectDoneState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    return (s16)EffectDoneState(f);
}

// 0x80035940
int ClearEffectByteState(Fsm *f)
{
    FsmParams *p = (FsmParams *)((u32 *)f->obj)[0x34 / 4];

    p->bC = 0xFF;
    return (s16)PlayStoredEffectState(f);
}

/* The reaction handlers below play an effect for the object of the machine, hand the object to the overlay and
 * return the new state of the machine (func at 0x800357D8). */
// 0x80035974
int ReactionEffectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    PlayEffectAtPosition((s32 *)obj, 0x41);
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x800359E4
int PlayEffect17State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    PlayEffectAtPosition((s32 *)obj, 0x17);
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x80035A54
int ReleaseObjectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    return (s16)EffectDoneState(f);
}

// 0x80035A9C
int PlayEffects40And42State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x40);
    PlayEffectAtPosition((s32 *)obj, 0x42);
    ApplyAreaDamage(f, obj, 0xA00, 0x14, 0);
    return (s16)EffectDoneState(f);
}

/* Like PlayEffects40And42State, but hands the level (scene object) to the overlay together with a duration taken from the
 * level (half of byte 0x26 of its record at 0x64, or half of the halfword 0xF6 of the record behind word 0x4C), at
 * least 1. */
// 0x80035B1C
int ReactionLevelDurationState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u32 *level = (u32 *)CurrentScene[0]->field38;
    u32 who;
    u32 time;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x40);
    PlayEffectAtPosition((s32 *)obj, 0x42);
    if (level[0x4C / 4] == 0) {
        time = *(u8 *)(level[0x64 / 4] + 0x26) >> 1;
        who = (u32)CurrentScene[0];
    } else {
        time = *(u16 *)(((u32 *)level[0x4C / 4])[0x38 / 4] + 0xF6) >> 1;
        who = level[0x4C / 4];
    }
    if (time == 0) {
        time = 1;
    }
    ApplyHit((void *)who, f, time, 5);
    return (s16)EffectDoneState(f);
}

// 0x80035C04
int PlayEffect41State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    ((FsmParams *)obj[0x34 / 4])->bC = 0xFF;
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x41);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x80035C84
int NoOpReturnZero(void)
{
    return 0;
}

/* When the object is within 0xA00 of the level's focus, asks the overlay for the effect (duration depends on the
 * pause bit of MarkedBitSet), then returns the machine to the state that the object stored. */
// 0x80035C8C
int NearFocusEffectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u32 *level = (u32 *)CurrentScene[0]->field38;

    if (GetGroundDistanceShifted(obj, level) < 0xA00) {
        if (!(MarkedBitSet[0] & 2)) {
            ApplyHit((void *)CurrentScene[0], NULL, 5, 0xC);
        } else {
            ApplyHit((void *)level[0x4C / 4], NULL, 5, 5);
        }
    }
    FSM_RESTORE(f, obj);
    return 0;
}

// 0x80035D5C
s16 EffectDoneStateThunk(Fsm *f)
{
    return EffectDoneState(f);
}

/* Burst of effects around the object: the sound 0x1A and the effect 0x19 at the four sides (x +-0x400, z +-0x400). */
// 0x80035D80
int EffectBurstState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    StopSourceSound(obj, -1);
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x40);
    PlayEffectAtPosition((s32 *)obj, 0x42);
    PlayEffectAtPosition((s32 *)obj, 0x1A);
    obj[0] += 0x400;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[0] -= 0x800;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[0] += 0x400;
    obj[2] += 0x400;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[2] -= 0x800;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[2] += 0x400;
    return (s16)EffectDoneState(f);
}

/* State 0xF: picks a random delay (0x14..0x53) and waits in state 0x11; when it has run down, plays the effect
 * and hands the object to the overlay. Otherwise just runs StartObjectModelEffect. */
// 0x80035E74
int RandomDelayState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    s16 *timer = (s16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        *timer = (GetRandomNumber() & 0x3F) + 0x14;
        f->state = 0x11;
    } else if (f->state == 0x11) {
        (*(u16 *)timer)--;
        if (*timer <= 0) {
            BreakModelIntoDebris(obj, obj[0x38 / 4]);
            PlayEffectAtPosition((s32 *)obj, 0x41);
            ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
            return (s16)EffectDoneState(f);
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* State 0xF: sets the timer to 0x1000 and goes to 0x10; there it counts the timer down by 0x40, and when it is
 * used up clears bit 4 of byte 9 of the parameters and restores the stored state. */
// 0x80035F6C
int LongTimerState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];
    s16 *timer = (s16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        *timer = 0x1000;
        f->state = 0x10;
    }
    if (f->state == 0x10) {
        *(u16 *)timer -= 0x40;
        if (*timer <= 0) {
            p->b9 &= 0xEF;
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Countdown state of a reaction: state 0xF loads the timer (obj+0x3E) with `timer` and goes to 0x11; while the
 * timer runs it jitters the object by up to +-0x20 in x and z (the offset vector goes to StartObjectModelEffect). When it
 * runs out, `flag` set = hand obj2 to the overlay and run the state function, else restore the stored state. */
// 0x80036010
int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag)
{
    s16 offset[3];
    u16 *t = (u16 *)((u8 *)obj + 0x3E);

    offset[0] = 0;
    offset[1] = 0;
    offset[2] = 0;
    if (f->state == 0xF) {
        *t = (u16)timer;
        f->state = 0x11;
    }
    if (f->state == 0x11) {
        (*t)--;
        if ((s16)*t > 0) {
            offset[0] = (GetRandomNumber() & 0x3F) - 0x20;
            offset[2] = (GetRandomNumber() & 0x3F) - 0x20;
        } else if ((u16)flag != 0) {
            BreakModelIntoDebris(obj2, obj[0x38 / 4]);
            return (s16)EffectDoneState(f);
        } else {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj2, offset);
    return 0;
}

// 0x8003612C
int ShortCountdownState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    return (s16)CountdownState(f, obj, (FsmParams *)obj[0x34 / 4], obj, 0xF, 0);
}

// 0x80036164
int PlayEffect12State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    ApplyHeightOffsetEffects(f, 0, 0x12, 0, -1);
    ApplyAreaDamage(f, obj, 0xA00, 0x14, 0);
    return (s16)ReleaseObjectEffectDoneState(f);
}

// 0x800361D4
int PlayEffect13State(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0, 0x13, 0, -1);
}

// 0x80036208
int PlayEffect11State(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0, 0x11, 0x300, 4);
}

// 0x8003623C
int PlayEffect5State(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0, 5, 0, -1);
}

// 0x80036270
int PlayEffect4CState(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0x300, 0x4C, 0, -1);
}

/* State function of the swinging object: state 3 picks 0x19/0x23 (alive) or the hit reaction (dead), 0x1A starts
 * the dead state 0x24 with a sound, 5/0xD/0xE are hit reactions (HitReactionState), 0x24 swings the angle with the
 * triangle wave D_80069E7E/E80 (amplitude 0x96) and every few ticks throws a shot ahead of the object, 0x23 and
 * all other states play the idle sound (StopSourceSound) and, except the others, run StartObjectModelEffect. Returns 0. */
// 0x800362A4
int SwingingObjectState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    int run = 1;

    if ((u32)(f->state - 3) >= 0x22) {
        goto idle;
    }
    switch (f->state) {
    case 3:
        if (p->b13 >= 0x80) {
            goto dead;
        }
        f->state = (p->b9 & 4) ? 0x23 : 0x19;
        break;
    case 0x1A:
    dead:
        f->state = 0x24;
        *(u16 *)(obj + 0x12) = 0;
        PlaySoundAtPosition((const s32 *)obj, 0x55);
        break;
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, (u32 *)obj, p);
        break;
    case 0x23:
        StopSourceSound(obj, -1);
        break;
    case 0x24: {
        u16 a0 = D_80069E80;
        int hit = D_800D28B0[0] % D_80062914[D_800D2924[0]] == 0;
        s16 sum;
        u16 angle;

        D_80069E7E += a0;
        sum = D_80069E7E;
        if (sum >= 0x97) {
            D_80069E7E = 0x96;
            D_80069E80 = -a0;
        } else if (sum < -0x96) {
            D_80069E7E = -0x96;
            D_80069E80 = -a0;
        }
        angle = (*(u16 *)(obj + 0x12) + D_80069E7E) & 0xFFF;
        *(u16 *)(obj + 0x12) = angle;
        if (hit) {
            s32 vec[3];
            int half;
            u16 saved;
            FileSlot *spawned;

            half = *(s16 *)(((u32 *)obj)[0x38 / 4] + 0x20);
            half = (half + ((u16)half >> 15)) >> 1;
            half += 1;
            vec[0] = ((s32 *)obj)[0] + ((half * SineTable[*(u16 *)(obj + 0x12) & 0xFFF]) >> 12);
            vec[2] = ((s32 *)obj)[2] + ((half * SineTable[(*(s16 *)(obj + 0x12) + 0x400) & 0xFFF]) >> 12);
            vec[1] = ((s32 *)obj)[1] + 0x200;
            saved = D_800D1A00[0];
            D_800D1A00[0] = saved | 8;
            spawned = SpawnProjectile(obj, 0, vec, 0x1D);
            D_800D1A00[0] = saved;
            if (spawned != NULL) {
                InsertSlotAtFront((void *)GameSlotList[0], spawned);
                PlaySoundAtPosition((const s32 *)obj, 0x54);
            }
        }
        break;
    }
    default:
        goto idle;
    }
    goto tail;
idle:
    run = 0;
    StopSourceSound(obj, -1);
tail:
    if (run) {
        StartObjectModelEffect(f, (u32 *)obj, (u32 *)obj, 0);
    }
    return 0;
}

/* Sets the wait time (0x40) of the machine from the parameter byte 0x13: 0x3C plus a random part below
 * (b13 * 60 - 128) / 3, nothing random for 0xFF. */
// 0x80036578
void SetRandomWaitTime(Fsm *f, FsmParams *p)
{
    int range = (p->b13 * 60 - 0x80) / 3;
    int extra = 0;

    if (p->b13 != 0xFF && (s16)range > 0) {
        extra = (u16)GetRandomNumber() % (u16)range;
    }
    *(u16 *)((u8 *)f + 0x40) = 0x3C + extra;
}

/* State function of the big enemy (types 9/10/12): by the state 3 (alive/dead dispatch), 0x1A/0x24 (wait until the
 * player is close, then the attack 0x25), 0x25/0x26 (attack and effect, drop of the object), 0x27 (death
 * fade, spawns the drop), 5/0xD/0xE (hit reactions through HitReactionState). Returns 2 for an empty cell or a dead
 * type-0xC object, else 0. */
// 0x8003662C
int BigEnemyState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    u8 *level = (u8 *)CurrentScene[0]->field38;
    int big;
    int d;
    s32 tmp[3];

    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    big = (u8)(((u8 *)p)[0xA] - 9) < 2;
    d = GetGroundDistanceShifted((u32 *)obj, (u32 *)level);
    if (d < 0x5000) {
        d = GetGroundDistance(obj, level, tmp);
    }
    if (AreaVariant[0] != 2 && ((u8 *)p)[0xA] == 0xC && p->b13 != 0xFF) {
        return 2;
    }
    switch (f->state) {
    case 3:
        if (p->b13 < 0x80) {
            f->state = (p->b9 & 4) ? 0x23 : 0x19;
            goto done;
        }
        if (((u8 *)p)[0xA] == 0xC) {
            goto big12;
        }
        f->state = 0x24;
        goto done;
    case 0x1A:
        if (((u8 *)p)[0xA] == 0xC) {
            goto big12;
        }
        f->state = 0x24;
        /* fall through */
    case 0x24:
        if (d < ((u8 *)p)[0x10] << 9) {
            *(s16 *)(obj + 0x40) = p->h1A * 20;
            f->state = 0x25;
            goto done;
        }
        goto done;
    case 0x25: {
        s16 *t = (s16 *)(obj + 0x40);

        if (*t > 0) {
            *t -= 1;
            if (*t > 0) {
                goto done;
            }
        }
        if (((u8 *)p)[0xA] == 9) {
            ((s32 *)obj)[1] -= 0x200;
            ReactToHit(f, 0xA, 0x29);
            goto done;
        }
        CreateEffectEmitter(obj, 0x16);
        *t = 0x78;
        f->state = 0x26;
        ((FileSlot *)f)->flags = (u8)((FileSlot *)f)->flags | 0x4000;
        goto done;
    }
    case 0x26: {
        s16 *t = (s16 *)(obj + 0x40);

        if (*t > 0) {
            *t -= 1;
        }
        ((s32 *)obj)[1] -= 1;
        if (*t <= 0) {
            BreakModelIntoDebris((u32 *)obj, ((u32 *)obj)[0x38 / 4]);
            return (s16)EffectDoneState(f);
        }
        if (d < 0x300 && !(*(u32 *)(((u32 *)level)[0x64 / 4] + 0x30) & 1)) {
            ((u32 *)level)[0x58 / 4] |= 0x200000;
            goto done;
        }
        goto done;
    }
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, (u32 *)obj, p);
        goto done;
    case 0x27: {
        s16 *t = (s16 *)(obj + 0x40);

        if (*t > 0) {
            *t -= 1;
            goto done;
        }
        if (TryIncrementEffectCounter() != 1) {
            *t = (u16)GetRandomNumber() % 40;
            goto done;
        }
        SetRandomWaitTime((Fsm *)obj, p);
        {
            s32 pos[3];
            FileSlot *spawned;

            pos[0] = ((s32 *)obj)[0];
            pos[1] = ((s32 *)obj)[1] + 0x3200;
            pos[2] = ((s32 *)obj)[2];
            spawned = SpawnProjectile(obj, 0, pos, 0x21);
            if (spawned != NULL) {
                u16 *w = (u16 *)(((u32 *)spawned->request)[0x44 / 4] + 0xC);

                if (p->b13 == 0xFF) {
                    *w |= 0x80;
                } else {
                    *w &= 0xFF7F;
                }
                InsertSlotAtFront((void *)GameSlotList[0], spawned);
            }
            if (p->b13 != 0xFF) {
                goto done;
            }
            return 2;
        }
    }
    case 0x23:
        goto done;
    default:
        big = 0;
        goto done;
    }
big12:
    SetRandomWaitTime((Fsm *)obj, p);
    f->state = 0x27;
done:
    if ((u16)big) {
        StartObjectModelEffect(f, (u32 *)obj, (u32 *)obj, 0);
    }
    return 0;
}

// 0x80036A68
int PlayEffect1BState(Fsm *f)
{
    ApplyHeightOffsetEffects(f, 0, 0x1B, 0, -1);
    return (s16)ReleaseObjectEffectDoneState(f);
}

/* Falling object: state 0xF starts the fall (vertical speed word 0x22 = 0xC0, 6 frames); each frame the overlay
 * reports in `out` whether it hit something; the object turns by 0x5A, and when it reaches the ground (height of
 * the cell not below it) or the overlay says 2, it stops and goes to state 0x12; otherwise the speed decreases
 * (limit -0x180) and a counter runs out into an effect. State 0x12 restores the stored state. */
// 0x80036AB4
int FallingObjectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 out[2];
    int ground = 0;
    u16 *speed = (u16 *)((u8 *)obj + 0x22);
    u16 *timer = (u16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        *speed = 0xC0;
        f->state = 0x11;
        *timer = 6;
    } else if (f->state == 0x12) {
        f->state = *(u16 *)((u8 *)obj + 0x50);
        f->w08 = obj[0x4C / 4];
        obj[0x4C / 4] = 0;
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    } else if (f->state != 0x11) {
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    }
    MoveActorWithCollision(f, obj, obj, out);
    if (obj[0x30 / 4] != 0) {
        ground = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
        if (!(ground < (s32)obj[1])) {
            out[0] = 2;
        }
    }
    *(u16 *)((u8 *)obj + 0x12) = (*(u16 *)((u8 *)obj + 0x12) + 0x5A) & 0xFFF;
    if (out[0] == 2) {
        *speed = 0;
        obj[1] = ground;
        f->state = 0x12;
    } else {
        *speed -= 0x2A;
        if ((s16)*speed < -0x180) {
            *speed = -0x180;
        }
    }
    (*timer)--;
    if ((s16)*timer <= 0) {
        BreakModelIntoDebris(obj, obj[0x38 / 4]);
        PlayEffectAtPosition((s32 *)obj, 0x41);
        return (s16)EffectDoneState(f);
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Two-phase state function: state 0xF starts the sounds and goes to 0x11; in 0x11 asks the overlay (which fills
 * `out`) and, while it reports nothing, counts the timer (obj+0x3E) down; when it has run out restores the stored
 * state and plays the last sound. Then runs StartObjectModelEffect. Returns 0. */
// 0x80036C64
int TwoPhaseState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 out[2];
    u16 *timer = (u16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        f->state = 0x11;
        PlayObjectSoundByKind(obj, obj, 0);
        PlayObjectSoundByKind(obj, obj, 1);
    }
    if (f->state == 0x11) {
        MoveActorWithoutCollision(f, obj, obj, out);
        if (out[0] == 0) {
            (*timer)--;
            if ((s16)*timer <= 0) {
                f->state = *(u16 *)((u8 *)obj + 0x50);
                f->w08 = obj[0x4C / 4];
                obj[0x4C / 4] = 0;
                PlayObjectSoundByKind(obj, obj, 2);
            }
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Rolling object: state 0xF picks the turn direction from the sign of the wait value (+-4) and starts the
 * sounds; state 0x11 turns the object by obj+0x40 per frame until it points at the target direction (obj+0x3E),
 * then goes to 0x12 for class 0x1A slots or restores the stored state; state 0x12 asks the overlay twice with a
 * limit of 0x600 and restores the state (class 0x19) when neither finds anything. Returns 0. */
// 0x80036D68
int RollingObjectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 *dir = (u16 *)((u8 *)obj + 0x12);
    s16 step = *(s16 *)((u8 *)obj + 0x40);
    s32 limit[3];

    if (f->state == 0xF || f->state == 0x11) {
        if (f->state == 0xF) {
            int d = *(s16 *)dir;

            f->state = 0x11;
            if (step != 0) {
                d += step > 0 ? 4 : -4;
            }
            *dir = d;
            *dir &= 0xFFF;
            PlayObjectSoundByKind(obj, obj, 0);
            PlayObjectSoundByKind(obj, obj, 1);
        }
        {
            int diff, absstep;

            *dir = (*dir + *(u16 *)((u8 *)obj + 0x40)) & 0xFFF;
            diff = *dir - *(s16 *)((u8 *)obj + 0x3E);
            if (diff < 0) {
                diff = -diff;
            }
            absstep = step < 0 ? -step : step;
            if (!(absstep < diff)) {
                PlayObjectSoundByKind(obj, obj, 2);
                *dir = *(u16 *)((u8 *)obj + 0x3E);
                if ((((FileSlot *)f)->flags & 0xFF00) == 0x1A00) {
                    f->state = 0x12;
                } else {
                    f->state = *(u16 *)((u8 *)obj + 0x50);
                    f->w08 = obj[0x4C / 4];
                    obj[0x4C / 4] = 0;
                }
            }
        }
    } else if (f->state == 0x12) {
        limit[0] = 0x600;
        limit[1] = 0x600;
        limit[2] = 0x600;
        if (FindObjectNearPoint(obj, GameSlotQueue[0], limit) == 0 && FindObjectNearPoint(obj, ObjectQueue[0], limit) == 0) {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
            ((FileSlot *)f)->flags = (u8)((FileSlot *)f)->flags | 0x1900;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80036F70
int StartObjectMove(Fsm *f, const u16 *v, int timer)
{
    u8 *obj = f->obj;

    *(u16 *)(obj + 0x3E) = timer;
    *(u16 *)(obj + 0x18) = v[0];
    *(u16 *)(obj + 0x1A) = v[1];
    *(u16 *)(obj + 0x1C) = v[2];
    f->w08 = (u32)TwoPhaseState;
    return (s16)TwoPhaseState(f);
}

/* Starts the rolling state: stores the wait time, turns the object's direction (halfword 0x12) by `turn`, sets
 * RollingObjectState as the state function and starts the sound; marks the slot as class 0x1A when the parameters name
 * a used effect. Returns the result of RollingObjectState. */
// 0x80036FCC
int StartRolling(Fsm *f, int turn, int wait)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];

    *(u16 *)(obj + 0x40) = wait;
    *(u16 *)(obj + 0x3E) = (*(u16 *)(obj + 0x12) + turn) & 0xFFF;
    f->w08 = (u32)RollingObjectState;
    PlayObjectSoundByKind(obj, obj, 0);
    if ((u16)IsKindInEffectRange(p->b8)) {
        ((FileSlot *)f)->flags = (u8)((FileSlot *)f)->flags | 0x1A00;
    }
    return (s16)RollingObjectState(f);
}

// 0x80037068
int StartRollQuarterBackSlow(Fsm *f)
{
    return (s16)StartRolling(f, -0x400, -0x3C);
}

/* Start of a turn by the angle over the given time. */
// 0x80037090
int StartTurnOverTime(Fsm *f)
{
    return (s16)StartRolling(f, 0x400, 0x3C);
}

// 0x800370B8
int StartRollQuarterBackFast(Fsm *f)
{
    return (s16)StartRolling(f, -0x400, -0x12);
}

// 0x800370E0
int StartRollQuarterFast(Fsm *f)
{
    return (s16)StartRolling(f, 0x400, 0x12);
}

// 0x80037108
int StartRollHalfFast(Fsm *f)
{
    return (s16)StartRolling(f, 0x800, 0x12);
}

// 0x80037130
int StartRollHalfSlow(Fsm *f)
{
    return (s16)StartRolling(f, 0x800, 0x3C);
}

// 0x80037158
int StartRollHalfBackFast(Fsm *f)
{
    return (s16)StartRolling(f, -0x800, -0x12);
}

// 0x80037180
int StartRollHalfBackSlow(Fsm *f)
{
    return (s16)StartRolling(f, -0x800, -0x3C);
}

// 0x800371A8
void PlayRollingSound(void)
{
    u8 scene = CurrentLevelNumber[0];

    if (scene == 2 || scene == 9) {
        if (!(PadButtons[0] & D_80082B7E[0])) {
            PlayEffectSound14();
            ChangeSpawnKindWithFade(0);
        }
    }
}

/* State function of a rolling object: runs PlayRollingSound, in state 0xF starts StartRolling and remembers `next`
 * as the pending argument, in 0xF/0x11 follows the ground (height word) and runs RollingObjectState; in other states
 * only StartObjectModelEffect. Returns 0. */
// 0x80037210
int RollingFollowState(Fsm *f, u32 next)
{
    u32 *obj = (u32 *)f->obj;

    PlayRollingSound();
    if (f->state == 0xF) {
        StartRolling(f, 0x1000, 0x14);
        f->w08 = next;
    } else if (f->state != 0x11) {
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    }
    obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
    RollingObjectState(f);
    return 0;
}

// 0x800372D0
int RollingFollowStateEntry(Fsm *f)
{
    return (s16)RollingFollowState(f, (u32)RollingFollowStateEntry);
}

/* Rolling object that sinks 0x66 below its height and rises again: state 0xF stores the target (obj+0x3E) and
 * drops the object by 0x600; in 0x11 it rises by 0x11 per frame until the target is reached, then restores the
 * stored state. */
// 0x800372FC
int SinkAndRiseState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    s16 *target = (s16 *)((u8 *)obj + 0x3E);

    PlayRollingSound();
    if (f->state == 0xF) {
        s32 y = obj[1];

        *target = y - 0x66;
        f->state = 0x11;
        obj[1] = y - 0x600;
    } else if (f->state == 0x11) {
        obj[1] += 0x11;
        if (!((s32)obj[1] < *target)) {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* The opposite: state 0xF goes to 0x12 with the target 0x66 above; in 0x12 the speed (halfword 0x10) drops by 10 and the
 * object rises 0x11 while it is below the target; below -0x238 the stored state is restored. */
// 0x800373D4
int RiseAndSinkState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 *speed = (u16 *)((u8 *)obj + 0x10);

    PlayRollingSound();
    if (f->state == 0xF) {
        f->state = 0x12;
        *(u16 *)((u8 *)obj + 0x3E) = obj[1] + 0x66;
    } else if (f->state == 0x12) {
        *speed -= 0xA;
        if (!(*(s16 *)((u8 *)obj + 0x3E) < (s32)obj[1])) {
            obj[1] += 0x11;
        }
        if ((s16)*speed < -0x238) {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Start of a move by (x, y, z) over `timer` frames. */
// 0x800374C0
int StartMoveBy(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = -16;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x800374F8
int StartMovePlusZ(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = 16;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x80037530
int StartMovePlusX(Fsm *f)
{
    u16 v[3];

    v[0] = 16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x80037568
int StartMoveMinusX(Fsm *f)
{
    u16 v[3];

    v[0] = -16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x800375A0
int StartMoveMinusZ(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = -16;
    return (s16)StartObjectMove(f, v, 0x40);
}

// 0x800375D8
int StartMovePlusZSecond(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = 16;
    return (s16)StartObjectMove(f, v, 0x40);
}

// 0x80037610
int StartMovePlusXSecond(Fsm *f)
{
    u16 v[3];

    v[0] = 16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x40);
}

// 0x80037648
int StartMoveMinusXSecond(Fsm *f)
{
    u16 v[3];

    v[0] = -16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x40);
}

/* Whether the mode bits EffectModeBits allow the effect: 0 = never, 2 = unless the area variant is 2, else always. */
// 0x80037680
int IsEffectEnabledByMode(void)
{
    u32 mode = EffectModeBits[0] & 3;

    if (mode == 0) {
        return 0;
    }
    if (mode == 2) {
        return AreaVariant[0] != 2;
    }
    return 1;
}

// 0x800376C4
void SetEffectMode(int a)
{
    D_80069E84 = a;
}

// 0x800376D0
u16 GetEffectMode(void)
{
    return D_80069E84;
}

/* Main state function of the player's special moves (state 0xF starts, 0x11 runs, 0x12 waits for the end):
 * flagA = the move may be cancelled by the ground, flagB = the reverse variant. Returns 2 when the move has ended
 * (the machine is done), 0 otherwise. `next` is the state function to continue with (kept in word 8). */
// 0x800376DC
int SpecialMoveState(Fsm *f, u32 flagA, u32 flagB, u32 next)
{
    u32 *obj = (u32 *)f->obj;
    u16 *h1C = (u16 *)((u8 *)obj + 0x1C);
    u16 *timer = (u16 *)((u8 *)obj + 0x3E);
    u16 a = flagA;
    u16 b = flagB;
    u16 out[2];
    int dy, limit;

    PlayRollingSound();
    if (f->state == 0x11) {
        goto run;
    }
    if (f->state == 0xF) {
        u16 *flags;
        u32 *scene;
        FileSlot *slot;

        f->w08 = next;
        if (b == 1) {
            SetEffectMode(0);
        }
        flags = (u16 *)(obj[0x38 / 4] + 2);
        *flags |= 0x100;
        flags = (u16 *)(obj[0x38 / 4] + 2);
        *flags &= 0xFDFF;
        scene = (u32 *)CurrentScene[0]->field38;
        scene[0x58 / 4] &= 0xFFEFFFFF;
        if ((u16)IsEffectEnabledByMode() == 1) {
            ReplaceHelperObject(obj);
        }
        if ((EffectModeBits[0] & 3) != 0 && a != 0) {
            *timer = 0x28;
            f->state = 0x12;
            goto call;
        }
        slot = RewindListCursor(VisibleObjectList[0]);
        if (slot != NULL) {
            slot->state = 0x1F;
        }
        goto begin;
    } else if (f->state == 0x12) {
        obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
        if ((u16)IsEffectEnabledByMode() == 1) {
            UpdateHelperObject();
        }
        (*timer)--;
        if ((s16)*timer > 0) {
            goto call;
        }
        goto begin;
    } else {
        goto call;
    }

begin:
    CreateMuzzleFlash(obj, 1);
    *timer = 0x3C;
    f->state = 0x11;
    {
        int mode = EffectModeBits[0] & 3;

        StartMusic(mode == 1 ? 2 : mode == 2 ? 1 : 0, SteeringInputMask);
    }
run:
    dy = 0x12;
    limit = 0x199;
    SteeringInputMask[0] = 4;
    if (b != 0) {
        dy = -0x12;
    }
    if (a == 0 && b == 0) {
        limit = 0x200;
    }
    *h1C += dy;
    if ((s16)*h1C > limit) {
        *h1C = limit;
    } else if ((s16)*h1C < -limit) {
        *h1C = -limit;
    }
    D_80069E82 = *h1C;
    MoveActorWithoutCollision(f, obj, obj, out);
    if ((u16)IsEffectEnabledByMode() == 1) {
        UpdateHelperObject();
    }
    if ((s16)*timer > 0) {
        (*timer)--;
    }
    if (a == 0 && (s16)*timer <= 0) {
        goto finish;
    }
    if (obj[0x30 / 4] != 0) {
        obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
        goto call;
    }
finish:
    EndMuzzleFlash(obj);
    if ((u16)IsEffectEnabledByMode() == 1) {
        FreeHelperObject();
    }
    if (a != 0) {
        ChangeSpawnKindWithFade(0);
    } else if (b == 0) {
        FileSlot *slot = RewindListCursor(VisibleObjectList[0]);

        if (slot != NULL) {
            u32 *dst;

            slot->state = 0x1B;
            dst = (u32 *)slot->request;
            dst[0] = obj[0];
            dst[1] = obj[1];
            dst[2] = obj[2];
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 2;
call:
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80037AE4
int SpecialMoveStateA(Fsm *f)
{
    return (s16)SpecialMoveState(f, 1, 0, (u32)SpecialMoveStateA);
}

// 0x80037B14
int SpecialMoveStateB(Fsm *f)
{
    return (s16)SpecialMoveState(f, 0, (D_800D29B4[0] & 0x10) ? 0 : 1, (u32)SpecialMoveStateB);
}

/* Wandering state function: random wait (0x46..0x85, either sign) in state 0xF, then in 0x15 (and 5/0xE) turns
 * the object by half the counter per frame while the counter runs to zero (random jitter below 0x100 when it
 * returns from the stack states 5/0xE), and restores the stored state when it reaches 0. Returns 0. */
// 0x80037B64
int WanderingState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    s16 *counter = (s16 *)((u8 *)obj + 0x3E);

    switch (f->state) {
    case 0xE:
    case 5:
        goto pop;
    case 0xF: {
        u32 r = GetRandomNumber();
        s16 v = (r & 0x3F) + 0x46;

        *counter = v;
        if (r & 1) {
            *counter = -v;
        }
        f->state = 0x15;
        goto turn;
    }
    case 0x15:
        goto turn;
    default:
        goto call;
    }
pop:
    f->sp -= 2;
    f->state = f->stack[f->sp].value;
    {
        int t = *counter;

        if ((t < 0 ? -t : t) < 0x100) {
            u32 r = GetRandomNumber();

            t = *counter;
            if (t == 0) {
                *counter = 0;
            } else if (t > 0) {
                *counter = t + (r & 0xF);
            } else {
                *counter = t - (r & 0xF);
            }
        }
    }
turn:
    *(u16 *)((u8 *)obj + 0x12) = (*(u16 *)((u8 *)obj + 0x12) + (*counter / 2)) & 0xFFF;
    if (*counter != 0) {
        if (*counter < 0) {
            (*counter)++;
            if (*counter > 0) {
                *counter = 0;
            }
        } else {
            (*counter)--;
            if (*counter < 0) {
                *counter = 0;
            }
        }
        if (*counter != 0) {
            goto call;
        }
    }
    f->state = *(u16 *)((u8 *)obj + 0x50);
    f->w08 = obj[0x4C / 4];
    obj[0x4C / 4] = 0;
call:
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Reaction of a standing object: depending on the state (3, 5, 0xD, 0xE, 0x19, 0x1A, 0x23) goes on to
 * the state function HitReactionState or to the states 0x19/0x1A/0x1B/0x23 by the energy byte (0x13, >= 0x80 = dead)
 * and the parameter bit 2 of byte 9; keeps the object on the ground when `ground` is set. Returns 2 for an empty
 * cell, 0 otherwise. */
// 0x80037D74
int StandingReactionState(Fsm *f, u32 ground, u32 unused)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];
    u16 run = 1;

    if ((((u32 *)OverlayLoadArea)[*(s16 *)((u8 *)obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    switch (f->state) {
    case 3:
        if (p->b13 < 0x80) {
            run = 0;
            f->state = (p->b9 & 4) ? 0x23 : 0x19;
            ground = 0;
        } else {
            f->state = 0x1B;
        }
        break;
    case 0x19:
        run = 0;
        /* fall through */
    case 0x23:
        ground = 0;
        if (p->b13 >= 0x80) {
            f->state = 0x1B;
        }
        break;
    case 0x1A:
        f->state = 0x1B;
        break;
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, obj, p);
        break;
    default:
        break;
    }
    if ((u16)ground != 0 && obj[0x30 / 4] != 0) {
        obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
    }
    if (run) {
        StartObjectModelEffect(f, obj, obj, 0);
    }
    return 0;
}

// 0x80037EEC
int StandingReactionStateA(Fsm *f)
{
    return (s16)StandingReactionState(f, 0, 0);
}

// 0x80037F14
int StandingReactionStateB(Fsm *f)
{
    return (s16)StandingReactionState(f, 1, 0);
}

// 0x80037F3C
int StandingReactionStateC(Fsm *f)
{
    return (s16)StandingReactionState(f, 1, 1);
}

/* The player's roll/dodge: state 3 starts (state 0x1C); 0x20 saves the position, angles and the "keep" byte of the
 * level on the stack and goes to 0x1E; 0x1E moves the object with the speed of the parameters while a counter
 * runs (and leaves to 0x22 when it ends); 0x22 restores everything from the stack and goes to 0x1D. Returns 2 for an
 * empty cell, 0 otherwise. */
// 0x80037F64
int PlayerRollState(Fsm *f)
{
    u8 *lvl;
    u8 *obj;
    FsmParams *p;
    int first = 1;
    int s6;
    s16 *timer;
    u16 *flags3C;

    if (CurrentScene[0] == NULL) {
        return 0;
    }
    lvl = (u8 *)CurrentScene[0]->field38;
    obj = f->obj;
    p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    s6 = p->bD * 2;
    timer = (s16 *)(obj + 0x3E);
    flags3C = (u16 *)(obj + 0x3C);
    switch (f->state) {
    case 3:
        f->state = 0x1C;
        return 0;
    case 0x20:
        *(u16 *)timer += s6 + 1;
        PUSHW(f, *(s16 *)(obj + 0x40));
        PUSHW(f, *(s16 *)(obj + 0x12));
        PUSHW(f, ((u32 *)obj)[2]);
        PUSHW(f, ((u32 *)obj)[1]);
        PUSHW(f, ((u32 *)obj)[0]);
        if (((u32 *)lvl)[0x30 / 4] != 0) {
            PUSHW(f, *(u8 *)((u32 *)lvl)[0x30 / 4]);
        } else {
            PUSHW(f, 0xFF);
        }
        if (!(*flags3C & 1)) {
            ((u32 *)lvl)[0x58 / 4] |= 0x80;
        }
        f->state = 0x1E;
        first = 0;
        goto run;
    case 0x1E:
    run:
        if (first && !(*flags3C & 2) && !(PadButtons[0] & D_80082B5E[0])) {
            PlayEffectSound14();
            *timer = 1;
        }
        if (*timer > 0) {
            (*timer)--;
            if (*timer > 0) {
                goto move;
            }
        }
        if (*flags3C & 4) {
            u32 top;

            f->sp--;
            top = *(u8 *)&f->stack[f->sp].value;
            if (((u32 *)lvl)[0x30 / 4] != 0 && top == *(u8 *)((u32 *)lvl)[0x30 / 4]) {
                *timer = 1;
            }
            PUSHW(f, top);
        }
        if (*timer <= 0) {
            f->state = 0x22;
        }
    move:
        if (s6 < *timer) {
            s16 delta[3];

            *(u16 *)(obj + 0x40) = (*(u16 *)(obj + 0x40) - (s8)p->b14) & 0xFFF;
            *(u16 *)(obj + 0x12) = (*(u16 *)(obj + 0x12) - (s8)p->bB) & 0xFFF;
            RotateVectorByAngles(obj + 0x10, (const s16 *)(obj + 0x18), delta);
            ((s32 *)obj)[0] += delta[0];
            ((s32 *)obj)[1] += delta[1];
            ((s32 *)obj)[2] += delta[2];
        } else if (*flags3C & 8) {
            ((u32 *)lvl)[0x58 / 4] &= ~0x80u;
        }
        {
            s16 rot[3];
            s16 pos[3];

            LookupActorCell(f, obj, D_80023EB4);
            RegisterActorInCell(obj, 0);
            pos[0] = 0;
            pos[1] = 0;
            pos[2] = p->bC << 8;
            rot[0] = *(u16 *)(obj + 0x40);
            rot[1] = 0;
            rot[2] = 0;
            SetupCameraFromActorAndJump(SecondCameraObject[0], obj, rot, pos);
            SetCurrentCameraBlock(SecondCameraObject[0]);
        }
        if (!(*flags3C & 0x10)) {
            GameStateFlags[0] &= ~4u;
        }
        return 0;
    case 0x22:
        f->sp -= 2;
        ((u32 *)obj)[0] = *(u32 *)&f->stack[f->sp];
        f->sp--;
        ((u32 *)obj)[1] = *(u32 *)&f->stack[f->sp];
        f->sp--;
        ((u32 *)obj)[2] = *(u32 *)&f->stack[f->sp];
        f->sp--;
        *(u16 *)(obj + 0x12) = *(u32 *)&f->stack[f->sp];
        f->sp--;
        *(u16 *)(obj + 0x40) = *(u32 *)&f->stack[f->sp];
        LookupActorCell(f, obj, D_80023ED0);
        RegisterActorInCell(obj, 0);
        f->state = 0x1D;
        return 0;
    default:
        return 0;
    }
}

// 0x800384BC
int HitReactionEntryState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];

    if (f->state == 5) {
        if ((u16)HitReactionState(f, obj, obj, p) != 0) {
            p->b13 = 0x7F;
            *(u16 *)((u8 *)obj + 0x50) = 0x19;
        }
    }
    return (s16)StandingReactionStateA(f);
}

/* State 0x1C (hit by the player's attack): returns to the saved state, and when the player (the level object)
 * is in front of the actor within the reach (0x400, 0x240 for effect 0x66; the angle differences must be below
 * 0x200 / 0xAA) plays the effect, lowers the energy and kills the actor (state 0x19/0x23 when the energy falls
 * under 0x80). Then runs StandingReactionStateA. Returns 2 for an empty cell. */
// 0x8003853C
int HitByPlayerAttackState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];

    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    if (f->state == 0x1C) {
        f->sp--;
        f->state = f->stack[f->sp].value;
        if (p->h1A != 0 && p->h1A != 0xFF && CurrentScene[0] != NULL) {
            u8 *lvl = (u8 *)CurrentScene[0]->field38;
            s32 reach = ApproxDistanceXZ((const Vec3 *)lvl, (const Vec3 *)obj);
            s32 dir = GetDirectionAngleXZ((const Vec3 *)lvl, (const Vec3 *)obj);
            int ahead = (s16)(dir + 0x800);
            int dBack;
            int dFront;
            int limit, maxReach, quiet;

            if (GetAngleDifference(*(u16 *)(obj + 0x12) & 0xFFF, ahead) < 0) {
                dBack = -GetAngleDifference(*(u16 *)(obj + 0x12) & 0xFFF, ahead);
            } else {
                dBack = GetAngleDifference(*(u16 *)(obj + 0x12) & 0xFFF, ahead);
            }
            if (GetAngleDifference(*(s16 *)(lvl + 0x12), (s16)dir) < 0) {
                dFront = -GetAngleDifference(*(s16 *)(lvl + 0x12), (s16)dir);
            } else {
                dFront = GetAngleDifference(*(s16 *)(lvl + 0x12), (s16)dir);
            }
            if (p->b8 == 0x66) {
                maxReach = 0x240;
                limit = 0xAA;
                quiet = 1;
            } else {
                maxReach = 0x400;
                limit = 0x200;
                quiet = 0;
            }
            if ((s16)dFront < limit && (s16)dBack < limit && reach < maxReach) {
                StartObjectScript(obj, ScriptSlotList[0], p->h1A);
                if (!quiet) {
                    PlaySoundAtPosition((const s32 *)obj, 4);
                }
                if (p->b13 != 0xFF) {
                    p->b13 = p->b13 - 1;
                }
                if (p->b13 < 0x80) {
                    f->state = (p->b9 & 4) ? 0x23 : 0x19;
                }
            }
        }
    }
    return (s16)StandingReactionStateA(f);
}

/* Puts every slot of class 0x300 of the queue whose object's effect byte is 0x66/0x67 and which is dead (byte 0x13
 * >= 0x80) into state 0x1C, keeping the old state on its stack. */
// 0x800387B8
void SetDeadSlotsToHitState(SlotQueue *q)
{
    FileSlot *node = q->head;

    q->cur = node;
    while (node != NULL) {
        if ((node->flags & 0xFF00) == 0x300) {
            FsmParams *p = (FsmParams *)((u32 *)node->request)[0x34 / 4];

            if ((u8)(p->b8 - 0x66) < 2 && p->b13 >= 0x80 && node->state != 0x1C) {
                Fsm *m = (Fsm *)node;

                *(u32 *)&m->stack[m->sp] = m->state;
                m->sp++;
                node->state = 0x1C;
            }
        }
        if (q->cur != NULL) {
            q->cur = q->cur->next;
        }
        node = q->cur;
    }
}

// 0x80038888
void SetAllObjectsDeadHitState(void)
{
    u16 i;

    for (i = 0; i < WorldObjectCount[0]; i++) {
        SetDeadSlotsToHitState((SlotQueue *)MAP_OBJ(i)->req670);
    }
    SetDeadSlotsToHitState((SlotQueue *)GameSlotList[0]);
    SetDeadSlotsToHitState((SlotQueue *)D_800D2AB4[0]);
}

/* Empty debug function of the original: the arguments are not used, only two countdown loops of the original
 * remain (they delay by a few iterations). */
// 0x80038930
void EmptyDebugFunc(int a0, int a1, int a2, int a3, int a4)
{
    volatile int n;

    n = a4;
    while ((s16)n > 0) {
        n--;
    }
    n = a3;
    while ((s16)n > 0) {
        n--;
    }
}

// 0x80038974
void CallEmptyDebugFunc(u8 *obj, int a1)
{
    u8 *rec = *(u8 **)(*(u8 **)(obj + 0x228) + 4);

    D_80069E88 = 0;
    EmptyDebugFunc(a1, *(s32 *)(obj + 0x248), *(s32 *)(obj + 0x24C), *(u16 *)(rec + 0x5A), *(u16 *)(rec + 0x5C));
}

// 0x800389C4
void SetDebugObject(u8 *who, int a1)
{
    if (who != NULL) {
        D_80069E88 = (u32)who;
    } else {
        who = (u8 *)D_80069E88;
    }
    if (who != NULL) {
        u8 *rec = *(u8 **)(who + 4);
        u8 *base = rec + *(u32 *)rec;

        EmptyDebugFunc(a1, (s32)(base + *(u32 *)(rec + 0x28)), (s32)(base + *(u32 *)(rec + 0x2C)), *(u16 *)(rec + 0x5A), *(u16 *)(rec + 0x5C));
    }
}
