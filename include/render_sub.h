#ifndef RENDER_SUB_H
#define RENDER_SUB_H

#include "types.h"

#define SUB_GRID            ((GridVtx *)PLAT_SCRATCH)
#define SUB_XY(g)           (*(u32 *)&(g)->x)
#define SUB_MID_UV(d, a, b)    do {         (d)->x = ((a)->x + (b)->x) >> 1; (d)->y = ((a)->y + (b)->y) >> 1;         (d)->u = ((a)->u + (b)->u) >> 1; (d)->v = ((a)->v + (b)->v) >> 1;     } while (0)
#define SUB_MID_UVRGB(d, a, b) do {         SUB_MID_UV(d, a, b);         ((d)->rgb = ((u32)((s32)((a)->rgb + (b)->rgb) >> 1)) & 0xFEFEFE);     } while (0)
#define SUB_LOAD(d, p, xyOff, uvOff)    do {         SUB_XY(d) = *(u32 *)((p) + (xyOff)); (d)->u = (p)[uvOff]; (d)->v = (p)[(uvOff) + 1];     } while (0)
#define SUB_LOAD_RGB(d, p, xyOff, uvOff, rgbOff)    do {         SUB_LOAD(d, p, xyOff, uvOff); ((d)->rgb = *(u32 *)((p) + (rgbOff)) & 0xFEFEFE);     } while (0)
#define SUB_STORE(g, p, xyOff, uvOff)    do {         *(u32 *)((p) + (xyOff)) = SUB_XY(g); (p)[uvOff] = (g)->u; (p)[(uvOff) + 1] = (g)->v;     } while (0)

/* The refinement passes for a quad (all 25 grid points). */
#define SUB_REFINE_QUAD(level, MID)    for (lv = 0; lv < (int)(level); lv++) {         step = 4 >> lv;         half = step >> 1;         for (row = 0; row < 5; row += step)             for (col = 0; col < 4; col += step)                 MID(&g[row * 5 + col + half], &g[row * 5 + col], &g[row * 5 + col + step]);         for (row = 0; row < 4; row += step)             for (col = 0; col < 5; col += step)                 MID(&g[(row + half) * 5 + col], &g[row * 5 + col], &g[(row + step) * 5 + col]);         for (row = 0; row < 4; row += step)             for (col = 0; col < 4; col += step)                 MID(&g[(row + half) * 5 + col + half], &g[row * 5 + col + half], &g[(row + step) * 5 + col + half]);     }

/* The same for a triangle (corners at 0, 4 and 20: only the points with row + col <= 4). */
#define SUB_REFINE_TRI(level, MID)    for (lv = 0; lv < (int)(level); lv++) {         step = 4 >> lv;         half = step >> 1;         for (row = 0; row < 5; row += step)             for (col = 0; col < 4 - row; col += step)                 MID(&g[row * 5 + col + half], &g[row * 5 + col], &g[row * 5 + col + step]);         for (col = 0; col < 5; col += step)             for (row = 0; row < 4 - col; row += step)                 MID(&g[(row + half) * 5 + col], &g[row * 5 + col], &g[(row + step) * 5 + col]);         for (row = 0; row < 4; row += step)             for (col = 0; col < 4 - row; col += step)                 MID(&g[row * 5 + col + 6 * half], &g[row * 5 + col + step], &g[row * 5 + col + 5 * step]);     }

/* ---- primitive subdivision (SubdividePolyA here, the other three in text_a2.c) -------------------------------------
 * The corners of a primitive are copied into a 5x5 grid of 16 byte records in the scratchpad, the grid is refined
 * by midpoints (one pass per level: the edges' midpoints along x, along y, then the centres), and every cell of the
 * resulting (1 << level) x (1 << level) grid is written back as a primitive of its own, linked into the ordering
 * table. Returns the number of words written. */
typedef struct GridVtx {
    /* screen position */
    s16 x;
    s16 y;
    s16 u;
    s16 v;
    u32 rgb;           /* colour (Gouraud primitives only), masked with 0xFEFEFE so that halving does not bleed */
    u32 pad;
} GridVtx;

#endif
