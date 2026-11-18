/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-tree-switch-conversion */
/* Unattributed code 0x8003D458-0x8003E9A0: bitmap font windows (8 records with a font table, first character and
 * colour), character widths, word copying and list cursor helpers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Field `off` of the object `o` as type T (the structure is not known yet). */
#define FLD(o, off, T) (*(T *)((u8 *)(o) + (off)))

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
extern s16 D_8006A0D8, D_8006A0DA, D_8006A0DC, D_8006A0DE;
extern u16 TabStopWidth;

/* Calls FreeTextureSet for four fixed ids unless `a` is 0xFF. */
// 0x8003D458
void LoadFixedTextureSlots(u16 a)
{
    if (a != 0xFF) {
        FreeTextureSet(1);
        FreeTextureSet(4);
        FreeTextureSet(3);
        FreeTextureSet(9);
    }
}

// 0x8003D49C
void LoadAllTextureSlots(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        FreeTextureSet(i);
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

/* Moves the cursor (+0x14) one back; below the minimum (+0x16) it wraps to the maximum (+0x18) when bit 5 of the
 * flags is set, otherwise it stays at the minimum. */
// 0x8003E838
void MoveCursorBack(u8 *c)
{
    s16 min = FLD(c, 0x16, s16);

    FLD(c, 0x14, u16)--;
    if (FLD(c, 0x14, s16) < min) {
        if (FLD(c, 0, u16) & 0x20) {
            FLD(c, 0x14, u16) = FLD(c, 0x18, u16);
        } else {
            FLD(c, 0x14, u16) = min;
        }
    }
}

/* Moves the cursor one forward, see MoveCursorBack. */
// 0x8003E890
void MoveCursorForward(u8 *c)
{
    s16 max = FLD(c, 0x18, s16);

    FLD(c, 0x14, u16)++;
    if (max < FLD(c, 0x14, s16)) {
        if (FLD(c, 0, u16) & 0x20) {
            FLD(c, 0x14, u16) = FLD(c, 0x16, u16);
        } else {
            FLD(c, 0x14, u16) = max;
        }
    }
}

/* Keeps the selection (high byte of +0xA) inside the list of +8 entries; 0xFF means "before the first" and wraps
 * to the last entry, an overrun wraps to the first (bit 0 of the flags switches the directions). */
// 0x8003E918
void ClampListSelection(u8 *l)
{
    u32 sel = FLD(l, 0xA, u16) >> 8;
    u32 count = FLD(l, 8, u16);

    if (sel == 0xFF) {
        sel = 0;
        if (FLD(l, 0, u16) & 1) {
            sel = count - 1;
        }
    }
    if ((s32)(count - 1) < (s32)(sel & 0xFFFF)) {
        sel = (FLD(l, 0, u16) & 1) ? 0 : count - 1;
        sel &= 0xFFFF;
    } else {
        sel &= 0xFFFF;
    }
    FLD(l, 0xA, u16) = sel << 8;
}

extern int IsListEntrySelectable(const u16 *flags);     /* non-zero = the list entry is selectable */

/* Steps the selection of the list `l` back (wrapping, ClampListSelection) until a selectable entry (28 bytes each, table
 * at +4) is found or one full round has been made. The first argument is unused. */
// 0x8003E994
void SelectPreviousListEntry(int unused, u8 *l)
{
    int left = FLD(l, 8, u16);
    int more;

    do {
        FLD(l, 0xA, u16) = (FLD(l, 0xA, u16) & 0xFF00) - 0x100;
        ClampListSelection(l);
        more = left - 1;
        left = more;
        if ((u16)IsListEntrySelectable((const u16 *)(FLD(l, 4, u8 *) + (FLD(l, 0xA, u16) >> 8) * 28)) != 0) {
            break;
        }
    } while ((s16)more > 0);
}

/* Like SelectPreviousListEntry, forwards. */
// 0x8003EA20
void SelectNextListEntry(int unused, u8 *l)
{
    int left = FLD(l, 8, u16);
    int more;

    do {
        FLD(l, 0xA, u16) = (FLD(l, 0xA, u16) & 0xFF00) + 0x100;
        ClampListSelection(l);
        more = left - 1;
        left = more;
        if ((u16)IsListEntrySelectable((const u16 *)(FLD(l, 4, u8 *) + (FLD(l, 0xA, u16) >> 8) * 28)) != 0) {
            break;
        }
    } while ((s16)more > 0);
}

/* Moves the selection forwards to the first selectable entry (starting with the current one). */
// 0x8003EAAC
void SelectFirstListEntry(u8 *l)
{
    int left = FLD(l, 8, u16);

    while ((u16)IsListEntrySelectable((const u16 *)(FLD(l, 4, u8 *) + (FLD(l, 0xA, u16) >> 8) * 28)) == 0) {
        if ((s16)left <= 0) {
            break;
        }
        left--;
        FLD(l, 0xA, u16) = (FLD(l, 0xA, u16) & 0xFF00) + 0x100;
        ClampListSelection(l);
    }
}

extern u8 ColourScale;            /* brightness factor, 0x80 = unchanged (see exe_small.c) */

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

extern u16 PadButtons[];         /* pad state: [-1] / [0] / [1] = button words, [6..] = button masks */
extern const u16 D_8002463C[];   /* button index -> mask slot */
void PlayEffectSound14(void);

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

/* Runs the input table of the current item of menu `menu` (0 = the current menu): each 8 byte entry (button
 * index, kind) has a handler that is called with (item, menu) when its condition on the pad state holds. */
// 0x8003E5C4
void RunMenuInput(u32 menu)
{
    u32 m = menu;
    u8 *item, *ent, *hnd;
    u16 code, mask;
    int fire;

    if (m == 0) {
        m = CurrentMenu;
        if (m == 0) {
            return;
        }
    }
    FLD(CurrentMenu, 0x14, u16)++;
    item = (u8 *)FLD(m, 4, u32) + (FLD(m, 0xA, u16) >> 8) * 28;
    FLD(item, 0, u16) |= 4;
    FLD(m, 0x1E, u16) = 0;
    ent = (u8 *)FLD(item, 8, u32);
    if (FLD(ent, 4, u32) == 0) {
        return;
    }
    hnd = ent + 4;
    do {
        code = FLD(ent, 0, u16);
        mask = PadButtons[6 + D_8002463C[code & 0x1F]];
        fire = 0;
        switch (code & 0xFF00) {
        case 0x0000:
            fire = 1;
            break;
        case 0x0100:
            if (!(mask & PadButtons[0])) {
                PlayEffectSound14();
                fire = 1;
            }
            break;
        case 0x0300:
            fire = !(mask & PadButtons[-1]);
            break;
        case 0x0400:
            fire = !(mask & PadButtons[1]);
            break;
        case 0x0A00:
            fire = (mask & PadButtons[-1]) != 0;
            break;
        }
        if (fire) {
            ((MenuInputFn)FLD(hnd, 0, u32))(item, (void *)m);
            FLD(m, 0x1E, u16)++;
        }
        FLD(item, 0, u16) &= 0xFFFB;
        hnd += 8;
        ent += 8;
    } while (FLD(hnd, 0, u32) != 0);
}

/* Runs the input table of the current menu. */
// 0x8003E814
void RunCurrentMenuInput(void)
{
    RunMenuInput(CurrentMenu);
}

extern u16 D_80069F0C;
int MapLetterToControlCode(int unused, int ch);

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
