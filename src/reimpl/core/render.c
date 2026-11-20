#include <stdio.h>
/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-jump-tables -fno-reorder-functions -fno-strict-aliasing -fno-shrink-wrap -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80020000-0x80022500: hypothetical source file core/render.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "gte.h"
#include "render_sub.h"
#include "core/render.h"
#include "core/unpack.h"

/* Host debug aid (F1..F4 in the PC window): bit 0 = no depth cull, 1 = no off-screen cull, 2 = no backface cull, 3 = no subdivision. */
#ifdef PLATFORM_PC
int CullDebug;
#define CULL_OFF(b) (CullDebug & (b))
#else
#define CULL_OFF(b) 0
#endif

typedef unsigned long long u64;      /* returned in v0/v1: GetMinMaxZ hands back two values */

/* The render state of one RenderPolyCommands pass, kept in the callee-saved registers like the original does. */
typedef struct RenderCtx {
    u32 *tbl[7];       /* 0x00: per page tables of 16 byte uv records (page = uv ref >> 13) */
    u32 *colors;       /* 0x1C: colour words (rgb + code), indexed by the command's colour index */
    u32 *texRec;       /* 0x20: 12 byte texture records, only used with the alternate uv flag */
    u32 *colIdx;       /* 0x24: packed colour indices (4 bytes per entry) of the Gouraud commands */
    s32 *verts;        /* 0x28 (s5): x/y of the model's vertices (one word each) */
    u16 *vertZ;        /* 0x2C (s3): z of the vertices (one halfword each) */
    u16 *cmd;          /* 0x30 (s0): the current command (6 halfwords) */
    u8 *prim;          /* 0x34 (s7): where the next primitive is built */
    u8 *primEnd;       /* 0x38: end of the primitive buffer */
    s16 zOff;          /* 0x3C: added to the sort key */
    s16 count;         /* 0x3E: number of primitives built */
    u16 uvOff;         /* 0x40: uv ref offset of RenderPolyHandlerUvOffset */
    u16 pad42;
    u16 zMin;          /* 0x44: primitives with a lower sort key are dropped */
    u16 pad46;
    u32 mask;          /* 0x48: render flag mask, the high half selects which flags apply */
} RenderCtx;

PLAT_GLOBAL_REG(u16 *, R_cmd, "$16");        /* s0 */

PLAT_GLOBAL_REG(RenderCtx *, R_ctx, "$17");  /* s1 */

PLAT_GLOBAL_REG(u32 *, R_tbl, "$18");        /* s2 */

PLAT_GLOBAL_REG(u16 *, R_vz, "$19");         /* s3 */

PLAT_GLOBAL_REG(u32, R_op, "$20");          /* s4 */

PLAT_GLOBAL_REG(s32 *, R_vtx, "$21");        /* s5 */

PLAT_GLOBAL_REG(u32 *, R_ot, "$22");         /* s6 */

PLAT_GLOBAL_REG(u8 *, R_prim, "$23");        /* s7 */

typedef void (*RenderFn)(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags);

/* Words of the code area that the original uses as variables. */
GVAR(u32, RenderCommandStats, []);            /* [0]: commands handled, [3]: last command number that was out of range */

GVAR(SubdivFn, SubdivisionRoutines, []);          /* subdivision routines: FT4, FT3, GT4, FT4 (see SubdivideClosePrimitive) */

GVAR(u16, SubdividedFakeCommand, []);               /* the fake command of RenderPolyHandlerSubdivided, followed by its vertex order table */

GVAR(u32 *, GpAnchor);

GVAR(u32, LightFlashTable, []);

GVAR(u8, GlobalByteTable, []);


GVAR(u32, SubdividedPrimCount);                 /* debug counter: subdivided primitives */


/* Hooks the primitive into the ordering table entry `ot` (PsyQ addPrim). */
#define PRIM_LINK_AT(p, ot)      do {         u32 *ot_ = (u32 *)(ot);         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(uptr)(p) & 0xFFFFFF);     } while (0)

#define PRIM_W(p, off, v)    (*(u32 *)((u8 *)(p) + (off)) = (v))

#define PRIM_H(p, off, v)    (*(u16 *)((u8 *)(p) + (off)) = (v))

void AdvancePrimPointer(u8 *prim, u32 *ot, u32 size);

u64 GetMinMaxZ(u32 z0, u32 z1, u32 z2);

void SubdivideClosePrimitive(u8 *prim, u32 *ot, u32 flags, u32 size, u32 kind, s32 minZ);

int ClassifyScreenPoint(s32 xy, int maxX, int maxY);

int IsQuadOffScreen(s32 xy0, s32 xy1, s32 xy2, s32 xy3);

void LoadTriangleVertices(u32 i0, u32 i1, u32 i2);

const u16 *GetPolyUv(u32 alt);

void FillPolyTextureCoords(const u16 *uv, u32 flags);

void RenderPolyHandlerQuad(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags);

void SetDrawAreaFromRecord(const u8 *rec);

void LinkPrimToOt(u8 *prim, u32 *ot, u32 size);

void RenderPolyHandler(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags);

// 0x80020004
void EmptyRenderFunc(void)
{
}

/* EmptyRenderFunc (an empty function) stays in the asm slot: `jr ra; nop` is already what C would give, but the linker pads
 * such a tiny section to 16 bytes, which does not fit the 8 byte slot. */
/* Walks the command list of `ctx` until a command with bit 7 of its opcode byte set (the last one) or the primitive
 * buffer is full. Command layout (0xC bytes): [0..3] vertex refs, [4] uv ref, [5] opcode byte (+ bit 7 = last) and
 * the handler number in the byte at +0xB. Preserves s0..s7 for its caller like the original. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020010
void RenderPolyCommands(RenderReq *req)
{
    RenderCtx *ctx = (RenderCtx *)req;     /* same layout, see RenderReq in game.h */
    u32 stk[10];
    u32 sv0 = (u32)(uptr)R_cmd, sv1 = (u32)(uptr)R_ctx, sv2 = (u32)(uptr)R_tbl, sv3 = (u32)(uptr)R_vz;
    u32 sv4 = R_op, sv5 = (u32)(uptr)R_vtx, sv6 = (u32)(uptr)R_ot, sv7 = (u32)(uptr)R_prim;
    u32 num, mask, flags, sel, idx;
    const u32 *colors;
    const u32 *entry;
    u8 *rec;

    RenderCommandStats[3] = 0;
    R_ctx = ctx;
    R_cmd = ctx->cmd;
    R_vtx = ctx->verts;
    R_vz = ctx->vertZ;
    R_ot = (u32 *)(uptr)(u32)CurrentOrderingTable;
    R_tbl = GpAnchor;
    for (;;) {
        R_prim = ctx->prim;
        if (!((s32)(uptr)R_prim < (s32)(uptr)ctx->primEnd)) {
            break;
        }
        RenderCommandStats[0]++;
        num = (s8)((u8 *)R_cmd)[0xB];
        R_op = (s8)((u8 *)R_cmd)[0xA];
        if (num >= 0x71) {
            num = 0x2C;
            RenderCommandStats[3] = 0x2C;
        }
        mask = ctx->mask;
        entry = (const u32 *)((u8 *)R_tbl + ((num & 0xFF) << 3));
        flags = entry[1];
        sel = ((flags & mask) >> 16) & 0xFFFF;
        flags |= mask;
        if (sel != 0) {
            idx = (R_op & 0x7F) << 2;
            colors = ctx->colors;
            if (R_cmd[3] & 0x8000) {
                colors = LightFlashTable;
                rec = (u8 *)LightFlashTable + idx;
                if (rec[3] & 0x80) {
                    ((u8 *)R_cmd)[0xA] = (R_op & 0x80) | (rec[3] & 0x7F);
                    rec[3] = 0;
                }
            }
            ((RenderFn)(uptr)(u32)entry[0])(stk, ctx, (const u32 *)((u8 *)colors + idx), flags);
        }
        R_cmd += 6;
        ctx->cmd = R_cmd;
        R_op &= 0x80;
        if (R_op != 0) {
            break;
        }
    }
    R_cmd = (u16 *)(uptr)(u32)sv0; R_ctx = (RenderCtx *)(uptr)(u32)sv1; R_tbl = (u32 *)(uptr)(u32)sv2; R_vz = (u16 *)(uptr)(u32)sv3;
    R_op = sv4; R_vtx = (s32 *)(uptr)(u32)sv5; R_ot = (u32 *)(uptr)(u32)sv6; R_prim = (u8 *)(uptr)(u32)sv7;
}

/* Links a primitive into the ordering table and counts it: `size` bytes of the buffer are used. It falls through
 * into AdvancePrimPointer in the original. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020188
void LinkPrimToOt(u8 *prim, u32 *ot, u32 size)
{
    PRIM_LINK_AT(prim, ot);
    AdvancePrimPointer(prim, ot, size);
}

// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800201C4
void AdvancePrimPointer(u8 *prim, u32 *ot, u32 size)
{
    R_ctx->count++;
    R_ctx->prim = prim + size;
}

/* Maximum (low word) and minimum (high word) of three depths. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800201DC
u64 GetMinMaxZ(u32 z0, u32 z1, u32 z2)
{
    s32 max = (s32)z0 < (s32)z1 ? z1 : z0;
    s32 min = (s32)z1 < (s32)z0 ? z1 : z0;

    if (max < (s32)z2) {
        max = z2;
    }
    if ((s32)z2 < min) {
        min = z2;
    }
    return ((u64)(u32)min << 32) | (u32)max;
}

/* Unused: like SubdivideClosePrimitive's subdivision path, with the routine picked by `kind` (0, 4, 8, 12). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020234
void DispatchSubdivision(u8 *prim, u32 *ot, u32 level, u32 flags, u32 kind)
{
    u32 words;

    SubdividedPrimCount++;
    words = SubdivisionRoutines[kind >> 2](prim, ot, level);
    AdvancePrimPointer(prim, ot, words << 2);
}

/* Finishes a built primitive: `kind` (0 FT4, 4 FT3, 8 GT4) selects the subdivision routine, `minZ` is the nearest
 * depth. Far away (>= 0x600) or with flag 0x40 it is linked as it is; nearer it is split into 2 (< 0x300) or 1 level
 * of small primitives (flag 0x200: always 1 level). Nothing is queued when the sort slot is the first one, unless flag
 * 0x8000 is set. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800202B0
void SubdivideClosePrimitive(u8 *prim, u32 *ot, u32 flags, u32 size, u32 kind, s32 minZ)
{
    u32 level = 1;
    u32 words;

    if (CULL_OFF(8)) {
        goto plain;
    }
    if (!(flags & 0x8000) && ot == R_ot) {
        return;
    }
    if (!(flags & 0x200)) {
        if (flags & 0x40) {
            goto plain;
        }
        level = 2;
        if (!(minZ < 0x300)) {
            level = 1;
            if (!(minZ < 0x600)) {
                goto plain;
            }
        }
    }
    SubdividedPrimCount++;
    words = SubdivisionRoutines[kind >> 2](prim, ot, level);
    AdvancePrimPointer(prim, ot, words << 2);
    return;
plain:
    LinkPrimToOt(prim, ot, size);
}

/* Where is the point (x = low half, y = high half)? 0 on screen, 1 left, 3 above, 2 right of maxX, 4 below maxY. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x8002039C
int ClassifyScreenPoint(s32 xy, int maxX, int maxY)
{
    s32 y = xy >> 16;
    s32 x = (s16)xy;

    if (y < 0) {
        return 3;
    }
    if (x < 0) {
        return 1;
    }
    if (!(x < maxX)) {
        return 2;
    }
    if (!(y < maxY)) {
        return 4;
    }
    return 0;
}

/* Is the quad completely outside the 320x240 screen? 0 no, 1 all left, 3 all above, 2 all right, 4 all below. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800203EC
int IsQuadOffScreen(s32 xy0, s32 xy1, s32 xy2, s32 xy3)
{
    s32 x0 = (s16)xy0, x1 = (s16)xy1, x2 = (s16)xy2, x3 = (s16)xy3;
    s32 y0 = xy0 >> 16, y1 = xy1 >> 16, y2 = xy2 >> 16, y3 = xy3 >> 16;

    if (x0 < 0 && x1 < 0 && x2 < 0 && x3 < 0) {
        return 1;
    }
    if (y0 < 0 && y1 < 0 && y2 < 0 && y3 < 0) {
        return 3;
    }
    if (!(x0 < 0x140 || x1 < 0x140 || x2 < 0x140 || x3 < 0x140)) {
        return 2;
    }
    if (!(y0 < 0xF0 || y1 < 0xF0 || y2 < 0xF0 || y3 < 0xF0)) {
        return 4;
    }
    return 0;
}

/* Loads the vertices i0..i2 into GTE vertex registers 0..2: x/y from the vertex list, z from the z list. Only the
 * first index is masked (bit 15 = flag of the command). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020558
void LoadTriangleVertices(u32 i0, u32 i1, u32 i2)
{
    i0 &= 0x7FFF;
    GTE_LWC2(0, R_vtx + i0);
    GTE_MTC2(1, R_vz[i0]);
    GTE_LWC2(2, R_vtx + i1);
    GTE_MTC2(3, R_vz[i1]);
    GTE_LWC2(4, R_vtx + i2);
    GTE_MTC2(5, R_vz[i2]);
}

/* Finds the uv record (16 bytes: u/v of the four corners, clut, tpage) of the current command; 0 when the page has
 * no table. `alt` takes the uv ref from the texture record table instead. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800205B8
const u16 *GetPolyUv(u32 alt)
{
    u32 ref = R_cmd[4];
    u32 *tbl;

    if (alt != 0) {
        ref = ((const u16 *)((u8 *)R_ctx->texRec + ref * 12))[3];
    }
    tbl = ((u32 **)R_ctx)[ref >> 13];
    if (tbl == NULL) {
        return NULL;
    }
    return (const u16 *)((u8 *)tbl + ((ref & 0x1FFF) << 4));
}

/* Handler: textured quad (POLY_FT4, 0x28 bytes). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x8002060C
void RenderPolyHandler(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    const u16 *cmd = R_cmd;
    u8 *prim = R_prim;
    const u16 *uv;
    u32 u0, u1, u2, u3, t;
    u32 ir0, xy0, xy1, xy2, xy3, z1, z2, z3, z4;
    u64 mm;
    s32 max, min;

    LoadTriangleVertices(cmd[3], cmd[2], cmd[1]);
    GTE_RTPT();
    uv = GetPolyUv(flags & 0x1000);
    if (uv == NULL) {
        return;
    }
    GTE_NCLIP();
    PRIM_H(prim, 0xE, uv[1]);
    PRIM_H(prim, 0x16, uv[3]);
    if ((flags & 0x8000) && !CULL_OFF(4) && (s32)GTE_MFC2(24) < 0) {
        return;
    }
    u0 = uv[0]; u1 = uv[2]; u2 = uv[4]; u3 = uv[6];
    if (flags & 0x4000) {
        t = u0; u0 = u1; u1 = t;
        t = u2; u2 = u3; u3 = t;
    }
    PRIM_H(prim, 0xC, u0);
    PRIM_H(prim, 0x14, u1);
    PRIM_H(prim, 0x1C, u2);
    PRIM_H(prim, 0x24, u3);
    ir0 = GTE_MFC2(8);
    xy0 = GTE_MFC2(12);
    z1 = GTE_MFC2(17);
    xy1 = GTE_MFC2(13);
    z2 = GTE_MFC2(18);
    xy2 = GTE_MFC2(14);
    z3 = GTE_MFC2(19);
    t = cmd[0];
    GTE_LWC2(0, R_vtx + t);
    GTE_MTC2(1, R_vz[t]);
    GTE_RTPS();
    mm = GetMinMaxZ(z1, z2, z3);
    PRIM_W(prim, 0x8, xy0);
    PRIM_W(prim, 0x10, xy1);
    PRIM_W(prim, 0x20, xy2);
    z4 = GTE_MFC2(19);
    xy3 = GTE_MFC2(14);
    GTE_LWC2(6, colors);
    GTE_MTC2(8, ir0);
    max = (u32)mm;
    min = mm >> 32;
    if (max < (s32)z4) {
        max = z4;
    }
    GTE_DPCS();
    if ((s32)z4 < min) {
        min = z4;
    }
    max += ctx->zOff;
    min += ctx->zOff;
    if (!CULL_OFF(1) && min < (s32)ctx->zMin) {
        return;
    }
    if (!CULL_OFF(2) && IsQuadOffScreen(xy0, xy1, xy3, xy2) != 0) {
        return;
    }
    PRIM_W(prim, 0x18, xy3);
    PRIM_W(prim, 0x4, GTE_MFC2(22));
    prim[3] = 9;
    prim[7] = 0x2C | ((flags & 0x800) ? 2 : 0);
    SubdivideClosePrimitive(prim, R_ot + ((u32)max >> 5), flags, 0x28, 0, min);
}

/* Sets the three uv halfwords of the triangle at s7 from the four corners of the uv record: `flags` & 7 rotates, bit
 * 7 mirrors, bit 14 picks the other three corners (a triangle is half of the quad). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800207D0
void FillPolyTextureCoords(const u16 *uv, u32 flags)
{
    u32 t0 = uv[0], t1 = uv[2], t2 = uv[4], t3 = uv[6];
    u32 c0, c1, c2, c3;
    u32 rot = flags & 7;
    u8 *prim = R_prim;

    if (flags & 0x80) {
        switch (rot) {
        case 0:  c3 = t0; c2 = t1; c1 = t2; c0 = t3; break;
        case 1:  c0 = t0; c1 = t1; c3 = t2; c2 = t3; break;
        case 2:  c2 = t0; c3 = t1; c1 = t2; c0 = t3; break;
        default: c1 = t0; c2 = t1; c0 = t2; c3 = t3; break;
        }
    } else {
        switch (rot) {
        case 0:  c2 = t0; c0 = t1; c1 = t2; c3 = t3; break;
        case 1:  c3 = t0; c1 = t1; c2 = t2; c0 = t3; break;
        case 2:  c0 = t0; c2 = t1; c1 = t2; c3 = t3; break;
        default: c1 = t0; c0 = t1; c3 = t2; c2 = t3; break;
        }
    }
    if (flags & 0x4000) {
        if (flags & 0x80) {
            PRIM_H(prim, 0xC, c3);
            PRIM_H(prim, 0x14, c2);
            PRIM_H(prim, 0x1C, c1);
        } else {
            PRIM_H(prim, 0xC, c1);
            PRIM_H(prim, 0x14, c0);
            PRIM_H(prim, 0x1C, c3);
        }
    } else {
        PRIM_H(prim, 0xC, c0);
        PRIM_H(prim, 0x14, c1);
        PRIM_H(prim, 0x1C, c2);
    }
}

/* Handler: textured triangle (POLY_FT3, 0x20 bytes). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020934
void RenderPolyHandlerTextured(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    const u16 *cmd = R_cmd;
    u8 *prim = R_prim;
    const u16 *uv;
    u32 ir0, xy0, xy1, xy2, z1, z2, z3;
    u64 mm;
    s32 max, min;

    LoadTriangleVertices(cmd[2], cmd[1], cmd[0]);
    GTE_RTPT();
    uv = GetPolyUv(flags & 0x1000);
    if (uv == NULL) {
        return;
    }
    GTE_NCLIP();
    PRIM_H(prim, 0xE, uv[1]);
    PRIM_H(prim, 0x16, uv[3]);
    if ((flags & 0x8000) && !CULL_OFF(4) && (s32)GTE_MFC2(24) < 0) {
        return;
    }
    ir0 = GTE_MFC2(8);
    FillPolyTextureCoords(uv, flags);
    xy0 = GTE_MFC2(12);
    z1 = GTE_MFC2(17);
    xy1 = GTE_MFC2(13);
    z2 = GTE_MFC2(18);
    xy2 = GTE_MFC2(14);
    z3 = GTE_MFC2(19);
    mm = GetMinMaxZ(z1, z2, z3);
    PRIM_W(prim, 0x8, xy0);
    PRIM_W(prim, 0x10, xy1);
    PRIM_W(prim, 0x18, xy2);
    GTE_LWC2(6, colors);
    GTE_MTC2(8, ir0);
    max = (u32)mm + ctx->zOff;
    min = (mm >> 32) + ctx->zOff;
    GTE_DPCS();
    if (!CULL_OFF(1) && min < (s32)ctx->zMin) {
        return;
    }
    if (!CULL_OFF(2) && ClassifyScreenPoint(xy0, 0x140, 0xF0) != 0 && ClassifyScreenPoint(xy1, 0x140, 0xF0) != 0 &&
        ClassifyScreenPoint(xy2, 0x140, 0xF0) != 0) {
        return;
    }
    PRIM_W(prim, 0x4, GTE_MFC2(22));
    prim[3] = 7;
    prim[7] = 0x24 | ((flags & 0x800) ? 2 : 0);
    SubdivideClosePrimitive(prim, R_ot + ((u32)max >> 5), flags, 0x20, 4, min);
}

// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020A98
void RenderPolyHandler2(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    RenderPolyHandler(stk, ctx, colors, flags);
}

/* Handler: like RenderPolyHandler with the uv ref of the command moved by ctx->uvOff (animated textures). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020AA0
void RenderPolyHandlerUvOffset(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    u16 *cmd = R_cmd;
    u16 saved = cmd[4];

    cmd[4] = ctx->uvOff + saved;
    RenderPolyHandler(stk, ctx, colors, flags);
    cmd[4] = saved;
}

/* Handler: Gouraud textured quad (POLY_GT4, 0x34 bytes) with four colour words at `colors`. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020AE0
void RenderPolyHandlerQuad(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    const u16 *cmd = R_cmd;
    u8 *prim = R_prim;
    const u16 *uv;
    u32 u0, u1, u2, u3, t;
    u32 ir0, xy0, xy1, xy2, xy3, z1, z2, z3, z4;
    u64 mm;
    s32 max, min;

    LoadTriangleVertices(cmd[3], cmd[2], cmd[1]);
    GTE_RTPT();
    uv = GetPolyUv(flags & 0x1000);
    if (uv == NULL) {
        return;
    }
    GTE_NCLIP();
    PRIM_H(prim, 0xE, uv[1]);
    PRIM_H(prim, 0x1A, uv[3]);
    if ((flags & 0x8000) && !CULL_OFF(4) && (s32)GTE_MFC2(24) < 0) {
        return;
    }
    u0 = uv[0]; u1 = uv[2]; u2 = uv[4]; u3 = uv[6];
    if (flags & 0x4000) {
        t = u0; u0 = u1; u1 = t;
        t = u2; u2 = u3; u3 = t;
    }
    PRIM_H(prim, 0xC, u0);
    PRIM_H(prim, 0x18, u1);
    PRIM_H(prim, 0x24, u2);
    PRIM_H(prim, 0x30, u3);
    ir0 = GTE_MFC2(8);
    xy0 = GTE_MFC2(12);
    z1 = GTE_MFC2(17);
    xy1 = GTE_MFC2(13);
    z2 = GTE_MFC2(18);
    xy2 = GTE_MFC2(14);
    z3 = GTE_MFC2(19);
    t = cmd[0];
    GTE_LWC2(0, R_vtx + t);
    GTE_MTC2(1, R_vz[t]);
    GTE_RTPS();
    mm = GetMinMaxZ(z1, z2, z3);
    PRIM_W(prim, 0x8, xy0);
    PRIM_W(prim, 0x14, xy1);
    PRIM_W(prim, 0x2C, xy2);
    z4 = GTE_MFC2(19);
    xy3 = GTE_MFC2(14);
    {   /* TEMP DEBUG */
        static int dn; int yy0 = (s16)(xy0 >> 16), yy1 = (s16)(xy1 >> 16), yy2 = (s16)(xy2 >> 16), yy3 = (s16)(xy3 >> 16);
        if (dn < 6 && ((yy0 == -1) + (yy1 == -1) + (yy2 == -1) + (yy3 == -1)) >= 3) {
            int k; dn++;
            fprintf(stderr, "[dbgq] idx %d %d %d %d xy (%d,%d) (%d,%d) (%d,%d) (%d,%d) z %d %d %d %d%c", cmd[3], cmd[2], cmd[1], cmd[0], (s16)xy0, yy0, (s16)xy1, yy1, (s16)xy2, yy2, (s16)xy3, yy3, (int)z1, (int)z2, (int)z3, (int)z4, 10);
            for (k = 0; k < 4; k++) { int ix = cmd[3 - k]; fprintf(stderr, "   vtx[%d] = %d,%d  z %d%c", ix, (s16)R_vtx[ix], (s16)(R_vtx[ix] >> 16), (s16)R_vz[ix], 10); }
        }
    }
    GTE_LWC2(20, colors);
    GTE_LWC2(21, colors + 1);
    GTE_LWC2(22, colors + 2);
    GTE_MTC2(8, ir0);
    max = (u32)mm;
    min = mm >> 32;
    if (max < (s32)z4) {
        max = z4;
    }
    GTE_DPCT();
    if ((s32)z4 < min) {
        min = z4;
    }
    max += ctx->zOff;
    min += ctx->zOff;
    if (!CULL_OFF(1) && min < (s32)ctx->zMin) {
        return;
    }
    GTE_LWC2(6, colors + 3);
    PRIM_W(prim, 0x4, GTE_MFC2(20));
    PRIM_W(prim, 0x10, GTE_MFC2(21));
    PRIM_W(prim, 0x1C, GTE_MFC2(22));
    GTE_DPCS();
    if (!CULL_OFF(2) && IsQuadOffScreen(xy0, xy1, xy3, xy2) != 0) {
        return;
    }
    PRIM_W(prim, 0x20, xy3);
    PRIM_W(prim, 0x28, GTE_MFC2(22));
    prim[3] = 0xC;
    prim[7] = 0x3C | ((flags & 0x800) ? 2 : 0);
    SubdivideClosePrimitive(prim, R_ot + ((u32)max >> 5), flags, 0x34, 8, min);
}

/* Handler: Gouraud quad whose four colours come from the colour index table (four bytes per command). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020CCC
void RenderPolyHandlerColourIndexed(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    u32 col[4];
    u32 packed = ctx->colIdx[R_op & 0x7F];
    const u32 *tbl = ctx->colors;

    col[2] = tbl[packed & 0xFF];
    col[3] = tbl[(packed >> 8) & 0xFF];
    col[1] = tbl[(packed >> 16) & 0xFF];
    col[0] = tbl[(packed >> 24) & 0xFF];
    RenderPolyHandlerQuad(stk, ctx, col, flags);
}

/* Handler: Gouraud quad with random brightness (flicker) and the vertices' y moved by a wave table. The command's four
 * vertices are copied (x/y and z) to the stack, jittered, and drawn through RenderPolyHandlerQuad with a fake command
 * 0, 1, 2, 3 (SubdividedFakeCommand). `flags` & 7 selects the row of the vertex order table behind the fake command. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020D7C
void RenderPolyHandlerSubdivided(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    u32 col[4];
    s32 xy[4];
    u16 z[4];
    u16 *oldCmd = R_cmd;
    u16 *oldZ = R_vz;
    s32 *oldVtx = R_vtx;
    const u8 *order = (const u8 *)SubdividedFakeCommand + 0xC + (flags & 7) * 4;
    u16 uvRef = R_cmd[4];
    int i, v;

    for (i = 0; i < 4; i++) {
        v = (GetRandomNumber() & 0xF) + 0x1E;
        col[i] = v | (v << 8) | (v << 16);
    }
    for (i = 0; i < 4; i++) {
        xy[i] = R_vtx[R_cmd[i]];
        z[i] = R_vz[R_cmd[i]];
    }
    for (i = 0; i < 4; i++) {
        ((s16 *)&xy[order[i] & 3])[1] += GlobalByteTable[VAR_SINE_WATER0 + i] - 0x80;
    }
    SubdividedFakeCommand[4] = uvRef;
    R_vtx = xy;
    R_vz = z;
    R_cmd = SubdividedFakeCommand;
    RenderPolyHandlerQuad(stk, ctx, col, flags);
    R_cmd = oldCmd;
    R_vz = oldZ;
    R_vtx = oldVtx;
}

/* Sets the texture window of the DR_TWIN at s7 to the box of the uv record `rec` (u0/v0 .. u1/v2); no record: the
 * whole 256x256 page. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020ED0
void SetDrawAreaFromRecord(const u8 *rec)
{
    Rect r;

    if (rec != NULL) {
        r.x = rec[0];
        r.y = rec[1];
        r.w = rec[4] - rec[0] + 1;
        r.h = rec[9] - rec[1] + 1;
    } else {
        r.x = 0;
        r.y = 0;
        r.w = 0xFF;
        r.h = 0xFF;
    }
    SetTexWindow(R_prim, &r);
}

/* Handler: textured quad (like RenderPolyHandler) whose v coordinates scroll with GlobalByteTable and that is wrapped in two
 * DR_TWIN primitives: the texture window of the uv record before it, the full page after it. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80020F78
void RenderPolyHandlerScrolling(u32 *stk, RenderCtx *ctx, const u32 *colors, u32 flags)
{
    const u16 *cmd = R_cmd;
    u8 *prim = R_prim;
    const u16 *uv;
    u32 u0, u1, u2, u3, t, scroll;
    u32 ir0, xy0, xy1, xy2, xy3, z1, z2, z3, z4;
    u64 mm;
    s32 max, min;
    u32 *ot;
    u8 *end;

    LoadTriangleVertices(cmd[3], cmd[2], cmd[1]);
    GTE_RTPT();
    uv = GetPolyUv(flags & 0x1000);
    if (uv == NULL) {
        return;
    }
    GTE_NCLIP();
    PRIM_H(prim, 0xE, uv[1]);
    PRIM_H(prim, 0x16, uv[3]);
    u0 = uv[0]; u1 = uv[2]; u2 = uv[4]; u3 = uv[6];
    if (flags & 0x4000) {
        t = u0; u0 = u1; u1 = t;
        t = u2; u2 = u3; u3 = t;
    }
    scroll = (((0x1F - (s8)GlobalByteTable[0xD]) << (flags & 7)) & 0x1F) << 8;
    u0 = (u0 & 0xFF) | ((u0 & 0xFF00) + scroll);
    u1 = (u1 & 0xFF) | ((u1 & 0xFF00) + scroll);
    u2 = (u2 & 0xFF) | ((u2 & 0xFF00) + scroll);
    u3 = (u3 & 0xFF) | ((u3 & 0xFF00) + scroll);
    PRIM_H(prim, 0xC, u0);
    PRIM_H(prim, 0x14, u1);
    PRIM_H(prim, 0x1C, u2);
    PRIM_H(prim, 0x24, u3);
    if ((flags & 0x8000) && !CULL_OFF(4) && (s32)GTE_MFC2(24) < 0) {
        return;
    }
    ir0 = GTE_MFC2(8);
    xy0 = GTE_MFC2(12);
    z1 = GTE_MFC2(17);
    xy1 = GTE_MFC2(13);
    z2 = GTE_MFC2(18);
    xy2 = GTE_MFC2(14);
    z3 = GTE_MFC2(19);
    t = cmd[0];
    GTE_LWC2(0, R_vtx + t);
    GTE_MTC2(1, R_vz[t]);
    GTE_RTPS();
    mm = GetMinMaxZ(z1, z2, z3);
    PRIM_W(prim, 0x8, xy0);
    PRIM_W(prim, 0x10, xy1);
    PRIM_W(prim, 0x20, xy2);
    z4 = GTE_MFC2(19);
    xy3 = GTE_MFC2(14);
    GTE_LWC2(6, colors);
    GTE_MTC2(8, ir0);
    max = (u32)mm;
    min = mm >> 32;
    if (max < (s32)z4) {
        max = z4;
    }
    GTE_DPCS();
    if ((s32)z4 < min) {
        min = z4;
    }
    max += ctx->zOff;
    min += ctx->zOff;
    if (!CULL_OFF(1) && min < (s32)ctx->zMin) {
        return;
    }
    if (!CULL_OFF(2) && IsQuadOffScreen(xy0, xy1, xy3, xy2) != 0) {
        return;
    }
    PRIM_W(prim, 0x18, xy3);
    PRIM_W(prim, 0x4, GTE_MFC2(22));
    prim[3] = 9;
    prim[7] = 0x2C | ((flags & 0x800) ? 2 : 0);
    ot = R_ot + ((u32)max >> 5);
    R_prim = prim + 0x28;
    SetDrawAreaFromRecord(NULL);
    LinkPrimToOt(R_prim, ot, 0);
    LinkPrimToOt(prim, ot, 0);
    R_prim += 0xC;
    end = R_prim + 0xC;
    SetDrawAreaFromRecord((const u8 *)uv);
    LinkPrimToOt(R_prim, ot, 0);
    ctx->prim = end;
}

/* ---- primitive subdivision (SubdividePolyA here, the other routines in text_a2.c; helpers in render_sub.h) ---- */
/* Gouraud textured quad (POLY_GT4, 0x34 bytes, 13 words) -> (1 << level)^2 quads. */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x800211D8
u32 SubdividePolyA(u8 *prim, u32 *ot, u32 level)
{
    GridVtx *g = SUB_GRID;
    int lv, step, half, row, col, n, c, rowSkip;
    GridVtx *p0, *p1, *p2, *p3;
    u32 words, link;
    u8 code = prim[7];
    u16 tpage = *(u16 *)(prim + 0x1A), clut = *(u16 *)(prim + 0xE);

    SUB_LOAD_RGB(&g[0], prim, 0x8, 0xC, 0x4);
    SUB_LOAD_RGB(&g[4], prim, 0x14, 0x18, 0x10);
    SUB_LOAD_RGB(&g[20], prim, 0x20, 0x24, 0x1C);
    SUB_LOAD_RGB(&g[24], prim, 0x2C, 0x30, 0x28);
    SUB_REFINE_QUAD(level, SUB_MID_UVRGB);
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
            *(u32 *)(prim + 0x4) = p0->rgb;
            SUB_STORE(p0, prim, 0x8, 0xC);
            *(u32 *)(prim + 0x10) = p1->rgb;
            SUB_STORE(p1, prim, 0x14, 0x18);
            *(u32 *)(prim + 0x1C) = p2->rgb;
            SUB_STORE(p2, prim, 0x20, 0x24);
            *(u32 *)(prim + 0x28) = p3->rgb;
            SUB_STORE(p3, prim, 0x2C, 0x30);
            p0 += c; p1 += c; p2 += c; p3 += c;
            prim[7] = code;
            *(u16 *)(prim + 0xE) = clut;
            *(u16 *)(prim + 0x1A) = tpage;
            words += 0xD;
            link = *ot & 0xFFFFFF;
            *(u32 *)prim = 0x0C000000 | link;
            *ot = (u32)(uptr)prim & 0xFFFFFF;
            prim += 0x34;
        }
        p0 += rowSkip; p1 += rowSkip; p2 += rowSkip; p3 += rowSkip;
    }
    return words;
}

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
            *ot = (u32)(uptr)prim & 0xFFFFFF;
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
            *ot = (u32)(uptr)prim & 0xFFFFFF;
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
            *ot = (u32)(uptr)prim & 0xFFFFFF;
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
            *ot = (u32)(uptr)prim & 0xFFFFFF;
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
            *ot = (u32)(uptr)prim & 0xFFFFFF;
            prim += 0x20;
        }
        r0 += rowSkip;
        r1 += rowSkip;
        r2 += rowSkip;
    }
    return words;
}
