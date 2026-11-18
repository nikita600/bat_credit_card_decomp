/* Functions defined in src/reimpl/overlay2/script.c. */
#ifndef OVERLAY2_SCRIPT_H
#define OVERLAY2_SCRIPT_H

#include "ovl2.h"

u16 CompareScriptValues(u32 a, u32 op, u32 b);
int ScriptIllegalOpcode(const u8 *cmd, Fsm *f);
int ScriptDebugMarker(const u8 *cmd, Fsm *f);
int ScriptPressKey(const u8 *cmd, Fsm *f);
int ScriptWaitVarCompare(const u8 *cmd, Fsm *f);
int ScriptTerminateIfVar(const u8 *cmd, Fsm *f);
int ScriptTerminateIfVarVar(const u8 *cmd, Fsm *f);
int ScriptWaitFlag(const u8 *cmd, Fsm *f);
int ScriptTerminateIfFlag(const u8 *cmd, Fsm *f);
int ScriptLoopBegin(const u8 *cmd, Fsm *f);
int ScriptLoopEnd(const u8 *cmd, Fsm *f);
int ScriptWaitTenths(const u8 *cmd, Fsm *f);
int ScriptWaitSeconds(const u8 *cmd, Fsm *f);
int ScriptWaitFrames(const u8 *cmd, Fsm *f);
int ScriptVarAdd(const u8 *cmd, Fsm *f);
int ScriptVarAddVars(const u8 *cmd, Fsm *f);
int ScriptVarRandom(const u8 *cmd, Fsm *f);
int ScriptVarSub(const u8 *cmd, Fsm *f);
int ScriptVarSet(const u8 *cmd, Fsm *f);
int ScriptVarCopy(const u8 *cmd, Fsm *f);
int ScriptSetFlag(const u8 *cmd, Fsm *f);
int ScriptClearFlag(const u8 *cmd, Fsm *f);
int ScriptToggleFlag(const u8 *cmd, Fsm *f);
int ScriptStartEvent(const u8 *cmd, Fsm *f);
int ScriptDisableEvent(const u8 *cmd, Fsm *f);
int ScriptStopEvent(const u8 *cmd, Fsm *f);
int JumpToScriptLine(const u8 *cmd, Fsm *f, int n, int line);
int ScriptGotoEvent(const u8 *cmd, Fsm *f);
int ScriptIfVarEqualGoto(const u8 *cmd, Fsm *f);
int ScriptIfVarNotEqualGoto(const u8 *cmd, Fsm *f);
int ScriptIfFlagSetGoto(const u8 *cmd, Fsm *f);
int ScriptIfFlagClearGoto(const u8 *cmd, Fsm *f);
int ScriptGotoEventIfFlag(const u8 *cmd, Fsm *f);
int ScriptStartAnim(const u8 *cmd, Fsm *f);
int ScriptForceAnim(const u8 *cmd, Fsm *f);
int ScriptSetFrame(const u8 *cmd, Fsm *f);
int ScriptAnimPowerAdd(const u8 *cmd, Fsm *f);
int ScriptAnimPowerSub(const u8 *cmd, Fsm *f);
u16 ResolveAnimPower(u32 v);
int ScriptAnimPowerSet(const u8 *cmd, Fsm *f);
int ScriptSetFrameRandomWait(const u8 *cmd, Fsm *f);
int ScriptResetAnim(const u8 *cmd, Fsm *f);
int ScriptFullDebugging(const u8 *cmd, Fsm *f);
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
