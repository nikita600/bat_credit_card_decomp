/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-jump-tables -fno-tree-switch-conversion */
/* OVERLAY2.OVL 0x8008FEA4-0x80092770: actor / map helpers of the game overlay (map cell lookup, actor reset, small utilities). */
#include "ovl2.h"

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

/* Stops the move: result block type `t`, the block record that did it, return 1. */
#define MOVE_STOP(t) \
    do { \
        out->h0 = (t); \
        out->f04 = rec; \
        return 1; \
    } while (0)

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
