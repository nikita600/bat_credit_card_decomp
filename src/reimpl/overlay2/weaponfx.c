/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800CD3E4-0x800CF09C: hypothetical source file overlay2/weaponfx.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/weaponfx.h"
#include "core/maths.h"
#include "core/memory.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "overlay2/particlepool.h"
#include "overlay2/particles.h"

// 0x800CD3E4
/* Draws a screen aligned textured quad (GPU code 0x2E, length 9) at (x, y): the corners come from the texture record `tex`
 * (u0 / v0 at +0 / +1, u1 / v1 at +4 / +9, uv words at +0, +4, halfwords +8 / +0xC), its size is the record's size times `scale` /
 * 4096, the colour is `col` times `bright` / 4096. The primitive goes to the first slot of the ordering table CurrentOrderingTable. Nothing
 * is drawn when the primitive buffer is nearly full. */
void DrawScreenQuad(s32 x, s32 y, const u8 *tex, u32 bright_, u32 scale_, const u8 *col)
{
    u8 *prim = (u8 *)PrimitiveBufferCursor;
    u32 scale = scale_ & 0xFFFF;
    u32 bright = bright_ & 0xFFFF;
    s32 dw, dh;
    u8 *ot;

    if (!(PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd)) {
        return;
    }
    PrimitiveBufferCursor = PrimitiveBufferCursor + 0x28;
    PrimitiveCount = PrimitiveCount + 1;
    dw = (tex[4] - tex[0]) * scale;
    dh = (tex[9] - tex[1]) * scale;
    FLD32(prim, 0xC) = FLD32(tex, 0);
    FLD32(prim, 0x14) = FLD32(tex, 4);
    FLD32(prim, 0x1C) = FLD16(tex, 8);
    FLD32(prim, 0x24) = FLD16(tex, 0xC);
    FLD16(prim, 8) = x;
    FLD16(prim, 0xA) = y;
    FLD16(prim, 0x12) = y;
    FLD16(prim, 0x18) = x;
    FLD16(prim, 0x10) = x + (dw >> 12);
    FLD16(prim, 0x20) = x + (dw >> 12);
    FLD16(prim, 0x1A) = y + (dh >> 12);
    FLD16(prim, 0x22) = y + (dh >> 12);
    prim[4] = (col[0] * bright) >> 12;
    prim[5] = (col[1] * bright) >> 12;
    prim[3] = 9;
    prim[7] = 0x2E;
    prim[6] = (col[2] * bright) >> 12;
    ot = (u8 *)CurrentOrderingTable;
    FLD32(prim, 0) = (FLD32(prim, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
    FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim & 0xFFFFFF);
}

// 0x800CD558
/* Screen space spiral effect around the centre (0xA0, 0x78) of the screen: for the point `v` (x, y halfwords; ignored outside -0x20
 * .. 0x160) six rings are stepped; each ring moves the point along the ray from the centre by a pseudo random distance
 * (angle table SineTable, phase D_800D25AA, index modulo 400) and draws a flare quad (DrawScreenQuad) with texture
 * D_800D25AC[ring] and a colour from the wave table. `bright` is the overall brightness. */
void DrawFlareSpiral(s16 *v, int bright)
{
    s32 x = v[0];
    s32 fp, s4, s2;
    s32 a1, a3, t, k;
    u8 *tex;
    s16 *s0;
    s32 s5;
    u8 col[4];
    s32 nx, ny;
    s32 idx;

    if (x < -0x20 || x > 0x160) {
        return;
    }
    fp = x - 0xA0;
    s4 = v[1] - 0x78;
    s2 = SquareRoot0(fp * fp + s4 * s4);
    if (s2 == 0) {
        return;
    }
    tex = (u8 *)GetTextureOffset(6);
    s0 = (s16 *)(D_800D25AA);
    s5 = 0xA;
    for (k = 5;; k--) {
        a1 = s4 * 3 + fp * 2 + *s0;
        if (a1 < 0) {
            a1 = -a1;
        }
        a1 = a1 % 400 - 0xC8;
        nx = fp * a1 / s2 + 0xA0;
        ny = s4 * a1 / s2 + 0x78;
        v[0] = nx;
        v[1] = ny;
        t = ((a1 - s2) * SineTable[(a1 * 9 + *s0) & 0xFFF]);
        if (t < 0) {
            t = -t;
        }
        a3 = t >> 7;
        col[0] = (SineTable[(a1 * 10 + *s0) & 0xFFF] >> 8) + 0x20;
        col[1] = (SineTable[(a1 * 17 + *s0) & 0xFFF] >> 8) + 0x20;
        col[2] = (SineTable[(a1 * 29 + *s0) & 0xFFF] >> 8) + 0x20;
        if (a3 != 0) {
            idx = *(s16 *)((u8 *)D_800D25AC + s5);
            DrawScreenQuad((s16)v[0], (s16)v[1], tex + idx * 16, bright & 0xFFFF, a3 & 0xFFFF, col);
        }
        s0 = (s16 *)((u8 *)s0 - 2);
        s5 -= 2;
        if (k == 0) {
            break;
        }
    }
}

// 0x800CD850
/* Projects the world position `pos` to the screen with the camera matrix (relative to the camera, GTE RotTransPers) and, when it lies
 * in front of the camera and within x -0x20 .. 0x160, runs the flare effect (DrawFlareSpiral) at that screen point with brightness `bright`. */
void DrawFlareAtWorldPos(u8 *pos, int bright)
{
    s16 sv[4];
    s32 sxy[2];
    s32 p, flag;
    long r;

    PushMatrix();
    sv[0] = FLD32(pos, 0) - RenderCameraPosition[0];
    sv[1] = FLD32(pos, 4) - RenderCameraPosition[1];
    sv[2] = FLD32(pos, 8) - RenderCameraPosition[2];
    TransMatrix(DefaultCameraMatrix, ZeroVector);
    SetRotMatrix(DefaultCameraMatrix);
    SetTransMatrix(DefaultCameraMatrix);
    r = RotTransPers((void *)sv, sxy, &p, &flag);
    PopMatrix();
    if (r > 0 && (u16)(((u16 *)sxy)[0] + 0x20) < 0x181) {
        DrawFlareSpiral((s16 *)sxy, (s16)bright);
    }
}

// 0x800CD93C
/* Particle update: on the first frame only marks it initialised; afterwards (flag 2) the size shrinks to three quarters (+1) and the
 * green / blue colour fades by 0x10 per frame. Returns 1. */
u32 ParticleShrinkFade(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 4;
        return 1;
    }
    FLD16(p, 0x2A) = f | 2;
    FLD16(p, 0x10) = ((s16)FLD16(p, 0x10) * 3) >> 2;
    FLD16(p, 0x12) = ((s16)FLD16(p, 0x12) * 3) >> 2;
    p[0x19] = p[0x19] - 0x10;
    p[0x1A] = p[0x1A] - 0x10;
    FLD16(p, 0x10) = FLD16(p, 0x10) + 1;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 1;
    return 1;
}

// 0x800CD9C0
/* State function of the muzzle flash / gadget spark effect (probably) attached to the owner actor (+0x4C): state 3 loads the texture
 * offset of page 6 and clears the list; every frame the particle list is aged and refilled from a table of 8 byte offsets chosen by
 * the game mode AreaVariant (2 = alternative set) and the difficulty EffectModeBits & 3 (no effect for the other difficulties: returns 2).
 * The offsets are rotated by the owner's yaw (or by the player's target orientation when he aims, flag 4), producing per entry a flash
 * particle (texture 0x3F, colour 0xB4..0xF3, halved without the aiming boost) and, when the aim flag is set, two spark particles
 * (texture 0x20..0x27, size 0x40 x 0x100/0x180) that are copied to each other. State 0x19 waits for the list to run out and returns 2.
 * The list is drawn with ParticleShrinkFade and DrawParticleChain. Returns 0 (running) or 2 (done). */
u32 MuzzleFlashState(FileSlot *f)
{
    u8 *s7 = (u8 *)FLD32(f, 0x38);
    u8 *s4 = (u8 *)FLD32(s7, 0x4C);
    u8 *s5 = s7 + 0x58;
    u32 st = FLD16(f, 0x32);
    u8 *tbl;
    u32 n;
    u32 diff;
    u8 mat[32];
    u8 mat2[32];
    s16 sv[4];
    s16 ang[4];
    u16 yaw;
    u8 *s1, *s6, *s2, *s0, *s1p;
    u32 fp, i;
    s32 z;

    if (st == 0x19) {
        if (FLD32(s7, 0x58) != 0) {
            goto draw;
        }
        return 2;
    }
    if (st < 0x1A && st == 3) {
        FLD32(s7, 0x38) = (u32)GetTextureOffset(6);
        FLD16(f, 0x32) = 0x1A;
        ClearParticleList(s5);
    }
    AgeParticleChain(s5);
    diff = EffectModeBits[0] & 3;
    if (AreaVariant[0] == 2) {
        if (diff == 0) {
            tbl = D_800D25E8;
            n = 1;
        } else if (diff == 1) {
            tbl = D_800D2648;
            n = 1;
        } else {
            return 2;
        }
    } else {
        if (diff == 0) {
            tbl = D_800D25B8;
            n = 6;
        } else if (diff == 2) {
            tbl = D_800D2618;
            n = 2;
        } else {
            return 2;
        }
    }
    yaw = FLD16(s4, 0x12);
    BuildRotationMatrix(s4 + 0x10, mat);
    s1 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    s6 = NULL;
    if (FLD32(s7, 0x3C) != 0 || !(FLD32(s1, 0x58) & 4)) {
        fp = 1;
    } else {
        s6 = (u8 *)FLD32((u8 *)FLD32(s1, 0x4C), 0x38);
        ang[0] = FLD16(s6, 0x38);
        ang[1] = FLD16(s6, 0x3A);
        ang[2] = FLD16(s6, 0x3C);
        ang[0] = (-ang[0]) & 0xFFF;
        BuildRotationMatrix(ang, mat2);
        MulMatrix(mat, mat2);
        fp = (s16)FLD16(s1, 0x56) > 0;
    }
    s2 = (u8 *)FLD32(s5, 0);
    for (i = 0; i < n; i++) {
        sv[0] = FLD16(tbl, i * 8);
        sv[1] = FLD16(tbl, i * 8 + 2);
        sv[2] = FLD16(tbl, i * 8 + 4);
        if (FLD32(s7, 0x3C) != 0) {
            z = (s16)FLD16((u8 *)FLD32(s4, 0x38), 0x20);
            sv[2] = sv[2] + z / 3;
        }
        s0 = s2;
        if (s2 != NULL) {
            s2 = (u8 *)FLD32(s2, 0x24);
        } else {
            s0 = (u8 *)AllocParticle((Actor *)s4, s5);
        }
        if (s0 != NULL) {
            FLD16(s0, 8) = 0;
            FLD16(s0, 0xA) = 0;
            FLD16(s0, 0xC) = 0;
            FLD16(s0, 0x1C) = 0;
            FLD16(s0, 0x1E) = 0;
            FLD16(s0, 0x20) = 0;
            s0[0x18] = (GetRandomNumber() & 0x3F) + 0xB4;
            s0[0x19] = (GetRandomNumber() & 0x3F) + 0xB4;
            s0[0x1A] = 0x80;
            if ((fp & 0xFFFF) == 0) {
                s0[0x18] = s0[0x18] >> 1;
                s0[0x1A] = s0[0x1A] >> 1;
                s0[0x19] = s0[0x19] >> 1;
            }
            FLD16(s0, 0x10) = 0x80;
            FLD16(s0, 0x12) = 0x80;
            FLD16(s0, 0xC) = GetRandomNumber() & 0xFFF;
            s0[0x29] = 0x3F;
            FLD16(s0, 0x2A) = 0;
            s0[0x28] = 3;
            ApplyMatrixSV(mat, sv, s0);
        }
        if ((fp & 0xFFFF) != 0) {
            s0 = s2;
            if (s0 != NULL) {
                s2 = (u8 *)FLD32(s0, 0x24);
                s1p = s2;
            } else {
                s0 = (u8 *)AllocParticle((Actor *)s4, s5);
                s1p = s2;
            }
            if (s1p != NULL) {
                s2 = (u8 *)FLD32(s1p, 0x24);
            } else {
                s1p = (u8 *)AllocParticle((Actor *)s4, s5);
            }
            if (s0 != NULL) {
                if (s1p == NULL) {
                    FLD16(s0, 0x1C) = 0;
                    s0[0x28] = 0;
                } else {
                    u32 c;

                    FLD16(s0, 0x1C) = 0;
                    FLD16(s0, 0x1E) = 0;
                    FLD16(s0, 0x20) = 0;
                    FLD16(s1p, 0x1C) = 0;
                    FLD16(s1p, 0x1E) = 0;
                    FLD16(s1p, 0x20) = 0;
                    c = (GetRandomNumber() & 0x3F) | 0x80;
                    s0[0x18] = c;
                    s1p[0x18] = c;
                    c = (GetRandomNumber() & 0x3F) | 0x80;
                    s0[0x19] = c;
                    s1p[0x19] = c;
                    s0[0x1A] = 0x80;
                    s1p[0x1A] = 0x80;
                    c = (GetRandomNumber() & 7) | 0x20;
                    s0[0x29] = c;
                    s1p[0x29] = c;
                    FLD16(s0, 0x2A) = 1;
                    FLD16(s1p, 0x2A) = 1;
                    s0[0x28] = 3;
                    s1p[0x28] = 3;
                    {
                        u32 hgt;

                        if (s6 != NULL && (FLD16(s6, 0x116) & 0x4000)) {
                            hgt = 0x180;
                            sv[2] = sv[2] - 0x16D;
                        } else {
                            hgt = 0x100;
                            sv[2] = sv[2] - 0xDB;
                        }
                        FLD16(s0, 0x10) = 0x40;
                        FLD16(s1p, 0x10) = 0x40;
                        FLD16(s0, 0x12) = hgt;
                        FLD16(s1p, 0x12) = hgt;
                    }
                    ApplyMatrixSV(mat, sv, s0);
                    FLD16(s1p, 0) = FLD16(s0, 0);
                    FLD16(s1p, 2) = FLD16(s0, 2);
                    FLD16(s1p, 4) = FLD16(s0, 4);
                    FLD16(s0, 8) = 0;
                    FLD16(s0, 0xA) = yaw + 0x400;
                    FLD16(s0, 0xC) = 0x400;
                    FLD16(s1p, 8) = 0x400;
                    FLD16(s1p, 0xA) = 0;
                    FLD16(s1p, 0xC) = 0x1000 - yaw;
                }
            }
        }
    }
draw:
    UpdateParticleChain(s5, (u32 (*)(Particle *))ParticleShrinkFade);
    DrawParticleChain((Actor *)s4, (void *)FLD32(s7, 0x38), s5);
    return 0;
}

// 0x800CDF24
/* Creates the muzzle flash effect object for the owner actor `owner` with the parameter `param` (stored in +0x3C of its block, the owner
 * in +0x4C): not while GameFlags has bit 0x40; takes a slot with the state function MuzzleFlashState (class 0x1100), state 3, and links it
 * into the list EffectSlotList. Returns the slot, or NULL. */
FileSlot *CreateMuzzleFlash(void *owner, int param_)
{
    u32 param = param_;
    FileSlot *s;
    u8 *blk;

    if (GameFlags & 0x40) {
        return NULL;
    }
    s = AllocFileSlot(NULL, -1);
    if (s == NULL) {
        return NULL;
    }
    FLD32(s, 8) = (u32)MuzzleFlashState;
    FLD16(s, 0x36) = (u8)FLD16(s, 0x36) | 0x1100;
    blk = (u8 *)FLD32(s, 0x38);
    FLD32(blk, 0x3C) = param & 0xFFFF;
    FLD32(blk, 0x4C) = (u32)owner;
    FLD16(s, 0x32) = 3;
    InsertSlotAtFront(EffectSlotList[0], s);
    return s;
}

// 0x800CDFCC
/* Ends the muzzle flash effect of the owner actor: finds the object of class 0x1100 in the list EffectSlotList whose owner (+0x4C) is
 * `owner` and sets it to state 0x19. */
void EndMuzzleFlash(void *owner)
{
    FileSlot *n = RewindListCursor(EffectSlotList[0]);

    while (n != NULL) {
        if ((FLD16(n, 0x36) & 0xFF00) == 0x1100 && FLD32((u8 *)FLD32(n, 0x38), 0x4C) == (u32)owner) {
            FLD16(n, 0x32) = 0x19;
            return;
        }
        n = AdvanceListCursor(EffectSlotList[0]);
    }
}

// 0x800CE06C
/* Particle update: marks it initialised on the first frame; afterwards the size shrinks by 0x15 per frame and the colour fades
 * (red -6, green -3, blue -0x12). Returns 1. */
u32 ParticleShrinkFade2(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 4;
        return 1;
    }
    FLD16(p, 0x12) = FLD16(p, 0x12) - 0x15;
    p[0x18] = p[0x18] - 6;
    FLD16(p, 0x10) = FLD16(p, 0x10) - 0x15;
    p[0x1A] = p[0x1A] - 0x12;
    p[0x19] = p[0x19] - 3;
    return 1;
}

// 0x800CE0D0
/* State function of the player's weapon glow effect (probably): the object follows the player's position; state 3 clears the list
 * (state 0x1A); every frame, unless the weapon halfword id is 0x43 / 0x44, it creates a glow particle (texture 0x3F, size 0xAA,
 * colour about (0x32, 0x1E, 0x96), life 8, flags 0x202) at each of the six weapon points whose bit is set in the halfword 0x11B8 of the
 * player record, ages the list with ParticleShrinkFade2 and draws it. State 0x19 waits for the list to run out. Returns 0 (running) or 2. */
u32 WeaponGlowState(FileSlot *f)
{
    u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *rec = (u8 *)FLD32(pl, 0x68);
    u8 *list = obj + 0x58;
    u32 st;
    u32 i;
    u8 *p, *src, *w;
    void *tex;

    FLD32(obj, 0) = FLD32(pl, 0);
    FLD32(obj, 4) = FLD32(pl, 4);
    FLD32(obj, 8) = FLD32(pl, 8);
    st = FLD16(f, 0x32);
    if (st == 0x19) {
        goto draw;
    }
    if (st < 0x1A && st == 3) {
        ClearParticleList(list);
        FLD16(f, 0x32) = 0x1A;
    }
    FLD32(obj, 0x38) = (u32)GetTextureOffset(6);
    w = (u8 *)FLD32(rec, 0x14);
    if (w == NULL) {
        goto draw;
    }
    if ((u32)(FLD16(w, 0) - 0x43) < 2) {
        goto draw;
    }
    for (i = 0; i < 6; i++) {
        u32 bit = 1u << i;

        if ((FLD16((u8 *)FLD32(pl, 0x68), 0x11B8) & bit) == (bit & 0xFFFF)) {
            p = (u8 *)AllocParticle((Actor *)obj, list);
            if (p != NULL) {
                src = rec + 0x10F8 + i * 16;
                FLD16(p, 0) = FLD32(src, 0) - FLD32(obj, 0);
                FLD16(p, 2) = FLD32(src, 4) - FLD32(obj, 4);
                FLD16(p, 0x12) = 0xAA;
                FLD16(p, 0x10) = 0xAA;
                FLD16(p, 0x1C) = 0;
                FLD16(p, 0x1E) = 0;
                FLD16(p, 0x20) = 0;
                FLD16(p, 8) = 0;
                FLD16(p, 0xA) = 0;
                FLD16(p, 0xC) = 0;
                p[0x29] = 0x3F;
                FLD16(p, 4) = FLD32(src, 8) - FLD32(obj, 8);
                p[0x18] = (GetRandomNumber() & 0x1F) + 0x32;
                p[0x19] = (GetRandomNumber() & 0x1F) + 0x1E;
                p[0x1A] = (GetRandomNumber() & 0x1F) + 0x96;
                p[0x28] = 8;
                FLD16(p, 0x22) = i;
                FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x202;
            }
        }
    }
draw:
    tex = GetTextureOffset(6);
    UpdateParticleChain(list, (u32 (*)(Particle *))ParticleShrinkFade2);
    DrawParticleChain((Actor *)obj, tex, list);
    return 0;
}

// 0x800CE304
/* Particle update, bright flicker: the first frame sets texture 0x3E, size 0x80, life 8, flags 6 and clears the angles and velocity;
 * every frame the colour is (0x80 + rand & 0x7F) * life / 8 per channel. Returns 1. */
u32 ParticleBrightFlicker(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x29] = 0x3E;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x28] = 8;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 6;
    }
    p[0x18] = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p[0x28] / 8;
    p[0x19] = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p[0x28] / 8;
    p[0x1A] = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p[0x28] / 8;
    return 1;
}

// 0x800CE404
/* State function of a ring of three orbiting sparks around the owner actor (+0x4C of the block): the three particles orbit at 120
 * degree spacing with the two phases (+0x3C / +0x40) advancing by 0x15E / 0x1C2 per frame; each frame it creates the particles
 * (AllocParticle) with x / z from the sine table / 16 and y from the second phase. The list is aged with ParticleBrightFlicker and drawn. State
 * 0x19 ends when the list head is NULL or outside the pool (returns 2). Returns 0 or 2. */
u32 OrbitingSparksState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s4 = (u8 *)FLD32(s0, 0x4C);
    u8 *s3 = s0 + 0x58;
    u32 st = FLD16(f, 0x32);
    u8 *p;
    u8 *head;
    s32 i, a0, ang;

    FLD32(s0, 0x38) = (u32)GetTextureOffset(6);
    if (st == 0x19) {
        head = (u8 *)FLD32(s0, 0x58);
        if (head == NULL) {
            return 2;
        }
        if (head < ParticlePool || head > ParticlePool + 0x15D4) {
            return 2;
        }
        goto draw;
    }
    if (st != 0x1A) {
        ClearParticleList(s3);
        FLD16(f, 0x32) = 0x1A;
        FLD32(s0, 0x3C) = GetRandomNumber() & 0xFFF;
        FLD32(s0, 0x40) = GetRandomNumber() & 0xFFF;
    }
    FLD32(s0, 0x3C) = FLD32(s0, 0x3C) + 0x15E;
    FLD32(s0, 0x40) = FLD32(s0, 0x40) + 0x1C2;
    for (i = 0; (s8)i < 3; i++) {
        p = AllocParticle((Actor *)s4, s3);
        if (p != NULL) {
            a0 = (s32)((u32)i << 24) >> 12;
            a0 = a0 / 3;
            ang = (a0 + (s32)FLD32(s0, 0x3C)) & 0xFFF;
            FLD16(p, 0) = SineTable[ang] >> 4;
            FLD16(p, 4) = SineTable[(ang + 0x400) & 0xFFF] >> 4;
            FLD16(p, 2) = SineTable[(a0 + (s32)FLD32(s0, 0x40)) & 0xFFF] >> 4;
        }
    }
draw:
    UpdateParticleChain(s3, (u32 (*)(Particle *))ParticleBrightFlicker);
    DrawParticleChain((Actor *)s4, (void *)FLD32(s0, 0x38), s3);
    return 0;
}

// 0x800CE5FC
/* Creates the spark ring effect object for the owner actor `owner` (state function OrbitingSparksState, class 0x1300, owner in +0x4C of its
 * block) and links it into the list EffectSlotList. Returns the slot, or NULL. */
FileSlot *CreateOrbitingSparks(void *owner)
{
    FileSlot *s = AllocFileSlot(NULL, -1);
    u8 *blk;

    if (s == NULL) {
        return NULL;
    }
    FLD32(s, 8) = (u32)OrbitingSparksState;
    FLD16(s, 0x36) = (u8)FLD16(s, 0x36) | 0x1300;
    blk = (u8 *)FLD32(s, 0x38);
    FLD32(blk, 0x4C) = (u32)owner;
    InsertSlotAtFront(EffectSlotList[0], s);
    return s;
}

// 0x800CE678
/* Ends the spark ring effect of the owner actor: finds the class 0x1300 object of the list EffectSlotList whose owner (+0x4C) is `owner` and
 * sets it to state 0x19. */
void EndOrbitingSparks(void *owner)
{
    FileSlot *n = RewindListCursor(EffectSlotList[0]);

    while (n != NULL) {
        if ((FLD16(n, 0x36) & 0xFF00) == 0x1300 && FLD32((u8 *)FLD32(n, 0x38), 0x4C) == (u32)owner) {
            FLD16(n, 0x32) = 0x19;
            return;
        }
        n = AdvanceListCursor(EffectSlotList[0]);
    }
}

// 0x800CE718
/* State function of the player's shadow-trail / charge glow (probably): the object follows the player's position; each frame (except
 * state 0x19) it creates a grey particle at the player (AllocParticle, flags 2); when the player's halfword 0x90 reaches 0 the state goes
 * to 0x19. The list is aged with ParticleFallingEmber and drawn at the player's record point (+0x1158, y - 0x100). State 0x19 ends when the
 * list is empty (returns 2). Returns 0 or 2. */
u32 PlayerGlowState(FileSlot *f)
{
    u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s3 + 0x58;
    u8 *s4 = (u8 *)FLD32(pl, 0x68);
    u32 st = FLD16(f, 0x32);
    u8 *p;
    s32 pos[3];

    if (st == 0x19) {
        if (FLD32(s3, 0x58) == 0) {
            return 2;
        }
        goto draw;
    }
    if (st < 0x1A && st == 3) {
        ClearParticleList(s2);
        FLD32(s3, 0x38) = (u32)GetTextureOffset(6);
        FLD16(f, 0x32) = 0x1A;
    }
    p = AllocParticle((Actor *)pl, s2);
    if (p != NULL) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 2;
    }
    if (FLD16(pl, 0x90) == 0) {
        FLD16(f, 0x32) = 0x19;
    }
draw:
    UpdateParticleChain(s2, (u32 (*)(Particle *))ParticleFallingEmber);
    pos[0] = FLD32(s4, 0x1158);
    pos[1] = FLD32(s4, 0x115C) - 0x100;
    pos[2] = FLD32(s4, 0x1160);
    DrawParticleChain((Actor *)pos, (void *)FLD32(s3, 0x38), s2);
    return 0;
}

// 0x800CE87C
/* Creates the player glow effect object (state function PlayerGlowState, class 0xE00) and links it into the list EffectSlotList. Returns the
 * slot, or NULL. */
FileSlot *CreatePlayerGlow(void)
{
    FileSlot *s = AllocFileSlot(NULL, -1);

    if (s == NULL) {
        return NULL;
    }
    FLD32(s, 8) = (u32)PlayerGlowState;
    FLD16(s, 0x36) = (u8)FLD16(s, 0x36) | 0xE00;
    InsertSlotAtFront(EffectSlotList[0], s);
    return s;
}

// 0x800CE8E4
/* Allocates the 0x1000 byte ring buffer TrailBuffer of the line segment trail (128 entries of 32 bytes) and empties it. */
void AllocTrailBuffer(void)
{
    TrailBuffer = AllocMemory(0x1000);
    TrailStart = 0;
    D_800D267E = 0;
}

// 0x800CE91C
/* Frees the trail ring buffer TrailBuffer (if any) and empties the ring. */
void FreeTrailBuffer(void)
{
    if (TrailBuffer != NULL) {
        FreeMemory(TrailBuffer);
    }
    TrailStart = 0;
    D_800D267E = 0;
}

// 0x800CE958
/* Adds a line segment from `a` to `b` to the trail ring buffer when its length (octagon approximation of |dx|, |dz|) exceeds 0x80:
 * the entry holds a (+0), b (+0x10) and the active flag 1 (+0xC); when the ring is full the oldest entry is dropped. */
void AddTrailSegment(void *a_, const void *b_)
{
    s32 *a = (s32 *)a_;
    const s32 *b = (const s32 *)b_;
    s32 dx, dz, d;
    s32 tail, idx;
    u8 *e;

    if (TrailBuffer == NULL) {
        return;
    }
    dx = b[0] - a[0];
    if (dx < 0) {
        dx = -dx;
    }
    dz = b[2] - a[2];
    if (dz < 0) {
        dz = -dz;
    }
    if (dz < dx) {
        d = dx + (dz >> 1);
    } else {
        d = dz + (dx >> 1);
    }
    if (d < 0x81) {
        return;
    }
    tail = D_800D267E;
    e = (u8 *)TrailBuffer + (tail << 5);
    FLD32(e, 0x10) = b[0];
    FLD32(e, 0x14) = b[1];
    FLD32(e, 0x18) = b[2];
    FLD32(e, 0) = a[0];
    FLD32(e, 4) = a[1];
    FLD32(e, 8) = a[2];
    FLD32(e, 0xC) = 1;
    idx = (tail + 1) & 0x7F;
    if (idx == TrailStart) {
        TrailStart = (idx + 1) & 0x7F;
    }
    D_800D267E = idx;
}

// 0x800CEA8C
/* Draws the trail ring buffer TrailBuffer as flat quads (GPU code 0x2A, colour TrailColour) with additive blending: for every active
 * segment within 0x7E00 of the camera (older ones are dropped by moving the ring start TrailStart) and in front of the camera the
 * segment is projected (RotTransPers4) as a quad with a width of 192 perpendicular to its length, put into the ordering table at depth
 * otz / 8 (otz above 100 is lowered by 0x40) and followed by a draw mode primitive (SetDrawTPage with the tpage of the texture record
 * D_8006... page 6, entry +6 / +0xA by AreaVariant == 2). Stops when the primitive buffer is nearly full. */
void DrawTrail(void)
{
    s32 i, head;
    u8 *e;
    s32 rel[3];
    s32 out[3];
    s16 sv[4][4];
    u8 *tex;
    u8 *prim;
    u8 *prim2;
    u8 *ot;
    s32 dx, dz, ax, az, d, t1, t0;
    s32 pp, flag;
    s32 otz;
    u32 tpage;

    if (TrailBuffer == NULL) {
        return;
    }
    tex = (u8 *)GetTextureOffset(6);
    PushMatrix();
    SetRotMatrix(DefaultCameraMatrix);
    head = (s16)TrailStart;
    if (head == (s16)D_800D267E) {
        goto done;
    }
    if (!(PrimitiveBufferCursor + 0xA0 < PrimitiveBufferEnd)) {
        goto done;
    }
    i = head;
    for (;;) {
        e = (u8 *)TrailBuffer + ((s16)i << 5);
        if (FLD32(e, 0xC) != 0) {
            if (ApproxDistanceXZ(RenderCameraPosition, e) >= 0x7E01) {
                FLD32(e, 0xC) = 0;
                goto old;
            }
            rel[0] = FLD32(e, 0x10) - RenderCameraPosition[0];
            rel[1] = FLD32(e, 0x14) - RenderCameraPosition[1];
            rel[2] = FLD32(e, 0x18) - RenderCameraPosition[2];
            ApplyRotMatrixLV(rel, out);
            ax = rel[0] < 0 ? -rel[0] : rel[0];
            az = rel[2] < 0 ? -rel[2] : rel[2];
            if (!(ax < 0x4001) || !(az < 0x4001) || !(out[2] > 0)) {
                goto next;
            }
            TransMatrix(DefaultCameraMatrix, out);
            SetTransMatrix(DefaultCameraMatrix);
            sv[0][0] = FLD32(e, 0) - RenderCameraPosition[0] - rel[0];
            sv[0][1] = FLD32(e, 4) - RenderCameraPosition[1] - rel[1];
            sv[0][2] = FLD32(e, 8) - RenderCameraPosition[2] - rel[2];
            sv[1][0] = FLD32(e, 0x10) - RenderCameraPosition[0] - rel[0];
            sv[1][1] = FLD32(e, 0x14) - RenderCameraPosition[1] - rel[1];
            sv[1][2] = FLD32(e, 0x18) - RenderCameraPosition[2] - rel[2];
            dx = sv[1][0] - sv[0][0];
            dz = sv[1][2] - sv[0][2];
            ax = dx < 0 ? -dx : dx;
            az = dz < 0 ? -dz : dz;
            if (az < ax) {
                d = ax + (az >> 1);
            } else {
                d = az + (ax >> 1);
            }
            t1 = -(dz * 3 << 6) / d;
            t0 = -(dx * 3 << 6) / d;
            sv[2][1] = sv[0][1];
            sv[3][1] = sv[1][1];
            sv[2][0] = sv[0][0] - t1;
            sv[2][2] = sv[0][2] + t0;
            sv[3][0] = sv[1][0] - t1;
            sv[3][2] = sv[1][2] + t0;
            prim = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 0x18;
            PrimitiveCount = PrimitiveCount + 1;
            otz = RotTransPers4(&sv[0], &sv[1], &sv[2], &sv[3], (s32 *)(prim + 8), (s32 *)(prim + 0xC), (s32 *)(prim + 0x10),
                                (s32 *)(prim + 0x14), &pp, &flag);
            prim[3] = 5;
            FLD32(prim, 4) = TrailColour;
            prim[7] = 0x2A;
            if (!(otz < 0x65)) {
                otz -= 0x40;
            }
            if (otz < 0) {
                otz += 7;
            }
            ot = (u8 *)CurrentOrderingTable + (otz >> 3) * 4;
            FLD32(prim, 0) = (FLD32(prim, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
            FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim & 0xFFFFFF);
            prim2 = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 8;
            PrimitiveCount = PrimitiveCount + 1;
            if (AreaVariant[0] == 2) {
                tpage = FLD16(tex, 6);
            } else {
                tpage = FLD16(tex, 0xA);
            }
            SetDrawTPage(prim2, 1, 1, tpage);
            FLD32(prim2, 0) = (FLD32(prim2, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
            FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim2 & 0xFFFFFF);
            goto next;
        }
    old:
        if ((s16)i == (s16)TrailStart) {
            TrailStart = ((s16)i + 1) & 0x7F;
        }
    next:
        i = ((s16)i + 1) & 0x7F;
        if (i == (s16)D_800D267E) {
            break;
        }
        if (!(PrimitiveBufferCursor + 0xA0 < PrimitiveBufferEnd)) {
            break;
        }
    }
done:
    PopMatrix();
}
