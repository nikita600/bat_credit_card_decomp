/* Functions defined in src/reimpl/core/debug.c. */
#ifndef CORE_DEBUG_H
#define CORE_DEBUG_H

#include "game.h"

void ResetDebugConsole(void);
void SetDebugOutputFunc(u32 fn);
void SetDebugFlagWord(u32 a);
void SetHaltFunc(u32 a);
void SetPauseFunc(u32 a);
void AddDebugMessage(u32 ctx);
void AddDebugMessageByKind(u32 ctx, int a, const char *file, int line, int b);
void HaltProgram(void);
void DebugPause(void);
void DebugPrintf(u32 fmt, ...);

#endif
