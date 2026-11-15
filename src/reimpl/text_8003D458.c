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

extern FontWin D_80080558[8];
extern u32 D_8006A0D0, D_8006A0E0;
extern s16 D_8006A0D8, D_8006A0DA, D_8006A0DC, D_8006A0DE, D_8006A0E4;

/* Calls func_8003C654 for four fixed ids unless `a` is 0xFF. */
// 0x8003D458
void func_8003D458(u16 a)
{
    if (a != 0xFF) {
        func_8003C654(1);
        func_8003C654(4);
        func_8003C654(3);
        func_8003C654(9);
    }
}

// 0x8003D49C
void func_8003D49C(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        func_8003C654(i);
    }
}

/* Sets all font windows to their defaults and the screen area to 320x240. */
// 0x8003D638
void func_8003D638(void)
{
    u32 i;

    for (i = 0; i < 8; i++) {
        D_80080558[i].font = 0;
        D_80080558[i].unk4 = 0;
        D_80080558[i].first = 0x20;
        D_80080558[i].range = 8;
        D_80080558[i].r = 0x80;
        D_80080558[i].g = 0x80;
        D_80080558[i].b = 0x80;
    }
    D_8006A0DC = 320;
    D_8006A0DE = 240;
    D_8006A0D8 = 0;
    D_8006A0DA = 0;
    D_8006A0D0 = 0;
    D_8006A0E0 = 0;
    D_8006A0E4 = 8;
}

// 0x8003D6AC
void func_8003D6AC(int index, u8 *font, u16 a, u8 first)
{
    FontWin *w = &D_80080558[index];

    w->font = font;
    w->unk4 = a;
    w->first = first;
    w->range = w->font[4] - w->font[0];
}

// 0x8003D6EC
void func_8003D6EC(int index, u8 first)
{
    FontWin *w = &D_80080558[index];

    w->first = first;
    w->range = w->font[4] - w->font[0];
}

/* Sets the colour of window `index` (0xFF = the current one, D_8006A0E0). */
// 0x8003D748
void func_8003D748(u32 index, u8 r, u8 g, u8 b)
{
    FontWin *w;

    if (index == 0xFF) {
        index = D_8006A0E0;
    }
    w = &D_80080558[index];
    w->r = r;
    w->g = g;
    w->b = b;
}

/* Width of the character `ch` in window `index` (0xFF = the current one); 0 below the first character. */
// 0x8003D79C
u16 func_8003D79C(u32 index, int ch)
{
    FontWin *w;
    s16 d;
    u8 *glyph;

    if (index == 0xFF) {
        index = D_8006A0E0;
    }
    w = &D_80080558[index];
    d = (s8)ch - w->first;
    if (d < 0) {
        return 0;
    }
    glyph = w->font + (d << 4);
    return glyph[4] - glyph[0];
}

/* Height of the character `ch`, like func_8003D79C. */
// 0x8003D814
u16 func_8003D814(u32 index, int ch)
{
    FontWin *w;
    s16 d;
    u8 *glyph;

    if (index == 0xFF) {
        index = D_8006A0E0;
    }
    w = &D_80080558[index];
    d = (s8)ch - w->first;
    if (d < 0) {
        return 0;
    }
    glyph = w->font + (d << 4);
    return glyph[9] - glyph[1];
}

/* Appends the next word of `src` (after skipping spaces) to `dst`; returns the position behind the word. */
// 0x8003E424
char *func_8003E424(char *src, char *dst)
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
void func_8003E838(u8 *c)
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

/* Moves the cursor one forward, see func_8003E838. */
// 0x8003E890
void func_8003E890(u8 *c)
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
void func_8003E918(u8 *l)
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

extern int func_8003E8E8(const u16 *flags);     /* non-zero = the list entry is selectable */

/* Steps the selection of the list `l` back (wrapping, func_8003E918) until a selectable entry (28 bytes each, table
 * at +4) is found or one full round has been made. The first argument is unused. */
// 0x8003E994
void func_8003E994(int unused, u8 *l)
{
    int left = FLD(l, 8, u16);
    int more;

    do {
        FLD(l, 0xA, u16) = (FLD(l, 0xA, u16) & 0xFF00) - 0x100;
        func_8003E918(l);
        more = left - 1;
        left = more;
        if ((u16)func_8003E8E8((const u16 *)(FLD(l, 4, u8 *) + (FLD(l, 0xA, u16) >> 8) * 28)) != 0) {
            break;
        }
    } while ((s16)more > 0);
}

/* Like func_8003E994, forwards. */
// 0x8003EA20
void func_8003EA20(int unused, u8 *l)
{
    int left = FLD(l, 8, u16);
    int more;

    do {
        FLD(l, 0xA, u16) = (FLD(l, 0xA, u16) & 0xFF00) + 0x100;
        func_8003E918(l);
        more = left - 1;
        left = more;
        if ((u16)func_8003E8E8((const u16 *)(FLD(l, 4, u8 *) + (FLD(l, 0xA, u16) >> 8) * 28)) != 0) {
            break;
        }
    } while ((s16)more > 0);
}

/* Moves the selection forwards to the first selectable entry (starting with the current one). */
// 0x8003EAAC
void func_8003EAAC(u8 *l)
{
    int left = FLD(l, 8, u16);

    while ((u16)func_8003E8E8((const u16 *)(FLD(l, 4, u8 *) + (FLD(l, 0xA, u16) >> 8) * 28)) == 0) {
        if ((s16)left <= 0) {
            break;
        }
        left--;
        FLD(l, 0xA, u16) = (FLD(l, 0xA, u16) & 0xFF00) + 0x100;
        func_8003E918(l);
    }
}

extern u8 D_80069EC0;            /* brightness factor, 0x80 = unchanged (see exe_small.c) */

/* Scales the three 5 bit colour components of the 15 bit colour `*color` by D_80069EC0 / 0x80. A component that
 * is not 0 stays within 1..31. */
// 0x8003D514
void func_8003D514(void *colour)
{
    u16 *color = colour;
    int c, v;

    c = *color & 0x1F;
    if (c != 0) {
        v = (D_80069EC0 * c) >> 7;
        if (v <= 0) {
            v = 1;
        } else if (v >= 0x20) {
            v = 0x1F;
        }
        *color = (*color & 0xFFE0) | v;
    }
    c = (*color & 0x3E0) >> 5;
    if (c != 0) {
        v = (D_80069EC0 * c) >> 7;
        if (v <= 0) {
            v = 1;
        } else if (v >= 0x20) {
            v = 0x1F;
        }
        *color = (*color & 0xFC1F) | (v << 5);
    }
    c = (*color & 0x7C00) >> 10;
    if (c != 0) {
        v = (D_80069EC0 * c) >> 7;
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
int func_8003D88C(int unused, int ch)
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
