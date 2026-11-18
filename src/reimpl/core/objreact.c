/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003513C-0x800357D8: hypothetical source file core/objreact.c (guess; extent and name are ours) - name is a guess */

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

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);

void SetEffectMode(int a);

void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */

void CreateMuzzleFlash(u32 *obj, int a);

void EndMuzzleFlash(u32 *obj);

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */

void ApplyRotMatrix(s16 *v, s32 *out);                  /* PsyQ: rotates the vector by the GTE rotation matrix */

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);

s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);

void DrawObjectShadow(u8 *who, u32 *shape);

s16 GetObjectFacingAngle(u8 *shape);                                /* overlay function, TODO: name */

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);

void LookupActorCell(Fsm *f, u8 *obj, const void *table);       /* overlay functions, TODO: names */

void RegisterActorInCell(u8 *obj, int a);

void SetupCameraFromActorAndJump(u32 a, u8 *obj, s16 *rot, s16 *pos);

void SetCurrentCameraBlock(u32 a);

void SetVehicleMode(u8 *obj);                                  /* overlay functions, TODO: names */

void ResetCameraModes(u32 a);

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */

u16 IsInMissionProgressWindow(u8 a, u8 b);

void SetupModelPlacement(int model, u8 *obj);

void MarkModelCells(int model, u8 *cell, u8 *obj, int a);

void InsertSlotAtFront(void *list, void *node);

u32 GetGroundDistance(u8 *obj, u8 *level, s32 *out);

FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);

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
