/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp */
/* OVERLAY2.OVL 0x800C604C-0x800CF...: world graph and enemy script commands, actor and particle helpers, hit effects. */
#include "ovl2.h"

// 0x800C604C
/* Adds the node number `id` to the four neighbour bytes (+0xA..+0xD, 0xFF = free) of the 16 byte graph node `e` unless it is
 * already listed. Returns 1 when the node is (now) listed, 0 when all four neighbour slots are taken. */
u32 AddGraphNeighbour(u32 id, u8 *e)
{
    u32 v = id & 0xFF;

    if (e[0xA] == v || e[0xB] == v || e[0xC] == v || e[0xD] == v) {
        return 1;
    }
    if (e[0xA] == 0xFF) {
        e[0xA] = id;
        return 1;
    }
    if (e[0xB] == 0xFF) {
        e[0xB] = id;
        return 1;
    }
    if (e[0xC] == 0xFF) {
        e[0xC] = id;
        return 1;
    }
    if (e[0xD] == 0xFF) {
        e[0xD] = id;
        return 1;
    }
    return 0;
}

// 0x800C60D4
/* Makes the node graph of a world object symmetric: every neighbour link a -> b is mirrored as b -> a (AddGraphNeighbour) for the
 * nodes 0.. (halfword 0x210) of the 16 byte node table at +0x244. */
void MakeNodeGraphSymmetric(u8 *world)
{
    u32 i;
    u32 k;
    u8 *e;

    if (FLD16(world, 0x210) == 0) {
        return;
    }
    i = 0;
    do {
        e = (u8 *)FLD32(world, 0x244) + (i & 0xFF) * 16;
        for (k = 0xA; k <= 0xD; k++) {
            if (e[k] != 0xFF) {
                AddGraphNeighbour(i & 0xFF, (u8 *)FLD32(world, 0x244) + e[k] * 16);
            }
        }
        i++;
    } while ((i & 0xFF) < FLD16(world, 0x210));
}

// 0x800C61D0
/* Sets up the world object after loading: builds the symmetric node graph (MakeNodeGraphSymmetric), clears D_800D3E30 / LastNumberedGraph,
 * runs UpdateLevelState, resets EnemyCounter to -1 and creates the enemies (CreateEnemyFromChunk) from the last record (halfword 0x212 =
 * count) down to the first. */
void InitWorldAfterLoad(MapObj *world)
{
    s32 idx;

    MakeNodeGraphSymmetric((u8 *)world);
    D_800D3E30 = 0;
    LastNumberedGraph = NULL;
    UpdateLevelState();
    idx = FLD16(world, 0x212);
    EnemyCounter = -1;
    if ((s16)idx > 0) {
        do {
            idx = idx - 1;
            CreateEnemyFromChunk(ObjectQueue, world, idx & 0xFFFF);
        } while ((s16)idx > 0);
    }
}

// 0x800C625C
/* Returns 1 when the enemy record number `idx` exists in the world object (below the count at +0x212). */
u32 EnemyRecordExists(u8 *world, void *unused, u32 idx)
{
    return (idx & 0xFFFF) < FLD16(world, 0x212);
}

// 0x800C626C
/* Script command: adds cmd[2] to the activity byte 9 of the enemy record cmd[1]; when it reaches 0x80 (from below) the enemy is
 * created (CreateEnemyFromChunk) or, when it exists, put in state 0x1A. Returns 3. */
int ScriptEnemyActivityAdd(const u8 *cmd, Fsm *f)
{
    u8 *world = (u8 *)FLD32(f->obj, 0x10);
    u8 *p;
    u32 old;
    u8 *e;

    if (!EnemyRecordExists(world, f->obj, cmd[1])) {
        return 3;
    }
    p = (u8 *)FLD32(world, 0x238) + cmd[1] * 36;
    old = p[9];
    p[9] = old + cmd[2];
    e = (u8 *)FLD32(p, 0);
    if (p[9] < 0x80) {
        return 3;
    }
    if (old < 0x80) {
        if (e != NULL) {
            FLD16(e, 0x32) = 0x1A;
        } else {
            CreateEnemyFromChunk(ObjectQueue, (MapObj *)world, cmd[1]);
        }
    }
    return 3;
}

// 0x800C6340
/* Script command: subtracts cmd[2] from the activity byte 9 of the enemy record cmd[1]; when it falls below 0x80 (from above)
 * a living enemy is put in state 0x19. Returns 3. */
int ScriptEnemyActivitySub(const u8 *cmd, Fsm *f)
{
    u8 *world = (u8 *)FLD32(f->obj, 0x10);
    u8 *p;
    u32 old;
    u8 *e;

    if (!EnemyRecordExists(world, f->obj, cmd[1])) {
        return 3;
    }
    p = (u8 *)FLD32(world, 0x238) + cmd[1] * 36;
    old = p[9];
    e = (u8 *)FLD32(p, 0);
    p[9] = old - cmd[2];
    if (e == NULL) {
        return 3;
    }
    if (p[9] >= 0x80) {
        return 3;
    }
    if (old < 0x80) {
        return 3;
    }
    FLD16(e, 0x32) = 0x19;
    return 3;
}

// 0x800C63F0
/* Script command: sets the activity byte 9 of the enemy record cmd[1] to cmd[2]; crossing 0x80 upwards creates the enemy or
 * puts it in state 0x1A, crossing it downwards puts a living enemy in state 0x19. Returns 3. */
int ScriptEnemyActivitySet(const u8 *cmd, Fsm *f)
{
    u8 *world = (u8 *)FLD32(f->obj, 0x10);
    u8 *p;
    u32 old;
    u8 *e;

    if (!EnemyRecordExists(world, f->obj, cmd[1])) {
        return 3;
    }
    p = (u8 *)FLD32(world, 0x238) + cmd[1] * 36;
    old = p[9];
    p[9] = cmd[2];
    e = (u8 *)FLD32(p, 0);
    if (p[9] < 0x80) {
        if (old < 0x80) {
            return 3;
        }
        if (e != NULL) {
            FLD16(e, 0x32) = 0x19;
        }
        return 3;
    }
    if (old < 0x80) {
        if (e != NULL) {
            FLD16(e, 0x32) = 0x1A;
        } else {
            CreateEnemyFromChunk(ObjectQueue, (MapObj *)world, cmd[1]);
        }
    }
    return 3;
}

// 0x800C64CC
/* Script command: puts the living enemy of the record cmd[1] at the position stored in the words 0x14..0x1C of the script
 * object itself. Returns 3. */
int ScriptMoveEnemyToScriptObject(const u8 *cmd, Fsm *f)
{
    u8 *world = (u8 *)FLD32(f->obj, 0x10);
    u8 *e;
    u8 *dst;

    if (!EnemyRecordExists(world, f->obj, cmd[1])) {
        return 3;
    }
    e = (u8 *)FLD32((u8 *)FLD32(world, 0x238) + cmd[1] * 36, 0);
    if (e != NULL) {
        dst = (u8 *)FLD32(e, 0x38);
        FLD32(dst, 0) = FLD32(f->obj, 0x14);
        FLD32(dst, 4) = FLD32(f->obj, 0x18);
        FLD32(dst, 8) = FLD32(f->obj, 0x1C);
    }
    return 3;
}

// 0x800C6588
/* Condition test for the enemy record `p` with its slot `a1`: mode 0 -> a1 != 0, 1 -> a1 == 0, 2 -> activity byte 9 >= 0x80,
 * 3 -> byte 9 < 0x80, 4 -> halfword 0x18 == 0, 5 -> halfword 0x18 != 0; other modes give 1. */
u32 TestEnemyRecord(u32 mode, u32 a1, u8 *p)
{
    switch (mode & 0xFFFF) {
    case 0:
        return a1 != 0;
    case 1:
        return a1 == 0;
    case 2:
        return p[9] >> 7;
    case 3:
        return p[9] < 0x80;
    case 4:
        return FLD16(p, 0x18) == 0;
    case 5:
        return FLD16(p, 0x18) != 0;
    default:
        return 1;
    }
}

// 0x800C65FC
/* Script command (condition): tests the enemy record cmd[1] with the mode cmd[2] (TestEnemyRecord). Returns 3 when it holds,
 * else 1 (also 1 for an unknown record). */
int ScriptWaitEnemyTest(const u8 *cmd, Fsm *f)
{
    u8 *world = (u8 *)FLD32(f->obj, 0x10);
    u8 *p;

    if (!EnemyRecordExists(world, f->obj, cmd[1])) {
        return 1;
    }
    p = (u8 *)FLD32(world, 0x238) + cmd[1] * 36;
    if ((u16)TestEnemyRecord(cmd[2], FLD32(p, 0), p) != 0) {
        return 3;
    }
    return 1;
}

// 0x800C6688
/* Script command (condition): like ScriptWaitEnemyTest but returns 2 when the test holds, else 3 (3 also for an unknown record). */
int ScriptBranchEnemyTest(const u8 *cmd, Fsm *f)
{
    u8 *world = (u8 *)FLD32(f->obj, 0x10);
    u8 *p;

    if (!EnemyRecordExists(world, f->obj, cmd[1])) {
        return 3;
    }
    p = (u8 *)FLD32(world, 0x238) + cmd[1] * 36;
    if ((u16)TestEnemyRecord(cmd[2], FLD32(p, 0), p) != 0) {
        return 2;
    }
    return 3;
}

// 0x800C6714
/* Script command: removes every object of class 0x500 from the list ObjectQueue (RemoveEnemySlot first, then UnlinkSlot).
 * Returns 3. */
int ScriptRemoveAllEnemies(void)
{
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *next;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        next = (u8 *)FLD32(node, 0);
        if ((FLD16(node, 0x36) & 0xFF00) == 0x500) {
            RemoveEnemySlot((FileSlot *)node);
            UnlinkSlot((u32)ObjectQueue, node);
        }
        node = next;
    }
    return 3;
}

// 0x800C679C
/* Initialises a 4 byte ring entry: byte 0 = 0, byte 1 = 1, byte 2 = 9, byte 3 = 0xFF. */
void InitRingEntry(u8 *p)
{
    p[1] = 1;
    p[2] = 9;
    p[0] = 0;
    p[3] = 0xFF;
}

// 0x800C67BC
/* Initialises the four ring entries at +0x84, +0x4, +0x3E and +0x4C of a block (InitRingEntry). */
void InitRingEntries(void *rec)
{
    u8 *b = (u8 *)rec;

    InitRingEntry(b + 0x84);
    InitRingEntry(b + 0x4);
    InitRingEntry(b + 0x3E);
    InitRingEntry(b + 0x4C);
}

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

// 0x800C8428
/* Spawns the boss projectile effect 0x21 at the position `pos` lowered by 0x200 below the ground (GetMessageOffset): with the kind
 * 0x2A / 0x2C / 0x30 first sets the particle colour from the table BossParticleColours; marks the new slot's descriptor flag 0x80, puts it
 * into the list GameSlotList and remembers `pos` as the boss object (SetBossObject). */
void SpawnBossProjectileEffect(s32 *pos, u32 kind_)
{
    u32 kind = kind_ & 0xFFFF;
    u8 col[4];
    s32 vec[3];
    FileSlot *r;
    u8 *desc;
    const u8 *src = BossParticleColours;

    col[0] = src[0];
    col[1] = src[1];
    col[2] = src[2];
    col[3] = src[3];
    vec[0] = pos[0];
    vec[1] = pos[1];
    vec[2] = pos[2];
    vec[1] = MsgOffset3((const u8 *)pos[0x30 / 4], pos[0], pos[2]) - 0x200;
    if (kind == 0x30 || kind == 0x2A || kind == 0x2C) {
        SetParticleColour(col);
    }
    r = SpawnProjectile((Vehicle *)pos, 0, vec, 0x21);
    if (r != NULL) {
        desc = (u8 *)FLD32((u8 *)FLD32(r, 0x38), 0x44);
        FLD16(desc, 0xC) = FLD16(desc, 0xC) | 0x80;
        InsertSlotAtFront(GameSlotList, r);
    }
    SetBossObject((int)pos);
}

// 0x800C8528
/* Tells whether the enemy slot is a valid melee target (probably): needs one of the three words 0x10D8..0x10E0 of the player's
 * block to be set, then the enemy kinds (byte 0x57 minus 3) 0, 2..9, 36, 46 and 47 count. */
u32 IsValidMeleeTarget(FileSlot *s)
{
    u8 *o;
    u8 *p;
    u32 k;

    if (s == NULL) {
        return 0;
    }
    o = (u8 *)FLD32(s, 0x38);
    p = (u8 *)FLD32(o, 0x38);
    if (FLD32(p, 0x10D8) == 0 && FLD32(p, 0x10DC) == 0 && FLD32(p, 0x10E0) == 0) {
        return 0;
    }
    k = o[0x57] - 3;
    if (k < 0x30) {
        if (k == 0 || (k >= 2 && k <= 9) || k == 36 || k == 46 || k == 47) {
            return 1;
        }
    }
    return 0;
}

// 0x800C85B4
/* Tells whether the enemy slot is dead or unreachable (probably): NULL slots count, a positive halfword 0x11C4 in the player's block
 * with enemy state byte 0x57 == 0x20 counts; otherwise it is the byte 0x56 being at least 2. */
u32 IsEnemyDeadOrMissing(FileSlot *s)
{
    u8 *o;

    if (s == NULL) {
        return 1;
    }
    o = (u8 *)FLD32(s, 0x38);
    if ((s16)FLD16((u8 *)FLD32(o, 0x38), 0x11C4) > 0) {
        if (o[0x57] == 0x20) {
            return 1;
        }
    }
    return (o[0x56] < 2) ^ 1;
}

// 0x800C8604
/* Returns bit 7 of the activity byte 9 of the enemy record of the slot (0 for NULL). */
u16 GetEnemyActivityFlag(FileSlot *s)
{
    if (s == NULL) {
        return 0;
    }
    return ((u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x34))[9] >> 7;
}

// 0x800C8630
/* Returns the halfword 0x1E of the enemy record of `obj`. */
u32 GetEnemyRecordValue(void *obj)
{
    return FLD16((u8 *)FLD32(obj, 0x34), 0x1E);
}

// 0x800C8644
/* Picks the player's lock-on target (probably): among the enemies (class 0x500) of the list ObjectQueue that IsEnemyType21Or22 accepts,
 * are in one of the states 0x1B, 0x1C, 0x1E, 0x1F, 0x20, 0x24..0x27, are alive (byte 0x56 below 2, health > 0) and are not the
 * hero kinds 0xE5 / 0xE0, the one with the smallest distance word 0x4C (below 0x601). The current target (+0x60) is only replaced
 * when the new one is at least 0x97 closer; with no candidate the target is cleared. */
void PickLockOnTarget(Actor *a, Actor *unused)
{
    u8 *pl = (u8 *)a;
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *best = NULL;
    s32 bestd = 0x601;
    u8 *cur;
    u8 *o;
    u32 st;
    s32 diff;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if ((FLD16(node, 0x36) & 0xFF00) == 0x500 && (u16)IsEnemyType21Or22((FileSlot *)node) == 0) {
            st = FLD16(node, 0x32);
            if (st - 0x1B < 0xD && !(st == 0x1D || st == 0x21 || st == 0x22 || st == 0x23)) {
                o = (u8 *)FLD32(node, 0x38);
                if ((s32)FLD32(o, 0x4C) < bestd && o[0x56] < 2 && FLD16((u8 *)FLD32(o, 0x34), 0x18) != 0 &&
                    (u16)IsEnemyType21Or22((FileSlot *)node) == 0 && FLD16((u8 *)FLD32(o, 0x38), 2) != 0xE5 &&
                    FLD16((u8 *)FLD32(o, 0x38), 2) != 0xE0) {
                    best = node;
                    bestd = FLD32(o, 0x4C);
                }
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    cur = (u8 *)FLD32(pl, 0x60);
    if (cur == NULL) {
        FLD32(pl, 0x60) = (u32)best;
    } else if (best == NULL) {
        FLD32(pl, 0x60) = 0;
    } else {
        diff = (s32)FLD32((u8 *)FLD32(cur, 0x38), 0x4C) - (s32)FLD32((u8 *)FLD32(best, 0x38), 0x4C);
        if (diff > 0 && diff >= 0x97) {
            FLD32(pl, 0x60) = (u32)best;
        }
    }
}

// 0x800C8834
/* Returns 1 when the flag 0x1000 of the slot's object flag word is clear. */
u32 IsSlotObjectFlag1000Clear(FileSlot *s)
{
    return ((FLD32((u8 *)FLD32(s, 0x38), 0x58) >> 12) ^ 1) & 1;
}

// 0x800C8854
/* Tells whether the record type (halfword 0x14) of `obj` is one of the boss types 0x29, 0x2A, 0x2C, 0x30. */
u32 IsBossType(void *obj)
{
    u32 t = FLD16((u8 *)FLD32(obj, 0x34), 0x14);

    if (t == 0x2C) {
        return 1;
    }
    if (t < 0x2D) {
        if (t < 0x2B) {
            return t >= 0x29;
        }
        return 0;
    }
    return t == 0x30;
}

// 0x800C88AC
/* Tells whether the level record (EnemyRecordTable + 210 * record byte 0x1A halfword) has a byte 0x30 other than 0x27. */
u32 IsEnemyRecordMarkNot27(FileSlot *s)
{
    u8 *rec = (u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x34);

    return (EnemyRecordTable[FLD16(rec, 0x1A) * 210 + 0x30] ^ 0x27) != 0;
}

// 0x800C88F8
/* Returns bit 0 of halfword 0x5A in the slot's object block. */
u32 GetSlotObjectFlag5A(FileSlot *s)
{
    return FLD16((u8 *)FLD32(s, 0x38), 0x5A) & 1;
}

// 0x800C890C
/* Finds the nearest other enemy (class 0x500) to `obj` by GetDistance3DExact (below 0x7A120). Stores the distance in *dist and the angle in
 * *ang: when the enemy's own distance word 0x4C is not larger (or nothing was found) it uses its own values and sets *flag = 1,
 * else the found distance and GetAngleToTarget towards it with *flag = 0. (The original loops forever on a non-enemy entry.) */
void FindNearestOtherEnemy(s32 *dist, s16 *ang, void *obj_, u16 *flag)
{
    u8 *obj = (u8 *)obj_;
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *nearest = NULL;
    u32 best = 0x7A120;
    u32 own;
    u32 d;
    u32 f = 0;
    u8 *o;
    u32 a;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if ((FLD16(node, 0x36) & 0xFF00) == 0x500) {
            o = (u8 *)FLD32(node, 0x38);
            if (obj != o) {
                d = GetDistance3DExact((const Vec3 *)obj, o, 0);
                if (d < best) {
                    best = d;
                    nearest = o;
                }
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    own = FLD32(obj, 0x4C);
    if (best == 0x7A120 || own < best) {
        *dist = own;
        a = FLD16(obj, 0x50);
        f = 1;
    } else {
        *dist = best;
        a = GetAngleToTarget(obj, nearest);
    }
    *ang = a;
    *flag = f;
}

// 0x800C8A88
/* Picks a random enemy of the list ObjectQueue (random number modulo the list count at +0xC) and applies PlaySoundFromSource(block, 2). */
void PlayRandomEnemySound(void)
{
    u8 *lst = (u8 *)ObjectQueue;
    u32 cnt = FLD32(lst, 0xC);
    u32 idx;
    u32 i;
    FileSlot *n;

    if (cnt == 0) {
        return;
    }
    idx = (GetRandomNumber() & 0xFFFF) % FLD32((u8 *)ObjectQueue, 0xC);
    i = 0;
    n = RewindListCursor(ObjectQueue);
    while (n != NULL) {
        if ((i & 0xFFFF) == (idx & 0xFFFF)) {
            PlaySoundFromSource((void *)FLD32(n, 0x38), 2);
            break;
        }
        n = AdvanceListCursor(ObjectQueue);
        i++;
    }
}

// 0x800C8B50
/* Tells whether the enemy record type (halfword 0x14) of the slot's object is 0x37. */
u32 IsSlotEnemyType37(FileSlot *s)
{
    return FLD16((u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x34), 0x14) == 0x37;
}

// 0x800C8B74
/* Tells whether the level record (EnemyRecordTable + 210 * record halfword 0x1A) of `obj` has byte 0x30 equal to 0x39. */
u32 IsEnemyRecordMark39(void *obj)
{
    u8 *rec = (u8 *)FLD32(obj, 0x34);

    return EnemyRecordTable[FLD16(rec, 0x1A) * 210 + 0x30] == 0x39;
}

// 0x800C8BB8
/* Tells whether the record type (halfword 0x14) of `obj` is 0x37. */
u32 IsObjectType37(void *obj)
{
    return FLD16((u8 *)FLD32(obj, 0x34), 0x14) == 0x37;
}

// 0x800C8BD4
/* Tells whether the enemy record type of the slot's object is 0x21 or 0x22. */
u32 IsEnemyType21Or22(FileSlot *s)
{
    return (u32)(FLD16((u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x34), 0x14) - 0x21) < 2;
}

// 0x800C8BF8
/* Raises EnemyCounter to 0 when it is negative. */
void ClampEnemyCounter(void)
{
    if (EnemyCounter < 0) {
        EnemyCounter = 0;
    }
}

// 0x800C8C1C
/* Returns the global counter EnemyCounter. */
int GetEnemyCounter(void)
{
    return EnemyCounter;
}

// 0x800C8C2C
/* Increments the global counter EnemyCounter. */
void IncrementEnemyCounter(void)
{
    EnemyCounter = EnemyCounter + 1;
}

// 0x800C8C48
/* Scales the damage `amount` for the enemy slot by the level record (EnemyRecordTable + 210 * record halfword 0x1A): the byte 0, 1 or 2
 * (by `mode` 0, 1, 2; other modes 0) is a percentage in 1/128 steps. A non-zero amount never becomes 0 (minimum 2 after
 * scaling). Returns the scaled amount. */
u32 ScaleDamageByLevelRecord(FileSlot *slot, u32 mode_, u32 amount_)
{
    u32 mode = mode_ & 0xFF;
    u32 amount = amount_ & 0xFFFF;
    u8 *rec = (u8 *)FLD32((u8 *)FLD32(slot, 0x38), 0x34);
    u8 *lvl = EnemyRecordTable + FLD16(rec, 0x1A) * 210;
    s32 pct;
    s32 prod;
    s32 r;

    if (mode == 0) {
        pct = lvl[0];
    } else if (mode == 1) {
        pct = lvl[1];
    } else if (mode == 2) {
        pct = lvl[2];
    } else {
        pct = 0;
    }
    prod = pct * amount;
    r = prod >> 7;
    if (prod < 0) {
        r = (prod + 0x7F) >> 7;
    }
    if (amount != 0 && (r & 0xFFFF) == 0) {
        r = r + 2;
    }
    return r & 0xFFFF;
}

// 0x800C8D64
/* Marks the object that was hit by an explosion `slot` by its class: classes 0x300 / 0x1900 / 0x1A00 set bit 0x10 of the activity
 * byte 9 of their record; class 0x100 (the player) and 0x900 (the other hero, unless visible) get the flags 0x10080 and the byte 0x8A
 * = 0x10 in the block when the player record word 0x30 has no bit 2 / the object is not visible. */
void MarkObjectHitByExplosion(void *slot_)
{
    FileSlot *slot = (FileSlot *)slot_;
    u32 cls = FLD16(slot, 0x36) & 0xFF00;
    u8 *s0;
    u8 *rec;
    u32 v;

    if (cls == 0x900) {
        s0 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
        v = GetObjectVisibility((void *)FLD32(slot, 0x38));
    } else if (cls == 0x100) {
        s0 = (u8 *)FLD32(slot, 0x38);
        v = FLD32((u8 *)FLD32(s0, 0x64), 0x30) & 2;
    } else if (cls == 0x300 || cls == 0x1900 || cls == 0x1A00) {
        rec = (u8 *)FLD32((u8 *)FLD32(slot, 0x38), 0x34);
        rec[9] = rec[9] | 0x10;
        return;
    } else {
        return;
    }
    if (v == 0) {
        s0[0x8A] = 0x10;
        FLD32(s0, 0x58) = FLD32(s0, 0x58) | 0x10080;
    }
}

// 0x800C8E50
/* Applies a hit of `amount` to the slot `target` from the slot `src` (probably): the target must be in a state of at least 0x14.
 * Depending on the source class (0x100 player: by his flag 0x2000000 the type 1 or 3; 0x400 / 0x1200 / 0x1000 shots: type 2 and the
 * shot's own damage index GetShotDamageIndex) it calls the reaction of the target class (0x100: SetHitReactionSpeeds unless HasZeroKindLimit
 * refuses; 0x500: unless IsEnemyDeadOrMissing, with the damage scaled by ScaleDamageByLevelRecord, EnemyHitReaction). If the target is in a state 5..14
 * the amount is added to the damage on its state stack, else the old state and the amount are pushed and the state `newst` is set. */
void ApplyHit(FileSlot *target, FileSlot *src, int amount_, int newst_)
{
    u32 s4 = amount_;
    u32 s6 = newst_;
    u32 s3 = 3;
    s32 s5 = -1;
    u8 *s2 = NULL;
    u32 cls;
    u32 st;
    u32 sp;

    if (target == NULL) {
        return;
    }
    if (FLD16(target, 0x32) < 0x14) {
        return;
    }
    if (src != NULL) {
        cls = FLD16(src, 0x36) & 0xFF00;
        switch (cls) {
        case 0x500:
        case 0x300:
        case 0x1900:
        case 0x1A00:
            s2 = (u8 *)FLD32(src, 0x38);
            break;
        case 0x100:
            s2 = (u8 *)FLD32(src, 0x38);
            s3 = (FLD32(s2, 0x58) >> 25) & 1;
            break;
        case 0x400:
        case 0x1200:
        case 0x1000:
            s5 = GetShotDamageIndex(FLD16(src, 0x36) & 0xFF);
            s3 = 2;
            s2 = (u8 *)FLD32(src, 0x38);
            break;
        default:
            break;
        }
    }
    cls = FLD16(target, 0x36) & 0xFF00;
    if (cls == 0x100) {
        if ((u16)HasZeroKindLimit(target) != 0) {
            return;
        }
        SetHitReactionSpeeds((Actor *)s2, target, src, (s16)s5, s4 & 0xFFFF, s6 & 0xFFFF);
    } else if (cls == 0x500) {
        if ((u16)IsEnemyDeadOrMissing(target) != 0) {
            return;
        }
        if ((s3 & 0xFF) != 3) {
            s4 = ScaleDamageByLevelRecord(target, s3 & 0xFF, s4 & 0xFFFF);
        }
        EnemyHitReaction((Actor *)s2, target, src, (s16)s5, s4 & 0xFFFF);
    }
    st = FLD16(target, 0x32);
    if (st - 5 < 0xA) {
        sp = FLD16(target, 0x30);
        FLD16(target, 0x30) = sp - 1;
        FLD32(target, 0xC + ((sp - 1) & 0xFFFF) * 4) = (FLD32(target, 0xC + ((sp - 1) & 0xFFFF) * 4) + s4) & 0xFFFF;
        FLD16(target, 0x30) = sp;
    } else {
        sp = FLD16(target, 0x30);
        FLD16(target, 0x30) = sp + 1;
        FLD32(target, 0xC + sp * 4) = FLD16(target, 0x32);
        sp = FLD16(target, 0x30);
        FLD16(target, 0x30) = sp + 1;
        FLD32(target, 0xC + sp * 4) = s4 & 0xFFFF;
        FLD16(target, 0x32) = s6;
    }
}

// 0x800C90DC
/* Damage falloff: amount * (1 - dist / (2 * radius)), at least 1. dist and radius in world units (distance is 12 bit fixed point
 * of radius * 2). Returns the damage (16 bit). */
u32 ComputeDamageFalloff(u32 amount, u32 radius, u32 dist)
{
    u32 q = (dist << 12) / (radius << 1);
    u32 r = ((0x1000 - q) * amount) >> 12;

    if (r == 0) {
        r = 1;
    }
    return r & 0xFFFF;
}

// 0x800C9120
/* Area damage around the object `vo` (source slot `vs`) with the radius `radius` and the damage `dmg`: first the visual
 * CheckEdgeModelRecords, then every target within the radius gets ApplyHit with the falloff ComputeDamageFalloff: the class 0x300 / 0x1900 /
 * 0x1A00 objects of the world lists WorldObjects (unless flag 1; with flag 0x20000000 they get kind 0xD, else 5), the enemies of
 * ObjectQueue (unless flag 0x10; with flag 0x20000000 those whose record word 0x14 has bits 0x810000 are skipped; kind 0xC with
 * 0x10000000, else 0xE), the class 0x900 objects of VisibleObjectList (unless flag 0x1000; kind 0xE) and the player (unless flag 0x100; kind
 * 0xC / 0xE, plus SetHitReactionSpeeds). Returns the number of targets hit. */
int ApplyAreaDamage(FileSlot *vs, u8 *vo, int radius, u32 dmg, int z)
{
    u32 count = 0;
    u32 w;
    u32 fp;
    u32 s2;
    u8 *s1;
    u8 *s0;
    u8 *lst;
    u32 cls;
    s32 d;
    u32 dm;
    u8 *o;

    CheckEdgeModelRecords((const s32 *)vo, (s16)radius);
    if (!(z & 1)) {
        if (WorldObjectCount > 0) {
            fp = z & 0x20000000;
            for (w = 0; (w & 0xFFFF) < WorldObjectCount; w++) {
                s1 = (u8 *)WorldObjects + (w & 0xFFFF) * 1704;
                s0 = (u8 *)FLD32(s1, 0x670);
                FLD32(s1, 0x678) = (u32)s0;
                while (s0 != NULL) {
                    cls = FLD16(s0, 0x36) & 0xFF00;
                    if ((cls == 0x300 || cls == 0x1900 || cls == 0x1A00) && FLD16(s0, 0x32) != 0x19) {
                        o = (u8 *)FLD32(s0, 0x38);
                        d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
                        if (!(radius < d)) {
                            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                            if (fp) {
                                ApplyHit((FileSlot *)s0, vs, 0, 0xD);
                            } else {
                                ApplyHit((FileSlot *)s0, vs, dm & 0xFFFF, 5);
                            }
                            count++;
                        }
                    }
                    if (FLD32(s1, 0x678) != 0) {
                        FLD32(s1, 0x678) = FLD32((u8 *)FLD32(s1, 0x678), 0);
                    }
                    s0 = (u8 *)FLD32(s1, 0x678);
                }
            }
        }
    }
    if (!(z & 0x10)) {
        lst = (u8 *)ObjectQueue;
        s0 = (u8 *)FLD32(lst, 0);
        if (s0 != NULL) {
            fp = z & 0x20000000;
            s2 = z & 0x10000000;
            FLD32(lst, 8) = (u32)s0;
            while (s0 != NULL) {
                if ((FLD16(s0, 0x36) & 0xFF00) == 0x500 && FLD16(s0, 0x32) != 0x19) {
                    o = (u8 *)FLD32(s0, 0x38);
                    if (!(fp && (FLD32((u8 *)FLD32(o, 0x34), 0x14) & 0x810000))) {
                        d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
                        if (!(radius < d)) {
                            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                            ApplyHit((FileSlot *)s0, vs, dm & 0xFFFF, s2 ? 0xC : 0xE);
                            count++;
                        }
                    }
                }
                lst = (u8 *)ObjectQueue;
                if (FLD32(lst, 8) != 0) {
                    FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
                }
                s0 = (u8 *)FLD32((u8 *)ObjectQueue, 8);
            }
        }
    }
    if (!(z & 0x1000)) {
        lst = (u8 *)VisibleObjectList;
        s0 = (u8 *)FLD32(lst, 0);
        if (s0 != NULL) {
            FLD32(lst, 8) = (u32)s0;
            while (s0 != NULL) {
                if ((FLD16(s0, 0x36) & 0xFF00) == 0x900 && FLD16(s0, 0x32) != 0x19) {
                    o = (u8 *)FLD32(s0, 0x38);
                    d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
                    if (!(radius < d)) {
                        dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                        ApplyHit((FileSlot *)s0, vs, dm & 0xFFFF, 0xE);
                        count++;
                    }
                }
                lst = (u8 *)VisibleObjectList;
                if (FLD32(lst, 8) != 0) {
                    FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
                }
                s0 = (u8 *)FLD32((u8 *)VisibleObjectList, 8);
            }
        }
    }
    if (!(z & 0x100)) {
        FileSlot *pl = (FileSlot *)CurrentScene[0];

        o = (u8 *)FLD32(pl, 0x38);
        d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
        if (!(radius < d)) {
            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d) & 0xFFFF;
            ApplyHit(pl, NULL, dm, (z & 0x10000000) ? 0xC : 0xE);
            count++;
            SetHitReactionSpeeds((Actor *)vo, pl, NULL, -1, 0, 0xE);
        }
    }
    return (s16)count;
}

// 0x800C95BC
/* Builds the collision box of a block record `rec` (halfwords 0x1C / 0x20 = extents, 0x22 / 0x26 = offsets) placed at the object
 * `obj` (position x at +0, z at +8) and turned by its yaw (halfword 0x12 in 8 sectors of 0x200). out = {x, z, width, depth}:
 * flag 2 snaps the box to the 0x200 grid, flag 1 gives it as it is, otherwise a 0x200 x 0x200 cell around the position. */
void BuildCollisionBox(u8 *obj, s16 *rec_, s32 *out, u32 flags)
{
    u8 *rec = (u8 *)rec_;
    s32 ang = (s16)FLD16(obj, 0x12);
    s32 t1, t2, t4, t5;
    s32 px, pz;
    s32 sector;

    if (ang < 0) {
        ang += 0x1FF;
    }
    sector = (ang >> 9) & 7;
    px = FLD32(obj, 0);
    pz = FLD32(obj, 8);
    switch (sector) {
    case 4:
        t4 = (s16)FLD16(rec, 0x1C);
        t5 = (s16)FLD16(rec, 0x20);
        t1 = px - (s16)FLD16(rec, 0x22);
        t2 = pz - (s16)FLD16(rec, 0x26);
        break;
    case 1:
    case 2:
    case 3:
        t5 = (s16)FLD16(rec, 0x1C);
        t2 = pz - (s16)FLD16(rec, 0x22);
        t1 = px + (s16)FLD16(rec, 0x26) - (s16)FLD16(rec, 0x20);
        t4 = (s16)FLD16(rec, 0x20);
        break;
    case 0:
        t4 = (s16)FLD16(rec, 0x1C);
        t1 = px + (s16)FLD16(rec, 0x22) - t4;
        t5 = (s16)FLD16(rec, 0x20);
        t2 = pz + (s16)FLD16(rec, 0x26) - t5;
        break;
    default:
        t4 = (s16)FLD16(rec, 0x20);
        t5 = (s16)FLD16(rec, 0x1C);
        t2 = pz + (s16)FLD16(rec, 0x22) - t5;
        t1 = px - (s16)FLD16(rec, 0x26);
        break;
    }
    if (flags & 2) {
        out[0] = t1 & ~0x1FF;
        out[1] = t2 & ~0x1FF;
        out[2] = (t4 + 0x1FF) & ~0x1FF;
        out[3] = (t5 + 0x1FF) & ~0x1FF;
    } else if (flags & 1) {
        out[0] = t1;
        out[1] = t2;
        out[2] = t4;
        out[3] = t5;
    } else {
        out[2] = 0x200;
        out[3] = 0x200;
        out[0] = px & ~0x1FF;
        out[1] = pz & ~0x1FF;
    }
}

// 0x800C9730
/* Looks for an object of the list `list` whose collision box (BuildCollisionBox with `kind`) contains the point `pos` (x, y, z)
 * and whose vertical range [y - extent, y + extent] (see the class dependent extent below) reaches within `margin` of the point
 * (the call counts the visited entries in VisitedEntryCount). Objects in state 0x19 are skipped; per class the extent and the footprint
 * kind come from: 0x100 player (model 6 extent, halved with the record flag 0x400), 0x500 enemies (flag 0x20000 skips them; model
 * extent, halved with the block flag 0x400, `kind` >> 4), 0x300 / 0x1900 / 0x1A00 (extent from the model entry, `kind` or 4),
 * 0x900 (`kind` >> 12, with mask bit 0x40000000 only when the object stands still). Returns the object, or NULL. */
void *FindObjectInBox(void *pos_, void *list, int kind_, u32 margin_)
{
    const s32 *pos = (const s32 *)pos_;
    u32 kind = kind_;
    u32 margin = margin_ & 0xFFFF;
    s32 fp = pos[0];
    s32 s5 = pos[1];
    s32 s6 = pos[2];
    u8 *node = (u8 *)FLD32(list, 0);
    u32 s7 = 0;
    u32 s3, s1;
    u8 *a0, *a1, *o, *a2;
    s32 box[4];
    s32 y, ytop, ybot;

    while (node != NULL) {
        VisitedEntryCount = VisitedEntryCount + 1;
        s3 = 0;
        s1 = 0;
        if (FLD16(node, 0x32) != 0x19) {
            switch (FLD16(node, 0x36) & 0xFF00) {
            case 0x900:
                s3 = (kind >> 12) & 0xF;
                o = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)FLD32(o, 0x34);
                s1 = (s16)FLD16(a1, 0x1E);
                a0 = o;
                if (kind & 0x40000000) {
                    if ((s16)FLD16(o, 0x18) > 0 || (s16)FLD16(o, 0x1C) > 0 || (s16)FLD16(o, 0x1A) > 0) {
                        a0 = NULL;
                    }
                }
                break;
            case 0x300:
            case 0x1900:
            case 0x1A00:
                a0 = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)FLD32(a0, 0x38);
                s1 = (s16)FLD16(a1, 0x1E);
                s3 = (((u8 *)FLD32(a0, 0x34))[9] & 8) ? (kind & 0xF) : 4;
                break;
            case 0x100:
                a0 = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)GetModelEntry(6);
                a2 = (u8 *)FLD32(a0, 0x68);
                if (a2 != NULL) {
                    s3 = (kind >> 8) & 0xF;
                    if (FLD16(a2, 0) & 0x400) {
                        s1 = (s16)FLD16(a1, 0x1E) / 2;
                    } else {
                        s1 = (s16)FLD16(a1, 0x1E);
                    }
                }
                break;
            case 0x500:
                a0 = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)FLD32(a0, 0x3C);
                s7 = (FLD32(a0, 0x58) >> 18) & 1;
                if (FLD32(a0, 0x58) & 0x20000) {
                    a0 = NULL;
                } else if (FLD32(a0, 0x38) != 0) {
                    s3 = (kind >> 4) & 0xF;
                    if (FLD16((u8 *)FLD32(a0, 0x38), 0) & 0x400) {
                        s1 = (s16)FLD16(a1, 0x1E) / 2;
                    } else {
                        s1 = (s16)FLD16(a1, 0x1E);
                    }
                }
                break;
            default:
                a0 = NULL;
                a1 = NULL;
                break;
            }
            if (a0 != NULL && s3 != 0) {
                y = (s32)FLD32(a0, 4);
                ytop = y + (s32)s1;
                ybot = y;
                if ((s7 & 0xFFFF) == 1) {
                    ybot = y - (s32)s1;
                    ytop = ybot + (s32)s1;
                }
                if ((u32)s5 < (u32)ytop && !((s32)(s5 + margin) < ybot)) {
                    BuildCollisionBox(a0, (s16 *)a1, box, s3);
                    if (box[0] < fp && fp < box[0] + box[2] && box[1] < s6 && s6 < box[1] + box[3]) {
                        return (FileSlot *)node;
                    }
                }
            }
        }
        node = (u8 *)FLD32(node, 0);
    }
    return NULL;
}

// 0x800C9A64
/* Finds the object of class `cls` (0x100 or 0x500) in the list `list` (not `skip`) whose body capsules (six 16 byte sphere records at
 * +0x1158 of its record) are nearest to the point `pos` (GetDistance3D, nearer than 0x100). *outIdx receives the index of the last
 * capsule tested and *outHit 1 when the nearest capsule's bit (1 << (index + 6)) is set in the record halfword 0x11B8, else 0.
 * Returns the object. */
FileSlot *FindObjectByBodyCapsules(const s32 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit)
{
    u8 *lst = (u8 *)list;
    u8 *node = (u8 *)FLD32(lst, 0);
    u32 best = 0x100;
    u32 fp = 0;
    u8 *bestn = NULL;
    u8 *s1;
    u8 *v;
    s32 vec[4];
    u32 d;
    u32 i;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if ((FLD16(node, 0x36) & 0xFF00) == (cls & 0xFFFF) && node != (u8 *)skip) {
            u32 c = FLD16(node, 0x36) & 0xFF00;

            if (c == 0x100) {
                s1 = (u8 *)FLD32((u8 *)FLD32(node, 0x38), 0x68);
            } else if (c == 0x500) {
                v = (u8 *)FLD32(node, 0x38);
                s1 = (u8 *)FLD32(v, 0x38);
                if (((u8 *)FLD32(v, 0x34))[9] < 0x80) {
                    s1 = NULL;
                }
            } else {
                s1 = NULL;
            }
            if (s1 != NULL) {
                for (i = 0; i < 6; i++) {
                    u32 bit = 1u << (i + 6);

                    d = GetDistance3D(pos, (const s32 *)(s1 + 0x1158 + i * 16), vec);
                    fp = i;
                    if (d < best) {
                        bestn = node;
                        best = d;
                        if (FLD16(s1, 0x11B8) & bit) {
                            *outHit = 1;
                        } else {
                            *outHit = 0;
                        }
                    }
                }
            }
        }
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32(lst, 8);
    }
    *outIdx = fp;
    return (FileSlot *)bestn;
}

// 0x800C9C24
/* Weapon swing hit test of the player object `o` (probably): for the six weapon points whose bit is set in the halfword 0x11B8 of the
 * record (+0x68) - first the points as they are, then the midpoints between the points and their positions of the last frame (+0x98) -
 * it looks for an enemy (class 0x500) hit by the point (FindObjectByBodyCapsules); with none and a non-zero swing word (+0x2C of `wpn`) it checks the
 * wall (TestProbeAtPositionSimple) and plays the impact; with one it deals the damage (GetHitStrength, doubled for class 0x300 objects with
 * their word 0x14, none for a "killed" hit 1 which also sets the flag 0x100000 and the reaction 0xC), picks the impact effect
 * (CreateEffectEmitter) and applies the hit (ApplyHit). The hit bit is cleared and the target returned. Returns NULL when nothing was hit. */
FileSlot *TestWeaponSwingHit(Actor *o_, FileSlot *slot, Actor *wpn_)
{
    u8 *o = (u8 *)o_;
    u8 *wpn = (u8 *)wpn_;
    u8 *rec = (u8 *)FLD32(o, 0x68);
    u32 swing = FLD32(wpn, 0x2C);
    u32 pass, s5;
    u8 *s0, *s2;
    u32 fp;
    s32 mid[4];
    s32 *s1;
    u16 idx, hit, code;
    MoveOut mo;
    FileSlot *s3;
    u8 *s4 = NULL;
    u32 dmg;
    u32 cls;
    u32 a1;

    for (pass = 0; pass < 2; pass++) {
        s2 = rec;
        s0 = o;
        fp = 0;
        for (s5 = 0; s5 < 6; s5++, s2 += 0x10, s0 += 0x10, fp += 0x10) {
            u32 bit = 1u << s5;

            if (FLD16(rec, 0x11B8) & bit) {
                if (pass == 0) {
                    s1 = (s32 *)(rec + 0x10F8 + fp);
                } else {
                    mid[0] = ((s32)FLD32(s2, 0x10F8) + (s32)FLD32(s0, 0x98)) / 2;
                    mid[1] = ((s32)FLD32(s2, 0x10FC) + (s32)FLD32(s0, 0x9C)) / 2;
                    mid[2] = ((s32)FLD32(s2, 0x1100) + (s32)FLD32(s0, 0xA0)) / 2;
                    s1 = mid;
                }
                s3 = FindObjectByBodyCapsules(s1, ObjectQueue, 0x500, &idx, slot, &hit);
                if (s3 == NULL) {
                    if (swing != 0) {
                        TestProbeAtPositionSimple(&mo, (Actor *)slot, (const Vec3 *)s1, 2);
                        code = mo.h0;
                        if (!(FLD32(o, 0x58) & 0x100000) && code != 0) {
                            CreateEffectEmitter(s1, 0xB);
                            PlayRandomSoundOfThree(wpn);
                            StartActorMovement(rec);
                        }
                        idx = 6;
                    }
                } else {
                    cls = FLD16(s3, 0x36) & 0xFF00;
                    if (cls == 0x500 && (u16)IsEnemyDeadOrMissing(s3) == 1) {
                        return NULL;
                    }
                    dmg = GetHitStrength((Actor *)o);
                    if (cls == 0x300) {
                        if (FLD32((u8 *)FLD32(o, 0x68), 0x14) != 0) {
                            dmg = (dmg & 0xFFFF) << 1;
                        }
                    }
                    if (cls == 0x500) {
                        s4 = (u8 *)FLD32(s3, 0x38);
                        if (hit == 1) {
                            dmg = 0;
                            FLD32(s4, 0x58) = FLD32(s4, 0x58) | 0x100000;
                            PlaySoundFromSource(s4, 0xC);
                        } else {
                            PlaySoundFromSource(s4, (GetRandomNumber() & 1) ? 9 : 8);
                        }
                    } else {
                        hit = 1;
                    }
                    if (hit != 0) {
                        a1 = 0xB;
                    } else if ((FLD32((u8 *)FLD32(o, 0x64), 0x30) & 0x80) && s5 == 1) {
                        a1 = 0x4F;
                    } else if (FLD16((u8 *)FLD32(s4, 0x34), 0x16) & 0x80) {
                        a1 = 0x54;
                    } else if (FLD16((u8 *)FLD32(s4, 0x34), 0x16) & 0x1) {
                        a1 = 0x18;
                    } else {
                        a1 = 0x53;
                    }
                    CreateEffectEmitter(s1, a1);
                    PlayRandomSoundOfThree(wpn);
                    if (FLD32((u8 *)FLD32(o, 0x64), 0x30) & 0x20) {
                        CreateEffectEmitter(s1, 0x4E);
                    }
                    ApplyHit(s3, slot, dmg & 0xFFFF, D_800D2128[idx]);
                    FLD16(rec, 0x11B8) = FLD16(rec, 0x11B8) & ~bit;
                    return s3;
                }
            }
            if (pass == 1) {
                FLD32(s0, 0x98) = FLD32(s2, 0x10F8);
                FLD32(s0, 0x9C) = FLD32(s2, 0x10FC);
                FLD32(s0, 0xA0) = FLD32(s2, 0x1100);
            }
        }
    }
    return NULL;
}

// 0x800CA040
/* Hit test of an attack made by an enemy against the player (probably): for the six weapon points set in the halfword 0x11B8 of the
 * block of the slot, it looks for a player body capsule hit (FindObjectByBodyCapsules over the list GameSlotQueue with class 0x100). If the
 * player may be hurt (HasZeroKindLimit) the damage GetScaledEnemyHealth is divided by 5 for a "hit 1" or an immune state 0x400000 (flag
 * 0x80000 and effect 0x20), otherwise the impact CreateEffectEmitter(0x18) plays; unless he is immune the hit is applied (ApplyHit
 * with `src`). The point bit is cleared. Returns the player slot hit, or NULL. */
FileSlot *TestEnemyAttackOnPlayer(FileSlot *slot, FileSlot *src, u8 *wpn)
{
    u8 *s4 = (u8 *)FLD32(slot, 0x38);
    u32 i;
    u32 bit;
    u8 *s3;
    FileSlot *s2;
    u8 *s0;
    u32 dmg;
    u16 idx, hit;

    for (i = 0; i < 6;) {
        bit = 1u << i;
        if (FLD16(s4, 0x11B8) & bit) {
            s3 = s4 + 0x10F8 + i * 16;
            s2 = FindObjectByBodyCapsules((const s32 *)s3, (void *)GameSlotQueue[0], 0x100, &idx, NULL, &hit);
            if (s2 != NULL) {
                if ((u16)HasZeroKindLimit(s2) != 0) {
                    i++;
                    continue;
                }
                s0 = (u8 *)FLD32(s2, 0x38);
                dmg = GetScaledEnemyHealth(slot);
                if (hit == 1 || (FLD32(s0, 0x58) & 0x400000)) {
                    dmg = (dmg & 0xFFFF) / 5;
                    FLD32(s0, 0x58) = FLD32(s0, 0x58) | 0x80000;
                    PlaySoundWithPitchSpread((const s32 *)s0, 0x20, 0, 0x96);
                } else {
                    PlayRandomSoundOfThree(wpn);
                    CreateEffectEmitter(s3, 0x18);
                }
                if (!(FLD32(s0, 0x58) & 0x400000)) {
                    ApplyHit(s2, src, dmg & 0xFFFF, D_800D2128[idx]);
                }
                FLD16(s4, 0x11B8) = FLD16(s4, 0x11B8) & ~bit;
                return s2;
            }
        }
        i++;
    }
    return NULL;
}

// 0x800CA214
/* Hit test of a player attack without damage numbers (probably): for the six points set in 0x11B8 it looks for an enemy
 * capsule hit (FindObjectByBodyCapsules, class 0x500); a dead enemy ends the test (returns NULL), otherwise the impact sound PlayRandomSoundOfThree(wpn)
 * is played, the enemy gets ApplyHit with 0 damage from `src`, the point bit is cleared and the enemy is returned. */
FileSlot *TestPlayerAttackOnEnemies(FileSlot *slot, FileSlot *src, u8 *wpn)
{
    u8 *o = (u8 *)FLD32(slot, 0x38);
    u32 i;
    u32 bit;
    FileSlot *s0;
    u16 idx, hit;

    for (i = 0; i < 6; i++) {
        bit = 1u << i;
        if (FLD16(o, 0x11B8) & bit) {
            s0 = FindObjectByBodyCapsules((const s32 *)(o + 0x10F8 + i * 16), ObjectQueue, 0x500, &idx, NULL, &hit);
            if (s0 != NULL) {
                if ((FLD16(s0, 0x36) & 0xFF00) == 0x500 && (u16)IsEnemyDeadOrMissing(s0) == 1) {
                    return NULL;
                }
                PlayRandomSoundOfThree(wpn);
                ApplyHit(s0, src, 0, D_800D2128[idx]);
                FLD16(o, 0x11B8) = FLD16(o, 0x11B8) & ~bit;
                return s0;
            }
        }
    }
    return NULL;
}

// 0x800CA34C
/* Finds an object in the list `list` (first node in its word 0, next in the node's word 0) whose block position lies in a box around
 * `pos`: its y at or above the point's y and at most ext[1] above it, and |dx| < ext[0], |dz| < ext[2]. Objects in state 0x19 are
 * skipped; only the classes 0x100, 0x300, 0x500, 0x900, 0x1900 and 0x1A00 count. Returns the object, or NULL. */
FileSlot *FindObjectNearPoint(Actor *a, void *list, Vec3 *q)
{
    const s32 *pos = (const s32 *)a;
    const s32 *ext = (const s32 *)q;
    u8 *node = (u8 *)FLD32(list, 0);
    s32 px = pos[0];
    s32 pz = pos[2];
    s32 py = pos[1];
    u8 *b;
    u32 cls;
    s32 dx, dz;

    while (node != NULL) {
        if (FLD16(node, 0x32) != 0x19) {
            cls = FLD16(node, 0x36) & 0xFF00;
            if (cls == 0x900 || cls == 0x300 || cls == 0x100 || cls == 0x500 || cls == 0x1A00 || cls == 0x1900) {
                b = (u8 *)FLD32(node, 0x38);
            } else {
                b = NULL;
            }
            if (b != NULL && !((s32)FLD32(b, 4) < py) && !(py + ext[1] < (s32)FLD32(b, 4))) {
                dx = px - (s32)FLD32(b, 0);
                if (dx < 0) {
                    dx = -dx;
                }
                if (dx < ext[0]) {
                    dz = pz - (s32)FLD32(b, 8);
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if (dz < ext[2]) {
                        return (FileSlot *)node;
                    }
                }
            }
        }
        node = (u8 *)FLD32(node, 0);
    }
    return NULL;
}

// 0x800CA48C
/* Like FindObjectNearPoint but over the enemy list ObjectQueue with its cursor, for every object but `skip` (state 0x19 skipped). */
FileSlot *FindEnemyNearPoint(Actor *a, Vec3 *q, FileSlot *skip)
{
    const s32 *pos = (const s32 *)a;
    const s32 *ext = (const s32 *)q;
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    s32 px = pos[0];
    s32 pz = pos[2];
    s32 py = pos[1];
    u8 *b;
    s32 dx, dz;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if (FLD16(node, 0x32) != 0x19) {
            b = (u8 *)FLD32(node, 0x38);
            if ((u8 *)skip == node) {
                b = NULL;
            }
            if (b != NULL && !((s32)FLD32(b, 4) < py) && !(py + ext[1] < (s32)FLD32(b, 4))) {
                dx = px - (s32)FLD32(b, 0);
                if (dx < 0) {
                    dx = -dx;
                }
                if (dx < ext[0]) {
                    dz = pz - (s32)FLD32(b, 8);
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if (dz < ext[2]) {
                        return (FileSlot *)node;
                    }
                }
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    return NULL;
}

// 0x800CA5D8
/* Initialises the pool of 0x7F particles (44 bytes each at ParticlePool): links them into the free list ParticleFreeList (next pointer at
 * +0x24) and clears their state bytes (+0x28); also clears D_800D5438. */
void InitParticlePool(void)
{
    u32 i;
    u8 *e;

    for (i = 0; i < 0x7F; i++) {
        e = ParticlePool + i * 44;
        FLD32(e, 0x24) = (u32)(e + 0x2C);
        e[0x28] = 0;
    }
    ParticleFreeList = ParticlePool;
    D_800D5438 = 0;
}

// 0x800CA640
/* Returns the whole particle chain *head to the free list (state bytes cleared) and sets *head = 0; a pointer outside the pool
 * (ParticlePool .. +0x15D4) is left alone. */
void FreeParticleChain(u8 *list)
{
    u8 **head = (u8 **)list;
    u8 *p = *head;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    while (p != NULL) {
        u8 *next = (u8 *)FLD32(p, 0x24);

        p[0x28] = 0;
        FLD32(p, 0x24) = (u32)ParticleFreeList;
        ParticleFreeList = p;
        p = next;
    }
    *head = NULL;
}

// 0x800CA6B0
/* Empties a particle list: frees its chain when it points into the pool (FreeParticleChain) and clears the head. */
void ClearParticleList(u8 *list)
{
    u8 **head = (u8 **)list;
    u8 *p = *head;

    if (p != NULL) {
        if (!(p < ParticlePool || p > ParticlePool + 0x15D4)) {
            FreeParticleChain((u8 *)head);
        }
        *head = NULL;
    }
}

// 0x800CA710
/* Takes a particle from the free list for the actor `a` and puts it at the front of the chain *head: only when the chain head is
 * valid (NULL or inside the pool) and the actor is within 0x6000 of the camera (ApproxDistanceXZ). The new particle gets state 2 and
 * halfword 0x2A = 0. Returns it, or NULL. */
void *AllocParticle(Actor *a, void *head_)
{
    u8 **head = (u8 **)head_;
    u8 *p = *head;
    u8 *n;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return NULL;
        }
    }
    if (ApproxDistanceXZ(GetCameraBlock(), a) >= 0x6000) {
        return NULL;
    }
    n = ParticleFreeList;
    if (n == NULL) {
        return NULL;
    }
    ParticleFreeList = (u8 *)FLD32(n, 0x24);
    n[0x28] = 2;
    FLD16(n, 0x2A) = 0;
    FLD32(n, 0x24) = (u32)*head;
    *head = n;
    return n;
}

// 0x800CA7D4
/* Initialises the particle `p` from the emitter descriptor `e` and the texture table `tex` (16 byte records): texture index
 * e[0], the u0 / v0 pair (+6) chosen by the descriptor flags (8 -> +0xA, 0x80 -> +6, else +0xE), the position spread (flag 2:
 * x / z = rand & 0x7F minus 0x40), the angle (flag 4: random), the three velocities (flags 0x10 / 0x20 / 0x40 randomise +0x1C,
 * +0x1E, +0x20 around the descriptor values), the colour bytes, the size, a start phase (halfword 0x22) and the lifetime (byte
 * 0x28 = descriptor halfword 0xA). */
void InitParticleFromEmitter(u8 *p, u8 *e, u8 *tex_)
{
    s32 idx = (s16)FLD16(e, 0);
    u8 *tex = tex_ + idx * 16;
    u32 f = FLD16(e, 2);
    s32 v, r;
    u32 a1;

    p[0x29] = idx;
    if (f & 8) {
        FLD16(p, 6) = FLD16(tex, 0xA);
    } else if (f & 0x80) {
        FLD16(p, 6) = FLD16(tex, 6);
    } else {
        FLD16(p, 6) = FLD16(tex, 0xE);
    }
    if (f & 2) {
        FLD16(p, 0) = (GetRandomNumber() & 0x7F) - 0x40;
        FLD16(p, 4) = (GetRandomNumber() & 0x7F) - 0x40;
    } else {
        FLD16(p, 0) = 0;
        FLD16(p, 4) = 0;
    }
    FLD16(p, 2) = 0;
    if (FLD16(e, 2) & 4) {
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    } else {
        FLD16(p, 0xC) = 0;
    }
    FLD16(p, 8) = 0;
    FLD16(p, 0xA) = 0;
    if (FLD16(e, 2) & 0x10) {
        v = (s16)FLD16(e, 0x1C);
        if (v != 0) {
            r = GetRandomNumber() & 0xFFFF;
            FLD16(p, 0x1C) = ((v + (v < 0)) >> 1) - (r % v);
        } else {
            FLD16(p, 0x1C) = 0;
        }
    } else {
        FLD16(p, 0x1C) = FLD16(e, 0x1C);
    }
    if (FLD16(e, 2) & 0x20) {
        FLD16(p, 0x1E) = FLD16(e, 0x1E) + (GetRandomNumber() & 0x1F);
    } else {
        FLD16(p, 0x1E) = FLD16(e, 0x1E);
    }
    if (FLD16(e, 2) & 0x40) {
        v = (s16)FLD16(e, 0x20);
        if (v != 0) {
            r = GetRandomNumber() & 0xFFFF;
            FLD16(p, 0x20) = ((v + (v < 0)) >> 1) - (r % v);
        } else {
            FLD16(p, 0x20) = 0;
        }
    } else {
        FLD16(p, 0x20) = FLD16(e, 0x20);
    }
    p[0x18] = e[0x14];
    p[0x19] = e[0x15];
    p[0x1A] = e[0x16];
    FLD16(p, 0x10) = FLD16(e, 0x10);
    FLD16(p, 0x12) = FLD16(e, 0x10);
    r = GetRandomNumber();
    a1 = FLD16(e, 8);
    v = (s16)a1;
    FLD16(p, 0x22) = ((v + (v < 0)) >> 1) - (a1 & r);
    FLD16(p, 0x2A) = 0;
    p[0x28] = FLD16(e, 0xA);
}

// 0x800CAAA8
/* Draws the particles of the chain *list around the actor `a` (position + the halfwords 0..4 of the particle) as camera facing
 * sprites with DrawPerspectiveSprite (matrix DefaultCameraMatrix for the particles with flag 1, else ViewMatrix), textures from the table `tex`
 * (record = byte 0x29). Flag 8 clears bit 1 of the primitive's byte 7, flag 2 sets its halfword 0x16 from the texture record
 * (+0xE). Chains outside the particle pool are ignored. */
void DrawParticleChain(Actor *a_, void *tex_, void *list)
{
    u8 *a = (u8 *)a_;
    u8 *tex = (u8 *)tex_;
    u8 *p = (u8 *)FLD32(list, 0);
    s32 pos[4];
    void *prim = NULL;
    u32 f;
    const u8 *mat;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    for (; p != NULL; p = (u8 *)FLD32(p, 0x24)) {
        if (p[0x28] == 0) {
            continue;
        }
        pos[0] = FLD32(a, 0) + (s16)FLD16(p, 0);
        pos[1] = FLD32(a, 4) + (s16)FLD16(p, 2);
        pos[2] = FLD32(a, 8) + (s16)FLD16(p, 4);
        if (FLD16(p, 0x2A) & 0x200) {
            pos[3] = 0xF0F0F0F0;
        }
        mat = (FLD16(p, 0x2A) & 1) ? DefaultCameraMatrix : ViewMatrix;
        DrawPerspectiveSprite(&prim, pos, p + 0x18, tex + p[0x29] * 16, (s16)FLD16(p, 0x10), (s16)FLD16(p, 0x12), mat,
                      (const s16 *)(p + 8));
        if (prim == NULL) {
            continue;
        }
        f = FLD16(p, 0x2A);
        if (f & 8) {
            ((u8 *)prim)[7] = ((u8 *)prim)[7] & 0xFD;
        } else if (f & 2) {
            FLD16(prim, 0x16) = FLD16(tex + p[0x29] * 16, 0xE);
        }
    }
}

// 0x800CAC60
/* Draws the particle chain *list as textured quads (GPU code 0x2E, length 9) around the actor `a` when it is within 0x4000 of the
 * camera in x and z and in front of it: for each particle the quad of its four vertex halfwords (+0, +8, +0x10 tables) is
 * transformed (RotTransPers4 with matrix DefaultCameraMatrix / ViewMatrix by the particle flag 1), coloured from +0x18, textured from the
 * record `tex` (or, with tex == NULL, from the object `o`'s texture table by the halfword 0x22) and inserted into the ordering table
 * CurrentOrderingTable at depth otz / 8. */
void DrawParticleQuads(Actor *a_, u8 *o, u8 *tex, void *list)
{
    u8 *a = (u8 *)a_;
    u8 *p = (u8 *)FLD32(list, 0);
    s32 dv[3];
    s32 rv[4];
    s16 vtx[4][4];
    s32 pp, flag;
    u8 *prim;
    u8 *rec;
    u32 i;
    s32 otz;
    u8 *ot;
    s32 dx, dz;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    dv[0] = FLD32(a, 0) - RenderCameraPosition[0];
    dv[1] = FLD32(a, 4) - RenderCameraPosition[1];
    dv[2] = FLD32(a, 8) - RenderCameraPosition[2];
    dx = dv[0] < 0 ? -dv[0] : dv[0];
    dz = dv[2] < 0 ? -dv[2] : dv[2];
    if (!(dx < 0x4001) || !(dz < 0x4001)) {
        return;
    }
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)dv, rv);
    if (rv[2] > 0 && p != NULL) {
        for (; p != NULL; p = (u8 *)FLD32(p, 0x24)) {
            if (p[0x28] == 0) {
                continue;
            }
            prim = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 0x28;
            PrimitiveCount = PrimitiveCount + 1;
            if (FLD16(p, 0x2A) & 1) {
                SetRotMatrix(DefaultCameraMatrix);
                TransMatrix(DefaultCameraMatrix, rv);
                SetTransMatrix(DefaultCameraMatrix);
            } else {
                SetRotMatrix(ViewMatrix);
                TransMatrix(ViewMatrix, rv);
                SetTransMatrix(ViewMatrix);
            }
            if (tex == NULL) {
                u32 t = FLD16(p, 0x22);

                rec = (u8 *)FLD32(o, 0x38);
                if (rec == NULL) {
                    rec = (u8 *)FLD32((u8 *)FLD32(o, 0x50), 0x28 + (t >> 13) * 4);
                    if (rec == NULL) {
                        break;
                    }
                }
                rec += (t & 0x1FFF) * 16;
            } else {
                rec = tex + p[0x29] * 16;
            }
            for (i = 0; i < 4; i++) {
                vtx[i][0] = FLD16(p, i * 2);
                vtx[i][1] = FLD16(p, 8 + i * 2);
                vtx[i][2] = FLD16(p, 0x10 + i * 2);
            }
            otz = RotTransPers4(&vtx[0], &vtx[1], &vtx[3], &vtx[2], (s32 *)(prim + 8), (s32 *)(prim + 0x10),
                                (s32 *)(prim + 0x20), (s32 *)(prim + 0x18), &pp, &flag);
            FLD32(prim, 4) = FLD32(p, 0x18);
            FLD32(prim, 0xC) = FLD32(rec, 0);
            FLD32(prim, 0x14) = FLD32(rec, 4);
            FLD32(prim, 0x1C) = FLD16(rec, 8);
            FLD32(prim, 0x24) = FLD16(rec, 0xC);
            prim[3] = 9;
            prim[7] = 0x2E;
            if (otz < 0) {
                otz += 7;
            }
            ot = (u8 *)CurrentOrderingTable + (otz >> 3) * 4;
            FLD32(prim, 0) = (FLD32(prim, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
            FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim & 0xFFFFFF);
        }
    }
    PopMatrix();
}

// 0x800CAFD4
/* Draws and fades the particle chain *list of the actor `a` (position + the particle's halfwords 0..4) as sprites (DrawPerspectiveSprite,
 * texture record byte 0x29 of `tex`, matrix ViewMatrix, primitive flags: halfword 0x16 = particle +6, byte 7 |= 2) and ages it: the
 * angle (+0xC) advances by +0x22, the sizes (+0x10 / +0x12) grow by the descriptor's +0xC / +0xE and the colour bytes shrink by the
 * descriptor's +0x18..0x1A; a particle whose red is not above the descriptor's step gets lifetime 1. */
void DrawFadingParticleSprites(u8 *d, u8 *a, u8 *tex, void *list)
{
    u8 *p = (u8 *)FLD32(list, 0);
    s32 pos[3];
    void *prim = NULL;

    while (p != NULL) {
        pos[0] = FLD32(a, 0) + (s16)FLD16(p, 0);
        pos[1] = FLD32(a, 4) + (s16)FLD16(p, 2);
        pos[2] = FLD32(a, 8) + (s16)FLD16(p, 4);
        DrawPerspectiveSprite(&prim, pos, p + 0x18, tex + p[0x29] * 16, (s16)FLD16(p, 0x10), (s16)FLD16(p, 0x12), ViewMatrix,
                      (const s16 *)(p + 8));
        if (prim != NULL) {
            FLD16(prim, 0x16) = FLD16(p, 6);
            ((u8 *)prim)[7] = ((u8 *)prim)[7] | 2;
        }
        FLD16(p, 0xC) = (FLD16(p, 0xC) + FLD16(p, 0x22)) & 0xFFF;
        FLD16(p, 0x10) = FLD16(p, 0x10) + FLD16(d, 0xC);
        FLD16(p, 0x12) = FLD16(p, 0x12) + FLD16(d, 0xE);
        if (!(d[0x18] < p[0x18])) {
            p[0x28] = 1;
        }
        p[0x18] = p[0x18] - d[0x18];
        p[0x19] = p[0x19] - d[0x19];
        p[0x1A] = p[0x1A] - d[0x1A];
        p = (u8 *)FLD32(p, 0x24);
    }
}

// 0x800CB164
/* Ages the particle chain *list: every particle's lifetime (byte 0x28) counts down; a dead one is unlinked and returned to the free
 * list ParticleFreeList; a live one runs the callback `fn` (a result of 0 kills it) and moves by its velocity (+0x1C..0x20: flag 0x20 moves
 * the four corner halfword triples, otherwise the position unless flag 0x100). A chain outside the pool is ignored. */
void UpdateParticleChain(void *list_, u32 (*fn)(Particle *))
{
    u8 **list = (u8 **)list_;
    u8 *p = *list;
    u8 *prev = NULL;
    u8 *next;
    u32 f, i;
    u8 *q;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    while (p != NULL) {
        if (p[0x28] != 0) {
            p[0x28] = p[0x28] - 1;
        }
        if (p[0x28] == 0) {
            if (p == ParticleFreeList) {
                *list = NULL;
                return;
            }
            next = (u8 *)FLD32(p, 0x24);
            if (p == *list) {
                *list = next;
            }
            if (prev != NULL) {
                FLD32(prev, 0x24) = (u32)next;
            }
            FLD32(p, 0x24) = (u32)ParticleFreeList;
            ParticleFreeList = p;
            p = next;
            continue;
        }
        if (fn != NULL) {
            if ((u16)fn((Particle *)p) == 0) {
                p[0x28] = 0;
            }
        }
        f = FLD16(p, 0x2A);
        if (f & 0x20) {
            for (i = 0; (i & 0xFFFF) < 4; i++) {
                q = p + (i & 0xFFFF) * 2;
                FLD16(q, 0) = FLD16(q, 0) + FLD16(p, 0x1C);
                FLD16(q, 8) = FLD16(q, 8) + FLD16(p, 0x1E);
                FLD16(q, 0x10) = FLD16(q, 0x10) + FLD16(p, 0x20);
            }
        } else if (!(f & 0x100)) {
            FLD16(p, 0) = FLD16(p, 0) + FLD16(p, 0x1C);
            FLD16(p, 2) = FLD16(p, 2) + FLD16(p, 0x1E);
            FLD16(p, 4) = FLD16(p, 4) + FLD16(p, 0x20);
        }
        prev = p;
        p = (u8 *)FLD32(p, 0x24);
    }
}

// 0x800CB338
/* Ages the particle chain without a callback (UpdateParticleChain with NULL). */
void AgeParticleChain(u8 *list)
{
    UpdateParticleChain(list, NULL);
}

// 0x800CB358
/* Plays the effect `id` at `pos`: nothing for 0, bit 0x8000 selects PlaySoundWithPitchSpread (low byte, volume 0x12C), else PlaySoundAtPosition. */
void PlayEffectSoundAt(const s32 *pos, u32 id)
{
    if ((id & 0xFFFF) != 0) {
        if (id & 0x8000) {
            PlaySoundWithPitchSpread(pos, id & 0xFF, 0, 0x12C);
        } else {
            PlaySoundAtPosition(pos, id & 0xFFFF);
        }
    }
}

// 0x800CB3A0
/* State function of a particle emitter object (probably): state 3 loads the texture offset of page 6, the repeat count (descriptor
 * EmitterDescriptors + 34 * halfword 0x34, +4) and spawn interval (+6), clears the particle list (ClearParticleList), goes to 0x1A and plays
 * the effect (PlayEffectSoundAt, +0x12). Each frame (flag 0x100 of descriptor halfword 2 keeps the object near the camera, DrawFlareAtWorldPos)
 * it counts the repeat count down (then StopAllSourceSounds and state 0x19), spawns a particle (AllocParticle, InitParticleFromEmitter) every
 * interval and ages/draws the list (AgeParticleChain, DrawFadingParticleSprites). State 0x19 waits for the list to run out and returns 2. */
u32 ParticleEmitterState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s4 = s0;
    u8 *e = EmitterDescriptors + (s16)FLD16(s0, 0x34) * 34;
    u8 *s3 = s0 + 0x58;
    u32 st = FLD16(f, 0x32);
    u8 *p;
    s32 v;

    if (st == 0x19) {
        if (FLD16(e, 2) & 0x100) {
            DrawFlareAtWorldPos(s4, 0x2000);
        }
        if (FLD32(s0, 0x58) == 0) {
            return 2;
        }
    } else {
        if (st < 0x1A && st == 3) {
            FLD32(s0, 0x38) = (u32)GetTextureOffset(6);
            FLD32(s0, 0x3C) = (s16)FLD16(e, 4);
            FLD32(s0, 0x40) = 1;
            FLD32(s0, 0x44) = (s16)FLD16(e, 6);
            ClearParticleList(s3);
            FLD16(f, 0x32) = 0x1A;
            PlayEffectSoundAt((const s32 *)s0, FLD16(e, 0x12));
        }
        if (FLD16(e, 2) & 0x100) {
            DrawFlareAtWorldPos(s4, 0x2000);
        }
        v = (s32)FLD32(s0, 0x3C) - 1;
        FLD32(s0, 0x3C) = v;
        if (!(v > 0)) {
            StopAllSourceSounds(s4);
            FLD16(f, 0x32) = 0x19;
        }
        v = (s32)FLD32(s0, 0x40) - 1;
        FLD32(s0, 0x40) = v;
        if (!(v > 0)) {
            FLD32(s0, 0x40) = FLD32(s0, 0x44);
            p = AllocParticle((Actor *)s4, s3);
            if (p != NULL) {
                InitParticleFromEmitter(p, e, (u8 *)FLD32(s0, 0x38));
            }
        }
    }
    AgeParticleChain(s3);
    DrawFadingParticleSprites(e, s4, (u8 *)FLD32(s0, 0x38), s3);
    return 0;
}

// 0x800CB540
/* State function of a map particle emitter (probably): needs the model slot word OverlayLoadArea[halfword 0x2A] not 0xF (else returns 2).
 * State 3 clears the list, takes the interval (descriptor +6) as the record's spawn interval (+0x1A), starts the timer ClearSoundSlot
 * and goes to state 0x22 (record byte 0x13 below 0x80) or 0x23; state 0x1A and the other states keep the emitter running: by the
 * distance to the camera it starts (< 0x2600, PlaySoundAtSource) or stops (> 0x2800, StopSourceSoundInSlot) the ambient sound of the descriptor
 * (+0x12), spawns a particle every interval; state 0x19 ends it (StopAllSourceSounds, ClearSoundSlot, state 0x22). Finally the list is aged
 * and drawn. Returns 0 (or 2 when the model is not ready). */
u32 MapParticleEmitterState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s5 = (u8 *)FLD32(s0, 0x34);
    u8 *e = EmitterDescriptors + (s8)s5[0x10] * 34;
    u8 *tex = GetTextureOffset(6);
    u8 *s1 = s0;
    u8 *s3 = s0 + 0x48;
    u32 st;
    s32 dist;
    u8 *p;

    if ((((u32 *)OverlayLoadArea)[(s16)FLD16(s1, 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    st = FLD16(f, 0x32);
    if (st == 3) {
        ClearParticleList(s3);
        FLD16(s5, 0x1A) = FLD16(e, 6);
        FLD16(s0, 0x3E) = 1;
        ClearSoundSlot(s0 + 0x3C);
        FLD16(f, 0x32) = s5[0x13] < 0x80 ? 0x22 : 0x23;
        goto draw;
    }
    if (st == 0x22) {
        goto draw;
    }
    if (st == 0x19) {
        StopAllSourceSounds(s1);
        ClearSoundSlot(s0 + 0x3C);
        ClearParticleList(s3);
        FLD16(f, 0x32) = 0x22;
        goto draw;
    }
    if (st == 0x1A) {
        FLD16(f, 0x32) = 0x23;
    }
    if ((s16)FLD16(e, 0x12) != 0) {
        dist = ApproxDistance2D(RenderCameraPosition[0] - FLD32(s1, 0), RenderCameraPosition[2] - FLD32(s1, 8));
        if ((s16)FLD16(s0, 0x3C) == -1) {
            if (dist < 0x2600) {
                PlaySoundAtSource((const s32 *)s1, e[0x12], s0 + 0x3C, 0);
            }
        } else if (dist > 0x2800) {
            StopSourceSoundInSlot((const s32 *)s1, e[0x12], s0 + 0x3C);
        }
    }
    FLD16(s0, 0x3E) = FLD16(s0, 0x3E) - 1;
    if ((s16)FLD16(s0, 0x3E) <= 0) {
        FLD16(s0, 0x3E) = FLD16(s5, 0x1A);
        p = AllocParticle((Actor *)s1, s3);
        if (p != NULL) {
            InitParticleFromEmitter(p, e, tex);
        }
    }
draw:
    if (FLD32(s3, 0) != 0) {
        AgeParticleChain(s3);
        DrawFadingParticleSprites(e, s1, tex, s3);
    }
    return 0;
}

// 0x800CB788
/* Particle initialiser (grey puff): colour 0x80, position x / y random in -0x80..0x7F, texture 0x19, size 0xC8, life 0x14, no
 * velocity or angle, flags 2; counts the halfword 0x22 up. */
void InitGreyPuff(u8 *p)
{
    u32 ph = FLD16(p, 0x22);

    p[0x18] = 0x80;
    p[0x19] = 0x80;
    p[0x1A] = 0x80;
    FLD16(p, 0) = (GetRandomNumber() & 0xFF) - 0x80;
    FLD16(p, 2) = (GetRandomNumber() & 0xFF) - 0x80;
    p[0x29] = 0x19;
    FLD16(p, 0x10) = 0xC8;
    FLD16(p, 0x12) = 0xC8;
    p[0x28] = 0x14;
    FLD16(p, 4) = 0;
    FLD16(p, 0x1C) = 0;
    FLD16(p, 0x1E) = 0;
    FLD16(p, 0x20) = 0;
    FLD16(p, 8) = 0;
    FLD16(p, 0xA) = 0;
    FLD16(p, 0xC) = 0;
    FLD16(p, 0x2A) = 2;
    FLD16(p, 0x22) = ph + 1;
}

// 0x800CB828
/* Particle update, fire puff: the first frame initialises the puff (InitGreyPuff) at height -0xC8, texture 0xE, upright angle,
 * random spin, orange colour (0x82, 0x6A, 0x64), life 0x28; every frame it grows by 0xB4 and fades (red -5, green -6, blue -6).
 * Returns 0 when the red is used up, else 1. */
u32 ParticleFirePuff(u8 *p)
{
    u32 r;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 2) = -0xC8;
        p[0x29] = 0xE;
        FLD16(p, 0) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0x400;
        FLD16(p, 0x2A) = (FLD16(p, 0x2A) | 1) & 0xFFFD;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x18] = 0x82;
        p[0x19] = 0x6A;
        p[0x1A] = 0x64;
        p[0x28] = 0x28;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0xB4;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0xB4;
    r = p[0x18];
    if (r < 6) {
        return 0;
    }
    p[0x18] = r - 5;
    if (!(p[0x19] < 7)) {
        p[0x19] = p[0x19] - 6;
    }
    if (!(p[0x1A] < 7)) {
        p[0x1A] = p[0x1A] - 6;
    }
    return 1;
}

// 0x800CB938
/* Particle update, smoke puff: the first frame initialises the puff and sets the rise speed 0x5A + rand & 0x1F; every frame it
 * grows (0x78 / 0x96), steps the texture on even life values up to 0x1E (then returns 0) and fades all colours by 4. Returns 1. */
u32 ParticleSmokePuff(u8 *p)
{
    u32 v;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x1F) + 0x5A;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0x78;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0x96;
    if (!(p[0x28] & 1)) {
        v = p[0x29];
        if (!(v < 0x1E)) {
            return 0;
        }
        p[0x29] = v + 1;
    }
    p[0x18] = p[0x18] - 4;
    p[0x1A] = p[0x1A] - 4;
    p[0x19] = p[0x19] - 4;
    return 1;
}

// 0x800CBA04
/* Particle update, quick puff: the first frame initialises the puff; every frame the texture steps on, the size grows by 0x55 and
 * the colour fades by 8; at texture 0x20 the particle ends (returns 0). Returns 1. */
u32 ParticleQuickPuff(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    p[0x29] = p[0x29] + 1;
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0x55;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0x55;
    if (!(p[0x29] < 0x20)) {
        return 0;
    }
    p[0x18] = p[0x18] - 8;
    p[0x1A] = p[0x1A] - 8;
    p[0x19] = p[0x19] - 8;
    return 1;
}

// 0x800CBAB8
/* Particle update, rising dust: the first frame initialises the puff with rise speed 0x5A + rand & 0x1F, light grey (0xE4) and a
 * random y offset; every frame it grows (0xA0 / 0xC8), steps the texture every fourth life value up to 0x1E (then returns 0) and
 * fades (red -3, green / blue -6). Returns 1. */
u32 ParticleRisingDust(u8 *p)
{
    u32 v;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x1F) + 0x5A;
        p[0x18] = 0xE4;
        p[0x19] = 0xE4;
        p[0x1A] = 0xE4;
        FLD16(p, 2) = FLD16(p, 2) + (GetRandomNumber() & 0xFF) + 0xFF80;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0xA0;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0xC8;
    if ((p[0x28] & 3) == 0) {
        v = p[0x29];
        if (!(v < 0x1E)) {
            return 0;
        }
        p[0x29] = v + 1;
    }
    p[0x18] = p[0x18] - 3;
    p[0x1A] = p[0x1A] - 6;
    p[0x19] = p[0x19] - 6;
    return 1;
}

// 0x800CBBB4
/* Particle update, expanding ring: the first frame sets colour 0xB4, size 0x24, life 0xC, flags 6 and clears position, angles and
 * velocity; every frame the size grows by 0x19 and the colour fades by 0xE. Returns 1. */
u32 ParticleExpandingRingBase(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xB4;
        p[0x19] = 0xB4;
        p[0x1A] = 0xB4;
        FLD16(p, 0x10) = 0x24;
        FLD16(p, 0x12) = 0x24;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 6;
    } else {
        FLD16(p, 0x10) = FLD16(p, 0x10) + 0x19;
        p[0x18] = p[0x18] - 0xE;
        FLD16(p, 0x12) = FLD16(p, 0x12) + 0x19;
        p[0x1A] = p[0x1A] - 0xE;
        p[0x19] = p[0x19] - 0xE;
    }
    return 1;
}

// 0x800CBC60
/* Particle update: expanding ring with texture 0x13 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex13(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBC84
/* Particle update: expanding ring with texture 0x15 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex15(u8 *p)
{
    p[0x29] = 0x15;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCA8
/* Particle update: expanding ring with texture 0x14 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex14(u8 *p)
{
    p[0x29] = 0x14;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCCC
/* Particle update: expanding ring with texture 0x18 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex18(u8 *p)
{
    p[0x29] = 0x18;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCF0
/* Particle update, flicker: the first frame sets colour 0xC8, size 0x80 x 0x40, life 4, flags 4; every frame position and angles are
 * randomised (position +-0x100) and the texture is 0x46 + rand & 3. Returns 1. */
u32 ParticleFlicker(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xC8;
        p[0x19] = 0xC8;
        p[0x1A] = 0xC8;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 4;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 2) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 4) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 8) = GetRandomNumber() & 0xFFF;
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    p[0x29] = (GetRandomNumber() & 3) + 0x46;
    return 1;
}

// 0x800CBDBC
/* Particle update, falling spark: the first frame clears position and angles and sets random velocities (x, z in -16..15, y
 * 80 - rand & 0x3F), size 0x10 x 0x20, texture 0x33, life 0x10; every frame it spins (angle 0xC +0xC8, 8 +0x12C), the y speed drops
 * by 6 down to -0x3B and the colour is life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingSpark(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x50 - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x10) = 0x10;
        FLD16(p, 0x12) = 0x20;
        p[0x28] = 0x10;
        FLD16(p, 0x20) = s0;
        p[0x29] = 0x33;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0x12C) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 6;
    }
    p[0x18] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x19] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CBF0C
/* Particle update, expanding smoke ring: the first frame sets size 0x66, grey 0x80, life 6, texture 0x51, flags 4 and clears the
 * position, angles and velocity; later frames (flags |= 2) use texture 0xE, grow by 0x15 / 0x20 and fade by 0xC; the angle 0xC is
 * random every frame. Returns 1. */
u32 ParticleSmokeRing(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x10) = 0x66;
        FLD16(p, 0x12) = 0x66;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        p[0x28] = 6;
        p[0x29] = 0x51;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 4;
    } else {
        FLD16(p, 0x2A) = f | 2;
        p[0x29] = 0xE;
        FLD16(p, 0x10) = FLD16(p, 0x10) + 0x15;
        FLD16(p, 0x12) = FLD16(p, 0x12) + 0x20;
        p[0x18] = p[0x18] - 0xC;
        p[0x19] = p[0x19] - 0xC;
        p[0x1A] = p[0x1A] - 0xC;
        FLD16(p, 0x1E) = FLD16(p, 0x1E) + 1;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800CC008
/* Particle update, tumbling debris: the first frame gives it a random position (+-0x7F), random velocities (x, z in -32..31, y up to
 * 127), size 0x20 x 0x40, grey 0x50, life 0x40, texture 0x52 and a random spin speed (halfword 6); every frame it spins by
 * that speed and falls (y speed -10 down to -0x63). Returns 1. */
u32 ParticleTumblingDebris(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 2) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 4) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x10) = 0x20;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 0x40;
        p[0x29] = 0x52;
        FLD16(p, 0x2A) = 4;
        FLD16(p, 0x20) = s0;
        p[0x18] = 0x50;
        p[0x19] = 0x50;
        p[0x1A] = 0x50;
        FLD16(p, 6) = GetRandomNumber() & 0xFF;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + (s16)FLD16(p, 6) / 2) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 6) + FLD16(p, 8)) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x63)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 0xA;
    }
    return 1;
}

// 0x800CC158
/* Particle update, ring flash (texture 0x13): the first frame sets grey 0xA0, size 0x40, life 0xC, flags 0x206 and clears position,
 * angles and velocity; every frame the colour fades by 8. Returns 1. */
u32 ParticleRingFlashTex13(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x29] = 0x13;
        p[0x18] = 0xA0;
        p[0x19] = 0xA0;
        p[0x1A] = 0xA0;
        FLD16(p, 0x10) = 0x40;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 0x206;
    } else {
        p[0x18] = p[0x18] - 8;
        p[0x1A] = p[0x1A] - 8;
        p[0x19] = p[0x19] - 8;
    }
    return 1;
}

// 0x800CC1F4
/* Particle update, big ring flash: like ParticleRingFlashTex13 with grey 0x80 and size 0x100 (the texture is left to the caller). Returns 1. */
u32 ParticleBigRingFlash(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 0x206;
    } else {
        p[0x18] = p[0x18] - 8;
        p[0x1A] = p[0x1A] - 8;
        p[0x19] = p[0x19] - 8;
    }
    return 1;
}

// 0x800CC288
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashA(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2AC
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), second entry. */
u32 ParticleBigRingFlashB(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2D0
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), third entry. */
u32 ParticleBigRingFlashC(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2F4
/* Particle update: big ring flash with texture 0x43 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashTex43(u8 *p)
{
    p[0x29] = 0x43;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC318
/* Particle update, ember: the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F), a random orange-yellow colour
 * (0xF + rand & 0xF, blue 0xA), a random angle, size 0x2A, texture 9, life 0x23; every frame it spins and the y speed drops by 3
 * down to -0x3B. Returns 1. */
u32 ParticleEmber(u8 *p)
{
    s32 s0;
    u32 c;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 0x1C) = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x3C - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x20) = s0;
        c = (GetRandomNumber() & 0xF) + 0xF;
        p[0x18] = c;
        p[0x19] = c;
        p[0x1A] = 0xA;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x29] = 9;
        p[0x28] = 0x23;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 3;
    }
    return 1;
}

// 0x800CC428
/* Particle update, glowing ember: like ParticleEmber but with velocities x, z in -32..31, y up to 127, life 8; every frame it spins
 * and the y speed drops by 3 down to -0x3B; the colour is orange scaled by the remaining life (red 85 / 16, green 45 / 8, blue 15 / 8 of
 * it). Returns 1. */
u32 ParticleGlowingEmber(u8 *p)
{
    s32 s0;
    s32 l;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = ~GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x20) = s0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x29] = 9;
        p[0x28] = 8;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 3;
    }
    l = p[0x28];
    p[0x18] = (l * 85) >> 4;
    p[0x19] = (l * 45) >> 3;
    p[0x1A] = (l * 15) >> 3;
    return 1;
}

// 0x800CC564
/* Particle update, spinning chip: the first frame clears position and angles and sets random velocities (x, z in -32..31, y up to
 * 100), size 0x20, texture 0x59, life 0x10; every frame it spins (0xC +0x64, 8 +0xC8), the y speed drops by 6 down to -0x3B and
 * the colour is life * 4 plus a random 0..15 / 0..31. Returns 1. */
u32 ParticleSpinningChip(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = 0x64 - (GetRandomNumber() & 0x7F);
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x10) = 0x20;
        FLD16(p, 0x12) = 0x20;
        p[0x28] = 0x10;
        FLD16(p, 0x20) = s0;
        p[0x29] = 0x59;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x64) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 6;
    }
    p[0x18] = p[0x28] * 4 + (GetRandomNumber() & 0xF);
    p[0x19] = p[0x28] * 4 + (GetRandomNumber() & 0xF);
    p[0x1A] = p[0x28] * 4 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CC6A4
/* Particle update, hot ember: the first frame runs ParticleEmber, adds 0x1E to the y speed and picks a red-orange colour (0x64 + rand
 * & 0x3F, blue 0); then it behaves like ParticleEmber. Returns 1. */
u32 ParticleHotEmber(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleEmber(p);
        FLD16(p, 0x1E) = FLD16(p, 0x1E) + 0x1E;
        p[0x18] = (GetRandomNumber() & 0x3F) + 0x64;
        p[0x19] = (GetRandomNumber() & 0x3F) + 0x64;
        p[0x1A] = 0;
    }
    return ParticleEmber(p) & 0xFFFF;
}

// 0x800CC724
/* State function of a smoke / dust emitter object (probably): descriptor SmokeEmitterDescriptors + 8 * halfword 0x34 (+0 particle function,
 * +4 repeat count, +5 interval, +6 ambient effect id). State 3 loads the texture offset of page 6 and clears the list; the ambient
 * effect (PlayEffectSoundAt / StopSourceSoundInSlot) follows the camera distance (start within 0x2600, stop beyond 0x2800); the repeat count
 * counts down (state 0x19 at the end, StopAllSourceSounds); every interval a burst of 1, 4 or 8 particles (by the descriptor id 0x4C..0x54)
 * is spawned (their halfword 0x22 cleared); the list is aged with the descriptor's function and drawn (DrawParticleChain). State 0x19
 * stops the effect when the list is empty and returns 2. Returns 0 or 2. */
u32 SmokeEmitterState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *e = SmokeEmitterDescriptors + (s16)FLD16(s1, 0x34) * 8;
    u8 *s5 = s1 + 0x58;
    u32 st = FLD16(f, 0x32);
    s32 dist, v;
    u32 cnt, i;
    u8 *p;

    if (st == 0x19) {
        if (FLD32(s1, 0x58) == 0) {
            StopSourceSoundInSlot((const s32 *)s1, e[6], NULL);
            return 2;
        }
    } else {
        if (st == 3) {
            FLD32(s1, 0x38) = (u32)GetTextureOffset(6);
            FLD32(s1, 0x4C) = 0;
            FLD32(s1, 0x3C) = e[4];
            FLD32(s1, 0x40) = 1;
            FLD32(s1, 0x58) = 0;
            FLD32(s1, 0x44) = e[5];
            ClearParticleList(s5);
            FLD16(f, 0x32) = 0x1A;
        }
        if (FLD16(e, 6) != 0) {
            dist = ApproxDistance2D(RenderCameraPosition[0] - FLD32(s2, 0), RenderCameraPosition[2] - FLD32(s2, 8));
            if (FLD32(s1, 0x4C) == 0) {
                if (dist < 0x2600) {
                    PlayEffectSoundAt((const s32 *)s2, FLD16(e, 6));
                    FLD32(s1, 0x4C) = (u32)s2;
                }
            } else if (dist > 0x2800) {
                StopSourceSoundInSlot((const s32 *)s2, e[6], NULL);
                FLD32(s1, 0x4C) = 0;
            }
        }
        v = (s32)FLD32(s1, 0x3C) - 1;
        FLD32(s1, 0x3C) = v;
        if (!(v > 0)) {
            StopAllSourceSounds(s2);
            FLD16(f, 0x32) = 0x19;
        }
        v = (s32)FLD32(s1, 0x40) - 1;
        FLD32(s1, 0x40) = v;
        if (!(v > 0)) {
            s32 k = (s16)(FLD16(s1, 0x34) - 0x4C);

            FLD32(s1, 0x40) = FLD32(s1, 0x44);
            switch (k) {
            case 0:
            case 6:
            case 8:
                cnt = 4;
                break;
            case 4:
            case 7:
                cnt = 8;
                break;
            default:
                cnt = 1;
                break;
            }
            for (i = 0; i < cnt; i++) {
                p = AllocParticle((Actor *)s2, s5);
                if (p != NULL) {
                    FLD16(p, 0x22) = 0;
                }
            }
        }
    }
    UpdateParticleChain(s5, (u32 (*)(Particle *))FLD32(e, 0));
    DrawParticleChain((Actor *)s2, (void *)FLD32(s1, 0x38), s5);
    return 0;
}

// 0x800CC980
/* Creates an effect emitter slot of the effect id `id` at the position `pos` (probably): takes a slot (AllocFileSlot), sets its class
 * 0xE00 | id (id 0x17 becomes 0x19 unless AreaVariant is 1), the state function (id 0x7F: WeaponGlowState, ids below 0x40:
 * ParticleEmitterState, else SmokeEmitterState), the position words and the id into its block (+0x34) and links it into the list EffectSlotList.
 * Returns the slot, or NULL. */
FileSlot *CreateEffectEmitter(void *pos_, int id_)
{
    const s32 *pos = (const s32 *)pos_;
    FileSlot *s0 = AllocFileSlot(NULL, -1);
    u32 id = id_;
    u8 *blk;
    u32 t;

    if (s0 == NULL) {
        return NULL;
    }
    if (AreaVariant[0] != 1) {
        if ((id & 0xFFFF) == 0x17) {
            id = 0x19;
        }
    }
    FLD16(s0, 0x36) = id | 0xE00;
    t = id & 0xFFFF;
    if (t == 0x7F) {
        FLD32(s0, 8) = (u32)WeaponGlowState;
    } else if (t < 0x40) {
        FLD32(s0, 8) = (u32)ParticleEmitterState;
    } else {
        FLD32(s0, 8) = (u32)SmokeEmitterState;
    }
    blk = (u8 *)FLD32(s0, 0x38);
    FLD32(blk, 0) = pos[0];
    FLD32(blk, 4) = pos[1];
    FLD16(blk, 0x34) = id;
    FLD32(blk, 8) = pos[2];
    InsertSlotAtFront(EffectSlotList[0], s0);
    return s0;
}

// 0x800CCA98
/* Particle update, spark shower: the first frame sets grey 0x80, flags 1 and 4 and random velocities (x, z in -63..64, y 40..103);
 * later frames lower the y speed by 10 (down to -0x78), fade the colour by 2 and jitter the four corner positions by -15..16 each
 * frame. Returns 1. */
u32 ParticleSparkShower(u8 *p)
{
    u32 f = FLD16(p, 0x2A);
    u32 i;
    u8 *q;

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 1;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x1C) = (GetRandomNumber() & 0x7F) - 0x3F;
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x3F) + 0x28;
        FLD16(p, 0x20) = (GetRandomNumber() & 0x7F) - 0x3F;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    FLD16(p, 0x1E) = FLD16(p, 0x1E) - 0xA;
    if ((s16)FLD16(p, 0x1E) < -0x78) {
        FLD16(p, 0x1E) = -0x78;
    }
    p[0x18] = p[0x18] - 2;
    p[0x1A] = p[0x1A] - 2;
    p[0x19] = p[0x19] - 2;
    for (i = 0; (i & 0xFFFF) < 4; i++) {
        q = p + (i & 0xFFFF) * 2;
        FLD16(q, 0) = FLD16(q, 0) + (GetRandomNumber() & 0x1F) + 0xFFF1;
        FLD16(q, 8) = FLD16(q, 8) + (GetRandomNumber() & 0x1F) + 0xFFF1;
        FLD16(q, 0x10) = FLD16(q, 0x10) + (GetRandomNumber() & 0x1F) + 0xFFF1;
    }
    return 1;
}

// 0x800CCBF8
/* Particle update, rising wisp: the first frame sets grey 0x80 and clears the velocity; later frames re-randomise the x / z velocity
 * (-31..32) at the life values 0xE and 9, lower the y speed by 2 down to -0x1E while the life is at least 0xF, and shift the colour
 * (red -3, green -3, blue +3). Returns 1. */
u32 ParticleRisingWisp(u8 *p)
{
    u32 f = FLD16(p, 0x2A);
    u32 l;

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 1;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    l = p[0x28];
    if (l == 0xE || l == 9) {
        FLD16(p, 0x1C) = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = (GetRandomNumber() & 0x3F) - 0x1F;
    }
    if (!(p[0x28] < 0xF)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 2;
        if ((s16)FLD16(p, 0x1E) < -0x1E) {
            FLD16(p, 0x1E) = -0x1E;
        }
    }
    p[0x18] = p[0x18] - 3;
    p[0x1A] = p[0x1A] + 3;
    p[0x19] = p[0x19] - 3;
    return 1;
}

// 0x800CCD08
/* Particle update: ParticleSparkShower (spark shower) with the x velocity cleared and the colour shifted (red -2, green -2, blue +4).
 * Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerBlue(u8 *p)
{
    u32 r = ParticleSparkShower(p) & 0xFFFF;

    if (r != 0) {
        FLD16(p, 0x1C) = 0;
        p[0x18] = p[0x18] - 2;
        p[0x1A] = p[0x1A] + 4;
        p[0x19] = p[0x19] - 2;
    }
    return r;
}

// 0x800CCD68
/* Particle update: ParticleSparkShower (spark shower) with its quad folded on the first frame (corner 3 = corner 1, corner 2 = corner 0)
 * and the colour shifted (green +4, blue -2). Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerFolded(u8 *p)
{
    u32 r;

    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkShower(p);
        FLD16(p, 6) = FLD16(p, 2);
        FLD16(p, 0xE) = FLD16(p, 0xA);
        FLD16(p, 0x16) = FLD16(p, 0x12);
        FLD16(p, 4) = FLD16(p, 0);
        FLD16(p, 0xC) = FLD16(p, 8);
        FLD16(p, 0x14) = FLD16(p, 0x10);
    }
    r = ParticleSparkShower(p) & 0xFFFF;
    if (r != 0) {
        p[0x19] = p[0x19] + 4;
        p[0x1A] = p[0x1A] - 2;
    }
    return r;
}

// 0x800CCE08
/* State function of a debris cloud object (probably): state 3 goes to state 0x19; every frame the particle list (+0x58) is aged with the
 * function stored in +0x4C (UpdateParticleChain) and drawn as quads (DrawParticleQuads). Returns 0. */
u32 DebrisCloudState(FileSlot *f)
{
    u8 *o = (u8 *)FLD32(f, 0x38);
    u8 *list = o + 0x58;

    if (FLD16(f, 0x32) == 3) {
        FLD16(f, 0x32) = 0x19;
    }
    UpdateParticleChain(list, (u32 (*)(Particle *))FLD32(o, 0x4C));
    DrawParticleQuads((Actor *)o, o, NULL, list);
    return 0;
}

// 0x800CCE9C
/* Creates a debris particle (AllocParticle for the actor/list given) from the model face `face` (four vertex indices in halfwords 0..6,
 * flag bit 0 of byte 0xB = triangle): each corner is the vertex (x, y from `xy`, z from `zs`) rotated by the current GTE matrix
 * (ApplyRotMatrix) and stored in the particle's corner tables (+0, +8, +0x10 halfwords); the particle gets flag 0x20, the face halfword
 * 8 as phase and a life of 0x14 + rand & 7. Returns 1, or 0 when no particle is free. */
u32 CreateDebrisParticle(Actor *a, void *list, u16 *face, s16 *xy, u16 *zs)
{
    u8 *p = (u8 *)AllocParticle(a, list);
    s16 sv[4];
    s32 out[4];
    u32 idx;
    u32 k;

    if (p == NULL) {
        return 0;
    }
#define CORNER(n, idxexpr)                                                                                          \
    do {                                                                                                            \
        idx = (idxexpr);                                                                                            \
        sv[2] = zs[idx];                                                                                            \
        sv[0] = xy[idx * 2];                                                                                        \
        sv[1] = xy[idx * 2 + 1];                                                                                    \
        ApplyRotMatrix(sv, out);                                                                                    \
        FLD16(p, (n) * 2) = out[0];                                                                                 \
        FLD16(p, 8 + (n) * 2) = out[1];                                                                             \
        FLD16(p, 0x10 + (n) * 2) = out[2];                                                                          \
    } while (0)
    CORNER(0, face[1]);
    CORNER(1, face[0]);
    CORNER(2, face[2]);
    if (!(((u8 *)face)[0xB] & 1)) {
        CORNER(3, face[3]);
    } else {
        FLD16(p, 6) = FLD16(p, 2);
        FLD16(p, 0xE) = FLD16(p, 0xA);
        FLD16(p, 0x16) = FLD16(p, 0x12);
    }
#undef CORNER
    k = face[4];
    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x20;
    FLD16(p, 0x22) = k;
    p[0x28] = (GetRandomNumber() & 7) + 0x14;
    return 1;
}

// 0x800CD128
/* Breaks the model record `m` of the actor `a` into debris: creates the cloud object (DebrisCloudState), copies the actor position,
 * stores the particle function `fn` in +0x4C and the model data (word 0xC, or the owner record's word 0x228) in the block, then
 * turns every second face of the face list (model +8; ends at the face with bit 0x80 in byte 0xA) into a particle (CreateDebrisParticle with
 * the rotation matrix of the actor angles at +0x10 loaded into the GTE) and links the object into the list GameSlotList. */
void SpawnDebrisCloud(Actor *a_, void *m_, s16 *xy, u16 *zs, void *fn)
{
    u8 *a = (u8 *)a_;
    u8 *m = (u8 *)m_;
    FileSlot *slot;
    u8 *obj;
    u8 *s3;
    u8 *face;
    u32 owner;
    u32 i;
    u8 mat[32];

    if (m == NULL) {
        return;
    }
    slot = AllocFileSlot((FileCb)DebrisCloudState, -1);
    if (slot == NULL) {
        return;
    }
    obj = (u8 *)FLD32(slot, 0x38);
    owner = FLD32(a, 0x2C);
    FLD32(obj, 0x50) = 0;
    FLD32(obj, 0x38) = FLD32(m, 0xC);
    s3 = obj + 0x58;
    if (FLD32(m, 0xC) == 0 && owner != 0) {
        FLD32(obj, 0x50) = FLD32((u8 *)owner, 0x228);
    }
    FLD32(obj, 0) = FLD32(a, 0);
    FLD32(obj, 4) = FLD32(a, 4);
    FLD32(obj, 8) = FLD32(a, 8);
    ClearParticleList(s3);
    FLD32(obj, 0x4C) = (u32)fn;
    face = (u8 *)FLD32(m, 8);
    PushMatrix();
    BuildRotationMatrix(a + 0x10, mat);
    SetRotMatrix(mat);
    if (!(face[0xA] & 0x80)) {
        i = 0;
        do {
            if (!(i & 1)) {
                CreateDebrisParticle((Actor *)obj, s3, (u16 *)face, xy, zs);
            }
            face += 0xC;
            i++;
        } while (!(face[0xA] & 0x80));
    }
    PopMatrix();
    InsertSlotAtFront(GameSlotList, slot);
}

// 0x800CD2A8
/* Breaks the model record `m` into debris with the spark shower particle function (SpawnDebrisCloud with ParticleSparkShower and the model's
 * vertex tables at +0x10 / +0x14). */
void BreakModelIntoDebris(void *a, void *m_)
{
    u8 *m = (u8 *)m_;

    SpawnDebrisCloud((Actor *)a, m, (s16 *)FLD32(m, 0x10), (u16 *)FLD32(m, 0x14), (void *)ParticleSparkShower);
}

// 0x800CD2DC
/* Breaks an object into debris by the mode (probably a destruction effect): modes 1, 2, 3, 5 call SpawnDebrisCloud for the model record
 * (+0x3C) with the vertex tables of the object block (+0x20 / +0x5E8) and the particle function ParticleSparkShowerBlue, ParticleSparkShowerFolded, ParticleRisingWisp
 * or ParticleSparkShower; modes 2 and 4 also create two effect emitters 0x4C at 0x200 and 0x400 above the actor. Mode 0 and the modes
 * from 6 on do nothing. */
void BreakObjectIntoDebris(void *a_, void *o_, int mode_)
{
    u8 *a = (u8 *)a_;
    u8 *o = (u8 *)o_;
    u32 mode = mode_ & 0xFFFF;
    u8 *blk = (u8 *)FLD32(o, 0x38);
    s32 pos[3];
    void *fn = NULL;

    switch (mode) {
    case 1:
        fn = (void *)ParticleSparkShowerBlue;
        break;
    case 2:
        fn = (void *)ParticleSparkShowerFolded;
        break;
    case 3:
        fn = (void *)ParticleRisingWisp;
        break;
    case 5:
        fn = (void *)ParticleSparkShower;
        break;
    case 4:
        break;
    default:
        return;
    }
    if (mode != 4) {
        SpawnDebrisCloud((Actor *)a_, (void *)FLD32(o, 0x3C), (s16 *)(blk + 0x20), (u16 *)(blk + 0x5E8), fn);
    }
    if (mode == 2 || mode == 4) {
        pos[0] = FLD32(a, 0);
        pos[1] = FLD32(a, 4) + 0x200;
        pos[2] = FLD32(a, 8);
        CreateEffectEmitter(pos, 0x4C);
        pos[1] = pos[1] + 0x200;
        CreateEffectEmitter(pos, 0x4C);
    }
}

// 0x800CD3E4
/* Draws a screen aligned textured quad (GPU code 0x2E, length 9) at (x, y): the corners come from the texture record `tex`
 * (u0 / v0 at +0 / +1, u1 / v1 at +4 / +9, uv words at +0, +4, halfwords +8 / +0xC), its size is the record's size times `scale` /
 * 4096, the colour is `col` times `bright` / 4096. The primitive goes to the first slot of the ordering table CurrentOrderingTable. Nothing
 * is drawn when the primitive buffer is nearly full. */
void DrawScreenQuad(s32 x, s32 y, const u8 *tex, u32 bright_, u32 scale_, const u8 *col)
{
    u8 *prim = (u8 *)PrimitiveBufferCursor;
    u32 scale = scale_ & 0xFFFF;
    u32 bright = bright_ & 0xFFFF;
    s32 dw, dh;
    u8 *ot;

    if (!(PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd)) {
        return;
    }
    PrimitiveBufferCursor = PrimitiveBufferCursor + 0x28;
    PrimitiveCount = PrimitiveCount + 1;
    dw = (tex[4] - tex[0]) * scale;
    dh = (tex[9] - tex[1]) * scale;
    FLD32(prim, 0xC) = FLD32(tex, 0);
    FLD32(prim, 0x14) = FLD32(tex, 4);
    FLD32(prim, 0x1C) = FLD16(tex, 8);
    FLD32(prim, 0x24) = FLD16(tex, 0xC);
    FLD16(prim, 8) = x;
    FLD16(prim, 0xA) = y;
    FLD16(prim, 0x12) = y;
    FLD16(prim, 0x18) = x;
    FLD16(prim, 0x10) = x + (dw >> 12);
    FLD16(prim, 0x20) = x + (dw >> 12);
    FLD16(prim, 0x1A) = y + (dh >> 12);
    FLD16(prim, 0x22) = y + (dh >> 12);
    prim[4] = (col[0] * bright) >> 12;
    prim[5] = (col[1] * bright) >> 12;
    prim[3] = 9;
    prim[7] = 0x2E;
    prim[6] = (col[2] * bright) >> 12;
    ot = (u8 *)CurrentOrderingTable;
    FLD32(prim, 0) = (FLD32(prim, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
    FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim & 0xFFFFFF);
}

// 0x800CD558
/* Screen space spiral effect around the centre (0xA0, 0x78) of the screen: for the point `v` (x, y halfwords; ignored outside -0x20
 * .. 0x160) six rings are stepped; each ring moves the point along the ray from the centre by a pseudo random distance
 * (angle table SineTable, phase D_800D25AA, index modulo 400) and draws a flare quad (DrawScreenQuad) with texture
 * D_800D25AC[ring] and a colour from the wave table. `bright` is the overall brightness. */
void DrawFlareSpiral(s16 *v, int bright)
{
    s32 x = v[0];
    s32 fp, s4, s2;
    s32 a1, a3, t, k;
    u8 *tex;
    s16 *s0;
    s32 s5;
    u8 col[4];
    s32 nx, ny;
    s32 idx;

    if (x < -0x20 || x > 0x160) {
        return;
    }
    fp = x - 0xA0;
    s4 = v[1] - 0x78;
    s2 = SquareRoot0(fp * fp + s4 * s4);
    if (s2 == 0) {
        return;
    }
    tex = (u8 *)GetTextureOffset(6);
    s0 = (s16 *)(D_800D25AA);
    s5 = 0xA;
    for (k = 5;; k--) {
        a1 = s4 * 3 + fp * 2 + *s0;
        if (a1 < 0) {
            a1 = -a1;
        }
        a1 = a1 % 400 - 0xC8;
        nx = fp * a1 / s2 + 0xA0;
        ny = s4 * a1 / s2 + 0x78;
        v[0] = nx;
        v[1] = ny;
        t = ((a1 - s2) * SineTable[(a1 * 9 + *s0) & 0xFFF]);
        if (t < 0) {
            t = -t;
        }
        a3 = t >> 7;
        col[0] = (SineTable[(a1 * 10 + *s0) & 0xFFF] >> 8) + 0x20;
        col[1] = (SineTable[(a1 * 17 + *s0) & 0xFFF] >> 8) + 0x20;
        col[2] = (SineTable[(a1 * 29 + *s0) & 0xFFF] >> 8) + 0x20;
        if (a3 != 0) {
            idx = *(s16 *)((u8 *)D_800D25AC + s5);
            DrawScreenQuad((s16)v[0], (s16)v[1], tex + idx * 16, bright & 0xFFFF, a3 & 0xFFFF, col);
        }
        s0 = (s16 *)((u8 *)s0 - 2);
        s5 -= 2;
        if (k == 0) {
            break;
        }
    }
}

// 0x800CD850
/* Projects the world position `pos` to the screen with the camera matrix (relative to the camera, GTE RotTransPers) and, when it lies
 * in front of the camera and within x -0x20 .. 0x160, runs the flare effect (DrawFlareSpiral) at that screen point with brightness `bright`. */
void DrawFlareAtWorldPos(u8 *pos, int bright)
{
    s16 sv[4];
    s32 sxy[2];
    s32 p, flag;
    long r;

    PushMatrix();
    sv[0] = FLD32(pos, 0) - RenderCameraPosition[0];
    sv[1] = FLD32(pos, 4) - RenderCameraPosition[1];
    sv[2] = FLD32(pos, 8) - RenderCameraPosition[2];
    TransMatrix(DefaultCameraMatrix, ZeroVector);
    SetRotMatrix(DefaultCameraMatrix);
    SetTransMatrix(DefaultCameraMatrix);
    r = RotTransPers((void *)sv, sxy, &p, &flag);
    PopMatrix();
    if (r > 0 && (u16)(((u16 *)sxy)[0] + 0x20) < 0x181) {
        DrawFlareSpiral((s16 *)sxy, (s16)bright);
    }
}

// 0x800CD93C
/* Particle update: on the first frame only marks it initialised; afterwards (flag 2) the size shrinks to three quarters (+1) and the
 * green / blue colour fades by 0x10 per frame. Returns 1. */
u32 ParticleShrinkFade(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 4;
        return 1;
    }
    FLD16(p, 0x2A) = f | 2;
    FLD16(p, 0x10) = ((s16)FLD16(p, 0x10) * 3) >> 2;
    FLD16(p, 0x12) = ((s16)FLD16(p, 0x12) * 3) >> 2;
    p[0x19] = p[0x19] - 0x10;
    p[0x1A] = p[0x1A] - 0x10;
    FLD16(p, 0x10) = FLD16(p, 0x10) + 1;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 1;
    return 1;
}

// 0x800CD9C0
/* State function of the muzzle flash / gadget spark effect (probably) attached to the owner actor (+0x4C): state 3 loads the texture
 * offset of page 6 and clears the list; every frame the particle list is aged and refilled from a table of 8 byte offsets chosen by
 * the game mode AreaVariant (2 = alternative set) and the difficulty EffectModeBits & 3 (no effect for the other difficulties: returns 2).
 * The offsets are rotated by the owner's yaw (or by the player's target orientation when he aims, flag 4), producing per entry a flash
 * particle (texture 0x3F, colour 0xB4..0xF3, halved without the aiming boost) and, when the aim flag is set, two spark particles
 * (texture 0x20..0x27, size 0x40 x 0x100/0x180) that are copied to each other. State 0x19 waits for the list to run out and returns 2.
 * The list is drawn with ParticleShrinkFade and DrawParticleChain. Returns 0 (running) or 2 (done). */
u32 MuzzleFlashState(FileSlot *f)
{
    u8 *s7 = (u8 *)FLD32(f, 0x38);
    u8 *s4 = (u8 *)FLD32(s7, 0x4C);
    u8 *s5 = s7 + 0x58;
    u32 st = FLD16(f, 0x32);
    u8 *tbl;
    u32 n;
    u32 diff;
    u8 mat[32];
    u8 mat2[32];
    s16 sv[4];
    s16 ang[4];
    u16 yaw;
    u8 *s1, *s6, *s2, *s0, *s1p;
    u32 fp, i;
    s32 z;

    if (st == 0x19) {
        if (FLD32(s7, 0x58) != 0) {
            goto draw;
        }
        return 2;
    }
    if (st < 0x1A && st == 3) {
        FLD32(s7, 0x38) = (u32)GetTextureOffset(6);
        FLD16(f, 0x32) = 0x1A;
        ClearParticleList(s5);
    }
    AgeParticleChain(s5);
    diff = EffectModeBits[0] & 3;
    if (AreaVariant[0] == 2) {
        if (diff == 0) {
            tbl = D_800D25E8;
            n = 1;
        } else if (diff == 1) {
            tbl = D_800D2648;
            n = 1;
        } else {
            return 2;
        }
    } else {
        if (diff == 0) {
            tbl = D_800D25B8;
            n = 6;
        } else if (diff == 2) {
            tbl = D_800D2618;
            n = 2;
        } else {
            return 2;
        }
    }
    yaw = FLD16(s4, 0x12);
    BuildRotationMatrix(s4 + 0x10, mat);
    s1 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    s6 = NULL;
    if (FLD32(s7, 0x3C) != 0 || !(FLD32(s1, 0x58) & 4)) {
        fp = 1;
    } else {
        s6 = (u8 *)FLD32((u8 *)FLD32(s1, 0x4C), 0x38);
        ang[0] = FLD16(s6, 0x38);
        ang[1] = FLD16(s6, 0x3A);
        ang[2] = FLD16(s6, 0x3C);
        ang[0] = (-ang[0]) & 0xFFF;
        BuildRotationMatrix(ang, mat2);
        MulMatrix(mat, mat2);
        fp = (s16)FLD16(s1, 0x56) > 0;
    }
    s2 = (u8 *)FLD32(s5, 0);
    for (i = 0; i < n; i++) {
        sv[0] = FLD16(tbl, i * 8);
        sv[1] = FLD16(tbl, i * 8 + 2);
        sv[2] = FLD16(tbl, i * 8 + 4);
        if (FLD32(s7, 0x3C) != 0) {
            z = (s16)FLD16((u8 *)FLD32(s4, 0x38), 0x20);
            sv[2] = sv[2] + z / 3;
        }
        s0 = s2;
        if (s2 != NULL) {
            s2 = (u8 *)FLD32(s2, 0x24);
        } else {
            s0 = (u8 *)AllocParticle((Actor *)s4, s5);
        }
        if (s0 != NULL) {
            FLD16(s0, 8) = 0;
            FLD16(s0, 0xA) = 0;
            FLD16(s0, 0xC) = 0;
            FLD16(s0, 0x1C) = 0;
            FLD16(s0, 0x1E) = 0;
            FLD16(s0, 0x20) = 0;
            s0[0x18] = (GetRandomNumber() & 0x3F) + 0xB4;
            s0[0x19] = (GetRandomNumber() & 0x3F) + 0xB4;
            s0[0x1A] = 0x80;
            if ((fp & 0xFFFF) == 0) {
                s0[0x18] = s0[0x18] >> 1;
                s0[0x1A] = s0[0x1A] >> 1;
                s0[0x19] = s0[0x19] >> 1;
            }
            FLD16(s0, 0x10) = 0x80;
            FLD16(s0, 0x12) = 0x80;
            FLD16(s0, 0xC) = GetRandomNumber() & 0xFFF;
            s0[0x29] = 0x3F;
            FLD16(s0, 0x2A) = 0;
            s0[0x28] = 3;
            ApplyMatrixSV(mat, sv, s0);
        }
        if ((fp & 0xFFFF) != 0) {
            s0 = s2;
            if (s0 != NULL) {
                s2 = (u8 *)FLD32(s0, 0x24);
                s1p = s2;
            } else {
                s0 = (u8 *)AllocParticle((Actor *)s4, s5);
                s1p = s2;
            }
            if (s1p != NULL) {
                s2 = (u8 *)FLD32(s1p, 0x24);
            } else {
                s1p = (u8 *)AllocParticle((Actor *)s4, s5);
            }
            if (s0 != NULL) {
                if (s1p == NULL) {
                    FLD16(s0, 0x1C) = 0;
                    s0[0x28] = 0;
                } else {
                    u32 c;

                    FLD16(s0, 0x1C) = 0;
                    FLD16(s0, 0x1E) = 0;
                    FLD16(s0, 0x20) = 0;
                    FLD16(s1p, 0x1C) = 0;
                    FLD16(s1p, 0x1E) = 0;
                    FLD16(s1p, 0x20) = 0;
                    c = (GetRandomNumber() & 0x3F) | 0x80;
                    s0[0x18] = c;
                    s1p[0x18] = c;
                    c = (GetRandomNumber() & 0x3F) | 0x80;
                    s0[0x19] = c;
                    s1p[0x19] = c;
                    s0[0x1A] = 0x80;
                    s1p[0x1A] = 0x80;
                    c = (GetRandomNumber() & 7) | 0x20;
                    s0[0x29] = c;
                    s1p[0x29] = c;
                    FLD16(s0, 0x2A) = 1;
                    FLD16(s1p, 0x2A) = 1;
                    s0[0x28] = 3;
                    s1p[0x28] = 3;
                    {
                        u32 hgt;

                        if (s6 != NULL && (FLD16(s6, 0x116) & 0x4000)) {
                            hgt = 0x180;
                            sv[2] = sv[2] - 0x16D;
                        } else {
                            hgt = 0x100;
                            sv[2] = sv[2] - 0xDB;
                        }
                        FLD16(s0, 0x10) = 0x40;
                        FLD16(s1p, 0x10) = 0x40;
                        FLD16(s0, 0x12) = hgt;
                        FLD16(s1p, 0x12) = hgt;
                    }
                    ApplyMatrixSV(mat, sv, s0);
                    FLD16(s1p, 0) = FLD16(s0, 0);
                    FLD16(s1p, 2) = FLD16(s0, 2);
                    FLD16(s1p, 4) = FLD16(s0, 4);
                    FLD16(s0, 8) = 0;
                    FLD16(s0, 0xA) = yaw + 0x400;
                    FLD16(s0, 0xC) = 0x400;
                    FLD16(s1p, 8) = 0x400;
                    FLD16(s1p, 0xA) = 0;
                    FLD16(s1p, 0xC) = 0x1000 - yaw;
                }
            }
        }
    }
draw:
    UpdateParticleChain(s5, (u32 (*)(Particle *))ParticleShrinkFade);
    DrawParticleChain((Actor *)s4, (void *)FLD32(s7, 0x38), s5);
    return 0;
}

// 0x800CDF24
/* Creates the muzzle flash effect object for the owner actor `owner` with the parameter `param` (stored in +0x3C of its block, the owner
 * in +0x4C): not while GameFlags has bit 0x40; takes a slot with the state function MuzzleFlashState (class 0x1100), state 3, and links it
 * into the list EffectSlotList. Returns the slot, or NULL. */
FileSlot *CreateMuzzleFlash(void *owner, int param_)
{
    u32 param = param_;
    FileSlot *s;
    u8 *blk;

    if (GameFlags & 0x40) {
        return NULL;
    }
    s = AllocFileSlot(NULL, -1);
    if (s == NULL) {
        return NULL;
    }
    FLD32(s, 8) = (u32)MuzzleFlashState;
    FLD16(s, 0x36) = (u8)FLD16(s, 0x36) | 0x1100;
    blk = (u8 *)FLD32(s, 0x38);
    FLD32(blk, 0x3C) = param & 0xFFFF;
    FLD32(blk, 0x4C) = (u32)owner;
    FLD16(s, 0x32) = 3;
    InsertSlotAtFront(EffectSlotList[0], s);
    return s;
}

// 0x800CDFCC
/* Ends the muzzle flash effect of the owner actor: finds the object of class 0x1100 in the list EffectSlotList whose owner (+0x4C) is
 * `owner` and sets it to state 0x19. */
void EndMuzzleFlash(void *owner)
{
    FileSlot *n = RewindListCursor(EffectSlotList[0]);

    while (n != NULL) {
        if ((FLD16(n, 0x36) & 0xFF00) == 0x1100 && FLD32((u8 *)FLD32(n, 0x38), 0x4C) == (u32)owner) {
            FLD16(n, 0x32) = 0x19;
            return;
        }
        n = AdvanceListCursor(EffectSlotList[0]);
    }
}

// 0x800CE06C
/* Particle update: marks it initialised on the first frame; afterwards the size shrinks by 0x15 per frame and the colour fades
 * (red -6, green -3, blue -0x12). Returns 1. */
u32 ParticleShrinkFade2(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 4;
        return 1;
    }
    FLD16(p, 0x12) = FLD16(p, 0x12) - 0x15;
    p[0x18] = p[0x18] - 6;
    FLD16(p, 0x10) = FLD16(p, 0x10) - 0x15;
    p[0x1A] = p[0x1A] - 0x12;
    p[0x19] = p[0x19] - 3;
    return 1;
}

// 0x800CE0D0
/* State function of the player's weapon glow effect (probably): the object follows the player's position; state 3 clears the list
 * (state 0x1A); every frame, unless the weapon halfword id is 0x43 / 0x44, it creates a glow particle (texture 0x3F, size 0xAA,
 * colour about (0x32, 0x1E, 0x96), life 8, flags 0x202) at each of the six weapon points whose bit is set in the halfword 0x11B8 of the
 * player record, ages the list with ParticleShrinkFade2 and draws it. State 0x19 waits for the list to run out. Returns 0 (running) or 2. */
u32 WeaponGlowState(FileSlot *f)
{
    u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *rec = (u8 *)FLD32(pl, 0x68);
    u8 *list = obj + 0x58;
    u32 st;
    u32 i;
    u8 *p, *src, *w;
    void *tex;

    FLD32(obj, 0) = FLD32(pl, 0);
    FLD32(obj, 4) = FLD32(pl, 4);
    FLD32(obj, 8) = FLD32(pl, 8);
    st = FLD16(f, 0x32);
    if (st == 0x19) {
        goto draw;
    }
    if (st < 0x1A && st == 3) {
        ClearParticleList(list);
        FLD16(f, 0x32) = 0x1A;
    }
    FLD32(obj, 0x38) = (u32)GetTextureOffset(6);
    w = (u8 *)FLD32(rec, 0x14);
    if (w == NULL) {
        goto draw;
    }
    if ((u32)(FLD16(w, 0) - 0x43) < 2) {
        goto draw;
    }
    for (i = 0; i < 6; i++) {
        u32 bit = 1u << i;

        if ((FLD16((u8 *)FLD32(pl, 0x68), 0x11B8) & bit) == (bit & 0xFFFF)) {
            p = (u8 *)AllocParticle((Actor *)obj, list);
            if (p != NULL) {
                src = rec + 0x10F8 + i * 16;
                FLD16(p, 0) = FLD32(src, 0) - FLD32(obj, 0);
                FLD16(p, 2) = FLD32(src, 4) - FLD32(obj, 4);
                FLD16(p, 0x12) = 0xAA;
                FLD16(p, 0x10) = 0xAA;
                FLD16(p, 0x1C) = 0;
                FLD16(p, 0x1E) = 0;
                FLD16(p, 0x20) = 0;
                FLD16(p, 8) = 0;
                FLD16(p, 0xA) = 0;
                FLD16(p, 0xC) = 0;
                p[0x29] = 0x3F;
                FLD16(p, 4) = FLD32(src, 8) - FLD32(obj, 8);
                p[0x18] = (GetRandomNumber() & 0x1F) + 0x32;
                p[0x19] = (GetRandomNumber() & 0x1F) + 0x1E;
                p[0x1A] = (GetRandomNumber() & 0x1F) + 0x96;
                p[0x28] = 8;
                FLD16(p, 0x22) = i;
                FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x202;
            }
        }
    }
draw:
    tex = GetTextureOffset(6);
    UpdateParticleChain(list, (u32 (*)(Particle *))ParticleShrinkFade2);
    DrawParticleChain((Actor *)obj, tex, list);
    return 0;
}

// 0x800CE304
/* Particle update, bright flicker: the first frame sets texture 0x3E, size 0x80, life 8, flags 6 and clears the angles and velocity;
 * every frame the colour is (0x80 + rand & 0x7F) * life / 8 per channel. Returns 1. */
u32 ParticleBrightFlicker(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x29] = 0x3E;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x28] = 8;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 6;
    }
    p[0x18] = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p[0x28] / 8;
    p[0x19] = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p[0x28] / 8;
    p[0x1A] = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p[0x28] / 8;
    return 1;
}

// 0x800CE404
/* State function of a ring of three orbiting sparks around the owner actor (+0x4C of the block): the three particles orbit at 120
 * degree spacing with the two phases (+0x3C / +0x40) advancing by 0x15E / 0x1C2 per frame; each frame it creates the particles
 * (AllocParticle) with x / z from the sine table / 16 and y from the second phase. The list is aged with ParticleBrightFlicker and drawn. State
 * 0x19 ends when the list head is NULL or outside the pool (returns 2). Returns 0 or 2. */
u32 OrbitingSparksState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s4 = (u8 *)FLD32(s0, 0x4C);
    u8 *s3 = s0 + 0x58;
    u32 st = FLD16(f, 0x32);
    u8 *p;
    u8 *head;
    s32 i, a0, ang;

    FLD32(s0, 0x38) = (u32)GetTextureOffset(6);
    if (st == 0x19) {
        head = (u8 *)FLD32(s0, 0x58);
        if (head == NULL) {
            return 2;
        }
        if (head < ParticlePool || head > ParticlePool + 0x15D4) {
            return 2;
        }
        goto draw;
    }
    if (st != 0x1A) {
        ClearParticleList(s3);
        FLD16(f, 0x32) = 0x1A;
        FLD32(s0, 0x3C) = GetRandomNumber() & 0xFFF;
        FLD32(s0, 0x40) = GetRandomNumber() & 0xFFF;
    }
    FLD32(s0, 0x3C) = FLD32(s0, 0x3C) + 0x15E;
    FLD32(s0, 0x40) = FLD32(s0, 0x40) + 0x1C2;
    for (i = 0; (s8)i < 3; i++) {
        p = AllocParticle((Actor *)s4, s3);
        if (p != NULL) {
            a0 = (s32)((u32)i << 24) >> 12;
            a0 = a0 / 3;
            ang = (a0 + (s32)FLD32(s0, 0x3C)) & 0xFFF;
            FLD16(p, 0) = SineTable[ang] >> 4;
            FLD16(p, 4) = SineTable[(ang + 0x400) & 0xFFF] >> 4;
            FLD16(p, 2) = SineTable[(a0 + (s32)FLD32(s0, 0x40)) & 0xFFF] >> 4;
        }
    }
draw:
    UpdateParticleChain(s3, (u32 (*)(Particle *))ParticleBrightFlicker);
    DrawParticleChain((Actor *)s4, (void *)FLD32(s0, 0x38), s3);
    return 0;
}

// 0x800CE5FC
/* Creates the spark ring effect object for the owner actor `owner` (state function OrbitingSparksState, class 0x1300, owner in +0x4C of its
 * block) and links it into the list EffectSlotList. Returns the slot, or NULL. */
FileSlot *CreateOrbitingSparks(void *owner)
{
    FileSlot *s = AllocFileSlot(NULL, -1);
    u8 *blk;

    if (s == NULL) {
        return NULL;
    }
    FLD32(s, 8) = (u32)OrbitingSparksState;
    FLD16(s, 0x36) = (u8)FLD16(s, 0x36) | 0x1300;
    blk = (u8 *)FLD32(s, 0x38);
    FLD32(blk, 0x4C) = (u32)owner;
    InsertSlotAtFront(EffectSlotList[0], s);
    return s;
}

// 0x800CE678
/* Ends the spark ring effect of the owner actor: finds the class 0x1300 object of the list EffectSlotList whose owner (+0x4C) is `owner` and
 * sets it to state 0x19. */
void EndOrbitingSparks(void *owner)
{
    FileSlot *n = RewindListCursor(EffectSlotList[0]);

    while (n != NULL) {
        if ((FLD16(n, 0x36) & 0xFF00) == 0x1300 && FLD32((u8 *)FLD32(n, 0x38), 0x4C) == (u32)owner) {
            FLD16(n, 0x32) = 0x19;
            return;
        }
        n = AdvanceListCursor(EffectSlotList[0]);
    }
}

// 0x800CE718
/* State function of the player's shadow-trail / charge glow (probably): the object follows the player's position; each frame (except
 * state 0x19) it creates a grey particle at the player (AllocParticle, flags 2); when the player's halfword 0x90 reaches 0 the state goes
 * to 0x19. The list is aged with ParticleFallingEmber and drawn at the player's record point (+0x1158, y - 0x100). State 0x19 ends when the
 * list is empty (returns 2). Returns 0 or 2. */
u32 PlayerGlowState(FileSlot *f)
{
    u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s3 + 0x58;
    u8 *s4 = (u8 *)FLD32(pl, 0x68);
    u32 st = FLD16(f, 0x32);
    u8 *p;
    s32 pos[3];

    if (st == 0x19) {
        if (FLD32(s3, 0x58) == 0) {
            return 2;
        }
        goto draw;
    }
    if (st < 0x1A && st == 3) {
        ClearParticleList(s2);
        FLD32(s3, 0x38) = (u32)GetTextureOffset(6);
        FLD16(f, 0x32) = 0x1A;
    }
    p = AllocParticle((Actor *)pl, s2);
    if (p != NULL) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 2;
    }
    if (FLD16(pl, 0x90) == 0) {
        FLD16(f, 0x32) = 0x19;
    }
draw:
    UpdateParticleChain(s2, (u32 (*)(Particle *))ParticleFallingEmber);
    pos[0] = FLD32(s4, 0x1158);
    pos[1] = FLD32(s4, 0x115C) - 0x100;
    pos[2] = FLD32(s4, 0x1160);
    DrawParticleChain((Actor *)pos, (void *)FLD32(s3, 0x38), s2);
    return 0;
}

// 0x800CE87C
/* Creates the player glow effect object (state function PlayerGlowState, class 0xE00) and links it into the list EffectSlotList. Returns the
 * slot, or NULL. */
FileSlot *CreatePlayerGlow(void)
{
    FileSlot *s = AllocFileSlot(NULL, -1);

    if (s == NULL) {
        return NULL;
    }
    FLD32(s, 8) = (u32)PlayerGlowState;
    FLD16(s, 0x36) = (u8)FLD16(s, 0x36) | 0xE00;
    InsertSlotAtFront(EffectSlotList[0], s);
    return s;
}

// 0x800CE8E4
/* Allocates the 0x1000 byte ring buffer TrailBuffer of the line segment trail (128 entries of 32 bytes) and empties it. */
void AllocTrailBuffer(void)
{
    TrailBuffer = AllocMemory(0x1000);
    TrailStart = 0;
    D_800D267E = 0;
}

// 0x800CE91C
/* Frees the trail ring buffer TrailBuffer (if any) and empties the ring. */
void FreeTrailBuffer(void)
{
    if (TrailBuffer != NULL) {
        FreeMemory(TrailBuffer);
    }
    TrailStart = 0;
    D_800D267E = 0;
}

// 0x800CE958
/* Adds a line segment from `a` to `b` to the trail ring buffer when its length (octagon approximation of |dx|, |dz|) exceeds 0x80:
 * the entry holds a (+0), b (+0x10) and the active flag 1 (+0xC); when the ring is full the oldest entry is dropped. */
void AddTrailSegment(void *a_, const void *b_)
{
    s32 *a = (s32 *)a_;
    const s32 *b = (const s32 *)b_;
    s32 dx, dz, d;
    s32 tail, idx;
    u8 *e;

    if (TrailBuffer == NULL) {
        return;
    }
    dx = b[0] - a[0];
    if (dx < 0) {
        dx = -dx;
    }
    dz = b[2] - a[2];
    if (dz < 0) {
        dz = -dz;
    }
    if (dz < dx) {
        d = dx + (dz >> 1);
    } else {
        d = dz + (dx >> 1);
    }
    if (d < 0x81) {
        return;
    }
    tail = D_800D267E;
    e = (u8 *)TrailBuffer + (tail << 5);
    FLD32(e, 0x10) = b[0];
    FLD32(e, 0x14) = b[1];
    FLD32(e, 0x18) = b[2];
    FLD32(e, 0) = a[0];
    FLD32(e, 4) = a[1];
    FLD32(e, 8) = a[2];
    FLD32(e, 0xC) = 1;
    idx = (tail + 1) & 0x7F;
    if (idx == TrailStart) {
        TrailStart = (idx + 1) & 0x7F;
    }
    D_800D267E = idx;
}

// 0x800CEA8C
/* Draws the trail ring buffer TrailBuffer as flat quads (GPU code 0x2A, colour TrailColour) with additive blending: for every active
 * segment within 0x7E00 of the camera (older ones are dropped by moving the ring start TrailStart) and in front of the camera the
 * segment is projected (RotTransPers4) as a quad with a width of 192 perpendicular to its length, put into the ordering table at depth
 * otz / 8 (otz above 100 is lowered by 0x40) and followed by a draw mode primitive (SetDrawTPage with the tpage of the texture record
 * D_8006... page 6, entry +6 / +0xA by AreaVariant == 2). Stops when the primitive buffer is nearly full. */
void DrawTrail(void)
{
    s32 i, head;
    u8 *e;
    s32 rel[3];
    s32 out[3];
    s16 sv[4][4];
    u8 *tex;
    u8 *prim;
    u8 *prim2;
    u8 *ot;
    s32 dx, dz, ax, az, d, t1, t0;
    s32 pp, flag;
    s32 otz;
    u32 tpage;

    if (TrailBuffer == NULL) {
        return;
    }
    tex = (u8 *)GetTextureOffset(6);
    PushMatrix();
    SetRotMatrix(DefaultCameraMatrix);
    head = (s16)TrailStart;
    if (head == (s16)D_800D267E) {
        goto done;
    }
    if (!(PrimitiveBufferCursor + 0xA0 < PrimitiveBufferEnd)) {
        goto done;
    }
    i = head;
    for (;;) {
        e = (u8 *)TrailBuffer + ((s16)i << 5);
        if (FLD32(e, 0xC) != 0) {
            if (ApproxDistanceXZ(RenderCameraPosition, e) >= 0x7E01) {
                FLD32(e, 0xC) = 0;
                goto old;
            }
            rel[0] = FLD32(e, 0x10) - RenderCameraPosition[0];
            rel[1] = FLD32(e, 0x14) - RenderCameraPosition[1];
            rel[2] = FLD32(e, 0x18) - RenderCameraPosition[2];
            ApplyRotMatrixLV(rel, out);
            ax = rel[0] < 0 ? -rel[0] : rel[0];
            az = rel[2] < 0 ? -rel[2] : rel[2];
            if (!(ax < 0x4001) || !(az < 0x4001) || !(out[2] > 0)) {
                goto next;
            }
            TransMatrix(DefaultCameraMatrix, out);
            SetTransMatrix(DefaultCameraMatrix);
            sv[0][0] = FLD32(e, 0) - RenderCameraPosition[0] - rel[0];
            sv[0][1] = FLD32(e, 4) - RenderCameraPosition[1] - rel[1];
            sv[0][2] = FLD32(e, 8) - RenderCameraPosition[2] - rel[2];
            sv[1][0] = FLD32(e, 0x10) - RenderCameraPosition[0] - rel[0];
            sv[1][1] = FLD32(e, 0x14) - RenderCameraPosition[1] - rel[1];
            sv[1][2] = FLD32(e, 0x18) - RenderCameraPosition[2] - rel[2];
            dx = sv[1][0] - sv[0][0];
            dz = sv[1][2] - sv[0][2];
            ax = dx < 0 ? -dx : dx;
            az = dz < 0 ? -dz : dz;
            if (az < ax) {
                d = ax + (az >> 1);
            } else {
                d = az + (ax >> 1);
            }
            t1 = -(dz * 3 << 6) / d;
            t0 = -(dx * 3 << 6) / d;
            sv[2][1] = sv[0][1];
            sv[3][1] = sv[1][1];
            sv[2][0] = sv[0][0] - t1;
            sv[2][2] = sv[0][2] + t0;
            sv[3][0] = sv[1][0] - t1;
            sv[3][2] = sv[1][2] + t0;
            prim = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 0x18;
            PrimitiveCount = PrimitiveCount + 1;
            otz = RotTransPers4(&sv[0], &sv[1], &sv[2], &sv[3], (s32 *)(prim + 8), (s32 *)(prim + 0xC), (s32 *)(prim + 0x10),
                                (s32 *)(prim + 0x14), &pp, &flag);
            prim[3] = 5;
            FLD32(prim, 4) = TrailColour;
            prim[7] = 0x2A;
            if (!(otz < 0x65)) {
                otz -= 0x40;
            }
            if (otz < 0) {
                otz += 7;
            }
            ot = (u8 *)CurrentOrderingTable + (otz >> 3) * 4;
            FLD32(prim, 0) = (FLD32(prim, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
            FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim & 0xFFFFFF);
            prim2 = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 8;
            PrimitiveCount = PrimitiveCount + 1;
            if (AreaVariant[0] == 2) {
                tpage = FLD16(tex, 6);
            } else {
                tpage = FLD16(tex, 0xA);
            }
            SetDrawTPage(prim2, 1, 1, tpage);
            FLD32(prim2, 0) = (FLD32(prim2, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
            FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim2 & 0xFFFFFF);
            goto next;
        }
    old:
        if ((s16)i == (s16)TrailStart) {
            TrailStart = ((s16)i + 1) & 0x7F;
        }
    next:
        i = ((s16)i + 1) & 0x7F;
        if (i == (s16)D_800D267E) {
            break;
        }
        if (!(PrimitiveBufferCursor + 0xA0 < PrimitiveBufferEnd)) {
            break;
        }
    }
done:
    PopMatrix();
}
