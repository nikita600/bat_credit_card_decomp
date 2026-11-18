/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-jump-tables -fno-reorder-functions -fno-strict-aliasing */
/* Code 0x800216AC-0x800226E8 (segment text_a2): the other primitive subdivision routines (see SubdividePolyA in
 * text_a1.c and render_sub.h) and the skinning of the mocap models. Reimplementation (behaviour-equivalent, not
 * byte-matching).
 *
 * UNVERIFIED (SkinMocapVertices only): not verified by difftest (it runs GTE code, Unicorn has no COP2); the
 * subdivision routines are integer code that was only compared with the asm by reading it. */
#include "game.h"
#include "render_sub.h"

#define GTE_LWC2(n, p)   __asm__ volatile("lwc2 $" #n ", 0(%0)" : : "r"(p) : "memory")
#define GTE_MTC2(n, v)   __asm__ volatile("mtc2 %0, $" #n : : "r"(v))
#define GTE_MFC2(n)      ({ u32 v_; __asm__ volatile("mfc2 %0, $" #n : "=r"(v_)); v_; })
#define GTE_CTC2(n, v)   __asm__ volatile("ctc2 %0, $" #n : : "r"(v))
#define GTE_MVMVA()      __asm__ volatile(".word 0x4A480012")   /* mvmva sf=1, rotation matrix, V0, translation */
#define GTE_GPF()        __asm__ volatile(".word 0x4B98003D")   /* gpf sf=1 */
#define GTE_GPL()        __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")   /* gpl sf=1, after the two nops the GTE wants */

/* Gouraud textured triangle (POLY_GT3, 0x28 bytes, 10 words) -> (1 << level)^2 cells: per row of cells
 * the up triangles (corners i, i + c, i + 5c) alternate with the down triangles (i + c, i + 5c, i + 6c). The down
 * triangles get a grey colour made from the first colour byte of each corner (as the original does). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800216AC
u32 SubdividePolyB(u8 *prim, u32 *ot, u32 level)
{
    GridVtx *g = SUB_GRID;
    int lv, step, half, row, col, c, k, m, rowSkip;
    GridVtx *a, *b, *d, *ob, *od, *r0, *r1, *r2;
    u32 words, grey;
    u8 code = prim[7];
    u16 tpage = *(u16 *)(prim + 0x1A), clut = *(u16 *)(prim + 0xE);

    SUB_LOAD_RGB(&g[0], prim, 0x8, 0xC, 0x4);
    SUB_LOAD_RGB(&g[4], prim, 0x14, 0x18, 0x10);
    SUB_LOAD_RGB(&g[20], prim, 0x20, 0x24, 0x1C);
    SUB_REFINE_TRI(level, SUB_MID_UVRGB);
    c = 4 >> level;
    rowSkip = 5 * c;
    words = 0;
    r0 = g;
    r1 = g + c;
    r2 = g + 5 * c;
    for (row = 0; row < (1 << level); row++) {
        m = (2 << level) - 1 - 2 * row;
        a = r0;
        b = r1;
        d = r2;
        for (k = m - 1; k >= 0; k -= 2) {
            *(u32 *)(prim + 0x4) = a->rgb;
            SUB_STORE(a, prim, 0x8, 0xC);
            *(u32 *)(prim + 0x10) = b->rgb;
            SUB_STORE(b, prim, 0x14, 0x18);
            *(u32 *)(prim + 0x1C) = d->rgb;
            SUB_STORE(d, prim, 0x20, 0x24);
            ob = b;
            od = d;
            a += c; b += c; d += c;
            prim[7] = code;
            *(u16 *)(prim + 0x1A) = tpage;
            *(u16 *)(prim + 0xE) = clut;
            words += 0xA;
            *(u32 *)prim = 0x09000000 | (*ot & 0xFFFFFF);
            *ot = (u32)prim & 0xFFFFFF;
            prim += 0x28;
            if (k == 0) {
                continue;
            }
            grey = *(u8 *)&ob->rgb;
            *(u32 *)(prim + 0x4) = grey | (grey << 16) | (grey << 8);
            SUB_STORE(ob, prim, 0x8, 0xC);
            grey = *(u8 *)&od->rgb;
            *(u32 *)(prim + 0x10) = grey | (grey << 16) | (grey << 8);
            SUB_STORE(od, prim, 0x14, 0x18);
            grey = *(u8 *)&d->rgb;
            *(u32 *)(prim + 0x1C) = grey | (grey << 16) | (grey << 8);
            SUB_STORE(d, prim, 0x20, 0x24);
            prim[7] = code;
            *(u16 *)(prim + 0x1A) = tpage;
            *(u16 *)(prim + 0xE) = clut;
            words += 0xA;
            *(u32 *)prim = 0x09000000 | (*ot & 0xFFFFFF);
            *ot = (u32)prim & 0xFFFFFF;
            prim += 0x28;
        }
        r0 += rowSkip;
        r1 += rowSkip;
        r2 += rowSkip;
    }
    return words;
}

/* Textured quad (POLY_FT4, 0x28 bytes, 10 words), flat colour -> (1 << level)^2 quads. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80021C38
u32 SubdividePolyC(u8 *prim, u32 *ot, u32 level)
{
    GridVtx *g = SUB_GRID;
    int lv, step, half, row, col, n, c, rowSkip;
    GridVtx *p0, *p1, *p2, *p3;
    u32 words, rgb = *(u32 *)(prim + 0x4);
    u16 tpage = *(u16 *)(prim + 0x16), clut = *(u16 *)(prim + 0xE);

    SUB_LOAD(&g[0], prim, 0x8, 0xC);
    SUB_LOAD(&g[4], prim, 0x10, 0x14);
    SUB_LOAD(&g[20], prim, 0x18, 0x1C);
    SUB_LOAD(&g[24], prim, 0x20, 0x24);
    SUB_REFINE_QUAD(level, SUB_MID_UV);
    c = 4 >> level;
    p0 = g;
    p1 = g + c;
    p2 = g + 5 * c;
    p3 = g + 6 * c;
    n = 1 << level;
    rowSkip = 5 * c - (c << level);
    words = 0;
    for (row = 0; row < n; row++) {
        for (col = 0; col < n; col++) {
            SUB_STORE(p0, prim, 0x8, 0xC);
            SUB_STORE(p1, prim, 0x10, 0x14);
            SUB_STORE(p2, prim, 0x18, 0x1C);
            SUB_STORE(p3, prim, 0x20, 0x24);
            p0 += c; p1 += c; p2 += c; p3 += c;
            *(u32 *)(prim + 0x4) = rgb;
            *(u16 *)(prim + 0xE) = clut;
            *(u16 *)(prim + 0x16) = tpage;
            words += 0xA;
            *(u32 *)prim = 0x09000000 | (*ot & 0xFFFFFF);
            *ot = (u32)prim & 0xFFFFFF;
            prim += 0x28;
        }
        p0 += rowSkip; p1 += rowSkip; p2 += rowSkip; p3 += rowSkip;
    }
    return words;
}

/* Textured triangle (POLY_FT3, 0x20 bytes, 8 words), flat colour -> up and down triangles like SubdividePolyB. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80022060
u32 SubdividePolyD(u8 *prim, u32 *ot, u32 level)
{
    GridVtx *g = SUB_GRID;
    int lv, step, half, row, col, c, k, m, rowSkip;
    GridVtx *a, *b, *d, *ob, *od, *r0, *r1, *r2;
    u32 words, rgb = *(u32 *)(prim + 0x4);
    u16 tpage = *(u16 *)(prim + 0x16), clut = *(u16 *)(prim + 0xE);

    SUB_LOAD(&g[0], prim, 0x8, 0xC);
    SUB_LOAD(&g[4], prim, 0x10, 0x14);
    SUB_LOAD(&g[20], prim, 0x18, 0x1C);
    SUB_REFINE_TRI(level, SUB_MID_UV);
    c = 4 >> level;
    rowSkip = 5 * c;
    words = 0;
    r0 = g;
    r1 = g + c;
    r2 = g + 5 * c;
    for (row = 0; row < (1 << level); row++) {
        m = (2 << level) - 1 - 2 * row;
        a = r0;
        b = r1;
        d = r2;
        for (k = m - 1; k >= 0; k -= 2) {
            SUB_STORE(a, prim, 0x8, 0xC);
            SUB_STORE(b, prim, 0x10, 0x14);
            SUB_STORE(d, prim, 0x18, 0x1C);
            ob = b;
            od = d;
            a += c; b += c; d += c;
            *(u32 *)(prim + 0x4) = rgb;
            *(u16 *)(prim + 0x16) = tpage;
            *(u16 *)(prim + 0xE) = clut;
            words += 8;
            *(u32 *)prim = 0x07000000 | (*ot & 0xFFFFFF);
            *ot = (u32)prim & 0xFFFFFF;
            prim += 0x20;
            if (k == 0) {
                continue;
            }
            SUB_STORE(ob, prim, 0x8, 0xC);
            SUB_STORE(od, prim, 0x10, 0x14);
            SUB_STORE(d, prim, 0x18, 0x1C);
            *(u32 *)(prim + 0x4) = rgb;
            *(u16 *)(prim + 0x16) = tpage;
            *(u16 *)(prim + 0xE) = clut;
            words += 8;
            *(u32 *)prim = 0x07000000 | (*ot & 0xFFFFFF);
            *ot = (u32)prim & 0xFFFFFF;
            prim += 0x20;
        }
        r0 += rowSkip;
        r1 += rowSkip;
        r2 += rowSkip;
    }
    return words;
}

/* Skins the vertices of a mocap model: for every bone the matrix at `mats` (0x20 bytes: rotation, translation) is
 * loaded into the GTE; the bone's vertex run is transformed into the model's x/y (obj + 0x20) and z (obj + 0x5E8)
 * lists, and its blended vertices (index, weight) are mixed with the value already there: out = old * (1 - w) +
 * new * w (weights in 1/4096 after the shift by 4). `desc` holds the vertex source lists (+0x10 x/y, +0x14 z). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80022500
void SkinMocapVertices(void *mats, MocapObj *obj, const u8 *desc)
{
    const u8 *data = (const u8 *)obj->f1C;
    const u16 *hdr = (const u16 *)(data + 8);
    const u32 *src = *(const u32 **)(desc + 0x10);
    const u16 *srcZ = *(const u16 **)(desc + 0x14);
    u8 *outXY = (u8 *)obj + 0x20;
    u16 *outZ = (u16 *)((u8 *)obj + 0x5E8);
    const u32 *m = (const u32 *)mats;
    s32 bones = *(const u16 *)(data + 6);
    u32 first, n, vi, w, inv, a1, a2, a3, b1, b2, b3;

    do {
        GTE_CTC2(0, m[0]);
        GTE_CTC2(1, m[1]);
        GTE_CTC2(2, m[2]);
        GTE_CTC2(3, m[3]);
        GTE_CTC2(4, m[4]);
        GTE_CTC2(5, (s32)m[5] >> 4);
        GTE_CTC2(6, (s32)m[6] >> 4);
        GTE_CTC2(7, (s32)m[7] >> 4);
        n = hdr[0];
        first = hdr[3];
        if (n != 0) {
            const u32 *sx = src + first;
            const u16 *sz = srcZ + first;
            u32 *ox = (u32 *)outXY + first;
            u16 *oz = outZ + first;

            do {
                GTE_LWC2(0, sx);
                GTE_MTC2(1, *sz);
                sx++; sz++;
                GTE_MVMVA();
                ox++; oz++;
                n--;
                a1 = GTE_MFC2(9);
                a2 = GTE_MFC2(10);
                a3 = GTE_MFC2(11);
                ((u16 *)ox)[-2] = a1;
                ((u16 *)ox)[-1] = a2;
                oz[-1] = a3;
            } while ((s32)n > 0);
        }
        n = hdr[1];
        hdr += 4;
        bones--;
        if (n != 0) {
            do {
                vi = hdr[0];
                w = hdr[1];
                GTE_LWC2(0, src + vi);
                GTE_MTC2(1, srcZ[vi]);
                GTE_MVMVA();
                w >>= 4;
                inv = ONE - w;
                a1 = GTE_MFC2(9);
                a2 = GTE_MFC2(10);
                a3 = GTE_MFC2(11);
                GTE_MTC2(8, inv);
                b1 = ((u16 *)outXY)[vi * 2];
                b2 = ((u16 *)outXY)[vi * 2 + 1];
                b3 = outZ[vi];
                GTE_MTC2(9, b1);
                GTE_MTC2(10, b2);
                GTE_MTC2(11, b3);
                n--;
                hdr += 2;
                GTE_GPF();
                GTE_MTC2(8, w);
                GTE_MTC2(9, a1);
                GTE_MTC2(10, a2);
                GTE_MTC2(11, a3);
                GTE_GPL();
                ((u16 *)outXY)[vi * 2] = GTE_MFC2(9);
                ((u16 *)outXY)[vi * 2 + 1] = GTE_MFC2(10);
                outZ[vi] = GTE_MFC2(11);
            } while ((s32)n > 0);
        }
        m += 8;
    } while (bones > 0);
}
