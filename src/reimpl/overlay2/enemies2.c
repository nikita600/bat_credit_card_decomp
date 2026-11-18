/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C6800-0x800C75C4: hypothetical source file overlay2/enemies2.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/enemies2.h"
#include "core/mapquery.h"
#include "overlay2/batcomp.h"
#include "overlay2/boss_ai.h"
#include "overlay2/enemies.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/enemyscript.h"
#include "overlay2/hud.h"
#include "overlay2/particlekinds.h"

// 0x800C6800
/* Initialises the enemy object `o` from its record (+0x34) when it is created (probably): clears its flag word and counters, sets
 * the flags 0x1 / 0x100, and by the game mode CurrentLevelNumber (0x12: the global D_800D3E30 gets the record halfword 0x18 minus a share
 * of it by D_800D2923 and the flag 0x2000000), by the record type halfword 0x14 (0x2D: flag 0x4000000; 0x35: halfword 0x84 = 0xFD
 * and flag 0x1000000, else 0x84 = -1; 0x29: flag 0x800000) and by the record flag 0x40 of halfword 0x16 (flag 0x40000 and halfword
 * 0xB2 = 0x800, else the position y of `p` gets 0x800 and GetMessageVerticalOffset is asked). Also sets the record angles (0x400 / 0x2800)
 * and stores GetKindRecordHalfword(4, record byte 0x1A) in halfword 0x5E. */
void InitEnemyObject(void *arg0, u8 *o, u8 *p)
{
    u8 *rec;
    u32 v;
    s32 t;

    FLD32(o, 0x58) = 0;
    o[0x65] = 0;
    FLD32(o, 0x58) = FLD32(o, 0x58) | 1;
    FLD16(p, 0x12) = 0;
    FLD16(o, 0x4A) = 0x80;
    FLD16(o, 0x42) = 0;
    o[0x54] = 0xFF;
    o[0x55] = 0xFF;
    o[0x57] = 0;
    FLD16(o, 0xAC) = 0;
    FLD16(o, 0x60) = 0;
    o[0x56] = 0;
    MarkEnemyInRound2(arg0, o);
    FLD16(o, 0xB6) = 0;
    FLD16(o, 0xB8) = 0;
    FLD32(o, 0x58) = FLD32(o, 0x58) | 0x100;
    rec = (u8 *)FLD32(o, 0x34);
    if (CurrentLevelNumber[0] == 0x12) {
        D_800D3E30 = FLD16(rec, 0x18);
        t = D_800D2923 * FLD16(rec, 0x18);
        D_800D3E30 = FLD16(rec, 0x18) - t / 4;
        if ((s16)D_800D3E30 > (s32)(FLD16(rec, 0x18) << 1)) {
            D_800D3E30 = 0;
        }
        FLD32(o, 0x58) = FLD32(o, 0x58) | 0x2000000;
    }
    if (FLD16(rec, 0x14) == 0x2D) {
        FLD32(o, 0x58) = FLD32(o, 0x58) | 0x4000000;
    }
    FLD16(o, 0x5C) = FLD16((u8 *)FLD32(o, 0x34), 0x18);
    if (FLD16(rec, 0x16) & 0x40) {
        FLD16(o, 0xB2) = 0x800;
        FLD16(o, 0xAE) = 0;
        FLD16(o, 0xB0) = 0;
        FLD32(o, 0x58) = FLD32(o, 0x58) | 0x40000;
    } else {
        FLD16(o, 0xAE) = 0;
        FLD16(o, 0xB0) = 0;
        FLD16(o, 0xB2) = 0;
        FLD32(p, 4) = 0x800;
        GetMessageVerticalOffset((const u8 *)FLD32(p, 0x30), FLD32(p, 0), FLD32(p, 8));
    }
    if (FLD16(rec, 0x14) == 0x35) {
        FLD16(o, 0x84) = 0xFD;
        FLD32(o, 0x58) = FLD32(o, 0x58) | 0x1000000;
    } else {
        FLD16(o, 0x84) = -1;
        FLD32(o, 0x58) = FLD32(o, 0x58) & 0xFEFFFFFF;
    }
    FLD32(o, 0x58) = FLD32(o, 0x58) & 0xFFFFEFFF;
    v = FLD16(rec, 0x1A);
    if (v >= 0x1A) {
        u32 c = CurrentLevelNumber[0];

        if (c == 0 || (u32)(c - 0x10) < 2) {
            FLD16(rec, 0x1A) = v - 0x1A;
        }
    }
    FLD32(o, 0x88) = 0;
    FLD32(o, 0x8C) = 0;
    FLD16(rec, 0x12) = 0x400;
    FLD16(rec, 0x10) = 0x2800;
    FLD16(o, 0x7C) = 0;
    FLD16(o, 0x7E) = 0;
    FLD16(o, 0x80) = 0;
    FLD32(o, 0x58) = FLD32(o, 0x58) & 0xFFBFFFFF;
    if (FLD16(rec, 0x14) == 0x29) {
        FLD32(o, 0x58) = FLD32(o, 0x58) | 0x800000;
    } else {
        FLD32(o, 0x58) = FLD32(o, 0x58) & 0xFF7FFFFF;
    }
    FLD16(o, 0x5E) = GetKindRecordHalfword(4, rec[0x1A]);
}

// 0x800C6AA4
/* Returns 1 when some other object (not `self`) of the list ObjectQueue satisfies GetSlotObjectFlag5A, else 0. */
u32 IsOtherObjectFlagged(FileSlot *self)
{
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if (node != (u8 *)self && (u16)GetSlotObjectFlag5A((FileSlot *)node) == 1) {
            return 1;
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    return 0;
}

// 0x800C6B58
/* State routine of an enemy that was hit (probably): pops two values from the state stack (the damage `s4` and the follow-up state
 * `s6`), accounts the damage into the record halfword 0x18 (a boss with 0x3E8 hit points is immune; with D_800D3E30 for the
 * two flag case 0x12000000, which also resets the wave records through InitRingEntries; otherwise the record points drop, 0 points
 * kill the enemy (state 0x1B, byte 0x56 = 2), a hit at less than half of the health (halfword 0x5C) or by kind 1 gives state 0x26 /
 * 0x27 (0x27 shoves the angle by +-0xC8 in states 6 / 7) and animation GetKindRecordHalfword(0x1C / 0x1B), the flag 0x100000 plays back
 * to state 0x1C). Shows the flash (StartScreenFlash), passes the move offsets (+0x7C..0x80) to `m` and updates the near clip / palette.
 * Returns 0 when the enemy is already dead (byte 0x56 at least 2: state 0x1C), else 1. */
u32 EnemyHitState(Fsm *f, u8 *m, u8 *o, u8 *rec, u32 kind_)
{
    u32 tmp = FLD16(f, 0x30);
    u32 s4, s6;
    u32 s7, a1v, kind;
    u8 *scene = (u8 *)FLD32(o, 0x38);
    u32 v;
    s32 vv;
    u32 flags;

    FLD16(f, 0x30) = tmp - 1;
    s4 = FLD16(f, 0xC + ((tmp - 1) & 0xFFFF) * 4);
    FLD16(f, 0x30) = tmp - 2;
    s6 = FLD16(f, 0xC + ((tmp - 2) & 0xFFFF) * 4);
    a1v = FLD16(scene, 2);
    s7 = 0;
    if (a1v == 0xE5 || a1v == 0xE0) {
        s7 = 1;
    }
    kind = kind_ & 0xFF;
    if (FLD32(o, 0x58) & 0x2000) {
        s4 = FLD16(rec, 0x18);
    }
    if ((u16)s4 != 0) {
        if ((u16)IsBossType(o) == 0) {
            FLD16(o, 0xAC) = FLD16(o, 0xAC) + 0x3C;
            if (FLD16(o, 0xAC) >= 0xC9) {
                FLD16(o, 0xAC) = 0x190;
            }
        }
    }
    if (o[0x56] >= 2) {
        FLD16(f, 0x32) = 0x1C;
        return 0;
    }
    v = FLD16(rec, 0x18);
    if (v != 0x3E8) {
        flags = FLD32(o, 0x58);
        if ((flags & 0x12000000) == 0x12000000) {
            vv = (s16)D_800D3E30;
            if ((s32)(s4 & 0xFFFF) < vv) {
                D_800D3E30 = vv - s4;
            } else {
                FLD32(o, 0x58) = flags & 0xFDFFFFFF;
                D_800D3E30 = 0;
                InitRingEntries(EnemyRecordTable + FLD16(rec, 0x1A) * 210);
            }
        } else if ((s4 & 0xFFFF) < (v & 0xFFFF)) {
            FLD16(rec, 0x18) = v - s4;
        } else if ((u16)IsEnemyRecordMarkNot27((FileSlot *)f) == 0) {
            FLD16(rec, 0x18) = 1;
            if ((u16)IsOtherObjectFlagged((FileSlot *)f) == 0 && GetBossObject() == NULL) {
                FLD32(o, 0x58) = FLD32(o, 0x58) | 0x10000;
                ClampEnemyCounter();
            }
        } else {
            FLD16(rec, 0x18) = 0;
        }
    }
    FLD32(o, 0x58) = FLD32(o, 0x58) & 0xEFFFFFFF;
    v = FLD16(rec, 0x18);
    StartScreenFlash(1, 0xA, 0x40, 0x80, 0, v < 0x80 ? (0x80 - v) & 0xFF : 0, 0, 0);
    if (!(FLD32(o, 0x58) & 0x40000) && (kind_ & 0xFF) != 2) {
        FLD16(m, 0x20) = FLD16(o, 0x7C);
        FLD16(m, 0x22) = FLD16(o, 0x7E);
        FLD16(m, 0x24) = FLD16(o, 0x80);
    } else {
        FLD16(m, 0x20) = 0;
        FLD16(m, 0x22) = 0;
        FLD16(m, 0x24) = 0;
    }
    FLD16(o, 0x7C) = 0;
    FLD16(o, 0x7E) = 0;
    FLD16(o, 0x80) = 0;
    SetNearClipDistance((u32)f);
    SetHudRightPicture(FLD32((u8 *)D_800D1FC0, rec[8] * 12));
    if ((s16)FLD16(o, 0x84) == 0xEE) {
        kind = 0;
    }
    if (FLD16(rec, 0x18) == 0) {
        o[0x56] = 2;
        FLD16(f, 0x32) = 0x1B;
    } else if ((kind & 0xFF) == 2) {
        o[0x56] = 0;
        FLD16(f, 0x32) = s6;
    } else if (FLD32(o, 0x58) & 0x100000) {
        o[0x56] = 0;
        FLD32(o, 0x58) = FLD32(o, 0x58) & 0xFFEFFFFF;
        FLD16(f, 0x32) = 0x1C;
    } else {
        s32 half = (s16)FLD16(o, 0x5C);

        half = half / 2;
        if ((s32)(s4 & 0xFFFF) < half && (kind & 0xFF) != 1) {
            u32 st = FLD16(f, 0x32);

            if (st == 6) {
                FLD16(m, 0x12) = FLD16(m, 0x12) + 0xC8;
            } else if (st == 7) {
                FLD16(m, 0x12) = FLD16(m, 0x12) - 0xC8;
            }
            FLD16(f, 0x32) = 0x27;
            if ((s16)FLD16(o, 0x84) == -1) {
                FLD16(o, 0x84) = 1;
                GetKindRecordHalfword(0x1C, rec[0x1A]);
            }
            o[0x56] = 1;
        } else {
            FLD16(f, 0x32) = 0x26;
            if ((s16)FLD16(o, 0x84) == -1) {
                FLD16(o, 0x84) = 1;
                GetKindRecordHalfword(0x1B, rec[0x1A]);
            }
            o[0x56] = 1;
        }
    }
    if ((s7 & 0xFFFF) == 1) {
        FLD16(f, 0x32) = 0x1C;
    }
    return 1;
}

// 0x800C6FEC
/* Per frame bookkeeping of an enemy object `o` (probably): counts down the timers (halfword 0xB6 -> ClearWalkerNodes when it ends,
 * halfword 0xB8, byte 0x65, halfword 0xAC), runs the type specific hooks (record type 0x2C: SetEncounterPointer, 0x2A / 0x30:
 * SetEncounterSlot), measures the distance to the target `tgt` (o+0x4C, GetGroundDistanceShifted / GetGroundDistance) and the two angles to it (+0x50,
 * +0x52) and sets the awareness flags: 0x10 / 0x2 (target close or in the view cone: flag 2 is cleared outside the near zone when
 * the angle is in the front cone), the range class in 0xE0 (none below 0x401, 0x20 within the record range halfword 0x10, 0x40
 * up to 0x3C00, 0x60 beyond) and clears 0x800. */
void UpdateEnemyTimers(FileSlot *f, u8 *o, u8 *tgt, u8 *pos)
{
    u8 *rec = (u8 *)FLD32(o, 0x34);
    u32 v1;
    s32 d;
    s32 r;
    u32 flags;
    Vec3 tmp;

    if (FLD16(o, 0xB6) != 0) {
        FLD16(o, 0xB6) = FLD16(o, 0xB6) - 1;
        if (FLD16(o, 0xB6) == 0) {
            ClearWalkerNodes(o);
        }
    }
    if (FLD16(o, 0xB8) != 0) {
        FLD16(o, 0xB8) = FLD16(o, 0xB8) - 1;
    }
    if (o[0x65] != 0) {
        o[0x65] = o[0x65] - 1;
    }
    v1 = FLD16(rec, 0x14);
    if (v1 == 0x2C) {
        SetEncounterPointer(f);
    } else if (v1 == 0x2A || v1 == 0x30) {
        SetEncounterSlot(f);
    }
    if (FLD16(o, 0xAC) != 0) {
        FLD16(o, 0xAC) = FLD16(o, 0xAC) - 1;
    }
    FLD32(o, 0x4C) = GetGroundDistanceShifted(tgt, pos);
    if ((s32)FLD32(o, 0x4C) < 0x5000) {
        r = GetGroundDistance((const Vec3 *)tgt, (const Vec3 *)pos, &tmp);
        FLD32(o, 0x4C) = r;
        FLD16(o, 0x50) = GetAngleToTarget(tgt, pos);
        FLD16(o, 0x52) = GetAngleToTarget(pos, tgt);
        v1 = FLD32(o, 0x58);
        d = (s32)FLD32(o, 0x4C);
        FLD32(o, 0x58) = v1 | 0x10;
        if (d >= 0x800 && (u16)(FLD16(o, 0x50) - 0x3DE) < 0x845) {
            FLD32(o, 0x58) = FLD32(o, 0x58) & ~2;
        } else {
            FLD32(o, 0x58) = v1 | 0x12;
        }
    }
    d = (s32)FLD32(o, 0x4C);
    flags = FLD32(o, 0x58);
    if (d < 0x401) {
        flags = flags & ~0xE0;
    } else if (!((s32)FLD16(rec, 0x10) < d)) {
        flags = (flags & ~0xE0) | 0x20;
    } else if (d < 0x3C01) {
        flags = (flags & ~0xE0) | 0x40;
    } else {
        flags = (flags & ~0xE0) | 0x60;
    }
    FLD32(o, 0x58) = flags;
    FLD32(o, 0x58) = FLD32(o, 0x58) & ~0x800;
}

// 0x800C722C
/* Probably tests whether the model of an enemy is not ready yet: in game modes 0, 0x10 and 0x11 it returns 1 when the entry of the
 * model list word OverlayLoadArea[halfword 0x2A] has the low nibble 0xF, when the model (record type 0x14) is not loaded, or when the
 * halfwords 0x28 and 0x2A of `m` differ; else 0. Other modes give 0. */
u32 IsEnemyModelNotReady(void *unused, s16 *m, u8 *rec)
{
    u32 c = CurrentLevelNumber[0];

    if (c != 0 && !((u32)(c - 0x10) < 2)) {
        return 0;
    }
    if ((((u32 *)OverlayLoadArea)[m[0x2A / 2]] & 0xF) == 0xF) {
        return 1;
    }
    if (GetModelEntry(FLD16(rec, 0x14)) == NULL) {
        return 1;
    }
    if (m[0x28 / 2] != m[0x2A / 2]) {
        return 1;
    }
    return 0;
}

// 0x800C72C0
/* In state 0x19 of the slot releases the block of the record `r` (field 0x38 via ResetAndActivateActor) and returns 1; else returns 0. */
u32 ReleaseEnemyBlock(FileSlot *slot, u8 *r)
{
    if (FLD16(slot, 0x32) == 0x19) {
        if (FLD32(r, 0x38) != 0) {
            u8 *blk = (u8 *)FLD32(r, 0x38);

            FLD32(r, 0x38) = 0;
            ResetAndActivateActor(blk);
        }
        return 1;
    }
    return 0;
}

// 0x800C7318
/* In state 0x1A of the slot creates the block of the record `r` (ReleaseFirstActiveActor, byte 0xA = MapCommandCodeToValue of the type halfword 0x14
 * of `rec`) when it does not exist and goes to state 0x1B. Returns 0 when the block cannot be created, else 1. */
u32 CreateEnemyBlock(FileSlot *slot, u8 *r, u8 *rec)
{
    if (FLD16(slot, 0x32) == 0x1A) {
        if (FLD32(r, 0x38) == 0) {
            FLD32(r, 0x38) = (u32)ReleaseFirstActiveActor();
            ((u8 *)FLD32(r, 0x38))[0xA] = MapCommandCodeToValue(FLD16(rec, 0x14));
            if (FLD32(r, 0x38) == 0) {
                return 0;
            }
        }
        FLD16(slot, 0x32) = 0x1B;
    }
    return 1;
}

// 0x800C73B4
/* Switches an enemy to its alert reaction (state 0x24 / 0x25 by EnemyAlertMode = 1 / 2) when it is calm: needs none of the flags 0x20
 * / 0x80 / 0x280000, a distance of at most 0x300 to the player, both angles (+0x50, +0x52) outside the front cone and `mode`
 * different from 1; remembers byte 0x57 in halfword 0x68 and the old state in halfword 0x66. */
void TriggerEnemyAlert(FileSlot *f, u8 *o, u32 mode)
{
    u32 a3 = EnemyAlertMode;
    u32 flags;

    if (!((a3 - 1) < 2)) {
        return;
    }
    flags = FLD32(o, 0x58);
    if ((flags & 0xB0) >> 5) {
        return;
    }
    if ((mode & 0xFFFF) == 1) {
        return;
    }
    if (flags & 0x280000) {
        return;
    }
    if (!((s32)FLD32(o, 0x4C) < 0x301)) {
        return;
    }
    if ((u16)(FLD16(o, 0x50) - 0x3DE) < 0x845) {
        return;
    }
    if ((u16)(FLD16(o, 0x52) - 0x3DE) < 0x845) {
        return;
    }
    FLD16(o, 0x68) = o[0x57];
    FLD16(o, 0x66) = FLD16(f, 0x32);
    if (a3 == 1) {
        FLD16(f, 0x32) = 0x24;
    } else if (a3 == 2) {
        FLD16(f, 0x32) = 0x25;
    }
}

// 0x800C7480
/* Ends the "attack ready" flag 0x1000000 of an enemy (when none of the flags 0x20 / 0x80 is set): clears it, sets byte 0x57 to 0x34,
 * byte 0x64 to 0, state 0x1C and calls BreakObjectIntoDebris(o, o, 4). Returns 1 (0 when the flags 0x20 / 0x80 block it). */
u32 EndEnemyAttackReady(FileSlot *f, u8 *o)
{
    u32 flags = FLD32(o, 0x58);

    if (flags & 0x1000000) {
        if ((flags & 0xB0) >> 5) {
            return 0;
        }
        FLD32(o, 0x58) = flags & 0xFEFFFFFF;
        o[0x57] = 0x34;
        o[0x64] = 0;
        FLD16(f, 0x32) = 0x1C;
        BreakObjectIntoDebris(o, o, 4);
    }
    return 1;
}

// 0x800C74F4
/* Marks the cleanup of the boss helper: when `o` is the object BossObject points to (GetBossObject) and the counter BossCounter
 * is 1 it resets the three globals and EnemyCounter to -1 and returns 1; otherwise it stores the counter into halfword 0x1A of `o`
 * when it is positive. Returns 0 in all other cases. */
u32 CleanupBossHelper(void *unused, u8 *o)
{
    u32 r;

    if (o != GetBossObject()) {
        return 0;
    }
    r = GetBossCounter();
    if ((r & 0xFFFF) == 1) {
        SetBossValue(0);
        SetBossCounter(0);
        SetBossObject(0);
        EnemyCounter = -1;
        return 1;
    }
    GetBossValue();
    if ((s16)r > 0) {
        FLD16(o, 0x1A) = r;
    }
    return 0;
}

// 0x800C7584
/* Returns the global counter BossCounter. */
u32 GetBossCounter(void)
{
    return BossCounter;
}

// 0x800C7594
/* Sets the global counter BossCounter. */
void SetBossCounter(int v)
{
    BossCounter = v;
}

// 0x800C75A4
/* Sets the global value BossValue. */
void SetBossValue(int v)
{
    BossValue = v;
}

// 0x800C75B4
/* Returns the global value BossValue. */
int GetBossValue(void)
{
    return BossValue;
}
