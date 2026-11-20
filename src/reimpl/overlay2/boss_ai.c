/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C75C4-0x800C8428: hypothetical source file overlay2/boss_ai.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/boss_ai.h"
#include "core/models.h"
#include "mocap/mocap.h"
#include "overlay2/batcomp.h"
#include "overlay2/damage.h"
#include "overlay2/enemies.h"
#include "overlay2/enemies2.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/hud.h"
#include "overlay2/particlekinds.h"
#include "overlay2/player.h"
#include "overlay2/triggers_lights.h"

// 0x800C75C4
/* Sets the global object pointer BossObject. */
void SetBossObject(int a)
{
    P32_SET(BossObject, (u8 *)(uptr)(u32)a);
}

// 0x800C75D4
/* Returns the global object pointer BossObject. */
u8 *GetBossObject(void)
{
    return P32_GET(BossObject);
}

// 0x800C75E4
/* In game modes 0, 0x10 and 0x11 and for an object whose type halfword 2 is 0xE5: when PushPointOutOfObjects reports 1 (radius 0x400 around
 * the object) and the counter halfword 0x11C4 of the object is positive, it is incremented. */
void CountPlayerPush(EnemyObj *e)
{
    u32 c = CurrentLevelNumber[0];
    MocapObj *obj;

    if (c != 0 && !((u32)(c - 0x10) < 2)) {
        return;
    }
    obj = P32_GET(e->mocap);
    if (obj->animId != 0xE5) {
        return;
    }
    if ((u16)PushPointOutOfObjects((const Vec3 *)e, 0x400, (const Vec3 *)e, (Vec3 *)e) != 1) {
        return;
    }
    if (obj->eventDelay > 0) {
        obj->eventDelay = obj->eventDelay + 1;
    }
}

// 0x800C766C
/* When IsEnemyType21Or22 reports 1 and AreaVariant is 2, sets the flags 0x6000 on the enemy object `o`. */
void MarkEnemyInRound2(void *arg0, EnemyObj *o)
{
    if ((u16)IsEnemyType21Or22((FileSlot *)arg0) == 1 && AreaVariant[0] == 2) {
        o->stateFlags = o->stateFlags | 0x6000;
    }
}

// 0x800C76C8
/* The main state function of an enemy (probably the hub of the enemy AI): runs every frame for the enemy slot `f` (object block +0x38,
 * record +0x34 = s5, player block s6). It first sets the enemy up (InitEnemyObject) and handles the boss countdown (GetEnemyCounter /
 * SpawnBossProjectileEffect), the removal states (CleanupBossHelper, ReleaseEnemyBlock, CreateEnemyBlock), the awareness update (UpdateEnemyTimers), the "calm"
 * reactions (TriggerEnemyAlert, EndEnemyAttackReady) and the model/flag bookkeeping (CountPlayerPush, the player's block halfword 0x11C4).
 * Then it runs the state machine on the state halfword 0x32: states 3 (-> 0x1B), 5..0xE (hit reaction EnemyHitState with kind 0 / 2 /
 * 1), 0x1B (the decision: dead / hurt / stunned / idle / attack choice by the enemy flags 0x58, the health and the awareness flags,
 * choosing the next state 0x1B..0x28 and the behaviour number byte 0x57), 0x1C (runs the behaviour function EnemyBehaviourFunctions[byte 0x57]
 * of the object, whose result becomes the new state: 2 destroys, 0x29 restores the saved state 0x62) and 0x1D..0x28 (select the
 * behaviour for the chosen state, PickWeightedValue). The loop runs at most 0x100 times per frame. Afterwards it applies the model (StartActorAnimation /
 * StartActorAnimationAtSpeed), the movement (GetScrollDelta, MoveEnemyActor, FireTriggerPair), damps the velocity halfwords 0x20 / 0x24 / 0x22 by 7,
 * draws the mocap object (SpawnMovingShapeEffect) and runs the attack hit tests (TestEnemyAttackOnPlayer, TestPlayerAttackOnEnemies for kind 0x39). Returns 0 while the
 * enemy lives and 2 when it was removed. */
int EnemyAiHub(Fsm *f)
{
    EnemyObj *s3 = (EnemyObj *)P32_GET(f->obj);
    EnemyObj *s1 = s3;
    EnemyRec *s5 = P32_GET(s3->data);
    u8 *s6 = (u8 *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u32 s4 = 0;
    u32 fp = 0;
    u32 s7 = 0;
    u16 budget = 0x100;
    u16 flagA = 0;
    u16 flagB = 0;
    u16 savedModel;
    u32 s0;
    u32 st;
    u32 flags;
    u32 k56;
    u32 newst;
    u32 kind;
    u32 k57;
    u32 r;
    u32 idx;
    s32 v;
    MocapObj *a0;
    u32 mask;

    if ((u16)IsEnemyModelNotReady(f, (EnemyObj *)s3, (u8 *)s5) != 0) {
        goto remove;
    }
    if (!(s3->stateFlags & 1)) {
        InitEnemyObject(f, (u8 *)s3, (u8 *)s3);
        if (s3->stateFlags & 0x800000) {
            s7 = 1;
        }
    }
    if ((u16)GetSlotObjectFlag5A(f) == 1) {
        v = (s16)GetEnemyCounter();
        if (v < 0x3D) {
            IncrementEnemyCounter();
        }
        if (v == 0x3C) {
            SpawnBossProjectileEffect((Actor *)s3, s5->model);
        }
    }
    if ((u16)CleanupBossHelper(f, (u8 *)s3) == 1) {
        u32 b = s5->event;

        if (b != 0 && b < 0x80) {
            StartObjectScript(s3, P32_GET(ScriptSlotList), b);
        }
        s5->hp = 0;
        goto remove;
    }
    if ((u16)ReleaseEnemyBlock(f, (u8 *)s1) == 1) {
        return 0;
    }
    if ((u16)CreateEnemyBlock(f, (u8 *)s1, (u8 *)s5) == 0) {
        return 2;
    }
    s0 = (s1->stateFlags & 0xB0) >> 5;
    UpdateEnemyTimers(f, (u8 *)s1, (u8 *)s3, s6);
    if (s1->counter != 0 || (u32)(f->state - 5) < 0xA) {
        s4 = 1;
    }
    flags = s1->stateFlags;
    if (flags & 0x800000) {
        if (((flags & 0xB0) >> 5) == 0 && (s0 & 0xFF) == 1) {
            if (s1->action != 0x3B && s4 != 1) {
                kind = 0x3B;
                goto set_kind;
            }
        }
    }
    if ((s7 & 0xFFFF) == 1) {
        kind = 0x3C;
        goto set_kind;
    }
    flags = s1->stateFlags;
    if ((flags & 0x800000) && ((flags & 0xB0) >> 5) == 1 && s0 == 0 && s1->action != 0x3C && s4 != 1) {
        kind = 0x3C;
        goto set_kind;
    }
    goto after_kind;
set_kind:
    s1->action = kind;
    s1->step = 0;
    f->state = 0x1C;
    s1->stateFlags = s1->stateFlags | 0x300;
after_kind:
    s0 = s4 & 0xFFFF;
    TriggerEnemyAlert(f, (u8 *)s1, s0);
    if ((u16)EndEnemyAttackReady(f, (u8 *)s1) == 0) {
        return 0;
    }
    if (s1->stateWord != s1->lastStateWord && s0 != 1 && !(s1->stateFlags & 0x2008)) {
        s1->stateFlags = s1->stateFlags | 8;
        s1->savedState = f->state;
        s1->savedAction = s1->action;
        f->state = 0x23;
    }
    if (CurrentLevelNumber[0] == 0 || (u32)(CurrentLevelNumber[0] - 0x10) < 2) {
        CountPlayerPush(s1);
    }
    a0 = P32_GET(s1->mocap);
    if (s1->timerB != 0) {
        if (a0->animId == 0xE5 && a0->eventDelay > 0) {
            a0->eventDelay = a0->eventDelay + 1;
        }
    }
    a0 = P32_GET(s1->mocap);
    savedModel = a0->animId;
    if ((u16)StepActorAnimation(a0) == 1) {
        s1->stateFlags = s1->stateFlags | 0x100;
    }
    a0 = P32_GET(s1->mocap);
#ifdef PLATFORM_PC
    /* host guard: a NULL animation reads length 0 from low RAM on the PS1 */
    if (((s32)a0->animPos >> 8) < (P32_GET(a0->anim) != NULL ? (s32)P32_GET(a0->anim)->length : 0)) {
#else
    if (((s32)a0->animPos >> 8) < (s32)P32_GET(a0->anim)->length) {
#endif
        if ((a0->flags & 0x48) && a0->eventDelay <= 0) {
            a0->eventDelay = 0xA;
        }
    }
    RunActorCommandQueue((int)(uptr)f, s1, (Actor *)s3);
    if ((s1->stateFlags & 0x20000) && (s4 & 0xFFFF) != 1 && s1->action != 0x21) {
        s1->action = 0x21;
        s1->curAnim = 0xE5;
        s1->step = 0;
        f->state = 0x1C;
    }
    s4 = 1;
    s7 = 2;
dispatch:
    st = f->state;
    idx = st - 3;
    if (idx < 0x26) {
        switch (st) {
        case 3:
            f->state = 0x1B;
            goto next;
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 13:
            kind = 0;
            goto hit_react;
        case 12:
            kind = 2;
            goto hit_react;
        case 14:
            kind = 1;
        hit_react:
            EnemyHitState((Fsm *)f, (u8 *)s3, (u8 *)s1, (u8 *)s5, kind);
            goto next;
        case 0x1B:
            if (flagA == 1 || GetVehicleMode() != 0) {
                f->state = 0x28;
            }
            flags = s1->stateFlags;
            k56 = s1->counter;
            s0 = (flags & 0xB0) >> 5;
            if (k56 == 2) {
                s1->action = 0x20;
                s1->step = 0;
                f->state = 0x1C;
                if ((u16)IsEnemyType21Or22(f) == 1) {
                    ShowMessageFor(0x19, 0x1E);
                    ApplyHit((FileSlot *)P32_GET(CurrentScene[0]), NULL, 0x14, 5);
                }
                goto next;
            }
            if (k56 >= 3) {
                s1->action = 0x20;
                f->state = 0x1C;
                goto next;
            }
            if (k56 == 1) {
                newst = 0x26;
                goto set_state;
            }
            if (flags & 0x2000) {
                newst = 0x1B;
                flagA = 1;
                goto set_state;
            }
            if (flags & 0x10000) {
                f->state = 0x20;
                goto post_state;
            }
            if ((u16)IsNotInEncounterTable((u32)(uptr)f) == 1) {
                newst = 0x28;
                goto set_state;
            }
            if (!(s1->alert < 0xC9)) {
                newst = 0x28;
                goto set_state;
            }
            flags = s1->stateFlags;
            if (!(flags & 0x10)) {
                newst = 0x1D;
                goto set_state;
            }
            if (s0 == 0) {
                if (flags & 0x40000) {
                    ClearObjectHalfwords((EnemyObj *)s1);
                    flagB = 1;
                    s1->action = 0x3A;
                    s1->step = 0;
                    f->state = 0x1C;
                    goto post_state;
                }
                v = s5->hp;
                if (!(v < 0x33)) {
                    newst = 0x1E;
                } else if (!(v < 0xB)) {
                    newst = 0x1F;
                } else {
                    f->state = 0x20;
                    goto post_state;
                }
                goto set_state;
            }
            if (flags & 0x40000) {
                flagA = 1;
                newst = 0x1B;
                goto set_state;
            }
            newst = s0 != 1 ? 0x22 : 0x21;
        set_state:
            f->state = newst;
            goto post_state;
        case 0x1C:
            goto handler;
        case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22:
        case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28:
            goto post_state;
        default:
            goto next;
        }
    }
    goto next;

post_state:
    s1->bossSavedState = f->state;
    if (s1->stateFlags & 0x10000) {
        s1->action = 0x27;
        s1->step = 0;
        f->state = 0x1C;
        goto handler;
    }
    if (flagA == 1) {
        s1->action = 0;
        s1->step = 0;
        f->state = 0x1C;
        goto handler;
    }
    if (flagB == 1) {
        s1->action = 0x3A;
        s1->step = 0;
        f->state = 0x1C;
        goto handler;
    }
    if ((fp & 0xFFFF) != 0) {
        fp = 0;
        s1->action = PickWeightedValue(f, (s16)f->state, 1);
    } else {
        s1->action = PickWeightedValue(f, (s16)f->state, 0);
    }
handler:
    k57 = s1->action;
    if (k57 != 0xFF) {
        if (!(k57 < 0x3D)) {
            goto remove;
        }
        r = ((u32 (*)(u8 *))(uptr)(u32)FLD32(EnemyBehaviourFunctions, k57 * 4))((u8 *)s1);
        f->state = r;
        if ((r & 0xFFFF) == 2) {
            goto destroy;
        }
        if ((r & 0xFFFF) == 0x29) {
            fp = 1;
            f->state = s1->bossSavedState;
        }
    }
next:
    budget--;
    if ((s16)budget < 0) {
        goto destroy;
    }
    if (f->state == 0x1B) {
        goto dispatch;
    }
    if ((fp & 0xFFFF) != 0) {
        goto dispatch;
    }

    flags = s1->stateFlags;
    if (flags & 0x300) {
        if (!(flags & 0x400)) {
            if (savedModel == (u16)s1->anim) {
                P32_GET(s1->mocap)->flags = P32_GET(s1->mocap)->flags | 0x20;
                P32_GET(s1->mocap)->animPos = 0;
                P32_GET(s1->mocap)->animId = (u16)s1->anim;
            }
            if (s1->stateFlags & 0x8000) {
                StartActorAnimationAtSpeed(P32_GET(s1->mocap), (u16)s1->anim, 0x1800);
                s1->stateFlags = s1->stateFlags & 0xFFFF7FFF;
            } else {
                StartActorAnimation(P32_GET(s1->mocap), (u16)s1->anim);
            }
            if (s1->stateFlags & 0x4000) {
                P32_GET(s1->mocap)->flags = P32_GET(s1->mocap)->flags | 0x10;
                s1->stateFlags = s1->stateFlags & ~0x4000;
            }
            s1->stateFlags = s1->stateFlags & ~0x100 & ~0x200;
        }
        if (EnemyHitPending == 1) {
            MocapObj *blk = P32_GET(s1->mocap);

            blk->eventBits = blk->eventBits | 0xFC0;
            EnemyHitPending = 0;
        } else {
            MocapObj *blk = P32_GET(s1->mocap);

            blk->eventBits = blk->eventBits & 0xF03F;
            s1->stateFlags = s1->stateFlags & 0xFFDFFFFF & 0xFFF7FFFF;
        }
    }
    {
        u32 clr = 1;

        if (s1->counter == 0 && !(s1->stateFlags & 0x2000)) {
            GetScrollDelta(P32_GET(s1->block), &s3->velX);
            if (!(s1->stateFlags & 0x800)) {
                clr = 0;
            }
        }
        if (clr) {
            s3->velX = 0;
            s3->velZ = 0;
        }
    }
    {
        u32 old30 = s3->tile;

        MoveEnemyActor(f, (Actor *)s3, s1, &s1->move);
        FireTriggerPair((u32)(uptr)f, 0xC, 0xC, (const TileRec *)(uptr)(u32)old30, (const TileRec *)(uptr)(u32)s3->tile, (MapObj *)P32_GET(s3->map));
    }
    LookupActorCell(f, (Actor *)s3, EnemyTask1Name);
    RegisterActorInCell2((Actor *)s3, 0xA);
    v = (s16)s3->pushX;
    if (v != 0) {
        if (v >= 0) {
            s3->pushX = v - 7;
            if ((s16)(v - 7) < 0) {
                s3->pushX = 0;
            }
        } else {
            s3->pushX = v + 7;
            if ((s16)(v + 7) > 0) {
                s3->pushX = 0;
            }
        }
    }
    v = (s16)s3->pushZ;
    if (v != 0) {
        if (v >= 0) {
            s3->pushZ = v - 7;
            if ((s16)(v - 7) < 0) {
                s3->pushZ = 0;
            }
        } else {
            s3->pushZ = v + 7;
            if ((s16)(v + 7) > 0) {
                s3->pushZ = 0;
            }
        }
    }
    v = (s16)s3->pushY;
    if (v != 0) {
        if (v >= 0) {
            s3->pushY = v - 7;
            if ((s16)(v - 7) < 0) {
                s3->pushY = 0;
            }
        } else {
            s3->pushY = v + 7;
            if ((s16)(v + 7) > 0) {
                s3->pushY = 0;
            }
        }
    }
    mask = (s1->stateFlags & 0x2000) ? 0xCCC : 0;
    if (s5->flags & 8) {
        mask |= 0x8000;
    }
    if ((s16)s1->fxOffX != 0 || *(u32 *)&s1->fxOffY != 0) {
        SpawnMovingShapeEffect(P32_GET(s1->mocap), (s32 *)s3, s5->model, mask, s1->f86, (u32)(uptr)s1);
    } else {
        SpawnMovingShapeEffect(P32_GET(s1->mocap), (s32 *)s3, s5->model, mask, s1->f86, 0);
    }
    ConsumeScriptFlag();
    TestEnemyAttackOnPlayer(s1, f, (u8 *)s3);
    if (s1->action == 0x39) {
        TestPlayerAttackOnEnemies(s1, f, (u8 *)s3);
    }
    return 0;

destroy:
    r = GetObjectKindByte(s1);
    BreakObjectIntoDebris(s3, s1, r & 0xFFFF);
remove:
    RemoveEnemySlot(f);
    return 2;
}

// 0x800C8250
/* Returns the scaled health of an enemy slot: the base amount from GetNChunkValue of its object times the percentage
 * of the record byte 0x20 (100 when zero) divided by 100; 0 for the invulnerable record health 0x3E8. */
u32 GetScaledEnemyHealth(EnemyObj *e)
{
    EnemyRec *rec = P32_GET(e->data);
    u32 pct;
    u32 base;

    if (rec->hp == 0x3E8) {
        return 0;
    }
    pct = rec->b20;
    base = GetNChunkValue(P32_GET(e->mocap)) & 0xFFFF;
    if (pct == 0) {
        pct = 0x64;
    }
    return ((base * (pct & 0xFF)) / 100) & 0xFFFF;
}

// 0x800C82C8
/* Returns the enemy object (class 0x500) of the list ObjectQueue with the smallest distance value (word 0x4C of its block) below
 * 0x7A120, or NULL. (The original loops forever on an entry of another class; here such an entry is skipped.) */
FileSlot *FindNearestEnemy(void)
{
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    FileSlot *node = P32_GET(lst->head);
    FileSlot *res = NULL;
    u32 best = 0x7A120;
    u32 d;

    P32_SET(lst->cur, node);
    while (node != NULL) {
        if ((node->flags & 0xFF00) == 0x500) {
            d = ((EnemyObj *)P32_GET(node->obj))->dist;
            if (d < best) {
                best = d;
                res = node;
            }
        }
        lst = (SlotList *)P32_GET(ObjectQueue);
        if (P32_GET(lst->cur) != NULL) {
            P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
        }
        node = P32_GET(((SlotList *)P32_GET(ObjectQueue))->cur);
    }
    return res;
}

// 0x800C8370
/* Removes the enemy slot `s`: ends its type specific effect (SetEncounterPointer / SetEncounterSlot with 0 for the record types 0x2C /
 * 0x2A, 0x30), frees the block (ResetAndActivateActor), clears the record's slot pointer, drops the player's target (+0x60) if it was this
 * enemy and calls ResetNearClipIfMatches(s). */
void RemoveEnemySlot(Fsm *s)
{
    EnemyObj *o = (EnemyObj *)P32_GET(s->obj);
    EnemyRec *rec = P32_GET(o->data);
    u32 t = rec->model;
    Actor *pl;

    if (t == 0x2C) {
        SetEncounterPointer(NULL);
    } else if (t == 0x2A || t == 0x30) {
        SetEncounterSlot(NULL);
    }
    ResetAndActivateActor(P32_GET(o->block));
    pl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    P32_SET(rec->f00, NULL);
    if ((FileSlot *)(uptr)(u32)pl->target == s) {
        (pl->target = 0);
    }
    ResetNearClipIfMatches((int)(uptr)s);
}
