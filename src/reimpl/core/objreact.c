/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003513C-0x800357D8: hypothetical source file core/objreact.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "core/slots.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/objreact.h"
#include "core/effects.h"
#include "core/actorrec.h"

#define FSM_SWITCH(f, obj, s3, s2)                                   \
    do {                                                             \
        if (SAVED_CALLBACK(f) == NULL) {                                       \
            (obj)->savedState = (s3);                                       \
            SAVED_CALLBACK(f) = (f)->callback;                                   \
        }                                                            \
        (f)->state = 0xF;                                            \
        (f)->callback = ReactionCallback(s2);                           \
    } while (0)

/* Fsm, FsmParams and StateStack are in game.h. */

GVAR(u32, MarkedBitSet, []);

GVAR(u32, RenderCameraPosition, []);

int ApproxDistance2D(int dx, int dz);

#ifdef BAT_ORIGINAL_LAYOUT
#define ReactionCallback(index) (ReactionStateTable[index])
#else
/* The six-bit index can also select the start of the following table in the game file. */
static FileSlotFn ReactionCallback(u32 index)
{
    const u32 count = sizeof(ReactionStateTable) / sizeof(ReactionStateTable[0]);

    return index < count ? ReactionStateTable[index] : RecordStateFunctions[index - count];
}
#endif

// 0x8003513C
/* Plays the effect at the position, raised by 0x200. */
int PlayEffectAtPosition(const s32 *pos, int a)
{
    s32 p[3];

    p[0] = pos[0];
    p[1] = pos[1] + 0x200;
    p[2] = pos[2];
    return CreateEffectEmitter(p, (u16)a);
}

// 0x80035184
/* Plays the sound that is stored in bits 2..5 of the first byte of the second object's record (+ 0x3E). */
void PlayObjectRecordSound(const s32 *pos, const MapActor *obj)
{
    const ModelEntry *rec = obj->model;

    if (rec != NULL) {
        PlaySoundAtPosition(pos, ((rec->flags >> 2) & 0xF) + 0x3E);
    }
}

// 0x800351C4
/* One step of the reaction state machine: pops the last two states, handles the damage that the first one
 * carries (limit from the parameter block, lower energy), plays the effect and switches to the reaction state
 * of the table. Returns 1 when it switched. */
int HitReactionState(Fsm *f, void *pos, MapActor *obj, FsmParams *p)
{
    u32 a1;
    u32 s3;
    u32 lim;
    u32 s0;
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
                StartObjectScript(pos, ScriptSlotList, c);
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
    if (ReactionCallback(s2) == NULL) {
        return 0;
    }
    FSM_SWITCH(f, obj, s3, s2);
    return 1;
}

// 0x80035430
/* Reaction of the actor of the state machine to a hit of strength `amount` with the flags `flags`. */
void ReactToHit(Fsm *f, u32 amount, u32 flags)
{
    MapActor *obj = (MapActor *)f->obj;
    FsmParams *p = obj->params;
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
        PlayObjectRecordSound(&obj->x, obj);
    }
    if (ReactionCallback(s2) != NULL) {
        FSM_SWITCH(f, obj, f->state, s2);
    }
}

// 0x80035534
/* Applies the offsets `y1` / `y2` to the object's height word, plays the effect for each (unless its id is -1),
 * and returns the machine to the state that the object stored (clearing the stored one). Returns 0. */
int ApplyHeightOffsetEffects(Fsm *f, int y1, int id1, int y2, int id2)
{
    MapActor *obj = (MapActor *)f->obj;

    if ((s16)id1 != -1) {
        obj->y += (s16)y1;
        PlayEffectAtPosition(&obj->x, (u16)id1);
        obj->y -= (s16)y1;
    }
    if ((s16)id2 != -1) {
        obj->y += (s16)y2;
        PlayEffectAtPosition(&obj->x, (u16)id2);
        obj->y -= (s16)y2;
    }
    f->state = obj->savedState;
    f->callback = SAVED_CALLBACK(f);
    SAVED_CALLBACK(f) = NULL;
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80035654
/* Walks the machine of a moving object: reacts to the distance to the player (RenderCameraPosition/F0) with the
 * states 3, 0x19..0x1B, 0x22 and 0x23, plays the sound effects. Returns 2 when the object's cell is empty. */
int MovingObjectProximityState(Fsm *f)
{
    MapActor *obj = (MapActor *)f->obj;
    FsmParams *p = obj->params;
    int e = p->bA == 0xB;
    int dist = ApproxDistance2D(RenderCameraPosition[0] - obj->x, RenderCameraPositionZ[0] - obj->z);

    if ((((u32 *)OverlayLoadArea)[obj->prevCell] & 0xF) == 0xF) {
        return 2;
    }
    switch (f->state) {
    case 0x03:
        obj->timer = -1;
        f->state = p->b13 < 0x80 ? 0x22 : 0x1A;
        break;
    case 0x1A:
        if (dist < 0x2C00) {
            PlaySoundAtSource(obj, p->h1A, (s16 *)&obj->timer, e);
            f->state = 0x1B;
        }
        break;
    case 0x19:
    case 0x23:
        StopSourceSoundInSlot(obj, -1, (s16 *)&obj->timer);
        f->state = 0x22;
        break;
    case 0x22:
        if (p->b13 >= 0x80) {
            f->state = 0x1A;
        }
        break;
    case 0x1B:
        if (dist > 0x2C00) {
            StopSourceSoundInSlot(obj, -1, (s16 *)&obj->timer);
            f->state = 0x1A;
        }
        break;
    default:
        break;
    }
    return 0;
}
