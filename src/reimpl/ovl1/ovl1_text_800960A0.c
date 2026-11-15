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
