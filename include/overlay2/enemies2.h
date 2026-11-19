/* Functions defined in src/reimpl/overlay2/enemies2.c. */
#ifndef OVERLAY2_ENEMIES2_H
#define OVERLAY2_ENEMIES2_H

#include "ovl2.h"

void InitEnemyObject(void *arg0, EnemyObj *o, Actor *p);
u32 IsOtherObjectFlagged(FileSlot *self);
u32 EnemyHitState(Fsm *f, Actor *m, EnemyObj *o, EnemyRec *rec, u32 kind_);
void UpdateEnemyTimers(FileSlot *f, EnemyObj *o, u8 *tgt, u8 *pos);
u32 IsEnemyModelNotReady(void *unused, EnemyObj *m, EnemyRec *rec);
u32 ReleaseEnemyBlock(Fsm *slot, EnemyObj *r);
u32 CreateEnemyBlock(Fsm *slot, EnemyObj *r, EnemyRec *rec);
void TriggerEnemyAlert(Fsm *f, EnemyObj *o, u32 mode);
u32 EndEnemyAttackReady(Fsm *f, EnemyObj *o);
u32 CleanupBossHelper(void *unused, EnemyObj *o);
u32 GetBossCounter(void);
void SetBossCounter(int a);
void SetBossCounter(int v);
void SetBossValue(int a);
void SetBossValue(int v);
int GetBossValue(void);

#endif
