/* Functions defined in src/reimpl/overlay2/boss_ai.c. */
#ifndef OVERLAY2_BOSS_AI_H
#define OVERLAY2_BOSS_AI_H

#include "ovl2.h"

void SetBossObject(int a);
u8 *GetBossObject(void);
void CountPlayerPush(Fsm *slot);
void MarkEnemyInRound2(void *arg0, u8 *o);
int EnemyAiHub(Fsm *f);
int EnemyAiHub(Fsm *s);
u32 GetScaledEnemyHealth(FileSlot *slot);
u8 *FindNearestEnemy(void);
void RemoveEnemySlot(Fsm *s);

#endif
