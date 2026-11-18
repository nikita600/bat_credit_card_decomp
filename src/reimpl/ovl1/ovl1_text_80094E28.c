/* OVERLAY1.OVL 0x80094E28-0x80095F..: grid / random helpers of the front end (plasma effect data). */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns */
#include "ovl1.h"

// 0x80094E28
/* Credits scroller: draws the 107 credit lines CreditsLines (8 pixels apart, only those inside the 320 x 240 window) starting at the
 * scroll position, redraws every frame (vblank, frame end, pad read) and scrolls by speed / 4 pixels per frame; two direction buttons
 * change the speed (-0x18 .. 0x18) and it eases back to 0 when none is held. Ends when one of the two exit buttons is pressed. */
void DrawCredits(void)
{
    int speed = 0;
    int scroll = 0x10;
    int done;
    int y, line;
    u16 held;

    SetTextArea(0, 0, 0x140, 0xF0);
    do {
        VSync(0);
        EndFrame();
        done = 0;
        UpdatePadPorts();
        if ((PadButtons[27] & PadButtons[0]) == 0 || (PadButtons[35] & PadButtons[0]) == 0) {
            done = 1;
        }
        y = scroll;
        for (line = 0; (u16)line < 0x6B; line++) {
            if ((u16)(y - 1) < 0x13F) {
                DrawText(0xFF, 0x10, (s16)y, CreditsLines[(s16)line]);
            }
            y += 8;
        }
        held = *((u16 *)PadButtons - 1);
        if (((u16 *)PadButtons - 1)[31] & held) {
            if (((u16 *)PadButtons - 1)[32] & held) {
                if ((s16)speed != 0) {
                    if ((s16)speed >= 0) {
                        speed--;
                        if ((s16)speed < 0) {
                            speed = 0;
                        }
                    } else {
                        speed++;
                        if ((s16)speed > 0) {
                            speed = 0;
                        }
                    }
                }
            } else {
                speed++;
                if ((s16)speed >= 0x19) {
                    speed = 0x18;
                }
            }
        } else {
            speed--;
            if ((s16)speed < -0x18) {
                speed = -0x18;
            }
        }
        scroll += (s16)speed >> 2;
    } while (done == 0);
}

// 0x80095028
/* Draw the logo sprite `tex` as a rotated, scaled quad (like DrawSprite3D but without a position): the quad size is the texture
 * rectangle times scale / ONE, rotated by `rot` and multiplied with the view matrix ViewMatrix, translated to (0, 0, z); the quad is
 * a POLY_FT4 with the colour word of `rgb`, subdivided and linked into the ordering table by SubdividePolyC, and the primitive
 * pointer is stored in *out. */
void DrawLogoSprite(PolyFT4 **out, const void *rot, const u8 *rgb, const u8 *tex, int scale, int z)
{
    s32 vec[3];
    u8 mat[0x20];
    s32 sink0, sink1;
    PolyFT4 *p;
    int sw = ((tex[4] - tex[0]) * (s16)scale) / ONE;
    int sh = ((tex[9] - tex[1]) * (s16)scale) / ONE;

    vec[0] = 0;
    vec[1] = 0;
    vec[2] = (s16)z;
    PushMatrix();
    BuildRotationMatrix(rot, mat);
    SpriteCorners[0] = -sw;
    SpriteCorners[4] = sw;
    SpriteCorners[8] = -sw;
    SpriteCorners[12] = sw;
    SpriteCorners[1] = -sh;
    SpriteCorners[5] = -sh;
    SpriteCorners[9] = sh;
    SpriteCorners[13] = sh;
    SpriteCorners[2] = 0;
    SpriteCorners[6] = 0;
    SpriteCorners[10] = 0;
    SpriteCorners[14] = 0;
    MulMatrix2(ViewMatrix, mat);
    SetRotMatrix(mat);
    TransMatrix(mat, vec);
    SetTransMatrix(mat);
    PRIM_TAKE(p, PolyFT4);
    RotTransPers4(&SpriteCorners[0], &SpriteCorners[4], &SpriteCorners[12], &SpriteCorners[8], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x3,
                  (s32 *)&p->x2, &sink0, &sink1);
    *(u32 *)&p->r = *(const u32 *)rgb;
    *(u32 *)&p->u0 = *(const u32 *)tex;
    *(u32 *)&p->u1 = *(const u32 *)(tex + 4);
    *(u32 *)&p->u2 = *(const u16 *)(tex + 8);
    *(u32 *)&p->u3 = *(const u16 *)(tex + 12);
    SetPolyFT4(p);
    PrimitiveBufferCursor += SubdividePolyC(p, CurrentOrderingTable, 2) * 4;
    PopMatrix();
    SpriteCorners[2] = 0;
    SpriteCorners[6] = 0;
    SpriteCorners[10] = 0;
    SpriteCorners[14] = 0;
    *out = p;
}

// 0x80095298
/* State function of a spinning logo half (slot state D_..32): state 3 = reset and start (-> 0x1B), 0x1B = accelerate the spin and move
 * in until the distance is 0xE75 and the angle is back at 0 (-> 0x1D), 0x1D = wobble, 0x1C = slow down and move out (returns 2, the
 * slot is done, when the distance drops below 0x12C). Every frame draws the logo (DrawLogoSprite) with a brightness from the ramp
 * counter. Returns 0 while running. */
int SpinningLogoState(void *slotp)
{
    FileSlot *slot = (FileSlot *)slotp;
    Ovl1Spin *o = (Ovl1Spin *)slot->request;
    u8 colour[3];
    PolyFT4 *out;

    switch (slot->state) {
    case 0x1B:
        o->wobble = 0;
        o->rot[2] = (o->rot[2] + o->spin) & 0xFFF;
        o->bright++;
        o->pos += 0x14;
        if (o->bright >= 0xC9) {
            o->bright = 0xC8;
        }
        if (o->pos >= 0xE75 && (s16)o->rot[2] == 0) {
            slot->state = 0x1D;
        }
        break;
    case 3:
        o->rot[0] = 0;
        o->rot[1] = 0;
        o->rot[2] = 0;
        o->pos = 0;
        o->bright = 0;
        o->wobble = 0;
        slot->state = 0x1B;
        break;
    case 0x1C:
        o->wobble = 0;
        o->rot[2] = (o->rot[2] - o->spin) & 0xFFF;
        o->bright--;
        o->pos -= 0x14;
        if (o->bright < 0xA) {
            o->bright = 0xA;
        }
        if (o->pos < 0x12C) {
            return 2;
        }
        break;
    case 0x1D:
        o->wobble += 0x22;
        if (o->wobble > 0x2000) {
            o->rot[0] = (o->rot[0] + 0x19) & 0xFFF;
        }
        break;
    default:
        break;
    }
    colour[0] = o->bright + 0x28;
    colour[1] = o->bright + 0x28;
    colour[2] = o->bright + 0x28;
    DrawLogoSprite(&out, o->rot, colour, o->tex, 0x800, (s16)(ONE - o->pos));
    return 0;
}

// 0x80095480
/* Run the logo scene: load the logo textures, create two spinning logo halves (SpinningLogoState, spin +-0x40, the second one on texture
 * +0x10) and run the frame loop until both are finished; a confirm / back button sends them out (state 0x1C), the third button
 * restarts them (state 3). */
void RunLogoScene(void)
{
    Ovl1List *list;
    FileSlot *a, *b;
    Ovl1Spin *oa, *ob;

    SetupTextureSet(6, 10, (TexRecord *)D_8009691C);
    LoadFrontEndAsset(&AssetTable[1], D_8008D630, D_8008D638);
    list = (Ovl1List *)AllocSlotList();
    a = AllocFileSlot((FileCb)SpinningLogoState, -1);
    oa = (Ovl1Spin *)a->request;
    oa->tex = (u8 *)GetTextureOffset(6) + 0x10;
    oa->spin = -0x40;
    oa->wobble = 1;
    InsertSlotAtFront(list, a);
    b = AllocFileSlot((FileCb)SpinningLogoState, -1);
    ob = (Ovl1Spin *)b->request;
    ob->tex = (u8 *)GetTextureOffset(6);
    ob->spin = 0x40;
    ob->wobble = 1;
    InsertSlotAtFront(list, b);
    while (list->count != 0) {
        VSync(0);
        EndFrame();
        UpdatePadPorts();
        if ((PadButtons[27] & PadButtons[0]) == 0 || (PadButtons[35] & PadButtons[0]) == 0) {
            a->state = 0x1C;
            b->state = 0x1C;
        }
        if ((PadButtons[26] & PadButtons[0]) == 0) {
            a->state = 3;
            b->state = 3;
        }
        RunSlotList((u32)list);
    }
    FreeSlotList(list);
    FreeTextureSet(6);
}

// 0x8009563C
/* Manhattan distance without abs: (x1 - x0) + (y1 - y0). */
int ManhattanDistance(int x0, int y0, int x1, int y1)
{
    return (x1 - x0) + (y1 - y0);
}

// 0x8009564C
/* Average of two values: (a + b) / 2. */
int AverageOfTwo(int a, int b)
{
    return (a + b) >> 1;
}

// 0x80095658
/* Read one byte of the 256 x 256 plasma map (rows are 257 bytes apart). */
u8 ReadPlasmaByte(u16 x, u16 y)
{
    return PlasmaMap[y * 257 + x];
}

// 0x80095684
/* Write one byte of the plasma map. */
void WritePlasmaByte(u16 x, u16 y, u8 v)
{
    PlasmaMap[y * 257 + x] = v;
}

// 0x800956AC
/* Average of two colour bytes; when the 'no black' flag PlasmaEnabled is set the result is at least 1. */
int AverageColourBytes(u8 a, u8 b)
{
    int v = (a + b) >> 1;
    if (PlasmaEnabled != 0 && v == 0) {
        v = 1;
    }
    return v;
}

// 0x800956E0
/* Pseudo random number: shift the state PlasmaRandomState left by 1 and xor in the polynomial 0x1D872B45 when the top bit fell out. */
u32 NextPlasmaRandom(void)
{
    u32 v = PlasmaRandomState;
    PlasmaRandomState = v << 1;
    if (v < (v << 1)) {
        PlasmaRandomState = (v << 1) ^ 0x1D872B45;
    }
    return PlasmaRandomState;
}

// 0x8009571C
/* Plasma noise: a random value in 0 .. n - 1 (NextPlasmaRandom modulo n) scaled by D_80096940, its upper 16 bits added to (or, when
 * PlasmaRandomState is negative, subtracted from) the low byte of `base`; the result is a byte, at least 1 when the 'no black' flag
 * PlasmaEnabled is set. */
int GetPlasmaNoise(u32 n, int base)
{
    u32 r = NextPlasmaRandom() % n;
    u32 high = (r * D_80096940) >> 16;
    int v;

    if ((s32)PlasmaRandomState < 0) {
        high = -high;
    }
    v = ((base & 0xFF) + high) & 0xFF;
    if (PlasmaEnabled != 0 && v == 0) {
        v = 1;
    }
    return v;
}

// 0x800957B4
/* Plasma fractal (diamond-square style subdivision) of the rectangle (x0, y0)-(x1, y1) of the 256 x 256 colour map: the colours of
 * the four edge midpoints are the averages of their two corners, the centre colour the average of those; every midpoint and the centre
 * that is still empty (0) is filled with the matching colour plus noise scaled by the rectangle size (GetPlasmaNoise; the centre only
 * when D_80096944 is set), then the four quarters are processed recursively until the rectangle is thinner than 2. */
void SubdividePlasma(int x0, int y0, int x1, int y1)
{
    int mx, my, size;

    if (x1 - x0 < 2) {
        return;
    }
    mx = x0 + ((x1 - x0) >> 1);
    my = y0 + ((y1 - y0) >> 1);

    PlasmaCornerA = ReadPlasmaByte((u16)x0, (u16)y0);
    PlasmaCornerB = ReadPlasmaByte((u16)x1, (u16)y0);
    PlasmaEdgeColours[0] = AverageColourBytes(PlasmaCornerA, PlasmaCornerB);
    PlasmaCornerA = ReadPlasmaByte((u16)x1, (u16)y0);
    PlasmaCornerB = ReadPlasmaByte((u16)x1, (u16)y1);
    PlasmaEdgeColours[1] = AverageColourBytes(PlasmaCornerA, PlasmaCornerB);
    PlasmaCornerA = ReadPlasmaByte((u16)x0, (u16)y1);
    PlasmaCornerB = ReadPlasmaByte((u16)x1, (u16)y1);
    PlasmaEdgeColours[2] = AverageColourBytes(PlasmaCornerA, PlasmaCornerB);
    PlasmaCornerA = ReadPlasmaByte((u16)x0, (u16)y0);
    PlasmaCornerB = ReadPlasmaByte((u16)x0, (u16)y1);
    PlasmaEdgeColours[3] = AverageColourBytes(PlasmaCornerA, PlasmaCornerB);
    PlasmaCornerA = AverageColourBytes(PlasmaEdgeColours[0], PlasmaEdgeColours[1]);
    PlasmaCornerB = AverageColourBytes(PlasmaEdgeColours[2], PlasmaEdgeColours[3]);
    D_800A80E4 = AverageColourBytes(PlasmaCornerA, PlasmaCornerB);

    if (ReadPlasmaByte((u16)mx, (u16)my) == 0) {
        if (D_80096944 != 0) {
            size = ManhattanDistance(x0, y0, x1, y1);
            D_800A80E8 = size;
            PlasmaMidValue = GetPlasmaNoise(size, D_800A80E4);
            WritePlasmaByte((u16)mx, (u16)my, PlasmaMidValue);
        } else {
            WritePlasmaByte((u16)mx, (u16)my, D_800A80E4);
        }
    }
    if (ReadPlasmaByte((u16)mx, (u16)y0) == 0) {
        size = ManhattanDistance(x0, y0, x1, y1);
        D_800A80E8 = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[0]);
        WritePlasmaByte((u16)mx, (u16)y0, PlasmaMidValue);
    }
    if (ReadPlasmaByte((u16)x1, (u16)my) == 0) {
        size = ManhattanDistance(x1, y0, x1, y1);
        D_800A80E8 = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[1]);
        WritePlasmaByte((u16)x1, (u16)my, PlasmaMidValue);
    }
    if (ReadPlasmaByte((u16)mx, (u16)y1) == 0) {
        size = ManhattanDistance(x0, y1, x1, y1);
        D_800A80E8 = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[2]);
        WritePlasmaByte((u16)mx, (u16)y1, PlasmaMidValue);
    }
    if (ReadPlasmaByte((u16)x0, (u16)my) == 0) {
        size = ManhattanDistance(x0, y0, x0, y1);
        D_800A80E8 = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[3]);
        WritePlasmaByte((u16)x0, (u16)my, PlasmaMidValue);
    }
    SubdividePlasma(x0, y0, mx, my);
    SubdividePlasma(mx, y0, x1, my);
    SubdividePlasma(mx, my, x1, y1);
    SubdividePlasma(x0, my, mx, y1);
}

// 0x80095BFC
/* Generate a plasma texture from the request block `b`: seed the random generator (PlasmaRandomState / D_80096940 from b), put the four corner
 * colours b->f10..13 into the map, fill the rectangle (b->f00, f04, f08, f0C) with SubdividePlasma, squeeze the 257 byte map rows to
 * 256 bytes (in place) and upload the 128 x 256 halfword image to VRAM at (b->x, b->y). */
void GeneratePlasmaTexture(Ovl1Blit *b)
{
    int row, i;
    u8 *dst, *src;
    Rect r;

    PlasmaRandomState = b->f18;
    D_80096940 = b->f14;
    WritePlasmaByte((u16)b->f00, (u16)b->f04, b->f10);
    WritePlasmaByte((u16)b->f08, (u16)b->f04, b->col[0]);
    WritePlasmaByte((u16)b->f00, (u16)b->f0C, b->col[1]);
    WritePlasmaByte((u16)b->f08, (u16)b->f0C, b->col[2]);
    SubdividePlasma(b->f00, b->f04, b->f08, b->f0C);
    dst = PlasmaMap + 0x100;
    src = PlasmaMap + 0x101;
    for (row = 0; row < 0x100; row++) {
        for (i = 0; i < 0x100; i++) {
            dst[i] = src[i];
        }
        dst += 0x100;
        src += 0x101;
    }
    r.x = b->x;
    r.y = b->y;
    r.w = 0x80;
    r.h = 0x100;
    LoadImage(&r, PlasmaMap);
    DrawSync(0);
}

// 0x80095DA0
/* Palette animation step: shift the 256 colour palette AnimatedPalette down by obj->step entries (keeping entry 0 when PlasmaEnabled is
 * set), fill the freed tail from the colour list obj->src at position obj->pos, upload it as CLUT (LoadClut at D_800A80DA / DC)
 * and advance pos by step. Returns 1 when pos has run past 0xFF (finished), else 0. */
int StepPaletteAnimation(u16 *obj)
{
    const u16 *src;
    int i, j;

    if (obj[3] >= 0x100) {
        return 1;
    }
    src = *(const u16 **)obj + obj[3];
    for (i = (PlasmaEnabled != 0) ? 1 : 0; i < 0x100; i++) {
        AnimatedPalette[i] = AnimatedPalette[i + obj[2]];
    }
    j = 0x100 - obj[2];
    if (j < 0x100) {
        for (; j < 0x100; j++) {
            AnimatedPalette[j] = *src++;
        }
    }
    LoadClut(AnimatedPalette, D_800A80DA, D_800A80DC);
    obj[3] = obj[3] + obj[2];
    return 0;
}

// 0x80095F2C
/* Rotate the 256 colour palette of the animation object `obj` (palette pointer at +8) left by n entries (1..0x7F; fatal error
 * otherwise): the first n colours are saved, the rest moves down and the saved ones are appended; then the palette is uploaded with
 * LoadClut at the position stored in the object (+0xC, +0xE). */
void RotatePalette(u8 *obj, int n)
{
    u16 tmp[0x80];
    u16 *pal;
    int i, m;

    if ((u16)(n - 1) >= 0x7F) {
        CORE_FAIL(D_8008D640, 0x17E);
    }
    pal = *(u16 **)(obj + 8);
    m = (u16)(0x100 - n);
    for (i = 0; (u16)i < (s16)n; i++) {
        tmp[i] = pal[i];
    }
    for (i = 0; (u16)i < m; i++) {
        pal[i] = pal[i + (s16)n];
    }
    for (i = m; (u16)i < 0x100; i++) {
        pal[i] = tmp[i - m];
    }
    LoadClut(pal, *(u16 *)(obj + 0xC), *(u16 *)(obj + 0xE));
}
