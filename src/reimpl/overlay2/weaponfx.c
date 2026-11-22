/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra -fno-store-merging */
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
void DrawScreenQuad(s32 x, s32 y, const TexRect *tex, u32 bright_, u32 scale_, const u8 *col)
{
    PolyFT4 *prim = (PolyFT4 *)(uptr)(u32)PrimitiveBufferCursor;
    u32 scale = scale_ & 0xFFFF;
    u32 bright = bright_ & 0xFFFF;
    s32 dw;
    s32 dh;

    if (!(PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd)) {
        return;
    }
    PrimitiveBufferCursor = PrimitiveBufferCursor + 0x28;
    PrimitiveCount = PrimitiveCount + 1;
    dw = (tex->u1 - tex->u0) * scale;
    dh = (tex->v2 - tex->v0) * scale;
    *(u32 *)&prim->u0 = *(const u32 *)&tex->u0;
    *(u32 *)&prim->u1 = *(const u32 *)&tex->u1;
    *(u32 *)&prim->u2 = *(const u16 *)&tex->u2;
    *(u32 *)&prim->u3 = *(const u16 *)&tex->u3;
    prim->x0 = (u16)x;
    prim->y0 = (u16)y;
    prim->y1 = (u16)y;
    prim->x2 = (u16)x;
    prim->x1 = (u16)(x + (dw >> 12));
    prim->x3 = (u16)(x + (dw >> 12));
    prim->y2 = (u16)(y + (dh >> 12));
    prim->y3 = (u16)(y + (dh >> 12));
    prim->r = (col[0] * bright) >> 12;
    prim->g = (col[1] * bright) >> 12;
    prim->len = 9;
    prim->code = 0x2E;
    prim->b = (col[2] * bright) >> 12;
    PRIM_LINK(prim);
}

// 0x800CD558
/* Screen space spiral effect around the centre (0xA0, 0x78) of the screen: for the point `v` (x, y halfwords; ignored outside -0x20
 * .. 0x160) six rings are stepped; each ring moves the point along the ray from the centre by a pseudo random distance
 * (angle table SineTable, phase FlarePhaseTable, index modulo 400) and draws a flare quad (DrawScreenQuad) with texture
 * FlareRingIndexTable[ring] and a colour from the wave table. `bright` is the overall brightness. */
void DrawFlareSpiral(s16 *v, int bright)
{
    s32 x = v[0];
    s32 fp;
    s32 s4;
    s32 s2;
    s32 a1;
    s32 a3;
    s32 t;
    s32 k;
    u8 *tex;
    s16 *s0;
    s32 s5;
    u8 col[4];
    s32 nx;
    s32 ny;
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
    s0 = (s16 *)(FlarePhaseTable);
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
            idx = *(s16 *)((u8 *)FlareRingIndexTable + s5);
            DrawScreenQuad((s16)v[0], (s16)v[1], (const TexRect *)(tex + idx * 16), bright & 0xFFFF, a3 & 0xFFFF, col);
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
void DrawFlareAtWorldPos(const s32 *pos, int bright)
{
    s16 sv[4];
    struct {
        s16 x;
        s16 y;
        s32 pad;
    } sxy;
    s32 p;
    s32 flag;
    long r;

    PushMatrix();
    sv[0] = pos[0] - RenderCameraPosition[0];
    sv[1] = pos[1] - RenderCameraPosition[1];
    sv[2] = pos[2] - RenderCameraPosition[2];
    TransMatrix(DefaultCameraMatrix, ZeroVector);
    SetRotMatrix(DefaultCameraMatrix);
    SetTransMatrix(DefaultCameraMatrix);
    r = RotTransPers((void *)sv, (s32 *)&sxy, &p, &flag);
    PopMatrix();
    if (r > 0 && (u16)((u16)sxy.x + 0x20) < 0x181) {
        DrawFlareSpiral((s16 *)&sxy, (s16)bright);
    }
}

// 0x800CD93C
/* Particle update: on the first frame only marks it initialised; afterwards (flag 2) the size shrinks to three quarters (+1) and the
 * green / blue colour fades by 0x10 per frame. Returns 1. */
u32 ParticleShrinkFade(Particle *p)
{
    u32 f = p->flags;

    if (!(f & 4)) {
        p->flags = f | 4;
        return 1;
    }
    p->flags = f | 2;
    p->w = (p->w * 3) >> 2;
    p->h = (p->h * 3) >> 2;
    p->g = p->g - 0x10;
    p->b = p->b - 0x10;
    p->w = (u16)p->w + 1;
    p->h = (u16)p->h + 1;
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
u32 MuzzleFlashState(Fsm *f)
{
    FxObj *s7 = (FxObj *)P32_GET(f->obj);
    FxObj *s4 = (FxObj *)(uptr)(u32)s7->w4C;
    u8 *s5 = (u8 *)&s7->flags;
    u32 st = f->state;
    u8 *tbl;
    u32 n;
    u32 diff;
    u8 mat[32];
    u8 mat2[32];
    s16 sv[4];
    s16 ang[4];
    u16 yaw;
    Actor *s1;
    Vehicle *s6;
    Particle *s2;
    Particle *s0;
    Particle *s1p;
    u32 fp;
    u32 i;
    s32 z;

    if (st == 0x19) {
        if (s7->flags != 0) {
            goto draw;
        }
        return 2;
    }
    if (st < 0x1A && st == 3) {
        (s7->model = (u32)(uptr)GetTextureOffset(6));
        f->state = 0x1A;
        ClearParticleList(s5);
    }
    AgeParticleChain(s5);
    diff = EffectModeBits[0] & 3;
    if (AreaVariant[0] == 2) {
        if (diff == 0) {
            tbl = ScreenQuadTableB;
            n = 1;
        } else if (diff == 1) {
            tbl = ScreenQuadTableD;
            n = 1;
        } else {
            return 2;
        }
    } else {
        if (diff == 0) {
            tbl = ScreenQuadTableA;
            n = 6;
        } else if (diff == 2) {
            tbl = ScreenQuadTableC;
            n = 2;
        } else {
            return 2;
        }
    }
    yaw = s4->rotY;
    BuildRotationMatrix((s16 *)&s4->rotX, mat);
    s1 = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    s6 = NULL;
    if (s7->w3C != 0 || !(s1->stateFlags & 4)) {
        fp = 1;
    } else {
        s6 = (Vehicle *)P32_GET(((Fsm *)(uptr)(u32)s1->attacker)->obj);
        ang[0] = s6->pitch;
        ang[1] = s6->yaw;
        ang[2] = s6->roll;
        ang[0] = (-ang[0]) & 0xFFF;
        BuildRotationMatrix(ang, mat2);
        MulMatrix(mat, mat2);
        fp = (s16)s1->stickY > 0;
    }
    s2 = (Particle *)(uptr)(u32)s7->flags;
    for (i = 0; i < n; i++) {
        sv[0] = FLD16(tbl, i * 8);
        sv[1] = FLD16(tbl, i * 8 + 2);
        sv[2] = FLD16(tbl, i * 8 + 4);
        if (s7->w3C != 0) {
            z = ((ModelEntry *)(uptr)(u32)s4->model)->bound[2];
            sv[2] = sv[2] + z / 3;
        }
        s0 = s2;
        if (s2 != NULL) {
            s2 = (Particle *)(uptr)(u32)s2->next;
        } else {
            s0 = (Particle *)AllocParticle((Actor *)s4, s5);
        }
        if (s0 != NULL) {
            s0->angX = 0;
            s0->angY = 0;
            s0->angZ = 0;
            s0->velX = 0;
            s0->velY = 0;
            s0->velZ = 0;
            s0->r = (GetRandomNumber() & 0x3F) + 0xB4;
            s0->g = (GetRandomNumber() & 0x3F) + 0xB4;
            s0->b = 0x80;
            if ((fp & 0xFFFF) == 0) {
                s0->r = s0->r >> 1;
                s0->b = s0->b >> 1;
                s0->g = s0->g >> 1;
            }
            s0->w = 0x80;
            s0->h = 0x80;
            s0->angZ = GetRandomNumber() & 0xFFF;
            s0->b29 = 0x3F;
            s0->flags = 0;
            s0->b28 = 3;
            ApplyMatrixSV(mat, sv, (u8 *)s0);
        }
        if ((fp & 0xFFFF) != 0) {
            s0 = s2;
            if (s0 != NULL) {
                s2 = (Particle *)(uptr)(u32)s0->next;
                s1p = s2;
            } else {
                s0 = (Particle *)AllocParticle((Actor *)s4, s5);
                s1p = s2;
            }
            if (s1p != NULL) {
                s2 = (Particle *)(uptr)(u32)s1p->next;
            } else {
                s1p = (Particle *)AllocParticle((Actor *)s4, s5);
            }
            if (s0 != NULL) {
                if (s1p == NULL) {
                    s0->velX = 0;
                    s0->b28 = 0;
                } else {
                    u32 c;

                    s0->velX = 0;
                    s0->velY = 0;
                    s0->velZ = 0;
                    s1p->velX = 0;
                    s1p->velY = 0;
                    s1p->velZ = 0;
                    c = (GetRandomNumber() & 0x3F) | 0x80;
                    s0->r = c;
                    s1p->r = c;
                    c = (GetRandomNumber() & 0x3F) | 0x80;
                    s0->g = c;
                    s1p->g = c;
                    s0->b = 0x80;
                    s1p->b = 0x80;
                    c = (GetRandomNumber() & 7) | 0x20;
                    s0->b29 = c;
                    s1p->b29 = c;
                    s0->flags = 1;
                    s1p->flags = 1;
                    s0->b28 = 3;
                    s1p->b28 = 3;
                    {
                        u32 hgt;

                        if (s6 != NULL && (s6->flags & 0x4000)) {
                            hgt = 0x180;
                            sv[2] = sv[2] - 0x16D;
                        } else {
                            hgt = 0x100;
                            sv[2] = sv[2] - 0xDB;
                        }
                        s0->w = 0x40;
                        s1p->w = 0x40;
                        s0->h = hgt;
                        s1p->h = hgt;
                    }
                    ApplyMatrixSV(mat, sv, (u8 *)s0);
                    s1p->x = (u16)s0->x;
                    s1p->y = (u16)s0->y;
                    (s1p->z = (u16)s0->z);
                    s0->angX = 0;
                    s0->angY = yaw + 0x400;
                    s0->angZ = 0x400;
                    s1p->angX = 0x400;
                    s1p->angY = 0;
                    s1p->angZ = 0x1000 - yaw;
                }
            }
        }
    }
draw:
    UpdateParticleChain(s5, (u32 (*)(Particle *))ParticleShrinkFade);
    DrawParticleChain((Actor *)s4, (void *)(uptr)(u32)s7->model, s5);
    return 0;
}

// 0x800CDF24
/* Creates the muzzle flash effect object for the owner actor `owner` with the parameter `param` (stored in +0x3C of its block, the owner
 * in +0x4C): not while GameFlags has bit 0x40; takes a slot with the state function MuzzleFlashState (class 0x1100), state 3, and links it
 * into the list EffectSlotList. Returns the slot, or NULL. */
FileSlot *CreateMuzzleFlash(void *owner, int param_)
{
    u32 param = param_;
    Fsm *s;
    FxObj *blk;

    if (GameFlags & 0x40) {
        return NULL;
    }
    s = AllocFileSlot(NULL, -1);
    if (s == NULL) {
        return NULL;
    }
    s->w08 = (u32)(uptr)MuzzleFlashState;
    s->flags = (u8)s->flags | 0x1100;
    blk = (FxObj *)P32_GET(s->obj);
    blk->w3C = param & 0xFFFF;
    blk->w4C = (u32)(uptr)owner;
    s->state = 3;
    InsertSlotAtFront(P32_GET(EffectSlotList[0]), s);
    return s;
}

// 0x800CDFCC
/* Ends the muzzle flash effect of the owner actor: finds the object of class 0x1100 in the list EffectSlotList whose owner (+0x4C) is
 * `owner` and sets it to state 0x19. */
void EndMuzzleFlash(void *owner)
{
    Fsm *n = RewindListCursor(P32_GET(EffectSlotList[0]));

    while (n != NULL) {
        if ((n->flags & 0xFF00) == 0x1100 && ((FxObj *)P32_GET(n->obj))->w4C == (u32)(uptr)owner) {
            n->state = 0x19;
            return;
        }
        n = AdvanceListCursor(P32_GET(EffectSlotList[0]));
    }
}

// 0x800CE06C
/* Particle update: marks it initialised on the first frame; afterwards the size shrinks by 0x15 per frame and the colour fades
 * (red -6, green -3, blue -0x12). Returns 1. */
u32 ParticleShrinkFade2(Particle *p)
{
    u32 f = p->flags;

    if (!(f & 4)) {
        p->flags = f | 4;
        return 1;
    }
    p->h = (u16)p->h - 0x15;
    p->r = p->r - 6;
    p->w = (u16)p->w - 0x15;
    p->b = p->b - 0x12;
    p->g = p->g - 3;
    return 1;
}

// 0x800CE0D0
/* State function of the player's weapon glow effect (probably): the object follows the player's position; state 3 clears the list
 * (state 0x1A); every frame, unless the weapon halfword id is 0x43 / 0x44, it creates a glow particle (texture 0x3F, size 0xAA,
 * colour about (0x32, 0x1E, 0x96), life 8, flags 0x202) at each of the six weapon points whose bit is set in the halfword 0x11B8 of the
 * player record, ages the list with ParticleShrinkFade2 and draws it. State 0x19 waits for the list to run out. Returns 0 (running) or 2. */
u32 WeaponGlowState(Fsm *f)
{
    Actor *pl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    FxObj *obj = (FxObj *)P32_GET(f->obj);
    MocapObj *rec = P32_GET(pl->mocap);
    u8 *list = (u8 *)&obj->flags;
    u32 st;
    u32 i;
    Particle *p;
    Vec3 *src;
    u16 *w;
    void *tex;

    obj->x = pl->x;
    obj->y = pl->y;
    (obj->z = pl->z);
    st = f->state;
    if (st == 0x19) {
        goto draw;
    }
    if (st < 0x1A && st == 3) {
        ClearParticleList(list);
        f->state = 0x1A;
    }
    (obj->model = (u32)(uptr)GetTextureOffset(6));
    w = (u16 *)P32_GET(rec->list);
    if (w == NULL) {
        goto draw;
    }
    if ((u32)(*w - 0x43) < 2) {
        goto draw;
    }
    for (i = 0; i < 6; i++) {
        u32 bit = 1u << i;

        if ((P32_GET(pl->mocap)->eventBits & bit) == (bit & 0xFFFF)) {
            p = (Particle *)AllocParticle((Actor *)obj, list);
            if (p != NULL) {
                src = &rec->pt[i];
                p->x = src->x - obj->x;
                p->y = src->y - (u32)obj->y;
                p->h = 0xAA;
                p->w = 0xAA;
                p->velX = 0;
                p->velY = 0;
                p->velZ = 0;
                p->angX = 0;
                p->angY = 0;
                p->angZ = 0;
                p->b29 = 0x3F;
                (p->z = src->z - obj->z);
                p->r = (GetRandomNumber() & 0x1F) + 0x32;
                p->g = (GetRandomNumber() & 0x1F) + 0x1E;
                p->b = (GetRandomNumber() & 0x1F) + 0x96;
                p->b28 = 8;
                p->phase = i;
                p->flags = p->flags | 0x202;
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
u32 ParticleBrightFlicker(Particle *p)
{
    if (!(p->flags & 4)) {
        p->b29 = 0x3E;
        p->w = 0x80;
        p->h = 0x80;
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->b28 = 8;
        p->flags = p->flags | 6;
    }
    p->r = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p->b28 / 8;
    p->g = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p->b28 / 8;
    p->b = (s32)((GetRandomNumber() & 0x7F) + 0x80) * p->b28 / 8;
    return 1;
}

// 0x800CE404
/* State function of a ring of three orbiting sparks around the owner actor (+0x4C of the block): the three particles orbit at 120
 * degree spacing with the two phases (+0x3C / +0x40) advancing by 0x15E / 0x1C2 per frame; each frame it creates the particles
 * (AllocParticle) with x / z from the sine table / 16 and y from the second phase. The list is aged with ParticleBrightFlicker and drawn. State
 * 0x19 ends when the list head is NULL or outside the pool (returns 2). Returns 0 or 2. */
u32 OrbitingSparksState(Fsm *f)
{
    FxObj *s0 = (FxObj *)P32_GET(f->obj);
    u8 *s4 = (u8 *)(uptr)(u32)s0->w4C;
    u8 *s3 = (u8 *)&s0->flags;
    u32 st = f->state;
    Particle *p;
    u8 *head;
    s32 i;
    s32 a0;
    s32 ang;

    (s0->model = (u32)(uptr)GetTextureOffset(6));
    if (st == 0x19) {
        head = (u8 *)(uptr)(u32)s0->flags;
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
        f->state = 0x1A;
        s0->w3C = GetRandomNumber() & 0xFFF;
        s0->w40 = GetRandomNumber() & 0xFFF;
    }
    s0->w3C = s0->w3C + 0x15E;
    s0->w40 = s0->w40 + 0x1C2;
    for (i = 0; (s8)i < 3; i++) {
        p = AllocParticle((Actor *)s4, s3);
        if (p != NULL) {
            a0 = (s32)((u32)i << 24) >> 12;
            a0 = a0 / 3;
            ang = (a0 + (s32)s0->w3C) & 0xFFF;
            p->x = SineTable[ang] >> 4;
            (p->z = SineTable[(ang + 0x400) & 0xFFF] >> 4);
            p->y = SineTable[(a0 + (s32)s0->w40) & 0xFFF] >> 4;
        }
    }
draw:
    UpdateParticleChain(s3, (u32 (*)(Particle *))ParticleBrightFlicker);
    DrawParticleChain((Actor *)s4, (void *)(uptr)(u32)s0->model, s3);
    return 0;
}

// 0x800CE5FC
/* Creates the spark ring effect object for the owner actor `owner` (state function OrbitingSparksState, class 0x1300, owner in +0x4C of its
 * block) and links it into the list EffectSlotList. Returns the slot, or NULL. */
FileSlot *CreateOrbitingSparks(void *owner)
{
    Fsm *s = AllocFileSlot(NULL, -1);
    FxObj *blk;

    if (s == NULL) {
        return NULL;
    }
    s->w08 = (u32)(uptr)OrbitingSparksState;
    s->flags = (u8)s->flags | 0x1300;
    blk = (FxObj *)P32_GET(s->obj);
    blk->w4C = (u32)(uptr)owner;
    InsertSlotAtFront(P32_GET(EffectSlotList[0]), s);
    return s;
}

// 0x800CE678
/* Ends the spark ring effect of the owner actor: finds the class 0x1300 object of the list EffectSlotList whose owner (+0x4C) is `owner` and
 * sets it to state 0x19. */
void EndOrbitingSparks(void *owner)
{
    Fsm *n = RewindListCursor(P32_GET(EffectSlotList[0]));

    while (n != NULL) {
        if ((n->flags & 0xFF00) == 0x1300 && ((FxObj *)P32_GET(n->obj))->w4C == (u32)(uptr)owner) {
            n->state = 0x19;
            return;
        }
        n = AdvanceListCursor(P32_GET(EffectSlotList[0]));
    }
}

// 0x800CE718
/* State function of the player's shadow-trail / charge glow (probably): the object follows the player's position; each frame (except
 * state 0x19) it creates a grey particle at the player (AllocParticle, flags 2); when the player's halfword 0x90 reaches 0 the state goes
 * to 0x19. The list is aged with ParticleFallingEmber and drawn at the player's record point (+0x1158, y - 0x100). State 0x19 ends when the
 * list is empty (returns 2). Returns 0 or 2. */
u32 PlayerGlowState(Fsm *f)
{
    Actor *pl = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    FxObj *s3 = (FxObj *)P32_GET(f->obj);
    u8 *s2 = (u8 *)&s3->flags;
    MocapObj *s4 = P32_GET(pl->mocap);
    u32 st = f->state;
    Particle *p;
    s32 pos[3];

    if (st == 0x19) {
        if (s3->flags == 0) {
            return 2;
        }
        goto draw;
    }
    if (st < 0x1A && st == 3) {
        ClearParticleList(s2);
        (s3->model = (u32)(uptr)GetTextureOffset(6));
        f->state = 0x1A;
    }
    p = AllocParticle((Actor *)pl, s2);
    if (p != NULL) {
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->flags = 2;
    }
    if (pl->timer == 0) {
        f->state = 0x19;
    }
draw:
    UpdateParticleChain(s2, (u32 (*)(Particle *))ParticleFallingEmber);
    pos[0] = s4->pt[6].x;
    pos[1] = s4->pt[6].y - 0x100;
    pos[2] = s4->pt[6].z;
    DrawParticleChain((Actor *)pos, (void *)(uptr)(u32)s3->model, s2);
    return 0;
}

// 0x800CE87C
/* Creates the player glow effect object (state function PlayerGlowState, class 0xE00) and links it into the list EffectSlotList. Returns the
 * slot, or NULL. */
FileSlot *CreatePlayerGlow(void)
{
    Fsm *s = AllocFileSlot(NULL, -1);

    if (s == NULL) {
        return NULL;
    }
    s->w08 = (u32)(uptr)PlayerGlowState;
    s->flags = (u8)s->flags | 0xE00;
    InsertSlotAtFront(P32_GET(EffectSlotList[0]), s);
    return s;
}

// 0x800CE8E4
/* Allocates the 0x1000 byte ring buffer TrailBuffer of the line segment trail (128 entries of 32 bytes) and empties it. */
void AllocTrailBuffer(void)
{
    P32_SET(TrailBuffer, AllocMemory(0x1000));
    TrailStart = 0;
    TrailTail = 0;
}

// 0x800CE91C
/* Frees the trail ring buffer TrailBuffer (if any) and empties the ring. */
void FreeTrailBuffer(void)
{
    if (P32_GET(TrailBuffer) != NULL) {
        FreeMemory(P32_GET(TrailBuffer));
    }
    TrailStart = 0;
    TrailTail = 0;
}

// 0x800CE958
/* Adds a line segment from `a` to `b` to the trail ring buffer when its length (octagon approximation of |dx|, |dz|) exceeds 0x80:
 * the entry holds a (+0), b (+0x10) and the active flag 1 (+0xC); when the ring is full the oldest entry is dropped. */
void AddTrailSegment(void *a_, const void *b_)
{
    s32 *a = (s32 *)a_;
    const s32 *b = (const s32 *)b_;
    s32 dx;
    s32 dz;
    s32 d;
    s32 tail;
    s32 idx;
    TrailSeg *e;

    if (P32_GET(TrailBuffer) == NULL) {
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
    tail = TrailTail;
    e = (TrailSeg *)P32_GET(TrailBuffer) + tail;
    e->b[0] = b[0];
    e->b[1] = b[1];
    e->b[2] = b[2];
    e->a[0] = a[0];
    e->a[1] = a[1];
    e->a[2] = a[2];
    e->live = 1;
    idx = (tail + 1) & 0x7F;
    if (idx == TrailStart) {
        TrailStart = (idx + 1) & 0x7F;
    }
    TrailTail = idx;
}

// 0x800CEA8C
/* Draws the trail ring buffer TrailBuffer as flat quads (GPU code 0x2A, colour TrailColour) with additive blending: for every active
 * segment within 0x7E00 of the camera (older ones are dropped by moving the ring start TrailStart) and in front of the camera the
 * segment is projected (RotTransPers4) as a quad with a width of 192 perpendicular to its length, put into the ordering table at depth
 * otz / 8 (otz above 100 is lowered by 0x40) and followed by a draw mode primitive (SetDrawTPage with the tpage of the texture record
 * D_8006... page 6, entry +6 / +0xA by AreaVariant == 2). Stops when the primitive buffer is nearly full. */
void DrawTrail(void)
{
    s32 i;
    s32 head;
    TrailSeg *e;
    s32 rel[3];
    s32 out[3];
    s16 sv[4][4];
    TexRect *tex;
    PolyF4 *prim;
    u32 *prim2;
    u32 *ot;
    s32 dx;
    s32 dz;
    s32 ax;
    s32 az;
    s32 d;
    s32 t1;
    s32 t0;
    s32 pp;
    s32 flag;
    s32 otz;
    u32 tpage;

    if (P32_GET(TrailBuffer) == NULL) {
        return;
    }
    tex = (TexRect *)GetTextureOffset(6);
    PushMatrix();
    SetRotMatrix(DefaultCameraMatrix);
    head = (s16)TrailStart;
    if (head == (s16)TrailTail) {
        goto done;
    }
    if (!(PrimitiveBufferCursor + 0xA0 < PrimitiveBufferEnd)) {
        goto done;
    }
    i = head;
    for (;;) {
        e = (TrailSeg *)P32_GET(TrailBuffer) + (s16)i;
        if (e->live != 0) {
            if (ApproxDistanceXZ(RenderCameraPosition, e) >= 0x7E01) {
                e->live = 0;
                goto old;
            }
            rel[0] = e->b[0] - RenderCameraPosition[0];
            rel[1] = e->b[1] - RenderCameraPosition[1];
            rel[2] = e->b[2] - RenderCameraPosition[2];
            ApplyRotMatrixLV(rel, out);
            ax = rel[0] < 0 ? -rel[0] : rel[0];
            az = rel[2] < 0 ? -rel[2] : rel[2];
            if (!(ax < 0x4001) || !(az < 0x4001) || !(out[2] > 0)) {
                goto next;
            }
            TransMatrix(DefaultCameraMatrix, out);
            SetTransMatrix(DefaultCameraMatrix);
            sv[0][0] = e->a[0] - RenderCameraPosition[0] - rel[0];
            sv[0][1] = e->a[1] - RenderCameraPosition[1] - rel[1];
            sv[0][2] = e->a[2] - RenderCameraPosition[2] - rel[2];
            sv[1][0] = e->b[0] - RenderCameraPosition[0] - rel[0];
            sv[1][1] = e->b[1] - RenderCameraPosition[1] - rel[1];
            sv[1][2] = e->b[2] - RenderCameraPosition[2] - rel[2];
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
            prim = (PolyF4 *)(uptr)(u32)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 0x18;
            PrimitiveCount = PrimitiveCount + 1;
            otz = RotTransPers4(&sv[0], &sv[1], &sv[2], &sv[3], (s32 *)&prim->x0, (s32 *)&prim->x1, (s32 *)&prim->x2,
                                (s32 *)&prim->x3, &pp, &flag);
            prim->len = 5;
            *(u32 *)&prim->r = TrailColour;
            prim->code = 0x2A;
            if (!(otz < 0x65)) {
                otz -= 0x40;
            }
            if (otz < 0) {
                otz += 7;
            }
            ot = (u32 *)((u8 *)(uptr)(u32)CurrentOrderingTable + (otz >> 3) * 4);
            PRIM_LINK_AT(prim, ot);
            prim2 = (u32 *)(uptr)(u32)PrimitiveBufferCursor;
            PrimitiveBufferCursor = PrimitiveBufferCursor + 8;
            PrimitiveCount = PrimitiveCount + 1;
            if (AreaVariant[0] == 2) {
                tpage = tex->tpage;
            } else {
                tpage = tex->tpage2;
            }
            SetDrawTPage(prim2, 1, 1, tpage);
            PRIM_LINK_AT(prim2, ot);
            goto next;
        }
    old:
        if ((s16)i == (s16)TrailStart) {
            TrailStart = ((s16)i + 1) & 0x7F;
        }
    next:
        i = ((s16)i + 1) & 0x7F;
        if (i == (s16)TrailTail) {
            break;
        }
        if (!(PrimitiveBufferCursor + 0xA0 < PrimitiveBufferEnd)) {
            break;
        }
    }
done:
    PopMatrix();
}
