/* Functions defined in src/reimpl/overlay2/boss_ai.c. */
#ifndef OVERLAY2_BOSS_AI_H
#define OVERLAY2_BOSS_AI_H

#include "ovl2.h"

void SetBossObject(void *a);
u8 *GetBossObject(void);
void CountPlayerPush(EnemyObj *e);
void MarkEnemyInRound2(void *arg0, EnemyObj *o);
int EnemyAiHub(Fsm *f);
int EnemyAiHub(Fsm *s);
u32 GetScaledEnemyHealth(EnemyObj *e);
FileSlot *FindNearestEnemy(void);
void RemoveEnemySlot(Fsm *s);

#endif
