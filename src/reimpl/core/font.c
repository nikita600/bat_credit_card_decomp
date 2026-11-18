/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8003D4D8-0x8003E5BC: hypothetical source file core/font.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u8 ColourScale;            /* packed: (value >> 1) + 0x60 */

extern u32 GlyphDrawCallback;

extern s16 D_8006A0D8, D_8006A0DA, D_8006A0DC, D_8006A0DE;

extern u32 CurrentFontWindow;

extern u16 D_80069F0C;

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* One font window record (12 bytes). The font is an array of 16 byte glyph records; the glyph's box is
 * stored in its bytes 0, 1, 4 and 9. */
typedef struct FontWin {
    u8 *font;
    u16 unk4;
    u8 first;                    /* first character the font covers */
    u8 range;                    /* width of the first glyph, set together with the font */
    u8 r, g, b;
    u8 pad0B;
} FontWin;

extern FontWin FontWindows[8];

extern u32 GlyphDrawCallback, CurrentFontWindow;

extern u16 TabStopWidth;

extern int IsListEntrySelectable(const u16 *flags);     /* non-zero = the list entry is selectable */

int MapLetterToControlCode(int unused, int ch);

// 0x8003D4D8
void SetColourScale(int a)
{
    ColourScale = ((a & 0xFF) >> 1) + 0x60;
}

// 0x8003D4F0
int GetColourScale(void)
{
    return ((ColourScale - 0x60) << 1) & 0xFE;
}

// 0x8003D508
u8 GetColourScaleRaw(void)
{
    return ColourScale;
}

/* Scales the three 5 bit colour components of the 15 bit colour `*color` by ColourScale / 0x80. A component that
 * is not 0 stays within 1..31. */
// 0x8003D514
void ScaleColour(void *colour)
{
    u16 *color = colour;
    int c, v;

    c = *color & 0x1F;
    if (c != 0) {
        v = (ColourScale * c) >> 7;
        if (v <= 0) {
            v = 1;
        } else if (v >= 0x20) {
            v = 0x1F;
        }
        *color = (*color & 0xFFE0) | v;
    }
    c = (*color & 0x3E0) >> 5;
    if (c != 0) {
        v = (ColourScale * c) >> 7;
        if (v <= 0) {
            v = 1;
        } else if (v >= 0x20) {
            v = 0x1F;
        }
        *color = (*color & 0xFC1F) | (v << 5);
    }
    c = (*color & 0x7C00) >> 10;
    if (c != 0) {
        v = (ColourScale * c) >> 7;
        if (v <= 0) {
            v = 1;
        } else if (v >= 0x20) {
            v = 0x1F;
        }
        *color = (*color & 0x83FF) | (v << 10);
    }
}

/* Sets all font windows to their defaults and the screen area to 320x240. */
// 0x8003D638
void ResetFontWindows(void)
{
    u32 i;

    for (i = 0; i < 8; i++) {
        FontWindows[i].font = 0;
        FontWindows[i].unk4 = 0;
        FontWindows[i].first = 0x20;
        FontWindows[i].range = 8;
        FontWindows[i].r = 0x80;
        FontWindows[i].g = 0x80;
        FontWindows[i].b = 0x80;
    }
    D_8006A0DC = 320;
    D_8006A0DE = 240;
    D_8006A0D8 = 0;
    D_8006A0DA = 0;
    GlyphDrawCallback = 0;
    CurrentFontWindow = 0;
    TabStopWidth = 8;
}

// 0x8003D6AC
void SetFontWindow(int index, u8 *font, u16 a, u8 first)
{
    FontWin *w = &FontWindows[index];

    w->font = font;
    w->unk4 = a;
    w->first = first;
    w->range = w->font[4] - w->font[0];
}

// 0x8003D6EC
void SetFontWindowFirstChar(int index, u8 first)
{
    FontWin *w = &FontWindows[index];

    w->first = first;
    w->range = w->font[4] - w->font[0];
}

// 0x8003D724
void SetTextOption(u32 a)
{
    GlyphDrawCallback = a;
}

// 0x8003D730
void SetTextArea(int a, int b, int c, int d)
{
    D_8006A0D8 = a;
    D_8006A0DA = b;
    D_8006A0DC = c;
    D_8006A0DE = d;
}

/* Sets the colour of window `index` (0xFF = the current one, CurrentFontWindow). */
// 0x8003D748
void SetFontWindowColour(u32 index, u8 r, u8 g, u8 b)
{
    FontWin *w;

    if (index == 0xFF) {
        index = CurrentFontWindow;
    }
    w = &FontWindows[index];
    w->r = r;
    w->g = g;
    w->b = b;
}

/* Replaces CurrentFontWindow only while D_80069F0C is non-zero; returns the previous value. */
// 0x8003D780
u32 SetCurrentFontWindowIfAllowed(u32 a)
{
    u32 old = CurrentFontWindow;

    if (D_80069F0C != 0) {
        CurrentFontWindow = a;
    }
    return old;
}

/* Width of the character `ch` in window `index` (0xFF = the current one); 0 below the first character. */
// 0x8003D79C
u16 GetCharWidth(u32 index, int ch)
{
    FontWin *w;
    s16 d;
    u8 *glyph;

    if (index == 0xFF) {
        index = CurrentFontWindow;
    }
    w = &FontWindows[index];
    d = (s8)ch - w->first;
    if (d < 0) {
        return 0;
    }
    glyph = w->font + (d << 4);
    return glyph[4] - glyph[0];
}

/* Height of the character `ch`, like GetCharWidth. */
// 0x8003D814
u16 GetCharHeight(u32 index, int ch)
{
    FontWin *w;
    s16 d;
    u8 *glyph;

    if (index == 0xFF) {
        index = CurrentFontWindow;
    }
    w = &FontWindows[index];
    d = (s8)ch - w->first;
    if (d < 0) {
        return 0;
    }
    glyph = w->font + (d << 4);
    return glyph[9] - glyph[1];
}

/* Maps the upper case letters D, L, O, R, S, T and U to the codes 0xD4, 0xD5, 0xD0, 0xD3, 0xCF, 0xD1 and 0xD2
 * (for the control characters that the text drawer handles); everything else gives 0xCE. */
// 0x8003D88C
int MapLetterToControlCode(int unused, int ch)
{
    switch ((u8)ch) {
    case 'D': return 0xD4;
    case 'L': return 0xD5;
    case 'O': return 0xD0;
    case 'R': return 0xD3;
    case 'S': return 0xCF;
    case 'T': return 0xD1;
    case 'U': return 0xD2;
    default: return 0xCE;
    }
}

/* Text drawer. Walks the string and draws it glyph by glyph with the callback GlyphDrawCallback (0 = only measure), at
 * x/y with the font window `font` (0xFF = the current one). Codes: '\n' and backslash-n start a new line, ' '
 * skips the width of the first glyph, '\t' advances to the next tab stop (TabStopWidth characters), "|<letter>"
 * draws a special glyph (MapLetterToControlCode) and "|0".."|3" switch the font window (if D_80069F0C is set). Glyphs that
 * are not completely inside the clip rectangle (D_8006A0D8..D_8006A0DE) are not drawn; the result collects the
 * sides that were hit (1 = left, 2 = top, 4 = right, 8 = bottom). `out` (or NULL) receives the rectangle that the
 * text covers. */
// 0x8003D8FC
u16 DrawTextInFont(int font, int x, int y, const void *str, Rect *out)
{
    const u8 *s = str;
    FontWin *w;
    u8 *glyph;
    int curX = x, curY = y, lineH, bottom;
    int cmd, c, code, width, height, v, draw;
    u16 maxX = x, clip = 0;

    if (font == 0xFF) {
        font = CurrentFontWindow;
    }
    w = &FontWindows[font];
    lineH = w->font[9] - w->font[1];
    bottom = y + lineH;
    if (out != 0) {
        out->x = x;
        out->y = y;
    }
    while (*s != 0) {
        cmd = *s++;
        draw = 0;
        code = 0;
        switch (cmd) {
        case '\\':
            c = (s8)*s++;
            if (c != 'n') {
                break;
            }
            /* fall through */
        case '\n':
            curX = x;
            curY += lineH;
            bottom += lineH;
            break;
        case ' ':
            curX += w->range;
            break;
        case '\t':
            curX = x + TabStopWidth * (u16)((((s16)curX - (s16)x) / w->range) / TabStopWidth + 1) * w->range;
            break;
        case '|':
            c = (s8)*s++ & 0xFFFF;
            if ((u32)(c - '0') > 0x28) {
                break;
            }
            switch (c) {
            case 'D': case 'L': case 'O': case 'R': case 'S': case 'T': case 'U': case 'X':
                code = MapLetterToControlCode(font, c & 0xFF);
                draw = 1;
                break;
            case '0': case '1': case '2': case '3':
                if (D_80069F0C != 0) {
                    font = c - '0';
                    w = &FontWindows[font];
                }
                break;
            }
            break;
        default:
            code = cmd - w->first;
            draw = 1;
            break;
        }
        if (draw && (s16)code >= 0) {
            glyph = w->font + ((code & 0xFFFF) << 4);
            width = glyph[4] - glyph[0];
            height = glyph[9] - glyph[1];
            if (GlyphDrawCallback != 0) {
                v = (s16)curX < D_8006A0D8;
                if ((s16)curY < D_8006A0DA) {
                    v |= 2;
                }
                if (!((s16)curX + (width & 0xFF) < D_8006A0DC + D_8006A0D8)) {
                    v |= 4;
                }
                if (!((s16)curY + (height & 0xFF) < D_8006A0DE + D_8006A0DA)) {
                    v |= 8;
                }
                clip |= v;
                if (v == 0) {
                    ((TextDrawFn)GlyphDrawCallback)((s16)curX, (s16)curY, glyph, &w->r);
                }
            }
            curX += width & 0xFF;
        }
        if (maxX < (s16)curX) {
            maxX = curX;
        }
        if ((u16)bottom < (s16)curY) {
            bottom = curY;
        }
    }
    if (out != 0) {
        out->w = maxX - (u16)out->x;
        out->h = bottom - (u16)out->y;
    }
    return clip;
}

/* Draws the string and returns the low 16 bits of what the text drawer gives back. */
// 0x8003DD14
int DrawText(int font, int x, int y, const void *str)
{
    return (u16)DrawTextInFont(font, (s16)x, (s16)y, str, 0);
}

/* Measures the string with the text drawer (drawing switched off) and stores its extent in `out`. */
// 0x8003DD44
int MeasureText(int font, const void *str, Rect *out)
{
    u32 saved = GlyphDrawCallback;
    int result;

    GlyphDrawCallback = 0;
    result = DrawTextInFont(font, 0, 0, str, out);
    GlyphDrawCallback = saved;
    return result;
}

/* Writes `value` as text: flags 1 = sign from bit 31 of the value (the 16 bit part is printed), 2 = the whole 32 bit
 * value (8 digits), 4 = hexadecimal (lower case), otherwise decimal. Leading zeros are left out, 0 gives "0". */
// 0x8003DD84
void FormatNumber(char *dst, int value, u32 flags)
{
    u32 sign = 0;
    u32 num = value & 0xFFFF;
    u32 step = (flags & 4) ? 16 : 10;
    u32 div = (flags & 4) ? 0x1000 : 10000;
    int first = 1;
    u32 digit;

    if (flags & 1) {
        sign = (u32)value >> 31;
    }
    if (flags & 2) {
        sign = (u32)value >> 31;
        num = value;
        div = (flags & 4) ? 0x10000000 : 10000000;
    }
    if (sign & 0xFFFF) {
        *dst++ = '-';
        num = -num;
    }
    while (div != 0) {
        digit = num / div;
        if (digit == 0) {
            if (!first) {
                *dst++ = '0';
            }
        } else {
            *dst++ = digit < 10 ? digit + '0' : digit + 0x57;
            first = 0;
        }
        num -= digit * div;
        div /= step;
    }
    if (first) {
        *dst++ = '0';
    }
    *dst = 0;
}

/* Formatted variant of the text drawer DrawTextInFont: `fmt` is a format string whose conversions take their
 * values from the following arguments. Supported: %d / %x (16 bit value), %ld / %lx (32 bit value), %s, %c and %%
 * (numbers are formatted by FormatNumber); the layout codes are the same as in DrawTextInFont (newline, space,
 * tab, "|<letter>" glyphs and "|0".."|3" font switches; an unknown "|x" code swallows one more character).
 * Differences: a new line does not extend the covered height by itself, and the line start is x as a 16 bit
 * value. Returns the clip sides like DrawTextInFont; `out` (or NULL) receives the covered rectangle. */
// 0x8003DE98
u16 DrawFormattedText(int font, int x, int y, Rect *out, const char *fmt, ...)
{
    __builtin_va_list ap;
    FontWin *w;
    u8 tmp[0x20];
    const u8 *p;
    const u8 *glyph;
    int curX = x, curY = y;
    int cmd, c, conv, flags, value, code, width, height, v;
    u16 maxX = x, clip = 0, bottom;
    const u8 *f = (const u8 *)fmt;

    __builtin_va_start(ap, fmt);
    if (font == 0xFF) {
        font = CurrentFontWindow;
    }
    w = &FontWindows[font];
    bottom = y + (w->font[9] - w->font[1]);
    if (out != 0) {
        out->x = x;
        out->y = y;
    }
    while ((s8)*f != 0) {
        cmd = *f++;
        tmp[0] = 0;
        tmp[1] = 0;
        p = tmp;
        switch (cmd) {
        case '%':
            c = (s8)*f++;
            switch (c & 0xFFFF) {
            case 'l': case 'd': case 'x':
                flags = 1;
                if ((c & 0xFFFF) == 'l') {
                    flags = 2;
                    value = __builtin_va_arg(ap, int);
                    conv = (s8)*f++;
                } else {
                    value = (s16)__builtin_va_arg(ap, int);
                    conv = c;
                }
                if ((conv & 0xFFFF) == 'x') {
                    flags |= 4;
                }
                FormatNumber((char *)tmp, value, flags & 0xFFFF);
                break;
            case 's':
                p = (const u8 *)__builtin_va_arg(ap, int);
                break;
            case 'c':
                tmp[0] = __builtin_va_arg(ap, int);
                break;
            case '%':
                tmp[0] = '%';
                break;
            }
            break;
        case '\\':
            c = (s8)*f++;
            if (c != 'n') {
                break;
            }
            /* fall through */
        case '\n':
            curX = (u16)x;
            curY += w->font[9] - w->font[1];
            break;
        case ' ':
            curX += w->range;
            break;
        case '\t':
            curX = (u16)x + TabStopWidth * (u16)((((s16)curX - (s16)(u16)x) / w->range) / TabStopWidth + 1) * w->range;
            break;
        case '|':
            c = (s8)*f++ & 0xFFFF;
            if ((u32)(c - '0') <= 0x28) {
                switch (c) {
                case 'D': case 'L': case 'O': case 'R': case 'S': case 'T': case 'U': case 'X':
                    tmp[0] = MapLetterToControlCode(font, c & 0xFF);
                    break;
                case '0': case '1': case '2': case '3':
                    if (D_80069F0C != 0) {
                        font = c - '0';
                        w = &FontWindows[font];
                    }
                    break;
                default:
                    f++;
                    break;
                }
            } else {
                f++;
            }
            break;
        default:
            tmp[0] = cmd;
            break;
        }
        for (; *p != 0; p++) {
            code = *p - w->first;
            if (code < 0) {
                continue;
            }
            glyph = w->font + ((code & 0xFFFF) << 4);
            width = glyph[4] - glyph[0];
            height = glyph[9] - glyph[1];
            if (GlyphDrawCallback != 0) {
                v = (s16)curX < D_8006A0D8;
                if ((s16)curY < D_8006A0DA) {
                    v |= 2;
                }
                if (!((s16)curX + (width & 0xFF) < D_8006A0DC + D_8006A0D8)) {
                    v |= 4;
                }
                if (!((s16)curY + (height & 0xFF) < D_8006A0DE + D_8006A0DA)) {
                    v |= 8;
                }
                clip |= v;
                if (v == 0) {
                    ((TextDrawFn)GlyphDrawCallback)((s16)curX, (s16)curY, glyph, &w->r);
                }
            }
            curX += width & 0xFF;
        }
        if (maxX < (s16)curX) {
            maxX = curX;
        }
        if (bottom < (s16)curY) {
            bottom = curY;
        }
    }
    __builtin_va_end(ap);
    if (out != 0) {
        out->w = maxX - (u16)out->x;
        out->h = bottom - (u16)out->y;
    }
    return clip;
}

/* Appends the next word of `src` (after skipping spaces) to `dst`; returns the position behind the word. */
// 0x8003E424
char *AppendNextWord(char *src, char *dst)
{
    char *d = dst + strlen(dst);

    if (*src == 0) {
        return src;
    }
    if (*src == ' ') {
        do {
            src++;
        } while (*src == ' ');
    }
    while (*src != 0) {
        *d++ = *src++;
        if (*src == ' ') {
            break;
        }
    }
    *d = 0;
    return src;
}

/* Word wrap: appends the words of `src` to `dst` one by one (separated by spaces) and measures the text. When a
 * word makes the text wider than the box the space in front of it becomes a line break. Returns 1 when all of
 * `src` fits, 0 when the text gets as high as the box. */
// 0x8003E4CC
int WrapText(int font, const Rect *box, const char *src, char *dst)
{
    Rect size;
    char *end;

    dst[0] = 0;
    while (strlen(src) > 0) {
        end = dst + strlen(dst);
        src = AppendNextWord((char *)src, dst);
        MeasureText((u16)font, dst, &size);
        if (!(size.h < box->h)) {
            return 0;
        }
        if (*end == 0) {
            continue;
        }
        if (!(size.w < box->w)) {
            end[-1] = '\n';
        }
        end = dst + strlen(dst);
        end[0] = ' ';
        end[1] = 0;
    }
    return 1;
}
