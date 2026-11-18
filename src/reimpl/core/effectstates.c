/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800357D8-0x800362A4: hypothetical source file core/effectstates.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/effectstates.h"
#include "core/objreact.h"
#include "core/unpack.h"

extern u32 MarkedBitSet[];

extern u32 ScriptSlotList[];

#define FSM_RESTORE(f, obj)                                          \
    do {                                                             \
        (f)->state = *(u16 *)((u8 *)(obj) + 0x50);                   \
        (f)->w08 = (obj)[0x4C / 4];                                  \
        (obj)[0x4C / 4] = 0;                                         \
        StartObjectModelEffect((f), (obj), (obj), 0);                         \
    } while (0)

/* Calls the overlay for the attached effect if byte 0xC is a valid id, clears the first word of the parameters
 * and sets byte 0x13 to 0x7F. Returns 2. */

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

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
