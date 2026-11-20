/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80037D74-0x80038A30: hypothetical source file core/objreaction.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/objreaction.h"
#include "core/mapquery.h"
#include "core/objreact.h"

GVAR(u16, WorldObjectCount, []);         /* [0]: number of map objects in use */

GVAR(u32, ScriptSlotList, []);

void PlayEffectSound14(void);

GVAR(u16, PadButtons, []);

GVAR(u32, GameSlotList, []); GVAR(u32, ActorSlotList, []);

GVAR(u32, DebugObjectUnit);

s16 GetAngleDifference(int from, int to);

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

GVAR(char, RemoteCameraDisplayName, []); GVAR(char, RemoteCameraEndName, []);

GVAR(u32, SecondCameraObject, []);


#define PUSHW(f, v) (*(u32 *)&(f)->stack[(f)->sp++] = (u32)(v))

GVAR(u32, GameSlotList, []);

/* Reaction of a standing object: depending on the state (3, 5, 0xD, 0xE, 0x19, 0x1A, 0x23) goes on to
 * the state function HitReactionState or to the states 0x19/0x1A/0x1B/0x23 by the energy byte (0x13, >= 0x80 = dead)
 * and the parameter bit 2 of byte 9; keeps the object on the ground when `ground` is set. Returns 2 for an empty
 * cell, 0 otherwise. */

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

// 0x80037D74
int StandingReactionState(Fsm *f, u32 ground, u32 unused)
{
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    FsmParams *p = P32_GET(obj->params);
    u16 run = 1;

    if ((((u32 *)OverlayLoadArea)[obj->prevCell] & 0xF) == 0xF) {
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
    if ((u16)ground != 0 && P32_GET(obj->tile) != 0) {
        obj->y = GetMessageVerticalOffset(P32_GET(obj->tile), obj->x, obj->z);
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
    Actor *lvl;
    MapActor *obj;
    FsmParams *p;
    int first = 1;
    int s6;
    s16 *timer;
    u16 *flags3C;

    if (P32_GET(CurrentScene[0]) == NULL) {
        return 0;
    }
    lvl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    obj = (MapActor *)P32_GET(f->obj);
    p = P32_GET(obj->params);
    if ((((u32 *)OverlayLoadArea)[obj->prevCell] & 0xF) == 0xF) {
        return 2;
    }
    s6 = p->bD * 2;
    timer = (s16 *)&obj->timer;
    flags3C = &obj->flags;
    switch (f->state) {
    case 3:
        f->state = 0x1C;
        return 0;
    case 0x20:
        *(u16 *)timer += s6 + 1;
        PUSHW(f, (s16)obj->f40);
        PUSHW(f, (s16)obj->rotY);
        PUSHW(f, obj->z);
        PUSHW(f, obj->y);
        PUSHW(f, obj->x);
        if (P32_GET(lvl->tile) != NULL) {
            PUSHW(f, P32_GET(lvl->tile)->b0);
        } else {
            PUSHW(f, 0xFF);
        }
        if (!(*flags3C & 1)) {
            lvl->stateFlags |= 0x80;
        }
        f->state = 0x1E;
        first = 0;
        goto run;
    case 0x1E:
    run:
        if (first && !(*flags3C & 2) && !(PadButtons[0] & PadPorts[0].maskA[BTN_CROSS])) {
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
            if (P32_GET(lvl->tile) != NULL && top == P32_GET(lvl->tile)->b0) {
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

            obj->f40 = (obj->f40 - (s8)p->b14) & 0xFFF;
            obj->rotY = (obj->rotY - (s8)p->bB) & 0xFFF;
            RotateVectorByAngles(&obj->rotX, (const s16 *)&obj->velX, delta);
            obj->x += delta[0];
            obj->y += delta[1];
            (obj->z += delta[2]);
        } else if (*flags3C & 8) {
            lvl->stateFlags &= ~0x80u;
        }
        {
            s16 rot[3];
            s16 pos[3];

            LookupActorCell(f, obj, RemoteCameraDisplayName);
            RegisterActorInCell(obj, 0);
            pos[0] = 0;
            pos[1] = 0;
            pos[2] = p->bC << 8;
            rot[0] = obj->f40;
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
        obj->x = *(u32 *)&f->stack[f->sp];
        f->sp--;
        obj->y = *(u32 *)&f->stack[f->sp];
        f->sp--;
        (obj->z = *(u32 *)&f->stack[f->sp]);
        f->sp--;
        obj->rotY = *(u32 *)&f->stack[f->sp];
        f->sp--;
        obj->f40 = *(u32 *)&f->stack[f->sp];
        LookupActorCell(f, obj, RemoteCameraEndName);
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    FsmParams *p = P32_GET(obj->params);

    if (f->state == 5) {
        if ((u16)HitReactionState(f, obj, obj, p) != 0) {
            p->b13 = 0x7F;
            obj->savedState = 0x19;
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
    MapActor *obj = (MapActor *)P32_GET(f->obj);
    FsmParams *p = P32_GET(obj->params);

    if ((((u32 *)OverlayLoadArea)[obj->prevCell] & 0xF) == 0xF) {
        return 2;
    }
    if (f->state == 0x1C) {
        f->sp--;
        f->state = f->stack[f->sp].value;
        if (p->h1A != 0 && p->h1A != 0xFF && P32_GET(CurrentScene[0]) != NULL) {
            Actor *lvl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
            s32 reach = ApproxDistanceXZ((const Vec3 *)lvl, (const Vec3 *)obj);
            s32 dir = GetDirectionAngleXZ((const Vec3 *)lvl, (const Vec3 *)obj);
            int ahead = (s16)(dir + 0x800);
            int dBack;
            int dFront;
            int limit, maxReach, quiet;

            if (GetAngleDifference(obj->rotY & 0xFFF, ahead) < 0) {
                dBack = -GetAngleDifference(obj->rotY & 0xFFF, ahead);
            } else {
                dBack = GetAngleDifference(obj->rotY & 0xFFF, ahead);
            }
            if (GetAngleDifference(lvl->rotY, (s16)dir) < 0) {
                dFront = -GetAngleDifference(lvl->rotY, (s16)dir);
            } else {
                dFront = GetAngleDifference(lvl->rotY, (s16)dir);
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
                    PlaySoundAtPosition(&obj->x, 4);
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
    FileSlot *node = P32_GET(q->head);

    P32_SET(q->cur, node);
    while (node != NULL) {
        if ((node->flags & 0xFF00) == 0x300) {
            FsmParams *p = P32_GET(((MapActor *)P32_GET(node->obj))->params);

            if ((u8)(p->b8 - 0x66) < 2 && p->b13 >= 0x80 && node->state != 0x1C) {
                Fsm *m = (Fsm *)node;

                *(u32 *)&m->stack[m->sp] = m->state;
                m->sp++;
                node->state = 0x1C;
            }
        }
        if (P32_GET(q->cur) != NULL) {
            P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next));
        }
        node = P32_GET(q->cur);
    }
}

// 0x80038888
void SetAllObjectsDeadHitState(void)
{
    u16 i;

    for (i = 0; i < WorldObjectCount[0]; i++) {
        SetDeadSlotsToHitState((SlotQueue *)MAP_OBJ(i)->req670);
    }
    SetDeadSlotsToHitState((SlotQueue *)(uptr)(u32)GameSlotList[0]);
    SetDeadSlotsToHitState((SlotQueue *)(uptr)(u32)ActorSlotList[0]);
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
void CallEmptyDebugFunc(MapObj *obj, int a1)
{
    const MapHeader *rec = MAP_HEADER(obj);

    DebugObjectUnit = 0;
    EmptyDebugFunc(a1, (s32)(uptr)P32_GET(obj->pickups), (s32)(uptr)P32_GET(obj->actors), rec->numPickups, rec->numActors);
}

// 0x800389C4
void SetDebugObject(MapUnit *who, int a1)
{
    if (who != NULL) {
        DebugObjectUnit = (u32)(uptr)who;
    } else {
        who = (MapUnit *)(uptr)(u32)DebugObjectUnit;
    }
    if (who != NULL) {
        const MapHeader *rec = (const MapHeader *)P32_GET(who->base);
        const u8 *base = (const u8 *)rec + rec->dataOffset;

        EmptyDebugFunc(a1, (s32)(uptr)(base + rec->offPickups), (s32)(uptr)(base + rec->offActors), rec->numPickups, rec->numActors);
    }
}
