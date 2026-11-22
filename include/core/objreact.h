/* Functions defined in src/reimpl/core/objreact.c. */
#ifndef CORE_OBJREACT_H
#define CORE_OBJREACT_H

#include "game.h"

GVAR(u32, ReactionStateTable, []);         /* per reaction: state to switch to, 0 = none */

int PlayEffectAtPosition(const s32 *pos, int a);
void PlayObjectRecordSound(const s32 *pos, const MapActor *obj);
int HitReactionState(Fsm *f, void *pos, MapActor *obj, FsmParams *p);
void ReactToHit(Fsm *f, u32 amount, u32 flags);
int ApplyHeightOffsetEffects(Fsm *f, int y1, int id1, int y2, int id2);
int MovingObjectProximityState(Fsm *f);

#endif
