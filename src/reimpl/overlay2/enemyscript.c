/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C625C-0x800C6800: hypothetical source file overlay2/enemyscript.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/enemyscript.h"
#include "core/slots.h"
#include "overlay2/boss_ai.h"
#include "overlay2/enemies.h"

// 0x800C625C
/* Returns 1 when the enemy record number `idx` exists in the world object (below the count at +0x212). */
u32 EnemyRecordExists(MapObj *world, void *unused, u32 idx)
{
    return (idx & 0xFFFF) < world->enemyCount;
}

// 0x800C626C
/* Script command: adds cmd[2] to the activity byte 9 of the enemy record cmd[1]; when it reaches 0x80 (from below) the enemy is
 * created (CreateEnemyFromChunk) or, when it exists, put in state 0x1A. Returns 3. */
int ScriptEnemyActivityAdd(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *sc = (EvScript *)P32_GET(f->obj);
    MapObj *world = (MapObj *)P32_GET(sc->piece);
    EnemyRec *p;
    u32 old;
    FileSlot *e;

    if (!EnemyRecordExists(world, P32_GET(f->obj), cmd->a)) {
        return 3;
    }
    p = P32_GET(world->enemies) + cmd->a;
    old = p->power;
    p->power = old + cmd->b;
    e = P32_GET(p->slot);
    if (p->power < 0x80) {
        return 3;
    }
    if (old < 0x80) {
        if (e != NULL) {
            e->state = 0x1A;
        } else {
            CreateEnemyFromChunk(P32_GET(ObjectQueue), world, cmd->a);
        }
    }
    return 3;
}

// 0x800C6340
/* Script command: subtracts cmd[2] from the activity byte 9 of the enemy record cmd[1]; when it falls below 0x80 (from above)
 * a living enemy is put in state 0x19. Returns 3. */
int ScriptEnemyActivitySub(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *sc = (EvScript *)P32_GET(f->obj);
    MapObj *world = (MapObj *)P32_GET(sc->piece);
    EnemyRec *p;
    u32 old;
    FileSlot *e;

    if (!EnemyRecordExists(world, P32_GET(f->obj), cmd->a)) {
        return 3;
    }
    p = P32_GET(world->enemies) + cmd->a;
    old = p->power;
    e = P32_GET(p->slot);
    p->power = old - cmd->b;
    if (e == NULL) {
        return 3;
    }
    if (p->power >= 0x80) {
        return 3;
    }
    if (old < 0x80) {
        return 3;
    }
    e->state = 0x19;
    return 3;
}

// 0x800C63F0
/* Script command: sets the activity byte 9 of the enemy record cmd[1] to cmd[2]; crossing 0x80 upwards creates the enemy or
 * puts it in state 0x1A, crossing it downwards puts a living enemy in state 0x19. Returns 3. */
int ScriptEnemyActivitySet(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *sc = (EvScript *)P32_GET(f->obj);
    MapObj *world = (MapObj *)P32_GET(sc->piece);
    EnemyRec *p;
    u32 old;
    FileSlot *e;

    if (!EnemyRecordExists(world, P32_GET(f->obj), cmd->a)) {
        return 3;
    }
    p = P32_GET(world->enemies) + cmd->a;
    old = p->power;
    p->power = cmd->b;
    e = P32_GET(p->slot);
    if (p->power < 0x80) {
        if (old < 0x80) {
            return 3;
        }
        if (e != NULL) {
            e->state = 0x19;
        }
        return 3;
    }
    if (old < 0x80) {
        if (e != NULL) {
            e->state = 0x1A;
        } else {
            CreateEnemyFromChunk(P32_GET(ObjectQueue), world, cmd->a);
        }
    }
    return 3;
}

// 0x800C64CC
/* Script command: puts the living enemy of the record cmd[1] at the position stored in the words 0x14..0x1C of the script
 * object itself. Returns 3. */
int ScriptMoveEnemyToScriptObject(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *sc = (EvScript *)P32_GET(f->obj);
    MapObj *world = (MapObj *)P32_GET(sc->piece);
    FileSlot *e;
    Actor *dst;

    if (!EnemyRecordExists(world, P32_GET(f->obj), cmd->a)) {
        return 3;
    }
    e = P32_GET(P32_GET(world->enemies)[cmd->a].slot);
    if (e != NULL) {
        dst = (Actor *)P32_GET(e->obj);
        dst->x = sc->pos[0];
        dst->y = sc->pos[1];
        (dst->z = sc->pos[2]);
    }
    return 3;
}

// 0x800C6588
/* Condition test for the enemy record `p` with its slot `a1`: mode 0 -> a1 != 0, 1 -> a1 == 0, 2 -> activity byte 9 >= 0x80,
 * 3 -> byte 9 < 0x80, 4 -> halfword 0x18 == 0, 5 -> halfword 0x18 != 0; other modes give 1. */
u32 TestEnemyRecord(u32 mode, u32 a1, EnemyRec *p)
{
    switch (mode & 0xFFFF) {
    case 0:
        return a1 != 0;
    case 1:
        return a1 == 0;
    case 2:
        return p->power >> 7;
    case 3:
        return p->power < 0x80;
    case 4:
        return p->hp == 0;
    case 5:
        return p->hp != 0;
    default:
        return 1;
    }
}

// 0x800C65FC
/* Script command (condition): tests the enemy record cmd[1] with the mode cmd[2] (TestEnemyRecord). Returns 3 when it holds,
 * else 1 (also 1 for an unknown record). */
int ScriptWaitEnemyTest(const ScriptCmd *cmd, Fsm *f)
{
    MapObj *world = (MapObj *)P32_GET(((EvScript *)P32_GET(f->obj))->piece);
    EnemyRec *p;

    if (!EnemyRecordExists(world, P32_GET(f->obj), cmd->a)) {
        return 1;
    }
    p = P32_GET(world->enemies) + cmd->a;
    if ((u16)TestEnemyRecord(cmd->b, (u32)(uptr)P32_GET(p->slot), p) != 0) {
        return 3;
    }
    return 1;
}

// 0x800C6688
/* Script command (condition): like ScriptWaitEnemyTest but returns 2 when the test holds, else 3 (3 also for an unknown record). */
int ScriptBranchEnemyTest(const ScriptCmd *cmd, Fsm *f)
{
    MapObj *world = (MapObj *)P32_GET(((EvScript *)P32_GET(f->obj))->piece);
    EnemyRec *p;

    if (!EnemyRecordExists(world, P32_GET(f->obj), cmd->a)) {
        return 3;
    }
    p = P32_GET(world->enemies) + cmd->a;
    if ((u16)TestEnemyRecord(cmd->b, (u32)(uptr)P32_GET(p->slot), p) != 0) {
        return 2;
    }
    return 3;
}

// 0x800C6714
/* Script command: removes every object of class 0x500 from the list ObjectQueue (RemoveEnemySlot first, then UnlinkSlot).
 * Returns 3. */
int ScriptRemoveAllEnemies(void)
{
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    FileSlot *node = P32_GET(lst->head);
    FileSlot *next;

    P32_SET(lst->cur, node);
    while (node != NULL) {
        next = P32_GET(node->next);
        if ((node->flags & 0xFF00) == 0x500) {
            RemoveEnemySlot(node);
            UnlinkSlot((u32)(uptr)P32_GET(ObjectQueue), node);
        }
        node = next;
    }
    return 3;
}

// 0x800C679C
/* Initialises a 4 byte ring entry: byte 0 = 0, byte 1 = 1, byte 2 = 9, byte 3 = 0xFF. */
void InitRingEntry(RingEntry *p)
{
    p->b1 = 1;
    p->b2 = 9;
    p->b0 = 0;
    p->b3 = 0xFF;
}

// 0x800C67BC
/* Initialises the four ring entries at +0x84, +0x4, +0x3E and +0x4C of a block (InitRingEntry). */
void InitRingEntries(EnemyLevelRec *rec)
{
    InitRingEntry(&rec->ring84);
    InitRingEntry(&rec->ring04);
    InitRingEntry(&rec->ring3E);
    InitRingEntry(&rec->ring4C);
}
