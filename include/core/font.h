/* Functions defined in src/reimpl/core/font.c. */
#ifndef CORE_FONT_H
#define CORE_FONT_H

#include "game.h"

GVAR(u8, ColourScale);            /* packed: (value >> 1) + 0x60 */
GVAR(TextDrawFn, GlyphDrawCallback);
GVAR(s16, TextAreaX);
GVAR(s16, TextAreaY);
GVAR(s16, TextAreaWidth);
GVAR(s16, TextAreaHeight);
GVAR(u32, CurrentFontWindow);
GVAR(u16, TabStopWidth);

void ScaleColour(void *colour);
void ResetFontWindows(void);
void SetFontWindow(int index, const TexRect *font, u16 a, u8 first);
void SetTextOption(TextDrawFn draw);
u16 DrawTextInFont(int font, int x, int y, const void *str, Rect *out);   /* text drawer; `out` (or NULL) gets the extent */
int DrawText(int font, int x, int y, const void *str);
int MeasureText(int font, const void *str, Rect *out);
void FormatNumber(char *dst, int value, u32 flags);
u16 DrawFormattedText(int font, int x, int y, Rect *out, const char *fmt, ...);   /* formatted variant of DrawTextInFont */
int WrapText(int font, const Rect *box, const char *src, char *dst);

#endif
