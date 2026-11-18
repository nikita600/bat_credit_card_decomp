/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion */
/* OVERLAY2.OVL 0x800A73C8-0x800AC7xx: the camera code of the game (camera block CameraBlock of the two camera file slots:
 * set-up from an actor, state functions, collision tests against the map, the camera views) and the level set-up helpers
 * that follow it. */
#include "ovl2.h"

// 0x800A73C8
/* Stores the camera block that the game uses as the current camera (CurrentCameraBlock). */
void SetCurrentCameraBlock(void *a)
{
    CurrentCameraBlock = a;
}

// 0x800A73D8
/* Returns the current camera block (CurrentCameraBlock). */
Actor *GetCameraBlock(void)
{
    return (Actor *)CurrentCameraBlock;
}

// 0x800A73E8
/* Copies the camera block `a` (NULL = the current one) into the render camera: rotations CameraRotation (yaw + 0x800 for the
 * third) and CameraRotation2, the position RenderCameraPosition (plus the shake offsets when 0x82 is set, then PushCameraOutOfWalls) and its
 * 15 bit wrapped copy CameraPosition. */
void CopyCameraToRender(Actor *a)
{
    CameraBlock *c = (CameraBlock *)a;
    s32 *pos;

    if (c == 0) {
        c = (CameraBlock *)GetCameraBlock();
        if (c == 0) {
            return;
        }
    }
    CameraRotation[0] = c->f10;
    CameraRotation[1] = c->f12;
    CameraRotation[2] = (c->f14 + 0x800) & 0xFFF;
    CameraRotation2[0] = c->f3C;
    CameraRotation2[1] = c->f3E;
    CameraRotation2[2] = (c->f40 + *(u16 *)&c->f80) & 0xFFF;
    pos = RenderCameraPosition;
    pos[0] = c->x;
    pos[1] = c->y;
    pos[2] = c->z;
    if (c->f82 != 0) {
        pos[0] = c->x + c->f7A;
        pos[1] = c->y + c->f7C;
        pos[2] = c->z + c->f7E;
        PushCameraOutOfWalls(pos);
    }
    CameraPosition[0] = pos[0] & 0x7FFF;
    CameraPosition[1] = pos[1];
    CameraPosition[2] = pos[2] & 0x7FFF;
}

// 0x800A751C
/* Turns the map position `pos` (cell column, height, cell row) of actor `a` into the 15 bit fixed point position `out`
 * and, when `set` is non-zero, sets the camera rotation of `c` (pitch 0x68 from `pitchStep`, yaw 0x6A from the 5 bit
 * angle `yawStep`). */
void CellPositionToCameraPos(s32 *out, CameraBlock *c, Actor *a, const s32 *pos, u32 yawStep, int pitchStep, u16 set)
{
    s16 h = *(s16 *)((u8 *)a->map + 2);

    out[0] = ((s16)(h - (h / 128) * 128) << 15) + (pos[0] << 7);
    out[1] = pos[1] << 5;
    out[2] = ((h / 128) << 15) + (pos[2] << 7);
    if (set != 0) {
        c->f68 = (((s16)pitchStep << 3) - 0x400) & 0xFFF;
        c->f6A = ((0x30 - (yawStep & 0x1F)) & 0x1F) << 7;
        c->f6C = 0;
    }
}

// 0x800A75D8
/* Debug view of an actor on the map: derives the cell position of actor `a` from its 15 bit position, calls
 * CellPositionToCameraPos to place the camera `c` and copies the new rotation back into the actor; then draws the position text
 * (format D_8008E50C) at (0x40, 0xA0). */
void DebugViewActorOnMap(CameraBlock *c, Actor *a)
{
    s32 pos[3];
    Rect r;
    u32 yaw, pitch;

    yaw = (((s16)a->f12 / 128) + 0x40) & 0x1F;
    pos[0] = (a->x & 0x7FFF) / 128;
    pos[2] = (a->z & 0x7FFF) / 128;
    pos[1] = a->y >> 5;
    pitch = (((s16)c->f6A / 128) + 0x10) & 0x1F;
    CellPositionToCameraPos((s32 *)a, c, a, pos, yaw, pitch, 1);
    a->f10 = c->f68;
    a->f12 = c->f6A;
    a->f14 = c->f6C;
    pos[0] = (pos[0] << 7) - 0x4000;
    pos[2] = (pos[2] << 7) - 0x4000;
    DrawFormattedText(0xFF, 0x40, 0xA0, &r, D_8008E50C, yaw, pos[0], pos[2], pos[1], pitch);
}

// 0x800A7740
/* Sets up the camera block `c` (NULL = the current one) from actor `src`: rotation, second rotation `rot`, map cell
 * pointers and, through RotateVectorByAnglesAdd with the matrix `m`, the target position 0x44. */
void SetupCameraFromActor(CameraBlock *c, Actor *src, const u16 *rot, const void *m)
{
    s32 out[3];

    if (c == 0) {
        c = (CameraBlock *)GetCameraBlock();
        if (c == 0) {
            return;
        }
    }
    c->f10 = src->f10;
    c->f12 = src->f12;
    c->f14 = src->f14;
    c->f3C = rot[0];
    c->f3E = rot[1];
    c->f40 = rot[2];
    c->f2C = (s32)src->map;
    c->f28 = src->cell;
    c->f30 = (s32)src->tile;
    RotateVectorByAnglesAdd(&c->f10, m, src, out);
    c->f44 = out[0];
    c->f48 = out[1];
    c->f4C = out[2];
}

// 0x800A7834
/* Like SetupCameraFromActor, and the camera also jumps to the new target position. */
void SetupCameraFromActorAndJump(CameraBlock *c, Actor *src, const u16 *rot, const void *m)
{
    if (c == 0) {
        c = (CameraBlock *)GetCameraBlock();
        if (c == 0) {
            return;
        }
    }
    SetupCameraFromActor(c, src, rot, m);
    c->x = c->f44;
    c->y = c->f48;
    c->z = c->f4C;
}

// 0x800A78C0
/* Step of a camera axis towards a target: an eighth of the distance `a - b` when it is at most 0x400, else +-0x80. */
int StepCameraAxis(int a, int b)
{
    int d = a - b;
    int ad = d < 0 ? -d : d;
    int sgn;

    if (d == 0) {
        sgn = 0;
    } else if (d > 0) {
        sgn = 1;
    } else {
        sgn = -1;
    }
    if (ad < 0x401) {
        return d / 8;
    }
    return sgn << 7;
}

// 0x800A7918
/* State function of the second camera slot: it follows the target position 0x44 of the camera block with
 * StepCameraAxis steps, and jumps (state 0x1C) when the target is more than 0x2000 away on the x axis. */
int CameraTask(FileSlot *slot)
{
    CameraBlock *c = (CameraBlock *)slot->request;
    u16 st = slot->state;

    if (st == 0x1B) {
        s32 d = c->f44 - c->x;
        int far;

        if (d < 0) {
            far = (c->x - c->f44) > 0x2000;
        } else {
            far = d > 0x2000;
        }
        if (far) {
            slot->state = 0x1C;
        } else {
            int sx = StepCameraAxis(c->f44, c->x);
            int sy = StepCameraAxis(c->f48, c->y);
            int sz = StepCameraAxis(c->f4C, c->z);

            c->x += sx;
            c->z += sz;
            c->y += sy;
        }
        LookupActorCell(0, (Actor *)c, D_8008E548);
        RegisterActorInCell2((Actor *)c, 0);
        return 0;
    }
    if (st == 0x1C) {
        c->f18 = 0;
        c->f1A = 0;
        c->f1C = 0;
        c->x = c->f44;
        c->y = c->f48;
        c->z = c->f4C;
        LookupActorCell(0, (Actor *)c, D_8008E548);
        RegisterActorInCell2((Actor *)c, 0);
        slot->state = 0x1B;
        return 0;
    }
    if (st == 3) {
        slot->state = 0x1B;
    }
    return 0;
}

// 0x800A7A94
/* Walks a ray from the camera position along its yaw (axis steps A and B from the wave table, the number of steps is
 * the length 0x64 divided by the larger of |A|, |B|) and tests each step against the map with CanCameraStayAt; returns 1
 * when the whole ray is free, 0 when a step is blocked. */
u16 WalkCameraRay(CameraBlock *c)
{
    int A = SineTable[c->f6A & 0xFFF] >> 3;
    int B = SineTable[((s16)c->f6A + 0x400) & 0xFFF] >> 3;
    u32 len = c->f64;
    int aA = A < 0 ? -A : A;
    int big, div, cnt, stepy = 0;
    int ok = 1;
    s32 p[3];

    if (B < 0 ? ((-B) < aA) : (B < aA)) {
        big = A;
    } else {
        big = B;
    }
    big = (s16)big;
    div = big < 0 ? -big : big;
    cnt = len / (u32)div;
    if ((s16)cnt != 0) {
        stepy = (c->f48 - c->y) / (s16)cnt;
    }
    p[0] = c->x;
    p[1] = c->y;
    p[2] = c->z;
    if ((s16)cnt != 0) {
        do {
            u16 r = CanCameraStayAt(GetObjectRecordAtPos(p[0], p[2]), (Vec3 *)p);

            cnt--;
            if (r != 0) {
                ok = 0;
                cnt = 0;
            }
            p[0] += (s16)A;
            p[2] += (s16)B;
            p[1] += (s16)stepy;
        } while ((s16)cnt != 0);
    }
    return ok;
}

// 0x800A7C84
/* Number of frames the camera needs to reach its target, by camera mode (CameraBlock 0x86): modes 0, 0x40, 0x42-0x44 and
 * 0x54 give 2 when the view ray WalkCameraRay is free (else 7); 0x45 and 0x52 give 3 or 4 depending on a flag of the
 * player's file; every other mode gives 7. */
s16 GetCameraTransitionFrames(CameraBlock *c)
{
    u16 m = c->f86;

    if (m == 0x45 || m == 0x52) {
        u8 *o = (u8 *)CurrentScene[0]->field38;

        if (FLD32(o, 0x58) & 4) {
            u8 *q = (u8 *)FLD32((u8 *)FLD32(o, 0x4C), 0x38);

            return (FLD16(q, 0x116) & 0x4000) ? 4 : 3;
        }
        return 7;
    }
    if (m == 0 || m == 0x40 || (m >= 0x42 && m <= 0x44) || m == 0x54) {
        return WalkCameraRay(c) ? 7 : 2;
    }
    return 7;
}

// 0x800A7D5C
/* Camera follow step: the speed 0x18.. of `d` moves towards the target 0x44 of `c` (the distance over the frame count
 * of GetCameraTransitionFrames, averaged with the old speed, speeds below 2 are dropped), and the rotation speed 0x6E / 0x70 of `c`
 * is half the angle difference of its rotation 0x68 / 0x6A to the one of `d`. */
void CameraFollowStep(CameraBlock *c, CameraBlock *d)
{
    int v = GetCameraTransitionFrames(c);
    int tx = (c->f44 - (d->x + d->f18)) / v;
    int tz = (c->f4C - (d->z + d->f1C)) / v;
    int ty = (c->f48 - (d->y + d->f1A)) / v;
    int r0, r1;

    d->f18 = (d->f18 + tx) / 2;
    d->f1C = (d->f1C + tz) / 2;
    d->f1A = (d->f1A + ty) / 2;
    if (d->f18 < 2 && d->f18 > -2) {
        d->f18 = 0;
    }
    if (d->f1A < 2 && d->f1A > -2) {
        d->f1A = 0;
    }
    if (d->f1C < 2 && d->f1C > -2) {
        d->f1C = 0;
    }
    r0 = GetAngleDifference((s16)c->f68, (s16)d->f10);
    r1 = GetAngleDifference((s16)c->f6A, (s16)d->f12);
    if (r1 < 2 && r1 > -2) {
        r1 = 0;
    }
    if (r0 < 2 && r0 > -2) {
        r0 = 0;
    }
    c->f6E = -r0 >> 1;
    c->f70 = -r1 >> 1;
}

// 0x800A7FC0
/* State function of the first camera slot (request = CameraBlock): state 3 clears the speeds and rotations, 0x1C copies the
 * target position and rotation, state 0x1B follows the target (UpdateCameraTowardsTarget / CameraFollowStep when 0x34 is set), then
 * the camera is registered with RegisterActorInCell and the shake counter 0x82 is run down (shake offsets 0x7A.. from the wave
 * table, the tilt 0x80 fades by 8 per frame at the last step). */
int PlayerCameraTask(FileSlot *slot)
{
    CameraBlock *c = (CameraBlock *)slot->request;
    u16 st = slot->state;
    u16 n;

    if (st == 0x1B) {
        if (c->f34 != 0) {
            UpdateCameraTowardsTarget(c);
            CameraFollowStep(c, c);
            c->x += c->f18;
            c->y += c->f1A;
            c->z += c->f1C;
            c->f10 = (c->f10 + c->f6E) & 0xFFF;
            c->f12 = (c->f12 + c->f70) & 0xFFF;
        }
        LookupActorCell(0, (Actor *)c, D_8008E58C);
        RegisterActorInCell2((Actor *)c, 0);
        n = c->f82;
        if (n == 0) {
            return 0;
        }
        if (n >= 2) {
            n--;
            c->f82 = n;
            c->f7A = SineTable[(0x1000 - n * 409) & 0xFFF] / 64;
            c->f7E = SineTable[(c->f82 * 409) & 0xFFF] / 64;
            c->f80 = D_800D28B8 - 0x80;
            return 0;
        }
        if (c->f80 != 0) {
            if (c->f80 < 0) {
                c->f80 += 8;
                if (c->f80 > 0) {
                    c->f80 = 0;
                }
            } else {
                c->f80 -= 8;
                if (c->f80 < 0) {
                    c->f80 = 0;
                }
            }
        }
        c->f7A = 0;
        c->f7C = 0;
        c->f7E = 0;
        if (c->f80 == 0) {
            c->f82 = 0;
        }
        return 0;
    }
    if (st == 3) {
        c->f18 = 0;
        c->f1A = 0;
        c->f1C = 0;
        c->f10 = 0;
        c->f12 = 0;
        c->f14 = 0;
        c->f3C = 0;
        c->f3E = 0;
        c->f40 = 0;
        c->f68 = 0;
        c->f6A = 0;
        c->f6C = 0;
        c->f6E = 0;
        c->f70 = 0;
        c->f72 = 0;
        c->f86 = 0;
        c->f84 = 0x100;
        LookupActorCell(0, (Actor *)c, D_8008E554);
    } else if (st == 0x1C) {
        c->f18 = 0;
        c->f1A = 0;
        c->f1C = 0;
        c->f6E = 0;
        c->f70 = 0;
        c->f72 = 0;
        c->x = c->f44;
        c->y = c->f48;
        c->z = c->f4C;
        c->f10 = c->f68;
        c->f12 = c->f6A;
        c->f14 = c->f6C;
        LookupActorCell(0, (Actor *)c, D_8008E570);
    } else {
        return 0;
    }
    RegisterActorInCell2((Actor *)c, 0);
    slot->state = 0x1B;
    return 0;
}

// 0x800A82CC
/* Map block kind at the position `pos` for the block record `rec` (NULL gives 0x40): kinds 0x64-0x83 are replaced by a
 * byte of the table at 0x624 of the map object found at (x, z); other kinds are returned unchanged. */
u8 GetBlockKindAtPosition(const u8 *rec, const Vec3 *pos)
{
    u8 k = 0x40;

    if (rec != 0) {
        MapObj *o;

        k = rec[0];
        if ((u32)(k - 0x64) < 0x20) {
            o = GetMapObjectAtPos(pos->x, pos->z);
            if (o != 0) {
                k = ((u8 *)o)[0x624 + k];
            }
        }
    }
    return k;
}

// 0x800A8330
/* Returns 1 when the camera may stay at `pos` inside the block record `rec` (always for NULL, kind 0xFF and the
 * type 0x20), 0 when the block's height 0x4 * 32 is not above pos->y. */
u16 CanCameraStayAt(const u8 *rec, const Vec3 *pos)
{
    if (rec != 0) {
        if (GetBlockKindAtPosition(rec, pos) != 0xFF) {
            if (rec[3] == 0x20) {
                return 1;
            }
            return (rec[4] * 32 - pos->y) > 0;
        }
    }
    return 1;
}

// 0x800A83B4
/* Moves the camera position `pos` by the speed `v` (halfwords x at 0, z at 4, flags at 6) axis by axis; when the new
 * spot is blocked (CanCameraStayAt) the position is snapped to the 0x200 grid (-0x180 or +0x380 depending on the move
 * direction), a direction flag (0x1000 / 0x100 for x, 1 / 0x10 for z) is set and the speed is turned onto the other
 * axis. Returns 0. */
int MoveCameraBySpeed(s32 *pos, s16 *v)
{
    int t;

    pos[0] += v[0];
    if (CanCameraStayAt(GetObjectRecordAtPos(pos[0], pos[2]), (Vec3 *)pos)) {
        t = pos[0] & -0x200;
        if (v[0] > 0) {
            pos[0] = t - 0x180;
            *(u16 *)&v[3] |= 0x1000;
        } else {
            pos[0] = t + 0x380;
            *(u16 *)&v[3] |= 0x100;
        }
        t = v[2];
        if (t == 0) {
            int a = v[0];

            if (*(u16 *)&v[3] & 0x10) {
                v[2] = a < 0 ? -a : a;
            } else {
                v[2] = a < 0 ? a : -a;
            }
        } else {
            int a = v[0];
            int m = a < 0 ? -a : a;

            v[2] = t > 0 ? t + m : t - m;
        }
        v[0] = 0;
    }
    pos[2] += v[2];
    if (CanCameraStayAt(GetObjectRecordAtPos(pos[0], pos[2]), (Vec3 *)pos)) {
        t = pos[2] & -0x200;
        if (v[2] > 0) {
            pos[2] = t - 0x180;
            *(u16 *)&v[3] |= 1;
        } else {
            pos[2] = t + 0x380;
            *(u16 *)&v[3] |= 0x10;
        }
        t = v[0];
        if (t == 0) {
            int a = v[2];

            if (*(u16 *)&v[3] & 0x1000) {
                v[0] = a < 0 ? a : -a;
            } else {
                v[0] = a < 0 ? -a : a;
            }
        } else {
            int a = v[2];
            int m = a < 0 ? -a : a;

            v[0] = t > 0 ? t + m : t - m;
        }
        v[2] = 0;
    }
    return 0;
}

// 0x800A860C
/* Pushes the camera position `pos` out of walls: tries the two sides (+-0x180) of x and then of z and, where the
 * test point is blocked (CanCameraStayAt), moves the coordinate to the edge of its 0x200 cell. Returns 1 when any side
 * was blocked. (The test vector holds x, z, y in that order, as in the original.) */
int PushCameraOutOfWalls(s32 *pos)
{
    int hit = 0;
    int i;

    for (i = 0; i < 2; i++) {
        int s = i == 0 ? 0x180 : -0x180;
        s32 x = pos[0] + s;
        s32 p[3];

        p[0] = x;
        p[1] = pos[2];
        p[2] = pos[1];
        if (CanCameraStayAt(GetObjectRecordAtPos(x, pos[2]), (Vec3 *)p)) {
            hit = 1;
            if (s > 0) {
                pos[0] = pos[0] - (x & 0x1FF);
            } else {
                pos[0] = pos[0] + (0x200 - (x & 0x1FF));
            }
        }
    }
    for (i = 0; i < 2; i++) {
        int s = i == 0 ? 0x180 : -0x180;
        s32 z = pos[2] + s;
        s32 p[3];

        p[0] = pos[0];
        p[1] = z;
        p[2] = pos[1];
        if (CanCameraStayAt(GetObjectRecordAtPos(pos[0], z), (Vec3 *)p)) {
            hit = 1;
            if (s > 0) {
                pos[2] = pos[2] - (z & 0x1FF);
            } else {
                pos[2] = pos[2] + (0x200 - (z & 0x1FF));
            }
        }
    }
    return hit;
}

// 0x800A877C
/* Fits the camera height pos[1] between the floor and the ceiling of the map block at (pos[0], pos[2]): `lo` is the
 * margin above the floor, `hi` the margin below the ceiling (a block with bit 8 in its byte 2 has no ceiling). When the
 * gap is at most 0x400 the height goes to the middle. */
void FitCameraHeight(s32 *pos, int lo, int hi)
{
    u8 *rec = GetObjectRecordAtPos(pos[0], pos[2]);

    if (rec != 0) {
        int floor = GetMessageVerticalOffset(rec, pos[0], pos[2]);
        int ceil = MsgOffset3(rec, pos[0], pos[2]);

        if (rec[2] & 8) {
            ceil = 0x1FE00;
        }
        if (ceil - floor < 0x401) {
            pos[1] = (floor + ceil) / 2;
        } else if (pos[1] < floor + lo) {
            pos[1] = floor + lo;
        } else if (ceil < pos[1] + hi) {
            pos[1] = ceil - hi;
        }
    }
}

// 0x800A886C
/* Camera mode to use for the actor `a`: when the current mode RequestedCameraMode is not 0x40 it is returned; otherwise the
 * override of the camera block `c` (0x88) is used, or one derived from the player's state (0x45 / 0x56 / 0x52 for
 * the vehicle flag, else the block kind at the actor's position); 0 and 0x100 become 0x40 and 0xFF becomes 0x4C. */
u16 GetCameraModeForActor(Actor *a, CameraBlock *c)
{
    u16 m = RequestedCameraMode;
    u16 r;

    if (m != 0x40) {
        return m;
    }
    r = c->f88;
    if (r == 0) {
        u8 *p = (u8 *)CurrentScene[0]->field38;

        if (FLD32(p, 0x58) & 4) {
            if ((EffectModeBits[0] & 3) == 0) {
                r = (GameFlags & 2) ? 0x56 : 0x45;
            } else {
                r = 0x52;
            }
        } else {
            r = GetBlockKindAtPosition(a->tile, (Vec3 *)a);
        }
    }
    if (r == 0x100 || r == 0) {
        r = 0x40;
    }
    if (r == 0xFF) {
        r = 0x4C;
    }
    return r;
}

// 0x800A895C
/* Places the camera position `pos` at the actor `a`'s x / z turned by the direction vector `dir` (NULL = (0, 0, -0x100))
 * around the actor's yaw, then moves it away step by step with MoveCameraBySpeed (up to `n` steps, stopping at the first
 * block hit) and finally pushes it out of walls (PushCameraOutOfWalls). */
void PlaceCameraBehindActor(Actor *a, s32 *pos, int n, const u16 *dir)
{
    s16 in[3], rot[3], out[4];
    int i;

    if (dir == 0) {
        in[0] = 0;
        in[1] = 0;
        in[2] = -0x100;
    } else {
        in[0] = dir[0];
        in[1] = dir[1];
        in[2] = dir[2];
    }
    rot[0] = 0;
    rot[1] = a->f12;
    rot[2] = 0;
    RotateVectorByAngles(rot, in, out);
    pos[0] = a->x;
    pos[2] = a->z;
    out[3] = 0;
    n = (s16)n;
    if (n > 0) {
        i = 0;
        do {
            if ((u16)MoveCameraBySpeed(pos, out)) {
                break;
            }
            i++;
        } while (i < n);
    }
    PushCameraOutOfWalls(pos);
}

#define WAVE(i) ((int)SineTable[(i) & 0xFFF])

// 0x800A8A4C
/* Works out the wanted camera position `pos` for the camera mode `mode` (0x40 / 0 = behind the player, 0x41-0x58 = the
 * special views: lookout, vehicle, scroll, fixed points, ...; every other mode is a view record of the map block table
 * of the actor's map object, which also sets the camera angles 0x68 / 0x6A of `c`). `a` is the actor to follow, `cur`
 * the camera's current position (used by the modes 0x4C / 0xFF). Most views place the camera with PlaceCameraBehindActor (a
 * ray behind the actor, `dir` is the ray direction) and then fit its height with FitCameraHeight. */
void GetWantedCameraPosition(s32 *pos, Actor *a, const s32 *cur, CameraBlock *c, u16 mode)
{
    u8 *p = (u8 *)CurrentScene[0]->field38;
    u32 fl = FLD32(p, 0x58);
    int h = ((fl & 0x2020) == 0x20 || (fl & 0x2020) == 0x2000) ? 0x514 : 0x3B6;
    u16 d[3];
    s16 in[3], out[3];

    switch (mode) {
    case 0:
    case 0x40:
        pos[1] = a->y + h;
        PlaceCameraBehindActor(a, pos, (fl & 0x2000) ? 5 : 6, 0);
        FitCameraHeight(pos, 0x200, 0x100);
        break;
    case 0x47:
        pos[1] = a->y + 0x338;
        d[0] = 0x40;
        d[1] = 0;
        d[2] = -0xAA;
        PlaceCameraBehindActor(a, pos, 3, d);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x51:
        pos[1] = a->y + ((GameFlags & 0x40) ? 0x200 : 0x400);
        d[0] = 0;
        d[1] = 0;
        d[2] = 0x200;
        PlaceCameraBehindActor(a, pos, 6, d);
        break;
    case 0x45:
    case 0x52:
    case 0x53:
        if (GameFlags & 0x40) {
            pos[1] = a->y + 0x200;
            d[2] = -0x180;
        } else if (mode == 0x52) {
            pos[1] = a->y + 0x400;
            d[2] = -0x100;
        } else {
            pos[1] = a->y + 0x5B8;
            d[2] = -0x180;
        }
        d[0] = 0;
        d[1] = 0;
        if (fl & 4) {
            u8 *r = (u8 *)FLD32((u8 *)FLD32(p, 0x4C), 0x38);

            if (FLD16(r, 0x116) & 0x800) {
                int sp = ((s32)FLD32(r, 0x124) >> 12) << 3;
                int sx = (WAVE(FLD16(r, 0x11C)) * sp) >> 12;
                int sz = (WAVE((s16)FLD16(r, 0x11C) + 0x400) * sp) >> 12;

                a->x += sx;
                a->z += sz;
                PlaceCameraBehindActor(a, pos, 6, d);
                a->x -= sx;
                a->z -= sz;
                FitCameraHeight(pos, 0x200, 0x200);
                break;
            }
        }
        PlaceCameraBehindActor(a, pos, 6, d);
        FitCameraHeight(pos, 0x200, 0x200);
        break;
    case 0x56:
        pos[0] = a->x;
        pos[2] = a->z;
        pos[1] = a->y;
        in[0] = 0;
        in[1] = 0x200;
        in[2] = -0x200;
        RotateVectorByAngles(&a->f10, in, out);
        pos[0] += out[0];
        pos[1] += out[1];
        pos[2] += out[2];
        break;
    case 0x48:
        pos[1] = a->y + 0x538;
        PlaceCameraBehindActor(a, pos, 9, 0);
        FitCameraHeight(pos, 0x200, 0x200);
        break;
    case 0x41:
        pos[1] = a->y + 0x338;
        PlaceCameraBehindActor(a, pos, 2, 0);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x42:
        pos[1] = a->y + 0x5B8;
        PlaceCameraBehindActor(a, pos, 5, 0);
        FitCameraHeight(pos, 0x200, 0x200);
        break;
    case 0x46:
        d[0] = -0x100;
        d[1] = 0;
        d[2] = 0;
        pos[1] = a->y + 0x338;
        PlaceCameraBehindActor(a, pos, 0xA, d);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x57:
        d[0] = 0x100;
        d[1] = 0;
        d[2] = -0x100;
        pos[1] = a->y + 0x338;
        PlaceCameraBehindActor(a, pos, 0xA, d);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x58:
        d[0] = -0x100;
        d[1] = 0;
        d[2] = -0x100;
        pos[1] = a->y + 0x338;
        PlaceCameraBehindActor(a, pos, 0xA, d);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x43:
    case 0x44: {
        u16 old = a->f12;

        if (mode == 0x43) {
            a->f12 = ((u32)(old - 0x401) < 0x7FF) ? 0x800 : 0;
        } else {
            a->f12 = ((u32)(old - 1) < 0x7FF) ? 0x400 : 0xC00;
        }
        pos[1] = a->y + h;
        PlaceCameraBehindActor(a, pos, 6, 0);
        FitCameraHeight(pos, 0x200, 0x100);
        a->f12 = old;
        break;
    }
    case 0x4A:
        pos[1] = a->y + 0x538;
        PlaceCameraBehindActor(a, pos, 4, 0);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x49:
        pos[1] = a->y + 0x338;
        d[0] = 0x80;
        d[1] = 0;
        d[2] = -0x2A;
        PlaceCameraBehindActor(a, pos, 6, d);
        FitCameraHeight(pos, 0, 0x100);
        break;
    case 0x50:
        pos[1] = a->y + 0x400;
        PlaceCameraBehindActor(a, pos, 4, 0);
        FitCameraHeight(pos, 0x200, 0x200);
        break;
    case 0x4D:
        pos[0] = a->x;
        pos[1] = a->y;
        pos[2] = a->z;
        pos[1] = a->y + 0x2D4;
        if (fl & 0x800000) {
            pos[1] = pos[1] + 0xE00 - ClampFloorHeight(0x1000);
        } else if (fl & 2) {
            pos[1] = a->y;
        }
        break;
    case 0x55: {
        u8 *q = (u8 *)FLD32(p, 0x68);
        s32 qx = *(s32 *)(q + 0x1158);
        s32 qz = *(s32 *)(q + 0x1160);
        s32 dx = a->x - qx;
        s32 dz = a->z - qz;
        int near = (dx < 0 ? -dx : dx) < 0xA01;

        if (near) {
            near = (dz < 0 ? -dz : dz) < 0xA01;
        }
        if (near) {
            pos[0] = qx;
            pos[1] = *(s32 *)(q + 0x115C);
            pos[2] = qz;
        } else {
            pos[0] = a->x;
            pos[1] = a->y;
            pos[2] = a->z;
        }
        break;
    }
    case 0x4E:
        pos[0] = a->x;
        pos[1] = a->y;
        pos[2] = a->z;
        pos[1] += 0x100;
        break;
    case 0x4C:
    case 0xFF:
        pos[0] = cur[0];
        pos[1] = cur[1];
        pos[2] = cur[2];
        break;
    case 0x4B: {
        pos[1] = a->y + 0x338;
        if (fl & 0x800000) {
            pos[1] = pos[1] + 0xE00 - ClampFloorHeight(0x1000);
        } else if (fl & 2) {
            pos[1] = a->y + 0x64;
        }
        if (c->f60 & 1) {
            u16 yaw = a->f12;
            s32 v[3];

            v[0] = a->x + (WAVE(yaw) >> 3);
            v[2] = a->z + (WAVE(yaw + 0x400) >> 3);
            v[1] = pos[1];
            if (CanCameraStayAt(GetObjectRecordAtPos(v[0], v[2]), (Vec3 *)v) != 0) {
                v[0] = a->x + (WAVE(yaw + 0x800) >> 3);
                v[2] = a->z + (WAVE(yaw + 0x800 + 0x400) >> 3);
                v[1] = pos[1];
                PushCameraOutOfWalls(v);
                if (CanCameraStayAt(GetObjectRecordAtPos(v[0], v[2]), (Vec3 *)v) == 0) {
                    pos[0] = v[0];
                    pos[2] = v[2];
                    break;
                }
            }
            pos[0] = a->x;
            pos[2] = a->z;
        } else {
            pos[0] = c->f44;
            pos[2] = c->f4C;
            pos[0] += MoveStepX;
            pos[2] += MoveStepZ;
        }
        break;
    }
    case 0x54: {
        u8 *best = 0;
        s32 bx = 0, bz = 0;
        u8 *rec = GetObjectRecordAtPos(a->x, a->z);
        u8 *o = (u8 *)GetMapObjectAtPos(a->x, a->z);

        if (o != 0 && rec != 0 && rec[1] != 0xFF) {
            u8 *tbl = (u8 *)FLD32(o, 0x244);
            u8 *base = tbl + rec[1] * 16;
            s16 hh = *(s16 *)(o + 2);
            s32 q = hh / 128;
            s32 bd = 0x1000;
            s16 i;

            bx = (s16)(hh - q * 128) << 15;
            bz = q << 15;
            for (i = 0; i < 4; i++) {
                u8 idx = base[0xA + i];

                if (idx != 0xFF) {
                    u8 *e = tbl + idx * 16;
                    s32 v[3];
                    int ang, dd;

                    v[0] = *(s32 *)e + bx;
                    v[2] = *(s32 *)(e + 4) + bz;
                    ang = GetDirectionAngleXZ(v, a);
                    dd = GetAngleDifference(ang, (s16)a->f12);
                    if (dd < 0) {
                        dd = -dd;
                    }
                    if ((s16)dd < (s16)bd) {
                        ApproxDistanceXZ(a, v);
                        best = e;
                        bd = dd;
                    }
                }
            }
        }
        if (best == 0) {
            pos[0] = c->f44;
            pos[1] = c->f48;
            pos[2] = c->f4C;
        } else {
            pos[0] = *(s32 *)best + bx;
            pos[2] = *(s32 *)(best + 4) + bz;
            pos[1] = a->y + h;
            FitCameraHeight(pos, 0x200, 0x80);
        }
        break;
    }
    default: {
        u8 *map = (u8 *)a->map;
        u8 *tbl, *e, *rp, *a2;
        u32 bit;
        int hh, k, cnt;

        if (map == 0) {
            break;
        }
        c->f3C = 0;
        c->f3E = 0;
        c->f40 = 0;
        tbl = (u8 *)FLD32(map, 0x258);
        a2 = (u8 *)c->f38;
        e = tbl + mode;
        cnt = e[0x40];
        rp = tbl + 0x80 + e[0] * 6;
        if (a2 == 0) {
            a2 = rp;
        }
        bit = 1 << (7 - (((a->f12 + 0x700) & 0xFFF) >> 9));
        for (k = 0; k < cnt; k++, rp += 6) {
            if (rp[3] & bit) {
                a2 = rp;
            }
        }
        c->f38 = a2;
        hh = *(s16 *)(map + 2);
        pos[0] = ((s16)(hh - (hh / 128) * 128) << 15) + (a2[0] << 7);
        pos[1] = a2[2] << 5;
        pos[2] = ((hh / 128) << 15) + (a2[1] << 7);
        if (!(a2[4] & 0x80)) {
            c->f6A = ((0x30 - (a2[4] & 0x1F)) & 0x1F) << 7;
            c->f6C = 0;
            c->f68 = ((a2[5] - 0x80) << 3) & 0xFFF;
        }
        break;
    }
    }
}

#define WAVE3(i) (SineTable[(i) & 0xFFF] >> 3)

// 0x800A9684
/* Camera offset of the mode `mode` (the mode 0x4C takes the previous mode of the camera block `c`, unless that is
 * 0x4B): starts at the actor `a`'s position and adds a mode specific lift (pos[1]) and a push along the actor's yaw
 * (wave table or the rotation helper RotateVectorByAngles); the modes 0x45 / 0x52 / 0x53 also tilt the camera by the player's
 * speed, 0x46 follows a target object and 0x4B adds the scroll offsets MoveStepX / MoveStepZ. */
void GetCameraModeOffset(s32 *pos, u32 len, Actor *a, void *unused, CameraBlock *c, u16 mode)
{
    s16 rot[3], in[3], out[3];

    pos[0] = a->x;
    pos[1] = a->y;
    pos[2] = a->z;
    if (mode == 0x4C && c->f84 != 0x4B) {
        mode = c->f84;
    }
    switch (mode) {
    case 0:
    case 0x40:
    case 0x43:
    case 0x44:
        pos[1] += 0x28A;
        pos[0] += WAVE3(a->f12);
        pos[2] += WAVE3((s16)a->f12 + 0x400);
        break;
    case 0x41:
        pos[1] += 0x338;
        pos[0] += WAVE3(a->f12);
        pos[2] += WAVE3((s16)a->f12 + 0x400);
        break;
    case 0x42:
        pos[1] += 0x438;
        pos[0] += WAVE3(a->f12);
        pos[2] += WAVE3((s16)a->f12 + 0x400);
        break;
    case 0x50:
        pos[1] += 0x200;
        pos[0] += WAVE3(a->f12);
        pos[2] += WAVE3((s16)a->f12 + 0x400);
        break;
    case 0x47:
        pos[1] += -0xC8;
        in[0] = 0;
        in[1] = 0x200;
        in[2] = 0x1000;
        goto rotate;
    case 0x45:
    case 0x52:
    case 0x53: {
        u8 *p = (u8 *)CurrentScene[0]->field38;

        pos[1] += 0x438;
        if ((FLD32(p, 0x58) & 4) && c->f86 != 0x4C) {
            u8 *r = (u8 *)FLD32((u8 *)FLD32(p, 0x4C), 0x38);
            int sp = (s32)FLD32(r, 0x124) >> 12;
            int lo = (s16)FLD16(r, 0x11A) * sp;

            c->f40 = c->f40 + lo / 510;
        }
        break;
    }
    case 0x51:
        pos[1] += 0x400;
        in[0] = 0;
        in[1] = 0;
        in[2] = -0x1000;
        goto rotate;
    case 0x48:
        pos[1] += 0x338;
        break;
    case 0x4A:
        pos[1] += 0x138;
        break;
    case 0x49:
        pos[1] += 0x238;
        break;
    case 0x4D:
        pos[1] += 0x338;
        in[0] = 0;
        in[1] = 0;
        in[2] = 0x400;
        goto rotate;
    case 0x55:
        pos[1] += 0x270;
        in[0] = 0;
        in[1] = 0;
        in[2] = 0x400;
        goto rotate;
    case 0x56:
        pos[1] += 0x200;
        in[0] = 0;
        in[1] = 0;
        in[2] = 0x400;
        goto rotate;
    case 0x4E:
        pos[1] += 0x100;
        in[0] = 0;
        in[1] = 0;
        in[2] = 0x200;
    rotate:
        RotateVectorByAngles(&a->f10, in, out);
        pos[0] += out[0];
        pos[1] += out[1];
        pos[2] += out[2];
        break;
    case 0x46: {
        u8 *o;

        pos[1] += 0x238;
        o = FindNearestEnemy();
        if (o != 0) {
            s32 *q = (s32 *)FLD32(o, 0x38);
            s16 d0 = (pos[0] - q[0]) / 2;
            s16 d1 = (pos[1] - q[1]) / 2;
            s16 d2 = (pos[2] - q[2]) / 2;

            pos[0] += d0;
            pos[1] += d1;
            pos[2] += d2;
        }
        break;
    }
    case 0x4C:
    case 0xFF:
        pos[1] += 0x238;
        break;
    case 0x4B: {
        u8 *p = (u8 *)CurrentScene[0]->field38;
        u32 fl;

        pos[1] = a->y + 0x338;
        pos[0] += MoveStepX;
        pos[2] += MoveStepZ;
        fl = FLD32(p, 0x58);
        if (fl & 0x800000) {
            pos[1] = pos[1] + 0xE00 - ClampFloorHeight(0x1000);
        } else if (fl & 2) {
            pos[1] = pos[1] - 0x2D4;
        }
        rot[0] = (FLD16(p, 0x34) + a->f10 - 0x800) & 0xFFF;
        rot[1] = 0;
        rot[2] = 0;
        in[0] = 0;
        in[1] = 0;
        in[2] = 0x4000;
        RotateVectorByAngles(rot, in, out);
        in[0] = out[0];
        in[1] = out[1];
        in[2] = out[2];
        rot[0] = 0;
        rot[1] = (FLD16(p, 0x36) + a->f12 - 0x800) & 0xFFF;
        rot[2] = 0;
        RotateVectorByAngles(rot, in, out);
        pos[0] += out[0];
        pos[1] += out[1];
        pos[2] += out[2];
        break;
    }
    default:
        pos[1] += 0x28A;
        break;
    }
}

// 0x800A9D98
/* Sets the camera target actor (0x34) of the first camera block. */
void SetCameraTargetActor(s32 a)
{
    ((CameraBlock *)CameraObjects[0])->f34 = a;
}

// 0x800A9DA8
/* Whether the camera must cut (return 1) instead of gliding when it changes from mode `from` to mode `to`: always for
 * the modes 0x55 / 0x56, for the mode 0x100, for a view record with bit 0x40 in byte 4 and for transitions that involve
 * 0x4B, 0x4D, 0x4E or 0x55 / 0x56; 0 when the modes are equal. */
int ShouldCameraCut(CameraBlock *c, int fromArg, int toArg)
{
    const u8 *rec;
    u16 from = fromArg, to = toArg;
    u16 t = to;

    if ((u16)(to - 0x55) < 2) {
        return 1;
    }
    if (from == 0x100) {
        return 1;
    }
    rec = c->f38;
    if (rec != 0) {
        if (rec[4] & 0x40) {
            return 1;
        }
    }
    if (from == t) {
        return 0;
    }
    if (from == 0x4D || from == 0x4B) {
        return 1;
    }
    if ((u16)(from - 0x55) < 2) {
        return 1;
    }
    if (t == 0x4D || t == 0x4B || t == 0x4E) {
        return 1;
    }
    if ((u16)(to - 0x55) < 2) {
        return 1;
    }
    return 0;
}

// 0x800A9E60
/* Camera update towards the target actor `c->f34`: picks the camera mode (GetCameraModeForActor), asks GetWantedCameraPosition for the
 * wanted position, stores it (and the distance 0x64 to the target) as the new target 0x44, then lets GetCameraModeOffset
 * compute the offset position and, when the view record does not fix the angles, turns the camera to look at the actor
 * (rotation 0x68 / 0x6A). The modes 0x40 / 0x54 cut when the target is close and almost straight ahead. */
void UpdateCameraTowardsTarget(CameraBlock *c)
{
    Actor *t = (Actor *)c->f34;
    s32 pos[3], pos2[3];
    u16 m;
    int s6, cut;

    if (t == 0) {
        return;
    }
    c->f3C = 0;
    c->f3E = 0;
    c->f40 = 0;
    m = GetCameraModeForActor(t, c);
    if ((s16)m != c->f86) {
        c->f84 = c->f86;
        c->f86 = m;
        c->f38 = 0;
        c->f60 |= 1;
    } else {
        c->f60 &= ~1;
        if ((s16)m != 0x4C) {
            c->f84 = m;
        }
    }
    GetWantedCameraPosition(pos, t, (s32 *)c, c, m);
    c->f64 = SquareRoot0((pos[0] - t->x) * (pos[0] - t->x) + (pos[2] - t->z) * (pos[2] - t->z));
    switch ((s16)(m - 0x40)) {
    case 0x00:
    case 0x01:
    case 0x07:
    case 0x0B:
    case 0x0E:
    case 0x10:
    case 0x11:
    case 0x15:
    case 0x16:
        cut = 1;
        break;
    default:
        cut = c->f64 > 0x400;
        break;
    }
    if (cut) {
        c->f44 = pos[0];
        c->f48 = pos[1];
        c->f4C = pos[2];
    }
    s6 = ShouldCameraCut(c, c->f84, m);
    if ((s16)m == 0x40 || (s16)m == 0x54) {
        s16 a1 = GetDirectionAngleXZ(c, pos);
        s16 a2 = GetDirectionAngleXZ(c, t);

        if ((s16)GetAngleDifference(a1, a2) < 0) {
            if (-(s16)GetAngleDifference(a1, a2) < 0x100) {
                goto near;
            }
        } else if ((s16)GetAngleDifference(a1, a2) < 0x100) {
        near:
            if ((u32)(ApproxDistanceXZ((u8 *)t, (u8 *)c) + 0x100) < c->f64) {
                s6 = 1;
            }
        }
    }
    if ((u16)s6 != 0) {
        if (c->f60 & 2) {
            c->x = c->f54;
            c->y = c->f58;
            c->z = c->f5C;
            c->f44 = c->f54;
            c->f48 = c->f58;
            c->f4C = c->f5C;
            c->f60 &= ~2;
        } else {
            c->x = pos[0];
            c->y = pos[1];
            c->z = pos[2];
            c->f44 = pos[0];
            c->f48 = pos[1];
            c->f4C = pos[2];
        }
    }
    GetCameraModeOffset(pos2, c->f64, t, c, c, m);
    if (!(c->f38 != 0 && !(c->f38[4] & 0x80))) {
        s32 v[3];

        v[2] = GetDistanceXZ(c, pos2);
        v[0] = c->y - pos2[1];
        c->f6A = GetDirectionAngleXZ(c, pos2) & 0xFFF;
        c->f68 = GetDirectionAngleXZ(ZeroVector, v) & 0xFFF;
        c->f6C = 0;
    }
    if ((u16)s6 != 0) {
        c->f10 = c->f68;
        c->f12 = c->f6A;
        c->f14 = c->f6C;
    }
}

// 0x800AA250
/* Records a new override mode `mode` in the camera block `c` (only while the global camera mode RequestedCameraMode is 0x40):
 * entering 0x4B saves the target position into 0x54.., leaving it with a non-zero saved x / z sets flag 2. */
void SetCameraOverrideMode(CameraBlock *c, int modeArg)
{
    u16 mode = modeArg;

    if (RequestedCameraMode != 0x40) {
        return;
    }
    if (mode == 0x4B) {
        if (c->f88 != 0x4B) {
            c->f54 = c->f44;
            c->f58 = c->f48;
            c->f5C = c->f4C;
        }
    } else if (c->f88 == 0x4B) {
        if (c->f54 != 0 || c->f5C != 0) {
            c->f60 |= 2;
        }
    }
    c->f88 = mode;
}

// 0x800AA2EC
/* Resets the camera modes 0x84 / 0x86 to 0x100 and the override 0x88 to 0 (NULL is ignored). */
void ResetCameraModes(CameraBlock *c)
{
    if (c != 0) {
        c->f86 = 0x100;
        c->f84 = 0x100;
        c->f88 = 0;
    }
}

// 0x800AA308
/* Event handler: stores the value rec[2] into the byte table of the map object behind `obj` at 0x624 + rec[1] (index
 * below 0x84); always returns 3. */
int HandleSetMapObjectByteEvent(const u8 *rec, void *obj)
{
    u32 k = rec[1];

    if (k < 0x84) {
        u8 *t = (u8 *)FLD32((u8 *)FLD32(obj, 0x38), 0x10);

        if (t != 0) {
            t[0x624 + k] = rec[2];
        }
    }
    return 3;
}

// 0x800AA348
/* Yaw of the current camera as a speed: the angle (0x3C of the camera block, or 0x10 when 0x34 is set), wrapped to
 * -0x800..0x800, times 4 / 10. */
s16 GetCameraYawSpeed(void)
{
    CameraBlock *c = (CameraBlock *)GetCameraBlock();
    u16 v;

    if (c->f34 == 0) {
        v = c->f3C;
    } else {
        v = c->f10;
    }
    if ((s16)v > 0x800) {
        v -= 0x1000;
    }
    return ((s16)v * 4) / 10;
}

// 0x800AA3D0
/* Marks a block of map cells: `rows` rows of `cnt` 8 byte entries (row stride 0x200); each entry gets bit 8 and the
 * byte val at +5 when `flag` is set, else bit 4 and val at +4. */
void MarkMapCellBlock(int val, u8 *base, int cnt, int rows, int flag)
{
    u16 r, i;
    u8 *p;
    u8 n = cnt, nr = rows;

    for (r = 0; r < nr; r++) {
        p = base + 4;
        for (i = 0; i < n; i++) {
            if ((u16)flag != 0) {
                p[-2] |= 8;
                p[1] = val;
            } else {
                p[-2] |= 4;
                p[0] = val;
            }
            p += 8;
        }
        base += 0x200;
    }
}

// 0x800AA468
/* Floor height of the block record `rec` at the map position (x, z): rec[4] * 32, or, when bit 4 of rec[2] is set,
 * the height of the platform object rec[4] of the map object (0 when there is none). */
int GetBlockFloorHeight(const u8 *rec, int x, int z)
{
    if (!(rec[2] & 4)) {
        return rec[4] << 5;
    } else {
        u8 k = rec[4];
        u8 *o = (u8 *)GetMapObjectAtPos(x, z);
        u8 *e;

        if (o == 0) {
            return 0;
        }
        e = (u8 *)FLD32((u8 *)FLD32(o, 0x250) + k * 20, 0);
        if (e == 0) {
            return 0;
        }
        return *(s32 *)((u8 *)FLD32(e, 0x38) + 4);
    }
}

// 0x800AA4FC
/* Ceiling height of the block record `rec` at (x, z): rec[5] * 32 (0 = none = 0x8000), or, when bit 8 of rec[2] is set,
 * the height of the platform object rec[5] of the map object (0x8000 when there is none). */
int GetBlockCeilingHeight(const u8 *rec, int x, int z)
{
    if (!(rec[2] & 8)) {
        if (rec[5] == 0) {
            return 0x8000;
        }
        return rec[5] << 5;
    } else {
        u8 k = rec[5];
        u8 *o = (u8 *)GetMapObjectAtPos(x, z);
        u8 *e;

        if (o == 0) {
            return 0x8000;
        }
        e = (u8 *)FLD32((u8 *)FLD32(o, 0x250) + k * 20, 0);
        if (e == 0) {
            return 0x8000;
        }
        return *(s32 *)((u8 *)FLD32(e, 0x38) + 4);
    }
}

// 0x800AA59C
/* State function of a lift / moving platform (request = platform object, 0x34 = its definition): plays its start and
 * end animations (model entry 0x11 + 0x160), moves its height 0x4 by the speed 0x1A towards the target 0x40, carries the
 * player along while he stands on it (definition flag 0x40) and hands over to ApplyHit at the end (flag 1). */
int PlatformState(FileSlot *slot)
{
    u8 *o = (u8 *)slot->request;
    u8 *def = (u8 *)FLD32(o, 0x34);
    u8 *pl = (u8 *)CurrentScene[0]->field38;
    u16 st;
    int anim = 0x100;
    int carry = 0;
    int a1;

    if (def[0x11] != 0xFF) {
        u8 *e = (u8 *)GetModelEntry(def[0x11] + 0x160);
        u32 v = (e[0] >> 2) & 0xF;

        if (v != 0) {
            anim = (v - 1) * 3 + 0x5E;
        }
    }
    st = slot->state;
    if (st == 3) {
        ClearSoundSlot(o + 0x3E);
        slot->state = 0x1B;
        goto finish;
    }
    if (st == 0x1B) {
        goto idle;
    }
    if (st == 0x1C) {
        goto run;
    }
    if (st == 0x1D) {
        if ((u16)anim != 0x100) {
            PlaySoundAtPosition((s32 *)o, (u16)anim);
            PlaySoundAtSource((s32 *)o, (s16)(anim + 1), o + 0x3E, 0);
        }
        slot->state = 0x1C;
        goto run;
    }
idle:
    if (FLD32(o, 4) != FLD32(o, 0x40)) {
        slot->state = 0x1D;
    }
    goto finish;
run:
    if (def[0xF] & 0x40) {
        s32 d = FLD32(pl, 4) - FLD32(o, 4);

        if (d < 0) {
            d = -d;
        }
        if (d < 0x28) {
            carry = 1;
        }
    }
    {
        s32 y = (s32)FLD32(o, 4);
        s32 tgt = (s32)FLD32(o, 0x40);
        int s0 = y == tgt ? 0 : (y - tgt > 0 ? 1 : -1);
        int s1;

        FLD32(o, 4) = y + (s16)FLD16(o, 0x1A);
        if (carry) {
            FLD32(pl, 4) = FLD32(o, 4);
        }
        y = (s32)FLD32(o, 4);
        s1 = y == tgt ? 0 : (y - tgt > 0 ? 1 : -1);
        if (s0 != s1) {
            if ((u16)anim != 0x100) {
                StopSourceSoundInSlot((s32 *)o, -1, o + 0x3E);
                PlaySoundAtPosition((s32 *)o, (u16)(anim + 2));
            }
            slot->state = 0x1B;
            FLD16(o, 0x1A) = 0;
            FLD32(o, 4) = FLD32(o, 0x40);
            if (carry) {
                FLD32(pl, 4) = FLD32(o, 4);
            }
        }
    }
    if (def[0xF] & 1) {
        ApplyHit((FileSlot *)CurrentScene[0], slot, def[0xE], 0xC);
    }
finish:
    a1 = def[0x11];
    if (a1 != 0xFF) {
        StartModelEffect(o, a1 + 0x160, 0);
    }
    def[0xF] &= 0xBE;
    return 0;
}

// 0x800AA86C
/* Lifts a platform that the actor `a` stands under: when the block under the actor refers to a moving platform
 * object (kind byte 5 / 4) whose state is 0x1C..0x1D and which moves up (speed 0x1A negative), the platform's target
 * height 0x40 is set above the actor (+0x280 / +0x480, or by the ceiling-side rules) and its flags are marked (1 or 0x40
 * in byte 0xF of the table entry). `p` is the player's file (flags 0x58). */
void LiftPlatformUnderActor(void *p, Actor *a)
{
    u8 *t = a->tile;
    u8 *ent, *e, *def;
    u32 k;
    s32 limit;
    u16 st;

    if (t == 0) {
        return;
    }
    if (t[2] & 8) {
        k = t[5];
    } else if (t[2] & 4) {
        k = t[4];
    } else {
        return;
    }
    ent = (u8 *)FLD32(a->map, 0x250) + k * 20;
    e = (u8 *)FLD32(ent, 0);
    if (e == 0) {
        return;
    }
    def = (u8 *)FLD32(e, 0x38);
    limit = a->y + ((FLD32(p, 0x58) & 3) ? 0x280 : 0x480);
    st = FLD16(e, 0x32);
    if (st >= 0x1E || st < 0x1C) {
        return;
    }
    if ((s16)FLD16(def, 0x1A) >= 0) {
        return;
    }
    if (a->tile[2] & 8) {
        if (FLD32(def, 4) >= limit) {
            return;
        }
        limit += 0x32;
        FLD32(def, 0x40) = limit;
        if (FLD32(def, 4) < limit) {
            s16 s = FLD16(def, 0x1A);

            if (s < 0) {
                s = -s;
            }
            FLD16(def, 0x1A) = s;
        }
        ent[0xF] |= 1;
    } else {
        ent[0xF] |= 0x40;
    }
}

/* The level object `L` that a platform handler reaches through its file slot: slot->request (0x38) -> 0x10. */
#define PLAT_LEVEL(obj) ((u8 *)FLD32((u8 *)FLD32((obj), 0x38), 0x10))
/* Number of platform entries of the level object (halfword 0x60 of the block behind 0x228 -> 4). */
#define PLAT_COUNT(L) FLD16((u8 *)FLD32((u8 *)FLD32((L), 0x228), 4), 0x60)
#define PLAT_ENT(L, k) ((u8 *)FLD32((L), 0x250) + (k) * 20)

// 0x800AA9A8
/* Creates the moving platform number `idx` of the level object `L` (an entry of the 20 byte platform table at 0x250): a
 * file slot with the state function PlatformState and its request block, placed at the entry's start position, with its
 * map block record looked up and the cells it covers marked by MarkMapCellBlock. Returns the new slot or NULL (no such
 * entry, no free slot, no block under the platform). */
FileSlot *CreateLift(u8 *L, int idx)
{
    u16 id = idx;
    u8 *ent;
    FileSlot *slot;
    u8 *o;
    int hh;
    u8 *rec;

    if (!(id < PLAT_COUNT(L))) {
        return 0;
    }
    ent = PLAT_ENT(L, id);
    slot = AllocFileSlot((FileCb)PlatformState, -1);
    if (slot == 0) {
        return slot;
    }
    o = (u8 *)slot->request;
    FLD32(o, 0x34) = (u32)ent;
    FLD32(ent, 0) = (u32)slot;
    slot->flags = idx | 0x700;
    FLD32(o, 0x2C) = (u32)L;
    FLD16(o, 0x2A) = FLD16(L, 2);
    FLD16(o, 0x28) = FLD16(L, 2);
    hh = (s16)FLD16(L, 2);
    FLD32(o, 0) = ((s16)(hh - (hh / 128) * 128) << 15) + FLD16(ent, 4);
    FLD32(o, 8) = ((hh / 128) << 15) + FLD16(ent, 6);
    FLD32(o, 4) = ent[0x13] << 5;
    FLD16(o, 0x18) = 0;
    FLD16(o, 0x1A) = 0;
    FLD16(o, 0x1C) = 0;
    FLD32(o, 0x40) = FLD32(o, 4);
    LookupActorCell(0, (Actor *)o, D_8008EA44);
    RegisterActorInCell2((Actor *)o, 0);
    FLD16(o, 0x20) = 0;
    FLD16(o, 0x22) = 0;
    FLD16(o, 0x24) = 0;
    FLD16(o, 0x10) = 0;
    FLD16(o, 0x12) = 0;
    FLD16(o, 0x14) = 0;
    rec = GetObjectRecordAtPos(FLD32(o, 0) - (ent[0xC] << 8), FLD32(o, 8) - (ent[0xD] << 8));
    FLDP(o, 0x38) = rec;
    if (rec == 0) {
        ReleaseFileSlot(slot);
        return 0;
    }
    if (ent[0x11] != 0xFF) {
        SetupModelPlacement(ent[0x11] + 0x160, o);
    }
    MarkMapCellBlock(id, (u8 *)FLDP(o, 0x38), ent[0xC], ent[0xD], (ent[0xF] >> 5) & 1);
    return slot;
}

// 0x800AABA4
/* Creates all platforms of the level object `L` (from the last entry down to 0) and puts each new slot into the game
 * slot list GameSlotList. */
void CreatePlatforms(u8 *L)
{
    u16 n = PLAT_COUNT(L);

    if (n != 0) {
        do {
            u16 k = n - 1;
            FileSlot *s = CreateLift(L, k);

            if (s != 0) {
                InsertSlotAtFront(GameSlotList, s);
            }
            n = k;
        } while (n != 0);
    }
}

// 0x800AAC24
/* Event handler: adds rec[2] to the counter byte 0x10 of platform entry rec[1] of the level object (the entry must
 * exist); returns 3. */
int HandleAddPlatformCounterEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *e = PLAT_ENT(L, k);

        e[0x10] += rec[2];
    }
    return 3;
}

// 0x800AAC88
/* Event handler: subtracts rec[2] from the counter byte 0x10 of platform entry rec[1]; returns 3. */
int HandleSubPlatformCounterEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *e = PLAT_ENT(L, k);

        e[0x10] -= rec[2];
    }
    return 3;
}

// 0x800AACEC
/* Event handler: sets the counter byte 0x10 of platform entry rec[1] to rec[2]; returns 3. */
int HandleSetPlatformCounterEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *e = PLAT_ENT(L, k);

        e[0x10] = rec[2];
    }
    return 3;
}

// 0x800AAD44
/* Event condition: 3 (true) when the counter byte 0x10 of platform entry rec[1] is at least 0x80, else 2 (also when
 * the entry does not exist). */
int CheckPlatformCounterEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *e = PLAT_ENT(L, k);

        if (e[0x10] >= 0x80) {
            return 3;
        }
    }
    return 2;
}

// 0x800AADAC
/* Event condition on platform entry rec[1]: 3 when the entry does not exist or its platform is in state 0x1B (at
 * rest), 2 when it has no platform yet, else 1. */
int CheckPlatformAtRestEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *p = (u8 *)FLD32(PLAT_ENT(L, k), 0);

        if (p == 0) {
            return 2;
        }
        if (FLD16(p, 0x32) == 0x1B) {
            return 3;
        }
        return 1;
    }
    return 3;
}

// 0x800AAE2C
/* Starts a platform move to its target height 0x40 (definition `def`): sets the speed 0x1A to the table speed
 * PlatformSpeeds[kind - 1] (kind 0 uses the entry's own speed byte 0x12; kind 0xFF jumps to the target at once) with the
 * direction of the move; returns the speed (0 when already there). */
int StartPlatformMove(int kind, const u8 *ent, FileSlot *plat, u8 *def)
{
    s32 y = (s32)FLD32(def, 4);
    s32 tgt = (s32)FLD32(def, 0x40);
    int dir, idx;
    u8 k;

    FLD16(def, 0x1A) = 0;
    if (y == tgt) {
        return (s16)FLD16(def, 0x1A);
    }
    dir = tgt < y ? -1 : 1;
    k = kind;
    if (k == 0) {
        idx = ent[0x12];
    } else if (k == 0xFF) {
        FLD32(def, 4) = tgt;
        return (s16)FLD16(def, 0x1A);
    } else {
        idx = (k - 1) & 0xF;
    }
    FLD16(def, 0x1A) = dir * PlatformSpeeds[idx];
    return (s16)FLD16(def, 0x1A);
}

// 0x800AAEB4
/* Event action on platform entry rec[1]: rec[2] chooses the target (0 = lower position 0x8, 1 = upper position 0xA,
 * 0xFF = toggle between them), rec[3] the speed kind; a moving platform is switched to the move state 0x1D. Returns
 * 3. */
int HandleMovePlatformEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *ent = PLAT_ENT(L, k);
        u8 *p = (u8 *)FLD32(ent, 0);

        if (p != 0) {
            u8 sub = rec[2];
            u8 *def = (u8 *)FLD32(p, 0x38);
            int v = 0;

            if (sub == 1) {
                FLD32(def, 0x40) = FLD16(ent, 0xA);
                v = StartPlatformMove(rec[3], ent, (FileSlot *)p, def);
            } else if (sub == 0) {
                FLD32(def, 0x40) = FLD16(ent, 8);
                v = StartPlatformMove(rec[3], ent, (FileSlot *)p, def);
            } else if (sub == 0xFF) {
                u32 a = FLD16(ent, 0xA);

                if (FLD32(def, 0x40) != a) {
                    FLD32(def, 0x40) = a;
                } else {
                    FLD32(def, 0x40) = FLD16(ent, 8);
                }
                v = StartPlatformMove(rec[3], ent, (FileSlot *)p, def);
            }
            if (v != 0) {
                FLD16(p, 0x32) = 0x1D;
            }
        }
    }
    return 3;
}

// 0x800AAFB8
/* Event action on platform entry rec[1]: sets the target height 0x40 to the point rec[2] / 256 of the way between the
 * lower (0x8) and upper (0xA) position and starts the move (speed kind rec[3]). Returns 3. */
int HandleMovePlatformFractionEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *ent = PLAT_ENT(L, k);
        u8 *p = (u8 *)FLD32(ent, 0);

        if (p != 0) {
            int t = (int)(FLD16(ent, 0xA) - FLD16(ent, 8)) * rec[2];
            u8 *def = (u8 *)FLD32(p, 0x38);

            FLD32(def, 0x40) = t / 256;
            FLD32(def, 0x40) = (t / 256) + FLD16(ent, 8);
            if (StartPlatformMove(rec[3], ent, (FileSlot *)p, def) != 0) {
                FLD16(p, 0x32) = 0x1D;
            }
        }
    }
    return 3;
}

// 0x800AB088
/* Event action: stores the model number rec[2] in byte 0x11 of platform entry rec[1] and, unless it is 0xFF and the
 * platform exists, starts that model's animation on it (SetupModelPlacement). Returns 3. */
int HandleSetPlatformModelEvent(const u8 *rec, void *obj)
{
    u8 *L = PLAT_LEVEL(obj);
    u32 k = rec[1];

    if (k < PLAT_COUNT(L)) {
        u8 *ent = PLAT_ENT(L, k);
        u8 v = rec[2];

        ent[0x11] = v;
        if (v != 0xFF) {
            u8 *p = (u8 *)FLD32(ent, 0);

            if (p != 0) {
                SetupModelPlacement(v + 0x160, (u8 *)FLD32(p, 0x38));
            }
        }
    }
    return 3;
}

// 0x800AB118
/* Copies the five saved words of a save block `a` (0x12C8.. 0x12D4) into the globals SavedStartPositionX.. . */
void LoadStartPositionFromSave(void *a)
{
    SavedStartPositionX = FLD32(a, 0x12C8);
    SavedStartPositionY = FLD32(a, 0x12CC);
    SavedStartPositionZ = FLD32(a, 0x12D0);
    SavedStartYaw = FLD16(a, 0x12D4);
}

// 0x800AB150
/* The reverse of LoadStartPositionFromSave: stores the globals SavedStartPositionX.. into the save block `a`. */
void StoreStartPositionToSave(void *a)
{
    FLD32(a, 0x12C8) = SavedStartPositionX;
    FLD32(a, 0x12CC) = SavedStartPositionY;
    FLD16(a, 0x12D4) = SavedStartYaw;
    FLD32(a, 0x12D0) = SavedStartPositionZ;
}

// 0x800AB18C
/* Moves the 16 bit value `a` towards `b` by at most `step` and returns the result (halfword). */
int MoveValueTowards(int a, int b, int step)
{
    int v;
    int stop;

    if ((s16)b < (s16)a) {
        v = a - step;
        stop = (s16)v < (s16)b;
    } else {
        v = a + step;
        stop = (s16)b < (s16)v;
    }
    if (stop) {
        v = b;
    }
    return (s16)v;
}

// 0x800AB1EC
/* Moves `a` down towards `b` by `step` (never below `b`); a value that is not above `b` is returned unchanged. */
int MoveValueDownTowards(int a, int b, int step)
{
    if (b < a) {
        a = a - step;
        if (a < b) {
            a = b;
        }
    }
    return a;
}

// 0x800AB214
/* Fills the globals that describe where the player is relative to the actor `a`: distance PlayerDistance, angle PlayerAngle
 * and its difference to the actor's yaw PlayerAngleDifference, and the direction codes of these angles (PlayerAngleDirection / 1 / 2). */
void UpdatePlayerRelativeInfo(Actor *a)
{
    u8 *p = (u8 *)CurrentScene[0]->field38;

    PlayerDistance = ApproxDistanceXZ(a, p);
    PlayerAngle = GetDirectionAngleXZ(a, p);
    PlayerAngleDifference = GetAngleDifference(PlayerAngle, (s16)a->f12);
    PlayerAngleDirection = AngleToDirectionNumber(PlayerAngle);
    ObjectYawDirection = AngleToDirectionNumber((s16)FLD16(p, 0x12));
    ActorYawDirection = AngleToDirectionNumber((s16)a->f12);
}

// 0x800AB2C8
/* Picks a random result 6 + i for the table row `row` of CumulativeChanceRows (7 byte cumulative chances per row, in percent): the
 * first column whose limit is at least a random number in 0..99. */
int PickRandomResultByRow(int row)
{
    u32 r = (u16)GetRandomNumber() % 100;
    const u8 *t = &CumulativeChanceRows[(row & 0xFF) * 14];
    u8 i = 0;

    if (t[0] < r) {
        i = 1;
        while (t[i] < r) {
            i++;
        }
    }
    return (u8)(i + 6);
}

// 0x800AB384
/* Halfword at 0 of the 32 byte record D_800D2B44[obj[0xDD]]. */
s16 GetObjectRecordHalfword(u8 *obj)
{
    return *(s16 *)((u8 *)D_800D2B44 + (obj[0xDD] << 5));
}

// 0x800AB3A4
/* Clears the saved start position SavedStartPositionX / F4 / F8 and sets its yaw SavedStartYaw to 0x400. */
void ClearSavedStartPosition(void)
{
    SavedStartPositionX = 0;
    SavedStartPositionY = 0;
    SavedStartPositionZ = 0;
    SavedStartYaw = 0x400;
}

// 0x800AB3D0
/* Places the player for the level `level` (0xFF and 0x12 do nothing; only 0, 0x10 and 0x11 place anything): uses the saved
 * position SavedStartPositionX.. when it is valid (or is forced by D_800D29B4 bit 4), else snaps the player to the middle of its
 * map cell; the fixed spot of cell (0x40, 0x42) gets a special start; then creates the player object with CreateNewVehicle
 * and remembers its position, hands it to the slot list VisibleObjectList and, for levels 0 / 0x10 / 0x11, also creates the
 * object of CreateVehicleSpawner in the list D_800D2AB8. */
void PlacePlayerForLevel(u32 level)
{
    u8 *scene = (u8 *)CurrentScene[0];
    u8 *P = (u8 *)FLD32(scene, 0x38);
    u16 lv = level;
    int have = 0, snap = 0;
    u16 yaw;
    s32 save[3];

    if (lv == 0xFF || lv == 0x12) {
        return;
    }
    yaw = FLD16(P, 0x12);
    if (lv == 0 || (u16)(lv - 0x10) < 2) {
        FileSlot *o;
        u8 *q;
        u8 v[8];
        FileSlot *s;

        if (SavedStartPositionX != 0) {
            have = 1;
        }
        q = GetObjectRecordAtPos(SavedStartPositionX, SavedStartPositionZ);
        if ((D_800D29B4 & 0x10) || q == 0) {
            if ((u16)have == 1) {
                snap = 1;
            } else {
                FLD16(P, 0x12) = 0;
            }
            have = 0;
        }
        save[0] = FLD32(P, 0);
        save[1] = FLD32(P, 4);
        save[2] = FLD32(P, 8);
        if ((u16)have != 0) {
            FLD32(P, 0) = SavedStartPositionX;
            FLD32(P, 4) = SavedStartPositionY;
            FLD16(P, 0x12) = SavedStartYaw;
            FLD32(P, 8) = SavedStartPositionZ;
        } else if ((u16)snap == 1) {
            s32 x = (s32)FLD32(P, 0), z = (s32)FLD32(P, 8);

            have = 1;
            FLD32(P, 0) = (x / 0x8000) * 0x8000 + 0x4000;
            FLD32(P, 8) = (z / 0x8000) * 0x8000 + 0x4000;
        }
        if ((s32)FLD32(P, 0) / 0x8000 == 0x40 && (s32)FLD32(P, 8) / 0x8000 == 0x42) {
            FLD32(P, 0) = 0x204223;
            FLD32(P, 4) = 0x400;
            FLD32(P, 8) = 0x219CE4;
            FLD16(P, 0x12) = 0x304;
        }
        o = CreateNewVehicle(GetStartVariant() & 0xFF, (void *)P, 0, 0, 0, 0x400);
        if ((u16)have != 0) {
            FLD32(P, 0) = save[0];
            FLD32(P, 4) = save[1];
            FLD16(P, 0x12) = yaw;
            FLD32(P, 8) = save[2];
        }
        if (o != 0) {
            u8 *obj = (u8 *)FLDP(o, 0x38);
            u8 *def;

            SavedStartPositionX = FLD32(obj, 0);
            SavedStartPositionY = FLD32(obj, 4);
            SavedStartPositionZ = FLD32(obj, 8);
            def = (u8 *)FLD32(obj, 0x34);
            FLD16(def, 2) &= 0xFEFF;
            def = (u8 *)FLD32(obj, 0x34);
            SavedStartYaw = FLD16(obj, 0x12);
            FLD16(def, 2) |= 0x200;
            if ((u16)have != 0) {
                FLD16(obj, 0x118) = FLD16(obj, 0x12);
            }
            InsertSlotAtFront(VisibleObjectList, o);
            if (FLD32(P, 0x4C) == 0) {
                TryGrabObject(P, P, scene, 0);
            }
        }
        *(u16 *)&v[0] = 0x19;
        *(u16 *)&v[2] = 0x37;
        v[4] = 6;
        v[5] = 0x13;
        s = CreateVehicleSpawner(v);
        if (s != 0) {
            InsertSlotAtFront(D_800D2AB8, s);
        }
    }
}

// 0x800AB75C
/* State function of the player's object slot: removes its sound (StopAllSourceSounds) and its shadow (DecrementObjectHitTimer) and, when
 * it is the player's current object (P + 0x4C), lets ReleaseCarriedObject reset the player. Returns 2. */
int PlayerObjectSlotState(FileSlot *slot)
{
    u8 *P = (u8 *)CurrentScene[0]->field38;

    StopAllSourceSounds(FLDP(slot, 0x38));
    DecrementObjectHitTimer(FLDP(slot, 0x38));
    if (FLD32(P, 0x4C) == (u32)slot) {
        ReleaseCarriedObject(P, P, CurrentScene[0], 0);
    }
    return 2;
}

// 0x800AB7E0
/* Distance helper of two positions: ApproxDistance2D of the x and z differences. */
int GetApproxDistanceXZ(const s32 *a, const s32 *b)
{
    return ApproxDistance2D(a[0] - b[0], a[2] - b[2]);
}

// 0x800AB814
/* Forwards its arguments to StartRotatingPartEffect with the halfword arguments masked to 16 bits. */
void ForwardRotatingPartEffect(u8 *who, u8 *obj, int kind, int unused, int arg5)
{
    StartRotatingPartEffect(who, obj, (u16)kind, (u16)unused, (u16)arg5);
}

// 0x800AB840
/* Address of the 0x200 byte row `i` of a table that starts 0x100 bytes after `base`. */
int GetTableRowAddress(int i, int base)
{
    return base + 0x100 + (i << 9);
}

// 0x800AB850
/* Base angle of the direction code `idx` (0..7): the halfword table DirectionBaseAngles (copied to the stack by the original; only
 * indices below 8 are valid). */
s16 GetDirectionBaseAngle(int idx)
{
    s16 t[8];
    int i;

    for (i = 0; i < 8; i++) {
        t[i] = DirectionBaseAngles[i];
    }
    return t[(u8)idx];
}

// 0x800AB8BC
/* Turn step of an angle difference: one eighth of min(d, 0x400), at least 1. */
int GetTurnStep(int d)
{
    int v = d > 0x400 ? 0x400 : d;
    int r = (s16)v / 8;

    if (r <= 0) {
        r = 1;
    }
    return (s16)r;
}

// 0x800AB8FC
/* Turns the yaw of object `obj` for the direction code `kind` (0, 2, 4, 6 = the four axis directions; others keep the
 * base angle): steps the base angle GetDirectionBaseAngle(kind) towards the wanted position in the cell grid (distance from
 * obj's x or z to a row of the 0x200 byte table around the cell edge) by GetTurnStep. Returns the new yaw & 0xFFF. */
u32 TurnObjectYaw(int kind, s32 *obj)
{
    u8 k = kind;
    s32 cx = obj[0] & -0x8000;
    s32 cz = obj[2] & -0x8000;
    int yaw = GetDirectionBaseAngle(k);
    int row, along, sgn, ref;
    s32 rowpos, d;

    if (k == 2) {
        ref = cz;
        row = 0x1E;
        along = obj[2];
        sgn = 1;
    } else if (k == 0) {
        ref = cx;
        row = 0x1E;
        along = obj[0];
        sgn = 1;
    } else if (k == 4) {
        ref = cx;
        along = obj[0];
        row = 0x21;
        sgn = -1;
    } else if (k == 6) {
        ref = cz;
        row = 0x21;
        along = obj[2];
        sgn = -1;
    } else {
        return yaw & 0xFFF;
    }
    if ((GetObjectVisibility(obj) & 0xFF) == 0xC) {
        row = D_800D12E8 + 0x20;
    }
    if (FLD16(obj, 0x116) & 0x200) {
        row += (s16)sgn * 4;
    }
    rowpos = GetTableRowAddress((s16)row, ref);
    d = along - rowpos;
    if (d < 0) {
        d = rowpos - along;
    }
    if (along < rowpos) {
        yaw += sgn * GetTurnStep(d);
    } else if (rowpos < along) {
        yaw -= sgn * GetTurnStep(d);
    }
    return yaw & 0xFFF;
}

// 0x800ABA94
/* Looks up the grid cell codes for the direction pair (a, b) in the tables D_8008EAC4 / D_8008EAD4 and stores the two
 * target cell numbers in the object (0x10C from t1, 0x110 from t2; -1 when the table entry is negative); then moves the
 * first valid one by 4 (down for the directions 0 and 3, up otherwise). */
void StoreGridCellCodes(int a, int b, u8 *obj, int t1, int t2, int unused)
{
    int ia = ((u8)a) >> 1;
    int ib = ((u8)b) >> 1;
    s32 v;

    v = D_8008EAC4[ib];
    FLD32(obj, 0x10C) = v < 0 ? -1 : t1 + v;
    v = D_8008EAD4[ib];
    FLD32(obj, 0x110) = v < 0 ? -1 : t2 + v;
    if (ia == 0 || ia == 3) {
        if ((s32)FLD32(obj, 0x10C) == -1) {
            FLD32(obj, 0x110) = FLD32(obj, 0x110) - 4;
        } else {
            FLD32(obj, 0x10C) = FLD32(obj, 0x10C) - 4;
        }
    } else {
        if ((s32)FLD32(obj, 0x10C) == -1) {
            FLD32(obj, 0x110) = FLD32(obj, 0x110) + 4;
        } else {
            FLD32(obj, 0x10C) = FLD32(obj, 0x10C) + 4;
        }
    }
}

// 0x800ABBBC
/* Returns the byte D_800D28FA. */
u8 GetLevelVariantByte(void)
{
    return D_800D28FA;
}

// 0x800ABBCC
/* Computes the cell numbers of the position `pos` (x and z in units of 0x8000, times 64) and hands them to StoreGridCellCodes
 * for the direction pair (a, b); then copies the halfword 0x28 of pos into the object (0x114). */
void ComputeCellNumbers(int a, int b, u8 *obj, u8 *pos, int w)
{
    s32 x = (s32)FLD32(pos, 0) / 0x8000;
    s32 z = (s32)FLD32(pos, 8) / 0x8000;

    StoreGridCellCodes((u8)a, (u8)b, obj, x << 6, z << 6, (u16)w);
    FLD16(obj, 0x114) = FLD16(pos, 0x28);
}

// 0x800ABC50
/* Sets the direction state of the object `obj` for the turn code `kind` (0 = +0x400, 1 = -0x400, 2 = +0x800 on the
 * yaw of `src`, 3+ = unchanged): stores the old and new direction codes (AngleToDirectionNumber of the angles) and calls
 * ComputeCellNumbers. */
void SetObjectDirectionState(int kind, int unused, u8 *obj, u8 *src, int w)
{
    int yaw = (s16)FLD16(src, 0x12);
    int newyaw = yaw;
    u8 oldcode, newcode;
    u8 k = kind;

    obj[0x104] = 1;
    oldcode = AngleToDirectionNumber(yaw);
    if (k == 1) {
        newyaw = yaw - 0x400;
        if ((s16)newyaw < 0) {
            newyaw = newyaw + 0x1000;
        }
    } else if (k == 0) {
        newyaw = yaw + 0x400;
        if ((s16)newyaw >= 0x1000) {
            newyaw = newyaw - 0x1000;
        }
    } else if (k == 2) {
        newyaw = yaw + 0x800;
        if ((s16)newyaw >= 0x1000) {
            newyaw = newyaw - 0x1000;
        }
    }
    newcode = AngleToDirectionNumber((s16)newyaw);
    obj[0x10A] = newcode;
    ComputeCellNumbers(oldcode, newcode, obj, src, (u16)w);
}

// 0x800ABD58
/* Start variant of the level: 4 for mode 1 of EffectModeBits, 2 for mode 2, else 0; one more when AreaVariant is 2. */
u8 GetStartVariant(void)
{
    int r;
    int m = EffectModeBits[0] & 3;

    if (m == 1) {
        r = 4;
    } else if (m == 2) {
        r = 2;
    } else {
        r = 0;
    }
    if (AreaVariant[0] == 2) {
        r++;
    }
    return r;
}

// 0x800ABDB4
/* Detaches the object of slot `s` from the one that carries it (clears word 0xD8 of the carrier) and marks the object
 * (flags 0x2008 in halfword 0x116). */
void DetachCarriedObject(FileSlot *s)
{
    u8 *o = (u8 *)FLDP(s, 0x38);
    u8 *c = (u8 *)FLD32(o, 0xD8);

    if (c != 0) {
        FLD32((u8 *)FLD32(c, 0x38), 0xD8) = 0;
    }
    FLD16(o, 0x116) |= 0x2008;
}

// 0x800ABDEC
/* Collision test of the object of slot `slot` against the other objects of the list VisibleObjectList that are closer than
 * 0x2800: when the squared radius sum is larger than the (squared) distance measured by TestHalvedDistance between the hit
 * points, returns 1 for a non-zero `stop`, else detaches the other object (DetachCarriedObject). Returns 0 when nothing is
 * hit. */
int TestObjectCollisions(FileSlot *slot, int stop)
{
    u8 *O = (u8 *)FLDP(slot, 0x38);
    int half = (s16)FLD16((u8 *)FLD32(O, 0x34), 0x1C) / 2;
    FileSlot *s = RewindListCursor(VisibleObjectList);

    if (s == 0) {
        return 0;
    }
    do {
        if (s != slot) {
            u8 *o = (u8 *)FLDP(s, 0x38);

            if (ApproxDistanceXZ(O, o) < 0x2800) {
                s32 o1 = 0, o2 = 0, lim;
                int r = half + ((s16)FLD16((u8 *)FLD32(o, 0x34), 0x1C) >> 1);

                lim = r * r;
                TestHalvedDistance((Vec3 *)(O + 0xA8), (Vec3 *)(o + 0xA8), &o1, &o2, &lim);
                TestHalvedDistance((Vec3 *)(O + 0xA8), (Vec3 *)(o + 0xB8), &o1, &o2, &lim);
                if (lim < r * r) {
                    if ((u8)stop != 0) {
                        return 1;
                    }
                    DetachCarriedObject(s);
                }
            }
        }
        s = AdvanceListCursor(VisibleObjectList);
    } while (s != 0);
    return 0;
}

// 0x800ABF60
/* Looks for a visible object in the list VisibleObjectList (flag byte 1 from GetObjectVisibility, halfword 0x120 at least 0x12D) that
 * is more than 0x3C00 away from the player; detaches the first one found (DetachCarriedObject) and returns 1, else 0. */
int FindFarVisibleObject(void)
{
    u8 *P = (u8 *)CurrentScene[0]->field38;
    FileSlot *s = RewindListCursor(VisibleObjectList);

    while (s != 0) {
        u8 *o = (u8 *)FLDP(s, 0x38);

        if ((GetObjectVisibility(o) & 0xFF) == 1 && FLD16(o, 0x120) >= 0x12D && GetGroundDistance((Vec3 *)P, (Vec3 *)o, 0) > 0x3C00) {
            DetachCarriedObject(s);
            return 1;
        }
        s = AdvanceListCursor(VisibleObjectList);
    }
    return 0;
}

// 0x800AC034
/* Creates an enemy / passer-by object of kind `kind` (0 = the default kind GetStartVariant() of the level; the 32 byte
 * record VehicleKindRecords[kind] holds its model, speeds, hit points, ...) as a new slot with the state function VehicleSlotState
 * and its 0x128 byte request block, placed next to the player object `P` (positions 0, 4, 8, yaw 0x12) or, when
 * (x, z) is given, at that spot with the yaw `yaw`. `mode` 1 = random spawn around the player (in the cell 0x40 away on a
 * random side, at most 4 attempts, each must land on a free cell with block kind 0xD3 and not collide: TestObjectCollisions),
 * 0 = placed at the player's yaw, 2+ = fixed place. Returns the slot, or NULL (no free slot, no valid spot, too close
 * to the player for mode 1 with a given position). */
FileSlot *CreateNewVehicle(int kind, void *P, int mode, int x, int z, int yaw)
{
    u8 m = mode;
    u16 k = kind;
    int fp = 0;
    u16 ang = 8;
    u16 y30 = yaw;
    u8 *rec;
    FileSlot *slot;
    u8 *o;
    int v;
    s8 att = -1;
    u8 rnd;
    u8 *rec1;

    if (x != 0 || z != 0) {
        if (m == 1) {
            Vec3 vv;

            vv.x = x;
            vv.z = z;
            if (GetGroundDistance(&vv, (Vec3 *)P, 0) < 0x3C00) {
                return 0;
            }
        }
        fp = 1;
    }
    if (k != 0) {
        rec = (u8 *)VehicleKindRecords + (k << 5);
    } else {
        rec = (u8 *)VehicleKindRecords + ((GetStartVariant() & 0xFF) << 5);
    }
    slot = AllocFileSlot((FileCb)VehicleSlotState, 0x128);
    if (slot == 0) {
        return 0;
    }
    o = (u8 *)slot->request;
    slot->flags = (u8)slot->flags | 0x900;
    o[0xDD] = kind;
    FLD16(o, 0xE4) = FLD16(rec, 0xE);
    FLD16(o, 0xE6) = FLD16(rec, 0x10);
    FLD32(o, 0xE8) = (((s16)FLD16(rec, 0x12) << 9) / 20) << 12;
    FLD16(o, 0xEC) = FLD16(rec, 0x14);
    FLD16(o, 0xEE) = FLD16(rec, 0x16);
    FLD16(o, 0xF0) = FLD16(rec, 0x18);
    FLD16(o, 0xF2) = FLD16(rec, 0x1A);
    FLD16(o, 0xF4) = FLD16(rec, 0xC);
    FLD16(o, 0xF6) = FLD16(rec, 0x1C);
    FLD32(o, 0xF8) = FLD32(rec, 0);
    FLD32(o, 0xFC) = FLD32(rec, 4);
    FLD16(o, 0x100) = FLD16(rec, 8);
    FLD16(o, 0x116) = 8;
    FLD32(o, 0x54) = 0;
    FLD16(o, 0x102) = FLD16(rec, 0xA);
    if (m == 7 || m == 9) {
        FLD16(o, 0x3E) = 0;
        FLD16(o, 0x116) |= 0x400;
    }
    FLD32(o, 0xD8) = 0;
    FLD16(o, 0x116) &= 0xEFFF;
    v = FLD16(o, 0xE4);
    if (v == 0x28 || v == 0x29 || v == 0x2B) {
        FLD16(o, 0x116) |= 1;
    } else if (v == 0) {
        int m4 = EffectModeBits[0] & 3;

        if (m4 == 0 || (m4 == 2 && AreaVariant[0] == 2)) {
            FLD16(o, 0x116) &= 0xFFFE;
        } else {
            FLD16(o, 0x116) |= 1;
        }
    } else {
        FLD16(o, 0x116) &= 0xFFFE;
    }
    FLD32(o, 0x34) = (u32)GetModelEntry(FLD16(rec, 0xE));
    o[0xDC] = 0;
    FLD16(o, 0x122) = 0;
    o[0x104] = 0;
    o[0x105] = 1;
    rnd = GetRandomNumber() & 7;
    if (m == 1) {
        ang = GetSceneDirectionCode() & 0xFF;
    }
    for (;;) {
        int a2, a3, X, Z, back;
        u8 b3;

        att++;
        if (att == 4) {
            ReleaseFileSlot(slot);
            return 0;
        }
        FLD32(o, 0) = FLD32(P, 0);
        FLD32(o, 4) = FLD32(P, 4);
        FLD32(o, 8) = FLD32(P, 8);
        a3 = (GetRandomNumber() & 0xFF) >= 0x81;
        if (ang == 8) {
            a2 = ((s8 *)D_800D1300)[rnd * 4 + att];
        } else {
            a2 = ang;
            ang = 8;
        }
        FLD16(o, 0x10) = 0;
        FLD16(o, 0x12) = 0;
        FLD16(o, 0x14) = 0;
        FLD16(o, 0x18) = 0;
        FLD16(o, 0x1A) = 0;
        FLD16(o, 0x1C) = 0;
        FLD16(o, 0x20) = 0;
        FLD16(o, 0x22) = 0;
        FLD16(o, 0x24) = 0;
        FLD32(o, 0x124) = 0;
        X = ((s32)FLD32(o, 0) / 0x8000) << 6;
        Z = ((s32)FLD32(o, 8) / 0x8000) << 6;
        if (m == 1 && fp == 0) {
            back = a3 == 1;
            switch ((u16)a2) {
            case 0:
                if (back) {
                    FLD32(o, 8) = (Z + 0x7F) << 9;
                    FLD32(o, 0) = (X + 0x21) << 9;
                    FLD16(o, 0x12) = 0x800;
                    o[0x109] = 4;
                } else {
                    FLD32(o, 8) = (Z + 0x7F) << 9;
                    FLD32(o, 0) = (X + 0x1E) << 9;
                    FLD16(o, 0x12) = 0;
                    o[0x109] = 0;
                }
                break;
            case 2:
                if (back) {
                    FLD32(o, 0) = (X - 0x40) << 9;
                    FLD16(o, 0x12) = 0x400;
                    FLD32(o, 8) = (Z + 0x21) << 9;
                    o[0x109] = 6;
                } else {
                    FLD32(o, 0) = (X - 0x40) << 9;
                    FLD16(o, 0x12) = 0xC00;
                    FLD32(o, 8) = (Z + 0x1E) << 9;
                    o[0x109] = 2;
                }
                break;
            case 4:
                if (back) {
                    FLD32(o, 8) = (Z - 0x40) << 9;
                    FLD32(o, 0) = (X + 0x1E) << 9;
                    FLD16(o, 0x12) = 0;
                    o[0x109] = 0;
                } else {
                    FLD32(o, 8) = (Z - 0x40) << 9;
                    FLD16(o, 0x12) = 0x800;
                    FLD32(o, 0) = (X + 0x21) << 9;
                    o[0x109] = 4;
                }
                break;
            case 6:
                if (back) {
                    FLD32(o, 0) = (X + 0x7F) << 9;
                    FLD16(o, 0x12) = 0xC00;
                    FLD32(o, 8) = (Z + 0x1E) << 9;
                    o[0x109] = 2;
                } else {
                    FLD32(o, 0) = (X + 0x7F) << 9;
                    FLD16(o, 0x12) = 0x400;
                    FLD32(o, 8) = (Z + 0x21) << 9;
                    o[0x109] = 6;
                }
                break;
            default:
                break;
            }
        } else if (m >= 2 || fp == 1) {
            FLD32(o, 0) = x;
            FLD16(o, 0x12) = y30;
            FLD32(o, 8) = z;
            o[0x109] = AngleToDirectionNumber((s16)y30);
        } else if (m == 0) {
            FLD16(o, 0x12) = FLD16(P, 0x12);
        }
        o[0x10A] = o[0x109];
        FLD16(o, 0x11C) = FLD16(o, 0x12);
        o[0x108] = o[0x109];
        FLD16(o, 0x118) = FLD16(o, 0x12);
        FLD16(o, 0x38) = 0;
        FLD16(o, 0x3A) = 0;
        FLD16(o, 0x3C) = 0;
        FLD16(o, 0x40) = 0;
        FLD16(o, 0x42) = 0;
        FLD16(o, 0x44) = 0;
        FLD16(o, 0x11A) = 0;
        FLD16(o, 0x11E) = 0;
        o[0x10B] = 0;
        FLD16(o, 0x120) = 0;
        FLD16(o, 0x28) = -1;
        LookupActorCell(0, (Actor *)o, D_8008EAE4);
        RegisterActorInCell2((Actor *)o, 0xB);
        ComputeVehicleSidePoints(o, o);
        rec1 = GetObjectRecordAtPos(FLD32(o, 0), FLD32(o, 8));
        if ((TestObjectCollisions(slot, m) & 0xFF) == 1) {
            rec1 = 0;
        }
        /* the original reads byte 3 even when there is no block (address 3), so the load must stay */
        __asm__ volatile("" : "+r"(rec1));
        b3 = rec1[3];
        __asm__ volatile("" : "+r"(rec1));
        if (b3 != 0xD3 && m == 1 && fp == 0) {
            rec1 = 0;
        }
        if (rec1 != 0) {
            break;
        }
    }
    SetupModelPlacement(FLD16(rec, 0xE), o);
    if (FLD32((u8 *)FLD32(o, 0x34), 0xC) == 0 && FLD16(o, 0xE4) == 0) {
        ReleaseFileSlot(slot);
        return 0;
    }
    if (m == 0) {
        u16 h = FLD16(o, 0x116);

        FLD16(o, 0x116) = h | 0x40;
        if ((EffectModeBits[0] & 3) == 0 && AreaVariant[0] != 2) {
            FLD16(o, 0x116) = h | 0xC0;
        }
    }
    FLD32(o, 4) = GetMessageVerticalOffset((u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
    GetObjectVisibility(o);
    return slot;
}
