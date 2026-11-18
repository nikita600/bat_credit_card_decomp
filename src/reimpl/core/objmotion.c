/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800362A4-0x80037D74: hypothetical source file core/objmotion.c (guess; extent and name are ours) - name is a guess */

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
