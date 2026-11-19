/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C625C-0x800C6800: hypothetical source file overlay2/enemyscript.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/enemyscript.h"
#include "core/slots.h"
#include "overlay2/boss_ai.h"
#include "overlay2/enemies.h"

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
    SlotList *lst = (SlotList *)ObjectQueue;
    FileSlot *node = (FileSlot *)lst->head;
    u8 *next;

    *(u32 *)&lst->cur = (u32)node;
    while (node != NULL) {
        next = (u8 *)node->next;
        if ((node->flags & 0xFF00) == 0x500) {
            RemoveEnemySlot((FileSlot *)node);
            UnlinkSlot((u32)ObjectQueue, node);
        }
        node = (FileSlot *)next;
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
