/* Functions defined in src/reimpl/core/screenfx.c. */
#ifndef CORE_SCREENFX_H
#define CORE_SCREENFX_H

#include "game.h"

void DrawBlackRect(int x0, int y0, int x1, int y1);
int StepZoomTransition(void);
int DrawZoomTransition(void);
u16 GetScreenFxState(void);
void StartTransitionCallback(void);
int UpdateGradientEffect(ScreenFx *fx);
int UpdateScreenEffect(ScreenFx *fx);
void StartScreenTransition(u32 mode, FxCallbackFn cb, u32 arg0, u32 arg1);

#endif
