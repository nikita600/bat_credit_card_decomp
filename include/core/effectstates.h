/* Functions defined in src/reimpl/core/effectstates.c. */
#ifndef CORE_EFFECTSTATES_H
#define CORE_EFFECTSTATES_H

#include "game.h"

s32 EffectDoneState(Fsm *f);
int PlayStoredEffectState(Fsm *f);
int ReleaseObjectEffectDoneState(Fsm *f);
int ClearEffectByteState(Fsm *f);
int ReactionEffectState(Fsm *f);
int PlayEffect17State(Fsm *f);
int ReleaseObjectState(Fsm *f);
int PlayEffects40And42State(Fsm *f);
int ReactionLevelDurationState(Fsm *f);
int PlayEffect41State(Fsm *f);
int NearFocusEffectState(Fsm *f);
int EffectBurstState(Fsm *f);
int RandomDelayState(Fsm *f);
int LongTimerState(Fsm *f);
int ShortCountdownState(Fsm *f);
int PlayEffect12State(Fsm *f);
int PlayEffect13State(Fsm *f);
int PlayEffect11State(Fsm *f);
int PlayEffect5State(Fsm *f);
int PlayEffect4CState(Fsm *f);

#endif
