/* Functions defined in src/reimpl/overlay2/enemies2.c. */
#ifndef OVERLAY2_ENEMIES2_H
#define OVERLAY2_ENEMIES2_H

#include "ovl2.h"

void InitEnemyObject(void *arg0, u8 *o, u8 *p);
u32 IsOtherObjectFlagged(FileSlot *self);
u32 EnemyHitState(Fsm *f, u8 *m, u8 *o, u8 *rec, u32 kind_);
void UpdateEnemyTimers(FileSlot *f, u8 *o, u8 *tgt, u8 *pos);
u32 IsEnemyModelNotReady(void *unused, s16 *m, u8 *rec);
u32 ReleaseEnemyBlock(FileSlot *slot, u8 *r);
u32 CreateEnemyBlock(FileSlot *slot, u8 *r, u8 *rec);
void TriggerEnemyAlert(FileSlot *f, u8 *o, u32 mode);
u32 EndEnemyAttackReady(FileSlot *f, u8 *o);
u32 CleanupBossHelper(void *unused, u8 *o);
u32 GetBossCounter(void);
void SetBossCounter(int a);
void SetBossCounter(int v);
void SetBossValue(int a);
void SetBossValue(int v);
int GetBossValue(void);

#endif
