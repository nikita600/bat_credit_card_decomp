/* source/overlay1/frontend.c (OVERLAY1.OVL): the front end (menus), reimplementation.
 * Functions are in ascending address order; the block text_8008E010 (0x8008E010-0x8008E610) is the head of the file. */
/* cflags: -fno-inline -fno-ipa-pure-const */
#include "ovl1.h"

// 0x8008E010
void func_8008E010(void)
{
    D_80096950 = func_8004F854();
}

// 0x8008E038
void func_8008E038(void)
{
    func_80050558();
    func_8004F86C(D_80096950);
    func_8004F558();
}

// 0x8008E070
s8 func_8008E070(int c)
{
    if ((u8)(c - 'a') < 26) {
        return c - ' ';
    }
    return c;
}

// 0x8008E098
void func_8008E098(void)
{
    Text_Draw(0xFF, 0x80, 0x64, D_80071E2C);
    func_8009196C();
    Text_Draw(0xFF, 0x80, 0x64, D_80071E2C);
    func_8009196C();
}

// 0x8008E0F8
void func_8008E0F8(int second)
{
    int mask = second ? 7 : 0x1F;
    int want0 = second ? 3 : 0xF;
    int want1 = 0;
    u16 old;

    if ((D_800963E4 & mask) == want0) {
        D_800963E0 &= 0xFFFE;
        old = D_800963E0;
        D_800963E0 = ((u16)D_800965E4->status(0) != 0) ? (old | 1) : old;
    }
    if ((D_800963E4 & mask) == want1) {
        D_800963E0 &= 0xFFFD;
        old = D_800963E0;
        D_800963E0 = ((u16)D_800965E4->status(1) != 0) ? (old | 2) : old;
    }
    D_800963E4++;
}

#define RD16(sym, off) (*(u16 *)((u8 *)(sym) + (off)))

// 0x8008E220
void func_8008E220(void)
{
    PolyFT4 *a = (PolyFT4 *)(D_80096990 - 8);       /* 0x80096988 */
    PolyFT4 *b = (PolyFT4 *)(D_80096990 + 0x28);    /* 0x800969B8 */

    D_800965C8 = RD16(D_80096E78, 0);
    D_800965CA = RD16(D_80096E78, 2);
    D_800965DC = RD16(D_80096EA8, 0);
    D_800965DE = RD16(D_80096EA8, 2);
    func_800960D4(D_800965BC);
    func_800960D4(D_800965D0);
    func_800960A0(0, 0);
    func_800960C4(0);
    func_80096350();
    D_80096DE8.col[0] = 100;
    D_80096DE8.col[1] = 130;
    D_80096DE8.col[2] = 200;
    D_80096DE8.f10 = 0;
    D_80096DE8.f00 = 0;
    D_80096DE8.f08 = 255;
    D_80096DE8.f0C = 255;
    D_80096DE8.f04 = 0;
    D_80096DE8.f14 = 0x10000;
    D_80096DE8.f20 = 1;
    D_80096DE8.f18 = 0xDFB38D2;
    D_80096DE8.x = RD16(D_80096E18, 0);
    D_80096DE8.y = RD16(D_80096E18, 2);
    func_80095BFC(&D_80096DE8);
    D_80096DE8.f14 = 0x10000;
    D_80096DE8.f18 = 0x87A23;
    D_80096DE8.x = RD16(D_80096E48, 0);
    D_80096DE8.y = RD16(D_80096E48, 2);
    DrawSync(0);
    func_80096350();
    func_80095BFC(&D_80096DE8);

    b->y2 = 239;
    a->y2 = 239;
    b->y3 = 239;
    a->y3 = 239;
    b->u1 = 255;
    a->u1 = 255;
    b->u2 = 0;
    a->u2 = 0;
    b->v2 = 255;
    a->v2 = 255;
    b->v1 = 0;
    a->v1 = 0;
    b->v3 = 255;
    a->v3 = 255;
    b->u3 = 255;
    a->u3 = 255;
    b->x1 = 319;
    a->x1 = 319;
    b->x3 = 319;
    a->x3 = 319;
    b->x0 = 0;
    a->x0 = 0;
    b->y0 = 0;
    a->y0 = 0;
    b->y1 = 0;
    a->y1 = 0;
    b->x2 = 0;
    a->x2 = 0;
    b->u0 = 0;
    a->u0 = 0;
    b->v0 = 0;
    a->v0 = 0;
    b->r = 128;
    a->r = 128;
    a->len = 9;
    b->len = 9;
    b->g = 128;
    a->g = 128;
    b->b = 128;
    a->b = 128;
    a->code = 0x2C;
    b->code = 0x2E;
    a->tpage = RD16(D_80096E18, 0x1A);
    a->clut = RD16(D_80096E78, 0x1C);
    b->tpage = RD16(D_80096E48, 0x16);
    b->clut = RD16(D_80096EA8, 0x1C);
}

// 0x8008E560
void func_8008E560(void)
{
    func_8004DB24((Rect *)D_80096E18);
    func_8004DB24((Rect *)D_80096E48);
    func_8004DB24((Rect *)D_80096E78);
    func_8004DB24((Rect *)D_80096EA8);
    func_8004E43C(D_80096E18, 0x100, 0x100);
    func_8004E43C(D_80096E48, 0x100, 0x100);
    func_8004E678(D_80096E78);
    func_8004E678(D_80096EA8);
    func_8008E220();
}

// 0x8008E610
void func_8008E610(void)
{
    func_8004E60C(D_80096E18);
    func_8004E60C(D_80096E48);
    func_8004E59C(D_80096E78);
    func_8004E59C(D_80096EA8);
}

// 0x8008E668
void func_8008E668(void)
{
    u16 v = func_8004F924();
    func_8004209C(D_80096608[(u16)(v % 6)]);
}

// 0x8008EBE8
int func_8008EBE8(void)
{
    return 0;
}
