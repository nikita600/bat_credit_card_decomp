/* OVERLAY1.OVL 0x80094E28-0x80095F..: grid / random helpers of the front end (plasma effect data). */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns */
#include "ovl1.h"

// 0x8009563C
/* Manhattan distance without abs: (x1 - x0) + (y1 - y0). */
int func_8009563C(int x0, int y0, int x1, int y1)
{
    return (x1 - x0) + (y1 - y0);
}

// 0x8009564C
/* Average of two values: (a + b) / 2. */
int func_8009564C(int a, int b)
{
    return (a + b) >> 1;
}

// 0x80095658
/* Read one byte of the 256 x 256 plasma map (rows are 257 bytes apart). */
u8 func_80095658(u16 x, u16 y)
{
    return D_80097ED8[y * 257 + x];
}

// 0x80095684
/* Write one byte of the plasma map. */
void func_80095684(u16 x, u16 y, u8 v)
{
    D_80097ED8[y * 257 + x] = v;
}

// 0x800956AC
/* Average of two colour bytes; when the 'no black' flag D_80096946 is set the result is at least 1. */
int func_800956AC(u8 a, u8 b)
{
    int v = (a + b) >> 1;
    if (D_80096946 != 0 && v == 0) {
        v = 1;
    }
    return v;
}

// 0x800956E0
/* Pseudo random number: shift the state D_8009693C left by 1 and xor in the polynomial 0x1D872B45 when the top bit fell out. */
u32 func_800956E0(void)
{
    u32 v = D_8009693C;
    D_8009693C = v << 1;
    if (v < (v << 1)) {
        D_8009693C = (v << 1) ^ 0x1D872B45;
    }
    return D_8009693C;
}

// 0x8009571C
/* Plasma noise: a random value in 0 .. n - 1 (func_800956E0 modulo n) scaled by D_80096940, its upper 16 bits added to (or, when
 * D_8009693C is negative, subtracted from) the low byte of `base`; the result is a byte, at least 1 when the 'no black' flag
 * D_80096946 is set. */
int func_8009571C(u32 n, int base)
{
    u32 r = func_800956E0() % n;
    u32 high = (r * D_80096940) >> 16;
    int v;

    if ((s32)D_8009693C < 0) {
        high = -high;
    }
    v = ((base & 0xFF) + high) & 0xFF;
    if (D_80096946 != 0 && v == 0) {
        v = 1;
    }
    return v;
}
