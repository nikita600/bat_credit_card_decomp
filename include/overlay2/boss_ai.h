/* Functions defined in src/reimpl/overlay2/boss_ai.c. */
#ifndef OVERLAY2_BOSS_AI_H
#define OVERLAY2_BOSS_AI_H

#include "ovl2.h"

void SetBossObject(int a);
u8 *GetBossObject(void);
void CountPlayerPush(FileSlot *slot);
void MarkEnemyInRound2(void *arg0, u8 *o);
int EnemyAiHub(FileSlot *f);
int EnemyAiHub(FileSlot *s);
u32 GetScaledEnemyHealth(FileSlot *slot);
u8 *FindNearestEnemy(void);
void RemoveEnemySlot(FileSlot *s);

#endif
