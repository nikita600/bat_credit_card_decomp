/* Functions defined in src/reimpl/overlay2/enemyqueries.c. */
#ifndef OVERLAY2_ENEMYQUERIES_H
#define OVERLAY2_ENEMYQUERIES_H

#include "ovl2.h"

void SpawnBossProjectileEffect(s32 *pos, u32 kind_);
u32 IsValidMeleeTarget(FileSlot *s);
u16 GetEnemyActivityFlag(FileSlot *s);
void PickLockOnTarget(Actor *a, Actor *b);
u32 IsSlotObjectFlag1000Clear(FileSlot *s);
u32 IsBossType(void *obj);
u32 IsEnemyRecordMarkNot27(FileSlot *s);
u32 GetSlotObjectFlag5A(FileSlot *s);
void FindNearestOtherEnemy(s32 *dist, s16 *ang, void *obj, u16 *flag);
void PlayRandomEnemySound(void);
u32 IsSlotEnemyType37(FileSlot *s);
u32 IsEnemyRecordMark39(void *obj);
u32 IsObjectType37(void *obj);
u32 IsEnemyType21Or22(FileSlot *s);
void ClampEnemyCounter(void);
int GetEnemyCounter(void);
void IncrementEnemyCounter(void);
u32 ScaleDamageByLevelRecord(FileSlot *slot, u32 mode_, u32 amount_);
void MarkObjectHitByExplosion(void *p);

#endif
