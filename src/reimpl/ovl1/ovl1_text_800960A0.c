/* OVERLAY1.OVL 0x800960A0-: small setters and the map clear. */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns */
#include "ovl1.h"

// 0x800960A0
/* Plasma effect setup: enable flag a (D_80096946) and, when enabled, the roughness b (D_8009694A). */
void func_800960A0(u16 a, u16 b)
{
    D_80096946 = a;
    if (a != 0) {
        D_8009694A = b;
    }
}

// 0x800960C4
/* Plasma effect setup: store the colour offset D_80096948. */
void func_800960C4(u16 a)
{
    D_80096948 = a;
}

// 0x800960D4
/* Build a 256 colour palette from the gradient request `g`: the n key colours are blended into each other in a loop (256 / n steps
 * per key, 5 bit per channel, bit 15 set for black unless D_80096948 or when g->flag is set), written to D_800A80F0 (twice, at
 * entry 0 and 0x100, so it can be rotated) and to g->dst; with D_80096946 set entry 0 becomes D_8009694A. Uploads the result with
 * LoadClut at (g->x, g->y) and keeps the position for the palette animation in D_800A80DA / DC. */
void func_800960D4(Ovl1Grad *g)
{
    int steps, k, s;
    int r0, g0, b0, dr, dg, db;
    const u8 *key, *next;
    u16 *pal = D_800A80F0;
    u16 *dst;
    int c;

    D_800A80DC = g->y;
    D_800A80DA = g->x;
    steps = 0x100 / g->n;
    dst = g->dst;
    if (dst == 0) {
        dst = pal;
    }
    for (k = 0; k < g->n; k++) {
        key = g->keys + k * 4;
        next = g->keys + (((k + 1) & (g->n - 1)) * 4);
        r0 = key[0] << 16;
        dr = ((next[0] << 16) - r0) / steps;
        g0 = key[1] << 16;
        dg = ((next[1] << 16) - g0) / steps;
        b0 = key[2] << 16;
        db = ((next[2] << 16) - b0) / steps;
        for (s = 0; s < steps; s++) {
            r0 += dr;
            g0 += dg;
            b0 += db;
            c = (r0 >> 19) | ((g0 & 0xF80000) >> 14) | ((b0 & 0xF80000) >> 9);
            if ((u16)c == 0 && D_80096948 == 0) {
                c |= 0x8000;
            }
            if (g->flag != 0) {
                c |= 0x8000;
            }
            *dst = c;
            pal[0x100] = c;
            *pal = c;
            pal++;
            dst++;
        }
    }
    if (D_80096946 != 0) {
        *g->dst = D_8009694A;
        D_800A80F0[0] = D_8009694A;
        D_800A82F0 = D_800A82F2;
    }
    LoadClut(D_800A80F0, g->x, g->y);
}

// 0x80096350
/* Clear the plasma map (256 rows of 256 bytes). */
void func_80096350(void)
{
    int y, x;
    for (y = 0; y < 256; y++) {
        for (x = 255; x >= 0; x--) {
            D_80097ED8[y * 257 + x] = 0;
        }
    }
}
