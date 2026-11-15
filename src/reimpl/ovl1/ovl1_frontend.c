/* source/overlay1/frontend.c (OVERLAY1.OVL): the front end (menus), reimplementation.
 * Functions are in ascending address order; the block text_8008E010 (0x8008E010-0x8008E610) is the head of the file. */
/* cflags: -fno-inline -fno-ipa-pure-const */
#include "ovl1.h"

// 0x8008E010
/* Remember the current heap mark (func_8004F854) in D_80096950 so the front end can release everything it allocates later. */
void func_8008E010(void)
{
    D_80096950 = func_8004F854();
}

// 0x8008E038
/* Release the front end's allocations: drop back to the heap mark saved by func_8008E010. */
void func_8008E038(void)
{
    func_80050558();
    func_8004F86C(D_80096950);
    func_8004F558();
}

// 0x8008E070
/* Convert a lower case ASCII letter to upper case (other characters unchanged). */
s8 func_8008E070(int c)
{
    if ((u8)(c - 'a') < 26) {
        return c - ' ';
    }
    return c;
}

// 0x8008E098
/* Draw the same centred text twice (title screen text, once per display buffer) and run func_8009196C after each. */
void func_8008E098(void)
{
    Text_Draw(0xFF, 0x80, 0x64, D_80071E2C);
    func_8009196C();
    Text_Draw(0xFF, 0x80, 0x64, D_80071E2C);
    func_8009196C();
}

// 0x8008E0F8
/* Poll the two controller / memory card ports (selected by the frame counter D_800963E4) and update the presence bits of D_800963E0 (bit 0 = port 0, bit 1 = port 1). */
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
/* Set up the front end backdrop: copy the sprite positions, fill the two background blits (D_80096DE8 request) and build the two full screen POLY_FT4 quads (320 x 240) at D_80096988 / D_800969B8. */
void func_8008E220(void)
{
    PolyFT4 *a = (PolyFT4 *)(D_80096990 - 8);       /* 0x80096988 */
    PolyFT4 *b = (PolyFT4 *)(D_80096990 + 0x28);    /* 0x800969B8 */

    D_800965C8 = RD16(D_80096E78, 0);
    D_800965CA = RD16(D_80096E78, 2);
    D_800965DC = RD16(D_80096EA8, 0);
    D_800965DE = RD16(D_80096EA8, 2);
    func_800960D4((Ovl1Grad *)D_800965BC);
    func_800960D4((Ovl1Grad *)D_800965D0);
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
/* Allocate and upload the four front end VRAM images (D_80096E18 / E48 / E78 / EA8), then build the backdrop (func_8008E220). */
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
/* Unload the four front end VRAM images (the two framebuffer ones and the two texture ones). */
void func_8008E610(void)
{
    func_8004E60C(D_80096E18);
    func_8004E60C(D_80096E48);
    func_8004E59C(D_80096E78);
    func_8004E59C(D_80096EA8);
}

// 0x8008E668
/* Start a random one of six front end sound effects / songs (D_80096608 table). */
void func_8008E668(void)
{
    u16 v = func_8004F924();
    func_8004209C(D_80096608[(u16)(v % 6)]);
}

// 0x8008E6CC
/* Front end initialisation: apply a pending saved selection (D_80069D84 -> D_80096EE4 and func_80044484), reset the item order, remember
 * the heap mark, check that 0x20 bytes of VRAM bookkeeping can be allocated, reset the palette cache, start the front end music
 * (SFX_Setup), load the main assets (file 0x30 / texture sets 7, 8, 6, 1 with their model files), upload the font textures, build the
 * backdrop, load the memory card / pad device table (func_8002DDAC at 0x80017000) and call its init function, and finally start the
 * entry animation (D_80096ED0 = 1) and a random sound (func_8008E668). */
void func_8008E6CC(void)
{
    int saved = D_80069D84;
    u8 *tex;

    if (saved != -1) {
        D_80096EE4 = saved;
        func_80044484((u16)saved);
        D_80069D84 = -1;
    }
    func_80093B68();
    D_800974B0 = func_8004F854();
    if ((u16)func_8004D9F4(0x20) == 0) {
        CORE_FAIL(D_8008CE88, 0x734);
    }
    D_80096464 = 0;
    func_8002D7B0();
    func_80041A7C();
    SFX_Setup(1, D_8008CEA4, 3);
    func_80040130(0x1000);
    D_8006A070 = 3;
    D_800974C2 = func_8003ABC4();
    D_80096EE8 = func_8002C59C();
    if (Asset_Frontend_Load(0x30, &D_80061CB0[1], 0x45) != 0) {
        CORE_FAIL(D_8008CE88, 0x74A);
    }
    func_8003C23C(7, 0x1F4, (TexRecord *)D_80096614);
    func_8008EA78(&D_80061CB0[0], D_8008CEAC, D_8008CEB4);
    tex = (u8 *)Texture_GetUnkOffset(7);
    func_8003D6AC(0, tex, 0, 0x21);
    func_8003D6AC(1, tex + 0xD60, 0, 0x21);
    func_8003D724((u32)D_8002ACA4);
    func_8008E098();
    func_8003D780(0);
    func_8003C23C(8, 0x200, (TexRecord *)D_80096634);
    func_8003C23C(6, 0x100, (TexRecord *)D_80096674);
    func_8003C23C(1, 0x100, (TexRecord *)D_80096694);
    func_8008EA78(&D_80061CB0[1], D_8008CEBC, D_8008CEBC);
    Models_Setup(1, D_8008CEC4);
    func_8008E560();
    D_800965E4 = (DevOps *)func_8002DDAC((AssetEntry *)D_80062340, 0x80017000);
    D_800965E4->init();
    func_800433EC(D_8008DF20);
    func_80044470();
    D_80096ED0 = 1;
    D_80096ED2 = 0;
    D_80069D82 = 0;
    func_8008E668();
}

// 0x8008EBE8
/* Stub that always returns 0 (a disabled debug hook). */
int func_8008EBE8(void)
{
    return 0;
}
