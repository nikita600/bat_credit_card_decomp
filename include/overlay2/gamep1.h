/* Functions defined in src/reimpl/overlay2/gamep1.c. */
#ifndef OVERLAY2_GAMEP1_H
#define OVERLAY2_GAMEP1_H

#include "ovl2.h"

void SetupGame(void);
void DrawMenuText(const char *s, int value);
void DrawMenuLineWithValue(const char *s, int idx);
void DrawMenuLineMode(const char *s, int idx);
void DrawDebugMenu(void);
void DebugPauseLoop(void);
void EmptyDebugFunc3(void);
void EmptyDebugFunc5(void);
int ReadNextDecimal(char *s);
void LoadStartPointConfig(void);
void DrawCameraModeLine(void);
void SetCameraField82(void);
void ResetCameraBlock(void *req, FileSlot *slot);

#endif
