/* Functions defined in src/reimpl/overlay2/mission.c. */
#ifndef OVERLAY2_MISSION_H
#define OVERLAY2_MISSION_H

#include "ovl2.h"

void FinishCurrentMission(void);
void StartMission(void);
u16 GetCurrentMissionLevel(void);
u8 GetMissionLevelTableByte(void);
void StoreClockInLevelRecord(void);
u16 AdvanceGameClock(int a);
void UpdateGameVariables(u32 tick);
void ShuffleLevelTable(u32 lo, u32 hi);
void ResetGameProgress(void);
void ResetLevelMissionVars(u32 level);
void StoreLeftLevelState(u32 a);
void SetRoundStateFlags(void);
int ScriptSetRoundStateFlags(const ScriptCmd *cmd, Fsm *f);
int ScriptEnterState7(const ScriptCmd *cmd, Fsm *f);
int ScriptWaitLevelState(const ScriptCmd *cmd, Fsm *f);
void DrawGameStateDebugLine(int a);
void CopyGameProgress(u8 *buf, u32 mode);

#endif
