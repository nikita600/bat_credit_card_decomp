/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800362A4-0x80037D74: hypothetical source file core/objmotion.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/objmotion.h"
#include "core/effectstates.h"
#include "core/mapquery.h"
#include "core/objreact.h"
#include "core/unpack.h"

GVAR(u16, EffectModeValue);

void PlayEffectSound14(void);

GVAR(u16, PadButtons, []);

GVAR(u32, ObjectQueue, []);

FileSlot *RewindListCursor(u32 cursor);                       /* (exe_small.c takes the cursor struct) */

void StartMusic(int mode, void *music);

void UpdateHelperObject(void);

void FreeHelperObject(void);

GVAR(u32, VisibleObjectList, []);

GVAR(u32, SteeringInputMask, []);

GVAR(u32, MarkedBitSet, []);

GVAR(u16, LastVerticalSpeed);

GVAR(u32, GameSlotList, []); GVAR(u32, ActorSlotList, []);

u16 TryIncrementEffectCounter(void);

GVAR(u32, GameSlotList, []);


GVAR(u16, ShotIntervalTable, []);

GVAR(u16, ProjectileSpawnFlags, []);

GVAR(u16, WaveAccum); GVAR(u16, WaveStep);

/* State function of the swinging object: state 3 picks 0x19/0x23 (alive) or the hit reaction (dead), 0x1A starts
 * the dead state 0x24 with a sound, 5/0xD/0xE are hit reactions (HitReactionState), 0x24 swings the angle with the
 * triangle wave WaveAccum/E80 (amplitude 0x96) and every few ticks throws a shot ahead of the object, 0x23 and
 * all other states play the idle sound (StopSourceSound) and, except the others, run StartObjectModelEffect. Returns 0. */

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

// 0x800362A4
int SwingingObjectState(Fsm *f)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    FsmParams *p = P32_GET(obj->params);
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
        obj->rotY = 0;
        PlaySoundAtPosition(&obj->x, 0x55);
        break;
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, obj, p);
        break;
    case 0x23:
        StopSourceSound(obj, -1);
        break;
    case 0x24: {
        u16 a0 = WaveStep;
        int hit = GlobalByteTable[VAR_FRAME_COUNTER] % ShotIntervalTable[GlobalByteTable[0x84]] == 0;
        s16 sum;
        u16 angle;

        WaveAccum += a0;
        sum = WaveAccum;
        if (sum >= 0x97) {
            WaveAccum = 0x96;
            WaveStep = -a0;
        } else if (sum < -0x96) {
            WaveAccum = -0x96;
            WaveStep = -a0;
        }
        angle = (obj->rotY + WaveAccum) & 0xFFF;
        obj->rotY = angle;
        if (hit) {
            s32 vec[3];
            int half;
            u16 saved;
            FileSlot *spawned;

            half = P32_GET(obj->model)->bound[2];
            half = (half + ((u16)half >> 15)) >> 1;
            half += 1;
            vec[0] = obj->x + ((half * SineTable[obj->rotY & 0xFFF]) >> 12);
            vec[2] = obj->z + ((half * SineTable[((s16)obj->rotY + 0x400) & 0xFFF]) >> 12);
            vec[1] = obj->y + 0x200;
            saved = ProjectileSpawnFlags[0];
            ProjectileSpawnFlags[0] = saved | 8;
            spawned = SpawnProjectile(obj, 0, vec, 0x1D);
            ProjectileSpawnFlags[0] = saved;
            if (spawned != NULL) {
                InsertSlotAtFront((void *)(uptr)(u32)GameSlotList[0], spawned);
                PlaySoundAtPosition(&obj->x, 0x54);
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
        StartObjectModelEffect(f, obj, obj, 0);
    }
    return 0;
}

/* Sets the wait time (0x40) of the machine from the parameter byte 0x13: 0x3C plus a random part below
 * (b13 * 60 - 128) / 3, nothing random for 0xFF. */
// 0x80036578
void SetRandomWaitTime(MapActor *o, FsmParams *p)
{
    int range = (p->b13 * 60 - 0x80) / 3;
    int extra = 0;

    if (p->b13 != 0xFF && (s16)range > 0) {
        extra = (u16)GetRandomNumber() % (u16)range;
    }
    o->f40 = 0x3C + extra;
}

/* State function of the big enemy (types 9/10/12): by the state 3 (alive/dead dispatch), 0x1A/0x24 (wait until the
 * player is close, then the attack 0x25), 0x25/0x26 (attack and effect, drop of the object), 0x27 (death
 * fade, spawns the drop), 5/0xD/0xE (hit reactions through HitReactionState). Returns 2 for an empty cell or a dead
 * type-0xC object, else 0. */
// 0x8003662C
int BigEnemyState(Fsm *f)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    FsmParams *p = P32_GET(obj->params);
    Actor *level = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    int big;
    int d;
    s32 tmp[3];

    if ((((u32 *)OverlayLoadArea)[obj->prevCell] & 0xF) == 0xF) {
        return 2;
    }
    big = (u8)(p->bA - 9) < 2;
    d = GetGroundDistanceShifted(obj, level);
    if (d < 0x5000) {
        d = GetGroundDistance(obj, level, tmp);
    }
    if (AreaVariant[0] != 2 && p->bA == 0xC && p->b13 != 0xFF) {
        return 2;
    }
    switch (f->state) {
    case 3:
        if (p->b13 < 0x80) {
            f->state = (p->b9 & 4) ? 0x23 : 0x19;
            goto done;
        }
        if (p->bA == 0xC) {
            goto big12;
        }
        f->state = 0x24;
        goto done;
    case 0x1A:
        if (p->bA == 0xC) {
            goto big12;
        }
        f->state = 0x24;
        /* fall through */
    case 0x24:
        if (d < p->b10 << 9) {
            obj->f40 = p->h1A * 20;
            f->state = 0x25;
            goto done;
        }
        goto done;
    case 0x25: {
        s16 *t = (s16 *)&obj->f40;

        if (*t > 0) {
            *t -= 1;
            if (*t > 0) {
                goto done;
            }
        }
        if (p->bA == 9) {
            obj->y -= 0x200;
            ReactToHit(f, 0xA, 0x29);
            goto done;
        }
        CreateEffectEmitter(obj, 0x16);
        *t = 0x78;
        f->state = 0x26;
        f->flags = (u8)f->flags | 0x4000;
        goto done;
    }
    case 0x26: {
        s16 *t = (s16 *)&obj->f40;

        if (*t > 0) {
            *t -= 1;
        }
        obj->y -= 1;
        if (*t <= 0) {
            BreakModelIntoDebris(obj, P32_GET(obj->model));
            return (s16)EffectDoneState(f);
        }
        if (d < 0x300 && !(level->def->activeMask & 1)) {
            level->stateFlags |= 0x200000;
            goto done;
        }
        goto done;
    }
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, obj, p);
        goto done;
    case 0x27: {
        s16 *t = (s16 *)&obj->f40;

        if (*t > 0) {
            *t -= 1;
            goto done;
        }
        if (TryIncrementEffectCounter() != 1) {
            *t = (u16)GetRandomNumber() % 40;
            goto done;
        }
        SetRandomWaitTime(obj, p);
        {
            s32 pos[3];
            FileSlot *spawned;

            pos[0] = obj->x;
            pos[1] = obj->y + 0x3200;
            pos[2] = obj->z;
            spawned = SpawnProjectile(obj, 0, pos, 0x21);
            if (spawned != NULL) {
                u16 *w = &P32_GET(((FxObj *)P32_GET(spawned->obj))->proj)->flags;

                if (p->b13 == 0xFF) {
                    *w |= 0x80;
                } else {
                    *w &= 0xFF7F;
                }
                InsertSlotAtFront((void *)(uptr)(u32)GameSlotList[0], spawned);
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
    SetRandomWaitTime(obj, p);
    f->state = 0x27;
done:
    if ((u16)big) {
        StartObjectModelEffect(f, obj, obj, 0);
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    u16 out[12];   /* a MoveOut block (0x18 bytes) that the move functions fill in */
    int ground = 0;
    u16 *speed = &obj->accY;
    u16 *timer = &obj->timer;

    if (f->state == 0xF) {
        *speed = 0xC0;
        f->state = 0x11;
        *timer = 6;
    } else if (f->state == 0x12) {
        f->state = obj->savedState;
        f->w08 = obj->w4C;
        obj->w4C = 0;
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    } else if (f->state != 0x11) {
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    }
    MoveActorWithCollision(f, obj, obj, out);
    if (P32_GET(obj->tile) != NULL) {
        ground = GetMessageVerticalOffset(P32_GET(obj->tile), obj->x, obj->z);
        if (!(ground < obj->y)) {
            out[0] = 2;
        }
    }
    obj->rotY = (obj->rotY + 0x5A) & 0xFFF;
    if (out[0] == 2) {
        *speed = 0;
        obj->y = ground;
        f->state = 0x12;
    } else {
        *speed -= 0x2A;
        if ((s16)*speed < -0x180) {
            *speed = -0x180;
        }
    }
    (*timer)--;
    if ((s16)*timer <= 0) {
        BreakModelIntoDebris(obj, P32_GET(obj->model));
        PlayEffectAtPosition(&obj->x, 0x41);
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    u16 out[12];   /* a MoveOut block (0x18 bytes) that the move functions fill in */
    u16 *timer = &obj->timer;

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
                f->state = obj->savedState;
                f->w08 = obj->w4C;
                obj->w4C = 0;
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    u16 *dir = &obj->rotY;
    s16 step = obj->f40;
    s32 limit[3];

    if (f->state == 0xF || f->state == 0x11) {
        if (f->state == 0xF) {
            int d = (s16)*dir;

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

            *dir = (*dir + obj->f40) & 0xFFF;
            diff = *dir - (s16)obj->timer;
            if (diff < 0) {
                diff = -diff;
            }
            absstep = step < 0 ? -step : step;
            if (!(absstep < diff)) {
                PlayObjectSoundByKind(obj, obj, 2);
                *dir = obj->timer;
                if ((f->flags & 0xFF00) == 0x1A00) {
                    f->state = 0x12;
                } else {
                    f->state = obj->savedState;
                    f->w08 = obj->w4C;
                    obj->w4C = 0;
                }
            }
        }
    } else if (f->state == 0x12) {
        limit[0] = 0x600;
        limit[1] = 0x600;
        limit[2] = 0x600;
        if (FindObjectNearPoint(obj, GameSlotQueue[0], limit) == 0 && FindObjectNearPoint(obj, ObjectQueue[0], limit) == 0) {
            f->state = obj->savedState;
            f->w08 = obj->w4C;
            obj->w4C = 0;
            f->flags = (u8)f->flags | 0x1900;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80036F70
int StartObjectMove(Fsm *f, const u16 *v, int timer)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);

    obj->timer = timer;
    obj->velX = v[0];
    obj->velY = v[1];
    obj->velZ = v[2];
    f->w08 = (u32)(uptr)TwoPhaseState;
    return (s16)TwoPhaseState(f);
}

/* Starts the rolling state: stores the wait time, turns the object's direction (halfword 0x12) by `turn`, sets
 * RollingObjectState as the state function and starts the sound; marks the slot as class 0x1A when the parameters name
 * a used effect. Returns the result of RollingObjectState. */
// 0x80036FCC
int StartRolling(Fsm *f, int turn, int wait)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    FsmParams *p = P32_GET(obj->params);

    obj->f40 = wait;
    obj->timer = (obj->rotY + turn) & 0xFFF;
    f->w08 = (u32)(uptr)RollingObjectState;
    PlayObjectSoundByKind(obj, obj, 0);
    if ((u16)IsKindInEffectRange(p->b8)) {
        f->flags = (u8)f->flags | 0x1A00;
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
        if (!(PadButtons[0] & PadPorts[0].maskB[BTN_CROSS])) {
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);

    PlayRollingSound();
    if (f->state == 0xF) {
        StartRolling(f, 0x1000, 0x14);
        f->w08 = next;
    } else if (f->state != 0x11) {
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    }
    obj->y = GetMessageVerticalOffset(P32_GET(obj->tile), obj->x, obj->z);
    RollingObjectState(f);
    return 0;
}

// 0x800372D0
int RollingFollowStateEntry(Fsm *f)
{
    return (s16)RollingFollowState(f, (u32)(uptr)RollingFollowStateEntry);
}

/* Rolling object that sinks 0x66 below its height and rises again: state 0xF stores the target (obj+0x3E) and
 * drops the object by 0x600; in 0x11 it rises by 0x11 per frame until the target is reached, then restores the
 * stored state. */
// 0x800372FC
int SinkAndRiseState(Fsm *f)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    s16 *target = (s16 *)&obj->timer;

    PlayRollingSound();
    if (f->state == 0xF) {
        s32 y = obj->y;

        *target = y - 0x66;
        f->state = 0x11;
        obj->y = y - 0x600;
    } else if (f->state == 0x11) {
        obj->y += 0x11;
        if (!(obj->y < *target)) {
            f->state = obj->savedState;
            f->w08 = obj->w4C;
            obj->w4C = 0;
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    u16 *speed = &obj->rotX;

    PlayRollingSound();
    if (f->state == 0xF) {
        f->state = 0x12;
        obj->timer = obj->y + 0x66;
    } else if (f->state == 0x12) {
        *speed -= 0xA;
        if (!((s16)obj->timer < obj->y)) {
            obj->y += 0x11;
        }
        if ((s16)*speed < -0x238) {
            f->state = obj->savedState;
            f->w08 = obj->w4C;
            obj->w4C = 0;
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
    EffectModeValue = a;
}

// 0x800376D0
u16 GetEffectMode(void)
{
    return EffectModeValue;
}

/* Main state function of the player's special moves (state 0xF starts, 0x11 runs, 0x12 waits for the end):
 * flagA = the move may be cancelled by the ground, flagB = the reverse variant. Returns 2 when the move has ended
 * (the machine is done), 0 otherwise. `next` is the state function to continue with (kept in word 8). */
// 0x800376DC
int SpecialMoveState(Fsm *f, u32 flagA, u32 flagB, u32 next)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    u16 *h1C = &obj->velZ;
    u16 *timer = &obj->timer;
    u16 a = flagA;
    u16 b = flagB;
    u16 out[12];   /* a MoveOut block (0x18 bytes) that the move functions fill in */
    int dy, limit;

    PlayRollingSound();
    if (f->state == 0x11) {
        goto run;
    }
    if (f->state == 0xF) {
        u16 *flags;
        Actor *scene;
        FileSlot *slot;

        f->w08 = next;
        if (b == 1) {
            SetEffectMode(0);
        }
        flags = &P32_GET(obj->mocap)->animId;
        *flags |= 0x100;
        flags = &P32_GET(obj->mocap)->animId;
        *flags &= 0xFDFF;
        scene = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
        scene->stateFlags &= 0xFFEFFFFF;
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
        obj->y = GetMessageVerticalOffset(P32_GET(obj->tile), obj->x, obj->z);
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
    LastVerticalSpeed = *h1C;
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
    if (P32_GET(obj->tile) != NULL) {
        obj->y = GetMessageVerticalOffset(P32_GET(obj->tile), obj->x, obj->z);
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
            Actor *dst;

            slot->state = 0x1B;
            dst = (Actor *)P32_GET(slot->request);
            dst->x = obj->x;
            dst->y = obj->y;
            (dst->z = obj->z);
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
    return (s16)SpecialMoveState(f, 1, 0, (u32)(uptr)SpecialMoveStateA);
}

// 0x80037B14
int SpecialMoveStateB(Fsm *f)
{
    return (s16)SpecialMoveState(f, 0, (MarkedBitSet[3] & 0x10) ? 0 : 1, (u32)(uptr)SpecialMoveStateB);
}

/* Wandering state function: random wait (0x46..0x85, either sign) in state 0xF, then in 0x15 (and 5/0xE) turns
 * the object by half the counter per frame while the counter runs to zero (random jitter below 0x100 when it
 * returns from the stack states 5/0xE), and restores the stored state when it reaches 0. Returns 0. */
// 0x80037B64
int WanderingState(Fsm *f)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    s16 *counter = (s16 *)&obj->timer;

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
    obj->rotY = (obj->rotY + (*counter / 2)) & 0xFFF;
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
    f->state = obj->savedState;
    f->w08 = obj->w4C;
    obj->w4C = 0;
call:
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}
