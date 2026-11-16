/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf */
/* OVERLAY2.OVL 0x8008FEA4-0x80092770: actor / map helpers of the game overlay (map cell lookup, actor reset, small utilities). */
#include "ovl2.h"

// 0x8008FEA4
/* Saves the current frame state (func_8004F854) in D_800D2688. */
void func_8008FEA4(void)
{
    D_800D2688 = func_8004F854();
}

// 0x8008FECC
/* Frame teardown: the three SDK / core calls that finish a frame, then restores the state saved by func_8008FEA4. */
void func_8008FECC(void)
{
    func_8002DBF0();
    func_80050558();
    func_8004F86C(D_800D2688);
    func_8004F558();
}

// 0x80090400
/* Map cell lookup of the actor's position (cell = x >> 15 + (z >> 15) * 128); when it differs from the cell the actor is
 * registered in, reads the cell's table word (low nibble = world object). The result is not used by the callers. */
u32 Debug_Info_ovl2(void *unused, Actor *a, const void *unused2)
{
    s16 idx = (a->x >> 15) + ((a->z >> 15) << 7);

    if (idx != a->cell) {
        u32 w = ((u32 *)D_80010000)[idx];
        (void)(w & 0xF);
        return w;
    }
    return idx << 2;
}

// 0x80090448
/* Re-registers the actor in the world object of the map cell it stands in (Actor.map, 0 when the cell has no object) and
 * points Actor.tile at the 8 byte record of the object's table under the actor's position. */
void func_80090448(Actor *a)
{
    s32 x = a->x;
    s32 z = a->z;
    int idx = (x >> 15) + ((z >> 15) << 7);
    int bx = (x & 0x7FFF) >> 9;
    int bz = (z & 0x7FFF) >> 9;

    if ((s16)idx != a->cell) {
        u32 obj = ((u32 *)D_80010000)[(s16)idx] & 0xF;

        if (obj != 0xF && obj < 8) {
            a->cell = idx;
            a->map = MAP_OBJ(obj);
        } else {
            a->map = NULL;
            a->cell = -1;
        }
    }
    if (a->map != NULL) {
        a->tile = a->map->table + a->map->f218 * bz * 8 + bx * 8;
    } else {
        a->tile = NULL;
    }
}

// 0x8009053C
/* Cached lookup of the 8 byte object record at (x, z) (func_800337C8): the result is kept while the 512 unit block of
 * both coordinates stays the same. */
u8 *func_8009053C(int x, int z)
{
    int bx = x & ~0x1FF;

    if (bx != D_800D2690 || (z & ~0x1FF) != D_800D2694) {
        D_800D2698 = func_800337C8(x, z);
        D_800D2690 = bx;
        D_800D2694 = z & ~0x1FF;
    }
    return D_800D2698;
}

// 0x80090994
/* Clamp helper: `value` minus 197/256 of the height value of model 6 (and minus another 100 when the mode bits of
 * D_800D28C8 are 1 or 2). */
int func_80090994(int value)
{
    ModelEntry *e = Models_GetEntry(6);
    int h = (e->bound[1] * 197) / 256;
    int r = value - h;

    if ((u8)((D_800D28C8[0] & 3) - 1) < 2) {
        r -= 100;
    }
    return r;
}

// 0x8009100C
/* Clamps `v` to the line heights at the actor's position: a lower limit from func_80033B94, an upper from func_80033ACC
 * (returns the lower one when v is below it, the upper when v is above it, else v). */
int func_8009100C(int v, Actor *a)
{
    int lo = MsgOffset3(a->tile, a->x, a->z);
    int hi = func_80033ACC(a->tile, a->x, a->z);

    if (lo < v) {
        return lo;
    }
    if (v < hi) {
        return hi;
    }
    return v;
}

// 0x80091920
/* Scales the horizontal part of `v` (x and z, y is kept) to a length of `len - sub` (func_8002E73C normalises it to ONE);
 * both zero when that is not positive. */
void func_80091920(Vec3 *v, int len, int sub)
{
    int s = len - sub;
    Vec3 t;

    if (s <= 0) {
        v->x = 0;
        v->z = 0;
    } else {
        t.x = v->x;
        t.y = v->y;
        t.z = v->z;
        func_8002E73C(&t);
        t.x = (t.x * s) / ONE;
        t.z = (t.z * s) / ONE;
        v->x = t.x;
        v->y = t.y;
        v->z = t.z;
    }
}

// 0x80091A40
/* Copies the position `src` to `dst` when they lie in different map blocks (x >> 15, z >> 15); returns 1 when copied, else 0. */
int func_80091A40(void *unused, const Vec3 *src, Vec3 *dst)
{
    u16 sx = (u32)src->x >> 15;
    u16 sz = (u32)src->z >> 15;

    if (sx != (u16)((u32)dst->x >> 15) || sz != (u16)((u32)dst->z >> 15)) {
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        return 1;
    }
    return 0;
}

// 0x80091E60
/* Pushes an actor away from the edge columns/rows of the map: out = (+-0x15E, 0, +-0x15E) when the block of `pos` is
 * 0x1D..0x1F (negative) or 0x20..0x22 (positive) in x / z (blocks of 512 units, 64 per side), else 0. */
void func_80091E60(s16 *out, const Vec3 *pos)
{
    s16 loc[4] = {D_8008D088[0], D_8008D088[1], D_8008D088[2], D_8008D088[3]};
    int bx, bz;

    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    bx = (pos->x / 512) & 0x3F;
    bz = (pos->z / 512) & 0x3F;
    if ((u32)(bx - 0x1D) < 3) {
        loc[0] = -0x15E;
    } else if ((u32)(bx - 0x20) < 3) {
        loc[0] = 0x15E;
    }
    if ((u32)(bz - 0x1D) < 3) {
        loc[2] = -0x15E;
    } else if ((u32)(bz - 0x20) < 3) {
        loc[2] = 0x15E;
    }
    loc[1] = 0;
    out[0] = loc[0];
    out[1] = loc[1];
    out[2] = loc[2];
}

// 0x80091FC0
/* Moves an actor without rotation or collision: builds a move request (speed 0x200, ONE * 16, angle limit 0x300, the
 * owner `owner`) and runs MoveActorSimpleNonRotNonCollide; returns the first halfword of the result block. */
u16 func_80091FC0(void *owner, Actor *a, int unused, MoveOut *out)
{
    MoveReq req;

    req.f00 = 0;
    req.f08 = 0x200;
    req.f0C = ONE * 16;
    req.f10 = 0;
    req.f12 = 0;
    req.f14 = 0x300;
    req.f18 = 0;
    req.f1C = owner;
    req.f20 = 0;
    MoveActorSimpleNonRotNonCollide(&req, a, out);
    return out->h0;
}

// 0x800925EC
/* Resets an actor's motion state: clears the velocity / angle / timer fields, drops the bits of the flag word that
 * belong to an action, clears bit 4 of its flag halfword, sets the 0x7530 counter, and clears the two overlay globals
 * D_800D26FC / D_800D26F4; marks bit 2 of D_800D2A94[0]. */
void func_800925EC(Actor *a)
{
    a->f3C = 0;
    a->f90 = 0;
    a->f58 &= 0xFD7BFD5C;
    *a->f68 &= 0xFFEF;
    a->f60 = 0;
    a->f10 = 0;
    a->f12 = 0;
    a->f14 = 0;
    a->f18 = 0;
    a->f1A = 0;
    a->f1C = 0;
    a->f20 = 0;
    a->f22 = 0;
    a->f24 = 0;
    a->f34 = 0;
    a->f36 = 0;
    a->f38 = 0;
    a->f92 = 0;
    a->f8E = 0x7530;
    D_800D26FC = 0;
    D_800D26F4 = 0;
    D_800D2A94[0] |= 4;
}

// 0x80092684
/* Returns 1 when the actor behind the slot has its kind's byte 0x26 (at most 100) equal to 0. */
int func_80092684(FileSlot *slot)
{
    return ((Actor *)slot->request)->def->b26 == 0;
}

// 0x800926A0
/* Assigns kind `kind` (index into the 0x60 byte table D_800CF4E8) to an actor: restores the kind's three bytes, takes
 * its values 0 / 4 into the actor's halfwords, clears the action bits and the counters, limits byte 0x26 to 100 and
 * registers func_800433EC for the kind's 0x10 pointer. */
void func_800926A0(u32 actor, int kind)
{
    Actor *a = (Actor *)actor;
    ActorDef *d = &D_800CF4E8[(u16)kind];

    a->def = d;
    a->f60 = 0;
    d->b1F = d->b1C;
    d->b20 = d->b1D;
    d->b21 = d->b1E;
    a->f3E &= 0x8FFF;
    a->f42 = d->f00;
    a->b5F = 0xFF;
    a->b5C = 0;
    a->b5D = 0;
    a->b5E = 0;
    a->f8C = 0;
    a->f58 &= ~0x38;
    a->f3E |= d->f04;
    if (d->b26 > 100) {
        d->b26 = 100;
    }
    func_800433EC(d->f10);
}
