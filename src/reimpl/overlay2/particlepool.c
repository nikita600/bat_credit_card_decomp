/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800CA5D8-0x800CB788: hypothetical source file overlay2/particlepool.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/particlepool.h"
#include "core/prims.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "overlay2/cameras.h"
#include "overlay2/weaponfx.h"

// 0x800CA5D8
/* Initialises the pool of 0x7F particles (44 bytes each at ParticlePool): links them into the free list ParticleFreeList (next pointer at
 * +0x24) and clears their state bytes (+0x28); also clears D_800D5438. */
void InitParticlePool(void)
{
    u32 i;
    u8 *e;

    for (i = 0; i < 0x7F; i++) {
        e = ParticlePool + i * 44;
        FLD32(e, 0x24) = (u32)(e + 0x2C);
        e[0x28] = 0;
    }
    ParticleFreeList = ParticlePool;
    D_800D5438 = 0;
}

// 0x800CA640
/* Returns the whole particle chain *head to the free list (state bytes cleared) and sets *head = 0; a pointer outside the pool
 * (ParticlePool .. +0x15D4) is left alone. */
void FreeParticleChain(u8 *list)
{
    u8 **head = (u8 **)list;
    u8 *p = *head;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    while (p != NULL) {
        u8 *next = (u8 *)FLD32(p, 0x24);

        p[0x28] = 0;
        FLD32(p, 0x24) = (u32)ParticleFreeList;
        ParticleFreeList = p;
        p = next;
    }
    *head = NULL;
}

// 0x800CA6B0
/* Empties a particle list: frees its chain when it points into the pool (FreeParticleChain) and clears the head. */
void ClearParticleList(u8 *list)
{
    u8 **head = (u8 **)list;
    u8 *p = *head;

    if (p != NULL) {
        if (!(p < ParticlePool || p > ParticlePool + 0x15D4)) {
            FreeParticleChain((u8 *)head);
        }
        *head = NULL;
    }
}

// 0x800CA710
/* Takes a particle from the free list for the actor `a` and puts it at the front of the chain *head: only when the chain head is
 * valid (NULL or inside the pool) and the actor is within 0x6000 of the camera (ApproxDistanceXZ). The new particle gets state 2 and
 * halfword 0x2A = 0. Returns it, or NULL. */
void *AllocParticle(Actor *a, void *head_)
{
    u8 **head = (u8 **)head_;
    u8 *p = *head;
    u8 *n;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return NULL;
        }
    }
    if (ApproxDistanceXZ(GetCameraBlock(), a) >= 0x6000) {
        return NULL;
    }
    n = ParticleFreeList;
    if (n == NULL) {
        return NULL;
    }
    ParticleFreeList = (u8 *)FLD32(n, 0x24);
    n[0x28] = 2;
    FLD16(n, 0x2A) = 0;
    FLD32(n, 0x24) = (u32)*head;
    *head = n;
    return n;
}

// 0x800CA7D4
/* Initialises the particle `p` from the emitter descriptor `e` and the texture table `tex` (16 byte records): texture index
 * e[0], the u0 / v0 pair (+6) chosen by the descriptor flags (8 -> +0xA, 0x80 -> +6, else +0xE), the position spread (flag 2:
 * x / z = rand & 0x7F minus 0x40), the angle (flag 4: random), the three velocities (flags 0x10 / 0x20 / 0x40 randomise +0x1C,
 * +0x1E, +0x20 around the descriptor values), the colour bytes, the size, a start phase (halfword 0x22) and the lifetime (byte
 * 0x28 = descriptor halfword 0xA). */
void InitParticleFromEmitter(u8 *p, u8 *e, u8 *tex_)
{
    s32 idx = (s16)FLD16(e, 0);
    u8 *tex = tex_ + idx * 16;
    u32 f = FLD16(e, 2);
    s32 v, r;
    u32 a1;

    p[0x29] = idx;
    if (f & 8) {
        FLD16(p, 6) = FLD16(tex, 0xA);
    } else if (f & 0x80) {
        FLD16(p, 6) = FLD16(tex, 6);
    } else {
        FLD16(p, 6) = FLD16(tex, 0xE);
    }
    if (f & 2) {
        FLD16(p, 0) = (GetRandomNumber() & 0x7F) - 0x40;
        FLD16(p, 4) = (GetRandomNumber() & 0x7F) - 0x40;
    } else {
        FLD16(p, 0) = 0;
        FLD16(p, 4) = 0;
    }
    FLD16(p, 2) = 0;
    if (FLD16(e, 2) & 4) {
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    } else {
        FLD16(p, 0xC) = 0;
    }
    FLD16(p, 8) = 0;
    FLD16(p, 0xA) = 0;
    if (FLD16(e, 2) & 0x10) {
        v = (s16)FLD16(e, 0x1C);
        if (v != 0) {
            r = GetRandomNumber() & 0xFFFF;
            FLD16(p, 0x1C) = ((v + (v < 0)) >> 1) - (r % v);
        } else {
            FLD16(p, 0x1C) = 0;
        }
    } else {
        FLD16(p, 0x1C) = FLD16(e, 0x1C);
    }
    if (FLD16(e, 2) & 0x20) {
        FLD16(p, 0x1E) = FLD16(e, 0x1E) + (GetRandomNumber() & 0x1F);
    } else {
        FLD16(p, 0x1E) = FLD16(e, 0x1E);
    }
    if (FLD16(e, 2) & 0x40) {
        v = (s16)FLD16(e, 0x20);
        if (v != 0) {
            r = GetRandomNumber() & 0xFFFF;
            FLD16(p, 0x20) = ((v + (v < 0)) >> 1) - (r % v);
        } else {
            FLD16(p, 0x20) = 0;
        }
    } else {
        FLD16(p, 0x20) = FLD16(e, 0x20);
    }
    p[0x18] = e[0x14];
    p[0x19] = e[0x15];
    p[0x1A] = e[0x16];
    FLD16(p, 0x10) = FLD16(e, 0x10);
    FLD16(p, 0x12) = FLD16(e, 0x10);
    r = GetRandomNumber();
    a1 = FLD16(e, 8);
    v = (s16)a1;
    FLD16(p, 0x22) = ((v + (v < 0)) >> 1) - (a1 & r);
    FLD16(p, 0x2A) = 0;
    p[0x28] = FLD16(e, 0xA);
}

// 0x800CAAA8
/* Draws the particles of the chain *list around the actor `a` (position + the halfwords 0..4 of the particle) as camera facing
 * sprites with DrawPerspectiveSprite (matrix DefaultCameraMatrix for the particles with flag 1, else ViewMatrix), textures from the table `tex`
 * (record = byte 0x29). Flag 8 clears bit 1 of the primitive's byte 7, flag 2 sets its halfword 0x16 from the texture record
 * (+0xE). Chains outside the particle pool are ignored. */
void DrawParticleChain(Actor *a_, void *tex_, void *list)
{
    u8 *a = (u8 *)a_;
    u8 *tex = (u8 *)tex_;
    u8 *p = (u8 *)FLD32(list, 0);
    s32 pos[4];
    void *prim = NULL;
    u32 f;
    const u8 *mat;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    for (; p != NULL; p = (u8 *)FLD32(p, 0x24)) {
        if (p[0x28] == 0) {
            continue;
        }
        pos[0] = FLD32(a, 0) + (s16)FLD16(p, 0);
        pos[1] = FLD32(a, 4) + (s16)FLD16(p, 2);
        pos[2] = FLD32(a, 8) + (s16)FLD16(p, 4);
        if (FLD16(p, 0x2A) & 0x200) {
            pos[3] = 0xF0F0F0F0;
        }
        mat = (FLD16(p, 0x2A) & 1) ? DefaultCameraMatrix : ViewMatrix;
        DrawPerspectiveSprite(&prim, pos, p + 0x18, tex + p[0x29] * 16, (s16)FLD16(p, 0x10), (s16)FLD16(p, 0x12), mat,
                      (const s16 *)(p + 8));
        if (prim == NULL) {
            continue;
        }
        f = FLD16(p, 0x2A);
        if (f & 8) {
            ((u8 *)prim)[7] = ((u8 *)prim)[7] & 0xFD;
        } else if (f & 2) {
            FLD16(prim, 0x16) = FLD16(tex + p[0x29] * 16, 0xE);
        }
    }
}

// 0x800CAC60
/* Draws the particle chain *list as textured quads (GPU code 0x2E, length 9) around the actor `a` when it is within 0x4000 of the
 * camera in x and z and in front of it: for each particle the quad of its four vertex halfwords (+0, +8, +0x10 tables) is
 * transformed (RotTransPers4 with matrix DefaultCameraMatrix / ViewMatrix by the particle flag 1), coloured from +0x18, textured from the
 * record `tex` (or, with tex == NULL, from the object `o`'s texture table by the halfword 0x22) and inserted into the ordering table
 * CurrentOrderingTable at depth otz / 8. */
void DrawParticleQuads(Actor *a_, u8 *o, u8 *tex, void *list)
{
    u8 *a = (u8 *)a_;
    u8 *p = (u8 *)FLD32(list, 0);
    s32 dv[3];
    s32 rv[4];
    s16 vtx[4][4];
    s32 pp, flag;
    u8 *prim;
    u8 *rec;
    u32 i;
    s32 otz;
    u8 *ot;
    s32 dx, dz;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    dv[0] = FLD32(a, 0) - RenderCameraPosition[0];
    dv[1] = FLD32(a, 4) - RenderCameraPosition[1];
    dv[2] = FLD32(a, 8) - RenderCameraPosition[2];
    dx = dv[0] < 0 ? -dv[0] : dv[0];
    dz = dv[2] < 0 ? -dv[2] : dv[2];
    if (!(dx < 0x4001) || !(dz < 0x4001)) {
        return;
    }
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)dv, rv);
    if (rv[2] > 0 && p != NULL) {
        for (; p != NULL; p = (u8 *)FLD32(p, 0x24)) {
            if (p[0x28] == 0) {
                continue;
            }
            prim = (u8 *)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 0x28;
            PrimitiveCount = PrimitiveCount + 1;
            if (FLD16(p, 0x2A) & 1) {
                SetRotMatrix(DefaultCameraMatrix);
                TransMatrix(DefaultCameraMatrix, rv);
                SetTransMatrix(DefaultCameraMatrix);
            } else {
                SetRotMatrix(ViewMatrix);
                TransMatrix(ViewMatrix, rv);
                SetTransMatrix(ViewMatrix);
            }
            if (tex == NULL) {
                u32 t = FLD16(p, 0x22);

                rec = (u8 *)FLD32(o, 0x38);
                if (rec == NULL) {
                    rec = (u8 *)FLD32((u8 *)FLD32(o, 0x50), 0x28 + (t >> 13) * 4);
                    if (rec == NULL) {
                        break;
                    }
                }
                rec += (t & 0x1FFF) * 16;
            } else {
                rec = tex + p[0x29] * 16;
            }
            for (i = 0; i < 4; i++) {
                vtx[i][0] = FLD16(p, i * 2);
                vtx[i][1] = FLD16(p, 8 + i * 2);
                vtx[i][2] = FLD16(p, 0x10 + i * 2);
            }
            otz = RotTransPers4(&vtx[0], &vtx[1], &vtx[3], &vtx[2], (s32 *)(prim + 8), (s32 *)(prim + 0x10),
                                (s32 *)(prim + 0x20), (s32 *)(prim + 0x18), &pp, &flag);
            FLD32(prim, 4) = FLD32(p, 0x18);
            FLD32(prim, 0xC) = FLD32(rec, 0);
            FLD32(prim, 0x14) = FLD32(rec, 4);
            FLD32(prim, 0x1C) = FLD16(rec, 8);
            FLD32(prim, 0x24) = FLD16(rec, 0xC);
            prim[3] = 9;
            prim[7] = 0x2E;
            if (otz < 0) {
                otz += 7;
            }
            ot = (u8 *)CurrentOrderingTable + (otz >> 3) * 4;
            FLD32(prim, 0) = (FLD32(prim, 0) & 0xFF000000) | (FLD32(ot, 0) & 0xFFFFFF);
            FLD32(ot, 0) = (FLD32(ot, 0) & 0xFF000000) | ((u32)prim & 0xFFFFFF);
        }
    }
    PopMatrix();
}

// 0x800CAFD4
/* Draws and fades the particle chain *list of the actor `a` (position + the particle's halfwords 0..4) as sprites (DrawPerspectiveSprite,
 * texture record byte 0x29 of `tex`, matrix ViewMatrix, primitive flags: halfword 0x16 = particle +6, byte 7 |= 2) and ages it: the
 * angle (+0xC) advances by +0x22, the sizes (+0x10 / +0x12) grow by the descriptor's +0xC / +0xE and the colour bytes shrink by the
 * descriptor's +0x18..0x1A; a particle whose red is not above the descriptor's step gets lifetime 1. */
void DrawFadingParticleSprites(u8 *d, u8 *a, u8 *tex, void *list)
{
    u8 *p = (u8 *)FLD32(list, 0);
    s32 pos[3];
    void *prim = NULL;

    while (p != NULL) {
        pos[0] = FLD32(a, 0) + (s16)FLD16(p, 0);
        pos[1] = FLD32(a, 4) + (s16)FLD16(p, 2);
        pos[2] = FLD32(a, 8) + (s16)FLD16(p, 4);
        DrawPerspectiveSprite(&prim, pos, p + 0x18, tex + p[0x29] * 16, (s16)FLD16(p, 0x10), (s16)FLD16(p, 0x12), ViewMatrix,
                      (const s16 *)(p + 8));
        if (prim != NULL) {
            FLD16(prim, 0x16) = FLD16(p, 6);
            ((u8 *)prim)[7] = ((u8 *)prim)[7] | 2;
        }
        FLD16(p, 0xC) = (FLD16(p, 0xC) + FLD16(p, 0x22)) & 0xFFF;
        FLD16(p, 0x10) = FLD16(p, 0x10) + FLD16(d, 0xC);
        FLD16(p, 0x12) = FLD16(p, 0x12) + FLD16(d, 0xE);
        if (!(d[0x18] < p[0x18])) {
            p[0x28] = 1;
        }
        p[0x18] = p[0x18] - d[0x18];
        p[0x19] = p[0x19] - d[0x19];
        p[0x1A] = p[0x1A] - d[0x1A];
        p = (u8 *)FLD32(p, 0x24);
    }
}

// 0x800CB164
/* Ages the particle chain *list: every particle's lifetime (byte 0x28) counts down; a dead one is unlinked and returned to the free
 * list ParticleFreeList; a live one runs the callback `fn` (a result of 0 kills it) and moves by its velocity (+0x1C..0x20: flag 0x20 moves
 * the four corner halfword triples, otherwise the position unless flag 0x100). A chain outside the pool is ignored. */
void UpdateParticleChain(void *list_, u32 (*fn)(Particle *))
{
    u8 **list = (u8 **)list_;
    u8 *p = *list;
    u8 *prev = NULL;
    u8 *next;
    u32 f, i;
    u8 *q;

    if (p != NULL) {
        if (p < ParticlePool || p > ParticlePool + 0x15D4) {
            return;
        }
    }
    while (p != NULL) {
        if (p[0x28] != 0) {
            p[0x28] = p[0x28] - 1;
        }
        if (p[0x28] == 0) {
            if (p == ParticleFreeList) {
                *list = NULL;
                return;
            }
            next = (u8 *)FLD32(p, 0x24);
            if (p == *list) {
                *list = next;
            }
            if (prev != NULL) {
                FLD32(prev, 0x24) = (u32)next;
            }
            FLD32(p, 0x24) = (u32)ParticleFreeList;
            ParticleFreeList = p;
            p = next;
            continue;
        }
        if (fn != NULL) {
            if ((u16)fn((Particle *)p) == 0) {
                p[0x28] = 0;
            }
        }
        f = FLD16(p, 0x2A);
        if (f & 0x20) {
            for (i = 0; (i & 0xFFFF) < 4; i++) {
                q = p + (i & 0xFFFF) * 2;
                FLD16(q, 0) = FLD16(q, 0) + FLD16(p, 0x1C);
                FLD16(q, 8) = FLD16(q, 8) + FLD16(p, 0x1E);
                FLD16(q, 0x10) = FLD16(q, 0x10) + FLD16(p, 0x20);
            }
        } else if (!(f & 0x100)) {
            FLD16(p, 0) = FLD16(p, 0) + FLD16(p, 0x1C);
            FLD16(p, 2) = FLD16(p, 2) + FLD16(p, 0x1E);
            FLD16(p, 4) = FLD16(p, 4) + FLD16(p, 0x20);
        }
        prev = p;
        p = (u8 *)FLD32(p, 0x24);
    }
}

// 0x800CB338
/* Ages the particle chain without a callback (UpdateParticleChain with NULL). */
void AgeParticleChain(u8 *list)
{
    UpdateParticleChain(list, NULL);
}

// 0x800CB358
/* Plays the effect `id` at `pos`: nothing for 0, bit 0x8000 selects PlaySoundWithPitchSpread (low byte, volume 0x12C), else PlaySoundAtPosition. */
void PlayEffectSoundAt(const s32 *pos, u32 id)
{
    if ((id & 0xFFFF) != 0) {
        if (id & 0x8000) {
            PlaySoundWithPitchSpread(pos, id & 0xFF, 0, 0x12C);
        } else {
            PlaySoundAtPosition(pos, id & 0xFFFF);
        }
    }
}

// 0x800CB3A0
/* State function of a particle emitter object (probably): state 3 loads the texture offset of page 6, the repeat count (descriptor
 * EmitterDescriptors + 34 * halfword 0x34, +4) and spawn interval (+6), clears the particle list (ClearParticleList), goes to 0x1A and plays
 * the effect (PlayEffectSoundAt, +0x12). Each frame (flag 0x100 of descriptor halfword 2 keeps the object near the camera, DrawFlareAtWorldPos)
 * it counts the repeat count down (then StopAllSourceSounds and state 0x19), spawns a particle (AllocParticle, InitParticleFromEmitter) every
 * interval and ages/draws the list (AgeParticleChain, DrawFadingParticleSprites). State 0x19 waits for the list to run out and returns 2. */
u32 ParticleEmitterState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s4 = s0;
    u8 *e = EmitterDescriptors + (s16)FLD16(s0, 0x34) * 34;
    u8 *s3 = s0 + 0x58;
    u32 st = FLD16(f, 0x32);
    u8 *p;
    s32 v;

    if (st == 0x19) {
        if (FLD16(e, 2) & 0x100) {
            DrawFlareAtWorldPos(s4, 0x2000);
        }
        if (FLD32(s0, 0x58) == 0) {
            return 2;
        }
    } else {
        if (st < 0x1A && st == 3) {
            FLD32(s0, 0x38) = (u32)GetTextureOffset(6);
            FLD32(s0, 0x3C) = (s16)FLD16(e, 4);
            FLD32(s0, 0x40) = 1;
            FLD32(s0, 0x44) = (s16)FLD16(e, 6);
            ClearParticleList(s3);
            FLD16(f, 0x32) = 0x1A;
            PlayEffectSoundAt((const s32 *)s0, FLD16(e, 0x12));
        }
        if (FLD16(e, 2) & 0x100) {
            DrawFlareAtWorldPos(s4, 0x2000);
        }
        v = (s32)FLD32(s0, 0x3C) - 1;
        FLD32(s0, 0x3C) = v;
        if (!(v > 0)) {
            StopAllSourceSounds(s4);
            FLD16(f, 0x32) = 0x19;
        }
        v = (s32)FLD32(s0, 0x40) - 1;
        FLD32(s0, 0x40) = v;
        if (!(v > 0)) {
            FLD32(s0, 0x40) = FLD32(s0, 0x44);
            p = AllocParticle((Actor *)s4, s3);
            if (p != NULL) {
                InitParticleFromEmitter(p, e, (u8 *)FLD32(s0, 0x38));
            }
        }
    }
    AgeParticleChain(s3);
    DrawFadingParticleSprites(e, s4, (u8 *)FLD32(s0, 0x38), s3);
    return 0;
}

// 0x800CB540
/* State function of a map particle emitter (probably): needs the model slot word OverlayLoadArea[halfword 0x2A] not 0xF (else returns 2).
 * State 3 clears the list, takes the interval (descriptor +6) as the record's spawn interval (+0x1A), starts the timer ClearSoundSlot
 * and goes to state 0x22 (record byte 0x13 below 0x80) or 0x23; state 0x1A and the other states keep the emitter running: by the
 * distance to the camera it starts (< 0x2600, PlaySoundAtSource) or stops (> 0x2800, StopSourceSoundInSlot) the ambient sound of the descriptor
 * (+0x12), spawns a particle every interval; state 0x19 ends it (StopAllSourceSounds, ClearSoundSlot, state 0x22). Finally the list is aged
 * and drawn. Returns 0 (or 2 when the model is not ready). */
u32 MapParticleEmitterState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s5 = (u8 *)FLD32(s0, 0x34);
    u8 *e = EmitterDescriptors + (s8)s5[0x10] * 34;
    u8 *tex = GetTextureOffset(6);
    u8 *s1 = s0;
    u8 *s3 = s0 + 0x48;
    u32 st;
    s32 dist;
    u8 *p;

    if ((((u32 *)OverlayLoadArea)[(s16)FLD16(s1, 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    st = FLD16(f, 0x32);
    if (st == 3) {
        ClearParticleList(s3);
        FLD16(s5, 0x1A) = FLD16(e, 6);
        FLD16(s0, 0x3E) = 1;
        ClearSoundSlot(s0 + 0x3C);
        FLD16(f, 0x32) = s5[0x13] < 0x80 ? 0x22 : 0x23;
        goto draw;
    }
    if (st == 0x22) {
        goto draw;
    }
    if (st == 0x19) {
        StopAllSourceSounds(s1);
        ClearSoundSlot(s0 + 0x3C);
        ClearParticleList(s3);
        FLD16(f, 0x32) = 0x22;
        goto draw;
    }
    if (st == 0x1A) {
        FLD16(f, 0x32) = 0x23;
    }
    if ((s16)FLD16(e, 0x12) != 0) {
        dist = ApproxDistance2D(RenderCameraPosition[0] - FLD32(s1, 0), RenderCameraPosition[2] - FLD32(s1, 8));
        if ((s16)FLD16(s0, 0x3C) == -1) {
            if (dist < 0x2600) {
                PlaySoundAtSource((const s32 *)s1, e[0x12], s0 + 0x3C, 0);
            }
        } else if (dist > 0x2800) {
            StopSourceSoundInSlot((const s32 *)s1, e[0x12], s0 + 0x3C);
        }
    }
    FLD16(s0, 0x3E) = FLD16(s0, 0x3E) - 1;
    if ((s16)FLD16(s0, 0x3E) <= 0) {
        FLD16(s0, 0x3E) = FLD16(s5, 0x1A);
        p = AllocParticle((Actor *)s1, s3);
        if (p != NULL) {
            InitParticleFromEmitter(p, e, tex);
        }
    }
draw:
    if (FLD32(s3, 0) != 0) {
        AgeParticleChain(s3);
        DrawFadingParticleSprites(e, s1, tex, s3);
    }
    return 0;
}
