/* OVERLAY1.OVL 0x80093A04-0x80094E28: front end helpers (value tables, menu animation, texts). */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns */
#include "ovl1.h"

// 0x80093B68
void func_80093B68(void)
{
    int i;
    for (i = 6; i >= 0; i--) {
        D_80096968[i] = 1;
    }
    D_80096458 = 0;
    for (i = 0; i < 7; i++) {
        if ((0x20 >> i) & 1) {
            D_80096968[D_80096458++] = i;
        }
    }
}

// 0x80093BEC
u32 func_80093BEC(u16 i)
{
    u16 tab[7];
    tab[0] = D_8008D024[0];
    tab[1] = D_8008D024[1];
    tab[2] = D_8008D024[2];
    tab[3] = D_8008D024[3];
    tab[4] = D_8008D024[4];
    tab[5] = D_8008D024[5];
    tab[6] = D_8008D024[6];
    return D_80071DB8[tab[i]];
}

// 0x80093C64
u16 func_80093C64(u16 i)
{
    u16 tab[7];
    tab[0] = D_8008D034[0];
    tab[1] = D_8008D034[1];
    tab[2] = D_8008D034[2];
    tab[3] = D_8008D034[3];
    tab[4] = D_8008D034[4];
    tab[5] = D_8008D034[5];
    tab[6] = D_8008D034[6];
    return tab[i];
}

// 0x80094440
s16 func_80094440(int a)
{
    int d;
    if (D_80096460 == 1) {
        d = 0x10;
    } else if (D_80096460 == 2) {
        d = -0x10;
    } else {
        d = 0;
    }
    D_800966F0 = d;
    a += d;
    if ((s16)a < 0) {
        a += D_80096458 << 8;
    }
    if ((s16)a >= (D_80096458 << 8)) {
        a -= D_80096458 << 8;
    }
    if ((a & 0xFF) == 0) {
        D_80096460 = 3;
    }
    return a;
}

// 0x80094734
void func_80094734(void)
{
    if ((D_80082B8E & D_80082B48[0]) == 0) {
        func_8004209C(0x56);
        func_80093088(2);
        D_80096ED0 = 1;
        D_80069D86 = 1;
    }
}

// 0x80094794
void func_80094794(int x, u16 kind, int a2, int a3)
{
    char buf[0x68];
    if (kind == 0) {
        sprintf(buf, D_80071F84, a2, a3);
    } else if (a3 & 0x8000) {
        sprintf(buf, D_80071F8C, a2, a3);
    } else if ((u16)a3 == 0) {
        sprintf(buf, D_80071F80, a2, 0);
    } else if ((u16)a3 == 1) {
        sprintf(buf, D_80071F7C, a2, 1);
    } else {
        sprintf(buf, D_80071F78, a2, (u16)a3);
    }
    func_8004B3E4((s16)x, buf);
}

// 0x80094C54
s16 func_80094C54(void)
{
    func_80043C18();
    if ((D_80082B8E & D_80082B48[0]) == 0) {
        D_8006A070 = 0xE;
        return 1;
    }
    return 0;
}

// 0x80094CA8
void func_80094CA8(void *movie, int timeout)
{
    Rect r[2];
    r[0].x = 0;
    r[0].y = 0;
    r[0].w = 0x1E0;
    r[0].h = 256;
    r[1].x = 0;
    r[1].y = 256;
    r[1].w = 0x1E0;
    r[1].h = 256;
    func_8004C4C8(func_80094C54, (MovieDesc *)movie, &r[0], &r[0], timeout);
}
