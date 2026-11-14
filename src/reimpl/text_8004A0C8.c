/* cflags: -fno-inline -fno-ipa-pure-const -fno-strict-aliasing */
/* Unattributed code 0x8004A0C8-0x8004AA24 (segment text_8004A0C8): the "zoom" screen transition (the picture shrinks
 * towards the screen centre and four black bars close in around it) and the gradient background effect.
 * func_8004A720 / func_8004A734 (state getters) live in exe_small.c.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* ---- state of the transition ---- */
typedef void (*FxCallbackFn)(u32 a, u32 b);
extern FxCallbackFn D_80069F38;  /* run once when the transition is started, then cleared */
extern u32 D_80062B40, D_80062B44;   /* the arguments for it */
extern s32 D_80062B48;           /* zoom: 512 = picture at full size */
extern s32 D_80062B4C;           /* zoom direction: <0 shrinking, >0 growing */
extern s32 D_80062B50;           /* frames to wait before the transition starts to move */
extern u16 D_80069F3C;           /* non-zero while the transition runs */
extern u16 D_80069F3E;           /* 1 = started */

/* The texture the picture is read from (found by Texture_GetUnkOffset(6)): the UV corners are at +0x30. */
typedef struct TransTex {
    u8 pad00[0x30];
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u8 pad36[2];
    u8 u2, v2;
    u16 tpage;
    u8 u3, v3;
} TransTex;

/* Takes the next primitive of the given type from the primitive buffer. */
#define PRIM_TAKE(p, type)     do {         (p) = (type *)D_8006A098;         D_8006A098 += sizeof(type);         D_80069FC8++;     } while (0)

/* Hooks the primitive into the first slot of the ordering table at D_8006A08C (same as PsyQ addPrim). */
#define PRIM_LINK(p)     do {         u32 *ot_ = (u32 *)D_8006A08C;         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)

/* Draws a black rectangle from (x0, y0) to (x1, y1), both corners included. */
// 0x8004A0C8
void func_8004A0C8(int x0, int y0, int x1, int y1)
{
    PolyF4 *p;

    PRIM_TAKE(p, PolyF4);
    x1++;
    y1++;
    p->len = 5;
    p->r = 0;
    p->g = 0;
    p->b = 0;
    p->code = 0x28;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y0;
    p->x2 = x0;
    p->y2 = y1;
    p->x3 = x1;
    p->y3 = y1;
    PRIM_LINK(p);
}

/* One step of the zoom transition. The picture (two mirrored halves of a texture, semi-transparent) is drawn
 * around the screen centre, scaled by D_80062B48 / 512, and four black bars cover the rest of the screen. The
 * primitives go into the second ordering table of the buffer (index 7), the first one (index 4) is restored at the
 * end. The zoom changes faster the further it is from the start. Returns 1 when the transition has finished. */
// 0x8004A178
int func_8004A178(void)
{
    TransTex *tex;
    PolyFT4 *p;
    DrawBuf *buf;
    OtBuf *ot;
    int w, h, step;
    u32 half, tall;
    int left, top, bottom, centre;

    if (D_80069F3E == 1) {
        return 1;
    }

    func_80040170((u16)(D_80062B48 / 20));

    if (D_80062B50 > 0) {
        D_80062B50--;
        return 0;
    }

    buf = D_8006A0A0;
    ((OtBuf *)buf->slots[D_8006A094])->f0C = D_8006A098;
    ot = (OtBuf *)buf->slots[7];
    D_8006A098 = ot->f0C;
    D_8006A09C = ot->f10;
    D_8006A094 = 7;
    D_8006A08C = (u32)ot->ot;

    tex = Texture_GetUnkOffset(6);
    w = tex->u1 - tex->u0 + 1;
    h = tex->v2 - tex->v0 + 1;
    half = (u32)(w * D_80062B48) >> 9;       /* half the width on screen */
    tall = (u32)(h * D_80062B48) >> 9;       /* the height on screen */
    left = 0xA0 - half;
    top = 0x78 - ((u32)(h * D_80062B48) >> 10);
    centre = left + half + 1;

    /* left half */
    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex->u0;
    p->v0 = tex->v0;
    p->u1 = tex->u0 + w;
    p->v1 = tex->v0;
    p->u2 = tex->u0;
    p->v2 = tex->v0 + h;
    p->u3 = tex->u0 + w;
    p->v3 = tex->v0 + h;
    p->r = p->g = p->b = 0x80;
    p->x0 = left;
    p->y0 = top;
    p->x1 = centre;
    p->y1 = top;
    p->x2 = left;
    p->y2 = top + tall + 1;
    p->x3 = centre;
    p->y3 = top + tall + 1;
    p->clut = tex->clut;
    p->tpage = tex->tpage;
    SetPolyFT4(p);
    SetSemiTrans(p, 1);
    AddPrim((void *)D_8006A08C, p);

    /* right half: the texture mirrored */
    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex->u1;
    p->v0 = tex->v1;
    p->u1 = tex->u0;
    p->v1 = tex->v0;
    p->u2 = tex->u3;
    p->v2 = tex->v3;
    p->u3 = tex->u2;
    p->v3 = tex->v2;
    bottom = top + tall;
    p->r = p->g = p->b = 0x80;
    p->x0 = 0xA0;
    p->y0 = top;
    p->x1 = half + 0xA0;
    p->y1 = top;
    p->x2 = 0xA0;
    p->y2 = bottom;
    p->x3 = half + 0xA0;
    p->y3 = bottom;
    p->clut = tex->clut;
    p->tpage = tex->tpage;
    SetPolyFT4(p);
    SetSemiTrans(p, 1);
    AddPrim((void *)D_8006A08C, p);

    /* black bars around the picture */
    func_8004A0C8(0, 0, left, 0xF0);
    func_8004A0C8(half + 0xA0, 0, 0x140, 0xF0);
    func_8004A0C8(0, 0, 0x140, top);
    func_8004A0C8(0, bottom, 0x140, 0xF0);

    /* back to the first ordering table */
    buf = D_8006A0A0;
    ((OtBuf *)buf->slots[D_8006A094])->f0C = D_8006A098;
    ot = (OtBuf *)buf->slots[4];
    D_8006A098 = ot->f0C;
    D_8006A09C = ot->f10;
    D_8006A094 = 4;
    D_8006A08C = (u32)ot->ot;

    step = D_80062B48 / 30;
    if (step < 3) {
        step = 3;
    }
    if (step >= 0x47) {
        step = 0x46;
    }
    D_80062B48 += step * 4 * D_80062B4C;

    if (D_80062B4C < 0 && D_80062B48 <= 0) {
        D_80069F3C = 0;
        func_80040170(0);
        return 1;
    }
    if (D_80062B4C > 0 && D_80062B48 >= 0x7D1) {
        D_80069F3C = 0;
        func_80040170(0x64);
        return 1;
    }
    return 0;
}

/* Draws the full screen picture for one frame (a semi-transparent texture quad whose grey level is the zoom
 * value), then lowers the value. Returns 1 when it has reached zero. */
// 0x8004A66C
int func_8004A66C(void)
{
    Rect rect;
    u8 colour[3];
    PolyFT4 *prim = NULL;
    u8 *tex = Texture_GetUnkOffset(6);

    rect.x = 0;
    rect.y = 0;
    rect.w = 0x140;
    rect.h = 0xF0;
    colour[0] = colour[1] = colour[2] = (u8)D_80062B48;
    func_8002AE54((void **)&prim, &rect, tex + 0x3E0, colour, 0);
    if (prim != NULL) {
        prim->code |= 2;                 /* semi-transparent */
    }

    D_80062B48 -= 0x32;
    if (D_80062B48 <= 0) {
        D_80069F3C = 0;
        return 1;
    }
    return 0;
}

/* Starts the transition: runs the pending callback (once) and marks it started. */
// 0x8004A740
void func_8004A740(void)
{
    if (D_80069F38 != NULL) {
        D_80069F38(D_80062B40, D_80062B44);
        D_80069F38 = NULL;
    }
    D_80069F3E = 1;
}

/* Gradient background effect: while the level allows it (bit 1 of its flags) the four phases of the effect's
 * noise table advance and a full-screen gradient is drawn from the wave table, one colour per corner. Returns
 * 2 when the level does not allow the effect (and clears its flag), otherwise 0 (also when func_800B1D18 says to
 * skip this frame, then nothing is drawn). */
// 0x8004A784
int func_8004A784(ScreenFx *fx)
{
    LevelInfo *level = (LevelInfo *)D_800D26F8[0]->field38;
    u32 *n = fx->noise;
    Rect rect;
    u8 colours[16];

    if (!(level->f58 & 2)) {
        D_80069F40 &= 0xFFFE;
        return 2;
    }
    if (func_800B1D18() != 0) {
        return 0;
    }

    rect.x = 0;
    rect.y = 0;
    rect.w = 0x140;
    rect.h = 0xF0;

    n[0] = (n[0] + 0x21) & 0xFFF;
    n[1] = (n[1] + 0x37) & 0xFFF;
    n[2] = (n[2] + 0x15) & 0xFFF;
    n[3] = (n[3] + 0x25) & 0xFFF;

    colours[0] = 0;
    colours[1] = D_80062C50[n[0] & 0xFFF] / 256 + 0x1C;
    colours[2] = D_80062C50[(n[2] + 0x400) & 0xFFF] / 128 + 0x30;
    colours[4] = 0;
    colours[5] = D_80062C50[(n[1] + 0x400) & 0xFFF] / 256 + 0x1A;
    colours[6] = D_80062C50[n[3] & 0xFFF] / 128 + 0x30;
    colours[8] = 0;
    colours[9] = D_80062C50[n[2] & 0xFFF] / 256 + 0x1C;
    colours[10] = D_80062C50[(n[0] + 0x400) & 0xFFF] / 128 + 0x30;
    colours[12] = 0;
    colours[13] = D_80062C50[(n[3] + 0x400) & 0xFFF] / 256 + 0x1A;
    colours[14] = D_80062C50[n[1] & 0xFFF] / 128 + 0x30;
    func_8002B8A8(&rect, colours, 0x800);
    return 0;
}
