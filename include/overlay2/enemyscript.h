/* Functions defined in src/reimpl/overlay2/enemyscript.c. */
#ifndef OVERLAY2_ENEMYSCRIPT_H
#define OVERLAY2_ENEMYSCRIPT_H

#include "ovl2.h"

u32 EnemyRecordExists(MapObj *world, void *unused, u32 idx);
int ScriptEnemyActivityAdd(const ScriptCmd *cmd, Fsm *f);
int ScriptEnemyActivitySub(const ScriptCmd *cmd, Fsm *f);
int ScriptEnemyActivitySet(const ScriptCmd *cmd, Fsm *f);
int ScriptMoveEnemyToScriptObject(const ScriptCmd *cmd, Fsm *f);
u32 TestEnemyRecord(u32 mode, const FileSlot *a1, EnemyRec *p);
int ScriptWaitEnemyTest(const ScriptCmd *cmd, Fsm *f);
int ScriptBranchEnemyTest(const ScriptCmd *cmd, Fsm *f);
int ScriptRemoveAllEnemies(void);
void InitRingEntry(RingEntry *p);
void InitRingEntries(EnemyLevelRec *rec);

#endif
