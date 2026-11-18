/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-jump-tables */
/* Unattributed code 0x8002A160-0x8002BB18 (segment text_8002A160): sprite / quad primitive builders (flat, textured,
 * gouraud), the ground shadow effects and the memory card event setup.
 * Reimplementation (behaviour-equivalent, not byte-matching). DrawPerspectiveSprite (the perspective sprite, inline GTE
 * macros) is written but UNVERIFIED: difftest cannot run COP2 code. */
#include "game.h"

extern u8 DefaultSpriteColour[];          /* default colour of DrawTexturedSpriteDefaultColour */
extern u32 CardHwEvent0, CardHwEvent1, CardHwEvent2, CardHwEvent3, CardSwEvent0, CardSwEvent1, CardSwEvent2, CardSwEvent3;

/* Hooks the primitive into the ordering table entry `ot` (same as PsyQ addPrim). */
#define PRIM_LINK_AT(p, ot)      do {         u32 *ot_ = (u32 *)(ot);         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)

/* Copies the four corners' u/v + clut + tpage of a texture rectangle into a textured quad (the pad halfwords are 0). */
#define FT4_TEX(p, t)      do {         (p)->u0 = (t)->u0; (p)->v0 = (t)->v0; (p)->clut = (t)->clut;         (p)->u1 = (t)->u1; (p)->v1 = (t)->v1; (p)->tpage = (t)->tpage;         (p)->u2 = (t)->u2; (p)->v2 = (t)->v2; (p)->pad1E = 0;         (p)->u3 = (t)->u3; (p)->v3 = (t)->v3; (p)->pad26 = 0;     } while (0)

#define FT4_RGB(p, c)      do {         (p)->r = (c)[0]; (p)->g = (c)[1]; (p)->b = (c)[2];     } while (0)

/* Draws a textured sprite quad at (x, y), sized by the texture rectangle; `now` != 0 draws it at once instead of
 * queueing it (and does not keep it in the primitive pool). Returns 0. */
// 0x8002AB0C
int DrawTexturedSprite(int x, int y, const TexRect *t, const u8 *rgb, u16 now)
{
    PolyFT4 *p = (PolyFT4 *)PrimitiveBufferCursor;
    u32 w, h;

    if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
        if (now == 0) {
            PrimitiveBufferCursor += 0x28;
            PrimitiveCount++;
        }
        w = (u8)(t->u1 - t->u0);
        h = (u8)(t->v2 - t->v0);
        FT4_TEX(p, t);
        p->x0 = x;
        p->y0 = y;
        p->x1 = x + w;
        p->y1 = y;
        p->x2 = x;
        p->y2 = y + h;
        p->x3 = x + w;
        p->y3 = y + h;
        FT4_RGB(p, rgb);
        p->len = 9;
        p->code = 0x2C;
        if (now != 0) {
            DrawPrim(p);
            DrawSync(0);
        } else {
            PRIM_LINK(p);
        }
    }
    return 0;
}

// 0x8002AC6C
s16 DrawTexturedSpriteFlagged(int x, int y, const TexRect *t, const u8 *rgb)
{
    return DrawTexturedSprite((s16)x, (s16)y, t, rgb, 1);
}

// 0x8002ACA4
s16 DrawTexturedSpritePlain(int x, int y, const TexRect *t, const u8 *rgb)
{
    return DrawTexturedSprite((s16)x, (s16)y, t, rgb, 0);
}

// 0x8002ACD8
s16 DrawTexturedSpriteDefaultColour(int x, int y, const TexRect *t)
{
    return DrawTexturedSprite((s16)x, (s16)y, t, DefaultSpriteColour, 0);
}

/* Queues a textured sprite quad (size = texture rectangle + 1) at (x, y) with the colour `rgb`; the primitive's
 * address goes to *out (0 when the pool is full). Returns `out`. */
// 0x8002AD14
void **QueueSpriteQuad(void **out, int x, int y, const TexRect *t, const u8 *rgb)
{
    PolyFT4 *p = NULL;
    u32 w, h;

    if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
        p = (PolyFT4 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x28;
        PrimitiveCount++;
        w = (u8)(t->u1 - t->u0 + 1);
        h = (u8)(t->v2 - t->v0 + 1);
        FT4_TEX(p, t);
        p->x0 = x;
        p->y0 = y;
        p->x1 = x + w;
        p->y1 = y;
        p->x2 = x;
        p->y2 = y + h;
        p->x3 = x + w;
        p->y3 = y + h;
        FT4_RGB(p, rgb);
        p->len = 9;
        p->code = 0x2C;
        PRIM_LINK(p);
    }
    *out = p;
    return out;
}

/* Queues a textured quad over the rectangle `r` with the flip flags (bit 0 rotates the texture corners, 0x4000 flips
 * horizontally, 0x2000 vertically, 0x800 makes it semi-transparent). Returns `out`. */
// 0x8002AE54
void QueueTexturedQuad(void **out, Rect *r, void *tex, const u8 *rgb, u32 flags)
{
    PolyFT4 *p = NULL;
    const TexRect *t = (const TexRect *)tex;
    u8 a, b, c, d, e, f, g, h;

    if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
        p = (PolyFT4 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x28;
        p->u0 = t->u0; p->v0 = t->v0; p->clut = t->clut;
        p->u1 = t->u1; p->v1 = t->v1; p->tpage = t->tpage;
        p->u2 = t->u2; p->v2 = t->v2; p->pad1E = 0;
        p->u3 = t->u3; p->v3 = t->v3; p->pad26 = 0;
        p->x0 = r->x;
        p->y0 = r->y;
        p->x1 = r->x + r->w;
        p->y1 = r->y;
        p->x2 = r->x;
        p->y2 = r->y + r->h;
        p->x3 = r->x + r->w;
        p->y3 = r->y + r->h;
        PrimitiveCount++;
        FT4_RGB(p, rgb);
        if (flags & 1) {
            a = p->u1; b = p->u3; c = p->u2; d = p->u0;
            e = p->v1; f = p->v3; g = p->v2; h = p->v0;
            p->u0 = a; p->u1 = b; p->u3 = c; p->u2 = d;
            p->v0 = e; p->v1 = f; p->v3 = g; p->v2 = h;
        }
        if (flags & 0x4000) {
            a = p->u0; b = p->u1; c = p->u2; d = p->u3;
            e = p->v0; f = p->v1; g = p->v2; h = p->v3;
            p->u1 = a; p->u0 = b; p->u3 = c; p->u2 = d;
            p->v1 = e; p->v0 = f; p->v3 = g; p->v2 = h;
        }
        if (flags & 0x2000) {
            a = p->v0; b = p->v2;
            p->v1 = b; p->v0 = b; p->v2 = a; p->v3 = a;
        }
        p->len = 9;
        p->code = 0x2C;
        if (flags & 0x800) {
            p->code = 0x2E;
        }
        PRIM_LINK(p);
    }
    *out = p;
}

/* Queues a sprite (SPRT, size from the texture rectangle) at (x, y) followed by a texture page change primitive.
 * Returns `out` (the sprite's address goes to *out). */
// 0x8002B0A0
void **QueueSpriteWithPageChange(void **out, int x, int y, const TexRect *t, const u8 *rgb)
{
    u8 *p = NULL;
    u8 *m;

    if (PrimitiveBufferCursor + 0x9C < PrimitiveBufferEnd) {
        p = (u8 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x14;
        PrimitiveCount++;
        *(s16 *)(p + 0x8) = x;
        *(s16 *)(p + 0xA) = y;
        *(s16 *)(p + 0x10) = (u8)(t->u1 - t->u0);
        *(s16 *)(p + 0x12) = (u8)(t->v2 - t->v0);
        p[0xC] = t->u0;
        p[0xD] = t->v0;
        *(u16 *)(p + 0xE) = t->clut;
        p[4] = rgb[0];
        p[5] = rgb[1];
        p[6] = rgb[2];
        p[3] = 4;
        p[7] = 0x64;
        PRIM_LINK(p);
        m = (u8 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 8;
        PrimitiveCount++;
        SetDrawTPage(m, 1, 1, t->tpage);
        PRIM_LINK(m);
    }
    *out = p;
    return out;
}

/* Queues a flat coloured quad over the rectangle `r` (code 0x2A, semi-transparent, when flags has 0x800). Returns `out`. */
// 0x8002B258
void **QueueFlatQuad(void **out, const Rect *r, const u8 *rgb, u32 flags)
{
    PolyF4 *p = NULL;

    if (PrimitiveBufferCursor + 0x98 < PrimitiveBufferEnd) {
        p = (PolyF4 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x18;
        p->x0 = r->x;
        p->y0 = r->y;
        p->x1 = r->x + r->w;
        p->y1 = r->y;
        p->x2 = r->x;
        p->y2 = r->y + r->h;
        p->x3 = r->x + r->w;
        p->y3 = r->y + r->h;
        PrimitiveCount++;
        p->r = rgb[0];
        p->g = rgb[1];
        p->b = rgb[2];
        p->len = 5;
        p->code = 0x28;
        if (flags & 0x800) {
            p->code = 0x2A;
        }
        PRIM_LINK(p);
    }
    *out = p;
    return out;
}

/* Queues a textured quad at (x, y) whose size comes from the texture rectangle; `flags` 0x4000 / 0x2000 flip it
 * horizontally / vertically, 0x800 makes it semi-transparent. Returns `out`. */
// 0x8002B3A4
void **QueueTexturedQuadAt(void **out, int x, int y, const TexRect *t, const u8 *rgb, u32 flags)
{
    PolyFT4 *p = NULL;
    int w, h;
    u8 a;

    if (PrimitiveBufferCursor + 0x98 < PrimitiveBufferEnd) {
        p = (PolyFT4 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x28;
        PrimitiveCount++;
        w = t->u1 - t->u0;
        h = t->v2 - t->v0;
        p->u0 = t->u0;
        p->v0 = t->v0;
        p->u1 = t->u0 + w;
        p->v1 = t->v0;
        p->u2 = t->u0;
        p->v2 = t->v0 + h;
        p->u3 = t->u0 + w;
        p->v3 = t->v0 + h;
        p->clut = t->clut;
        p->x0 = x;
        p->y0 = y;
        p->x1 = x + (u8)w;
        p->y1 = y;
        p->x2 = x;
        p->y2 = y + (u8)h;
        p->x3 = x + (u8)w;
        p->y3 = y + (u8)h;
        p->tpage = t->tpage;
        FT4_RGB(p, rgb);
        if (flags & 0x4000) {
            a = p->u0;
            p->u2 = p->u1;
            p->u0 = p->u1;
            p->u1 = a;
            p->u3 = a;
        }
        if (flags & 0x2000) {
            a = p->v0;
            p->v1 = p->v2;
            p->v0 = p->v2;
            p->v2 = a;
            p->v3 = a;
        }
        p->len = 9;
        p->code = 0x2C;
        if (flags & 0x800) {
            p->code = 0x2E;
        }
        PRIM_LINK(p);
    }
    *out = p;
    return out;
}

/* Queues a textured quad at (x, y), as wide as the texture rectangle times `scale` / ONE (+ 2) and as high as it,
 * brightness `shade` for all three colours; goes into the last ordering table entry (drawn first). No room check. */
// 0x8002B598
void QueueScaledTexturedQuad(int x, int y, const TexRect *t, u32 shade, int scale)
{
    PolyFT4 *p = (PolyFT4 *)PrimitiveBufferCursor;
    int w, h;

    PrimitiveBufferCursor += 0x28;
    PrimitiveCount++;
    w = t->u3 - t->u0;
    h = t->v3 - t->v0;
    p->x0 = x;
    p->y0 = y;
    p->y1 = y;
    p->x2 = x;
    p->y2 = y + h;
    p->y3 = y + h;
    p->x1 = x + 2 + ((w * (s16)scale) >> 12);
    p->x3 = x + 2 + ((w * (s16)scale) >> 12);
    p->u0 = t->u0;
    p->v0 = t->v0;
    p->u1 = t->u0 + w;
    p->v1 = t->v0;
    p->u2 = t->u0;
    p->v2 = t->v0 + h;
    p->u3 = t->u0 + w;
    p->v3 = t->v0 + h;
    p->r = shade;
    p->g = shade;
    p->b = shade;
    p->tpage = t->tpage;
    p->len = 9;
    p->code = 0x2C;
    p->clut = t->clut;
    PRIM_LINK_AT(p, (u32 *)CurrentOrderingTable + 0x3FF);
}

/* Queues a gouraud quad over the rectangle `r`, corner colours from the four colour words at `rgb`; goes into the
 * last ordering table entry. */
// 0x8002B6FC
void QueueGouraudQuadColours(const Rect *r, const u8 *rgb)
{
    PolyG4 *p;

    if (PrimitiveBufferCursor + 0xA4 < PrimitiveBufferEnd) {
        p = (PolyG4 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x24;
        p->x0 = r->x;
        p->y0 = r->y;
        p->x1 = r->x + r->w;
        p->y1 = r->y;
        p->x2 = r->x;
        p->y2 = r->y + r->h;
        p->x3 = r->x + r->w;
        p->y3 = r->y + r->h;
        PrimitiveCount++;
        p->r0 = rgb[0];
        p->g0 = rgb[1];
        p->b0 = rgb[2];
        p->r1 = rgb[4];
        p->g1 = rgb[5];
        p->b1 = rgb[6];
        p->r2 = rgb[8];
        p->g2 = rgb[9];
        p->b2 = rgb[10];
        p->r3 = rgb[12];
        p->g3 = rgb[13];
        p->b3 = rgb[14];
        SetPolyG4(p);
        PRIM_LINK_AT(p, (u32 *)CurrentOrderingTable + 0x3FF);
    }
}

/* Queues a gouraud quad over `r`; with 0x800 in `flags` it is semi-transparent (code | 2, followed by a texture
 * page change primitive). */
// 0x8002B8A8
void QueueGouraudQuad(Rect *r, const u8 *rgb, int flags)
{
    PolyG4 *p = NULL;
    u8 *slot;
    u8 *m;

    if (PrimitiveBufferCursor + 0xAC < PrimitiveBufferEnd) {
        p = (PolyG4 *)PrimitiveBufferCursor;
        PrimitiveBufferCursor += 0x24;
        p->x0 = r->x;
        p->y0 = r->y;
        p->x1 = r->x + r->w;
        p->y1 = r->y;
        p->x2 = r->x;
        p->y2 = r->y + r->h;
        p->x3 = r->x + r->w;
        p->y3 = r->y + r->h;
        PrimitiveCount++;
        p->r0 = rgb[0];
        p->g0 = rgb[1];
        p->b0 = rgb[2];
        p->r1 = rgb[4];
        p->g1 = rgb[5];
        p->b1 = rgb[6];
        p->r2 = rgb[8];
        p->g2 = rgb[9];
        p->b2 = rgb[10];
        p->r3 = rgb[12];
        p->g3 = rgb[13];
        p->b3 = rgb[14];
        SetPolyG4(p);
        PRIM_LINK(p);
        if (flags & 0x800) {
            p->code |= 2;
            slot = (u8 *)GetTextureOffset(6);
            m = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor += 8;
            PrimitiveCount++;
            SetDrawTPage(m, 1, 1, *(u16 *)(slot + 6));
            PRIM_LINK(m);
        }
    }
}

/* Opens the eight memory card events (software and hardware, four conditions each), starts the card BIOS and
 * enables them. */
// 0x8002BB18
void OpenMemoryCardEvents(void)
{
    EnterCriticalSection();
    CardHwEvent0 = OpenEvent(0xF4000001, 4, 0x2000, NULL);
    CardHwEvent1 = OpenEvent(0xF4000001, 0x8000, 0x2000, NULL);
    CardHwEvent2 = OpenEvent(0xF4000001, 0x100, 0x2000, NULL);
    CardHwEvent3 = OpenEvent(0xF4000001, 0x2000, 0x2000, NULL);
    CardSwEvent0 = OpenEvent(0xF0000011, 4, 0x2000, NULL);
    CardSwEvent1 = OpenEvent(0xF0000011, 0x8000, 0x2000, NULL);
    CardSwEvent2 = OpenEvent(0xF0000011, 0x100, 0x2000, NULL);
    CardSwEvent3 = OpenEvent(0xF0000011, 0x2000, 0x2000, NULL);
    InitCARD(1);
    StartCARD();
    _bu_init();
    ExitCriticalSection();
    EnableEvent(CardHwEvent0);
    EnableEvent(CardHwEvent1);
    EnableEvent(CardHwEvent2);
    EnableEvent(CardHwEvent3);
    EnableEvent(CardSwEvent0);
    EnableEvent(CardSwEvent1);
    EnableEvent(CardSwEvent2);
    EnableEvent(CardSwEvent3);
}

/* Draws a shadow quad under the object `o` (ground height from GetMessageVerticalOffset): the effect DrawPerspectiveSprite with the
 * size from the surface type, unless the terrain type at the object is one of the ones without shadow. */
// 0x8002A4A8
void DrawObjectShadow(u8 *o, u32 *shape)
{
    u8 *scene = (u8 *)shape;
    u32 kind;
    u8 *slot;
    int height;
    s16 angles[3];
    s32 pos[3];
    u8 rgb[3];
    void *prim;
    int hw;
    u32 m, c;
    u8 *rec;

    if (*(u32 *)(o + 0x30) == 0 || *(u32 *)(o + 0x2C) == 0) {
        return;
    }
    kind = (u8)GetObjectTableByteForMessage((const u8 *)*(u32 *)(o + 0x30), *(s32 *)o, *(s32 *)(o + 8));
    if (kind == 0x86 || kind == 0x2A || kind == 0x0A || kind == 0x11 || kind == 0x51 || kind == 0x4A || kind == 0x6A ||
        kind == 0xAA || kind == 0x8C || kind == 0x8A || kind == 0x91 || kind == 0xD1 || kind == 0xCA || kind == 0xEA) {
        return;
    }
    height = GetMessageVerticalOffset((const u8 *)*(u32 *)(o + 0x30), *(s32 *)o, *(s32 *)(o + 8));
    slot = (u8 *)GetTextureOffset(6);
    angles[0] = 0x400;
    angles[1] = 0;
    angles[2] = (0x1000 - *(u16 *)(o + 0x12)) & 0xFFF;
    pos[0] = (*(s32 *)(scene + 0x1118) + *(s32 *)(scene + 0x1128)) / 2;
    pos[1] = height;
    pos[2] = (*(s32 *)(scene + 0x1120) + *(s32 *)(scene + 0x1130)) / 2;
    hw = 0x100 - ((*(u32 *)(o + 4) - height) >> 3);
    if ((s16)hw < 0x10) {
        hw = 0x10;
    }
    rec = (u8 *)*(u32 *)(o + 0x2C) + (*(u8 *)(*(u32 *)(o + 0x30) + 6) * 4 + 0xC);
    m = rec[0];
    c = rec[1];
    if (m < c) {
        m = c;
    }
    c = rec[2];
    if (m < c) {
        m = c;
    }
    rgb[0] = (m >> 2) + 0x20;
    rgb[1] = (m >> 2) + 0x20;
    rgb[2] = (m >> 2) + 0x20;
    prim = NULL;
    DrawPerspectiveSprite(&prim, (const s32 *)pos, rgb, slot + 0x160, (s16)hw, (s16)hw, NULL, angles);
    if (prim != NULL) {
        *(u16 *)((u8 *)prim + 0x16) = *(u16 *)(slot + 0x16A);
    }
}

/* Draws a semi-transparent shadow of size `size` under the object `o` at the position `pos` (x and z). */
// 0x8002A704
void DrawShadowQuad(u8 *o, const s32 *pos, u32 size, const u8 *rgb)
{
    int height;
    u8 *slot;
    s16 angles[3];
    s32 p[3];
    void *prim;

    if (*(u32 *)(o + 0x30) == 0 || *(u32 *)(o + 0x2C) == 0) {
        return;
    }
    height = GetMessageVerticalOffset((const u8 *)*(u32 *)(o + 0x30), *(s32 *)o, *(s32 *)(o + 8));
    slot = (u8 *)GetTextureOffset(6);
    angles[0] = 0x400;
    angles[1] = 0;
    angles[2] = (0x1000 - *(u16 *)(o + 0x12)) & 0xFFF;
    p[0] = pos[0];
    p[1] = height + 0xC;
    p[2] = pos[2];
    prim = NULL;
    DrawPerspectiveSprite(&prim, (const s32 *)p, rgb, slot + 0x160, (s16)size, (s16)size, NULL, angles);
    if (prim != NULL) {
        SetSemiTrans(prim, 1);
        *(u16 *)((u8 *)prim + 0x16) = *(u16 *)(slot + 0x16A);
    }
}

extern u32 RenderCameraPosition[], RenderCameraPositionY[], RenderCameraPositionZ[];     /* camera position */
extern s16 SpriteCorners[];                                 /* four SVECTORs (8 bytes each): the corners of the sprite */
void MulRotMatrix(Matrix *m);
s32 RotTransPers4(s16 *v0, s16 *v1, s16 *v2, s16 *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void DpqColor(const u8 *v, s32 p, u8 *out);

/* PsyQ gte_SetRotMatrix(m): loads the rotation matrix (five words at m) into the GTE control registers 0..4. */
#define GTE_SET_ROT(m)      __asm__ volatile("lw $12, 0(%0)\n\tlw $13, 4(%0)\n\tctc2 $12, $0\n\tctc2 $13, $1\n\t"                          "lw $12, 8(%0)\n\tlw $13, 12(%0)\n\tlw $14, 16(%0)\n\tctc2 $12, $2\n\tctc2 $13, $3\n\tctc2 $14, $4"                          : : "r"(m) : "$12", "$13", "$14", "memory")

/* UNVERIFIED: not verified by difftest (Unicorn has no COP2, so the GTE macros cannot run there); written from the asm.
 * Builds a camera-facing textured quad of half size (w, h) at the world position `pos` (the sprite for shadows and
 * the like): the position relative to the camera (further than 0x4000 in x or z: nothing), the corners of
 * SpriteCorners (+-w, +-h) are rotated by `mat` (the default camera matrix DefaultCameraMatrix when 0) combined with the
 * rotation from the angles `ang`, shifted to the position and projected (RotTransPers4); the quad is queued in the
 * ordering table by depth / 8 (depth - 0x40 unless pos[3] is 0xF0F0F0F0; nothing nearer than 0x65), its colour is
 * `rgb` depth cued (DpqColor), code 0x2E. The primitive's address (or 0) goes to *out, which is returned. */
// 0x8002A160
void *DrawPerspectiveSprite(void **out, const s32 *pos, const u8 *rgb, const u8 *tex, int w, int h, const u8 *mat, const s16 *ang)
{
    PolyFT4 *p = NULL;
    const TexRect *t = (const TexRect *)tex;
    Vec3 in, off;
    Matrix m;
    s32 prio, flag;
    s32 depth;
    s32 dx, dz;
    u32 *ot;

    dx = pos[0] - RenderCameraPosition[0];
    in.x = dx;
    if ((dx < 0 ? -dx : dx) <= 0x4000) {
        dz = pos[2] - RenderCameraPositionZ[0];
        in.z = dz;
        if ((dz < 0 ? -dz : dz) <= 0x4000) {
            in.y = pos[1] - RenderCameraPositionY[0];
            if (mat == NULL) {
                mat = DefaultCameraMatrix;
            }
            if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
                PushMatrix();
                ApplyMatrixLV(DefaultCameraMatrix, &in, &off);
                if (off.z > 0) {
                    SpriteCorners[0] = -(u16)w;
                    SpriteCorners[8] = -(u16)w;
                    SpriteCorners[4] = (u16)w;
                    SpriteCorners[12] = (u16)w;
                    SpriteCorners[1] = -(u16)h;
                    SpriteCorners[5] = -(u16)h;
                    SpriteCorners[9] = (u16)h;
                    SpriteCorners[13] = (u16)h;
                    GTE_SET_ROT(mat);
                    BuildRotationMatrix(ang, &m);
                    MulRotMatrix(&m);
                    GTE_SET_ROT(&m);
                    TransMatrix(&m, &off);
                    SetTransMatrix(&m);
                    p = (PolyFT4 *)PrimitiveBufferCursor;
                    PrimitiveCount++;
                    PrimitiveBufferCursor += 0x28;
                    depth = RotTransPers4(&SpriteCorners[0], &SpriteCorners[4], &SpriteCorners[12], &SpriteCorners[8],
                                          (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x3, (s32 *)&p->x2, &prio, &flag);
                    if (depth > 0x64) {
                        if (pos[3] != (s32)0xF0F0F0F0) {
                            depth -= 0x40;
                        }
                        p->u0 = t->u0; p->v0 = t->v0; p->clut = t->clut;
                        p->u1 = t->u1; p->v1 = t->v1; p->tpage = t->tpage;
                        p->u2 = t->u2; p->v2 = t->v2; p->pad1E = 0;
                        p->u3 = t->u3; p->v3 = t->v3; p->pad26 = 0;
                        DpqColor(rgb, prio, (u8 *)p + 4);
                        p->len = 9;
                        p->code = 0x2E;
                        ot = (u32 *)CurrentOrderingTable + depth / 8;
                        PRIM_LINK_AT(p, ot);
                    }
                }
                PopMatrix();
            }
        }
    }
    *out = p;
    return out;
}

extern u8 ViewMatrix[];                                  /* the matrix the sprite's rotation is multiplied into */

/* UNVERIFIED: not verified by difftest (Unicorn has no COP2, so RotTransPers4 and the rotation set-up cannot run there);
 * written from the asm.
 * Queues a textured quad that is the texture rectangle `tex` scaled by `scale` / ONE (centred on the origin), rotated by
 * the angles `ang` and moved by (0, 0, z), projected by RotTransPers4 (code 0x2C, colour `rgb`, linked at the first slot
 * of the ordering table). The primitive's address (or 0 when the pool is full) goes to *out, which is returned. */
// 0x8002A81C
void *DrawRotatedTexturedQuad(void **out, const s16 *ang, const u8 *rgb, const u8 *tex, int scale, int z)
{
    PolyFT4 *p = NULL;
    const TexRect *t = (const TexRect *)tex;
    Matrix m;
    s32 trans[3];
    s32 prio, flag;
    int hw, hh;

    if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
        trans[0] = 0;
        trans[1] = 0;
        trans[2] = (s16)z;
        hw = ((int)tex[4] - (int)tex[0]) * (s16)scale / ONE;
        hh = ((int)tex[9] - (int)tex[1]) * (s16)scale / ONE;
        PushMatrix();
        BuildRotationMatrix(ang, &m);
        SpriteCorners[0] = -hw;
        SpriteCorners[8] = -hw;
        SpriteCorners[4] = hw;
        SpriteCorners[12] = hw;
        SpriteCorners[1] = -hh;
        SpriteCorners[5] = -hh;
        SpriteCorners[9] = hh;
        SpriteCorners[13] = hh;
        SpriteCorners[2] = 0;
        SpriteCorners[6] = 0;
        SpriteCorners[10] = 0;
        SpriteCorners[14] = 0;
        MulMatrix2(ViewMatrix, &m);
        GTE_SET_ROT(&m);
        TransMatrix(&m, trans);
        SetTransMatrix(&m);
        p = (PolyFT4 *)PrimitiveBufferCursor;
        PrimitiveCount++;
        PrimitiveBufferCursor += 0x28;
        RotTransPers4(&SpriteCorners[0], &SpriteCorners[4], &SpriteCorners[12], &SpriteCorners[8],
                      (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x3, (s32 *)&p->x2, &prio, &flag);
        FT4_RGB(p, rgb);
        FT4_TEX(p, t);
        p->len = 9;
        p->code = 0x2C;
        PRIM_LINK(p);
        PopMatrix();
        SpriteCorners[2] = 0;
        SpriteCorners[6] = 0;
        SpriteCorners[10] = 0;
        SpriteCorners[14] = 0;
    }
    *out = p;
    return out;
}
