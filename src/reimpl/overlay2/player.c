/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x8008FEA4-0x8009B620: hypothetical source file overlay2/player.c (likely; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/player.h"
#include "core/cdaudio.h"
#include "core/channels.h"
#include "core/ifffile.h"
#include "core/map.h"
#include "core/mapquery.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/models.h"
#include "core/objreaction.h"
#include "core/screenfx.h"
#include "core/sfx.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "mocap/mocap.h"
#include "overlay2/actorfx.h"
#include "overlay2/batcomp.h"
#include "overlay2/cameras.h"
#include "overlay2/cape.h"
#include "overlay2/damage.h"
#include "overlay2/enemies.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/events.h"
#include "overlay2/gadgetmenu.h"
#include "overlay2/gamep1.h"
#include "overlay2/hud.h"
#include "overlay2/objhelp.h"
#include "overlay2/particlepool.h"
#include "overlay2/pickups.h"
#include "overlay2/script.h"
#include "overlay2/triggers_lights.h"
#include "overlay2/vehicle.h"
#include "core/debug.h"

/* Pad test of the script commands: true when the pad word `held` has the button mask of function key `k`. */
#define PAD_KEY(held, k) ((PadHeldState[7 + PadMaskIndexByKey[k]] & (held)) != 0)

/* Script step helpers. */
#define SCRIPT_NEXT(r, adv) do { (r)->pc = (u16 *)((u8 *)(r)->pc + (adv)); } while (0)

/* Moves the halfword `h` towards zero by `d` (never past it). */
#define DECAY16(h, d) do { \
        s16 _v = (h); \
        if (_v != 0) { \
            if (_v < 0) { \
                (h) = _v + (d); \
                if ((s16)(h) > 0) { \
                    (h) = 0; \
                } \
            } else { \
                (h) = _v - (d); \
                if ((s16)(h) < 0) { \
                    (h) = 0; \
                } \
            } \
        } \
    } while (0)

/* Stops the move: result block type `t`, the block record that did it, return 1. */
#define MOVE_STOP(t) \
    do { \
        out->h0 = (t); \
        out->f04 = rec; \
        return 1; \
    } while (0)

// 0x8008FEA4
/* Saves the current frame state (NextMemorySerial) in SavedFrameState. */
void SaveFrameState(void)
{
    SavedFrameState = NextMemorySerial();
}

// 0x8008FECC
/* Frame teardown: the three SDK / core calls that finish a frame, then restores the state saved by SaveFrameState. */
void EndFrameAndRestore(void)
{
    FreeDisplayBuffers();
    FreeAllPooledSlots();
    FreeAgedBlocks(SavedFrameState);
    MergeFreeBlocks();
}

// 0x8008FF0C
/* Collision test of a move (the heart of the actor movement): checks the new position out->f0C/f14 against the map
 * block record `rec` of the block it lies in and, when `rec` is not NULL, against the objects of the block (type 5) and the
 * three object lists ObjectQueue / GameSlotQueue / VisibleObjectList (types 6, 7, 10; FindObjectInBox returns the obstacle that is not
 * req->f1C), then against the height of the ground (req->f04 + step height `s4` below the floor => type 2, a step that
 * is too high), special floor kinds selected by req->f14 and the floor byte (walls => type 4, 0x26 / 0xA6 modify the
 * limits, 4..5 raises the step height to 0x200) and the ceiling (req->f00 + f04 below the roof => type 3). Returns 1 and
 * fills `out` (type in h0, `rec` in f04, the obstacle in f08) when the move is blocked, 0 when it is free. A NULL record
 * blocks with type 1. */
int TestMoveCollision(MoveReq *req, const u8 *rec, MoveOut *out)
{
    u32 step;
    int floor;
    int ceil;
    void *obst;
    u32 b;
    u32 h14;
    MapObj *obj;
    int kind;

    if (rec == NULL) {
        out->h0 = 1;
        out->f04 = NULL;
        return 1;
    }
    step = (u16)req->f08;
    floor = GetMessageVerticalOffset(rec, out->f0C, out->f14);
    if (((u16)req->f14 & 0xFF00) == 0x100 && (*(u32 *)((u8 *)CurrentScene[0]->field38 + 0x58) & 0x800000)) {
        floor = ClampFloorHeight(floor);
    }
    ceil = MsgOffset3(rec, out->f0C, out->f14);
    if (rec[2] & 1) {
        obj = GetMapObjectAtPos(out->f0C, out->f14);
        if (obj != NULL) {
            obst = FindObjectInBox(&out->f0C, (u8 *)obj + 0x670, req->f18, (u16)req->f00);
            if (obst != NULL && obst != req->f1C) {
                out->h0 = 5;
                out->f04 = rec;
                out->f08 = obst;
                return 1;
            }
        }
    }
    obst = FindObjectInBox(&out->f0C, ObjectQueue, req->f18, (u16)req->f00);
    if (obst != NULL && obst != req->f1C) {
        out->h0 = 6;
        out->f04 = rec;
        out->f08 = obst;
        return 1;
    }
    obst = FindObjectInBox(&out->f0C, (void *)GameSlotQueue[0], req->f18, (u16)req->f00);
    if (obst != NULL && obst != req->f1C) {
        out->h0 = 7;
        out->f04 = rec;
        out->f08 = obst;
        return 1;
    }
    obst = FindObjectInBox(&out->f0C, VisibleObjectList, req->f18, (u16)req->f00);
    if (obst != NULL && obst != req->f1C) {
        out->h0 = 10;
        out->f04 = rec;
        out->f08 = obst;
        return 1;
    }
    b = (u8)GetObjectTableByteForMessage(rec, out->f0C, out->f14);
    if (b == 0x20) {
        MOVE_STOP(4);
    }
    h14 = (u16)req->f14;
    /* kind: 0 = nothing special, 1 = floor byte table, 2 = 0x26 / 0xA6 check, 3 = 0x32 / 0x40 / 4..5 check */
    kind = 0;
    if (h14 == 0x500 || (h14 >= 0x100 && h14 <= 0x102)) {
        kind = 1;
    } else if (h14 == 0x400 || h14 == 0x1000 || h14 == 0x1200) {
        kind = 2;
    } else if (h14 == 0x800 || h14 == 0x900) {
        kind = 3;
    }
    if (kind == 2) {
        if (b == 0x26) {
            ceil = 0x8000;
        } else if (b == 0xA6) {
            floor = 0;
        }
    } else if (kind == 3) {
        if (b == 0x32 || b == 0x40) {
            MOVE_STOP(4);
        }
        if (b < 0x33 && b >= 4 && b < 6) {
            step = 0x200;
        }
    } else if (kind == 1 && (u32)(b - 4) < 0xDD) {
        switch (b) {
        case 0x0F: case 0x4F: case 0x8F: case 0xCF:
            step = (u16)step * 3 + 0x55;
            break;
        case 0x04: case 0x05: case 0x07: case 0x08: case 0x0E:
        case 0x44: case 0x45: case 0x47: case 0x48: case 0x4E:
        case 0x84: case 0x85: case 0x87: case 0x88: case 0x8E:
        case 0xC4: case 0xC5: case 0xC7: case 0xC8: case 0xCE:
            step = (u16)step << 1;
            break;
        case 0x60:
            MOVE_STOP(4);
        case 0x80:
            if ((u16)req->f14 == 0x500) {
                MOVE_STOP(4);
            }
            break;
        case 0x40:
            if ((u16)req->f14 != 0x500) {
                MOVE_STOP(4);
            }
            break;
        case 0xA0:
            if (EffectModeBits[0] & 3) {
                MOVE_STOP(4);
            }
            break;
        case 0xC0:
            if ((EffectModeBits[0] & 3) != 1) {
                MOVE_STOP(4);
            }
            break;
        case 0xE0:
            if ((EffectModeBits[0] & 3) != 2) {
                MOVE_STOP(4);
            }
            break;
        case 0xA6:
            if (req->f04 < floor) {
                MOVE_STOP(2);
            }
            break;
        default:
            break;
        }
    }
    if (req->f04 + (u16)step < floor) {
        MOVE_STOP(2);
    }
    if (req->f20 != NULL && req->f20 != rec) {
        u32 c = GetObjectTableByteForMessage(req->f20, out->f0C, out->f14) & 0x1F;

        switch (c) {
        case 4: case 5: case 7: case 8: case 11: case 13: case 14: case 15:
            break;
        default:
            if (req->f0C < req->f04 - floor) {
                MOVE_STOP(4);
            }
            break;
        }
    }
    if (ceil <= 0) {
        return 0;
    }
    if (ceil < req->f04 + req->f00) {
        MOVE_STOP(3);
    }
    return 0;
}

// 0x80090400
/* Map cell lookup of the actor's position (cell = x >> 15 + (z >> 15) * 128); when it differs from the cell the actor is
 * registered in, reads the cell's table word (low nibble = world object). The result is not used by the callers. */
u32 LookupActorCell(void *unused, Actor *a, const void *unused2)
{
    s16 idx = (a->x >> 15) + ((a->z >> 15) << 7);

    if (idx != a->cell) {
        u32 w = ((u32 *)OverlayLoadArea)[idx];
        (void)(w & 0xF);
        return w;
    }
    return idx << 2;
}

// 0x80090448
/* Re-registers the actor in the world object of the map cell it stands in (Actor.map, 0 when the cell has no object) and
 * points Actor.tile at the 8 byte record of the object's table under the actor's position. */
void RegisterActorInCell(Actor *a)
{
    s32 x = a->x;
    s32 z = a->z;
    int idx = (x >> 15) + ((z >> 15) << 7);
    int bx = (x & 0x7FFF) >> 9;
    int bz = (z & 0x7FFF) >> 9;

    if ((s16)idx != a->cell) {
        u32 obj = ((u32 *)OverlayLoadArea)[(s16)idx] & 0xF;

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
/* Cached lookup of the 8 byte object record at (x, z) (GetObjectRecordAtPos): the result is kept while the 512 unit block of
 * both coordinates stays the same. */
u8 *LookupCachedObjectRecord(int x, int z)
{
    int bx = x & ~0x1FF;

    if (bx != CachedBlockX || (z & ~0x1FF) != CachedBlockZ) {
        CachedObjectRecord = GetObjectRecordAtPos(x, z);
        CachedBlockX = bx;
        CachedBlockZ = z & ~0x1FF;
    }
    return CachedObjectRecord;
}

// 0x800905CC
/* Moves x by the width of the mover (req->f10, negated when `dir` is set), tests the move in the block at (x, z)
 * (TestMoveCollision into `out`) and, when it is blocked, snaps x to the block edge (next block when `dir`, else just
 * before the block); returns the height value of the (new) block position (GetCellSlopeByZ) minus the width. */
int TestMoveAlongX(MoveReq *req, int x, int z, u32 dir, MoveOut *out)
{
    int off;
    const u8 *rec;

    if ((u16)dir) {
        off = -(u16)req->f10;
    } else {
        off = (u16)req->f10;
    }
    x += off;
    rec = LookupCachedObjectRecord(x, z);
    out->f0C = x;
    out->f14 = z;
    if ((u16)TestMoveCollision(req, rec, out)) {
        if ((u16)dir) {
            x = (x & -0x200) + 0x200;
        } else {
            x = (x & -0x200) - 1;
        }
        rec = LookupCachedObjectRecord(x, z);
    }
    return GetCellSlopeByZ(rec, x, z) - off;
}

// 0x800906C4
/* Same as TestMoveAlongX along z: z is moved by the width, x stays; the final value comes from GetCellSlopeByX. */
int TestMoveAlongZ(MoveReq *req, int x, int z, u32 dir, MoveOut *out)
{
    int off;
    const u8 *rec;

    if ((u16)dir) {
        off = -(u16)req->f10;
    } else {
        off = (u16)req->f10;
    }
    z += off;
    rec = GetObjectRecordAtPos(x, z);
    out->f0C = x;
    out->f14 = z;
    if ((u16)TestMoveCollision(req, rec, out)) {
        if ((u16)dir) {
            z = (z & -0x200) + 0x200;
        } else {
            z = (z & -0x200) - 1;
        }
        rec = LookupCachedObjectRecord(x, z);
    }
    return GetCellSlopeByX(rec, x, z) - off;
}

// 0x800907BC
/* Moves a point from `from` towards `to` (x and z) in two half steps, each half step first along x
 * (TestMoveAlongX) then along z (TestMoveAlongZ), with the collision test of TestMoveCollision; `to` receives the point
 * reached, `ref` supplies the height. Returns the result block type (out->h0), 0 when there is nothing to move. */
u32 MovePointInHalfSteps(MoveReq *req, const Vec3 *from, Vec3 *to, const Vec3 *ref, MoveOut *out)
{
    s32 dx, dz;
    s32 hx[2], hz[2];
    u32 fx, fz;
    s32 x, z;
    int i;

    CachedBlockX = -1;
    CachedBlockZ = -1;
    dx = to->x - from->x;
    dz = to->z - from->z;
    if (dx == 0 && dz == 0) {
        return 0;
    }
    fx = (u32)dx >> 31;
    fz = (u32)dz >> 31;
    req->f04 = ref->y;
    hx[0] = dx / 2;
    hx[1] = dx - hx[0];
    hz[0] = dz / 2;
    hz[1] = dz - hz[0];
    x = from->x;
    z = from->z;
    for (i = 0; i < 2; i++) {
        x = TestMoveAlongX(req, x + hx[i], z, (u16)fx, out);
        z = TestMoveAlongZ(req, x, z + hz[i], (u16)fz, out);
    }
    to->x = x;
    to->z = z;
    return out->h0;
}

// 0x8009091C
/* Tests the move `req` of actor `a` to out->f0C / f14 (req->f04 gets the actor's y): looks the block up
 * (GetObjectRecordAtPos; a missing block blocks with type 1 and returns 0) and runs TestMoveCollision. Returns 1 when the move is free. */
int TestActorMove(MoveReq *req, const Actor *a, MoveOut *out)
{
    const u8 *rec;

    req->f04 = a->y;
    rec = GetObjectRecordAtPos(out->f0C, out->f14);
    if (rec == NULL) {
        out->h0 = 1;
        out->f04 = NULL;
        return 0;
    }
    return (u16)TestMoveCollision(req, rec, out) == 0;
}

// 0x80090994
/* Clamp helper: `value` minus 197/256 of the height value of model 6 (and minus another 100 when the mode bits of
 * EffectModeBits are 1 or 2). */
int ClampFloorHeight(int value)
{
    ModelEntry *e = GetModelEntry(6);
    int h = (e->bound[1] * 197) / 256;
    int r = value - h;

    if ((u8)((EffectModeBits[0] & 3) - 1) < 2) {
        r -= 100;
    }
    return r;
}

// 0x80090A18
/* Moves an actor by its speed with collision (the big one): the speed (rotated by RotateVectorByAngles unless `flag`) plus the
 * extra speed f20..f24 is scaled down by 20/32 while x or z is above 0x200, then the move is clipped against the floor
 * (type 2; the ground height GetMessageTargetHeight, lowered by ClampFloorHeight for the player in a special mode) and the ceiling
 * (type 3), tested against the objects (PushPointOutOfObjects, type 10 and the position fix CopyPositionIfBlockChanged) and finally walked
 * through the block map in two halves (MovePointInHalfSteps). The actor is moved to the result. Returns the block type (out->h0). */
u16 MoveActor(MoveReq *req, Actor *a, MoveOut *out, u32 flag)
{
    s16 r[4];
    Vec3 mv;
    int ceil;
    int floor;
    int plr = 0;
    u8 *scene;

    flag = (u16)flag;
    out->h0 = 0;
    out->f04 = NULL;
    out->f08 = NULL;
    if (flag) {
        r[0] = a->f18;
        r[1] = a->f1A;
        r[2] = a->f1C;
    } else {
        RotateVectorByAngles(&a->f10, &a->f18, r);
    }
    mv.x = a->f20 + r[0];
    mv.y = a->f22 + r[1];
    mv.z = a->f24 + r[2];
    while (!(mv.x >= -0x200 && mv.x <= 0x200 && mv.z >= -0x200 && mv.z <= 0x200)) {
        mv.x = (mv.x * 20) / 32;
        mv.z = (mv.z * 20) / 32;
    }
    ceil = MsgOffset3(a->tile, a->x, a->z);
    floor = GetMessageTargetHeight(a->tile, a->x, a->z);
    if ((u16)req->f14 != 0x500) {
        scene = (u8 *)CurrentScene[0]->field38;
        if ((u16)IsOnSlopeCellKindA(scene) == 1 && !(*(u32 *)(scene + 0x58) & 2)) {
            floor = ClampFloorHeight(floor);
            plr = 1;
        }
    }
    mv.y += a->y;
    if (!(u16)plr && mv.y < floor) {
        mv.y = floor;
        a->f1A = 0;
        out->h0 = 2;
        out->f04 = a->tile;
    }
    if (ceil < mv.y + req->f00) {
        mv.y = ceil - req->f00;
        a->f1A = 0;
        out->h0 = 3;
        out->f04 = a->tile;
        if (mv.y < floor) {
            mv.y = floor;
            mv.x = 0;
            mv.z = 0;
            a->f1A = 0;
        }
    }
    mv.x += a->x;
    mv.z += a->z;
    out->f0C = mv.x;
    out->f10 = mv.y;
    out->f14 = mv.z;
    if (CurrentLevelNumber[0] == 0 || (u32)(CurrentLevelNumber[0] - 0x10) < 2) {
        if ((u16)req->f14 == 0x500) {
            CopyPositionIfBlockChanged(a, (const Vec3 *)a, &mv);
        }
        if ((u16)IsSlotObjectActive((FileSlot *)req->f1C) == 0) {
            if ((u16)PushPointOutOfObjects((const Vec3 *)a, req->f00, (const Vec3 *)a, &mv) == 1) {
                out->h0 = 0xA;
            }
        }
    }
    MovePointInHalfSteps(req, (const Vec3 *)a, &mv, (const Vec3 *)a, out);
    a->x = mv.x;
    a->y = mv.y;
    a->z = mv.z;
    LookupActorCell(0, a, D_8008D03C);
    RegisterActorInCell(a);
    return out->h0;
}

// 0x80090DE8
/* Moves an actor by its speed (rotated by RotateVectorByAngles unless `flag`), checks the move (TestActorMove) and, when it is
 * free, stores the new position in the actor and re-registers it in its map cell. Returns the result block type. */
u16 MoveActorSimple(MoveReq *req, Actor *a, MoveOut *out, u32 flag)
{
    s16 tmp[4];
    const s16 *d;
    s32 px, py, pz;

    out->h0 = 0;
    out->f04 = NULL;
    out->f08 = NULL;
    if ((u16)flag == 0) {
        d = tmp;
        RotateVectorByAngles(&a->f10, &a->f18, tmp);
    } else {
        d = &a->f18;
    }
    px = a->f20 + d[0];
    py = a->f22 + d[1];
    pz = a->f24 + d[2];
    out->f0C = px + a->x;
    out->f10 = py + a->y;
    out->f14 = pz + a->z;
    if ((u16)TestActorMove(req, a, out)) {
        a->x = out->f0C;
        a->y = out->f10;
        a->z = out->f14;
        LookupActorCell(0, a, D_8008D048);
        RegisterActorInCell(a);
    }
    return out->h0;
}

// 0x80090F1C
/* Moves an actor by its speed without rotation or collision: the speed (f18..f1C plus f20..f24) is added to the
 * position, which goes into out->f0C / f10 / f14 and the actor, and the actor is re-registered in its map cell. Returns out->h0 (0). */
u16 MoveActorSimpleNonRotNonCollide(MoveReq *req, Actor *a, MoveOut *out)
{
    s32 px, py, pz;

    out->h0 = 0;
    out->f04 = NULL;
    out->f08 = NULL;
    px = a->f20 + a->f18;
    py = a->f22 + a->f1A;
    pz = a->f24 + a->f1C;
    out->f0C = px + a->x;
    out->f10 = py + a->y;
    out->f14 = pz + a->z;
    a->x = out->f0C;
    a->y = out->f10;
    a->z = out->f14;
    LookupActorCell(0, a, D_8008D058);
    RegisterActorInCell(a);
    return out->h0;
}

// 0x8009100C
/* Clamps `v` to the line heights at the actor's position: a lower limit from GetMessageOffset, an upper from GetMessageTargetHeight
 * (returns the lower one when v is below it, the upper when v is above it, else v). */
int ClampToLineHeights(int v, Actor *a)
{
    int lo = MsgOffset3(a->tile, a->x, a->z);
    int hi = GetMessageTargetHeight(a->tile, a->x, a->z);

    if (lo < v) {
        return lo;
    }
    if (v < hi) {
        return hi;
    }
    return v;
}

// 0x80091088
/* Moves the player actor `a` (player object `p`, owner slot `slot`) with collision through MoveActor: the move request
 * depends on the player's flag word (0x19C / 0x399, 0x190 / 0xFA, the kind 0x20000 / 0x10000 / 0x180); MoveStepX / A4 / A8
 * receive the distance moved. Afterwards objects of the list ObjectQueue at the new position push the actor back (type 6,
 * FindObjectNearPoint / IsEnemyDeadOrMissing), UpdateActorGroundInteraction is run with the player's kind byte and its result is passed on as damage
 * (ApplyHit) or as StartPlayerDeathSequence. Returns the result block type. */
u16 MovePlayerActor(FileSlot *slot, Actor *a, void *p, MoveOut *out)
{
    MoveReq req;
    Vec3 q;
    u16 mode;
    u16 kind;
    u32 flags;
    FileSlot *obj;
    int s;

    MoveStepX = a->x;
    MoveStepY = a->y;
    MoveStepZ = a->z;
    mode = (EffectModeBits[0] & 3) | 0x100;
    req.f18 = 2;
    req.f1C = slot;
    kind = FLD16(p, 0x42);
    if ((FLD32(p, 0x58) & 3) == 0) {
        req.f00 = 0x399;
    } else {
        req.f00 = 0x19C;
    }
    req.f08 = 0x100;
    if (FLD32(p, 0x58) & 2) {
        req.f10 = 0x190;
    } else {
        req.f10 = 0xFA;
    }
    req.f20 = a->tile;
    flags = FLD32(p, 0x58);
    if (flags & 2) {
        req.f0C = 0x20000;
    } else if (flags & 1) {
        req.f0C = 0x10000;
    } else if ((flags & 0x8000400) == 0x400 || (flags & 0x8000400) == 0x8000000) {
        req.f0C = 0x10000;
    } else if (flags & 0x108200) {
        req.f0C = 0x10000;
    } else {
        req.f0C = 0x180;
    }
    req.f12 = kind;
    req.f14 = mode;
    if ((u16)MoveActor(&req, a, out, 0) == 0xA && (u16)IsSlotObjectActive(slot) == 0) {
        a->f20 = 0;
        a->f24 = 0;
    }
    q.x = 0x190;
    q.y = req.f04;
    q.z = 0x190;
    obj = FindObjectNearPoint(a, ObjectQueue, &q);
    if (obj != NULL && (u16)IsEnemyDeadOrMissing(obj) == 0) {
        void *o = obj->request;

        int d1 = GetDistance3DExact((const Vec3 *)&MoveStepX, o, 0);
        int d2 = GetDistance3DExact((const Vec3 *)a, o, 0);

        if (!(d1 < d2)) {
            int oldy = a->y;

            out->h0 = 6;
            out->f08 = obj;
            a->x = MoveStepX;
            a->y = MoveStepY;
            a->z = MoveStepZ;
            a->y = ClampToLineHeights(oldy, a);
            LookupActorCell(0, a, D_8008D078);
            RegisterActorInCell(a);
        }
    }
    LiftPlatformUnderActor(p, a);
    s = (s16)UpdateActorGroundInteraction((u8 *)a, mode, ((ActorDef *)FLDP(p, 0x64))->b21, (int)slot);
    if (s > 0) {
        if (FLD16(p, 0x46) >= 0x15) {
            ApplyHit(slot, NULL, (u16)s, 0xC);
        }
    } else if (s < 0) {
        StartPlayerDeathSequence();
    }
    MoveStepX = a->x - MoveStepX;
    MoveStepY = a->y - MoveStepY;
    MoveStepZ = a->z - MoveStepZ;
    return out->h0;
}

// 0x800913C8
/* Moves the actor `a` of the slot `slot` by its speed with collision (MoveActorSimple, speeds taken as they are, request
 * 0x1000 limit, kind 0x1012 / 0x1102 for slots of class 0x400); MoveStepX / A4 / A8 receive the distance moved, and
 * slots of class 0x1000 run FindNearestEncounterObject on the actor. Returns the result block type. */
u16 MoveActorOfSlot(FileSlot *slot, Actor *a, MoveOut *out)
{
    MoveReq req;

    req.f12 = 0;
    req.f00 = 0;
    req.f10 = 0;
    req.f08 = 0;
    req.f14 = 0x1000;
    req.f1C = slot;
    req.f20 = NULL;
    MoveStepX = a->x;
    MoveStepY = a->y;
    MoveStepZ = a->z;
    if ((slot->flags & 0xFF00) == 0x400) {
        req.f18 = 0x1102;
    } else {
        req.f18 = 0x1012;
    }
    req.f0C = ONE * 16;
    D_800CF09C = slot;
    MoveActorSimple(&req, a, out, 1);
    MoveStepX = a->x - MoveStepX;
    MoveStepY = a->y - MoveStepY;
    MoveStepZ = a->z - MoveStepZ;
    if ((slot->flags & 0xFF00) == 0x1000) {
        FindNearestEncounterObject(a);
    }
    return out->h0;
}

// 0x80091500
/* Hit test of the ball at `pos` (radius from the object's model: halfword 0x1C / 2 + 0x100) against the three hit points
 * of the object `a` (p0 / p1 / p2): when `pos` is not too far (GetGroundDistanceShifted <= 0x1E00) and `b`'s height range fits
 * (b.y + model height >= c.y and c.y + d >= b.y), every hit point that TestHalvedDistance reports as a hit copies its position
 * to `out`. Returns how deep the ball is inside (the radius minus the distance to the nearest point), 0 for no hit. */
int TestBallHit(HitObj *a, const Vec3 *b, void *unused, const Vec3 *c, int d, const Vec3 *pos, Vec3 *out)
{
    int depth = 0;
    int r2;
    int lim;
    s32 o1, o2;
    int dist;

    if (GetGroundDistanceShifted_1(pos) >= 0x1E01) {
        return 0;
    }
    if (b->y + *(s16 *)(a->model + 0x1E) < c->y) {
        return 0;
    }
    if (c->y + d < b->y) {
        return 0;
    }
    r2 = ((s16)*(u16 *)(a->model + 0x1C) >> 1) + 0x100;
    r2 = r2 * r2;
    lim = r2 * 2;
    if ((u16)TestHalvedDistance(&a->pts[6], pos, &o1, &o2, &lim) == 1) {
        out->x = a->pts[6].x;
        out->y = a->pts[6].y;
        out->z = a->pts[6].z;
    }
    if ((u16)TestHalvedDistance(&a->pts[7], pos, &o1, &o2, &lim) == 1) {
        out->x = a->pts[7].x;
        out->y = a->pts[7].y;
        out->z = a->pts[7].z;
    }
    if ((u16)TestHalvedDistance(&a->pts[8], pos, &o1, &o2, &lim) == 1) {
        out->x = a->pts[8].x;
        out->y = a->pts[8].y;
        out->z = a->pts[8].z;
    }
    if (lim < r2) {
        dist = SquareRoot0(r2);
        depth = dist - SquareRoot0(lim);
    }
    return depth;
}

// 0x800916F8
/* Tells whether a slot's object counts as active: class 0x500 slots are active when IsSlotObjectFlag1000Clear() is zero; class 0x100
 * slots when GetPlayerFlagWord() == 1 or the object's flag word has bit 0x40000; other slots are not. */
int IsSlotObjectActive(FileSlot *slot)
{
    Actor *a;

    if ((slot->flags & 0xFF00) == 0x500) {
        if ((u16)IsSlotObjectFlag1000Clear(slot) == 0) {
            return 1;
        }
    }
    if ((slot->flags & 0xFF00) != 0x100) {
        return 0;
    }
    a = (Actor *)slot->request;
    if ((u16)GetPlayerFlagWord() == 1) {
        return 1;
    }
    if (a->f58 & 0x40000) {
        return 1;
    }
    return 0;
}

// 0x8009178C
/* Hit test of the object `a` / `b` against the active objects: every slot of the list ObjectQueue of class 0x500 that
 * TestBallHit reports as hit (radius 0x400) and IsSlotObjectActive does not exempt gets ApplyHit(slot, owner, 2, 0xE);
 * then the same for the scene's object (CurrentScene[0], when its object has no word 0x4C), which also runs ClearPlayerFlag8000.
 * Returns 1 when anything was hit. Does nothing for an owner slot in state 0x1F. */
int TestHitAgainstActiveObjects(HitObj *a, const Vec3 *b, FileSlot *owner)
{
    int hit = 0;
    FileSlot *it;
    FileSlot *scene;
    Vec3 tmp;

    if (owner->state == 0x1F) {
        return 0;
    }
    for (it = RewindListCursor(ObjectQueue); it != NULL; it = AdvanceListCursor(ObjectQueue)) {
        if ((it->flags & 0xFF00) == 0x500) {
            if (TestBallHit(a, b, owner, (const Vec3 *)it->request, 0x400, (const Vec3 *)it->request, &tmp) > 0) {
                if ((u16)IsSlotObjectActive(it) == 0) {
                    hit = 1;
                    ApplyHit(it, owner, 2, 0xE);
                }
            }
        }
    }
    scene = (FileSlot *)CurrentScene[0];
    if (scene == NULL) {
        return hit;
    }
    if (*(u32 *)((u8 *)scene->request + 0x4C) != 0) {
        return hit;
    }
    if (TestBallHit(a, b, owner, (const Vec3 *)scene->request, 0x400, (const Vec3 *)scene->request, &tmp) > 0) {
        if ((u16)IsSlotObjectActive(scene) == 0) {
            hit = 1;
            ApplyHit(scene, owner, 2, 0xE);
            ClearPlayerFlag8000();
        }
    }
    return hit;
}

// 0x80091920
/* Scales the horizontal part of `v` (x and z, y is kept) to a length of `len - sub` (NormalizeAndClampVector normalises it to ONE);
 * both zero when that is not positive. */
void ScaleHorizontalLength(Vec3 *v, int len, int sub)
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
        NormalizeAndClampVector(&t);
        t.x = (t.x * s) / ONE;
        t.z = (t.z * s) / ONE;
        v->x = t.x;
        v->y = t.y;
        v->z = t.z;
    }
}

// 0x800919E8
/* Tells whether the point `c` hits the object of the slot (radius 0x200, TestBallHit > 0); slots in state 0x1F never do. */
int DoesPointHitSlotObject(const Vec3 *c, FileSlot *slot)
{
    Vec3 hit;
    HitObj *obj = (HitObj *)slot->request;

    if (slot->state == 0x1F) {
        return 0;
    }
    return TestBallHit(obj, (const Vec3 *)obj, slot, c, 0x200, c, &hit) > 0;
}

// 0x80091A40
/* Copies the position `src` to `dst` when they lie in different map blocks (x >> 15, z >> 15); returns 1 when copied, else 0. */
int CopyPositionIfBlockChanged(void *unused, const Vec3 *src, Vec3 *dst)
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

// 0x80091AA8
/* Pushes the point `pos` out of the objects of class 0x900 in the list VisibleObjectList: for each such slot (not in state
 * 0x1F) TestBallHit gives the depth of `pos` in the object; when `pos` is inside, `out` becomes `pos` moved along the
 * direction away from the hit point by the depth + 0x100 (and, the first test failing, a second test with `out`
 * itself moves it along the direction GetGroundDistance gives). Returns 1 when `out` was moved by the second kind. */
int PushPointOutOfObjects(const Vec3 *c, int d, const Vec3 *pos, Vec3 *out)
{
    int moved = 0;
    FileSlot *it;
    Vec3 hit;
    Vec3 dir;
    int depth;

    for (it = RewindListCursor(VisibleObjectList); it != NULL; it = AdvanceListCursor(VisibleObjectList)) {
        HitObj *obj;

        if ((it->flags & 0xFF00) != 0x900 || it->state == 0x1F) {
            continue;
        }
        obj = (HitObj *)it->request;
        depth = TestBallHit(obj, (const Vec3 *)obj, it, c, d, pos, &hit);
        if (depth > 0) {
            dir.x = pos->x - hit.x;
            dir.y = 0;
            dir.z = pos->z - hit.z;
            if (pos->x == hit.x && pos->z == hit.z) {
                dir.y = 0;
                dir.z = ONE - 1;
                dir.x = 0;
            } else {
                NormalizeAndClampVector(&dir);
            }
            dir.x = (dir.x * (depth + 0x100)) / ONE;
            dir.z = (dir.z * (depth + 0x100)) / ONE;
            out->x = pos->x + dir.x;
            out->z = pos->z + dir.z;
        } else {
            depth = TestBallHit(obj, (const Vec3 *)obj, it, c, d, out, &hit);
            if (depth > 0) {
                int len = GetGroundDistance(pos, out, &dir);

                ScaleHorizontalLength(&dir, len, depth);
                out->x = pos->x + dir.x;
                out->z = pos->z + dir.z;
                moved = 1;
            }
        }
    }
    return moved;
}

// 0x80091CD0
/* Tests the nine points of `self` (stride 0x10 from 0x48) against the map under the actor `t`: for every point whose
 * block exists (map cell word low nibble != 0xF) the point's position is put into `out` and TestMoveCollision checks it with
 * a move request (height from the model, step 0x200 / 0x80 depending on the ground kind, kind 0x900); stops at the first
 * blocked point. */
void TestHitPointsAgainstMap(HitObj *self, Actor *t, void *owner, MoveOut *out)
{
    MoveReq req;
    int i;
    u32 c;

    req.f00 = *(s16 *)(self->model + 0x1E);
    req.f0C = ONE * 16;
    req.f10 = 0;
    req.f12 = *(u16 *)((u8 *)self + 0xF2);
    req.f14 = 0x900;
    req.f20 = NULL;
    req.f1C = owner;
    GetObjectVisibility_NoArg();
    req.f18 = 2;
    c = GetObjectTableByteForMessage(t->tile, t->x, t->z) & 0x1F;
    if ((u32)(c - 4) < 2) {
        req.f08 = 0x200;
    } else {
        req.f08 = 0x80;
    }
    out->h0 = 0;
    out->f04 = NULL;
    out->f08 = NULL;
    for (i = 0; out->h0 == 0 && (u16)i < 9; i++) {
        s32 x = self->pts[i].x;
        s32 z = self->pts[i].z;

        if ((((u32 *)OverlayLoadArea)[(x >> 15) + ((z >> 15) << 7)] & 0xF) != 0xF) {
            MapObj *m = t->map;

            out->f0C = x;
            out->f14 = z;
            out->f10 = self->pts[i].y;
            req.f04 = self->pts[i].y;
            TestMoveCollision(&req, m->table + m->f218 * ((z & 0x7FFF) >> 9) * 8 + ((x >> 6) & 0x1F8), out);
        }
    }
}

// 0x80091E60
/* Pushes an actor away from the edge columns/rows of the map: out = (+-0x15E, 0, +-0x15E) when the block of `pos` is
 * 0x1D..0x1F (negative) or 0x20..0x22 (positive) in x / z (blocks of 512 units, 64 per side), else 0. */
void PushActorFromMapEdge(s16 *out, const Vec3 *pos)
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

// 0x80091F50
/* Moves an actor with collision: builds a move request (angle limit 0x300, step height 0x142, the owner `owner`, also
 * kept in D_800CF09C) and runs MoveActorSimple; returns the result block type. */
u16 MoveActorWithCollision(void *owner, Actor *a, int unused, MoveOut *out)
{
    MoveReq req;

    req.f14 = 0x300;
    req.f18 = 0x142;
    req.f1C = owner;
    D_800CF09C = owner;
    req.f12 = 0;
    req.f00 = 0;
    req.f10 = 0;
    req.f08 = 0;
    req.f0C = ONE * 16;
    req.f20 = NULL;
    MoveActorSimple(&req, a, out, 0);
    return out->h0;
}

// 0x80091FC0
/* Moves an actor without rotation or collision: builds a move request (speed 0x200, ONE * 16, angle limit 0x300, the
 * owner `owner`) and runs MoveActorSimpleNonRotNonCollide; returns the first halfword of the result block. */
u16 MoveActorWithoutCollision(void *owner, Actor *a, int unused, MoveOut *out)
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

// 0x80092024
/* Moves the player actor `a` (player object `p`, owner slot `slot`) without the ground checks of the normal move (request
 * 0x400 / model height, kind 0x500) and pushes it out of the objects of the lists GameSlotQueue (type 7: when the object is
 * not exempt by GetSlotObjectFlag5A, also taking its horizontal speeds f20 / f24 from the distance) and FindEnemyNearPoint (type 6);
 * then clamps its height to the floor / ceiling of its block (falling speed f1A limited to -0x80), runs UpdateActorGroundInteraction with the
 * kind 0x500 and the limit 0x1E and, while the result is a damage value, calls ApplyHit every 31st frame. Returns the
 * result block type. */
u16 MoveEnemyActor(FileSlot *slot, Actor *a, void *p, MoveOut *out)
{
    MoveReq req;
    Vec3 q;
    Vec3 w;
    u32 big;
    int dist;
    int floor;
    int top;
    int dmg;
    FileSlot *obj;
    u8 *o;

    req.f00 = 0x400;
    req.f10 = 0xFA;
    req.f08 = 0x100;
    req.f14 = 0x500;
    req.f18 = 2;
    req.f0C = 0x600;
    req.f1C = slot;
    req.f20 = NULL;
    req.f12 = FLD8(FLDP(p, 0x34), 0xD);
    big = (FLD32(p, 0x58) >> 18) & 1;
    if (big == 1) {
        req.f00 = *(s16 *)((u8 *)FLDP(p, 0x3C) + 0x1E);
    }
    q.x = a->x;
    q.y = a->y;
    q.z = a->z;
    MoveActor(&req, a, out, 0);
    dist = GetObjectKindWord(p);
    w.x = dist;
    w.y = req.f04;
    w.z = dist;
    obj = FindObjectNearPoint(a, (void *)GameSlotQueue[0], &w);
    if (obj != NULL) {
        o = (u8 *)obj->request;
        if ((u16)GetSlotObjectFlag5A(slot) && (*(u32 *)(o + 0x58) & 0x40000)) {
            obj = NULL;
        }
        if (obj != NULL) {
            int d1 = GetDistance3DExact(&q, o, 0);
            int d2 = GetDistance3DExact((const Vec3 *)a, o, 0);

            if (!(d1 < d2)) {
                int oldy = a->y;
                int dx, dz;

                out->h0 = 7;
                out->f08 = obj;
                a->x = q.x;
                a->y = q.y;
                a->z = q.z;
                LookupActorCell(0, a, D_8008D090);
                RegisterActorInCell(a);
                a->y = ClampToLineHeights(oldy, a);
                dx = q.x - *(s32 *)o;
                if (dx < 0) {
                    dx = -dx;
                }
                a->f20 = (dist - dx) / 4;
                dz = q.z - *(s32 *)(o + 8);
                if (dz < 0) {
                    dz = -dz;
                }
                a->f24 = (dist - dz) / 4;
            }
        }
    }
    if (obj == NULL) {
        obj = FindEnemyNearPoint(a, &w, slot);
        if (obj != NULL) {
            o = (u8 *)obj->request;
            int d1 = GetDistance3DExact(&q, o, 0);
            int d2 = GetDistance3DExact((const Vec3 *)a, o, 0);

            if (!(d1 < d2)) {
                out->h0 = 6;
                out->f08 = obj;
                a->x = q.x;
                a->y = q.y;
                a->z = q.z;
                LookupActorCell(0, a, D_8008D0A0);
                RegisterActorInCell(a);
            }
        }
    }
    if (a->tile != NULL) {
        floor = GetMessageTargetHeight(a->tile, a->x, a->z);
        top = MsgOffset3(a->tile, a->x, a->z);
    } else {
        top = a->y;
        floor = top;
    }
    if (!(FLD32(p, 0x58) & 0x40000)) {
        a->f1A -= 0x19;
        if (a->f1A < -0x80) {
            a->f1A = -0x80;
        }
        if (a->y <= floor) {
            a->y = floor;
            a->f22 = 0;
            a->f1A = 0;
        }
    } else {
        a->y = top;
        a->f22 = 0;
        a->f1A = 0;
    }
    dmg = (s16)UpdateActorGroundInteraction((u8 *)a, req.f14, 0x1E, (int)slot);
    if (dmg > 0) {
        dmg = 0;
    }
    if (dmg < 0) {
        dmg = *(u16 *)((u8 *)FLDP(p, 0x34) + 0x18);
    }
    if (dmg > 0) {
        if ((u16)GetRandomNumber() % 31 == 0) {
            ApplyHit(slot, NULL, (u16)dmg, 0xC);
        }
    }
    return out->h0;
}

// 0x80092480
/* Tests a probe at `pos` (move request: 0x399, step 0x200, 0xFA, kind 2, owner `a`): fills `out` with the position and
 * runs TestMoveCollision on the block under it. Returns 1 when the position is free, 0 when it is blocked or has no block. */
int TestProbeAtPosition(MoveOut *out, Actor *a, const Vec3 *ref, const Vec3 *pos)
{
    MoveReq req;
    const u8 *rec;

    out->h0 = 0;
    out->f0C = pos->x;
    out->f10 = pos->y;
    out->f14 = pos->z;
    req.f00 = 0x399;
    req.f08 = 0x200;
    req.f10 = 0xFA;
    req.f12 = 0;
    req.f04 = ref->y;
    req.f14 = (u16)a->f36;
    req.f18 = 2;
    req.f1C = a;
    req.f0C = ONE * 16;
    req.f20 = NULL;
    rec = GetObjectRecordAtPos(pos->x, pos->z);
    if (rec != NULL) {
        return (u16)TestMoveCollision(&req, rec, out) == 0;
    }
    return 0;
}

// 0x80092544
/* Tests a probe at `pos` (move request: 0x18, step 0, owner `a`, extra `arg`): fills `out` with the position and returns
 * the low 16 bits of TestMoveCollision on the block under it (non-zero = blocked). */
u16 TestProbeAtPositionSimple(MoveOut *out, Actor *a, const Vec3 *pos, int arg)
{
    MoveReq req;

    out->h0 = 0;
    out->f0C = pos->x;
    out->f10 = pos->y;
    out->f14 = pos->z;
    req.f00 = 0x18;
    req.f08 = 0;
    req.f10 = 0;
    req.f12 = 0;
    req.f04 = pos->y;
    req.f14 = (u16)a->f36;
    req.f18 = arg;
    req.f1C = a;
    req.f0C = ONE * 16;
    req.f20 = NULL;
    return (u16)TestMoveCollision(&req, GetObjectRecordAtPos(pos->x, pos->z), out);
}

// 0x800925EC
/* Resets an actor's motion state: clears the velocity / angle / timer fields, drops the bits of the flag word that
 * belong to an action, clears bit 4 of its flag halfword, sets the 0x7530 counter, and clears the two overlay globals
 * D_800D26FC / PickupDelay; marks bit 2 of GameStateFlags[0]. */
void ResetActorMotion(Actor *a)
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
    PickupDelay = 0;
    GameStateFlags[0] |= 4;
}

// 0x80092684
/* Returns 1 when the actor behind the slot has its kind's byte 0x26 (at most 100) equal to 0. */
int HasZeroKindLimit(FileSlot *slot)
{
    return ((Actor *)slot->request)->def->b26 == 0;
}

// 0x800926A0
/* Assigns kind `kind` (index into the 0x60 byte table ActorKindTable) to an actor: restores the kind's three bytes, takes
 * its values 0 / 4 into the actor's halfwords, clears the action bits and the counters, limits byte 0x26 to 100 and
 * registers InitPadPorts for the kind's 0x10 pointer. */
void SetActorKind(u32 actor, int kind)
{
    Actor *a = (Actor *)actor;
    ActorDef *d = &ActorKindTable[(u16)kind];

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
    InitPadPorts(d->f10);
}

// 0x80092760
/* Analog stick axis of the pad (0x50..0xB0 around the centre, scaled by 5/4) when the stick is active (the pad masks
 * D_80082B64 and D_80082B66 are held, and with actor flag 4 also D_80082B5E). With actor flag 4 it returns the raw value;
 * otherwise a positive value is clamped to 0x28..0x64 and taken as a percentage of a speed from the actor kind (byte
 * 0x21 << 10 / 100 + 0xC00), a value that is not positive gives the full speed. */
u32 GetStickAxis(Actor *a)
{
    s32 v = 0;
    s32 sp;

    if ((PadHeldState[0] & D_80082B64) && (PadHeldState[0] & D_80082B66) && (!(a->f58 & 4) || (PadHeldState[0] & D_80082B5E))) {
        u32 y = D_80082B51;
        u32 x = StickXByte;

        if (y > 0xB0) {
            v = 0xB0 - y;
        } else if (y < 0x50) {
            v = 0x50 - y;
        } else if (x > 0xB0) {
            v = 0xB0 - x;
        } else if (x < 0x50) {
            v = 0x50 - x;
        }
        v = ((s16)v * 100) / 80;
    }
    if (a->f58 & 4) {
        return (u16)v;
    }
    sp = (a->def->b21 << 10) / 100 + 0xC00;
    if ((s16)v > 0) {
        if ((s16)v < 0x28) {
            v = 0x28;
        }
        if ((s16)v >= 0x65) {
            v = 0x64;
        }
        sp = ((u16)sp * (s16)v) / 100;
    }
    return (u16)sp;
}

// 0x8009291C
/* Initialises a new actor: reset (ResetActorMotion), flags 0xC3 in f3E, no flag word, kind 0 (SetActorKind), no map cell
 * (cell -1), position, map and tile pointers cleared, speeds cleared and the bytes 0x88 / 0x89 = 0 / 0xFF. */
void InitActor(Actor *a)
{
    ResetActorMotion(a);
    a->f3E = 0xC3;
    a->f58 = 0;
    SetActorKind((u32)a, 0);
    a->cell = -1;
    a->pad2A = 0xFFFF;
    a->x = 0;
    a->y = 0;
    a->z = 0;
    a->map = NULL;
    a->tile = NULL;
    a->f18 = 0;
    a->f1A = 0;
    a->f1C = 0;
    a->f4C = 0;
    a->b88 = 0;
    a->b89 = 0xFF;
    a->f94 = 0;
}

// 0x800929AC
/* Player file loader: clears the 8 player slots, registers the texture lists, measures the biggest of the 9 player sub files
 * (name from PlayerFileNames[i % 3], i / 3 selects the variant) and the 3 sound sub files, allocates that much for PlayerFilesBuffer
 * (fatal when it fails) and reserves SPU memory for the sound files. */
void PlayerHandler(void)
{
    u8 name[8];
    u16 i;
    int size;
    int n;

    for (i = 0; i < 8; i++) {
        PlayerSlots[i] = 0;
    }
    SetupTextureSet(5, 0x166, (TexRecord *)D_800CFF44);
    SetTextureSetDepth(5, 0x100);
    size = 0;
    for (i = 0; i < 9; i++) {
        u16 var = i / 3;

        strcpy((char *)name, PlayerFileNames + (u16)(i % 3) * 0x60);
        name[3] = 0x4D;
        name[4] = 0;
        if (var == 1 || var == 2) {
            name[2] = 0x33;
        }
        n = GetSubFileSize((u32)AssetTable, name);
        if (size < n) {
            size = n;
        }
    }
    PlayerFilesBuffer = AllocMemory(size);
    if (PlayerFilesBuffer == 0) {
        CORE_FAIL(PlayerSourceName, 0xCB5);
    }
    CreateEmptyModelEntries();
    size = 0;
    EmptyActorFunc2();
    for (i = 0; i < 3; i++) {
        strcpy((char *)name, PlayerFileNames + i * 0x60);
        name[3] = 0x58;
        name[4] = 0;
        n = GetSubFileSize((u32)AssetTable, name);
        if (size < n) {
            size = n;
        }
    }
    AllocSfxSpuMemory(size);
}

// 0x80092BB8
/* Creates a player slot: `arg` is the wanted slot index, 0xFFFF = the last free one (the loop keeps the last empty entry).
 * A busy wanted slot or no free slot gives 0xFFFF. Allocates the slot and a second one for RebuildNodeNumbering (both queued
 * in the game list GameSlotQueue[0]), allocates the actor's animation record (ReleaseFirstActiveActor, fatal when missing), resets the
 * actor and its camera link; the first player becomes the current scene object CurrentScene[0]. Returns the slot index. */
u16 CreatePlayerSlot(FileCb cb, u32 arg)
{
    u32 idx = arg;
    u32 s3;
    FileSlot *slot, *slot2;
    Actor *a;
    u8 *anim;

    if ((u16)idx == 0xFFFF) {
        u16 i;

        for (i = 0; i < 8; i++) {
            if (PlayerSlots[i] == 0) {
                idx = i;
            }
        }
        s3 = (u16)idx;
    } else if (PlayerSlots[(u16)idx] == 0) {
        s3 = (u16)idx;
    } else {
        idx = 0xFFFF;
        s3 = (u16)idx;
    }
    if (s3 == 0xFFFF) {
        return (u16)idx;
    }
    slot = AllocFileSlot(cb, 0xF8);
    if (slot == 0) {
        return (u16)idx;
    }
    slot->flags = (u8)slot->flags | 0x100;
    slot2 = AllocFileSlot(RebuildNodeNumbering, -1);
    InsertSlotAtFront((void *)GameSlotQueue[0], slot2);
    InsertSlotAtFront((void *)GameSlotQueue[0], slot);
    PlayerSlots[s3] = slot;
    a = (Actor *)slot->request;
    FLD16(a, 0x40) = idx;
    anim = ReleaseFirstActiveActor();
    a->f68 = (u16 *)anim;
    if (anim == 0) {
        CORE_FAIL(PlayerSourceName, 0xD24);
    }
    *a->f68 |= 4;
    InitActor(a);
    DetachModelEntries();
    FLD32(a, 0x50) = CreateHelperObject(a);
    if (CountPlayerSlots() == 1) {
        CurrentScene[0] = (MainScene *)slot;
    }
    return (u16)idx;
}

// 0x80092D70
/* Counts the used player slots (non-zero entries of PlayerSlots). */
u16 CountPlayerSlots(void)
{
    u16 n = 0;
    u16 i;

    for (i = 0; i < 8; i++) {
        if (PlayerSlots[i] != 0) {
            n++;
        }
    }
    return n;
}

// 0x80092DBC
/* Puts the player actor on a start position: resets it, x / z from the position record, y = 0xA28, angle f12, passes
 * the model of the owner (word 0x50 -> 0x38) to CopyParentPlacement, clears the map cell, runs the map lookup and sets the
 * block from the kind (f42). */
void SetPlayerStartPoint(Actor *a, StartPos *pos)
{
    ResetActorMotion(a);
    a->x = pos->x;
    a->z = pos->z;
    a->y = 0xA28;
    a->f12 = pos->rot;
    CopyParentPlacement(*(void **)((u8 *)FLDP(a, 0x50) + 0x38));
    a->cell = -1;
    LookupActorCell(0, a, D_8008D1A0);
    RegisterActorInCell2(a, a->f42);
}

// 0x80092E4C
/* Moves every player slot to the start position `pos`: resets the actor, calls CreateEffectEmitter with 0x7F, clears flag 0x40,
 * forces the state to 0x1D (when it was 5 or more; restarts the animation) and sets / clears flag 0x100 of the first
 * three actor kinds (set for level 0 and levels 0x10 / 0x11), then runs ForgetCursorMenu. */
void MovePlayersToStart(u32 level, StartPos *pos)
{
    int i;
    int special = (u16)(level - 0x10) < 2;

    for (i = 0; i < 8; i++) {
        FileSlot *slot = PlayerSlots[i];
        Actor *a;

        if (slot == 0) {
            continue;
        }
        a = (Actor *)slot->request;
        SetPlayerStartPoint(a, pos);
        CreateEffectEmitter(a, 0x7F);
        a->f58 &= ~0x40;
        if (slot->state >= 5) {
            slot->state = 0x1D;
            ResetActor((u8 *)a->f68);
        }
        if ((u16)level == 0 || special) {
            ActorKindTable[0].f2C |= 0x100;
            ActorKindTable[2].f2C |= 0x100;
            ActorKindTable[1].f2C |= 0x100;
        } else {
            ActorKindTable[0].f2C &= ~0x100;
            ActorKindTable[2].f2C &= ~0x100;
            ActorKindTable[1].f2C &= ~0x100;
        }
        ForgetCursorMenu();
    }
}

// 0x80092FA8
/* Height and facing bookkeeping of the player `a`: the floor heights above / below it (from the tile record, 0xFA when
 * it stands on none) go to D_800D28CA / D_800D28C9 in units of 32; when the drop is more than 0x800 and the other
 * actor (`player`) is not flagged 2 it calls SetReverbOption (and the sound SetXaVolumePercent with 0x4B or 0xC); the facing in
 * quarter turns goes to D_800D28CB; flags 2 / 4 / 1 of the player become bits 4 / 2 / 8 of MarkedBitSet. */
void UpdatePlayerHeightInfo(Actor *player, int unused, Actor *a)
{
    int top = 0xFA;
    int bottom;
    u16 drop;

    if (a->tile != 0) {
        top = MsgOffset3(a->tile, a->x, a->y);
        bottom = GetMessageVerticalOffset(a->tile, a->x, a->y);
    } else {
        bottom = 0;
    }
    D_800D28CA = (top - a->y) >> 5;
    D_800D28C9 = (a->y - bottom) >> 5;
    drop = 0;
    if (top - bottom >= 0x801) {
        drop = (player->f58 & 2) == 0;
    }
    if (MapFlags[0] & 0x80) {
        SetReverbOption(drop);
    }
    SetXaVolumePercent(drop ? 0x4B : 0xC);
    D_800D28CB = (int)((a->f12 + 0x200) & 0xFFF) >> 10;
    if (player->f58 & 2) {
        MarkedBitSet[0] |= 4;
    } else {
        MarkedBitSet[0] &= ~4;
    }
    if (player->f58 & 4) {
        MarkedBitSet[0] |= 2;
    } else {
        MarkedBitSet[0] &= ~2;
    }
    if (player->f58 & 1) {
        MarkedBitSet[0] |= 8;
    } else {
        MarkedBitSet[0] &= ~8;
    }
}

// 0x800931B4
/* Counts down the timer byte 0x8A of the actor while flag 0x10000 is set; at zero it clears flags 0x10000 and 0x80 and
 * bit 3 of its animation flags. */
void CountDownActorTimer(Actor *a)
{
    if (a->f58 & 0x10000) {
        if (--FLD8(a, 0x8A) == 0) {
            a->f58 = a->f58 & ~0x10000 & ~0x80;
            *a->f68 &= ~8;
        }
    }
}

// 0x8009321C
/* Damage / heal step of the player (the scene object's actor): `amount` is taken off the counter f8C; when it runs
 * out (and the kind's reserve def->f24 is empty) bit 5 of MarkedBitSet is cleared and the reserve is topped up to 1, the
 * overflow is taken off def->f24 and, when that reaches zero, the pair def->f30 moves to def->f34. */
void ApplyPlayerDamageOrHeal(int amount)
{
    Actor *p = (Actor *)CurrentScene[0]->field38;
    ActorDef *def = p->def;
    int rest = amount;
    s16 cur = p->f8C;
    s16 t;

    if (cur > 0 && (s16)amount > 0) {
        rest = cur - amount;
        p->f8C = rest;
        if ((s16)rest > 0) {
            rest = 0;
        } else {
            p->f8C = 0;
            MarkedBitSet[0] &= ~0x20;
            if (def->f24 == 0) {
                def->f24 = 1;
                rest = 1;
            } else {
                rest = -rest;
            }
        }
    }
    t = def->f24;
    if (t > 0 && (s16)rest > 0) {
        int n = t - rest;

        def->f24 = n;
        if ((s16)n <= 0) {
            u32 v = def->f30;

            def->f24 = 0;
            def->f30 = 0;
            def->f34 = v;
        }
    }
}

// 0x800932E4
/* Per-frame status of the player actor `a` (its state machine is `f`, `p` is passed on to the sound calls): follows the
 * level-wide counters D_800D26B0.. (a 20-frame tick that raises the energy def->b26 on level 0x20, the 'hurt' timers
 * 5C / 5D / 5E that restore the three colour bytes, the hit flash counter f48 / f94), keeps the model flags of
 * entries 0 and 6, mirrors D_800D291B / D_800D292E into the kind record and finally runs CountDownActorTimer. */
void UpdatePlayerStatus(Actor *a, Fsm *f, const s32 *p)
{
    ActorDef *def = a->def;
    u8 cur = ClockSeconds;
    u8 sel;
    int hits;
    int i;
    struct ModelEntry *m;

    if (cur != D_800CFF74) {
        D_800D26B0 = 0;
        D_800CFF74 = cur;
        if ((a->f58 & 0x10000000) && !(cur & 1)) {
            PlaySoundWithPitchSpread(p, 0x1F, 0, 0x96);
        }
        if (def->b26 >= 0x65) {
            def->b26--;
        }
        if ((a->f58 & 0x18) && def->b26 < 0x65) {
            a->f58 &= ~0x18;
            def->b1F = def->b1C;
            def->b20 = def->b1D;
            def->b21 = def->b1E;
        }
        if (a->b5C != 0 && --a->b5C == 0) {
            def->b1F = def->b1C;
        }
        if (a->b5D != 0 && --a->b5D == 0) {
            def->b20 = def->b1D;
        }
        if (a->b5E != 0 && --a->b5E == 0) {
            def->b21 = def->b1E;
        }
        if ((a->f58 & 0x200000) && !(D_800CFF74 & 1)) {
            PUSHW(f, f->state);
            PUSHW(f, 1);
            HitReactionHandler(f, a, 0xC);
        }
    }
    D_800D26B2++;
    if (CurrentLevelNumber[0] == 0x20 && (u8)D_800D26B2 % 20 == 0 && def->b26 < 100 && !(a->f58 & 2)) {
        def->b26++;
    }
    if (a->f58 & 2) {
        int go = 1;

        if (FLD16(a, 0x48) != 0) {
            FLD16(a, 0x48)--;
            go = FLD16(a, 0x48) == 0;
        }
        if (go && !(a->def->f30 & 1)) {
            FLD16(a, 0x48) = 10;
            PUSHW(f, f->state);
            PUSHW(f, 1);
            HitReactionHandler(f, a, 0xC);
        }
    }
    D_800D26B0++;
    sel = (u8)D_800D26B0;
    sel = ((int)sel * 18) / 60;
    hits = 0;
    if (sel != D_800D26B1) {
        hits = 0x40;
        if (sel == 0 || sel == 3) {
            hits = 0x60;
        }
        if (sel == 0) {
            hits |= 0x10;
        }
        D_800D26B1 = sel;
    }
    i = 0;
    if ((u8)hits != 0 && def->f30 != 0 && !(a->f58 & 4)) {
        u8 k;

        for (k = 0; k < 16; k++) {
            if ((def->f30 & (1 << k)) && (hits & D_800CF0A8[k])) {
                i++;
            }
        }
    }
    if (a->f94 > 0) {
        s16 v = a->f94 - 2;

        a->f94 = v;
        if (v <= 0) {
            a->f94 = 0;
            if (a->f4C != 0) {
                StopSourceSound(p, 0x30);
                *(u16 *)(*(u8 **)((u8 *)a->f4C + 0x38) + 0x116) &= ~0x4000;
                MarkedBitSet[0] &= ~0x20;
            }
        }
    }
    ApplyPlayerDamageOrHeal((s16)i);
    if (a->f46 < 0xFFFF) {
        a->f46++;
    }
    DEF8(def, 0x4B) = D_800D291B;
    if (D_800D291B != 0) {
        def->f28 |= 0x80000;
    } else {
        def->f28 &= ~0x80000;
    }
    DEF8(def, 0x4F) = D_800D292E;
    if (D_800D292E != 0) {
        def->f2C |= 2;
    } else {
        def->f2C &= ~2;
    }
    m = GetModelEntry(0);
    GameFlags &= ~0x180;
    FLD16(m, 2) &= ~1;
    if ((EffectModeBits[0] & 3) == 1 && DEF8(def, 0x4C) != 0) {
        GameFlags |= 0x80;
    }
    if ((EffectModeBits[0] & 3) != 0 && DEF8(def, 0x4D) != 0) {
        GameFlags |= 0x100;
        FLD16(m, 2) |= 1;
    }
    m = GetModelEntry(6);
    if (def->f30 & 1) {
        FLD16(m, 2) = (FLD16(m, 2) | 1) & ~2;
    } else {
        FLD16(m, 2) = (FLD16(m, 2) & ~1) | 2;
    }
    if (def->b27 == 0xE) {
        FLD16(m, 2) |= 8;
    } else {
        FLD16(m, 2) &= ~8;
    }
    if (def->f30 & 0xC0) {
        FLD16(m, 2) = (FLD16(m, 2) | 0xC0) & ~0x20;
    } else {
        u32 fl = FLD16(m, 2) & ~0x80;
        u32 t = a->f58 & 0x2020;

        if (t == 0x20 || t == 0x2000) {
            FLD16(m, 2) = (fl | 0x40) & ~0x20;
        } else {
            FLD16(m, 2) = (fl | 0x20) & ~0x40;
        }
    }
    switch (def->b27) {
    case 9: case 11: case 12: case 13: case 15: case 18:
        FLD16(m, 2) |= 4;
        break;
    default:
        FLD16(m, 2) &= ~4;
        break;
    }
    CountDownActorTimer(a);
}

// 0x800939DC
/* Empties the energy counter f8C of the actor and, when the kind has no reserve def->f24 left, moves the pair def->f30 to def->f34. */
void EmptyPlayerEnergy(Actor *a)
{
    ActorDef *def = a->def;

    a->f8C = 0;
    if (def->f24 <= 0) {
        u32 v = def->f30;

        def->f30 = 0;
        def->f34 = v;
    }
}

// 0x80093A08
/* Loads and sets up the player files for the scene object `scene` in mode `mode` (bits 0..1 = character 0..3, bit 2 =
 * set the GameFlags selection bits 0x10 / 0x20 / 0x800 by the character): keeps the saved parts of the kind record
 * (bytes 0x38..0x4D except 0x3F00 mask bits ... and 0x4E.. except 0xE0 mask bits, the colour bytes and f24), loads
 * the player sub file named by PlayerFileNames[character] with the variants 'T' (model, size must be positive) and 'M'
 * (shared buffer PlayerFilesBuffer), sets up the animation records, restores the saved bytes and selects the animation
 * mode byte 0xA by the character (0 -> 1, 1 -> 3, 2 -> 2). */
void SetupPlayer(void *scene, int mode)
{
    Actor *a = (Actor *)((MainScene *)scene)->field38;
    u8 *anim = (u8 *)a->f68;
    void *obj = *(void **)((u8 *)FLDP(a, 0x50) + 0x38);
    int ch = mode & ~4;
    u8 name[8];
    u8 save1[22];
    u8 save2[16];
    u16 i;
    u32 keepA, keepB;
    u8 b22, b23;
    u16 h24;
    int size;
    u8 *buf;

    GameStateFlags[0] &= ~0x1000;
    GameFlags &= ~0x30;
    if ((mode >> 2) & 1) {
        int m = (s16)ch;

        if (m == 2) {
            GameFlags |= 0x10;
        }
        if (m == 1) {
            GameFlags |= 0x20;
        }
        if (m == 0) {
            GameFlags |= 0x800;
        }
    }
    for (i = 0; i < 0x16; i++) {
        if (!((1 << i) & 0x3F00)) {
            save1[i] = DEF8(a->def, 0x38 + i);
        }
    }
    for (i = 0; i < 0x10; i++) {
        if (!((1 << i) & 0xE0)) {
            save2[i] = DEF8(a->def, 0x4E + i);
        }
    }
    keepA = a->def->f28 & ~0x3F00;
    keepB = a->def->f2C & ~0xE0;
    b22 = a->def->b22;
    b23 = a->def->b23;
    h24 = a->def->f24;
    strcpy((char *)name, PlayerFileNames + (s16)ch * 0x60);
    name[3] = 0x58;
    name[4] = 0;
    SetupSfx(0, name, 2);
    ResetTextureSet(5);
    AttachToParent(obj);
    if (AreaVariant[0] == 2) {
        name[2] = 0x33;
    }
    name[3] = 0x54;
    size = GetSubFileSize((u32)AssetTable, name);
    if (size <= 0) {
        CORE_FAIL(PlayerSourceName, 0x10A4);
    }
    buf = AllocMemory(size);
    if (buf == 0) {
        CORE_FAIL(PlayerSourceName, 0x10A7);
    }
    if (LoadSubFile(AssetTable, buf, name) != 0) {
        CORE_FAIL(PlayerSourceName, 0x10AA);
    }
    ParseIffFile(buf, (const IffChunkDef *)TextureHandlerTable, 0);
    DetachModelEntries();
    ResetActorsAndRecords();
    if (anim == 0) {
        CORE_FAIL(PlayerSourceName, 0x10B8);
    }
    ResetActor(anim);
    name[3] = 0x4D;
    if (LoadSubFile(AssetTable, PlayerFilesBuffer, name) != 0) {
        CORE_FAIL(PlayerSourceName, 0x10C0);
    }
    ParseIffFile(PlayerFilesBuffer, (const IffChunkDef *)LevelIffHandlers2, 0);
    ParseIffFile(PlayerFilesBuffer, (const IffChunkDef *)LevelIffHandlers, 0);
    EmptyActorsFunc();
    EffectModeBits[0] = ch;
    if (CurrentLevelNumber[0] == 2 || CurrentLevelNumber[0] == 9) {
        FreeLevelSfxBank();
        LoadLevelSoundConfig(CurrentLevelNumber[0]);
    }
    SetActorKind((u32)a, EffectModeBits[0] & 3);
    for (i = 0; i < 0x16; i++) {
        if (!((1 << i) & 0x3F00)) {
            DEF8(a->def, 0x38 + i) = save1[i];
        }
    }
    for (i = 0; i < 0x10; i++) {
        if (!((1 << i) & 0xE0)) {
            DEF8(a->def, 0x4E + i) = save2[i];
        }
    }
    a->def->f28 |= keepA;
    a->def->f2C |= keepB;
    a->def->b22 = b22;
    a->def->b23 = b23;
    a->def->f24 = h24;
    switch (EffectModeBits[0] & 3) {
    case 0:
        anim[0xA] = 1;
        break;
    case 1:
        anim[0xA] = 3;
        break;
    case 2:
        anim[0xA] = 2;
        break;
    }
    UpdateObjectDifficultyFlag();
    BuildCapeMesh(obj);
    SetHudLeftPicture(0);
    FLD32(a, 0x6C) = 0;
    FreeMemory(buf);
}

// 0x80093FF4
/* Runs SetupPlayer with mode `mode` for every player slot, but only while at most one player exists. */
void SetupAllPlayers(int mode)
{
    s16 i;

    if (CountPlayerSlots() < 2) {
        for (i = 0; i < 8; i++) {
            if (PlayerSlots[i] != 0) {
                SetupPlayer(PlayerSlots[i], (s16)mode);
            }
        }
    }
}

// 0x80094088
/* Interpreter of the player's combo scripts: `base` is an array of 0x20 byte records (ScriptRec, ended by a record that
 * starts with the word 0x600). Every record runs its commands (high byte = opcode, low byte / low 5 bits = operand)
 * until one of them stops it for this frame: 0x100 / 0xD00 wait for a key on the pressed-pad word (0xD00 also accepts
 * the analog stick), 0x300 / 0xE00 the same for the held-pad word, 0x400 a key that is not on the second word, 0x200
 * sets the wait counter, 0x500 calls the handler ScriptCommandHandlers[operand](actor, a1, a2), 0x600 ends and rewinds the record,
 * 0x700 sets the loop point, 0x800 jumps to it, 0x900 / 0xB00 jump to another record, 0xA00 waits for a key, 0xC00 ends
 * the whole interpreter, 0xF00 / 0x1000 test bit `operand` of the actor's flag word, 0x1100 / 0x1200 set / clear it. */
void RunComboScript(Actor *actor, int a1, int a2, ScriptRec *base)
{
    ScriptRec *r = base;
    u16 *pad = PadHeldState;

    if (r->cmd[0] == 0x600) {
        return;
    }
    do {
        int go;

        if (r->pc == 0) {
            r->pc = (u16 *)r;
            r->loop = (u16 *)r;
            r->wait = 0;
        }
        if (r->wait != 0) {
            r->wait--;
        }
        go = 1;
        do {
            u16 *pc = r->pc;
            u32 op = *pc;
            u32 hi = op & 0xFF00;
            u32 lo = op & 0xFF;
            u32 lo5 = op & 0x1F;
            int cond;
            int stop;     /* 1 = the command did not pass: wait here, rewind the record when no wait is pending */

            stop = 0;
            switch (hi) {
            case 0x100:
            case 0xD00:
                if (!PAD_KEY(pad[1], lo5)) {
                    cond = 1;
                } else {
                    cond = 0;
                    if (hi == 0xD00) {
                        u8 *st = (u8 *)pad;

                        switch (lo5) {
                        case 1:
                            cond = st[9] >= 0xB1 && (StickDpadBits & 2) == 0;
                            break;
                        case 0:
                            cond = st[9] < 0x50 && (StickDpadBits & 1) == 0 ? 1 : 0;
                            break;
                        case 2:
                            cond = st[8] < 0x50 && (StickDpadBits & 4) == 0;
                            break;
                        case 3:
                            cond = st[8] >= 0xB1 && (StickDpadBits & 8) == 0;
                            break;
                        }
                    }
                }
                if (cond) {
                    SCRIPT_NEXT(r, 2);
                    r->wait = 0;
                } else {
                    stop = 1;
                }
                break;
            case 0x200:
                r->wait = lo;
                SCRIPT_NEXT(r, 2);
                break;
            case 0x300:
            case 0xE00:
                if (!PAD_KEY(pad[0], lo5)) {
                    cond = 1;
                } else {
                    cond = 0;
                    if (hi == 0xE00) {
                        u8 *st = (u8 *)pad;

                        switch (lo5) {
                        case 1:
                            cond = st[9] >= 0xB1;
                            break;
                        case 0:
                            cond = st[9] < 0x50;
                            break;
                        case 2:
                            cond = st[8] < 0x50;
                            break;
                        case 3:
                            cond = st[8] >= 0xB1;
                            break;
                        }
                    }
                }
                if (cond) {
                    SCRIPT_NEXT(r, 2);
                    r->wait = 0;
                } else {
                    stop = 1;
                }
                break;
            case 0x400:
                if (!PAD_KEY(pad[2], lo5)) {
                    r->pc = (u16 *)((u8 *)pc + 2);
                    r->wait = 0;
                } else {
                    stop = 1;
                }
                break;
            case 0x500:
                ScriptCommandHandlers[lo](actor, a1, a2);
                SCRIPT_NEXT(r, 2);
                break;
            case 0x600:
                go = 0;
                r->pc = (u16 *)r;
                r->loop = (u16 *)r;
                r->wait = 0;
                break;
            case 0x700:
                r->pc = (u16 *)((u8 *)pc + 2);
                r->loop = r->pc;
                break;
            case 0x800:
                go = 0;
                r->wait = 0;
                r->pc = r->loop;
                break;
            case 0x900:
                go = 0;
                r->wait = 0;
                r->pc = r->loop;
                r = (ScriptRec *)((u8 *)r + lo * 0x20 - 0x1020);
                break;
            case 0xA00:
                if (pad[0] & pad[7 + PadMaskIndexByKey[lo5]]) {
                    r->pc = (u16 *)((u8 *)pc + 2);
                    r->wait = 0;
                } else {
                    stop = 1;
                }
                break;
            case 0xB00:
                go = 0;
                r->wait = 0;
                r->pc = r->loop;
                r = (ScriptRec *)((u8 *)base + lo * 0x20 - 0x20);
                break;
            case 0xC00:
                r->pc = (u16 *)r;
                r->wait = 0;
                r->loop = r->pc;
                return;
            case 0xF00:
                if ((actor->f58 & (1 << lo)) == (1u << lo)) {
                    r->pc = (u16 *)((u8 *)pc + 2);
                    r->wait = 0;
                } else {
                    go = 0;
                }
                break;
            case 0x1000:
                if ((actor->f58 & (1 << lo)) == 0) {
                    r->pc = (u16 *)((u8 *)pc + 2);
                    r->wait = 0;
                } else {
                    go = 0;
                }
                break;
            case 0x1100:
                actor->f58 |= 1 << lo;
                SCRIPT_NEXT(r, 2);
                break;
            case 0x1200:
                actor->f58 &= ~(1 << lo);
                SCRIPT_NEXT(r, 2);
                break;
            default:
                break;
            }
            if (stop) {
                go = 0;
                if (r->wait == 0) {
                    r->pc = (u16 *)r;
                    r->loop = r->pc;
                }
            }
        } while (go);
        r = (ScriptRec *)((u8 *)r + 0x20);
    } while (r->cmd[0] != 0x600);
}

// 0x800946B4
/* Analog stick control of the player: while the camera mode word 0x86 is 0x4B the stick bytes StickXByte / StickYByte
 * (outside the dead zone 0x50..0xB0, scaled by 100 / 80 and StickMoveScaleX / StickMoveScaleY) move the actor's halfwords f34 / f36.
 * Otherwise a pressed key of WalkButtonMask starts the walk handler by the stick direction: PlayerWalkHandler / 80095554
 * (or the f58 & 2 variants StartPlayerAnim34 / 80095B4C). */
void ControlPlayerWithStick(Actor *a, s16 *a1, int a2)
{
    u8 sy = StickYByte;
    u8 sx = StickXByte;
    u8 sz = D_80082B51;
    Actor *cam = GetCameraBlock();

    if (FLD16(cam, 0x86) == 0x4B) {
        if (sx > 0xB0) {
            s16 t = (100 * (sx - 0xB0)) / 80;

            a->f34 += (StickMoveScaleX * t) / 100;
        } else if (sx < 0x50) {
            s16 t = (100 * (0x50 - sx)) / 80;

            a->f34 -= (StickMoveScaleX * t) / 100;
        }
        if (sy > 0xB0) {
            s16 t = (100 * (sy - 0xB0)) / 80;

            a->f36 -= (StickMoveScaleY * t) / 100;
        } else if (sy < 0x50) {
            s16 t = (100 * (0x50 - sy)) / 80;

            a->f36 += (StickMoveScaleY * t) / 100;
        }
    } else if (WalkButtonMask & PadHeldState[0]) {
        if (!(a->f58 & 2)) {
            if (sx < 0x50 || sz < 0x50) {
                PlayerWalkHandler(a, a1, a2);
            } else if (sx > 0xB0 || sz > 0xB0) {
                PlayerActionForward(a, a1, a2);
            }
        } else {
            if (sx < 0x50 || sz < 0x50) {
                StartPlayerAnim34(a, a1, a2);
            } else if (sx > 0xB0 || sz > 0xB0) {
                StartPlayerAnim34Back(a, a1, a2);
            }
        }
    }
}

// 0x80094A20
/* Passes the position data of the object a->f60 to TurnObjectTowards (unless flags 0x1001000 are set or there is none). */
void PassObjectPositionData(Actor *a, int b)
{
    if (!(a->f58 & 0x1001000)) {
        u8 *obj = (u8 *)a->f60;

        if (obj != 0) {
            TurnObjectTowards(b, *(s16 *)(*(u8 **)(obj + 0x38) + 0x52), D_800CFF00);
        }
    }
}

// 0x80094A78
/* Step handler of the player in front of the object `b`: unless D_800D26FC is positive, the actor is in a state 0x20 /
 * 0x2000 or TryGrabObject reports something, it asks FireTrigger for a reaction (with the object's map / tile) and then
 * starts either the effect SetAllObjectsDeadHitState (flag 2) or the animation 0x17 (StartActorAnimationAtSpeed with 0x2000). */
void PlayerInFrontOfObjectStep(Actor *a, Actor *b, int c)
{
    u32 t;

    if ((s16)D_800D26FC > 0) {
        return;
    }
    t = a->f58 & 0x2020;
    if (t == 0x20 || t == 0x2000) {
        return;
    }
    if ((u16)TryGrabObject(a, b, (void *)c, 0) != 0) {
        return;
    }
    FireTrigger(c, a->f3E, FLD8(a, 0x42), b->tile, b->map);
    if (a->f58 & 2) {
        SetAllObjectsDeadHitState();
    } else {
        StartActorAnimationAtSpeed((u8 *)a->f68, 0x17, 0x2000);
    }
}

// 0x80094B40
/* Sets flag 0x20 of the actor and passes the kind's f10 data to InitPadPorts. */
void SetActorFlag20(Actor *a, int b, int c)
{
    a->f58 |= 0x20;
    InitPadPorts(a->def->f10);
}

// 0x80094B74
/* Clears flag 0x20 of the actor and passes the kind's f10 data to InitPadPorts. */
void ClearActorFlag20(Actor *a, int b, int c)
{
    a->f58 &= ~0x20;
    InitPadPorts(a->def->f10);
}

// 0x80094BAC
/* Toggles flag 0x20 of the actor (ClearActorFlag20 / SetActorFlag20), after the sound 0x15. */
void ToggleActorFlag20(Actor *a, int b, int c)
{
    PlaySoundFlat(0x15);
    if (a->f58 & 0x20) {
        ClearActorFlag20(a, b, c);
    } else {
        SetActorFlag20(a, b, c);
    }
}

// 0x80094C24
/* Uses up a spare of the player: without the carried object (f4C) a spare life def->b22 refills the energy f8C to 0x168
 * and def->b26 to 100 (when energy is empty or def->b26 is below 100), clears flag 0x200000 and moves def->f34 to def->f30
 * when no reserve is left; with the object a shield charge def->b23 starts the f94 timer (0xC8), sets bit 5 of MarkedBitSet and
 * marks the object's model (halfword 0x116 bit 0x4000). `b` is the id handed to PlaySoundAtPosition. */
void UsePlayerSpare(Actor *a, const s32 *b)
{
    ActorDef *def = a->def;

    if (a->f4C == 0) {
        if (a->f8C > 0 && def->b26 >= 100) {
            return;
        }
        if (def->b22 == 0) {
            return;
        }
        def->b22--;
        a->f8C = 0x168;
        if (def->b26 < 100) {
            def->b26 = 100;
        }
        a->f58 &= ~0x200000;
        PlaySoundFlat(0xC);
        if (def->f24 == 0) {
            def->f30 = def->f34;
        }
    } else {
        if (def->b23 == 0) {
            return;
        }
        if (a->f94 != 0) {
            return;
        }
        def->b23--;
        a->f94 = 0xC8;
        MarkedBitSet[0] |= 0x20;
        PlaySoundFlat(0xC);
        PlaySoundAtPosition(b, 0x30);
        *(u16 *)(*(u8 **)((u8 *)a->f4C + 0x38) + 0x116) |= 0x4000;
    }
}

// 0x80094D6C
/* Counts down the charge byte of the kind's current special (kind byte 0x27, charges at 0x38 + kind; kinds 0xF / 0x12 and
 * charge 0xFF are infinite); when it reaches zero the special's bit is cleared in the flag word f28. */
void CountDownSpecialCharge(ActorDef *def)
{
    u32 k = def->b27;

    if (k == 0xF || k == 0x12) {
        return;
    }
    if (DEF8(def, 0x38 + k) == 0xFF) {
        return;
    }
    DEF8(def, 0x38 + k)--;
    if (DEF8(def, 0x38 + def->b27) == 0) {
        def->f28 &= ~(1 << def->b27);
    }
}

// 0x80094DD4
/* TODO rename: the name FirePlayerSpecial is a wrong Ghidra label; proposed name: Player_FireSpecial.
 * Fires the special of the player's current kind (def->b27) at the object `b`: with flag 4 either the throw function
 * StartPlayerShot (button D_80082B58 up) or a new shot (SpawnProjectile id 0x25); otherwise, when a charge is left and the state
 * is not 0x20 / 0x2000: with flag 0x40 a shot from the camera / object position (kinds 15, 18 and 19 have their own
 * actions), without it an animation (kinds 0..2, 7, 8, 10, 21 -> 0x15, 3..6, 9, 11..13 -> 0x2B, 15 / 18 -> 0x4C), a
 * spawned object (kind 14, id 0xE) or a new slot with ScreenColourSweepState (kind 20). New slots go to the game list GameSlotList and a used
 * charge is counted down by CountDownSpecialCharge. */
void FirePlayerSpecial(Actor *a, Actor *b)
{
    FileSlot *s2 = 0;
    u16 used = 0;
    ActorDef *def = a->def;
    u32 f58 = a->f58;
    u32 k;
    u32 t;

    if (f58 & 4) {
        if (!(D_80082B58 & PadHeldState[0])) {
            StartPlayerShot(a, b);
            return;
        }
        s2 = SpawnProjectileForActor(b, a, b, 0x25);
        if (s2 != 0) {
            InsertSlotAtFront(GameSlotList, s2);
        }
        return;
    }
    k = def->b27;
    if (DEF8(def, 0x38 + k) == 0) {
        return;
    }
    t = f58 & 0x2020;
    if (t == 0x20 || t == 0x2000) {
        return;
    }
    if (f58 & 0x40) {
        int kind = 0;       /* 0 = shot, 1 = nothing, 2 = special action 0x4C, 3 = TestCluePickup */

        if (a->f92 == 0) {
            if (k < 0x14) {
                switch (k) {
                case 0: case 1: case 2:
                    return;
                case 15: case 18:
                    kind = 2;
                    break;
                case 19:
                    kind = 3;
                    break;
                default:
                    break;
                }
            }
            if (kind == 3) {
                TestCluePickup(a, (u8 *)b);
            } else if (kind == 2) {
                if (!(a->f58 & 0x800000)) {
                    StartActorAnimationAtSpeed((u8 *)a->f68, 0x4C, 0x1800);
                    *a->f68 |= 0x80;
                }
            } else {
                Vec3 v;
                Actor *cam = GetCameraBlock();

                if (FLD16(cam, 0x86) == 0x4B) {
                    v.x = cam->x;
                    v.y = cam->y;
                    v.z = cam->z;
                } else {
                    v.x = b->x;
                    v.z = b->z;
                    v.y = b->y + 0x338;
                }
                used = 1;
                s2 = SpawnProjectileForActor(b, a, &v, def->b27);
                a->f92 = 0x14;
            }
        }
    } else if (k < 0x16) {
        switch (k) {
        case 0: case 1: case 2: case 7: case 8: case 10: case 21:
            StartActorAnimationAtSpeed((u8 *)a->f68, 0x15, 0x1800);
            break;
        case 3: case 4: case 5: case 6: case 9: case 11: case 12: case 13:
            StartActorAnimationAtSpeed((u8 *)a->f68, 0x2B, 0x1800);
            break;
        case 14:
            if (!(a->f58 & 0x100000)) {
                s2 = SpawnProjectileForActor(b, a, b, 0xE);
                used = 1;
            }
            break;
        case 15: case 18:
            if (!(a->f58 & 0x800000)) {
                StartActorAnimationAtSpeed((u8 *)a->f68, 0x4C, 0x1800);
            }
            break;
        case 20:
            s2 = AllocFileSlot((FileCb)ScreenColourSweepState, -1);
            used = 1;
            break;
        default:
            break;
        }
    }
    if (s2 != 0) {
        InsertSlotAtFront(GameSlotList, s2);
    }
    if (used) {
        CountDownSpecialCharge(def);
    }
}

// 0x800950BC
/* Throws a shot from the camera position at the object `b` when the current kind (0..2) has a charge, the actor has flag 0x40
 * and its f92 delay is zero; the shot goes to the game list, the charge is used up and f92 is set to 0x14. D_800D2FDA gets
 * the pad word D_80082B4C. */
void ThrowShotAtObject(Actor *a, Actor *b)
{
    ActorDef *def = a->def;
    u32 k;

    D_800D2FDA = D_80082B4C;
    k = def->b27;
    if (DEF8(def, 0x38 + k) == 0) {
        return;
    }
    if ((a->f58 & 0x40) && k < 3 && a->f92 == 0) {
        Vec3 v;
        Actor *cam = GetCameraBlock();
        FileSlot *r;

        v.x = cam->x;
        v.y = cam->y;
        v.z = cam->z;
        r = SpawnProjectileForActor(b, a, &v, def->b27);
        if (r != 0) {
            InsertSlotAtFront(GameSlotList, r);
            CountDownSpecialCharge(def);
        }
        a->f92 = 0x14;
    }
}

// 0x800951B8
/* Starts a shot of type 0x24 from `a` at `b` and queues it in the game list GameSlotList. */
void StartPlayerShot(Actor *a, Actor *b)
{
    FileSlot *s = SpawnProjectileForActor(b, a, b, 0x24);

    if (s != 0) {
        InsertSlotAtFront(GameSlotList, s);
    }
}

// 0x80095200
/* Toggles flag 0x400 of the actor (after the sound 0x15). */
void ToggleActorFlag400(Actor *a)
{
    PlaySoundFlat(0x15);
    a->f58 ^= 0x400;
}

// 0x8009523C
/* Starts the animation 0x1F (unless flag 0x800000 or the animation flag 0x800 is set), sets bits 0x2C0 and 0xD00 in the
 * animation word 0x11B8 and the actor byte 0x89 to 0x14. */
void StartPlayerAnim1F(Actor *a)
{
    if (!(a->f58 & 0x800000)) {
        u8 *anim = (u8 *)a->f68;

        if (!(*(u16 *)anim & 0x800)) {
            StartActorAnimationAtSpeed(anim, 0x1F, 0x1800);
            FLD16(a->f68, 0x11B8) |= 0x2C0;
            FLD16(a->f68, 0x11B8) |= 0xD00;
            FLD8(a, 0x89) = 0x14;
        }
    }
}

// 0x800952D0
/* Like StartPlayerAnim1F for the animation 0x20 (bits set in the other order, actor byte 0x89 = 0x15). */
void StartPlayerAnim20(Actor *a)
{
    if (!(a->f58 & 0x800000)) {
        u8 *anim = (u8 *)a->f68;

        if (!(*(u16 *)anim & 0x800)) {
            StartActorAnimationAtSpeed(anim, 0x20, 0x1800);
            FLD16(a->f68, 0x11B8) |= 0xD00;
            FLD16(a->f68, 0x11B8) |= 0x2C0;
            FLD8(a, 0x89) = 0x15;
        }
    }
}

// 0x80095364
/* Handler table entry that calls FirePlayerSpecial with its own arguments. */
void FirePlayerSpecialThunk(Actor *a, Actor *b)
{
    FirePlayerSpecial(a, b);
}

// 0x80095384
/* When the kind has 0x3C or more in its reserve def->f24 and the carried object's counter at 0xF6 is below 0xFA, it
 * refills the counter to 0xFA, takes 0x3C off the reserve and plays the sound 0xE. */
void RefillCarriedCounter(Actor *a)
{
    ActorDef *def = a->def;
    u8 *obj = *(u8 **)((u8 *)a->f4C + 0x38);

    if (def->f24 >= 0x3C) {
        if (*(s16 *)(obj + 0xF6) < 0xFA) {
            *(s16 *)(obj + 0xF6) = 0xFA;
            def->f24 -= 0x3C;
            PlaySoundFlat(0xE);
        }
    }
}

// 0x800953E4
/* Pushes the carried object forward (halfword 0x11A = 0x5C) when its word 0x124 is at least 0x9E << 12 and the halfword is
 * within 0x1A of zero; calls PlayEffectSound3A(b). */
void PushCarriedForward(Actor *a, const void *b)
{
    u8 *obj = *(u8 **)((u8 *)a->f4C + 0x38);

    if (((s32)FLD32(obj, 0x124) >> 12) >= 0x9E) {
        if ((u16)(FLD16(obj, 0x11A) + 0x1A) < 0x35) {
            FLD16(obj, 0x11A) = 0x5C;
            PlayEffectSound3A(b);
        }
    }
}

// 0x8009544C
/* Like PushCarriedForward but pushes backwards (halfword 0x11A = -0x5C). */
void PushCarriedBackward(Actor *a, const void *b)
{
    u8 *obj = *(u8 **)((u8 *)a->f4C + 0x38);

    if (((s32)FLD32(obj, 0x124) >> 12) >= 0x9E) {
        if ((u16)(FLD16(obj, 0x11A) + 0x1A) < 0x35) {
            FLD16(obj, 0x11A) = -0x5C;
            PlayEffectSound3A(b);
        }
    }
}

// 0x800954B4
/* Turns the carried object (halfword 0x11A = 0x82, D_800CFF40 = 0xD) when its word 0x124 is at least 0x9E << 12 and the
 * halfword is within 0x1A of zero; with bit 0 of halfword 0x116 the word 0x124 is also divided by 4. */
void TurnCarriedObject(Actor *a, const void *b)
{
    u8 *obj = *(u8 **)((u8 *)a->f4C + 0x38);

    if (((s32)FLD32(obj, 0x124) >> 12) >= 0x9E) {
        if ((u16)(FLD16(obj, 0x11A) + 0x1A) < 0x35) {
            FLD16(obj, 0x11A) = 0x82;
            PlayEffectSound3A(b);
            D_800CFF40 = 0xD;
        }
        if (FLD16(obj, 0x116) & 1) {
            FLD32(obj, 0x124) = (s32)FLD32(obj, 0x124) >> 2;
        }
    }
}

// 0x80095554
/* Player action 'forward' (state 0x1A animation): unless flags 0x8000 / animation flag 0x800 are set or the counter b88 is
 * above 0x50, it starts the animation 0x1A (rate 0x1000 or 0x1800 depending on flags; by SetActorAnimationMovement when flag 0x200 is set;
 * with flag 0x800000 the animation 0x52 and the word 0x1C of `b` is lowered by 0x19 down to -0x19). When the animation
 * call reports 1, bit 1 of the animation word is set and b88 = 0x50. Always sets flag 0x1000 at the end. */
void PlayerActionForward(Actor *a, s16 *b, int c)
{
    u32 f58 = a->f58;
    u32 res = 0;
    u8 *anim;

    if (f58 & 0x8000) {
        return;
    }
    if (a->b88 >= 0x51) {
        return;
    }
    anim = (u8 *)a->f68;
    if (*(u16 *)anim & 0x800) {
        return;
    }
    if (f58 & 0x800000) {
        s16 h;

        res = StartActorAnimation(anim, 0x52);
        h = FLD16(b, 0x1C) - 0x19;
        FLD16(b, 0x1C) = h;
        if (h < -0x19) {
            FLD16(b, 0x1C) = -0x19;
        }
    } else {
        u32 t = f58 & 0x8000400;
        int rate = 0x1000;

        if (t == 0x400 || t == 0x8000000) {
            rate = 0x1800;
        }
        if (a->f58 & 0x200) {
            SetActorAnimationMovement(anim, 0x1A, rate);
        } else {
            res = StartActorAnimationAtSpeed(anim, 0x1A, rate);
        }
    }
    if ((u16)res == 1) {
        *a->f68 |= 2;
        a->b88 = 0x50;
    }
    a->f58 |= 0x1000;
}

// 0x800956AC
/* Player action 'crouch / look' : unless flags 0x800000 / 0x40 are set, with flag 0x100000 it runs TurnRampLeft,
 * otherwise (b88 below 0x47) it starts the animation 0x2D (rate 0x1C00) and sets b88 = 0x46. */
void PlayerActionCrouchLook(Actor *a)
{
    u32 f58 = a->f58;

    if (f58 & 0x800000) {
        return;
    }
    if (f58 & 0x40) {
        return;
    }
    if (f58 & 0x100000) {
        TurnRampLeft(a);
        return;
    }
    if (a->b88 < 0x47) {
        StartActorAnimationAtSpeed((u8 *)a->f68, 0x2D, 0x1C00);
        a->b88 = 0x46;
    }
}

// 0x8009572C
/* Like PlayerActionCrouchLook with the animation 0x2C and TurnRampRight. */
void PlayerActionCrouchLook2(Actor *a)
{
    u32 f58 = a->f58;

    if (f58 & 0x800000) {
        return;
    }
    if (f58 & 0x40) {
        return;
    }
    if (f58 & 0x100000) {
        TurnRampRight(a);
        return;
    }
    if (a->b88 < 0x47) {
        StartActorAnimationAtSpeed((u8 *)a->f68, 0x2C, 0x1C00);
        a->b88 = 0x46;
    }
}

// 0x800957AC
/* Starts the animation 0x46 (rate 0x3800) unless flag 0x800000 is set, sets b88 = 0xF0 and clears the animation flag 0x800. */
void StartPlayerAnim46(Actor *a)
{
    if (!(a->f58 & 0x800000)) {
        StartActorAnimationAtSpeed((u8 *)a->f68, 0x46, 0x3800);
        a->b88 = 0xF0;
        *a->f68 &= ~0x800;
    }
}

// 0x8009580C
/* Like StartPlayerAnim46 with the animation 0x45. */
void StartPlayerAnim45(Actor *a)
{
    if (!(a->f58 & 0x800000)) {
        StartActorAnimationAtSpeed((u8 *)a->f68, 0x45, 0x3800);
        a->b88 = 0xF0;
        *a->f68 &= ~0x800;
    }
}

// 0x8009586C
/* Grab-the-ledge test: when the actor `a` is not in the states 0x140002 and GetPlayerFlagWord reports nothing, and `b` falls
 * (f1A above -D_800CFF38) more than 0x100 above the floor (GetMessageTargetHeight), it limits the fall speed f1A to 0x19, and (without a
 * carried object) starts the hang animation 0x4D (rate 0x4000), flag 0x100000, five sound calls on `b`'s position and animation
 * bits 0x80 / 0x10. */
void TestGrabLedge(Actor *a, Actor *b)
{
    int d;
    s16 h;
    int i;

    if (a->f58 & 0x140002) {
        return;
    }
    if ((u16)GetPlayerFlagWord() != 0) {
        return;
    }
    d = GetMessageTargetHeight(b->tile, b->x, b->z);
    h = b->f1A;
    if (!(-D_800CFF38 < h)) {
        return;
    }
    if ((s16)(b->y - d) <= 0x100) {
        return;
    }
    b->f1A = h < 0x1A ? h : 0x19;
    if (a->f4C != 0) {
        return;
    }
    FLD16(a, 0x4A) = 0x400;
    a->f58 |= 0x100000;
    *a->f68 &= 0xF7F7;
    StartActorAnimationAtSpeed((u8 *)a->f68, 0x4D, 0x4000);
    for (i = 0; i < 5; i++) {
        PlayRandomSoundFromTable(b);
    }
    *a->f68 |= 0x80;
    *a->f68 |= 0x10;
}

// 0x800959BC
/* Landing push: when the tile under `b` has a height limit (byte 5) and `b` is below it, it asks FireTrigger for a
 * reaction; then raises the speed f1A of `b` by 0x16 (at most 0x1E) and sets bit 1 of the animation word. */
void LandingPush(Actor *a, Actor *b, int c)
{
    u32 lim = b->tile[5];
    int cond;

    if (lim == 0) {
        cond = 0;
    } else {
        cond = ((b->y + 0x200) >> 5) < (int)lim;
    }
    if ((u16)cond) {
        FireTrigger(c, a->f3E, FLD8(a, 0x42), b->tile, b->map);
    }
    b->f1A += 0x16;
    if (b->f1A >= 0x1F) {
        b->f1A = 0x1E;
    }
    *a->f68 |= 2;
}

// 0x80095A84
/* Backwards push: lowers the speed f1A of `b` by 0x16 (at least -0x1E) and sets bit 1 of the animation word. */
void BackwardsPush(Actor *a, Actor *b)
{
    b->f1A -= 0x16;
    if (b->f1A < -0x1E) {
        b->f1A = -0x1E;
    }
    *a->f68 |= 2;
}

// 0x80095AC8
/* Starts the animation 0x34 (StartActorAnimation), takes the word 0x1C of `b` from GetStickAxis (at most 0x33), sets bit 1 of the
 * animation word and flag 0x1000. */
void StartPlayerAnim34(Actor *a, s16 *b, int c)
{
    b[0xE] = GetStickAxis(a);
    if (b[0xE] >= 0x34) {
        b[0xE] = 0x33;
    }
    StartActorAnimation((u8 *)a->f68, 0x34);
    *a->f68 |= 2;
    a->f58 |= 0x1000;
}

// 0x80095B4C
/* Lowers the word 0x1C of `b` by 0x19 (at least -0x19) and starts the animation 0x34; sets bit 1 of the animation word and flag 0x1000. */
void StartPlayerAnim34Back(Actor *a, s16 *b, int c)
{
    b[0xE] -= 0x19;
    if (b[0xE] < -0x19) {
        b[0xE] = -0x19;
    }
    StartActorAnimation((u8 *)a->f68, 0x34);
    *a->f68 |= 2;
    a->f58 |= 0x1000;
}

// 0x80095BCC
/* Walk handler: picks the animation 0x27 (flags 0x400 / 0x8000000) or 0x31, the rate comes from GetStickAxis; with
 * flag 0x200 it only changes the rate, otherwise (b88 not above 0x50 and animation flag 0x800 clear) it starts the
 * animation (0x52 and the word 0x1C of `b` raised by 0x33 up to 0x33 with flag 0x800000); when the current animation is one of
 * the walk ones it sets bit 1, b88 = 0x50 and flag 0x1000. */
void PlayerWalkHandler(Actor *a, s16 *b, int c)
{
    u32 t = a->f58 & 0x8000400;
    u32 anim;
    u32 rate;
    u32 id;
    u8 *an;

    if (t == 0x400 || t == 0x8000000) {
        anim = 0x27;
    } else {
        anim = 0x31;
    }
    if (a->f58 & 0x8000) {
        return;
    }
    rate = GetStickAxis(a);
    an = (u8 *)a->f68;
    if (a->f58 & 0x200) {
        SetActorAnimationMovement(an, 0x27, (u16)rate);
        return;
    }
    if (a->b88 < 0x51 && !(*(u16 *)an & 0x800)) {
        if (a->f58 & 0x800000) {
            b[0xE] += 0x33;
            if (b[0xE] >= 0x34) {
                b[0xE] = 0x33;
            }
            StartActorAnimation(an, 0x52);
        } else {
            StartActorAnimationAtSpeed(an, anim, (u16)rate);
        }
    }
    id = *(u16 *)(a->f68 + 1);
    if (id == 0x27 || id == 0x31 || id == 0x52) {
        *a->f68 |= 2;
        a->b88 = 0x50;
        a->f58 |= 0x1000;
    }
}

// 0x80095D44
/* Turning with the analog stick: while a pad key of WalkButtonMask is held (and the animation is not 0x4C / 0x1C) the stick byte
 * StickYByte outside its dead zone gives a signed turn command, scaled by 100 / 80, squared with its sign, divided by 100 and
 * multiplied by the turn limit D_800CFEFC (3 / 4 of it and of the turn speed f3C while the animation is 0x27); the speed f3C is
 * set from it (clamped to +-limit), the angle f12 of `b` turns by it (mod 0x1000) and, without a stick command, f3C decays by
 * D_800CFEF4 towards zero. */
void TurnWithStick(Actor *a, Actor *b)
{
    u32 id;
    int t1 = 0;
    int v1;
    int lim;
    int a0;
    int h;
    u8 stk;

    id = *(u16 *)(a->f68 + 1);
    if (!(WalkButtonMask & PadHeldState[0])) {
        return;
    }
    if (id == 0x4C || id == 0x1C) {
        return;
    }
    stk = StickYByte;
    if (!(a->f58 & 0x40)) {
        if (stk > 0xB0) {
            t1 = 0xB0 - stk;
            a->f3C = 0;
        } else if (stk < 0x50) {
            t1 = 0x50 - stk;
            a->f3C = 0;
        }
    }
    lim = D_800CFEFC;
    if (id == 0x27) {
        v1 = (3 * a->f3C) / 4;
        lim = (3 * lim) / 4;
    } else {
        v1 = a->f3C;
    }
    a0 = (s16)t1;
    if (a0 != 0) {
        int sq;
        int q;

        t1 = (100 * a0) / 80;
        a0 = (s16)t1;
        if (a0 >= 0) {
            sq = a0 * a0;
        } else {
            sq = a0 * -a0;
        }
        q = sq / 100;
        v1 = ((s16)lim * q) / 100;
    }
    a0 = (s16)v1;
    if (a0 >= 0) {
        if ((s16)lim < a0) {
            v1 = lim;
        }
    } else if (a0 < -(s16)lim) {
        v1 = -lim;
    }
    if ((s16)t1 == 0) {
        a->f3C = v1;
    }
    b->f12 = (b->f12 + v1) & 0xFFF;
    h = a->f3C;
    if (h != 0) {
        if (h < 0) {
            a->f3C = h + D_800CFEF4;
            if ((s16)a->f3C > 0) {
                a->f3C = 0;
            }
        } else {
            a->f3C = h - D_800CFEF4;
            if ((s16)a->f3C < 0) {
                a->f3C = 0;
            }
        }
    }
}

// 0x80095F98
/* Starts the animation 0x46 (rate 0x3800) while b88 is below 0xF0 and flags 0x8200 are clear; when that call reports a start it sets animation bit 0x2000, clears 0x800, starts it again and sets b88 = 0xF0. */
void StartPlayerAnim46IfLow(Actor *a)
{
    if (a->b88 < 0xF0 && !(a->f58 & 0x8200)) {
        if ((u16)StartActorAnimationAtSpeed((u8 *)a->f68, 0x46, 0x3800) != 0) {
            *a->f68 |= 0x2000;
            *a->f68 &= ~0x800;
            StartActorAnimationAtSpeed((u8 *)a->f68, 0x46, 0x3800);
            a->b88 = 0xF0;
        }
    }
}

// 0x80096040
/* Clears the byte 0x8B (turn ramp) of the actor. */
void ClearTurnRamp(Actor *a)
{
    FLD8(a, 0x8B) = 0;
}

// 0x80096048
/* Left turn ramp: sets flag 0x1000000 and, unless the flags 0x42 equal 0x40, counts the signed ramp byte 0x8B down to -0x14 and
 * sets the turn speed f3C by it: -TurnSpeed / 0 / TurnSpeed for ramp values -4..4, D_800CFEF0 * ramp / 4 below -4. */
void TurnRampLeft(Actor *a)
{
    s8 v;

    a->f58 |= 0x1000000;
    if ((a->f58 & 0x42) == 0x40) {
        return;
    }
    v = FLD8(a, 0x8B);
    if (v > 0) {
        FLD8(a, 0x8B) = 0;
        v = FLD8(a, 0x8B);
    }
    if (!(v < -0x13)) {
        FLD8(a, 0x8B) = v - 1;
    }
    v = FLD8(a, 0x8B);
    if (v < -4) {
        a->f3C = (s16)(D_800CFEF0 * v) / 4;
    } else if (v == 0) {
        a->f3C = 0;
    } else if (v > 0) {
        a->f3C = (u16)TurnSpeed;
    } else {
        a->f3C = -TurnSpeed;
    }
}

// 0x80096120
/* Right turn ramp: mirror image of TurnRampLeft (ramp byte counts up to 0x14, formula above 4). */
void TurnRampRight(Actor *a)
{
    s8 v;

    a->f58 |= 0x1000000;
    if ((a->f58 & 0x42) == 0x40) {
        return;
    }
    v = FLD8(a, 0x8B);
    if (v < 0) {
        FLD8(a, 0x8B) = 0;
        v = FLD8(a, 0x8B);
    }
    if (v < 0x14) {
        FLD8(a, 0x8B) = v + 1;
    }
    v = FLD8(a, 0x8B);
    if (v < 5) {
        if (v == 0) {
            a->f3C = 0;
        } else if (v > 0) {
            a->f3C = (u16)TurnSpeed;
        } else {
            a->f3C = -TurnSpeed;
        }
    } else {
        a->f3C = (s16)(D_800CFEF0 * v) / 4;
    }
}

// 0x800961F8
/* Sets the value h54 to 100, or -100 when the carried object has the model flag 0x800. */
void SetPlayerH54Positive(Actor *a)
{
    FLD16(a, 0x54) = 0x64;
    if (a->f4C != 0 && (*(u16 *)(*(u8 **)((u8 *)a->f4C + 0x38) + 0x116) & 0x800)) {
        FLD16(a, 0x54) = -0x64;
    }
}

// 0x80096230
/* Mirror of SetPlayerH54Positive: -100, or 100 with the model flag 0x800. */
void SetPlayerH54Negative(Actor *a)
{
    FLD16(a, 0x54) = -0x64;
    if (a->f4C != 0 && (*(u16 *)(*(u8 **)((u8 *)a->f4C + 0x38) + 0x116) & 0x800)) {
        FLD16(a, 0x54) = 0x64;
    }
}

// 0x80096268
/* Sets the values h54 / h56 of the actor from the stick: h54 = the stick byte StickYByte outside its dead zone (0x50..0xB0),
 * scaled by 100 / 80, negated (and negated again with the carried object's model flag 0x800); h56 = the signed square of the
 * rate GetStickAxis / 100. */
void SetPlayerH54H56FromStick(Actor *a)
{
    int v = 0;
    int s;
    int r;
    u8 stk = StickYByte;

    if (stk > 0xB0) {
        v = (100 * (0xB0 - stk)) / 80;
    } else if (stk >= 0x50) {
        ;
    } else {
        v = (100 * (0x50 - stk)) / 80;
    }
    s = (s16)v;
    if (s != 0) {
        int h = (-(100 * s)) / 100;

        FLD16(a, 0x54) = h;
        if (*(u16 *)(*(u8 **)((u8 *)a->f4C + 0x38) + 0x116) & 0x800) {
            FLD16(a, 0x54) = -h;
        }
    }
    r = (s16)GetStickAxis(a);
    if (r != 0) {
        int sq = r >= 0 ? r * r : r * -r;

        FLD16(a, 0x56) = sq / 100;
    }
}

// 0x800963B4
/* Sets h56 of the actor to 100. */
void SetPlayerH56Plus100(Actor *a)
{
    FLD16(a, 0x56) = 0x64;
}

// 0x800963C0
/* Sets h56 of the actor to -100. */
void SetPlayerH56Minus100(Actor *a)
{
    FLD16(a, 0x56) = -0x64;
}

// 0x800963CC
/* Sets h56 of the actor to -101. */
void SetPlayerH56Minus101(Actor *a)
{
    FLD16(a, 0x56) = -0x65;
}

// 0x800963D8
/* Tries to step the object `b` forward (one eighth of the sine table along its heading f12): when the tile there exists, is
 * not one of the blocking tile kinds and its floor is lower than D_800CFF78 above `b`, the object moves there, the animation
 * is restarted (StartActorMovement), flag 0x800000 is cleared, the camera is told (ResetCameraModes) and the map lookup runs. */
void CheckExitWater(Actor *a, Actor *b)
{
    s32 x = b->x + (SineTable[b->f12 & 0xFFF] >> 3);
    s32 z = b->z + (SineTable[(b->f12 + 0x400) & 0xFFF] >> 3);
    u8 *t = GetObjectRecordAtPos(x, z);
    u32 k;
    s32 y;

    if (t == 0) {
        return;
    }
    k = GetObjectTableByteForMessage(t, x, z) & 0xFF;
    switch (k) {
    case 0x0A: case 0x11: case 0x20: case 0x2A: case 0x40: case 0x4A: case 0x51: case 0x60: case 0x6A:
    case 0x86: case 0x8A: case 0x8C: case 0x91: case 0xAA: case 0xCA: case 0xD1: case 0xEA:
        return;
    default:
        break;
    }
    y = GetMessageVerticalOffset(t, x, z);
    if (!(y - b->y < D_800CFF78)) {
        return;
    }
    b->x = x;
    b->y = y;
    b->z = z;
    StartActorMovement((u8 *)a->f68);
    a->f58 &= ~0x800000;
    LookupActorCell(0, b, D_8008D288);
    RegisterActorInCell2(b, a->f42);
    ResetCameraModes((CameraBlock *)CameraObjects[0]);
}

// 0x800965E8
/* Jump start: with flag 0x800000 it steps forward (CheckExitWater); otherwise it sets animation bit 8, takes the jump speed
 * f1A of `b` from D_800CFF28 (half of it times the kind byte 0x20 / 100 plus three quarters, times 107 / 100) and sets flag 0x200. */
void PlayerJumpStart(Actor *a, Actor *b)
{
    int d;
    int t;
    int u;

    if (a->f58 & 0x800000) {
        CheckExitWater(a, b);
        return;
    }
    *a->f68 |= 8;
    d = D_800CFF28;
    t = ((d / 2) * DEF8(a->def, 0x20)) / 100;
    u = (3 * d) / 4;
    b->f1A = (107 * (t + u)) / 100;
    a->f58 |= 0x200;
}

// 0x800966D8
/* Landing / jump decision for the actor `a` standing at `b`: when the floor under `b` is within 0x200, the state is free
 * (flags 0x100A00 clear, not 0x20 / 0x2000) and b88 is below 0x5B, it sets b88 = 0x5A and either starts the animation 3 (speed f1C of
 * `b` zero: with the value D_800CFF3C << 8 in the animation block word 0x10E0 and flag 0x200) or runs PlayerJumpStart and the
 * animation 0x27; otherwise TestGrabLedge unless flag 0x100000 is set. */
void PlayerLandingDecision(Actor *a, Actor *b, int c)
{
    int d = GetMessageTargetHeight(b->tile, b->x, b->z);
    u32 f58 = a->f58;
    u32 t;

    if (!(f58 & 0x100A00) && (s16)(b->y - d) < 0x200 && (t = f58 & 0x2020, t != 0x20 && t != 0x2000) && a->b88 < 0x5B) {
        a->b88 = 0x5A;
        if (b->f1C == 0) {
            StartActorAnimation((u8 *)a->f68, 3);
            FLD32(a->f68, 0x10E0) = D_800CFF3C << 8;
            a->f58 |= 0x200;
        } else {
            PlayerJumpStart(a, b);
            SetActorAnimationMovement((u8 *)a->f68, 0x27, (u16)GetStickAxis(a));
        }
    } else if (!(a->f58 & 0x100000)) {
        TestGrabLedge(a, b);
    }
}

// 0x80096814
/* Clears the animation block word 0x10E0. */
void ClearAnimWord10E0(Actor *a)
{
    FLD32(a->f68, 0x10E0) = 0;
}

// 0x80096820
/* Clears flag 0x40 of the actor and calls ResetCameraModes for the camera block CameraObjects[0]. */
void ClearActorFlag40AndResetCamera(Actor *a)
{
    a->f58 &= ~0x40;
    ResetCameraModes((CameraBlock *)CameraObjects[0]);
}

// 0x80096858
/* Sets flag 0x40 of the actor and calls ResetCameraModes for the camera block CameraObjects[0]. */
void SetActorFlag40AndResetCamera(Actor *a)
{
    a->f58 |= 0x40;
    ResetCameraModes((CameraBlock *)CameraObjects[0]);
}

// 0x8009688C
/* Sets flag 0x40 and adds CameraPanStepX to the halfword CameraPanOffsets. */
void AddCameraPanX(Actor *a)
{
    a->f58 |= 0x40;
    CameraPanOffsets[0] += CameraPanStepX;
}

// 0x800968BC
/* Sets flag 0x40 and subtracts CameraPanStepX from the halfword CameraPanOffsets. */
void SubCameraPanX(Actor *a)
{
    a->f58 |= 0x40;
    CameraPanOffsets[0] -= CameraPanStepX;
}

// 0x800968EC
/* Sets flag 0x40 and adds CameraPanStepY to the second halfword of CameraPanOffsets. */
void AddCameraPanY(Actor *a)
{
    a->f58 |= 0x40;
    CameraPanOffsets[1] += CameraPanStepY;
}

// 0x8009691C
/* Sets flag 0x40 and subtracts CameraPanStepY from the second halfword of CameraPanOffsets. */
void SubCameraPanY(Actor *a)
{
    a->f58 |= 0x40;
    CameraPanOffsets[1] -= CameraPanStepY;
}

// 0x8009694C
/* Sets flag 0x40 of the actor. */
void SetActorFlag40(Actor *a)
{
    a->f58 |= 0x40;
}

// 0x80096960
/* Handler table entry that runs OpenGadgetScreen. */
void RunHandlerTableEntry(void)
{
    OpenGadgetScreen();
}

// 0x80096980
/* Camera pan of the player: the two halfword offsets CameraPanOffsets[0..1] decay towards zero by half of CameraPanStepX / CameraPanStepY,
 * are clamped to +-StickMoveScaleX / +-StickMoveScaleY and added to the halfwords f34 / f36 of the actor `a`, which are then
 * clamped to D_800CFF18..D_800CFF14 and D_800CFF20..D_800CFF1C. */
void DecayCameraPan(void *unused1, void *unused2, Actor *a)
{
    s16 h;
    s32 lim, v;
    int ok;
    s32 x, y;

    h = CameraPanOffsets[0];
    if (h != 0) {
        if (h < 0) {
            CameraPanOffsets[0] = h + CameraPanStepX / 2;
            if ((s16)CameraPanOffsets[0] > 0) {
                CameraPanOffsets[0] = 0;
            }
        } else {
            CameraPanOffsets[0] = h - CameraPanStepX / 2;
            if ((s16)CameraPanOffsets[0] < 0) {
                CameraPanOffsets[0] = 0;
            }
        }
    }
    h = CameraPanOffsets[1];
    if (h != 0) {
        if (h < 0) {
            CameraPanOffsets[1] = h + CameraPanStepY / 2;
            if ((s16)CameraPanOffsets[1] > 0) {
                CameraPanOffsets[1] = 0;
            }
        } else {
            CameraPanOffsets[1] = h - CameraPanStepY / 2;
            if ((s16)CameraPanOffsets[1] < 0) {
                CameraPanOffsets[1] = 0;
            }
        }
    }
    lim = StickMoveScaleX;
    h = CameraPanOffsets[0];
    v = -lim;
    if (v < h) {
        v = h;
    }
    ok = v < lim;
    x = ok ? v : lim;
    CameraPanOffsets[0] = x;
    lim = StickMoveScaleY;
    h = CameraPanOffsets[1];
    v = -lim;
    if (v < h) {
        v = h;
    }
    ok = v < lim;
    y = ok ? v : lim;
    CameraPanOffsets[1] = y;
    a->f34 += x;
    a->f36 += y;
    if (a->f34 < D_800CFF18) {
        a->f34 = D_800CFF18;
    }
    if (D_800CFF14 < a->f34) {
        a->f34 = D_800CFF14;
    }
    if (a->f36 < D_800CFF20) {
        a->f36 = D_800CFF20;
    }
    if (D_800CFF1C < a->f36) {
        a->f36 = D_800CFF1C;
    }
}

// 0x80096BA0
/* Camera control of the player for the frame: runs the pan DecayCameraPan and then, by the flags of the actor `a` (0x40 =
 * look mode, 4 = fixed camera, 1 = ...), selects the camera mode with SetCameraOverrideMode (0x51 / 0x4B with the extra camera of
 * SecondCameraObject / 0x55 / 0), counts down D_800CFF40 (mode 0x4C), and finally places the camera behind the actor `c`
 * (SetupCameraFromActorAndJump in the states 3 and 0x1D, otherwise SetCameraTargetActor). */
void PlayerCameraControl(FileSlot *slot, Actor *a, Actor *c)
{
    s16 v1[3];
    s16 v2[3];
    u32 f58;

    DecayCameraPan(slot, c, a);
    f58 = a->f58;
    if (f58 & 0x40) {
        if (f58 & 4) {
            SetCameraOverrideMode((CameraBlock *)CameraObjects[0], 0x51);
        } else {
            GameStateFlags[0] |= 4;
            SetCurrentCameraBlock(CameraObjects[0]);
            SetCameraOverrideMode((CameraBlock *)CameraObjects[0], 0x4B);
            if (D_800D15B8 != 0) {
                GameStateFlags[0] &= ~4;
                SetCurrentCameraBlock((void *)SecondCameraObject);
            }
        }
    } else if (f58 & 4) {
        SetCameraOverrideMode((CameraBlock *)CameraObjects[0], 0);
    } else {
        int mode = 0;

        if (GameFlags & 2) {
            mode = 0x55;
        }
        a->f34 = 0x800;
        a->f36 = 0x800;
        a->f38 = 0x800;
        SetCameraOverrideMode((CameraBlock *)CameraObjects[0], mode);
    }
    if (D_800CFF40 != 0) {
        D_800CFF40--;
        SetCameraOverrideMode((CameraBlock *)CameraObjects[0], 0x4C);
    }
    if (a->f58 & 1) {
        SetCameraOverrideMode((CameraBlock *)CameraObjects[0], 0x4E);
    }
    v1[0] = 0;
    v1[1] = 0;
    v1[2] = 0;
    v2[0] = 0;
    v2[1] = 0;
    v2[2] = 0;
    if (slot->state == 3 || slot->state == 0x1D) {
        SetupCameraFromActorAndJump((CameraBlock *)CameraObjects[0], c, (const u16 *)v1, v2);
    } else {
        SetCameraTargetActor3((s32)c, &a->f34, D_800D1110);
    }
}

// 0x80096DA4
/* Physics of the player actor `a` for one frame (`slot` is its state machine): moves it (MovePlayerActor), drops flag
 * 0x8000 when it is over its limits, finds the floor height s5 (GetMessageTargetHeight, rounded by ClampFloorHeight with flag 0x800000), and
 * (on the floor kinds 6 / level 0x11) turns the stick vector into the rotation speeds f20 / f24 (clamped to +-0x4D), decays all
 * speeds by SpeedDecay, applies gravity to f1A (the flight mode 0x100000 uses D_800CFF24 / D_800CFF30 and the pad key
 * D_80082B66 for forward speed f1C) and, on landing, clears the air flags, handles the fall height f8E (damage table by the
 * fall speed: starts the hurt animation 0xC with the damage on the state stack, or the landing animation 0x47) and
 * reports the new position state to FireTriggerPair. */
void UpdatePlayerPhysics(Fsm *slot, Actor *a)
{
    s16 mv = 0;
    u32 dmg = 0;
    u8 *tile = a->tile;
    u32 k;
    s32 floor;
    u16 r;
    MoveOut out;
    s16 rot[3];
    int go;

    k = GetObjectTableByteForMessage(tile, a->x, a->z);
    if ((a->f58 & 0x900200) == 0x200) {
        a->f1C = (2 * a->f1C) / 3;
    }
    r = MovePlayerActor((FileSlot *)slot, a, a, &out);
    UpdateActorFlag800000(a);
    if (a->f58 & 0x8000) {
        u32 lim = a->tile[5];
        u32 lvl = CurrentLevelNumber[0];
        int clear = 0;

        lim = lim ? lim << 5 : 0x1200;
        if (r == 3) {
            clear = 1;
        } else {
            if ((lvl == 0 || (u8)(lvl - 0x10) < 2) && (int)lim < a->y) {
                clear = 1;
            }
            if (a->tile[5] == 0 && a->y >= 0x2501) {
                clear = 1;
            }
            if (a->f58 & 0x100000) {
                clear = 1;
            }
        }
        if (clear) {
            a->f58 &= ~0x8000;
        }
    }
    if (a->tile != 0) {
        floor = GetMessageTargetHeight(a->tile, a->x, a->z);
        if (a->f58 & 0x800000) {
            floor = ClampFloorHeight(floor);
        }
    } else {
        floor = a->y;
    }
    go = 0;
    if ((u32)(a->y - floor) < 0x28) {
        if ((k & 0xFF) == 6 || CurrentLevelNumber[0] == 0x11) {
            if (!(a->def->f30 & 0x10)) {
                go = 1;
            }
        }
    }
    if (!go) {
        DECAY16(a->f20, SpeedDecay);
        DECAY16(a->f24, SpeedDecay);
    } else {
        RotateVectorByAngles(&a->f10, &a->f18, rot);
        a->f20 = a->f20 + rot[0] / 10;
        a->f24 = a->f24 + rot[2] / 10;
        if (a->f20 >= 0x4E) {
            a->f20 = 0x4D;
        } else if (a->f20 < -0x4D) {
            a->f20 = -0x4D;
        }
        if (a->f24 >= 0x4E) {
            a->f24 = 0x4D;
        } else if (a->f24 < -0x4D) {
            a->f24 = -0x4D;
        }
        DECAY16(a->f20, SpeedDecay / 3);
        DECAY16(a->f24, SpeedDecay / 3);
    }
    if ((u16)IsActorIdListed(a) == 0) {
        TurnWithStick(a, a);
    }
    DECAY16(a->f18, SpeedDecay);
    DECAY16(a->f1C, SpeedDecay);
    FLD16(a, 0x44) = floor;
    if (a->f58 & 0x100000) {
        s16 v;

        a->f1A = (u16)a->f1A - (D_800CFF24 >> 2);
        if (a->f1A < -D_800CFF30) {
            a->f1A = -D_800CFF30;
        }
        if ((PadHeldState[0] & D_80082B66) && StickXByte < 0xB1) {
            a->f1C = (u16)a->f1C + D_800CFF24;
            v = a->f1C;
            if (v > D_800CFF30 * 2) {
                a->f1C = D_800CFF30 * 2;
            }
        }
    } else {
        a->f1A = (u16)a->f1A - D_800CFF24;
        if (a->f1A < -D_800CFF2C) {
            a->f1A = -D_800CFF2C;
        }
    }
    if (a->y >= 0 && (u32)floor < (u32)a->y) {
        if (a->f8E != 0x7530) {
            a->f8E = a->f1A;
        }
    } else {
        if (a->f8E == 0x7530) {
            a->f8E = 0;
        }
        if (a->f58 & 0x200) {
            if (*(u16 *)(a->f68 + 1) != 0x1C) {
                *a->f68 &= 0xFFE7;
            }
            D_800CFF40 = 0;
        }
        if (a->f58 & 0x100000) {
            StartActorMovement((u8 *)a->f68);
            a->b88 = 0;
            StartIdleAnimation(a, a);
            D_800CFF40 = 0;
        }
        a->y = floor;
        a->f22 = 0;
        a->f1A = 0;
        a->f58 = a->f58 & ~0x200 & ~0x100000;
        if (!(a->f58 & 0x40000)) {
            if ((u16)IsOnSlopeCellKindB(a) == 0) {
                s16 h = a->f8E;

                if (h < -0x186) {
                    dmg = 0x64;
                } else if (h < -0x177) {
                    dmg = 0x50;
                } else if (h < -0x159) {
                    dmg = 0x28;
                } else if (h < -0x14A) {
                    dmg = 0x14;
                } else if (h < -0x12C) {
                    dmg = 0xA;
                } else if (h < -0x10E) {
                    dmg = 5;
                }
                if (a->f8E < -0x66) {
                    mv = 2;
                    if ((u16)dmg != 0) {
                        StartActorAnimation((u8 *)a->f68, 0xC);
                        *a->f68 |= 0x80;
                        PUSHW(slot, slot->state);
                        PUSHW(slot, (u16)dmg);
                        HitReactionHandler(slot, a, 0xC);
                        StartScreenFlash(0, 0xA, 0x40, 0x80, 0, 0, 0, 0);
                    } else if (!(a->f58 & 0x1000)) {
                        StartActorAnimationAtSpeed((u8 *)a->f68, 0x47, 0x1800);
                    }
                }
            }
        }
        a->f8E = a->f1A;
    }
    FireTriggerPair((FileSlot *)slot, a->y == floor ? a->f3E : (a->f3E | 0x800), (u8)(mv + FLD8(a, 0x42)), tile, a->tile, a->map);
}

// 0x80097724
/* Update of one effect particle `p` (a 0x2C byte record, called by the list walker UpdateParticleChain): on its first call (flag 4
 * of the flags halfword clear) it takes its start offsets from the player's animation block through the model entry 6, rotates
 * them with the player's angles and sets its life; every call decays the speeds f1C / f20, jitters the colour bytes and the
 * offsets by random numbers (minus the player's last step MoveStepX / A4 / A8), and asks the map (GetSlopeStepVector) whether the
 * particle's position is inside the floor. Returns that result. */
u32 UpdateParticle(Particle *p)
{
    Actor *player = (Actor *)CurrentScene[0]->field38;
    u8 *t;
    Vec3 pos;

    if (!(p->flags & 4)) {
        struct ModelEntry *m;
        u8 *an;
        s16 idx;
        int d;

        p->f1C = 0;
        p->f1E = 0;
        p->f20 = 0;
        m = GetModelEntry(6);
        idx = *(s16 *)((u8 *)m->arr6 + 0xC);
        an = (u8 *)player->f68;
        p->z = *(u16 *)(an + idx * 2 + 0x5E8);
        p->x = *(u16 *)(an + 0x20 + (s16)(idx * 2) * 2);
        p->y = *(u16 *)(an + 0x20 + (s16)(idx * 2 + 1) * 2);
        RotateVectorByAngles(&player->f10, (s16 *)p, (s16 *)p);
        d = (GetRandomNumber() & 0xF) + 0x18;
        d = 0x200 / d;
        p->b29 = 0x4D;
        p->b28 = 0x80;
        p->flags = 6;
        p->f10 = d;
        p->f12 = d;
    }
    DECAY16(p->f1C, SpeedDecay / 2);
    DECAY16(p->f20, SpeedDecay / 2);
    p->r = 0x80 - (GetRandomNumber() & 0x1F);
    p->g = 0x80 - (GetRandomNumber() & 0x1F);
    p->b = 0x80 - (GetRandomNumber() & 0x1F);
    p->x = p->x + (7 - (GetRandomNumber() & 0xF) - MoveStepX);
    p->z = p->z + (7 - (GetRandomNumber() & 0xF) - MoveStepZ);
    p->y = p->y + ((GetRandomNumber() & 0xF) + 0xF - MoveStepY);
    pos.x = player->x + p->x;
    pos.y = player->y + p->y;
    pos.z = player->z + p->z;
    t = GetObjectRecordAtPos(pos.x, pos.z);
    if (t != 0) {
        GetSlopeStepVector(t, (const s32 *)&pos, &p->f1C);
        return pos.y < (t[5] << 5);
    }
    return 0;
}

// 0x80097A58
/* Frame of the player during a slide (flag 0x8000 dropped): decays the rotation speeds, moves the actor
 * (MovePlayerActor, TurnWithStick), spawns effect particles through AllocParticle (after a random delay D_800CFF7E, or
 * as the counted sequence D_800CFF7C when the kind has flag 1), runs the particle list with UpdateParticle and decays the
 * three speeds by SpeedDecay. */
void PlayerSlideFrame(Fsm *slot, Actor *a)
{
    MoveOut out;
    u8 *tile;
    s16 *delay = &D_800CFF7E;

    a->f58 &= ~0x8000;
    DECAY16(a->f20, SpeedDecay / 6);
    DECAY16(a->f24, SpeedDecay / 6);
    tile = a->tile;
    MovePlayerActor((FileSlot *)slot, a, a, &out);
    TurnWithStick(a, a);
    {
        int skip = 0;

        if (*delay > 0) {
            *delay = *delay - 1;
            if (*delay > 0) {
                skip = 1;
            }
        }
        if (!skip && a->def->b26 != 0) {
            if (a->def->f30 & 1) {
                u8 c = D_800CFF7C;

                if (c == 0) {
                    *delay = 0x28;
                    D_800CFF7C = 0xFF;
                } else {
                    if (c == 0xFF) {
                        D_800CFF7C = (GetRandomNumber() & 7) + 8;
                        PlaySoundAtPosition((const s32 *)a, 0x35);
                    }
                    AllocParticle(a, (u8 *)a + 0x6C);
                    D_800CFF7C = D_800CFF7C - 1;
                    GetRandomNumber();
                    *delay = 1;
                }
            } else {
                *delay = (u16)GetRandomNumber() % 40;
                AllocParticle(a, (u8 *)a + 0x6C);
            }
        }
    }
    if (FLD32(a, 0x6C) != 0) {
        void *list = (u8 *)a + 0x6C;
        void *tex = GetTextureOffset(6);

        UpdateParticleChain(list, UpdateParticle);
        DrawParticleChain(a, tex, list);
    }
    DECAY16(a->f18, SpeedDecay);
    DECAY16(a->f1C, SpeedDecay);
    DECAY16(a->f1A, SpeedDecay);
    FireTriggerPair((FileSlot *)slot, a->f3E | 0x800, FLD8(a, 0x42), tile, a->tile, a->map);
}

// 0x80097EC8
/* Tries to grab an object with the actor `a` (`b` is the actor's position record, `slot` its state machine): takes the first
 * entry of the list VisibleObjectList, checks its distance (ApproxDistanceXZ below 0x3C00 or its state 0x1F) and, without `flag`, that
 * it lies within reach of the three hit points of the object (TestHalvedDistance, limit 0x90000 or 0x240000 doubled). When
 * it can be grabbed (and `a` does not fly) the actor holds it: f4C = the entry, object flags, speeds cleared, set-up calls,
 * flag 4, the slot callback becomes PlayerInVehicle, and the entry's state becomes 0x1D (visible) or 0x1B. Returns 1 on a grab.
 * Without `flag` and out of reach of a held thing it releases it (PlaceObjectOnSpawnPoint). */
u32 TryGrabObject(void *a_, void *b_, void *slot_, int flag)
{
    Actor *a = a_;
    Actor *b = b_;
    Fsm *slot = slot_;
    u32 res = 0;
    FileSlot *e;
    u8 *obj;
    u32 d;
    u8 *fp;

    if ((u16)flag == 0 && (s16)D_800D26FC > 0) {
        return 0;
    }
    e = RewindListCursor(VisibleObjectList);
    if (e == 0) {
        return 0;
    }
    obj = (u8 *)e->request;
    d = ApproxDistanceXZ(b, obj);
    fp = obj;
    if ((e->state == 0x1F || (int)d >= 0x3C00) && (u16)flag == 0) {
        PlaceObjectOnSpawnPoint(e, slot);
        return 0;
    }
    if ((u16)flag == 0) {
        s32 lim = ((EffectModeBits[0] & 3) == 0) ? 0x240000 : 0x90000;
        Vec3 v18;
        s32 v28[4];
        int cap = lim * 2;

        TestHalvedDistance((const Vec3 *)b, (const Vec3 *)(obj + 0xA8), (s32 *)&v18, v28, &cap);
        TestHalvedDistance((const Vec3 *)b, (const Vec3 *)(obj + 0xC8), (s32 *)&v18, v28, &cap);
        TestHalvedDistance((const Vec3 *)b, (const Vec3 *)(obj + 0xB8), (s32 *)&v18, v28, &cap);
        if (!(cap < lim)) {
            return 0;
        }
    }
    if (a->f58 & 0x100000) {
        return 0;
    }
    a->f4C = (u32)e;
    FLD16(obj, 0x116) |= 0x1000;
    FLD16(FLDP(obj, 0x34), 2) |= 0x100;
    FLD16(FLDP(obj, 0x34), 2) &= 0xFDFF;
    b->f18 = 0;
    b->f1A = 0;
    b->f1C = 0;
    if ((EffectModeBits[0] & 3) == 0) {
        DetachFromParent(*(void **)((u8 *)FLDP(a, 0x50) + 0x38));
    }
    CreateMuzzleFlash(fp, 0);
    SetHudBlendValue(FLD16(obj, 0xF6));
    res = 1;
    SetHudLeftPicture(1);
    StopXaForLevelKind();
    ExchangeSoundOption(0x400);
    a->f58 |= 4;
    slot->w08 = (u32)PlayerInVehicle;
    FLD16(a, 0x54) = 0;
    obj = (u8 *)e->request;
    PickupDelay = 5;
    if ((u8)GetObjectVisibility(obj) == 1) {
        e->state = 0x1D;
        FLD16(obj, 0x116) &= 0xEFFF;
    } else {
        e->state = 0x1B;
        StartObjectKindSound(obj);
        FLD16(a, 0x54) = 0;
        FLD16(a, 0x56) = 0;
    }
    InitPadPorts(D_8008FDB4);
    return res;
}

// 0x80098190
/* Lets go of the object the actor `a` carries (f4C): clears its words 0x124 / 0x20 / 0x24, flag 4, sets the handler of the
 * slot `c` to PlayerMainState and the carried entry's state to 0x1D (visible) or 0x20, puts `b` at the position `pos` (or where the
 * object was), clears the carry, runs the set-up calls (SetHudBlendValue with the kind's byte 0x26 ...) and the sound call. */
void ReleaseCarriedObject(void *a_, void *b_, void *c_, int pos_)
{
    Actor *a = a_;
    Actor *b = b_;
    FileSlot *c = c_;
    const Vec3 *pos = (const Vec3 *)pos_;
    FileSlot *held = (FileSlot *)a->f4C;
    u8 *obj;
    Vec3 v;

    if (held == 0) {
        return;
    }
    obj = (u8 *)held->request;
    D_800D26FC = 5;
    if (pos == 0) {
        v.x = FLD32(obj, 0);
        v.y = FLD32(obj, 4);
        v.z = FLD32(obj, 8);
    } else {
        v.x = pos->x;
        v.y = pos->y;
        v.z = pos->z;
    }
    FLD32(obj, 0x124) = 0;
    FLD16(obj, 0x20) = 0;
    FLD16(obj, 0x24) = 0;
    a->f58 &= ~4;
    if ((u16)GetEffectMode() == 1) {
        FLD16(FLDP(obj, 0x34), 2) &= 0xFEFF;
        FLD16(FLDP(obj, 0x34), 2) |= 0x200;
    }
    c->callback = (int (*)(FileSlot *))PlayerMainState;
    if ((u8)GetObjectVisibility(obj) == 0) {
        ClearMusicState();
        held->state = 0x20;
    } else {
        held->state = 0x1D;
    }
    FLD16(obj, 0x116) &= 0xEFFF;
    ClearPlayerFlagWord();
    b->f1A = 0;
    b->f1C = 0;
    b->f18 = 0;
    b->x = v.x;
    b->y = v.y;
    b->z = v.z;
    a->f4C = 0;
    FLD16(obj, 0x116) &= 0xEFFF;
    SetHudBlendValue(a->def->b26);
    SetHudLeftPicture(0);
    EndMuzzleFlash(obj);
    a->f94 = 0;
    FLD16(obj, 0x116) &= 0xBFFF;
    StopSourceSound((const s32 *)b, 0x30);
    ExchangeSoundOption(0);
    if ((EffectModeBits[0] & 3) == 0) {
        AttachToParent(*(void **)((u8 *)FLDP(a, 0x50) + 0x38));
    }
    InitPadPorts(a->def->f10);
}

// 0x800983C0
/* Drop test for the carried object: when no pickup delay is running (PickupDelay not positive), the actor `a` carries an object
 * that stands still (words 0x124 / 0x20 / 0x24 small) and its angle word 0x38 is within 0x32 of upright, it probes two
 * free spots beside `b` (0x320 and then 0x190 units to the side, TestProbeAtPosition); at the first free spot the object is
 * dropped there (ReleaseCarriedObject), otherwise a pending throw (word 0x124 positive) is turned to SetPlayerH56Minus101. */
void TestDropCarriedObject(Actor *a, Actor *b, FileSlot *c)
{
    u8 *obj;
    s16 ang;
    s16 h;
    int go = 0;

    if ((s16)PickupDelay > 0) {
        return;
    }
    if (a->f4C == 0) {
        return;
    }
    obj = *(u8 **)((u8 *)a->f4C + 0x38);
    h = FLD16(obj, 0x38);
    ang = h > 0x800 ? 0x1000 - h : h;
    if ((s32)FLD32(obj, 0x124) <= 0xBFFF) {
        s16 f20 = FLD16(obj, 0x20);
        s16 f24 = FLD16(obj, 0x24);

        if ((f20 >= 0 ? f20 : -f20) < 10 && (f24 >= 0 ? f24 : -f24) < 10 && ang < 0x32) {
            go = 1;
        }
    }
    if (go) {
        int i;

        for (i = 0; i < 2; i++) {
            Vec3 pos;
            MoveOut out;
            s16 d[3];

            pos.x = b->x;
            pos.y = b->y;
            pos.z = b->z;
            d[0] = i ? 0x320 : -0x320;
            d[1] = 0;
            d[2] = 0;
            RotateVectorByAngles(&b->f10, d, d);
            pos.x += d[0];
            pos.z += d[2];
            if ((u16)TestProbeAtPosition(&out, (Actor *)c, (const Vec3 *)b, &pos) != 0) {
                d[0] = i ? 0x190 : -0x190;
                d[1] = 0;
                d[2] = 0;
                RotateVectorByAngles(&b->f10, d, d);
                pos.x += d[0];
                pos.z += d[2];
                if ((u16)TestProbeAtPosition(&out, (Actor *)c, (const Vec3 *)b, &pos) != 0) {
                    ReleaseCarriedObject(a, b, c, (int)&pos);
                    return;
                }
            }
        }
    }
    if ((s32)FLD32(obj, 0x124) > 0) {
        SetPlayerH56Minus101(a);
    }
}

// 0x80098650
/* Resets the actor kind record `a->def` for the current character: clears the flag words and the two byte arrays (0x38..0x4D,
 * 0x4E..0x5D), loads the default item lists with AddStatusEffect from the tables D_800CFFA4 / D_800CFFC8 (and the extra lists
 * of the characters 0..2: D_800CFF80 / D_800CFFD8, D_800CFF94 / D_800CFFE0, D_800CFF88 / D_800CFFDC) and sets the byte 0x22 to 6. */
void ResetActorKindRecord(Actor *a)
{
    ActorDef *def = a->def;
    int i;

    def->f28 = 0;
    def->f2C = 0;
    for (i = 0x15; i >= 0; i--) {
        DEF8(def, 0x38 + i) = 0;
    }
    for (i = 0xF; i >= 0; i--) {
        DEF8(def, 0x4E + i) = 0;
    }
    for (i = 0; i < 9; i++) {
        AddStatusEffect(0xA, D_800CFFA4[i * 2], &def->f28, (u8 *)def + 0x38);
    }
    for (i = 0; i < 4; i++) {
        AddStatusEffect(1, D_800CFFC8[i * 2], &def->f2C, (u8 *)def + 0x4E);
    }
    switch (EffectModeBits[0] & 3) {
    case 0:
        for (i = 0; i < 2; i++) {
            AddStatusEffect(0xA, D_800CFF80[i * 2], &def->f28, (u8 *)def + 0x38);
        }
        AddStatusEffect(1, D_800CFFD8[0], &def->f2C, (u8 *)def + 0x4E);
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            AddStatusEffect(0xA, D_800CFF94[i * 2], &def->f28, (u8 *)def + 0x38);
        }
        AddStatusEffect(1, D_800CFFE0[0], &def->f2C, (u8 *)def + 0x4E);
        break;
    case 2:
        for (i = 0; i < 3; i++) {
            AddStatusEffect(0xA, D_800CFF88[i * 2], &def->f28, (u8 *)def + 0x38);
        }
        AddStatusEffect(1, D_800CFFDC[0], &def->f2C, (u8 *)def + 0x4E);
        break;
    default:
        break;
    }
    def->b22 = 6;
}

// 0x800988AC
/* Reacts to the pad command `mode` for the actor `a`: commands 0, 0x1D and 0x1C do nothing; 0x1E (while the actor is not in
 * the states 0x20 / 0x2000) uses a spare life / shield with UsePlayerSpare; any other command, in the states 0x20 / 0x2000
 * and below 0x13, starts the item action AddComboInput(c) (when the f90 timer is zero or CheckEncounterHeight allows). Always returns 0. */
u32 ReactToPadCommand(Actor *a, int mode)
{
    int c = mode;
    s16 m = mode;
    u32 t;

    if (m == 0 || m == 0x1D) {
        return 0;
    }
    if (m < 0x1E) {
        if (m == 0x1C) {
            return 0;
        }
    } else if (m == 0x1E) {
        t = a->f58 & 0x2020;
        if (t == 0x20) {
            return 0;
        }
        if (t == 0x2000) {
            return 0;
        }
        UsePlayerSpare(a, (const s32 *)a);
        return 0;
    }
    t = a->f58 & 0x2020;
    if (t != 0x20 && t != 0x2000) {
        return 0;
    }
    if ((s16)c >= 0x13) {
        return 0;
    }
    if (FLD16(a, 0x90) != 0 && (u16)CheckEncounterHeight() == 0) {
        return 0;
    }
    AddComboInput((s16)c);
    return 0;
}

// 0x800989A0
/* Takes (and clears) the pending command PendingCommand; when it is 0x1E the spare life / shield action UsePlayerSpare runs for
 * the actor / argument it was called with. Returns 1 in that case, otherwise 0. */
u32 TakePendingCommand(Actor *a, const s32 *b)
{
    s16 cmd = PendingCommand;

    PendingCommand = 0;
    if (cmd == 0 || cmd != 0x1E) {
        return 0;
    }
    UsePlayerSpare(a, b);
    return 1;
}

// 0x800989F4
/* Chooses the idle / standing animation of the actor `a` standing on `b`'s tile and starts it (StartActorAnimation): 0x34 with flag 2,
 * 0x52 with flag 0x800000, otherwise 1; (unless the load screen states 0xC / 0xD, animation flag 0x800 or the states 0x20 /
 * 0x2000 apply) one frame in 32 on a tile of the kinds 0x38 / others it plays the animation 9 / 2. */
void StartIdleAnimation(Actor *a, Actor *b)
{
    u32 f58;
    int id = 1;

    ResetComboCounters();
    f58 = a->f58;
    if (f58 & 2) {
        id = 0x34;
    } else if (f58 & 0x800000) {
        id = 0x52;
    } else if (!((u32)(GameState - 0xC) < 2) && !(*a->f68 & 0x800) && (f58 & 0x2020) != 0x20 && (f58 & 0x2020) != 0x2000
               && b->tile != 0 && (GetRandomNumber() & 0x1F) == 0) {
        id = (b->tile[3] == 0x38) ? 9 : 2;
    }
    StartActorAnimation((u8 *)a->f68, id);
}

// 0x80098B18
/* State function of the player slot `slot` (returns 0): follows the ground height (animation flag 8 while above it, flag
 * 2 adds to the fall speed), handles the hurt state 0xF (timer D_800D26B3, back to state 0x11) and the countdown D_800D26B3
 * of the death sequence (sets the game state 7), runs the physics (UpdatePlayerPhysics / PlayerSlideFrame), the camera, the model
 * set-up calls and the status / floor info of the actor. */
int PlayerSlotState(FileSlot *slot)
{
    Actor *a = (Actor *)slot->request;
    u8 *obj5 = *(u8 **)((u8 *)FLDP(a, 0x50) + 0x38);
    int flag4 = a->def->b26 == 0xFE;
    int d = GetMessageTargetHeight(a->tile, a->x, a->z);

    if (a->f58 & 2) {
        a->f1A += 3;
    } else if ((s16)(a->y - d) > 0) {
        *a->f68 |= 8;
    } else {
        *a->f68 &= ~8;
    }
    if (slot->state == 0xF) {
        D_800D26B3 = (u16)flag4 ? 0x3C : 0x80;
        a->f58 &= ~0x100000;
        slot->state = 0x11;
    } else {
        if (*(u16 *)(a->f68 + 1) == 0x1C) {
            *a->f68 |= 0x10;
            *a->f68 &= ~2;
        }
        if (!(u16)flag4) {
            StepActorAnimation((u8 *)a->f68);
            if (!(a->f58 & 2)) {
                UpdatePlayerPhysics((Fsm *)slot, a);
            } else {
                PlayerSlideFrame((Fsm *)slot, a);
            }
        }
        D_800D26B3--;
        if (D_800D26B3 == 0x50) {
            PlayRandomEnemySound();
        }
        if (D_800D26B3 == 0) {
            if ((u32)(GameState - 0xC) < 2) {
                GameStateFlags[0] |= 2;
            } else {
                GameStateFlags[0] |= 0x22;
                GameState = 7;
            }
        }
    }
    PlayerCameraControl(slot, a, a);
    if (!(u16)flag4) {
        u32 s0 = 0;
        struct ModelEntry *m;

        if (a->f58 & 0x10000) {
            s0 = FLD8(a, 0x8A) << 8;
        }
        m = GetModelEntry(6);
        SpawnMovingShapeEffect((struct MocapObj *)a->f68, (s32 *)a, 6, (u16)s0, FLD16(m, 2), 0);
        UpdateCapeSimulation(obj5);
        StartShapeEffect(obj5, (u16)s0);
        UpdatePlayerStatus(a, (Fsm *)slot, (const s32 *)a);
    }
    DrawActorHud(a, slot, a);
    UpdatePlayerHeightInfo(a, (int)slot, a);
    return 0;
}

// 0x80098E14
/* Walks the object list ObjectQueue and returns the first object whose model record has the halfword 0x14 equal to 0x2A or
 * 0x30, or NULL. */
u8 *FindSpecialModelObject(void)
{
    SlotList *l = (SlotList *)ObjectQueue;
    FileSlot *s = l->head;

    l->cur = s;
    while (s != 0) {
        u8 *obj = (u8 *)s->request;
        u32 h = *(u16 *)(*(u8 **)(obj + 0x34) + 0x14);

        if (h == 0x2A || h == 0x30) {
            return obj;
        }
        l = (SlotList *)ObjectQueue;
        if (l->cur != 0) {
            l->cur = l->cur->next;
        }
        s = ((SlotList *)ObjectQueue)->cur;
    }
    return 0;
}

// 0x80098EB4
/* Sets flag 0x800000 of the actor when IsOnSlopeCellKindB reports a non-zero value for it, otherwise clears it. */
void UpdateActorFlag800000(Actor *a)
{
    if ((u16)IsOnSlopeCellKindB(a) != 0) {
        a->f58 |= 0x800000;
    } else {
        a->f58 &= ~0x800000;
    }
}

// 0x80098F08
/* Once: starts the death sequence of the scene's player: DeathSequenceState = 2, the state 0x1E and the animation 0xC with bit 0x80. */
void StartPlayerDeathSequence(void)
{
    if (D_800CFFE4 == 0) {
        MainScene *sc;
        Actor *p;

        D_800CFFE4 = 1;
        DeathSequenceState = 2;
        sc = CurrentScene[0];
        p = (Actor *)sc->field38;
        sc->progress = 0x1E;
        StartActorAnimation((u8 *)p->f68, 0xC);
        *p->f68 |= 0x80;
    }
}

// 0x80098F88
/* Main state function of the player slot `slot` (returns 0). Dispatches on the state number (3..0x20): 3 = set up the player
 * and go to 0x1B, 5..11 / 14 push the state on the state stack (HitReactionHandler; 12 does so and then runs the body), 0x1B = the
 * body (counters, command scripts D_800CFDCC / D_800CFA4C / D_800CFCEC / D_800CF6CC / D_800CF84C chosen by the flags, stick
 * movement ControlPlayerWithStick, animation end handling, physics UpdatePlayerPhysics / PlayerSlideFrame, map cell change), 0x1D = back to 0x1B
 * after the camera is reset, 0x1E / 0x1F / 0x20 = the countdowns of the death sequence (GameState = 7 at the end). Every
 * state except 0x1C then runs the camera PlayerCameraControl, the model update (SpawnMovingShapeEffect, UpdateCapeSimulation, StartShapeEffect) and
 * the status calls (DrawActorHud, UpdatePlayerStatus, UpdatePlayerHeightInfo, TestWeaponSwingHit). */
int PlayerMainState(FileSlot *slot)
{
    Actor *a = (Actor *)slot->request;
    u8 *owner = (u8 *)FLDP(a, 0x50);
    u8 *obj5;
    u32 s4;
    int hidden;
    struct ModelEntry *m;
    int body = 0;

    if (owner == 0) {
        CORE_FAIL(PlayerSourceName, 0x21B5);
    }
    obj5 = *(u8 **)(owner + 0x38);
    if (obj5 == 0) {
        CORE_FAIL(PlayerSourceName, 0x21B8);
    }
    switch (slot->state) {
    case 3:
        SetupPlayer(slot, EffectModeBits[0] & 3);
        a->f58 &= ~0x8000;
        slot->state = 0x1B;
        goto tail_start;
    case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 14:
        HitReactionHandler((Fsm *)slot, a, slot->state);
        break;
    case 12:
        HitReactionHandler((Fsm *)slot, a, slot->state);
        body = 1;
        break;
    case 0x1B:
        body = 1;
        break;
    case 0x1C:
        return 0;
    case 0x1D:
        slot->state = 0x1B;
        CopyParentPlacement(obj5);
        ResetCameraModes((CameraBlock *)CameraObjects[0]);
        break;
    case 0x1E:
        DeathSequenceState--;
        if ((u16)DeathSequenceState == 0) {
            DeathSequenceState = 0x3C;
            slot->state = 0x1F;
            StartPieceScript(a->map, ScriptSlotList, (GetRandomNumber() & 3) | 0x50, 0, 0);
            D_800CFFE6 = 1;
        }
        break;
    case 0x1F:
        if (D_800CFFE6 == 1) {
            int r = GetVehicleMode();

            if (r != 0) {
                PlaceActorRelativeTo(a, (Actor *)r);
                D_800CFFE6 = 0;
            }
        }
        DeathSequenceState--;
        VehicleFall((Vehicle *)a);
        if ((s16)DeathSequenceState == 0) {
            DeathSequenceState = 10;
            slot->state = 0x20;
            D_800CFFE6 = 0;
        }
        break;
    case 0x20:
        DeathSequenceState--;
        if ((u16)DeathSequenceState == 0) {
            GameState = 7;
            D_800CFFE4 = 1;
            GameStateFlags[0] |= 0x22;
        }
        break;
    default:
        break;
    }
    if (body) {
        u16 r;
        u32 f58;
        u32 a3 = 0;
        u32 lim;
        s16 cell;
        u16 *an;

        if ((s16)D_800D26FC > 0) {
            D_800D26FC--;
        }
        if ((s16)PickupDelay > 0) {
            PickupDelay--;
        }
        CountRepeatedMoves();
        if ((s16)a->f92 > 0) {
            a->f92--;
        }
        if (FLD16(a, 0x90) != 0) {
            FLD16(a, 0x90) = FLD16(a, 0x90) - 1;
            if ((s8)FLD8(a, 0x8B) == 0) {
                u8 *o = FindSpecialModelObject();

                if (o != 0) {
                    TurnObjectTowards((int)a, *(s16 *)(o + 0x52), D_800CFF00);
                }
            }
        }
        *a->f68 &= 0xFFFD;
        a->f58 &= 0xE6FF8FBF;
        r = GetScreenFxState();
        if (!(a->f58 & 0x80) && (u16)(r - 1) >= 2) {
            RunComboScript(a, (int)a, (int)slot, (ScriptRec *)D_800CFDCC);
            f58 = a->f58;
            if (!(f58 & 0x40000)) {
                if (f58 & 2) {
                    u16 cmd;

                    RunComboScript(a, (int)a, (int)slot, (ScriptRec *)D_800CFA4C);
                    cmd = PendingCommand;
                    PendingCommand = 0;
                    ReactToPadCommand(a, (s16)cmd);
                } else if (f58 & 0x40) {
                    if (GetVehicleMode() == 0) {
                        RunComboScript(a, (int)a, (int)slot, (ScriptRec *)D_800CFCEC);
                    } else {
                        a->f58 &= ~0x40;
                    }
                } else {
                    u16 cmd = PendingCommand;

                    PendingCommand = 0;
                    if ((u16)ReactToPadCommand(a, (s16)cmd) == 0) {
                        u32 t = a->f58 & 0x2020;

                        if (t == 0x20 || t == 0x2000) {
                            RunComboScript(a, (int)a, (int)slot, (ScriptRec *)D_800CF6CC);
                        } else {
                            RunComboScript(a, (int)a, (int)slot, (ScriptRec *)D_800CF84C);
                        }
                    }
                }
                ControlPlayerWithStick(a, (s16 *)a, (int)slot);
            }
        }
        if (a->f58 & 0x10000) {
            *a->f68 |= 8;
        }
        PickLockOnTarget(a, a);
        if ((u16)GetPlayerFlagWord() == 1 && !(a->f58 & 0x40000)) {
            *a->f68 &= ~8;
            *a->f68 &= ~0x80;
            a->f58 &= ~0x100000;
            StartActorAnimationList((u8 *)a->f68, (const u16 *)D_800CF2E0);
            ClearPlayerFlagWord();
            a->f58 |= 0x40000;
        }
        a3 = StepActorAnimation((u8 *)a->f68);
        if ((u16)a3 != 0) {
            a->f58 &= ~0x40000;
            *a->f68 &= 0xFF7F;
            FLD16(a->f68, 0x11B8) &= 0xF2FF;
            FLD16(a->f68, 0x11B8) &= 0xFD3F;
            a->f58 &= ~0x400000;
        }
        an = a->f68;
        if (*an & 8) {
            u32 id = a->b89;

            if (id != 0xFF && (PadHeldState[7 + id] & PadHeldState[0])) {
                *an &= ~8;
                a->b89 = 0xFF;
            }
        }
        {
            u32 t = a->f58 & 0x8000400;
            s32 v;

            lim = (t == 0x400 || t == 0x8000000) ? 0x300 : 0x200;
            v = *(s32 *)((u8 *)a->f68 + 0x11C8);
            if (v < 0) {
                v = -v;
            }
            if (v < 0) {
                v += 0xFF;
            }
            if (lim < (u32)(v >> 8) || (a->f58 & 0x800000)) {
                u32 idv = *(u16 *)(a->f68 + 1);

                if (idv == 0x31 || idv == 0x27 || idv == 0x1A) {
                    if ((a->f58 & 0x801000) != 0x1000) {
                        a3 = 1;
                    }
                }
            }
        }
        if ((u16)a3 != 0 || (*a->f68 & 0x40)) {
            a->b88 = 0;
            StartIdleAnimation(a, a);
        }
        cell = a->cell;
        RunPlayerCommandQueue((Fsm *)slot, a, a);
        cell = a->cell;
        if (a->f58 & 0x8000) {
            s16 v = (u16)a->f1A + 2 + D_800CFF24;

            a->f1A = v;
            if (v > 0x80) {
                v = 0x80;
            }
            a->f1A = v;
        }
        if (a->f58 & 2) {
            PlayerSlideFrame((Fsm *)slot, a);
        } else {
            if (!(a->f58 & 0x900000)) {
                if (!(a->f58 & 0x200)) {
                    SplitActorPositionAccumulators((u8 *)a->f68, &a->f18);
                } else {
                    s32 w = *(s32 *)((u8 *)a->f68 + 0x10E0);

                    a->f18 = 0;
                    if (w < 0) {
                        w += 0xFF;
                    }
                    a->f1C = w >> 8;
                }
            }
            UpdatePlayerPhysics((Fsm *)slot, a);
        }
        if (a->cell != cell) {
            StartLoadingAroundCell(a->cell, (u32)MapUpdateQueue);
        }
    }
tail_start:
    PlayerCameraControl(slot, a, a);
    if ((a->f58 & 0x2020) == 0x20 || (a->f58 & 0x2020) == 0x2000) {
        PassObjectPositionData(a, (int)a);
    }
    s4 = 0;
    if (a->f58 & 0x10000) {
        s4 = FLD8(a, 0x8A) << 8;
    }
    m = GetModelEntry(6);
    hidden = 0;
    if ((a->f58 & 0x41) || (GameFlags & 2)) {
        hidden = 1;
    }
    SpawnMovingShapeEffect((struct MocapObj *)a->f68, (s32 *)a, 6, (u16)s4, hidden ? 0 : FLD16(m, 2), 0);
    SetOverlay5Byte(ConsumeScriptFlag());
    UpdateCapeSimulation(obj5);
    if (!(u16)hidden) {
        StartShapeEffect(obj5, s4);
    }
    DrawActorHud(a, slot, a);
    UpdatePlayerStatus(a, (Fsm *)slot, (const s32 *)a);
    UpdatePlayerHeightInfo(a, (int)slot, a);
    TestWeaponSwingHit(a, slot, a);
    return 0;
}

// 0x80099968
/* State function of the player slot `slot` while it carries / is held by something (returns 0): states 5..12 and 14 push the
 * state, 0x1D resets the camera and goes to 0x1B, and 0x1B runs the body: counters, the held entry's state 0x20 test (TestDropCarriedObject),
 * the command scripts D_800CFB4C and the kind's script, copying the held object's position to the actor (unless its state is 0x27),
 * the map update and the camera (PlayerCameraControl, or mode 0x4C for state 0x27). Then the status calls and FireTriggerPair (mode 0xC). */
int PlayerInVehicle(FileSlot *slot)
{
    Actor *a = (Actor *)slot->request;
    FileSlot *held = (FileSlot *)a->f4C;
    u8 *hobj = (u8 *)held->request;
    u8 *tile0 = a->tile;
    int idx;

    FLD16(a, 0x54) = 0;
    FLD16(a, 0x56) = 0;
    idx = slot->state - 5;
    if ((u32)idx < 0x19) {
        switch (idx) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 9:
            HitReactionHandler((Fsm *)slot, a, slot->state);
            break;
        case 22: {
            u32 oldf58;
            s16 cell;

            if ((s16)D_800D26FC > 0) {
                D_800D26FC--;
            }
            if ((s16)PickupDelay > 0) {
                PickupDelay--;
            }
            if (held->state == 0x20) {
                TestDropCarriedObject(a, a, slot);
                D_800D29B0 |= 8;
            }
            oldf58 = a->f58;
            a->f58 &= ~0x1040;
            if (!(oldf58 & 0x80)) {
                TakePendingCommand(a, (const s32 *)a);
                RunComboScript(a, (int)a, (int)slot, (ScriptRec *)D_800CFB4C);
                RunComboScript(a, (int)a, (int)slot, (ScriptRec *)*(u32 *)((u8 *)a->def + 0xC));
                if (a->f4C != 0) {
                    SetPlayerH54H56FromStick(a);
                }
            }
            cell = a->cell;
            if (held->state != 0x27 && a->f4C != 0) {
                a->x = FLD32(hobj, 0);
                a->y = FLD32(hobj, 4);
                a->z = FLD32(hobj, 8);
                a->f12 = FLD16(hobj, 0x12);
            }
            LookupActorCell(0, a, D_8008D310);
            RegisterActorInCell2(a, 0xB);
            if (a->cell != cell) {
                StartLoadingAroundCell(a->cell, (u32)MapUpdateQueue);
            }
            if (held->state != 0x27) {
                PlayerCameraControl(slot, a, a);
            } else {
                SetCameraOverrideMode((CameraBlock *)CameraObjects[0], 0x4C);
            }
            break;
        }
        case 24:
            slot->state = 0x1B;
            ResetCameraModes((CameraBlock *)CameraObjects[0]);
            break;
        default:
            break;
        }
    }
    DrawActorHud(a, slot, a);
    UpdatePlayerStatus(a, (Fsm *)slot, (const s32 *)a);
    UpdatePlayerHeightInfo(a, (int)slot, a);
    CountDownActorTimer(a);
    FireTriggerPair(slot, a->f3E, 0xC, tile0, a->tile, a->map);
    return 0;
}

// 0x80099C58
/* Script command: places the player on the map cell given by the command bytes 1 / 2 (cell number << 15 plus the position
 * inside the old cell), clears flag 0x40, empties the object queue, redoes the map lookup and sets the height by the mode byte
 * 3 (0 = the floor, 1 = the ceiling minus 0x200); the scene goes to state 0x1D. Does nothing in the levels 0, 0x10, 0x11. Returns 3. */
u32 Teleport(const u8 *cmd)
{
    u32 lvl = CurrentLevelNumber[0];
    MainScene *sc;
    Actor *a;
    s32 x, z;
    s32 y;

    if (lvl == 0 || (u8)(lvl - 0x10) < 2 || CurrentScene[0] == 0) {
        return 3;
    }
    sc = CurrentScene[0];
    a = (Actor *)sc->field38;
    a->f58 &= ~0x40;
    x = (cmd[1] << 15) + (a->x & 0x7FFF);
    z = (cmd[2] << 15) + (a->z & 0x7FFF);
    a->x = x;
    a->z = z;
    StartLoadingAroundCell((s16)((x >> 15) + ((z >> 15) << 7)), (u32)MapUpdateQueue);
    while (FLD32(MapUpdateQueue, 0xC) != 0) {
        RunSlotList((u32)MapUpdateQueue);
    }
    a->cell = -1;
    LookupActorCell(0, a, D_8008D384);
    RegisterActorInCell2(a, a->f42);
    switch (cmd[3]) {
    case 0:
        y = GetMessageVerticalOffset(a->tile, x, z);
        if ((u16)IsOnSlopeCellKindB(a) != 0) {
            y = ClampFloorHeight(y);
        }
        a->y = y;
        break;
    case 1:
        y = MsgOffset3(a->tile, x, z);
        if ((u16)IsOnSlopeCellKindB(a) != 0) {
            y = ClampFloorHeight(y);
        }
        if (!((u32)0x7FFF < (u32)y)) {
            a->y = y - 0x200;
        }
        break;
    default:
        break;
    }
    sc->progress = 0x1D;
    return 3;
}

// 0x80099E64
/* Script command: runs SetupAllPlayers with the command byte 1. Returns 3. */
u32 ScriptRunPlayerFunction(const u8 *cmd)
{
    SetupAllPlayers(cmd[1]);
    return 3;
}

// 0x80099E88
/* Script command: byte 1 == 1 puts the scene's player into the pushed state (flag 2, bit 2 of MarkedBitSet, h48 = 100, ClearActorFlag20),
 * otherwise clears flag 2 and sets flag 0x800000 (bit 2 cleared); then restarts the animation. Returns 3. */
u32 ScriptPushPlayer(const u8 *cmd)
{
    MainScene *sc = CurrentScene[0];
    Actor *p = (Actor *)sc->field38;

    if (cmd[1] == 1) {
        p->f58 = (p->f58 | 2) & 0xFF6FFDFF;
        MarkedBitSet[0] |= 4;
        FLD16(p, 0x48) = 100;
        ClearActorFlag20(p, (int)p, (int)sc);
    } else {
        p->f58 = (p->f58 & ~2) | 0x800000;
        MarkedBitSet[0] &= ~4;
    }
    StartActorMovement((u8 *)p->f68);
    return 3;
}

// 0x80099F48
/* Steps the actor `b` one half block (0x200) in the direction `dir` (1 = +x, 2 = +z, 3 = -x, others -z), turns it to face that way
 * (angle 0x400 / 0 / 0xC00 / 0x800), redoes the map lookup and puts it on the floor of its new tile. */
void ForceDuct(Actor *a, Actor *b, int dir)
{
    s32 dx = 0;
    s32 dz = 0;
    int ang;

    switch ((s16)dir) {
    case 1:
        dx = 0x200;
        ang = 0x400;
        break;
    case 2:
        dz = 0x200;
        ang = 0;
        break;
    case 3:
        dx = -0x200;
        ang = 0xC00;
        break;
    default:
        dz = -0x200;
        ang = 0x800;
        break;
    }
    b->f12 = ang;
    b->x += dx;
    b->z += dz;
    LookupActorCell(0, b, D_8008D390);
    RegisterActorInCell2(b, a->f42);
    if (b->tile != 0) {
        b->y = GetMessageVerticalOffset(b->tile, b->x, b->z);
    }
}

// 0x8009A034
/* Script command: when flag 1 of the scene's player is clear, sets it, calls SetPlayerWord(0) and steps in the direction of byte 1. Returns 3. */
u32 ScriptStepForward(const u8 *cmd)
{
    Actor *p = (Actor *)CurrentScene[0]->field38;

    if (!(p->f58 & 1)) {
        SetPlayerWord(0);
        p->f58 |= 1;
        ForceDuct(p, p, cmd[1]);
    }
    return 3;
}

// 0x8009A0A8
/* Script command: the inverse of ScriptStepForward (clears flag 1, SetPlayerWord(1), steps). Returns 3. */
u32 ScriptStepBack(const u8 *cmd)
{
    Actor *p = (Actor *)CurrentScene[0]->field38;

    if (p->f58 & 1) {
        SetPlayerWord(1);
        p->f58 &= ~1;
        ForceDuct(p, p, cmd[1]);
    }
    return 3;
}

// 0x8009A120
/* Script command: calls ChangeSpawnKindWithFade with byte 1. Returns 3. */
u32 ScriptChangeSpawnKind(const u8 *cmd)
{
    ChangeSpawnKindWithFade(cmd[1]);
    return 3;
}

// 0x8009A144
/* Script command: sets the scene's state to 0x1C (byte 1 == 0) or 0x1B. Returns 3. */
u32 ScriptSetSceneState(const u8 *cmd)
{
    CurrentScene[0]->progress = cmd[1] == 0 ? 0x1C : 0x1B;
    return 3;
}

// 0x8009A17C
/* Script command: runs PlayerGrabAction for the scene's player. Returns 3. */
u32 ScriptPlayerGrab(const u8 *cmd)
{
    PlayerGrabAction((Actor *)CurrentScene[0]->field38);
    return 3;
}

// 0x8009A1A8
/* Script condition: the scene player's map cell (x = cell % 128, z = cell / 128) equals the command bytes 1 / 2: returns 3, else 2. */
u32 ScriptCheckPlayerCell(const u8 *cmd)
{
    Actor *p = (Actor *)CurrentScene[0]->field38;
    int cell = p->cell;
    int z = cell / 128;
    s16 x = cell - z * 128;

    if (x != cmd[1]) {
        return 2;
    }
    if (z != cmd[2]) {
        return 2;
    }
    return 3;
}

// 0x8009A210
/* Script command: byte 1 >= 0x80 calls the handler ScriptCommandHandlers[byte & 0x7F] (below 0x31) for the scene player; a smaller
 * value (below 0xE) restarts the animation and runs StartComboCommand(byte) once for every step the kind's combo entry has
 * (byte 6 of its 12 byte record), counting ComboRepeatCounter. Returns 3. */
u32 StartPlayerCombo(const u8 *cmd)
{
    s16 v = cmd[1];
    Actor *p = (Actor *)CurrentScene[0]->field38;

    if (v >= 0x80) {
        u32 idx = v & 0x7F;

        if (idx < 0x31) {
            ScriptCommandHandlers[idx](p, (int)p, (int)CurrentScene[0]);
        }
        return 3;
    }
    if (v < 0xE) {
        s16 i = 0;
        u32 n;

        StartActorMovement((u8 *)p->f68);
        n = ((u8 *)*(u32 *)((u8 *)p->def + 0x14))[v * 12 + 6];
        ComboRepeatCounter = 0;
        if (n != 0) {
            do {
                ComboRepeatCounter = ComboRepeatCounter + 1;
                StartComboCommand(v);
                i++;
            } while (i < (int)n);
        }
    }
    return 3;
}

// 0x8009A31C
/* Script condition: byte 7 of the scene player's map tile equals the command byte 1 (3), else 2 (also without a tile). */
u32 ScriptCheckTileByte(const u8 *cmd)
{
    Actor *p = (Actor *)CurrentScene[0]->field38;
    const u8 *t = p->tile;

    if (t == 0) {
        return 2;
    }
    if (t[7] != cmd[1]) {
        return 2;
    }
    return 3;
}

// 0x8009A360
/* Strength of a hit with the packed colour value h4A of the actor (three 5 bit parts weighted by the kind's colour bytes
 * 0x1F / 0x20 / 0x21, summed / 20); with kind flag 0x80 it is 0x28 / 0x32 (energy above zero); with flags 0x60 it is doubled (energy
 * above zero) or raised by half. Returns it as a halfword. */
u16 GetHitStrength(Actor *a)
{
    u32 h = FLD16(a, 0x4A);
    ActorDef *def = a->def;
    int v1;

    v1 = (def->b21 * ((h >> 5) & 0x1F)) / 20 + (def->b1F * ((h >> 10) & 0x1F)) / 20;
    v1 += (def->b20 * (h & 0x1F)) / 20;
    if (def->f30 & 0x80) {
        v1 = 0x28;
        if (a->f8C > 0) {
            v1 = 0x32;
        }
    }
    if (def->f30 & 0x60) {
        if (a->f8C > 0) {
            v1 = (u16)v1 * 2;
        } else {
            v1 = v1 + ((u16)v1 >> 1);
        }
    }
    return v1;
}

// 0x8009A45C
/* Sets the hit-reaction speeds h70 / h72 / h74 of the struck actor (the slot `e`'s object) from the hitter `p` and the
 * hit slot `c`: zero without a hit slot or without energy, a knock-back direction from GetDistance3DExact scaled by the strength `x`
 * (modes 6..10 and 14, with a clamp of x / 10 to 2..5 / 2..8) or the hitter's own speed rotated by the object's angle; the
 * position of the hitter is copied to the object's words 0x78..0x80. A slot with the class 0x900 uses ScaleKnockBack. */
void SetHitReactionSpeeds(Actor *p, FileSlot *e, FileSlot *c, int unused, u16 x, u16 mode)
{
    Actor *obj = (Actor *)e->request;
    ActorDef *def = obj->def;
    u32 idx;

    if (c == 0 || def->b26 == 0) {
        FLD16(obj, 0x70) = 0;
        FLD16(obj, 0x72) = 0;
        FLD16(obj, 0x74) = 0;
        return;
    }
    FLD32(obj, 0x78) = p->x;
    FLD32(obj, 0x7C) = p->y;
    FLD32(obj, 0x80) = p->z;
    if ((c->flags & 0xFF00) == 0x900) {
        ScaleKnockBack(obj);
        return;
    }
    idx = (u16)(mode - 6);
    if (idx < 9) {
        switch (idx) {
        case 5: case 6:
            FLD16(obj, 0x70) = 0;
            FLD16(obj, 0x72) = 0;
            FLD16(obj, 0x74) = 0;
            return;
        case 8: case 0: case 1: case 2: case 3: case 4: {
            Vec3 v;
            int k;

            GetDistance3DExact((const Vec3 *)p, obj, (int)&v);
            NormalizeAndClampVector(&v);
            k = (u16)(x / 10);
            if (idx == 8) {
                k = k + 3;
                if (k < 2) {
                    k = 2;
                }
                if (!(k < 9)) {
                    k = 8;
                }
            } else {
                if (k < 2) {
                    k = 2;
                }
                if (!(k < 6)) {
                    k = 5;
                }
            }
            k = (k * 0x200) / 20;
            FLD16(obj, 0x70) = (-v.x * k) / 4096;
            FLD16(obj, 0x72) = 0;
            FLD16(obj, 0x74) = (-v.z * k) / 4096;
            return;
        }
        default:
            break;
        }
    }
    {
        s16 in[3];
        s16 rot[3];
        s16 out[3];

        in[0] = FLD16(p, 0x18);
        in[1] = 0;
        in[2] = FLD16(p, 0x1C);
        rot[0] = 0;
        rot[1] = 0;
        rot[2] = 0;
        RotateVectorByAngles(rot, in, out);
        FLD16(obj, 0x70) = out[0];
        FLD16(obj, 0x72) = out[1];
        FLD16(obj, 0x74) = out[2];
    }
}

// 0x8009A71C
/* Scales the knock-back speeds h70 / h74 of the actor (after PushActorFromMapEdge) by 24 / 32 until both are below 0xC9. */
void ScaleKnockBack(Actor *a)
{
    s16 *s = (s16 *)((u8 *)a + 0x70);

    PushActorFromMapEdge(s, (const Vec3 *)a);
    while (1) {
        int h0 = s[0];
        int h4 = s[2];

        if ((h0 >= 0 ? h0 : -h0) < 0xC9 && (h4 >= 0 ? h4 : -h4) < 0xC9) {
            break;
        }
        s[0] = (3 * s[0] * 8) / 32;
        s[2] = (3 * s[2] * 8) / 32;
    }
}

// 0x8009A7F0
/* Hit reaction of the actor `a` (its state machine is `slot`): pops the damage and the state to return to off the state
 * stack. In the states 0xF..0x18 it just restores the state; when the actor carries something (flag 4) the carry reacts
 * (ApplyHit); otherwise the damage is halved (shield flag 8: also the animation 0x45 / 0x47 / 0x46 by the character) or
 * quartered (flag 2: 0x44) with a shield animation, taken off the energy def->b26 (not with GameFlags bit 0), plays the hit sound
 * and, when the energy is gone (and the level is not 0x20), starts the death animation and the slot function PlayerSlotState
 * (state 0xF); else it plays the hit animation 0x26 (or the long one for big hits) and returns to the saved state.
 * Returns 1 when it acted. */
u32 HitReactionHandler(Fsm *slot, Actor *a, u32 kind)
{
    ActorDef *def = a->def;
    u32 dmg, saved;
    int hit;
    int id = -1;

    slot->sp--;
    dmg = slot->stack[slot->sp].value;
    slot->sp--;
    saved = slot->stack[slot->sp].value;
    if ((u16)(slot->state - 0xF) < 0xA) {
        slot->state = saved;
        return 0;
    }
    if (a->f58 & 4) {
        ApplyHit((FileSlot *)a->f4C, 0, (u16)dmg, 5);
        slot->state = saved;
        return 1;
    }
    hit = (u16)kind != 0xC;
    if (def->f30 & 8) {
        switch (EffectModeBits[0] & 3) {
        case 0:
            id = 0x45;
            break;
        case 1:
            id = 0x47;
            break;
        case 2:
            id = 0x46;
            break;
        default:
            break;
        }
        dmg = (u16)dmg >> 1;
    } else if (def->f30 & 2) {
        id = 0x44;
        dmg = (u16)dmg >> 2;
    }
    if ((s16)id != -1) {
        CreateEffectEmitter((u8 *)a->f68 + 0x1178, (u16)id);
    } else {
        u32 k = (u16)kind - 6;

        if (k < 5) {
            switch (k) {
            case 0: case 1: case 4:
                PlaySoundWithPitchSpread((const s32 *)a, 0x1E, 0, 0x96);
                break;
            case 2: case 3:
                PlaySoundWithPitchSpread((const s32 *)a, 0x1F, 0, 0x96);
                break;
            default:
                break;
            }
        }
    }
    if (GameFlags & 1) {
        dmg = 0;
    }
    if ((u16)dmg < def->b26) {
        def->b26 = def->b26 - dmg;
    } else {
        def->b26 = 0;
    }
    FLD16(a, 0x46) = 0;
    if (hit) {
        SetCameraField82();
        if (!(a->f58 & 0x80000)) {
            StartScreenFlash(0, 0xA, 0x40, 0x80, 0, 0, 0, 0);
        }
    }
    if ((u16)kind != 0xC) {
        FLD16(a, 0x20) = FLD16(a, 0x70);
        FLD16(a, 0x22) = FLD16(a, 0x72);
        FLD16(a, 0x24) = FLD16(a, 0x74);
    }
    if ((u16)dmg < 0xA) {
        hit = 0;
    }
    if (def->b26 == 0 && CurrentLevelNumber[0] != 0x20) {
        if (!(a->f58 & 2)) {
            StartActorMovement((u8 *)a->f68);
            StartActorAnimation((u8 *)a->f68, 0x1C);
        } else {
            StartActorAnimationAtSpeed((u8 *)a->f68, 0x34, 0x800);
            *a->f68 &= ~2;
        }
        *a->f68 |= 0x10;
        *a->f68 |= 0x80;
        slot->state = 0xF;
        ((FileSlot *)slot)->callback = PlayerSlotState;
        return 1;
    }
    if (a->f58 & 0x80000) {
        a->f58 &= ~0x80000;
    } else if (hit) {
        if ((u16)GetPlayerFlagWord() == 0 && !(*a->f68 & 0x80)) {
            StartActorMovement((u8 *)a->f68);
            if ((u16)dmg < 0x2E) {
                StartActorAnimationAtSpeed((u8 *)a->f68, 0x26, 0x4000);
                *a->f68 |= 0x80;
            } else {
                StartActorAnimationList((u8 *)a->f68, (const u16 *)D_800CF2E0);
                *a->f68 |= 0x80;
                a->f58 |= 0x40000;
            }
        }
    }
    *a->f68 &= 0xF7FF;
    ResetComboCounters();
    slot->state = saved;
    return 1;
}

// 0x8009AC88
/* Loads an actor kind record from a 0x40 byte save block: the colour bytes, counters, flag words and the two byte arrays (src 0x18.., 0x2E..). */
void LoadActorKindRecord(ActorDef *def, const u8 *src)
{
    int i;

    def->b1C = src[0];
    def->b1D = src[1];
    def->b1E = src[2];
    def->b1F = src[3];
    def->b20 = src[4];
    def->b21 = src[5];
    def->b22 = src[8];
    def->b23 = src[9];
    def->b26 = src[6];
    def->f24 = *(const u16 *)(src + 0xA);
    def->b27 = src[7];
    def->f28 = *(const u32 *)(src + 0xC);
    def->f2C = *(const u32 *)(src + 0x10);
    def->f30 = *(const u32 *)(src + 0x14);
    for (i = 0; i < 0x16; i++) {
        DEF8(def, 0x38 + i) = src[0x18 + i];
    }
    for (i = 0; i < 0x10; i++) {
        DEF8(def, 0x4E + i) = src[0x2E + i];
    }
}

// 0x8009AD7C
/* Saves an actor kind record into a 0x40 byte block (the inverse of LoadActorKindRecord). */
void SaveActorKindRecord(const ActorDef *def, u8 *dst)
{
    int i;

    dst[0] = def->b1C;
    dst[1] = def->b1D;
    dst[2] = def->b1E;
    dst[3] = def->b1F;
    dst[4] = def->b20;
    dst[5] = def->b21;
    dst[8] = def->b22;
    dst[9] = def->b23;
    dst[6] = def->b26;
    *(u16 *)(dst + 0xA) = def->f24;
    dst[7] = def->b27;
    *(u32 *)(dst + 0xC) = def->f28;
    *(u32 *)(dst + 0x10) = def->f2C;
    *(u32 *)(dst + 0x14) = def->f30;
    for (i = 0; i < 0x16; i++) {
        dst[0x18 + i] = DEF8(def, 0x38 + i);
    }
    for (i = 0; i < 0x10; i++) {
        dst[0x2E + i] = DEF8(def, 0x4E + i);
    }
}

// 0x8009AE70
/* Loads the three actor kind records 0 / 2 / 1 from the save blocks at base + 4 / 0x44 / 0x84. */
void LoadActorKindRecords(void *base_)
{
    const u8 *base = base_;

    LoadActorKindRecord(&ActorKindTable[0], base + 4);
    LoadActorKindRecord(&ActorKindTable[2], base + 0x44);
    LoadActorKindRecord(&ActorKindTable[1], base + 0x84);
}

// 0x8009AEC8
/* Saves the three actor kind records 0 / 2 / 1 into the save blocks at base + 4 / 0x44 / 0x84. */
void SaveActorKindRecords(u8 *base)
{
    SaveActorKindRecord(&ActorKindTable[0], base + 4);
    SaveActorKindRecord(&ActorKindTable[2], base + 0x44);
    SaveActorKindRecord(&ActorKindTable[1], base + 0x84);
}

// 0x8009AF20
/* Unless flag 0x40000 is set on the scene player, clears its flag 0x8000 and sets PlayerFlagWord = 1. */
void ClearPlayerFlag8000(void)
{
    Actor *p = (Actor *)CurrentScene[0]->field38;

    if (!(p->f58 & 0x40000)) {
        p->f58 &= ~0x8000;
        PlayerFlagWord = 1;
    }
}

// 0x8009AF68
/* Lets the player `a` grab (TryGrabObject with the flag) unless it already carries, sets the carried object's word 0x124
 * from D_80069E82 << 12 and the scene state to 0x1B. */
void PlayerGrabAction(Actor *a)
{
    if (!(a->f58 & 4)) {
        TryGrabObject(a, a, CurrentScene[0], 1);
    }
    FLD32(*(u8 **)((u8 *)a->f4C + 0x38), 0x124) = D_80069E82 << 12;
    CurrentScene[0]->progress = 0x1B;
}

// 0x8009AFD8
/* Returns the flag word PlayerFlagWord. */
u32 GetPlayerFlagWord(void)
{
    return PlayerFlagWord;
}

// 0x8009AFE8
/* Clears the flag word PlayerFlagWord. */
void ClearPlayerFlagWord(void)
{
    PlayerFlagWord = 0;
}

// 0x8009AFF8
/* Returns the word PlayerWord. */
u32 GetPlayerWord(void)
{
    return PlayerWord;
}

// 0x8009B008
/* Sets the word PlayerWord. */
void SetPlayerWord(u32 v)
{
    PlayerWord = v;
}

// 0x8009B018
/* Resets the combo counters ComboStepCounter / ComboRepeatCounter. */
void ResetComboCounters(void)
{
    ComboStepCounter = 0;
    ComboRepeatCounter = 0;
}

// 0x8009B030
/* Lowers the combo step counter ComboStepCounter, or resets the combo when it is below 2. */
void LowerComboStep(void)
{
    if ((s16)ComboStepCounter < 2) {
        ResetComboCounters();
    } else {
        ComboStepCounter = ComboStepCounter - 1;
    }
}

// 0x8009B07C
/* Starts step `mode` of a combo for the animation block `anim`: stores (id, rate) in the table ComboStepList (end mark 0xFFFF after
 * it), remembers the id (AppendComboHistory) and for step 0 starts the animation (flag 0x2000000 cleared; sets animation bit 0x800 when it
 * started, unless the player has flag 0x800000), for later steps sets flag 0x2000000 and hands the table to SetObjectField14. Returns
 * whether the step started. */
u32 StartComboStep(u16 *anim, u32 id, u32 rate, u32 mode)
{
    u16 *tab = ComboStepList;
    Actor *p;
    u32 r;

    id = (u16)id;
    mode = (u16)mode;
    tab[mode * 2] = id;
    tab[mode * 2 + 1] = rate;
    tab[(mode + 1) * 2] = 0xFFFF;
    AppendComboHistory(id);
    p = (Actor *)CurrentScene[0]->field38;
    if (mode == 0) {
        p->f58 &= ~0x2000000;
        r = 0;
        if (anim[4] == 0 && !(anim[0] & 0x800)) {
            r = StartActorAnimationAtSpeed((u8 *)anim, id, (u16)rate);
        }
        if ((u16)r != 0) {
            if (p->f58 & 0x800000) {
                return (u16)r;
            }
            anim[0] |= 0x800;
        }
        return (u16)r;
    }
    p->f58 |= 0x2000000;
    if (mode == 1 && anim[4] == 0) {
        anim[4] = 1;
    }
    SetObjectField14((u8 *)anim, tab);
    return 1;
}

// 0x8009B1DC
/* Appends an id to the ring of the last five combo moves (ComboHistory, position ComboHistoryPosition). */
void AppendComboHistory(u32 id)
{
    ComboHistoryPosition = ComboHistoryPosition + 1;
    if (ComboHistoryPosition == 5) {
        ComboHistoryPosition = 0;
    }
    ComboHistory[ComboHistoryPosition] = id;
}

// 0x8009B224
/* Counts how many of the last moves in the ring ComboHistory (walking backwards from the newest, at most 5) repeat the newest one. */
int CountRepeatedMoves(void)
{
    s8 cur = ComboHistoryPosition;
    int t0 = (s8)ComboHistory[cur];
    s8 a1 = cur;
    s8 cnt = 1;

    for (;;) {
        s8 a2;

        a1 = a1 - 1;
        if (a1 < 0) {
            a1 = 4;
        }
        a2 = a1;
        if (ComboHistory[a2] != t0) {
            return cnt;
        }
        if (a2 == ComboHistoryPosition) {
            return (s8)(cnt + 1);
        }
        cnt = cnt + 1;
    }
}

// 0x8009B2B4
/* Starts the combo step `cmd` of the scene player: unless the level flags stop it, the move record number `cmd` of the kind's
 * combo table (12 bytes: type, minimum b88, ids, ...) is played through StartComboStep (type 1 = animation with rate 0x1800,
 * type 2 = a pair from the table ComboStepTables); when it starts, b88 and h4A get the record's values, flag 0x400000 is set for steps
 * from 4 and the step counter ComboStepCounter grows, otherwise the combo is reset. */
void StartComboCommand(int cmd)
{
    u32 step = (u16)ComboRepeatCounter - 1;
    Actor *p = (Actor *)CurrentScene[0]->field38;
    u32 f58 = p->f58;
    u16 *anim = p->f68;
    u32 started = 0;
    const u8 *rec;
    int idx = (s16)cmd;

    if ((f58 & 0x800000) && !(idx < 2)) {
        return;
    }
    if (f58 & 0x200) {
        *anim &= ~8;
    }
    rec = (const u8 *)*(u32 *)((u8 *)p->def + 0x14) + idx * 12;
    if (rec[1] < p->b88) {
        started = 0;
    } else {
        u32 id = 0, rate = 0;

        if (rec[0] == 1) {
            id = *(const u16 *)(rec + 2);
            rate = 0x1800;
        } else if (rec[0] == 2) {
            const u16 *e = (const u16 *)(ComboStepTables[*(const u16 *)(rec + 2)] + (u16)step * 4);

            id = e[0];
            rate = e[1];
        }
        started = StartComboStep(anim, id, rate, (u16)step);
    }
    if ((u16)started != 0) {
        p->b88 = rec[1];
        FLD16(p, 0x4A) = *(const u16 *)(rec + 4);
        if (!((u16)step < 4)) {
            p->f58 |= 0x400000;
        }
        ComboStepCounter = ComboStepCounter + 1;
    } else {
        ResetComboCounters();
    }
}

// 0x8009B460
/* Adds the move `cmd` to the list of the current combo input ComboInput (at most 9, fatal when it overflows) and looks the list
 * up in the kind's 14 combo records (each: length byte 6, key list at word 8); on a complete match it starts the combo step with
 * StartComboCommand (or resets the combo when its step counter is already 2 or more); without any match the new entry is dropped again. */
void AddComboInput(int cmd)
{
    int i;
    u8 *tbl;

    ComboInput[ComboRepeatCounter] = cmd;
    ComboRepeatCounter = ComboRepeatCounter + 1;
    if (!((s16)ComboRepeatCounter < 0xA)) {
        CORE_FAIL(PlayerSourceName, 0x2B33);
    }
    tbl = (u8 *)*(u32 *)((u8 *)((Actor *)CurrentScene[0]->field38)->def + 0x14);
    for (i = 0; (s16)i < 0xE; i++) {
        const u8 *e = tbl + i * 12;
        s16 cnt = ComboRepeatCounter;
        s16 j = 0;

        if (e[6] < cnt) {
            continue;
        }
        if (cnt > 0) {
            const u8 *src = (const u8 *)*(u32 *)(e + 8);

            do {
                if ((s16)ComboInput[j] != src[j]) {
                    break;
                }
                j++;
            } while (j < cnt);
        }
        if (j == (s16)ComboRepeatCounter) {
            if ((s16)ComboStepCounter < 2) {
                StartComboCommand(i);
            } else {
                ResetComboCounters();
            }
            return;
        }
    }
    ComboRepeatCounter = ComboRepeatCounter - 1;
}
