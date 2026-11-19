/* Functions defined in src/reimpl/overlay2/enemyscript.c. */
#ifndef OVERLAY2_ENEMYSCRIPT_H
#define OVERLAY2_ENEMYSCRIPT_H

#include "ovl2.h"

u32 EnemyRecordExists(MapObj *world, void *unused, u32 idx);
int ScriptEnemyActivityAdd(const u8 *cmd, Fsm *f);
int ScriptEnemyActivitySub(const u8 *cmd, Fsm *f);
int ScriptEnemyActivitySet(const u8 *cmd, Fsm *f);
int ScriptMoveEnemyToScriptObject(const u8 *cmd, Fsm *f);
u32 TestEnemyRecord(u32 mode, u32 a1, EnemyRec *p);
int ScriptWaitEnemyTest(const u8 *cmd, Fsm *f);
int ScriptBranchEnemyTest(const u8 *cmd, Fsm *f);
int ScriptRemoveAllEnemies(void);
void InitRingEntry(RingEntry *p);
void InitRingEntries(EnemyLevelRec *rec);

#endif
