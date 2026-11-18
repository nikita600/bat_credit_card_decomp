/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800CA5D8-0x800CF09C: hypothetical source file overlay2/particles2.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"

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

// 0x800CB788
/* Particle initialiser (grey puff): colour 0x80, position x / y random in -0x80..0x7F, texture 0x19, size 0xC8, life 0x14, no
 * velocity or angle, flags 2; counts the halfword 0x22 up. */
void InitGreyPuff(u8 *p)
{
    u32 ph = FLD16(p, 0x22);

    p[0x18] = 0x80;
    p[0x19] = 0x80;
    p[0x1A] = 0x80;
    FLD16(p, 0) = (GetRandomNumber() & 0xFF) - 0x80;
    FLD16(p, 2) = (GetRandomNumber() & 0xFF) - 0x80;
    p[0x29] = 0x19;
    FLD16(p, 0x10) = 0xC8;
    FLD16(p, 0x12) = 0xC8;
    p[0x28] = 0x14;
    FLD16(p, 4) = 0;
    FLD16(p, 0x1C) = 0;
    FLD16(p, 0x1E) = 0;
    FLD16(p, 0x20) = 0;
    FLD16(p, 8) = 0;
    FLD16(p, 0xA) = 0;
    FLD16(p, 0xC) = 0;
    FLD16(p, 0x2A) = 2;
    FLD16(p, 0x22) = ph + 1;
}

// 0x800CB828
/* Particle update, fire puff: the first frame initialises the puff (InitGreyPuff) at height -0xC8, texture 0xE, upright angle,
 * random spin, orange colour (0x82, 0x6A, 0x64), life 0x28; every frame it grows by 0xB4 and fades (red -5, green -6, blue -6).
 * Returns 0 when the red is used up, else 1. */
u32 ParticleFirePuff(u8 *p)
{
    u32 r;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 2) = -0xC8;
        p[0x29] = 0xE;
        FLD16(p, 0) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0x400;
        FLD16(p, 0x2A) = (FLD16(p, 0x2A) | 1) & 0xFFFD;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x18] = 0x82;
        p[0x19] = 0x6A;
        p[0x1A] = 0x64;
        p[0x28] = 0x28;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0xB4;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0xB4;
    r = p[0x18];
    if (r < 6) {
        return 0;
    }
    p[0x18] = r - 5;
    if (!(p[0x19] < 7)) {
        p[0x19] = p[0x19] - 6;
    }
    if (!(p[0x1A] < 7)) {
        p[0x1A] = p[0x1A] - 6;
    }
    return 1;
}

// 0x800CB938
/* Particle update, smoke puff: the first frame initialises the puff and sets the rise speed 0x5A + rand & 0x1F; every frame it
 * grows (0x78 / 0x96), steps the texture on even life values up to 0x1E (then returns 0) and fades all colours by 4. Returns 1. */
u32 ParticleSmokePuff(u8 *p)
{
    u32 v;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x1F) + 0x5A;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0x78;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0x96;
    if (!(p[0x28] & 1)) {
        v = p[0x29];
        if (!(v < 0x1E)) {
            return 0;
        }
        p[0x29] = v + 1;
    }
    p[0x18] = p[0x18] - 4;
    p[0x1A] = p[0x1A] - 4;
    p[0x19] = p[0x19] - 4;
    return 1;
}

// 0x800CBA04
/* Particle update, quick puff: the first frame initialises the puff; every frame the texture steps on, the size grows by 0x55 and
 * the colour fades by 8; at texture 0x20 the particle ends (returns 0). Returns 1. */
u32 ParticleQuickPuff(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    p[0x29] = p[0x29] + 1;
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0x55;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0x55;
    if (!(p[0x29] < 0x20)) {
        return 0;
    }
    p[0x18] = p[0x18] - 8;
    p[0x1A] = p[0x1A] - 8;
    p[0x19] = p[0x19] - 8;
    return 1;
}

// 0x800CBAB8
/* Particle update, rising dust: the first frame initialises the puff with rise speed 0x5A + rand & 0x1F, light grey (0xE4) and a
 * random y offset; every frame it grows (0xA0 / 0xC8), steps the texture every fourth life value up to 0x1E (then returns 0) and
 * fades (red -3, green / blue -6). Returns 1. */
u32 ParticleRisingDust(u8 *p)
{
    u32 v;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x1F) + 0x5A;
        p[0x18] = 0xE4;
        p[0x19] = 0xE4;
        p[0x1A] = 0xE4;
        FLD16(p, 2) = FLD16(p, 2) + (GetRandomNumber() & 0xFF) + 0xFF80;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0xA0;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0xC8;
    if ((p[0x28] & 3) == 0) {
        v = p[0x29];
        if (!(v < 0x1E)) {
            return 0;
        }
        p[0x29] = v + 1;
    }
    p[0x18] = p[0x18] - 3;
    p[0x1A] = p[0x1A] - 6;
    p[0x19] = p[0x19] - 6;
    return 1;
}

// 0x800CBBB4
/* Particle update, expanding ring: the first frame sets colour 0xB4, size 0x24, life 0xC, flags 6 and clears position, angles and
 * velocity; every frame the size grows by 0x19 and the colour fades by 0xE. Returns 1. */
u32 ParticleExpandingRingBase(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xB4;
        p[0x19] = 0xB4;
        p[0x1A] = 0xB4;
        FLD16(p, 0x10) = 0x24;
        FLD16(p, 0x12) = 0x24;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 6;
    } else {
        FLD16(p, 0x10) = FLD16(p, 0x10) + 0x19;
        p[0x18] = p[0x18] - 0xE;
        FLD16(p, 0x12) = FLD16(p, 0x12) + 0x19;
        p[0x1A] = p[0x1A] - 0xE;
        p[0x19] = p[0x19] - 0xE;
    }
    return 1;
}

// 0x800CBC60
/* Particle update: expanding ring with texture 0x13 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex13(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBC84
/* Particle update: expanding ring with texture 0x15 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex15(u8 *p)
{
    p[0x29] = 0x15;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCA8
/* Particle update: expanding ring with texture 0x14 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex14(u8 *p)
{
    p[0x29] = 0x14;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCCC
/* Particle update: expanding ring with texture 0x18 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex18(u8 *p)
{
    p[0x29] = 0x18;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCF0
/* Particle update, flicker: the first frame sets colour 0xC8, size 0x80 x 0x40, life 4, flags 4; every frame position and angles are
 * randomised (position +-0x100) and the texture is 0x46 + rand & 3. Returns 1. */
u32 ParticleFlicker(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xC8;
        p[0x19] = 0xC8;
        p[0x1A] = 0xC8;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 4;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 2) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 4) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 8) = GetRandomNumber() & 0xFFF;
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    p[0x29] = (GetRandomNumber() & 3) + 0x46;
    return 1;
}

// 0x800CBDBC
/* Particle update, falling spark: the first frame clears position and angles and sets random velocities (x, z in -16..15, y
 * 80 - rand & 0x3F), size 0x10 x 0x20, texture 0x33, life 0x10; every frame it spins (angle 0xC +0xC8, 8 +0x12C), the y speed drops
 * by 6 down to -0x3B and the colour is life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingSpark(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x50 - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x10) = 0x10;
        FLD16(p, 0x12) = 0x20;
        p[0x28] = 0x10;
        FLD16(p, 0x20) = s0;
        p[0x29] = 0x33;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0x12C) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 6;
    }
    p[0x18] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x19] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CBF0C
/* Particle update, expanding smoke ring: the first frame sets size 0x66, grey 0x80, life 6, texture 0x51, flags 4 and clears the
 * position, angles and velocity; later frames (flags |= 2) use texture 0xE, grow by 0x15 / 0x20 and fade by 0xC; the angle 0xC is
 * random every frame. Returns 1. */
u32 ParticleSmokeRing(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x10) = 0x66;
        FLD16(p, 0x12) = 0x66;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        p[0x28] = 6;
        p[0x29] = 0x51;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 4;
    } else {
        FLD16(p, 0x2A) = f | 2;
        p[0x29] = 0xE;
        FLD16(p, 0x10) = FLD16(p, 0x10) + 0x15;
        FLD16(p, 0x12) = FLD16(p, 0x12) + 0x20;
        p[0x18] = p[0x18] - 0xC;
        p[0x19] = p[0x19] - 0xC;
        p[0x1A] = p[0x1A] - 0xC;
        FLD16(p, 0x1E) = FLD16(p, 0x1E) + 1;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800CC008
/* Particle update, tumbling debris: the first frame gives it a random position (+-0x7F), random velocities (x, z in -32..31, y up to
 * 127), size 0x20 x 0x40, grey 0x50, life 0x40, texture 0x52 and a random spin speed (halfword 6); every frame it spins by
 * that speed and falls (y speed -10 down to -0x63). Returns 1. */
u32 ParticleTumblingDebris(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 2) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 4) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x10) = 0x20;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 0x40;
        p[0x29] = 0x52;
        FLD16(p, 0x2A) = 4;
        FLD16(p, 0x20) = s0;
        p[0x18] = 0x50;
        p[0x19] = 0x50;
        p[0x1A] = 0x50;
        FLD16(p, 6) = GetRandomNumber() & 0xFF;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + (s16)FLD16(p, 6) / 2) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 6) + FLD16(p, 8)) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x63)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 0xA;
    }
    return 1;
}

// 0x800CC158
/* Particle update, ring flash (texture 0x13): the first frame sets grey 0xA0, size 0x40, life 0xC, flags 0x206 and clears position,
 * angles and velocity; every frame the colour fades by 8. Returns 1. */
u32 ParticleRingFlashTex13(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x29] = 0x13;
        p[0x18] = 0xA0;
        p[0x19] = 0xA0;
        p[0x1A] = 0xA0;
        FLD16(p, 0x10) = 0x40;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 0x206;
    } else {
        p[0x18] = p[0x18] - 8;
        p[0x1A] = p[0x1A] - 8;
        p[0x19] = p[0x19] - 8;
    }
    return 1;
}

// 0x800CC1F4
/* Particle update, big ring flash: like ParticleRingFlashTex13 with grey 0x80 and size 0x100 (the texture is left to the caller). Returns 1. */
u32 ParticleBigRingFlash(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 0x206;
    } else {
        p[0x18] = p[0x18] - 8;
        p[0x1A] = p[0x1A] - 8;
        p[0x19] = p[0x19] - 8;
    }
    return 1;
}

// 0x800CC288
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashA(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2AC
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), second entry. */
u32 ParticleBigRingFlashB(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2D0
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), third entry. */
u32 ParticleBigRingFlashC(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2F4
/* Particle update: big ring flash with texture 0x43 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashTex43(u8 *p)
{
    p[0x29] = 0x43;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC318
/* Particle update, ember: the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F), a random orange-yellow colour
 * (0xF + rand & 0xF, blue 0xA), a random angle, size 0x2A, texture 9, life 0x23; every frame it spins and the y speed drops by 3
 * down to -0x3B. Returns 1. */
u32 ParticleEmber(u8 *p)
{
    s32 s0;
    u32 c;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 0x1C) = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x3C - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x20) = s0;
        c = (GetRandomNumber() & 0xF) + 0xF;
        p[0x18] = c;
        p[0x19] = c;
        p[0x1A] = 0xA;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x29] = 9;
        p[0x28] = 0x23;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 3;
    }
    return 1;
}

// 0x800CC428
/* Particle update, glowing ember: like ParticleEmber but with velocities x, z in -32..31, y up to 127, life 8; every frame it spins
 * and the y speed drops by 3 down to -0x3B; the colour is orange scaled by the remaining life (red 85 / 16, green 45 / 8, blue 15 / 8 of
 * it). Returns 1. */
u32 ParticleGlowingEmber(u8 *p)
{
    s32 s0;
    s32 l;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = ~GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x20) = s0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x29] = 9;
        p[0x28] = 8;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 3;
    }
    l = p[0x28];
    p[0x18] = (l * 85) >> 4;
    p[0x19] = (l * 45) >> 3;
    p[0x1A] = (l * 15) >> 3;
    return 1;
}

// 0x800CC564
/* Particle update, spinning chip: the first frame clears position and angles and sets random velocities (x, z in -32..31, y up to
 * 100), size 0x20, texture 0x59, life 0x10; every frame it spins (0xC +0x64, 8 +0xC8), the y speed drops by 6 down to -0x3B and
 * the colour is life * 4 plus a random 0..15 / 0..31. Returns 1. */
u32 ParticleSpinningChip(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = 0x64 - (GetRandomNumber() & 0x7F);
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x10) = 0x20;
        FLD16(p, 0x12) = 0x20;
        p[0x28] = 0x10;
        FLD16(p, 0x20) = s0;
        p[0x29] = 0x59;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x64) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 6;
    }
    p[0x18] = p[0x28] * 4 + (GetRandomNumber() & 0xF);
    p[0x19] = p[0x28] * 4 + (GetRandomNumber() & 0xF);
    p[0x1A] = p[0x28] * 4 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CC6A4
/* Particle update, hot ember: the first frame runs ParticleEmber, adds 0x1E to the y speed and picks a red-orange colour (0x64 + rand
 * & 0x3F, blue 0); then it behaves like ParticleEmber. Returns 1. */
u32 ParticleHotEmber(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleEmber(p);
        FLD16(p, 0x1E) = FLD16(p, 0x1E) + 0x1E;
        p[0x18] = (GetRandomNumber() & 0x3F) + 0x64;
        p[0x19] = (GetRandomNumber() & 0x3F) + 0x64;
        p[0x1A] = 0;
    }
    return ParticleEmber(p) & 0xFFFF;
}

// 0x800CC724
/* State function of a smoke / dust emitter object (probably): descriptor SmokeEmitterDescriptors + 8 * halfword 0x34 (+0 particle function,
 * +4 repeat count, +5 interval, +6 ambient effect id). State 3 loads the texture offset of page 6 and clears the list; the ambient
 * effect (PlayEffectSoundAt / StopSourceSoundInSlot) follows the camera distance (start within 0x2600, stop beyond 0x2800); the repeat count
 * counts down (state 0x19 at the end, StopAllSourceSounds); every interval a burst of 1, 4 or 8 particles (by the descriptor id 0x4C..0x54)
 * is spawned (their halfword 0x22 cleared); the list is aged with the descriptor's function and drawn (DrawParticleChain). State 0x19
 * stops the effect when the list is empty and returns 2. Returns 0 or 2. */
u32 SmokeEmitterState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *e = SmokeEmitterDescriptors + (s16)FLD16(s1, 0x34) * 8;
    u8 *s5 = s1 + 0x58;
    u32 st = FLD16(f, 0x32);
    s32 dist, v;
    u32 cnt, i;
    u8 *p;

    if (st == 0x19) {
        if (FLD32(s1, 0x58) == 0) {
            StopSourceSoundInSlot((const s32 *)s1, e[6], NULL);
            return 2;
        }
    } else {
        if (st == 3) {
            FLD32(s1, 0x38) = (u32)GetTextureOffset(6);
            FLD32(s1, 0x4C) = 0;
            FLD32(s1, 0x3C) = e[4];
            FLD32(s1, 0x40) = 1;
            FLD32(s1, 0x58) = 0;
            FLD32(s1, 0x44) = e[5];
            ClearParticleList(s5);
            FLD16(f, 0x32) = 0x1A;
        }
        if (FLD16(e, 6) != 0) {
            dist = ApproxDistance2D(RenderCameraPosition[0] - FLD32(s2, 0), RenderCameraPosition[2] - FLD32(s2, 8));
            if (FLD32(s1, 0x4C) == 0) {
                if (dist < 0x2600) {
                    PlayEffectSoundAt((const s32 *)s2, FLD16(e, 6));
                    FLD32(s1, 0x4C) = (u32)s2;
                }
            } else if (dist > 0x2800) {
                StopSourceSoundInSlot((const s32 *)s2, e[6], NULL);
                FLD32(s1, 0x4C) = 0;
            }
        }
        v = (s32)FLD32(s1, 0x3C) - 1;
        FLD32(s1, 0x3C) = v;
        if (!(v > 0)) {
            StopAllSourceSounds(s2);
            FLD16(f, 0x32) = 0x19;
        }
        v = (s32)FLD32(s1, 0x40) - 1;
        FLD32(s1, 0x40) = v;
        if (!(v > 0)) {
            s32 k = (s16)(FLD16(s1, 0x34) - 0x4C);

            FLD32(s1, 0x40) = FLD32(s1, 0x44);
            switch (k) {
            case 0:
            case 6:
            case 8:
                cnt = 4;
                break;
            case 4:
            case 7:
                cnt = 8;
                break;
            default:
                cnt = 1;
                break;
            }
            for (i = 0; i < cnt; i++) {
                p = AllocParticle((Actor *)s2, s5);
                if (p != NULL) {
                    FLD16(p, 0x22) = 0;
                }
            }
        }
    }
    UpdateParticleChain(s5, (u32 (*)(Particle *))FLD32(e, 0));
    DrawParticleChain((Actor *)s2, (void *)FLD32(s1, 0x38), s5);
    return 0;
}

// 0x800CC980
/* Creates an effect emitter slot of the effect id `id` at the position `pos` (probably): takes a slot (AllocFileSlot), sets its class
 * 0xE00 | id (id 0x17 becomes 0x19 unless AreaVariant is 1), the state function (id 0x7F: WeaponGlowState, ids below 0x40:
 * ParticleEmitterState, else SmokeEmitterState), the position words and the id into its block (+0x34) and links it into the list EffectSlotList.
 * Returns the slot, or NULL. */
FileSlot *CreateEffectEmitter(void *pos_, int id_)
{
    const s32 *pos = (const s32 *)pos_;
    FileSlot *s0 = AllocFileSlot(NULL, -1);
    u32 id = id_;
    u8 *blk;
    u32 t;

    if (s0 == NULL) {
        return NULL;
    }
    if (AreaVariant[0] != 1) {
        if ((id & 0xFFFF) == 0x17) {
            id = 0x19;
        }
    }
    FLD16(s0, 0x36) = id | 0xE00;
    t = id & 0xFFFF;
    if (t == 0x7F) {
        FLD32(s0, 8) = (u32)WeaponGlowState;
    } else if (t < 0x40) {
        FLD32(s0, 8) = (u32)ParticleEmitterState;
    } else {
        FLD32(s0, 8) = (u32)SmokeEmitterState;
    }
    blk = (u8 *)FLD32(s0, 0x38);
    FLD32(blk, 0) = pos[0];
    FLD32(blk, 4) = pos[1];
    FLD16(blk, 0x34) = id;
    FLD32(blk, 8) = pos[2];
    InsertSlotAtFront(EffectSlotList[0], s0);
    return s0;
}

// 0x800CCA98
/* Particle update, spark shower: the first frame sets grey 0x80, flags 1 and 4 and random velocities (x, z in -63..64, y 40..103);
 * later frames lower the y speed by 10 (down to -0x78), fade the colour by 2 and jitter the four corner positions by -15..16 each
 * frame. Returns 1. */
u32 ParticleSparkShower(u8 *p)
{
    u32 f = FLD16(p, 0x2A);
    u32 i;
    u8 *q;

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 1;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x1C) = (GetRandomNumber() & 0x7F) - 0x3F;
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x3F) + 0x28;
        FLD16(p, 0x20) = (GetRandomNumber() & 0x7F) - 0x3F;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    FLD16(p, 0x1E) = FLD16(p, 0x1E) - 0xA;
    if ((s16)FLD16(p, 0x1E) < -0x78) {
        FLD16(p, 0x1E) = -0x78;
    }
    p[0x18] = p[0x18] - 2;
    p[0x1A] = p[0x1A] - 2;
    p[0x19] = p[0x19] - 2;
    for (i = 0; (i & 0xFFFF) < 4; i++) {
        q = p + (i & 0xFFFF) * 2;
        FLD16(q, 0) = FLD16(q, 0) + (GetRandomNumber() & 0x1F) + 0xFFF1;
        FLD16(q, 8) = FLD16(q, 8) + (GetRandomNumber() & 0x1F) + 0xFFF1;
        FLD16(q, 0x10) = FLD16(q, 0x10) + (GetRandomNumber() & 0x1F) + 0xFFF1;
    }
    return 1;
}

// 0x800CCBF8
/* Particle update, rising wisp: the first frame sets grey 0x80 and clears the velocity; later frames re-randomise the x / z velocity
 * (-31..32) at the life values 0xE and 9, lower the y speed by 2 down to -0x1E while the life is at least 0xF, and shift the colour
 * (red -3, green -3, blue +3). Returns 1. */
u32 ParticleRisingWisp(u8 *p)
{
    u32 f = FLD16(p, 0x2A);
    u32 l;

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 1;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    l = p[0x28];
    if (l == 0xE || l == 9) {
        FLD16(p, 0x1C) = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = (GetRandomNumber() & 0x3F) - 0x1F;
    }
    if (!(p[0x28] < 0xF)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 2;
        if ((s16)FLD16(p, 0x1E) < -0x1E) {
            FLD16(p, 0x1E) = -0x1E;
        }
    }
    p[0x18] = p[0x18] - 3;
    p[0x1A] = p[0x1A] + 3;
    p[0x19] = p[0x19] - 3;
    return 1;
}

// 0x800CCD08
/* Particle update: ParticleSparkShower (spark shower) with the x velocity cleared and the colour shifted (red -2, green -2, blue +4).
 * Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerBlue(u8 *p)
{
    u32 r = ParticleSparkShower(p) & 0xFFFF;

    if (r != 0) {
        FLD16(p, 0x1C) = 0;
        p[0x18] = p[0x18] - 2;
        p[0x1A] = p[0x1A] + 4;
        p[0x19] = p[0x19] - 2;
    }
    return r;
}

// 0x800CCD68
/* Particle update: ParticleSparkShower (spark shower) with its quad folded on the first frame (corner 3 = corner 1, corner 2 = corner 0)
 * and the colour shifted (green +4, blue -2). Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerFolded(u8 *p)
{
    u32 r;

    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkShower(p);
        FLD16(p, 6) = FLD16(p, 2);
        FLD16(p, 0xE) = FLD16(p, 0xA);
        FLD16(p, 0x16) = FLD16(p, 0x12);
        FLD16(p, 4) = FLD16(p, 0);
        FLD16(p, 0xC) = FLD16(p, 8);
        FLD16(p, 0x14) = FLD16(p, 0x10);
    }
    r = ParticleSparkShower(p) & 0xFFFF;
    if (r != 0) {
        p[0x19] = p[0x19] + 4;
        p[0x1A] = p[0x1A] - 2;
    }
    return r;
}

// 0x800CCE08
/* State function of a debris cloud object (probably): state 3 goes to state 0x19; every frame the particle list (+0x58) is aged with the
 * function stored in +0x4C (UpdateParticleChain) and drawn as quads (DrawParticleQuads). Returns 0. */
u32 DebrisCloudState(FileSlot *f)
{
    u8 *o = (u8 *)FLD32(f, 0x38);
    u8 *list = o + 0x58;

    if (FLD16(f, 0x32) == 3) {
        FLD16(f, 0x32) = 0x19;
    }
    UpdateParticleChain(list, (u32 (*)(Particle *))FLD32(o, 0x4C));
    DrawParticleQuads((Actor *)o, o, NULL, list);
    return 0;
}

// 0x800CCE9C
/* Creates a debris particle (AllocParticle for the actor/list given) from the model face `face` (four vertex indices in halfwords 0..6,
 * flag bit 0 of byte 0xB = triangle): each corner is the vertex (x, y from `xy`, z from `zs`) rotated by the current GTE matrix
 * (ApplyRotMatrix) and stored in the particle's corner tables (+0, +8, +0x10 halfwords); the particle gets flag 0x20, the face halfword
 * 8 as phase and a life of 0x14 + rand & 7. Returns 1, or 0 when no particle is free. */
u32 CreateDebrisParticle(Actor *a, void *list, u16 *face, s16 *xy, u16 *zs)
{
    u8 *p = (u8 *)AllocParticle(a, list);
    s16 sv[4];
    s32 out[4];
    u32 idx;
    u32 k;

    if (p == NULL) {
        return 0;
    }
#define CORNER(n, idxexpr)                                                                                          \
    do {                                                                                                            \
        idx = (idxexpr);                                                                                            \
        sv[2] = zs[idx];                                                                                            \
        sv[0] = xy[idx * 2];                                                                                        \
        sv[1] = xy[idx * 2 + 1];                                                                                    \
        ApplyRotMatrix(sv, out);                                                                                    \
        FLD16(p, (n) * 2) = out[0];                                                                                 \
        FLD16(p, 8 + (n) * 2) = out[1];                                                                             \
        FLD16(p, 0x10 + (n) * 2) = out[2];                                                                          \
    } while (0)
    CORNER(0, face[1]);
    CORNER(1, face[0]);
    CORNER(2, face[2]);
    if (!(((u8 *)face)[0xB] & 1)) {
        CORNER(3, face[3]);
    } else {
        FLD16(p, 6) = FLD16(p, 2);
        FLD16(p, 0xE) = FLD16(p, 0xA);
        FLD16(p, 0x16) = FLD16(p, 0x12);
    }
#undef CORNER
    k = face[4];
    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x20;
    FLD16(p, 0x22) = k;
    p[0x28] = (GetRandomNumber() & 7) + 0x14;
    return 1;
}

// 0x800CD128
/* Breaks the model record `m` of the actor `a` into debris: creates the cloud object (DebrisCloudState), copies the actor position,
 * stores the particle function `fn` in +0x4C and the model data (word 0xC, or the owner record's word 0x228) in the block, then
 * turns every second face of the face list (model +8; ends at the face with bit 0x80 in byte 0xA) into a particle (CreateDebrisParticle with
 * the rotation matrix of the actor angles at +0x10 loaded into the GTE) and links the object into the list GameSlotList. */
void SpawnDebrisCloud(Actor *a_, void *m_, s16 *xy, u16 *zs, void *fn)
{
    u8 *a = (u8 *)a_;
    u8 *m = (u8 *)m_;
    FileSlot *slot;
    u8 *obj;
    u8 *s3;
    u8 *face;
    u32 owner;
    u32 i;
    u8 mat[32];

    if (m == NULL) {
        return;
    }
    slot = AllocFileSlot((FileCb)DebrisCloudState, -1);
    if (slot == NULL) {
        return;
    }
    obj = (u8 *)FLD32(slot, 0x38);
    owner = FLD32(a, 0x2C);
    FLD32(obj, 0x50) = 0;
    FLD32(obj, 0x38) = FLD32(m, 0xC);
    s3 = obj + 0x58;
    if (FLD32(m, 0xC) == 0 && owner != 0) {
        FLD32(obj, 0x50) = FLD32((u8 *)owner, 0x228);
    }
    FLD32(obj, 0) = FLD32(a, 0);
    FLD32(obj, 4) = FLD32(a, 4);
    FLD32(obj, 8) = FLD32(a, 8);
    ClearParticleList(s3);
    FLD32(obj, 0x4C) = (u32)fn;
    face = (u8 *)FLD32(m, 8);
    PushMatrix();
    BuildRotationMatrix(a + 0x10, mat);
    SetRotMatrix(mat);
    if (!(face[0xA] & 0x80)) {
        i = 0;
        do {
            if (!(i & 1)) {
                CreateDebrisParticle((Actor *)obj, s3, (u16 *)face, xy, zs);
            }
            face += 0xC;
            i++;
        } while (!(face[0xA] & 0x80));
    }
    PopMatrix();
    InsertSlotAtFront(GameSlotList, slot);
}

// 0x800CD2A8
/* Breaks the model record `m` into debris with the spark shower particle function (SpawnDebrisCloud with ParticleSparkShower and the model's
 * vertex tables at +0x10 / +0x14). */
void BreakModelIntoDebris(void *a, void *m_)
{
    u8 *m = (u8 *)m_;

    SpawnDebrisCloud((Actor *)a, m, (s16 *)FLD32(m, 0x10), (u16 *)FLD32(m, 0x14), (void *)ParticleSparkShower);
}

// 0x800CD2DC
/* Breaks an object into debris by the mode (probably a destruction effect): modes 1, 2, 3, 5 call SpawnDebrisCloud for the model record
 * (+0x3C) with the vertex tables of the object block (+0x20 / +0x5E8) and the particle function ParticleSparkShowerBlue, ParticleSparkShowerFolded, ParticleRisingWisp
 * or ParticleSparkShower; modes 2 and 4 also create two effect emitters 0x4C at 0x200 and 0x400 above the actor. Mode 0 and the modes
 * from 6 on do nothing. */
void BreakObjectIntoDebris(void *a_, void *o_, int mode_)
{
    u8 *a = (u8 *)a_;
    u8 *o = (u8 *)o_;
    u32 mode = mode_ & 0xFFFF;
    u8 *blk = (u8 *)FLD32(o, 0x38);
    s32 pos[3];
    void *fn = NULL;

    switch (mode) {
    case 1:
        fn = (void *)ParticleSparkShowerBlue;
        break;
    case 2:
        fn = (void *)ParticleSparkShowerFolded;
        break;
    case 3:
        fn = (void *)ParticleRisingWisp;
        break;
    case 5:
        fn = (void *)ParticleSparkShower;
        break;
    case 4:
        break;
    default:
        return;
    }
    if (mode != 4) {
        SpawnDebrisCloud((Actor *)a_, (void *)FLD32(o, 0x3C), (s16 *)(blk + 0x20), (u16 *)(blk + 0x5E8), fn);
    }
    if (mode == 2 || mode == 4) {
        pos[0] = FLD32(a, 0);
        pos[1] = FLD32(a, 4) + 0x200;
        pos[2] = FLD32(a, 8);
        CreateEffectEmitter(pos, 0x4C);
        pos[1] = pos[1] + 0x200;
        CreateEffectEmitter(pos, 0x4C);
    }
}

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
