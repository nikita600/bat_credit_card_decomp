/* Functions defined in src/reimpl/core/objreaction.c. */
#ifndef CORE_OBJREACTION_H
#define CORE_OBJREACTION_H

#include "game.h"

GVAR(MapUnit *, DebugObjectUnit);
GVAR(char, RemoteCameraDisplayName, []);
GVAR(char, RemoteCameraEndName, []);

int StandingReactionState(Fsm *f, u32 ground, u32 unused);
int StandingReactionStateA(Fsm *f);
int StandingReactionStateB(Fsm *f);
int StandingReactionStateC(Fsm *f);
int PlayerRollState(Fsm *f);
int HitReactionEntryState(Fsm *f);
int HitByPlayerAttackState(Fsm *f);
void SetDeadSlotsToHitState(SlotQueue *q);
void SetAllObjectsDeadHitState(void);
void EmptyDebugFunc(int a0, const void *pickups, const void *actors, int a3, int a4);
void CallEmptyDebugFunc(MapObj *obj, int a1);
void SetDebugObject(MapUnit *who, int a1);

#endif
