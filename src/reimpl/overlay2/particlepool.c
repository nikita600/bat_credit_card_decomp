/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra --param store-merging-max-size=2 */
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
 * +0x24) and clears their state bytes (+0x28); also clears ParticleActiveCount. */
void InitParticlePool(void)
{
    u32 i;
    Particle *e;

    for (i = 0; i < 0x7F; i++) {
        e = (Particle *)(ParticlePool + i * 44);
        (e->next = (u32)(uptr)(e + 1));
        e->b28 = 0;
    }
    P32_SET(ParticleFreeList, (Particle *)ParticlePool);
    ParticleActiveCount = 0;
}

// 0x800CA640
/* Returns the whole particle chain *head to the free list (state bytes cleared) and sets *head = 0; a pointer outside the pool
 * (ParticlePool .. +0x15D4) is left alone. */
void FreeParticleChain(void *list)
{
    P32(struct_Particle) *head = list;
    Particle *p = P32_GET((*head));

    if (p != NULL) {
        if ((u8 *)p < ParticlePool || (u8 *)p > ParticlePool + 0x15D4) {
            return;
        }
    }
    while (p != NULL) {
        Particle *next = (Particle *)(uptr)(u32)p->next;

        p->b28 = 0;
        (p->next = (u32)(uptr)P32_GET(ParticleFreeList));
        P32_SET(ParticleFreeList, p);
        p = next;
    }
    P32_SET((*head), NULL);
}

// 0x800CA6B0
/* Empties a particle list: frees its chain when it points into the pool (FreeParticleChain) and clears the head. */
void ClearParticleList(void *list)
{
    P32(struct_Particle) *head = list;
    Particle *p = P32_GET((*head));

    if (p != NULL) {
        if (!((u8 *)p < ParticlePool || (u8 *)p > ParticlePool + 0x15D4)) {
            FreeParticleChain(head);
        }
        P32_SET((*head), NULL);
    }
}

// 0x800CA710
/* Takes a particle from the free list for the actor `a` and puts it at the front of the chain *head: only when the chain head is
 * valid (NULL or inside the pool) and the actor is within 0x6000 of the camera (ApproxDistanceXZ). The new particle gets state 2 and
 * halfword 0x2A = 0. Returns it, or NULL. */
void *AllocParticle(Actor *a, void *head_)
{
    P32(struct_Particle) *head = head_;
    Particle *p = P32_GET((*head));
    Particle *n;

    if (p != NULL) {
        if ((u8 *)p < ParticlePool || (u8 *)p > ParticlePool + 0x15D4) {
            return NULL;
        }
    }
    if (ApproxDistanceXZ(GetCameraBlock(), a) >= 0x6000) {
        return NULL;
    }
    n = P32_GET(ParticleFreeList);
    if (n == NULL) {
        return NULL;
    }
    P32_SET(ParticleFreeList, (Particle *)(uptr)(u32)n->next);
    n->b28 = 2;
    n->flags = 0;
    (n->next = P32_RAW((*head)));
    P32_SET((*head), n);
    return n;
}

// 0x800CA7D4
/* Initialises the particle `p` from the emitter descriptor `e` and the texture table `tex` (16 byte records): texture index
 * e[0], the u0 / v0 pair (+6) chosen by the descriptor flags (8 -> +0xA, 0x80 -> +6, else +0xE), the position spread (flag 2:
 * x / z = rand & 0x7F minus 0x40), the angle (flag 4: random), the three velocities (flags 0x10 / 0x20 / 0x40 randomise +0x1C,
 * +0x1E, +0x20 around the descriptor values), the colour bytes, the size, a start phase (halfword 0x22) and the lifetime (byte
 * 0x28 = descriptor halfword 0xA). */
void InitParticleFromEmitter(Particle *p, EmitterDesc *e, TexRect *texTable)
{
    s32 idx = e->tex;
    TexRect *tex = texTable + idx;
    u32 f = e->flags;
    s32 v;
    s32 r;
    u32 a1;

    p->b29 = idx;
    if (f & 8) {
        p->tpage = tex->tpage2;
    } else if (f & 0x80) {
        p->tpage = tex->tpage;
    } else {
        p->tpage = tex->tpage3;
    }
    if (f & 2) {
        p->x = (GetRandomNumber() & 0x7F) - 0x40;
        (p->z = (GetRandomNumber() & 0x7F) - 0x40);
    } else {
        p->x = 0;
        (p->z = 0);
    }
    p->y = 0;
    if (e->flags & 4) {
        p->angZ = GetRandomNumber() & 0xFFF;
    } else {
        p->angZ = 0;
    }
    p->angX = 0;
    p->angY = 0;
    if (e->flags & 0x10) {
        v = e->vx;
        if (v != 0) {
            r = GetRandomNumber() & 0xFFFF;
            p->velX = ((v + (v < 0)) >> 1) - (r % v);
        } else {
            p->velX = 0;
        }
    } else {
        p->velX = e->vx;
    }
    if (e->flags & 0x20) {
        p->velY = e->vy + (GetRandomNumber() & 0x1F);
    } else {
        p->velY = e->vy;
    }
    if (e->flags & 0x40) {
        v = e->vz;
        if (v != 0) {
            r = GetRandomNumber() & 0xFFFF;
            p->velZ = ((v + (v < 0)) >> 1) - (r % v);
        } else {
            p->velZ = 0;
        }
    } else {
        p->velZ = e->vz;
    }
    p->r = e->r;
    p->g = e->g;
    p->b = e->b;
    p->w = e->size;
    p->h = e->size;
    r = GetRandomNumber();
    a1 = e->phase;
    v = (s16)a1;
    p->phase = ((v + (v < 0)) >> 1) - (a1 & r);
    p->flags = 0;
    p->b28 = e->life;
}

// 0x800CAAA8
/* Draws the particles of the chain *list around the actor `a` (position + the halfwords 0..4 of the particle) as camera facing
 * sprites with DrawPerspectiveSprite (matrix DefaultCameraMatrix for the particles with flag 1, else ViewMatrix), textures from the table `tex`
 * (record = byte 0x29). Flag 8 clears bit 1 of the primitive's byte 7, flag 2 sets its halfword 0x16 from the texture record
 * (+0xE). Chains outside the particle pool are ignored. */
void DrawParticleChain(Actor *a, void *tex_, void *list)
{
    TexRect *tex = (TexRect *)tex_;
    Particle *p = P32_GET((*(P32(struct_Particle) *)list));
    s32 pos[4];
    PolyFT4 *prim = NULL;
    u32 f;
    const u8 *mat;

    if (p != NULL) {
        if ((u8 *)p < ParticlePool || (u8 *)p > ParticlePool + 0x15D4) {
            return;
        }
    }
    for (; p != NULL; p = (Particle *)(uptr)(u32)p->next) {
        if (p->b28 == 0) {
            continue;
        }
        pos[0] = a->x + p->x;
        pos[1] = a->y + p->y;
        pos[2] = a->z + p->z;
        if (p->flags & 0x200) {
            pos[3] = 0xF0F0F0F0;
        }
        mat = (p->flags & 1) ? DefaultCameraMatrix : ViewMatrix;
        DrawPerspectiveSprite((void **)&prim, pos, &p->r, (const u8 *)&tex[p->b29], p->w, p->h, mat,
                      (const s16 *)&p->angX);
        if (prim == NULL) {
            continue;
        }
        f = p->flags;
        if (f & 8) {
            prim->code = prim->code & 0xFD;
        } else if (f & 2) {
            prim->tpage = tex[p->b29].tpage3;
        }
    }
}

// 0x800CAC60
/* Draws the particle chain *list as textured quads (GPU code 0x2E, length 9) around the actor `a` when it is within 0x4000 of the
 * camera in x and z and in front of it: for each particle the quad of its four vertex halfwords (+0, +8, +0x10 tables) is
 * transformed (RotTransPers4 with matrix DefaultCameraMatrix / ViewMatrix by the particle flag 1), coloured from +0x18, textured from the
 * record `tex` (or, with tex == NULL, from the object `o`'s texture table by the halfword 0x22) and inserted into the ordering table
 * CurrentOrderingTable at depth otz / 8. */
void DrawParticleQuads(Actor *a, QuadObj *o, TexRect *tex, void *list)
{
    Particle *p = P32_GET((*(P32(struct_Particle) *)list));
    s32 dv[3];
    s32 rv[4];
    s16 vtx[4][4];
    s32 pp;
    s32 flag;
    PolyFT4 *prim;
    TexRect *rec;
    u32 i;
    s32 otz;
    u32 *ot;
    s32 dx;
    s32 dz;

    if (p != NULL) {
        if ((u8 *)p < ParticlePool || (u8 *)p > ParticlePool + 0x15D4) {
            return;
        }
    }
    dv[0] = a->x - RenderCameraPosition[0];
    dv[1] = a->y - RenderCameraPosition[1];
    dv[2] = a->z - RenderCameraPosition[2];
    dx = dv[0] < 0 ? -dv[0] : dv[0];
    dz = dv[2] < 0 ? -dv[2] : dv[2];
    if (!(dx < 0x4001) || !(dz < 0x4001)) {
        return;
    }
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)dv, rv);
    if (rv[2] > 0 && p != NULL) {
        for (; p != NULL; p = (Particle *)(uptr)(u32)p->next) {
            if (p->b28 == 0) {
                continue;
            }
            PRIM_TAKE(prim, PolyFT4);
            if (p->flags & 1) {
                SetRotMatrix(DefaultCameraMatrix);
                TransMatrix(DefaultCameraMatrix, rv);
                SetTransMatrix(DefaultCameraMatrix);
            } else {
                SetRotMatrix(ViewMatrix);
                TransMatrix(ViewMatrix, rv);
                SetTransMatrix(ViewMatrix);
            }
            if (tex == NULL) {
                u32 t = p->phase;

                rec = P32_GET(o->rec);
                if (rec == NULL) {
                    rec = P32_GET(P32_GET(o->model)->sets[t >> 13]);
                    if (rec == NULL) {
                        break;
                    }
                }
                rec += t & 0x1FFF;
            } else {
                rec = tex + p->b29;
            }
            for (i = 0; i < 4; i++) {
                vtx[i][0] = p->vx[i];
                vtx[i][1] = p->vy[i];
                vtx[i][2] = p->vz[i];
            }
            otz = RotTransPers4(&vtx[0], &vtx[1], &vtx[3], &vtx[2], (s32 *)&prim->x0, (s32 *)&prim->x1,
                                (s32 *)&prim->x3, (s32 *)&prim->x2, &pp, &flag);
            *(u32 *)&prim->r = *(u32 *)&p->r;
            prim->u0 = rec->u0;
            prim->v0 = rec->v0;
            prim->clut = rec->clut;
            prim->u1 = rec->u1;
            prim->v1 = rec->v1;
            prim->tpage = rec->tpage;
            prim->u2 = rec->u2;
            prim->v2 = rec->v2;
            prim->pad1E = 0;
            prim->u3 = rec->u3;
            prim->v3 = rec->v3;
            prim->pad26 = 0;
            prim->len = 9;
            prim->code = 0x2E;
            if (otz < 0) {
                otz += 7;
            }
            ot = (u32 *)((u8 *)(uptr)(u32)CurrentOrderingTable + (otz >> 3) * 4);
            PRIM_LINK_AT(prim, ot);
        }
    }
    PopMatrix();
}

// 0x800CAFD4
/* Draws and fades the particle chain *list of the actor `a` (position + the particle's halfwords 0..4) as sprites (DrawPerspectiveSprite,
 * texture record byte 0x29 of `tex`, matrix ViewMatrix, primitive flags: halfword 0x16 = particle +6, byte 7 |= 2) and ages it: the
 * angle (+0xC) advances by +0x22, the sizes (+0x10 / +0x12) grow by the descriptor's +0xC / +0xE and the colour bytes shrink by the
 * descriptor's +0x18..0x1A; a particle whose red is not above the descriptor's step gets lifetime 1. */
void DrawFadingParticleSprites(EmitterDesc *d, const s32 *a, TexRect *tex, void *list)
{
    Particle *p = P32_GET((*(P32(struct_Particle) *)list));
    s32 pos[3];
    PolyFT4 *prim = NULL;

    while (p != NULL) {
        pos[0] = a[0] + p->x;
        pos[1] = a[1] + p->y;
        pos[2] = a[2] + p->z;
        DrawPerspectiveSprite((void **)&prim, pos, &p->r, (const u8 *)&tex[p->b29], p->w, p->h, ViewMatrix,
                      (const s16 *)&p->angX);
        if (prim != NULL) {
            prim->tpage = p->tpage;
            prim->code = prim->code | 2;
        }
        p->angZ = (p->angZ + p->phase) & 0xFFF;
        p->w = (u16)p->w + d->growW;
        p->h = (u16)p->h + d->growH;
        if (!(d->fadeR < p->r)) {
            p->b28 = 1;
        }
        p->r = p->r - d->fadeR;
        p->g = p->g - d->fadeG;
        p->b = p->b - d->fadeB;
        p = (Particle *)(uptr)(u32)p->next;
    }
}

// 0x800CB164
/* Ages the particle chain *list: every particle's lifetime (byte 0x28) counts down; a dead one is unlinked and returned to the free
 * list ParticleFreeList; a live one runs the callback `fn` (a result of 0 kills it) and moves by its velocity (+0x1C..0x20: flag 0x20 moves
 * the four corner halfword triples, otherwise the position unless flag 0x100). A chain outside the pool is ignored. */
void UpdateParticleChain(void *list_, u32 (*fn)(Particle *))
{
    P32(struct_Particle) *list = list_;
    Particle *p = P32_GET((*list));
    Particle *prev = NULL;
    Particle *next;
    u32 f;
    u32 i;

    if (p != NULL) {
        if ((u8 *)p < ParticlePool || (u8 *)p > ParticlePool + 0x15D4) {
            return;
        }
    }
    while (p != NULL) {
        if (p->b28 != 0) {
            p->b28 = p->b28 - 1;
        }
        if (p->b28 == 0) {
            if (p == P32_GET(ParticleFreeList)) {
                P32_SET((*list), NULL);
                return;
            }
            next = (Particle *)(uptr)(u32)p->next;
            if (p == P32_GET((*list))) {
                P32_SET((*list), next);
            }
            if (prev != NULL) {
                (prev->next = (u32)(uptr)next);
            }
            (p->next = (u32)(uptr)P32_GET(ParticleFreeList));
            P32_SET(ParticleFreeList, p);
            p = next;
            continue;
        }
        if (fn != NULL) {
            if ((u16)fn((Particle *)p) == 0) {
                p->b28 = 0;
            }
        }
        f = p->flags;
        if (f & 0x20) {
            for (i = 0; (i & 0xFFFF) < 4; i++) {
                p->vx[i & 0xFFFF] = p->vx[i & 0xFFFF] + p->velX;
                p->vy[i & 0xFFFF] = p->vy[i & 0xFFFF] + p->velY;
                p->vz[i & 0xFFFF] = p->vz[i & 0xFFFF] + p->velZ;
            }
        } else if (!(f & 0x100)) {
            p->x = (u16)p->x + (u16)p->velX;
            p->y = (u16)p->y + (u16)p->velY;
            (p->z = (u16)p->z + (u16)p->velZ);
        }
        prev = p;
        p = (Particle *)(uptr)(u32)p->next;
    }
}

// 0x800CB338
/* Ages the particle chain without a callback (UpdateParticleChain with NULL). */
void AgeParticleChain(void *list)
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
u32 ParticleEmitterState(Fsm *f)
{
    ParticleEmitterObj *o = (ParticleEmitterObj *)P32_GET(f->obj);
    EmitterDesc *e = EmitterDescriptors + o->desc;
    u32 st = f->state;
    Particle *p;
    s32 v;

    if (st == 0x19) {
        if (e->flags & 0x100) {
            DrawFlareAtWorldPos(&o->x, 0x2000);
        }
        if (P32_GET(o->list) == NULL) {
            return 2;
        }
    } else {
        if (st < 0x1A && st == 3) {
            P32_SET(o->tex, GetTextureOffset(6));
            o->count = e->count;
            o->timer = 1;
            o->interval = e->interval;
            ClearParticleList(&o->list);
            f->state = 0x1A;
            PlayEffectSoundAt(&o->x, e->sound);
        }
        if (e->flags & 0x100) {
            DrawFlareAtWorldPos(&o->x, 0x2000);
        }
        v = o->count - 1;
        o->count = v;
        if (!(v > 0)) {
            StopAllSourceSounds(o);
            f->state = 0x19;
        }
        v = o->timer - 1;
        o->timer = v;
        if (!(v > 0)) {
            o->timer = o->interval;
            p = AllocParticle((Actor *)o, &o->list);
            if (p != NULL) {
                InitParticleFromEmitter(p, e, P32_GET(o->tex));
            }
        }
    }
    AgeParticleChain(&o->list);
    DrawFadingParticleSprites(e, &o->x, P32_GET(o->tex), &o->list);
    return 0;
}

// 0x800CB540
/* State function of a map particle emitter (probably): needs the model slot word OverlayLoadArea[halfword 0x2A] not 0xF (else returns 2).
 * State 3 clears the list, takes the interval (descriptor +6) as the record's spawn interval (+0x1A), starts the timer ClearSoundSlot
 * and goes to state 0x22 (record byte 0x13 below 0x80) or 0x23; state 0x1A and the other states keep the emitter running: by the
 * distance to the camera it starts (< 0x2600, PlaySoundAtSource) or stops (> 0x2800, StopSourceSoundInSlot) the ambient sound of the descriptor
 * (+0x12), spawns a particle every interval; state 0x19 ends it (StopAllSourceSounds, ClearSoundSlot, state 0x22). Finally the list is aged
 * and drawn. Returns 0 (or 2 when the model is not ready). */
u32 MapParticleEmitterState(Fsm *f)
{
    MapEmitterObj *o = (MapEmitterObj *)P32_GET(f->obj);
    FsmParams *rec = P32_GET(o->rec);
    EmitterDesc *e = EmitterDescriptors + (s8)rec->b10;
    TexRect *tex = (TexRect *)GetTextureOffset(6);
    u32 st;
    s32 dist;
    Particle *p;

    if ((((u32 *)OverlayLoadArea)[o->slot] & 0xF) == 0xF) {
        return 2;
    }
    st = f->state;
    if (st == 3) {
        ClearParticleList(&o->list);
        rec->h1A = e->interval;
        o->timer = 1;
        ClearSoundSlot((u8 *)&o->snd);
        f->state = rec->b13 < 0x80 ? 0x22 : 0x23;
        goto draw;
    }
    if (st == 0x22) {
        goto draw;
    }
    if (st == 0x19) {
        StopAllSourceSounds(o);
        ClearSoundSlot((u8 *)&o->snd);
        ClearParticleList(&o->list);
        f->state = 0x22;
        goto draw;
    }
    if (st == 0x1A) {
        f->state = 0x23;
    }
    if (e->sound != 0) {
        dist = ApproxDistance2D(RenderCameraPosition[0] - o->x, RenderCameraPosition[2] - o->z);
        if (o->snd == -1) {
            if (dist < 0x2600) {
                PlaySoundAtSource(&o->x, e->soundId, (u8 *)&o->snd, 0);
            }
        } else if (dist > 0x2800) {
            StopSourceSoundInSlot(&o->x, e->soundId, (u8 *)&o->snd);
        }
    }
    o->timer = o->timer - 1;
    if (o->timer <= 0) {
        o->timer = rec->h1A;
        p = AllocParticle((Actor *)o, &o->list);
        if (p != NULL) {
            InitParticleFromEmitter(p, e, tex);
        }
    }
draw:
    if (P32_GET(o->list) != NULL) {
        AgeParticleChain(&o->list);
        DrawFadingParticleSprites(e, &o->x, tex, &o->list);
    }
    return 0;
}
