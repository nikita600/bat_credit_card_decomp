/* Functions defined in src/reimpl/core/main.c. */
#ifndef CORE_MAIN_H
#define CORE_MAIN_H

#include "game.h"

GVAR(char, ConfigFileName, []);        /* config file name */
GVAR(u16, FrameTimerDisableCount, []);         /* [0]: how many times the frame timer event is switched off */
GVAR(u32, FrameTimerEventSlot, []);         /* [0]: the frame timer event */

void FinishSceneSetup(void);
void MainLoop(void);
void FrameLoopForever(void);
void WaitForButtons(void);
void DrawTextLine(int x, int line, const void *str);
int LoadDebugConfig(void);
void main(void);
void UpdateLoadingBar(void);
int FrameTimerEvent(void);
void StartFrameTimerEvent(void);
void EnableFrameTimerEvent(void);
void DisableFrameTimerEvent(void);

#endif
