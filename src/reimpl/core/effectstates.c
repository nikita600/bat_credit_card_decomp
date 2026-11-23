/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800357D8-0x800362A4: hypothetical source file core/effectstates.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "core/slots.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/effectstates.h"
#include "core/objreact.h"
#include "core/unpack.h"

#define FSM_RESTORE(f, obj)                                          \
    do {                                                             \
        (f)->state = (obj)->savedState;                                \
        (f)->callback = (f)->savedCallback;                  \
        (f)->savedCallback = NULL;                                                \
        StartObjectModelEffect((f), (obj), (obj), 0);                \
    } while (0)

GVAR(u32, MarkedBitSet, []);

// 0x800357D8
/* Calls the overlay for the attached effect if byte 0xC is a valid id, clears the first word of the parameters
 * and sets byte 0x13 to 0x7F. Returns 2. */
s32 EffectDoneState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;
    FsmParams *p = P32_GET(obj->params);

    if (p->bC != 0 && p->bC < 0x80) {
        StartObjectScript(obj, ScriptSlotList, p->bC);
    }
    p->w0 = 0;
    p->b13 = 0x7F;
    return 2;
}

// 0x80035844
/* Once the machine is in state 0xF, plays the effect of byte 0xC and marks it used (0xFF); then runs
 * CountdownState. */
int PlayStoredEffectState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;
    FsmParams *p = P32_GET(obj->params);

    if (f->state == 0xF && p->bC != 0 && p->bC < 0x80) {
        StartObjectScript(obj, ScriptSlotList, p->bC);
        p->bC = 0xFF;
    }
    return (s16)CountdownState(f, obj, p, obj, 5, 1);
}

// 0x800358F8
/* Breaks the object model into debris and finishes the effect. */
int ReleaseObjectEffectDoneState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    BreakModelIntoDebris(obj, P32_GET(obj->model));
    return (s16)EffectDoneState(f);
}

// 0x80035940
/* Clears the pending effect byte and runs the stored effect state. */
int ClearEffectByteState(Fsm *f)
{
    FsmParams *p = P32_GET(((MapActor *)f->obj)->params);

    p->bC = 0xFF;
    return (s16)PlayStoredEffectState(f);
}

// 0x80035974
/* The reaction handlers below play an effect for the object of the machine, hand the object to the overlay and
 * return the new state of the machine (func at 0x800357D8). */
int ReactionEffectState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    PlayEffectAtPosition(&obj->x, 0x41);
    BreakModelIntoDebris(obj, P32_GET(obj->model));
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x800359E4
/* Plays effect 0x17, breaks the model, and applies area damage before finishing. */
int PlayEffect17State(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    PlayEffectAtPosition(&obj->x, 0x17);
    BreakModelIntoDebris(obj, P32_GET(obj->model));
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x80035A54
/* Releases the object model as debris and finishes the effect. */
int ReleaseObjectState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    BreakModelIntoDebris(obj, P32_GET(obj->model));
    return (s16)EffectDoneState(f);
}

// 0x80035A9C
/* Plays effects 0x40 and 0x42 and applies area damage before finishing. */
int PlayEffects40And42State(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    BreakModelIntoDebris(obj, P32_GET(obj->model));
    PlayEffectAtPosition(&obj->x, 0x40);
    PlayEffectAtPosition(&obj->x, 0x42);
    ApplyAreaDamage(f, obj, 0xA00, 0x14, 0);
    return (s16)EffectDoneState(f);
}

// 0x80035B1C
/* Like PlayEffects40And42State, but hands the level (scene object) to the overlay together with a duration taken from the
 * level (half of byte 0x26 of its record at 0x64, or half of the halfword 0xF6 of the record behind word 0x4C), at
 * least 1. */
int ReactionLevelDurationState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;
    Actor *level = (Actor *)CurrentScene[0]->obj;
    FileSlot *who;
    u32 time;

    BreakModelIntoDebris(obj, P32_GET(obj->model));
    PlayEffectAtPosition(&obj->x, 0x40);
    PlayEffectAtPosition(&obj->x, 0x42);
    if (level->attacker == 0) {
        time = P32_GET(level->def)->b26 >> 1;
        who = CurrentScene[0];
    } else {
        time = ((HpObj *)((FileSlot *)(uptr)(u32)level->attacker)->obj)->hp >> 1;
        who = (FileSlot *)(uptr)level->attacker;
    }
    if (time == 0) {
        time = 1;
    }
    ApplyHit(who, f, time, 5);
    return (s16)EffectDoneState(f);
}

// 0x80035C04
/* Clears the pending effect byte, plays effect 0x41, and finishes after applying area damage. */
int PlayEffect41State(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    P32_GET(obj->params)->bC = 0xFF;
    BreakModelIntoDebris(obj, P32_GET(obj->model));
    PlayEffectAtPosition(&obj->x, 0x41);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x80035C84
int NoOpReturnZero(void)
{
    return 0;
}

// 0x80035C8C
/* When the object is within 0xA00 of the level's focus, asks the overlay for the effect (duration depends on the
 * pause bit of MarkedBitSet), then returns the machine to the state that the object stored. */
int NearFocusEffectState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;
    Actor *level = (Actor *)CurrentScene[0]->obj;

    if (GetGroundDistanceShifted(obj, level) < 0xA00) {
        if (!(MarkedBitSet[0] & 2)) {
            ApplyHit((void *)CurrentScene[0], NULL, 5, 0xC);
        } else {
            ApplyHit((void *)(uptr)(u32)level->attacker, NULL, 5, 5);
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

// 0x80035D80
/* Burst of effects around the object: the sound 0x1A and the effect 0x19 at the four sides (x +-0x400, z +-0x400). */
int EffectBurstState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    StopSourceSound(obj, -1);
    BreakModelIntoDebris(obj, P32_GET(obj->model));
    PlayEffectAtPosition(&obj->x, 0x40);
    PlayEffectAtPosition(&obj->x, 0x42);
    PlayEffectAtPosition(&obj->x, 0x1A);
    obj->x += 0x400;
    PlayEffectAtPosition(&obj->x, 0x19);
    obj->x -= 0x800;
    PlayEffectAtPosition(&obj->x, 0x19);
    obj->x += 0x400;
    (obj->z += 0x400);
    PlayEffectAtPosition(&obj->x, 0x19);
    (obj->z += -(0x800));
    PlayEffectAtPosition(&obj->x, 0x19);
    (obj->z += 0x400);
    return (s16)EffectDoneState(f);
}

// 0x80035E74
/* State 0xF: picks a random delay (0x14..0x53) and waits in state 0x11; when it has run down, plays the effect
 * and hands the object to the overlay. Otherwise just runs StartObjectModelEffect. */
int RandomDelayState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    if (f->state == 0xF) {
        obj->timer = (GetRandomNumber() & 0x3F) + 0x14;
        f->state = 0x11;
    } else if (f->state == 0x11) {
        obj->timer--;
        if ((s16)obj->timer <= 0) {
            BreakModelIntoDebris(obj, P32_GET(obj->model));
            PlayEffectAtPosition(&obj->x, 0x41);
            ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
            return (s16)EffectDoneState(f);
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80035F6C
/* State 0xF: sets the timer to 0x1000 and goes to 0x10; there it counts the timer down by 0x40, and when it is
 * used up clears bit 4 of byte 9 of the parameters and restores the stored state. */
int LongTimerState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;
    FsmParams *p = P32_GET(obj->params);

    if (f->state == 0xF) {
        obj->timer = 0x1000;
        f->state = 0x10;
    }
    if (f->state == 0x10) {
        obj->timer -= 0x40;
        if ((s16)obj->timer <= 0) {
            p->b9 &= 0xEF;
            f->state = obj->savedState;
            f->callback = f->savedCallback;
            f->savedCallback = NULL;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80036010
/* Countdown state of a reaction: state 0xF loads the timer (obj+0x3E) with `timer` and goes to 0x11; while the
 * timer runs it jitters the object by up to +-0x20 in x and z (the offset vector goes to StartObjectModelEffect). When it
 * runs out, `flag` set = hand obj2 to the overlay and run the state function, else restore the stored state. */
int CountdownState(Fsm *f, MapActor *obj, FsmParams *p, MapActor *obj2, u32 timer, u32 flag)
{
    s16 offset[3];

    offset[0] = 0;
    offset[1] = 0;
    offset[2] = 0;
    if (f->state == 0xF) {
        obj->timer = (u16)timer;
        f->state = 0x11;
    }
    if (f->state == 0x11) {
        obj->timer--;
        if ((s16)obj->timer > 0) {
            offset[0] = (GetRandomNumber() & 0x3F) - 0x20;
            offset[2] = (GetRandomNumber() & 0x3F) - 0x20;
        } else if ((u16)flag != 0) {
            BreakModelIntoDebris(obj2, P32_GET(obj->model));
            return (s16)EffectDoneState(f);
        } else {
            f->state = obj->savedState;
            f->callback = f->savedCallback;
            f->savedCallback = NULL;
        }
    }
    StartObjectModelEffect(f, obj, obj2, offset);
    return 0;
}

// 0x8003612C
/* Runs the object countdown with a duration of 15 ticks. */
int ShortCountdownState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;

    return (s16)CountdownState(f, obj, P32_GET(obj->params), obj, 0xF, 0);
}

// 0x80036164
/* Plays effect 0x12, applies area damage, and releases the object model. */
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
