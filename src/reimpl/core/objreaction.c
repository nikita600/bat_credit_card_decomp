/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80037D74-0x80038A30: hypothetical source file core/objreaction.c (guess; extent and name are ours) - name is a guess */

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

extern u32 ScriptSlotList[];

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

void PlayEffectSound14(void);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */

extern u16 PadButtons[], D_80082B7E[];

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);

void SetEffectMode(int a);

void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */

void CreateMuzzleFlash(u32 *obj, int a);

void EndMuzzleFlash(u32 *obj);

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

FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);

extern u32 GameSlotList[];

int AngleToDirectionNumber(int angle);

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect { u16 x, y, w, h; } MapRect;

void SetDrawArea(void *p, Rect *r);                           /* PsyQ */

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
