/* Functions defined in src/reimpl/core/objmotion.c. */
#ifndef CORE_OBJMOTION_H
#define CORE_OBJMOTION_H

#include "game.h"

GVAR(u16, EffectModeValue);
GVAR(u16, ShotIntervalTable, []);
GVAR(u16, ProjectileSpawnFlags, []);
GVAR(u16, WaveAccum);
GVAR(u16, WaveStep);

int SwingingObjectState(Fsm *f);
void SetRandomWaitTime(MapActor *o, FsmParams *p);
int BigEnemyState(Fsm *f);
int PlayEffect1BState(Fsm *f);
int FallingObjectState(Fsm *f);
int TwoPhaseState(Fsm *f);
int RollingObjectState(Fsm *f);
int StartObjectMove(Fsm *f, const u16 *v, int timer);
int StartRolling(Fsm *f, int turn, int wait);
int StartRollQuarterBackSlow(Fsm *f);
int StartTurnOverTime(Fsm *f);
int StartRollQuarterBackFast(Fsm *f);
int StartRollQuarterFast(Fsm *f);
int StartRollHalfFast(Fsm *f);
int StartRollHalfSlow(Fsm *f);
int StartRollHalfBackFast(Fsm *f);
int StartRollHalfBackSlow(Fsm *f);
void PlayRollingSound(void);
int RollingFollowState(Fsm *f, FileSlotFn next);
int RollingFollowStateEntry(Fsm *f);
int SinkAndRiseState(Fsm *f);
int RiseAndSinkState(Fsm *f);
int StartMoveBy(Fsm *f);
int StartMovePlusZ(Fsm *f);
int StartMovePlusX(Fsm *f);
int StartMoveMinusX(Fsm *f);
int StartMoveMinusZ(Fsm *f);
int StartMovePlusZSecond(Fsm *f);
int StartMovePlusXSecond(Fsm *f);
int StartMoveMinusXSecond(Fsm *f);
int IsEffectEnabledByMode(void);
int SpecialMoveState(Fsm *f, u32 flagA, u32 flagB, FileSlotFn next);
int SpecialMoveStateA(Fsm *f);
int SpecialMoveStateB(Fsm *f);
int WanderingState(Fsm *f);

#endif
