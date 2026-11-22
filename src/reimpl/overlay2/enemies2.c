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
 * the flags 0x1 / 0x100, and by the game mode CurrentLevelNumber (0x12: the global SharedBossHitPoints gets the record halfword 0x18 minus a share
 * of it by Var(0x83) and the flag 0x2000000), by the record type halfword 0x14 (0x2D: flag 0x4000000; 0x35: halfword 0x84 = 0xFD
 * and flag 0x1000000, else 0x84 = -1; 0x29: flag 0x800000) and by the record flag 0x40 of halfword 0x16 (flag 0x40000 and halfword
 * 0xB2 = 0x800, else the position y of `p` gets 0x800 and GetMessageVerticalOffset is asked). Also sets the record angles (0x400 / 0x2800)
 * and stores GetKindRecordHalfword(4, record byte 0x1A) in halfword 0x5E. */
void InitEnemyObject(void *arg0, EnemyObj *o, Actor *p)
{
    EnemyRec *rec;
    u32 v;
    s32 t;

    o->stateFlags = 0;
    o->timerC = 0;
    o->stateFlags = o->stateFlags | 1;
    p->rotY = 0;
    o->turnSpeed = 0x80;
    o->kind = 0;
    o->prevNode = 0xFF;
    o->node = 0xFF;
    o->action = 0;
    o->alert = 0;
    o->pathCell = 0;
    o->counter = 0;
    MarkEnemyInRound2(arg0, o);
    o->timerA = 0;
    o->timerB = 0;
    o->stateFlags = o->stateFlags | 0x100;
    rec = P32_GET(o->data);
    if (CurrentLevelNumber[0] == 0x12) {
        SharedBossHitPoints = rec->hp;
        t = GlobalByteTable[0x83] * rec->hp;
        SharedBossHitPoints = rec->hp - t / 4;
        if ((s16)SharedBossHitPoints > (s32)(rec->hp << 1)) {
            SharedBossHitPoints = 0;
        }
        o->stateFlags = o->stateFlags | 0x2000000;
    }
    if (rec->model == 0x2D) {
        o->stateFlags = o->stateFlags | 0x4000000;
    }
    o->maxHp = FLD16((u8 *)P32_GET(o->data), 0x18);
    if (rec->flags & 0x40) {
        o->fxOffZ = 0x800;
        o->fxOffX = 0;
        o->fxOffY = 0;
        o->stateFlags = o->stateFlags | 0x40000;
    } else {
        o->fxOffX = 0;
        o->fxOffY = 0;
        o->fxOffZ = 0;
        p->y = 0x800;
        GetMessageVerticalOffset((const u8 *)P32_GET(p->tile), (u32)p->x, (u32)p->z);
    }
    if (rec->model == 0x35) {
        o->curAnim = 0xFD;
        o->stateFlags = o->stateFlags | 0x1000000;
    } else {
        o->curAnim = -1;
        o->stateFlags = o->stateFlags & 0xFEFFFFFF;
    }
    o->stateFlags = o->stateFlags & 0xFFFFEFFF;
    v = rec->type;
    if (v >= 0x1A) {
        u32 c = CurrentLevelNumber[0];

        if (c == 0 || (u32)(c - 0x10) < 2) {
            (rec->type = v - 0x1A);
        }
    }
    o->stateWord = 0;
    o->lastStateWord = 0;
    rec->unused12 = 0x400;
    rec->range = 0x2800;
    o->knockX = 0;
    o->knockY = 0;
    o->knockZ = 0;
    o->stateFlags = o->stateFlags & 0xFFBFFFFF;
    if (rec->model == 0x29) {
        o->stateFlags = o->stateFlags | 0x800000;
    } else {
        o->stateFlags = o->stateFlags & 0xFF7FFFFF;
    }
    (o->anim = GetKindRecordHalfword(4, rec->b1A));
}

// 0x800C6AA4
/* Returns 1 when some other object (not `self`) of the list ObjectQueue satisfies GetSlotObjectFlag5A, else 0. */
u32 IsOtherObjectFlagged(FileSlot *self)
{
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    u8 *node = (u8 *)P32_GET(lst->head);

    P32_SET_U32(lst->cur, (u32)(uptr)node);
    while (node != NULL) {
        if (node != (u8 *)self && (u16)GetSlotObjectFlag5A((FileSlot *)node) == 1) {
            return 1;
        }
        lst = (SlotList *)(u8 *)P32_GET(ObjectQueue);
        if (((u32)(uptr)P32_GET(lst->cur)) != 0) {
            P32_SET_U32(lst->cur, FLD32((u8 *)P32_GET(lst->cur), 0));
        }
        node = (u8 *)(uptr)(u32)FLD32((u8 *)P32_GET(ObjectQueue), 8);
    }
    return 0;
}

// 0x800C6B58
/* State routine of an enemy that was hit (probably): pops two values from the state stack (the damage `s4` and the follow-up state
 * `s6`), accounts the damage into the record halfword 0x18 (a boss with 0x3E8 hit points is immune; with SharedBossHitPoints for the
 * two flag case 0x12000000, which also resets the wave records through InitRingEntries; otherwise the record points drop, 0 points
 * kill the enemy (state 0x1B, byte 0x56 = 2), a hit at less than half of the health (halfword 0x5C) or by kind 1 gives state 0x26 /
 * 0x27 (0x27 shoves the angle by +-0xC8 in states 6 / 7) and animation GetKindRecordHalfword(0x1C / 0x1B), the flag 0x100000 plays back
 * to state 0x1C). Shows the flash (StartScreenFlash), passes the move offsets (+0x7C..0x80) to `m` and updates the near clip / palette.
 * Returns 0 when the enemy is already dead (byte 0x56 at least 2: state 0x1C), else 1. */
u32 EnemyHitState(Fsm *f, Actor *m, EnemyObj *o, EnemyRec *rec, u32 kind_)
{
    u32 tmp = f->sp;
    u32 s4;
    u32 s6;
    u32 s7;
    u32 a1v;
    u32 kind;
    MocapObj *scene = (MocapObj *)P32_GET(o->block);
    u32 v;
    s32 vv;
    u32 flags;

    f->sp = tmp - 1;
    s4 = FLD16(f, 0xC + ((tmp - 1) & 0xFFFF) * 4);
    f->sp = tmp - 2;
    s6 = FLD16(f, 0xC + ((tmp - 2) & 0xFFFF) * 4);
    a1v = scene->animId;
    s7 = 0;
    if (a1v == 0xE5 || a1v == 0xE0) {
        s7 = 1;
    }
    kind = kind_ & 0xFF;
    if (o->stateFlags & 0x2000) {
        s4 = rec->hp;
    }
    if ((u16)s4 != 0) {
        if ((u16)IsBossType(o) == 0) {
            o->alert = o->alert + 0x3C;
            if (o->alert >= 0xC9) {
                o->alert = 0x190;
            }
        }
    }
    if (o->counter >= 2) {
        f->state = 0x1C;
        return 0;
    }
    v = rec->hp;
    if (v != 0x3E8) {
        flags = o->stateFlags;
        if ((flags & 0x12000000) == 0x12000000) {
            vv = (s16)SharedBossHitPoints;
            if ((s32)(s4 & 0xFFFF) < vv) {
                SharedBossHitPoints = vv - s4;
            } else {
                o->stateFlags = flags & 0xFDFFFFFF;
                SharedBossHitPoints = 0;
                InitRingEntries(ENEMY_LEVEL_REC(rec->type));
            }
        } else if ((s4 & 0xFFFF) < (v & 0xFFFF)) {
            rec->hp = v - s4;
        } else if ((u16)IsEnemyRecordMarkNot27((FileSlot *)f) == 0) {
            rec->hp = 1;
            if ((u16)IsOtherObjectFlagged((FileSlot *)f) == 0 && GetBossObject() == NULL) {
                o->stateFlags = o->stateFlags | 0x10000;
                ClampEnemyCounter();
            }
        } else {
            rec->hp = 0;
        }
    }
    o->stateFlags = o->stateFlags & 0xEFFFFFFF;
    v = rec->hp;
    StartScreenFlash(1, 0xA, 0x40, 0x80, 0, v < 0x80 ? (0x80 - v) & 0xFF : 0, 0, 0);
    if (!(o->stateFlags & 0x40000) && (kind_ & 0xFF) != 2) {
        m->pushX = (u16)o->knockX;
        m->pushY = o->knockY;
        m->pushZ = (u16)o->knockZ;
    } else {
        m->pushX = 0;
        m->pushY = 0;
        m->pushZ = 0;
    }
    o->knockX = 0;
    o->knockY = 0;
    o->knockZ = 0;
    SetNearClipDistance((u32)(uptr)f);
    SetHudRightPicture(FLD32((u8 *)EnemyHudPictureTable, rec->b08 * 12));
    if (o->curAnim == 0xEE) {
        kind = 0;
    }
    if (rec->hp == 0) {
        o->counter = 2;
        f->state = 0x1B;
    } else if ((kind & 0xFF) == 2) {
        o->counter = 0;
        f->state = s6;
    } else if (o->stateFlags & 0x100000) {
        o->counter = 0;
        o->stateFlags = o->stateFlags & 0xFFEFFFFF;
        f->state = 0x1C;
    } else {
        s32 half = (s16)o->maxHp;

        half = half / 2;
        if ((s32)(s4 & 0xFFFF) < half && (kind & 0xFF) != 1) {
            u32 st = f->state;

            if (st == 6) {
                m->rotY = (u16)m->rotY + 0xC8;
            } else if (st == 7) {
                m->rotY = (u16)m->rotY - 0xC8;
            }
            f->state = 0x27;
            if (o->curAnim == -1) {
                o->curAnim = 1;
                GetKindRecordHalfword(0x1C, rec->b1A);
            }
            o->counter = 1;
        } else {
            f->state = 0x26;
            if (o->curAnim == -1) {
                o->curAnim = 1;
                GetKindRecordHalfword(0x1B, rec->b1A);
            }
            o->counter = 1;
        }
    }
    if ((s7 & 0xFFFF) == 1) {
        f->state = 0x1C;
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
void UpdateEnemyTimers(FileSlot *f, EnemyObj *o, u8 *tgt, u8 *pos)
{
    EnemyRec *rec = P32_GET(o->data);
    u32 v1;
    s32 d;
    s32 r;
    u32 flags;
    Vec3 tmp;

    if (o->timerA != 0) {
        o->timerA = o->timerA - 1;
        if (o->timerA == 0) {
            ClearWalkerNodes((EnemyObj *)o);
        }
    }
    if (o->timerB != 0) {
        o->timerB = o->timerB - 1;
    }
    if (o->timerC != 0) {
        o->timerC = o->timerC - 1;
    }
    v1 = rec->model;
    if (v1 == 0x2C) {
        SetEncounterPointer(f);
    } else if (v1 == 0x2A || v1 == 0x30) {
        SetEncounterSlot(f);
    }
    if (o->alert != 0) {
        o->alert = o->alert - 1;
    }
    o->dist = GetGroundDistanceShifted(tgt, pos);
    if (o->dist < 0x5000) {
        r = GetGroundDistance((const Vec3 *)tgt, (const Vec3 *)pos, &tmp);
        o->dist = r;
        o->goalAngle = GetAngleToTarget((EnemyObj *)tgt, pos);
        o->targetAngle = GetAngleToTarget((EnemyObj *)pos, tgt);
        v1 = o->stateFlags;
        d = o->dist;
        o->stateFlags = v1 | 0x10;
        if (d >= 0x800 && (u16)((u16)o->goalAngle - 0x3DE) < 0x845) {
            o->stateFlags = o->stateFlags & ~2;
        } else {
            o->stateFlags = v1 | 0x12;
        }
    }
    d = o->dist;
    flags = o->stateFlags;
    if (d < 0x401) {
        flags = flags & ~0xE0;
    } else if (!((s32)rec->range < d)) {
        flags = (flags & ~0xE0) | 0x20;
    } else if (d < 0x3C01) {
        flags = (flags & ~0xE0) | 0x40;
    } else {
        flags = (flags & ~0xE0) | 0x60;
    }
    o->stateFlags = flags;
    o->stateFlags = o->stateFlags & ~0x800;
}

// 0x800C722C
/* Probably tests whether the model of an enemy is not ready yet: in game modes 0, 0x10 and 0x11 it returns 1 when the entry of the
 * model list word OverlayLoadArea[halfword 0x2A] has the low nibble 0xF, when the model (record type 0x14) is not loaded, or when the
 * halfwords 0x28 and 0x2A of `m` differ; else 0. Other modes give 0. */
u32 IsEnemyModelNotReady(void *unused, EnemyObj *m, EnemyRec *rec)
{
    u32 c = CurrentLevelNumber[0];

    if (c != 0 && !((u32)(c - 0x10) < 2)) {
        return 0;
    }
    if ((((u32 *)OverlayLoadArea)[(s16)m->prevCell] & 0xF) == 0xF) {
        return 1;
    }
    if (GetModelEntry(rec->model) == NULL) {
        return 1;
    }
    if ((s16)m->cell != (s16)m->prevCell) {
        return 1;
    }
    return 0;
}

// 0x800C72C0
/* In state 0x19 of the slot releases the block of the record `r` (field 0x38 via ResetAndActivateActor) and returns 1; else returns 0. */
u32 ReleaseEnemyBlock(Fsm *slot, EnemyObj *r)
{
    if (slot->state == 0x19) {
        if (((u32)(uptr)P32_GET(r->block)) != 0) {
            u8 *blk = (u8 *)P32_GET(r->block);

            P32_SET_U32(r->block, 0);
            ResetAndActivateActor((MocapObj *)blk);
        }
        return 1;
    }
    return 0;
}

// 0x800C7318
/* In state 0x1A of the slot creates the block of the record `r` (ReleaseFirstActiveActor, byte 0xA = MapCommandCodeToValue of the type halfword 0x14
 * of `rec`) when it does not exist and goes to state 0x1B. Returns 0 when the block cannot be created, else 1. */
u32 CreateEnemyBlock(Fsm *slot, EnemyObj *r, EnemyRec *rec)
{
    if (slot->state == 0x1A) {
        if (((u32)(uptr)P32_GET(r->block)) == 0) {
            P32_SET_U32(r->block, (u32)(uptr)ReleaseFirstActiveActor());
            ((MocapObj *)P32_GET(r->block))->scaleIdx = MapCommandCodeToValue(rec->model);
            if (((u32)(uptr)P32_GET(r->block)) == 0) {
                return 0;
            }
        }
        slot->state = 0x1B;
    }
    return 1;
}

// 0x800C73B4
/* Switches an enemy to its alert reaction (state 0x24 / 0x25 by EnemyAlertMode = 1 / 2) when it is calm: needs none of the flags 0x20
 * / 0x80 / 0x280000, a distance of at most 0x300 to the player, both angles (+0x50, +0x52) outside the front cone and `mode`
 * different from 1; remembers byte 0x57 in halfword 0x68 and the old state in halfword 0x66. */
void TriggerEnemyAlert(Fsm *f, EnemyObj *o, u32 mode)
{
    u32 a3 = EnemyAlertMode;
    u32 flags;

    if (!((a3 - 1) < 2)) {
        return;
    }
    flags = o->stateFlags;
    if ((flags & 0xB0) >> 5) {
        return;
    }
    if ((mode & 0xFFFF) == 1) {
        return;
    }
    if (flags & 0x280000) {
        return;
    }
    if (!(o->dist < 0x301)) {
        return;
    }
    if ((u16)((u16)o->goalAngle - 0x3DE) < 0x845) {
        return;
    }
    if ((u16)(o->targetAngle - 0x3DE) < 0x845) {
        return;
    }
    o->savedAction = o->action;
    o->savedState = f->state;
    if (a3 == 1) {
        f->state = 0x24;
    } else if (a3 == 2) {
        f->state = 0x25;
    }
}

// 0x800C7480
/* Ends the "attack ready" flag 0x1000000 of an enemy (when none of the flags 0x20 / 0x80 is set): clears it, sets byte 0x57 to 0x34,
 * byte 0x64 to 0, state 0x1C and calls BreakObjectIntoDebris(o, o, 4). Returns 1 (0 when the flags 0x20 / 0x80 block it). */
u32 EndEnemyAttackReady(Fsm *f, EnemyObj *o)
{
    u32 flags = o->stateFlags;

    if (flags & 0x1000000) {
        if ((flags & 0xB0) >> 5) {
            return 0;
        }
        o->stateFlags = flags & 0xFEFFFFFF;
        o->action = 0x34;
        o->step = 0;
        f->state = 0x1C;
        BreakObjectIntoDebris(o, o, 4);
    }
    return 1;
}

// 0x800C74F4
/* Marks the cleanup of the boss helper: when `o` is the object BossObject points to (GetBossObject) and the counter BossCounter
 * is 1 it resets the three globals and EnemyCounter to -1 and returns 1; otherwise it stores the counter into halfword 0x1A of `o`
 * when it is positive. Returns 0 in all other cases. */
u32 CleanupBossHelper(void *unused, EnemyObj *o)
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
        o->velY = r;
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
