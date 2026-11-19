/* Functions defined in src/reimpl/overlay2/script.c. */
#ifndef OVERLAY2_SCRIPT_H
#define OVERLAY2_SCRIPT_H

#include "ovl2.h"

u16 CompareScriptValues(u32 a, u32 op, u32 b);
int ScriptIllegalOpcode(const ScriptCmd *cmd, Fsm *f);
int ScriptDebugMarker(const ScriptCmd *cmd, Fsm *f);
int ScriptPressKey(const ScriptCmd *cmd, Fsm *f);
int ScriptWaitVarCompare(const ScriptCmd *cmd, Fsm *f);
int ScriptTerminateIfVar(const ScriptCmd *cmd, Fsm *f);
int ScriptTerminateIfVarVar(const ScriptCmd *cmd, Fsm *f);
int ScriptWaitFlag(const ScriptCmd *cmd, Fsm *f);
int ScriptTerminateIfFlag(const ScriptCmd *cmd, Fsm *f);
int ScriptLoopBegin(const ScriptCmd *cmd, Fsm *f);
int ScriptLoopEnd(const ScriptCmd *cmd, Fsm *f);
int ScriptWaitTenths(const ScriptCmd *cmd, Fsm *f);
int ScriptWaitSeconds(const ScriptCmd *cmd, Fsm *f);
int ScriptWaitFrames(const ScriptCmd *cmd, Fsm *f);
int ScriptVarAdd(const ScriptCmd *cmd, Fsm *f);
int ScriptVarAddVars(const ScriptCmd *cmd, Fsm *f);
int ScriptVarRandom(const ScriptCmd *cmd, Fsm *f);
int ScriptVarSub(const ScriptCmd *cmd, Fsm *f);
int ScriptVarSet(const ScriptCmd *cmd, Fsm *f);
int ScriptVarCopy(const ScriptCmd *cmd, Fsm *f);
int ScriptSetFlag(const ScriptCmd *cmd, Fsm *f);
int ScriptClearFlag(const ScriptCmd *cmd, Fsm *f);
int ScriptToggleFlag(const ScriptCmd *cmd, Fsm *f);
int ScriptStartEvent(const ScriptCmd *cmd, Fsm *f);
int ScriptDisableEvent(const ScriptCmd *cmd, Fsm *f);
int ScriptStopEvent(const ScriptCmd *cmd, Fsm *f);
int JumpToScriptLine(const ScriptCmd *cmd, Fsm *f, int n, int line);
int ScriptGotoEvent(const ScriptCmd *cmd, Fsm *f);
int ScriptIfVarEqualGoto(const ScriptCmd *cmd, Fsm *f);
int ScriptIfVarNotEqualGoto(const ScriptCmd *cmd, Fsm *f);
int ScriptIfFlagSetGoto(const ScriptCmd *cmd, Fsm *f);
int ScriptIfFlagClearGoto(const ScriptCmd *cmd, Fsm *f);
int ScriptGotoEventIfFlag(const ScriptCmd *cmd, Fsm *f);
int ScriptStartAnim(const ScriptCmd *cmd, Fsm *f);
int ScriptForceAnim(const ScriptCmd *cmd, Fsm *f);
int ScriptSetFrame(const ScriptCmd *cmd, Fsm *f);
int ScriptAnimPowerAdd(const ScriptCmd *cmd, Fsm *f);
int ScriptAnimPowerSub(const ScriptCmd *cmd, Fsm *f);
u16 ResolveAnimPower(u32 v);
int ScriptAnimPowerSet(const ScriptCmd *cmd, Fsm *f);
int ScriptSetFrameRandomWait(const ScriptCmd *cmd, Fsm *f);
int ScriptResetAnim(const ScriptCmd *cmd, Fsm *f);
int ScriptFullDebugging(const ScriptCmd *cmd, Fsm *f);
s16 ScriptSlotState(Fsm *f);
int ScriptSlotCallback(Fsm *f);
s16 StartPieceScript(void *map, void *queue, int n, const void *pos, struct AnimRec *anim);
s16 StartAnimLoopScript(void *piece, void *queue, int idx);
void StartScriptInAllPieces(int n);
int GetLevelMissionState(u32 level);
void ClearScriptVars(u32 lo, u32 hi);
void ClearScriptFlags(u32 lo, u32 hi);
void StartNextDifficultyRound(void);

#endif
