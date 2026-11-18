/* Functions defined in src/reimpl/core/loadscr.c. */
#ifndef CORE_LOADSCR_H
#define CORE_LOADSCR_H

#include "game.h"

int GetDrawBufferIndex(void);
void FillRectWithColour(Rect *rect, const u8 *rgb);
void LoadScreenHandler(u32 flags, u16 id);

#endif
