/* Functions defined in src/reimpl/core/debug.c. */
#ifndef CORE_DEBUG_H
#define CORE_DEBUG_H

#include "game.h"

GVAR(u16, ConsoleLastLine);
GVAR(u16, ConsoleWriteLine);
GVAR(u8, ConsoleLines, [CON_LINES][CON_LINE_SIZE]);     /* the text lines */
GVAR(u16, ConsoleFlushCount);           /* number of console flushes */
GVAR(u32, DebugConsoleFlags);           /* bit 0 = console on, bit 1 = hook output on */
GVAR(u32, FontStreamId);           /* font stream id */
GVAR(u8, DebugNullChar);
GVAR(s16, FontVramPosition, []);         /* [0], [1]: position of the font in VRAM */
GVAR(char, InternalErrorText, []);
GVAR(char, ProgramPausedText, []);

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
