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
    BossObject = (u8 *)a;
}

// 0x800C75D4
/* Returns the global object pointer BossObject. */
u8 *GetBossObject(void)
{
    return BossObject;
}

// 0x800C75E4
/* In game modes 0, 0x10 and 0x11 and for an object whose type halfword 2 is 0xE5: when PushPointOutOfObjects reports 1 (radius 0x400 around
 * the object) and the counter halfword 0x11C4 of the object is positive, it is incremented. */
void CountPlayerPush(FileSlot *slot)
{
    u32 c = CurrentLevelNumber[0];
    u8 *obj;

    if (c != 0 && !((u32)(c - 0x10) < 2)) {
        return;
    }
    obj = (u8 *)FLD32(slot, 0x38);
    if (FLD16(obj, 2) != 0xE5) {
        return;
    }
    if ((u16)PushPointOutOfObjects((const Vec3 *)slot, 0x400, (const Vec3 *)slot, (Vec3 *)slot) != 1) {
        return;
    }
    if ((s16)FLD16(obj, 0x11C4) > 0) {
        FLD16(obj, 0x11C4) = FLD16(obj, 0x11C4) + 1;
    }
}

// 0x800C766C
/* When IsEnemyType21Or22 reports 1 and AreaVariant is 2, sets the flags 0x6000 on the enemy object `o`. */
void MarkEnemyInRound2(void *arg0, u8 *o)
{
    if ((u16)IsEnemyType21Or22((FileSlot *)arg0) == 1 && AreaVariant[0] == 2) {
        FLD32(o, 0x58) = FLD32(o, 0x58) | 0x6000;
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
int EnemyAiHub(FileSlot *f)
{
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s3;
    u8 *s5 = (u8 *)FLD32(s3, 0x34);
    u8 *s6 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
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
    u8 *a0;
    u32 mask;

    if ((u16)IsEnemyModelNotReady(f, (s16 *)s3, s5) != 0) {
        goto remove;
    }
    if (!(FLD32(s3, 0x58) & 1)) {
        InitEnemyObject(f, s3, s3);
        if (FLD32(s3, 0x58) & 0x800000) {
            s7 = 1;
        }
    }
    if ((u16)GetSlotObjectFlag5A(f) == 1) {
        v = (s16)GetEnemyCounter();
        if (v < 0x3D) {
            IncrementEnemyCounter();
        }
        if (v == 0x3C) {
            SpawnBossProjectileEffect((s32 *)s3, FLD16(s5, 0x14));
        }
    }
    if ((u16)CleanupBossHelper(f, s3) == 1) {
        u32 b = s5[0xC];

        if (b != 0 && b < 0x80) {
            StartObjectScript(s3, ScriptSlotList, b);
        }
        FLD16(s5, 0x18) = 0;
        goto remove;
    }
    if ((u16)ReleaseEnemyBlock(f, s1) == 1) {
        return 0;
    }
    if ((u16)CreateEnemyBlock(f, s1, s5) == 0) {
        return 2;
    }
    s0 = (FLD32(s1, 0x58) & 0xB0) >> 5;
    UpdateEnemyTimers(f, s1, s3, s6);
    if (s1[0x56] != 0 || (u32)(FLD16(f, 0x32) - 5) < 0xA) {
        s4 = 1;
    }
    flags = FLD32(s1, 0x58);
    if (flags & 0x800000) {
        if (((flags & 0xB0) >> 5) == 0 && (s0 & 0xFF) == 1) {
            if (s1[0x57] != 0x3B && s4 != 1) {
                kind = 0x3B;
                goto set_kind;
            }
        }
    }
    if ((s7 & 0xFFFF) == 1) {
        kind = 0x3C;
        goto set_kind;
    }
    flags = FLD32(s1, 0x58);
    if ((flags & 0x800000) && ((flags & 0xB0) >> 5) == 1 && s0 == 0 && s1[0x57] != 0x3C && s4 != 1) {
        kind = 0x3C;
        goto set_kind;
    }
    goto after_kind;
set_kind:
    s1[0x57] = kind;
    s1[0x64] = 0;
    FLD16(f, 0x32) = 0x1C;
    FLD32(s1, 0x58) = FLD32(s1, 0x58) | 0x300;
after_kind:
    s0 = s4 & 0xFFFF;
    TriggerEnemyAlert(f, s1, s0);
    if ((u16)EndEnemyAttackReady(f, s1) == 0) {
        return 0;
    }
    if (FLD32(s1, 0x88) != FLD32(s1, 0x8C) && s0 != 1 && !(FLD32(s1, 0x58) & 0x2008)) {
        FLD32(s1, 0x58) = FLD32(s1, 0x58) | 8;
        FLD16(s1, 0x66) = FLD16(f, 0x32);
        FLD16(s1, 0x68) = s1[0x57];
        FLD16(f, 0x32) = 0x23;
    }
    if (CurrentLevelNumber[0] == 0 || (u32)(CurrentLevelNumber[0] - 0x10) < 2) {
        CountPlayerPush((FileSlot *)s1);
    }
    a0 = (u8 *)FLD32(s1, 0x38);
    if (FLD16(s1, 0xB8) != 0) {
        if (FLD16(a0, 2) == 0xE5 && (s16)FLD16(a0, 0x11C4) > 0) {
            FLD16(a0, 0x11C4) = FLD16(a0, 0x11C4) + 1;
        }
    }
    a0 = (u8 *)FLD32(s1, 0x38);
    savedModel = FLD16(a0, 2);
    if ((u16)StepActorAnimation(a0) == 1) {
        FLD32(s1, 0x58) = FLD32(s1, 0x58) | 0x100;
    }
    a0 = (u8 *)FLD32(s1, 0x38);
    if (((s32)FLD32(a0, 0x10D4) >> 8) < (s32)FLD16((u8 *)FLD32(a0, 0x8CC), 0)) {
        if ((FLD32(a0, 0) & 0x48) && (s16)FLD16(a0, 0x11C4) <= 0) {
            FLD16(a0, 0x11C4) = 0xA;
        }
    }
    RunActorCommandQueue((int)f, s1, (s32 *)s3);
    if ((FLD32(s1, 0x58) & 0x20000) && (s4 & 0xFFFF) != 1 && s1[0x57] != 0x21) {
        s1[0x57] = 0x21;
        FLD16(s1, 0x84) = 0xE5;
        s1[0x64] = 0;
        FLD16(f, 0x32) = 0x1C;
    }
    s4 = 1;
    s7 = 2;
dispatch:
    st = FLD16(f, 0x32);
    idx = st - 3;
    if (idx < 0x26) {
        switch (st) {
        case 3:
            FLD16(f, 0x32) = 0x1B;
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
            EnemyHitState((Fsm *)f, s3, s1, s5, kind);
            goto next;
        case 0x1B:
            if (flagA == 1 || GetVehicleMode() != 0) {
                FLD16(f, 0x32) = 0x28;
            }
            flags = FLD32(s1, 0x58);
            k56 = s1[0x56];
            s0 = (flags & 0xB0) >> 5;
            if (k56 == 2) {
                s1[0x57] = 0x20;
                s1[0x64] = 0;
                FLD16(f, 0x32) = 0x1C;
                if ((u16)IsEnemyType21Or22(f) == 1) {
                    ShowMessageFor(0x19, 0x1E);
                    ApplyHit((FileSlot *)CurrentScene[0], NULL, 0x14, 5);
                }
                goto next;
            }
            if (k56 >= 3) {
                s1[0x57] = 0x20;
                FLD16(f, 0x32) = 0x1C;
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
                FLD16(f, 0x32) = 0x20;
                goto post_state;
            }
            if ((u16)IsNotInEncounterTable((u32)f) == 1) {
                newst = 0x28;
                goto set_state;
            }
            if (!(FLD16(s1, 0xAC) < 0xC9)) {
                newst = 0x28;
                goto set_state;
            }
            flags = FLD32(s1, 0x58);
            if (!(flags & 0x10)) {
                newst = 0x1D;
                goto set_state;
            }
            if (s0 == 0) {
                if (flags & 0x40000) {
                    ClearObjectHalfwords(s1);
                    flagB = 1;
                    s1[0x57] = 0x3A;
                    s1[0x64] = 0;
                    FLD16(f, 0x32) = 0x1C;
                    goto post_state;
                }
                v = FLD16(s5, 0x18);
                if (!(v < 0x33)) {
                    newst = 0x1E;
                } else if (!(v < 0xB)) {
                    newst = 0x1F;
                } else {
                    FLD16(f, 0x32) = 0x20;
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
            FLD16(f, 0x32) = newst;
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
    FLD16(s1, 0x62) = FLD16(f, 0x32);
    if (FLD32(s1, 0x58) & 0x10000) {
        s1[0x57] = 0x27;
        s1[0x64] = 0;
        FLD16(f, 0x32) = 0x1C;
        goto handler;
    }
    if (flagA == 1) {
        s1[0x57] = 0;
        s1[0x64] = 0;
        FLD16(f, 0x32) = 0x1C;
        goto handler;
    }
    if (flagB == 1) {
        s1[0x57] = 0x3A;
        s1[0x64] = 0;
        FLD16(f, 0x32) = 0x1C;
        goto handler;
    }
    if ((fp & 0xFFFF) != 0) {
        fp = 0;
        s1[0x57] = PickWeightedValue(f, (s16)FLD16(f, 0x32), 1);
    } else {
        s1[0x57] = PickWeightedValue(f, (s16)FLD16(f, 0x32), 0);
    }
handler:
    k57 = s1[0x57];
    if (k57 != 0xFF) {
        if (!(k57 < 0x3D)) {
            goto remove;
        }
        r = ((u32 (*)(u8 *))FLD32(EnemyBehaviourFunctions, k57 * 4))(s1);
        FLD16(f, 0x32) = r;
        if ((r & 0xFFFF) == 2) {
            goto destroy;
        }
        if ((r & 0xFFFF) == 0x29) {
            fp = 1;
            FLD16(f, 0x32) = FLD16(s1, 0x62);
        }
    }
next:
    budget--;
    if ((s16)budget < 0) {
        goto destroy;
    }
    if (FLD16(f, 0x32) == 0x1B) {
        goto dispatch;
    }
    if ((fp & 0xFFFF) != 0) {
        goto dispatch;
    }

    flags = FLD32(s1, 0x58);
    if (flags & 0x300) {
        if (!(flags & 0x400)) {
            if (savedModel == FLD16(s1, 0x5E)) {
                FLD16((u8 *)FLD32(s1, 0x38), 0) = FLD16((u8 *)FLD32(s1, 0x38), 0) | 0x20;
                FLD32((u8 *)FLD32(s1, 0x38), 0x10D4) = 0;
                FLD16((u8 *)FLD32(s1, 0x38), 2) = FLD16(s1, 0x5E);
            }
            if (FLD32(s1, 0x58) & 0x8000) {
                StartActorAnimationAtSpeed((u8 *)FLD32(s1, 0x38), FLD16(s1, 0x5E), 0x1800);
                FLD32(s1, 0x58) = FLD32(s1, 0x58) & 0xFFFF7FFF;
            } else {
                StartActorAnimation((u8 *)FLD32(s1, 0x38), FLD16(s1, 0x5E));
            }
            if (FLD32(s1, 0x58) & 0x4000) {
                FLD16((u8 *)FLD32(s1, 0x38), 0) = FLD16((u8 *)FLD32(s1, 0x38), 0) | 0x10;
                FLD32(s1, 0x58) = FLD32(s1, 0x58) & ~0x4000;
            }
            FLD32(s1, 0x58) = FLD32(s1, 0x58) & ~0x100 & ~0x200;
        }
        if (D_800D2110 == 1) {
            u8 *blk = (u8 *)FLD32(s1, 0x38);

            FLD16(blk, 0x11B8) = FLD16(blk, 0x11B8) | 0xFC0;
            D_800D2110 = 0;
        } else {
            u8 *blk = (u8 *)FLD32(s1, 0x38);

            FLD16(blk, 0x11B8) = FLD16(blk, 0x11B8) & 0xF03F;
            FLD32(s1, 0x58) = FLD32(s1, 0x58) & 0xFFDFFFFF & 0xFFF7FFFF;
        }
    }
    {
        u32 clr = 1;

        if (s1[0x56] == 0 && !(FLD32(s1, 0x58) & 0x2000)) {
            GetScrollDelta((void *)FLD32(s1, 0x38), (void *)(s3 + 0x18));
            if (!(FLD32(s1, 0x58) & 0x800)) {
                clr = 0;
            }
        }
        if (clr) {
            FLD16(s3, 0x18) = 0;
            FLD16(s3, 0x1C) = 0;
        }
    }
    {
        u32 old30 = FLD32(s3, 0x30);

        MoveEnemyActor(f, (Actor *)s3, s1, (MoveOut *)(s1 + 0x90));
        FireTriggerPair((u32)f, 0xC, 0xC, (u8 *)old30, (u8 *)FLD32(s3, 0x30), (u8 *)FLD32(s3, 0x2C));
    }
    LookupActorCell(f, (Actor *)s3, D_8008F788);
    RegisterActorInCell2((Actor *)s3, 0xA);
    v = (s16)FLD16(s3, 0x20);
    if (v != 0) {
        if (v >= 0) {
            FLD16(s3, 0x20) = v - 7;
            if ((s16)(v - 7) < 0) {
                FLD16(s3, 0x20) = 0;
            }
        } else {
            FLD16(s3, 0x20) = v + 7;
            if ((s16)(v + 7) > 0) {
                FLD16(s3, 0x20) = 0;
            }
        }
    }
    v = (s16)FLD16(s3, 0x24);
    if (v != 0) {
        if (v >= 0) {
            FLD16(s3, 0x24) = v - 7;
            if ((s16)(v - 7) < 0) {
                FLD16(s3, 0x24) = 0;
            }
        } else {
            FLD16(s3, 0x24) = v + 7;
            if ((s16)(v + 7) > 0) {
                FLD16(s3, 0x24) = 0;
            }
        }
    }
    v = (s16)FLD16(s3, 0x22);
    if (v != 0) {
        if (v >= 0) {
            FLD16(s3, 0x22) = v - 7;
            if ((s16)(v - 7) < 0) {
                FLD16(s3, 0x22) = 0;
            }
        } else {
            FLD16(s3, 0x22) = v + 7;
            if ((s16)(v + 7) > 0) {
                FLD16(s3, 0x22) = 0;
            }
        }
    }
    mask = (FLD32(s1, 0x58) & 0x2000) ? 0xCCC : 0;
    if (FLD16(s5, 0x16) & 8) {
        mask |= 0x8000;
    }
    if ((s16)FLD16(s1, 0xAE) != 0 || FLD32(s1, 0xB0) != 0) {
        SpawnMovingShapeEffect((struct MocapObj *)FLD32(s1, 0x38), (s32 *)s3, FLD16(s5, 0x14), mask, FLD16(s1, 0x86), (u32)s1);
    } else {
        SpawnMovingShapeEffect((struct MocapObj *)FLD32(s1, 0x38), (s32 *)s3, FLD16(s5, 0x14), mask, FLD16(s1, 0x86), 0);
    }
    ConsumeScriptFlag();
    TestEnemyAttackOnPlayer((FileSlot *)s1, f, s3);
    if (s1[0x57] == 0x39) {
        TestPlayerAttackOnEnemies((FileSlot *)s1, f, s3);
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
u32 GetScaledEnemyHealth(FileSlot *slot)
{
    u8 *rec = (u8 *)FLD32(slot, 0x34);
    u32 pct;
    u32 base;

    if (FLD16(rec, 0x18) == 0x3E8) {
        return 0;
    }
    pct = rec[0x20];
    base = GetNChunkValue((const u16 *)FLD32(slot, 0x38)) & 0xFFFF;
    if (pct == 0) {
        pct = 0x64;
    }
    return ((base * (pct & 0xFF)) / 100) & 0xFFFF;
}

// 0x800C82C8
/* Returns the enemy object (class 0x500) of the list ObjectQueue with the smallest distance value (word 0x4C of its block) below
 * 0x7A120, or NULL. (The original loops forever on an entry of another class; here such an entry is skipped.) */
u8 *FindNearestEnemy(void)
{
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *res = NULL;
    u32 best = 0x7A120;
    u32 d;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if ((FLD16(node, 0x36) & 0xFF00) == 0x500) {
            d = FLD32((u8 *)FLD32(node, 0x38), 0x4C);
            if (d < best) {
                best = d;
                res = node;
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    return res;
}

// 0x800C8370
/* Removes the enemy slot `s`: ends its type specific effect (SetEncounterPointer / SetEncounterSlot with 0 for the record types 0x2C /
 * 0x2A, 0x30), frees the block (ResetAndActivateActor), clears the record's slot pointer, drops the player's target (+0x60) if it was this
 * enemy and calls ResetNearClipIfMatches(s). */
void RemoveEnemySlot(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    u8 *rec = (u8 *)FLD32(o, 0x34);
    u32 t = FLD16(rec, 0x14);
    u8 *pl;

    if (t == 0x2C) {
        SetEncounterPointer(NULL);
    } else if (t == 0x2A || t == 0x30) {
        SetEncounterSlot(NULL);
    }
    ResetAndActivateActor((void *)FLD32(o, 0x38));
    pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    FLD32(rec, 0) = 0;
    if ((FileSlot *)FLD32(pl, 0x60) == s) {
        FLD32(pl, 0x60) = 0;
    }
    ResetNearClipIfMatches((int)s);
}
