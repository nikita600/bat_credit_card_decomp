/* Functions defined in src/reimpl/core/font.c. */
#ifndef CORE_FONT_H
#define CORE_FONT_H

#include "game.h"

void ScaleColour(void *colour);
void ResetFontWindows(void);
u16 DrawTextInFont(int font, int x, int y, const void *str, Rect *out);   /* text drawer; `out` (or NULL) gets the extent */
int DrawText(int font, int x, int y, const void *str);
int MeasureText(int font, const void *str, Rect *out);
void FormatNumber(char *dst, int value, u32 flags);
u16 DrawFormattedText(int font, int x, int y, Rect *out, const char *fmt, ...);   /* formatted variant of DrawTextInFont */
int WrapText(int font, const Rect *box, const char *src, char *dst);

#endif
