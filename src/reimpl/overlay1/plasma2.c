/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* OVL1 0x8009563C-0x8009638C: hypothetical source file overlay1/plasma2.c (anchored by an assert string; extent and name are ours) */

#include "ovl1.h"
#include "overlay1/plasma2.h"
#include "core/debug.h"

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
/* Plasma noise: a random value in 0 .. n - 1 (NextPlasmaRandom modulo n) scaled by PlasmaNoiseScale, its upper 16 bits added to (or, when
 * PlasmaRandomState is negative, subtracted from) the low byte of `base`; the result is a byte, at least 1 when the 'no black' flag
 * PlasmaEnabled is set. */
int GetPlasmaNoise(u32 n, int base)
{
    u32 r = NextPlasmaRandom() % n;
    u32 high = (r * PlasmaNoiseScale) >> 16;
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
 * when PlasmaAverageEnabled is set), then the four quarters are processed recursively until the rectangle is thinner than 2. */
void SubdividePlasma(int x0, int y0, int x1, int y1)
{
    int mx;
    int my;
    int size;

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
    PlasmaMidAverage = AverageColourBytes(PlasmaCornerA, PlasmaCornerB);

    if (ReadPlasmaByte((u16)mx, (u16)my) == 0) {
        if (PlasmaAverageEnabled != 0) {
            size = ManhattanDistance(x0, y0, x1, y1);
            PlasmaLastSize = size;
            PlasmaMidValue = GetPlasmaNoise(size, PlasmaMidAverage);
            WritePlasmaByte((u16)mx, (u16)my, PlasmaMidValue);
        } else {
            WritePlasmaByte((u16)mx, (u16)my, PlasmaMidAverage);
        }
    }
    if (ReadPlasmaByte((u16)mx, (u16)y0) == 0) {
        size = ManhattanDistance(x0, y0, x1, y1);
        PlasmaLastSize = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[0]);
        WritePlasmaByte((u16)mx, (u16)y0, PlasmaMidValue);
    }
    if (ReadPlasmaByte((u16)x1, (u16)my) == 0) {
        size = ManhattanDistance(x1, y0, x1, y1);
        PlasmaLastSize = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[1]);
        WritePlasmaByte((u16)x1, (u16)my, PlasmaMidValue);
    }
    if (ReadPlasmaByte((u16)mx, (u16)y1) == 0) {
        size = ManhattanDistance(x0, y1, x1, y1);
        PlasmaLastSize = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[2]);
        WritePlasmaByte((u16)mx, (u16)y1, PlasmaMidValue);
    }
    if (ReadPlasmaByte((u16)x0, (u16)my) == 0) {
        size = ManhattanDistance(x0, y0, x0, y1);
        PlasmaLastSize = size;
        PlasmaMidValue = GetPlasmaNoise(size, PlasmaEdgeColours[3]);
        WritePlasmaByte((u16)x0, (u16)my, PlasmaMidValue);
    }
    SubdividePlasma(x0, y0, mx, my);
    SubdividePlasma(mx, y0, x1, my);
    SubdividePlasma(mx, my, x1, y1);
    SubdividePlasma(x0, my, mx, y1);
}

// 0x80095BFC
/* Generate a plasma texture from the request block `b`: seed the random generator (PlasmaRandomState / PlasmaNoiseScale from b), put the four corner
 * colours b->f10..13 into the map, fill the rectangle (b->f00, f04, f08, f0C) with SubdividePlasma, squeeze the 257 byte map rows to
 * 256 bytes (in place) and upload the 128 x 256 halfword image to VRAM at (b->x, b->y). */
void GeneratePlasmaTexture(Ovl1Blit *b)
{
    int row;
    int i;
    u8 *dst;
    u8 *src;
    Rect r;

    PlasmaRandomState = b->seed;
    PlasmaNoiseScale = b->noiseScale;
    WritePlasmaByte((u16)b->x0, (u16)b->y0, b->colTL);
    WritePlasmaByte((u16)b->x1, (u16)b->y0, b->col[0]);
    WritePlasmaByte((u16)b->x0, (u16)b->y1, b->col[1]);
    WritePlasmaByte((u16)b->x1, (u16)b->y1, b->col[2]);
    SubdividePlasma(b->x0, b->y0, b->x1, b->y1);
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
 * set), fill the freed tail from the colour list obj->src at position obj->pos, upload it as CLUT (LoadClut at AnimatedPaletteX / DC)
 * and advance pos by step. Returns 1 when pos has run past 0xFF (finished), else 0. */
int StepPaletteAnimation(Ovl1PalStep *obj)
{
    const u16 *src;
    int i;
    int j;

    if (obj->pos >= 0x100) {
        return 1;
    }
    src = P32_GET(obj->src) + obj->pos;
    for (i = (PlasmaEnabled != 0) ? 1 : 0; i < 0x100; i++) {
        AnimatedPalette[i] = AnimatedPalette[i + obj->step];
    }
    j = 0x100 - obj->step;
    if (j < 0x100) {
        for (; j < 0x100; j++) {
            AnimatedPalette[j] = *src++;
        }
    }
    LoadClut(AnimatedPalette, AnimatedPaletteX, AnimatedPaletteY);
    (obj->pos = obj->pos + obj->step);
    return 0;
}

// 0x80095F2C
/* Rotate the 256 colour palette of the animation object `obj` (palette pointer at +8) left by n entries (1..0x7F; fatal error
 * otherwise): the first n colours are saved, the rest moves down and the saved ones are appended; then the palette is uploaded with
 * LoadClut at the position stored in the object (+0xC, +0xE). */
void RotatePalette(Ovl1Grad *obj, int n)
{
    u16 tmp[0x80];
    u16 *pal;
    int i;
    int m;

    if ((u16)(n - 1) >= 0x7F) {
        CORE_FAIL(Plasma2SourceName, 0x17E);
    }
    pal = P32_GET(obj->dst);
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
    LoadClut(pal, obj->x, obj->y);
}

// 0x800960A0
/* Plasma effect setup: enable flag a (PlasmaEnabled) and, when enabled, the roughness b (PlasmaRoughness). */
void SetupPlasmaEffect(u16 a, u16 b)
{
    PlasmaEnabled = a;
    if (a != 0) {
        PlasmaRoughness = b;
    }
}

// 0x800960C4
/* Plasma effect setup: store the colour offset PlasmaColourOffset. */
void SetPlasmaColourOffset(u16 a)
{
    PlasmaColourOffset = a;
}

// 0x800960D4
/* Build a 256 colour palette from the gradient request `g`: the n key colours are blended into each other in a loop (256 / n steps
 * per key, 5 bit per channel, bit 15 set for black unless PlasmaColourOffset or when g->flag is set), written to AnimatedPalette (twice, at
 * entry 0 and 0x100, so it can be rotated) and to g->dst; with PlasmaEnabled set entry 0 becomes PlasmaRoughness. Uploads the result with
 * LoadClut at (g->x, g->y) and keeps the position for the palette animation in AnimatedPaletteX / DC. */
void BuildGradientPalette(Ovl1Grad *g)
{
    int steps;
    int k;
    int s;
    int r0;
    int g0;
    int b0;
    int dr;
    int dg;
    int db;
    const u8 *key;
    const u8 *next;
    u16 *pal = AnimatedPalette;
    u16 *dst;
    int c;

    AnimatedPaletteY = g->y;
    AnimatedPaletteX = g->x;
    steps = 0x100 / g->n;
    dst = P32_GET(g->dst);
    if (dst == 0) {
        dst = pal;
    }
    for (k = 0; k < g->n; k++) {
        key = P32_GET(g->keys) + k * 4;
        next = P32_GET(g->keys) + (((k + 1) & (g->n - 1)) * 4);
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
            if ((u16)c == 0 && PlasmaColourOffset == 0) {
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
    if (PlasmaEnabled != 0) {
        *P32_GET(g->dst) = PlasmaRoughness;
        AnimatedPalette[0] = PlasmaRoughness;
        PlasmaRoughnessLast = PlasmaRoughnessSource;
    }
    LoadClut(AnimatedPalette, g->x, g->y);
}

// 0x80096350
/* Clear the plasma map (256 rows of 256 bytes). */
void ClearPlasmaMap(void)
{
    int y;
    int x;
    for (y = 0; y < 256; y++) {
        for (x = 255; x >= 0; x--) {
            PlasmaMap[y * 257 + x] = 0;
        }
    }
}
