/* OVERLAY1.OVL 0x80094E28-0x80095F..: grid / random helpers of the front end (plasma effect data). */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns */
#include "ovl1.h"

// 0x8009563C
int func_8009563C(int x0, int y0, int x1, int y1)
{
    return (x1 - x0) + (y1 - y0);
}

// 0x8009564C
int func_8009564C(int a, int b)
{
    return (a + b) >> 1;
}

// 0x80095658
u8 func_80095658(u16 x, u16 y)
{
    return D_80097ED8[y * 257 + x];
}

// 0x80095684
void func_80095684(u16 x, u16 y, u8 v)
{
    D_80097ED8[y * 257 + x] = v;
}

// 0x800956AC
int func_800956AC(u8 a, u8 b)
{
    int v = (a + b) >> 1;
    if (D_80096946 != 0 && v == 0) {
        v = 1;
    }
    return v;
}

// 0x800956E0
u32 func_800956E0(void)
{
    u32 v = D_8009693C;
    D_8009693C = v << 1;
    if (v < (v << 1)) {
        D_8009693C = (v << 1) ^ 0x1D872B45;
    }
    return D_8009693C;
}
