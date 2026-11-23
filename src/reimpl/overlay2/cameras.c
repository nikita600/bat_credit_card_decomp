/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800A7290-0x800AA59C: hypothetical source file overlay2/cameras.c (anchored by an assert string; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/cameras.h"
#include "core/font.h"
#include "core/mapquery.h"
#include "core/slots.h"
#include "overlay2/boss_ai.h"
#include "overlay2/gamep1.h"
#include "overlay2/player.h"
#include "core/debug.h"

#define WAVE(i) ((int)SineTable[(i) & 0xFFF])

/* The block record at a map position as a TileRec. */
#define REC_AT(x, z) ((const TileRec *)GetObjectRecordAtPos((x), (z)))

#define WAVE3(i) (SineTable[(i) & 0xFFF] >> 3)

// 0x800A7290
/* Creates the two camera file slots (state functions PlayerCameraTask and CameraTask, both with parameter 0x8C): each
 * slot gets its camera block initialised by ResetCameraBlock and is queued in the game slot list GameSlotQueue[0]. The request
 * of the first slot goes to CameraObjects[0], the one of the second to SecondCameraObject; the first camera is then set up with
 * SetCurrentCameraBlock. A failed slot allocation is a fatal error. */
void CreateCameraSlots(void)
{
    FileSlot *slot;

    slot = AllocFileSlot((FileCb)PlayerCameraTask, 0x8C);
    if (slot == 0) {
        CORE_FAIL(CameraSourceName, 0x26D);
    }
    ResetCameraBlock(P32_GET(slot->request), slot);
    AppendSlot(GameSlotQueue[0], slot);
    CameraObjects[0] = (u8 *)P32_GET(slot->request);
    slot = AllocFileSlot((FileCb)CameraTask, 0x8C);
    if (slot == 0) {
        CORE_FAIL(CameraSourceName, 0x277);
    }
    ResetCameraBlock(P32_GET(slot->request), slot);
    AppendSlot(GameSlotQueue[0], slot);
    SecondCameraObject = (CameraBlock *)P32_GET(slot->request);
    SetCurrentCameraBlock(CameraObjects[0]);
}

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
    CameraRotation[0] = c->rotX;
    CameraRotation[1] = c->rotY;
    CameraRotation[2] = (c->rotZ + 0x800) & 0xFFF;
    CameraRotation2[0] = c->rot2X;
    CameraRotation2[1] = c->rot2Y;
    CameraRotation2[2] = (c->rot2Z + *(u16 *)&c->rollWave) & 0xFFF;
    pos = RenderCameraPosition;
    pos[0] = c->x;
    pos[1] = c->y;
    pos[2] = c->z;
    if (c->waveStep != 0) {
        pos[0] = c->x + c->shakeX;
        pos[1] = c->y + c->shakeY;
        pos[2] = c->z + c->shakeZ;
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
    s16 h = P32_GET(a->map)->cell;

    out[0] = ((s16)(h - (h / 128) * 128) << 15) + (pos[0] << 7);
    out[1] = pos[1] << 5;
    out[2] = ((h / 128) << 15) + (pos[2] << 7);
    if (set != 0) {
        c->aimX = (((s16)pitchStep << 3) - 0x400) & 0xFFF;
        c->aimY = ((0x30 - (yawStep & 0x1F)) & 0x1F) << 7;
        c->aimZ = 0;
    }
}

// 0x800A75D8
/* Debug view of an actor on the map: derives the cell position of actor `a` from its 15 bit position, calls
 * CellPositionToCameraPos to place the camera `c` and copies the new rotation back into the actor; then draws the position text
 * (format CameraDebugFormat) at (0x40, 0xA0). */
void DebugViewActorOnMap(CameraBlock *c, Actor *a)
{
    s32 pos[3];
    Rect r;
    u32 yaw;
    u32 pitch;

    yaw = (((s16)a->rotY / 128) + 0x40) & 0x1F;
    pos[0] = (a->x & 0x7FFF) / 128;
    pos[2] = (a->z & 0x7FFF) / 128;
    pos[1] = a->y >> 5;
    pitch = (((s16)c->aimY / 128) + 0x10) & 0x1F;
    CellPositionToCameraPos((s32 *)a, c, a, pos, yaw, pitch, 1);
    a->rotX = c->aimX;
    a->rotY = c->aimY;
    a->rotZ = c->aimZ;
    pos[0] = (pos[0] << 7) - 0x4000;
    pos[2] = (pos[2] << 7) - 0x4000;
    DrawFormattedText(0xFF, 0x40, 0xA0, &r, CameraDebugFormat, yaw, pos[0], pos[2], pos[1], pitch);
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
    c->rotX = src->rotX;
    c->rotY = src->rotY;
    c->rotZ = src->rotZ;
    c->rot2X = rot[0];
    c->rot2Y = rot[1];
    c->rot2Z = rot[2];
    (c->map = (s32)(uptr)P32_GET(src->map));
    c->cell = src->cell;
    (c->tile = (s32)(uptr)P32_GET(src->tile));
    RotateVectorByAnglesAdd(&c->rotX, m, src, out);
    c->goalX = out[0];
    c->goalY = out[1];
    c->goalZ = out[2];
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
    c->x = c->goalX;
    c->y = c->goalY;
    (c->z = c->goalZ);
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
    CameraBlock *c = (CameraBlock *)P32_GET(slot->request);
    u16 st = slot->state;

    if (st == 0x1B) {
        s32 d = c->goalX - c->x;
        int far;

        if (d < 0) {
            far = (c->x - c->goalX) > 0x2000;
        } else {
            far = d > 0x2000;
        }
        if (far) {
            slot->state = 0x1C;
        } else {
            int sx = StepCameraAxis(c->goalX, c->x);
            int sy = StepCameraAxis(c->goalY, c->y);
            int sz = StepCameraAxis(c->goalZ, c->z);

            c->x += sx;
            (c->z += sz);
            c->y += sy;
        }
        LookupActorCell(0, (Actor *)c, CameraTaskName);
        RegisterActorInCell2((Actor *)c, 0);
        return 0;
    }
    if (st == 0x1C) {
        c->velX = 0;
        c->velY = 0;
        c->velZ = 0;
        c->x = c->goalX;
        c->y = c->goalY;
        (c->z = c->goalZ);
        LookupActorCell(0, (Actor *)c, CameraTaskName);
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
    int A = SineTable[c->aimY & 0xFFF] >> 3;
    int B = SineTable[((s16)c->aimY + 0x400) & 0xFFF] >> 3;
    u32 len = c->targetDist;
    int aA = A < 0 ? -A : A;
    int big;
    int div;
    int cnt;
    int stepy = 0;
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
        stepy = (c->goalY - c->y) / (s16)cnt;
    }
    p[0] = c->x;
    p[1] = c->y;
    p[2] = c->z;
    if ((s16)cnt != 0) {
        do {
            u16 r = CanCameraStayAt(REC_AT(p[0], p[2]), (Vec3 *)p);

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
    u16 m = c->mode;

    if (m == 0x45 || m == 0x52) {
        Actor *o = (Actor *)(uptr)(u32)CurrentScene[0]->field38;

        if (o->stateFlags & 4) {
            Vehicle *q = (Vehicle *)P32_GET(((FileSlot *)(uptr)(u32)o->attacker)->obj);

            return (q->flags & 0x4000) ? 4 : 3;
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
    int tx = (c->goalX - (d->x + d->velX)) / v;
    int tz = (c->goalZ - (d->z + d->velZ)) / v;
    int ty = (c->goalY - (d->y + d->velY)) / v;
    int r0;
    int r1;

    d->velX = (d->velX + tx) / 2;
    d->velZ = (d->velZ + tz) / 2;
    d->velY = (d->velY + ty) / 2;
    if (d->velX < 2 && d->velX > -2) {
        d->velX = 0;
    }
    if (d->velY < 2 && d->velY > -2) {
        d->velY = 0;
    }
    if (d->velZ < 2 && d->velZ > -2) {
        d->velZ = 0;
    }
    r0 = GetAngleDifference((s16)c->aimX, (s16)d->rotX);
    r1 = GetAngleDifference((s16)c->aimY, (s16)d->rotY);
    if (r1 < 2 && r1 > -2) {
        r1 = 0;
    }
    if (r0 < 2 && r0 > -2) {
        r0 = 0;
    }
    c->rotSpeedX = -r0 >> 1;
    c->rotSpeedY = -r1 >> 1;
}

// 0x800A7FC0
/* State function of the first camera slot (request = CameraBlock): state 3 clears the speeds and rotations, 0x1C copies the
 * target position and rotation, state 0x1B follows the target (UpdateCameraTowardsTarget / CameraFollowStep when 0x34 is set), then
 * the camera is registered with RegisterActorInCell and the shake counter 0x82 is run down (shake offsets 0x7A.. from the wave
 * table, the tilt 0x80 fades by 8 per frame at the last step). */
int PlayerCameraTask(FileSlot *slot)
{
    CameraBlock *c = (CameraBlock *)P32_GET(slot->request);
    u16 st = slot->state;
    u16 n;

    if (st == 0x1B) {
        if (c->target != 0) {
            UpdateCameraTowardsTarget(c);
            CameraFollowStep(c, c);
            c->x += c->velX;
            c->y += c->velY;
            (c->z += c->velZ);
            c->rotX = (c->rotX + c->rotSpeedX) & 0xFFF;
            c->rotY = (c->rotY + c->rotSpeedY) & 0xFFF;
        }
        LookupActorCell(0, (Actor *)c, PlayerCameraFollowName);
        RegisterActorInCell2((Actor *)c, 0);
        n = c->waveStep;
        if (n == 0) {
            return 0;
        }
        if (n >= 2) {
            n--;
            c->waveStep = n;
            c->shakeX = SineTable[(0x1000 - n * 409) & 0xFFF] / 64;
            c->shakeZ = SineTable[(c->waveStep * 409) & 0xFFF] / 64;
            c->rollWave = GlobalByteTable[VAR_SINE_WATER0] - 0x80;
            return 0;
        }
        if (c->rollWave != 0) {
            if (c->rollWave < 0) {
                c->rollWave += 8;
                if (c->rollWave > 0) {
                    c->rollWave = 0;
                }
            } else {
                c->rollWave -= 8;
                if (c->rollWave < 0) {
                    c->rollWave = 0;
                }
            }
        }
        c->shakeX = 0;
        c->shakeY = 0;
        c->shakeZ = 0;
        if (c->rollWave == 0) {
            c->waveStep = 0;
        }
        return 0;
    }
    if (st == 3) {
        c->velX = 0;
        c->velY = 0;
        c->velZ = 0;
        c->rotX = 0;
        c->rotY = 0;
        c->rotZ = 0;
        c->rot2X = 0;
        c->rot2Y = 0;
        c->rot2Z = 0;
        c->aimX = 0;
        c->aimY = 0;
        c->aimZ = 0;
        c->rotSpeedX = 0;
        c->rotSpeedY = 0;
        c->rotSpeedZ = 0;
        c->mode = 0;
        c->savedMode = 0x100;
        LookupActorCell(0, (Actor *)c, PlayerCameraInitialName);
    } else if (st == 0x1C) {
        c->velX = 0;
        c->velY = 0;
        c->velZ = 0;
        c->rotSpeedX = 0;
        c->rotSpeedY = 0;
        c->rotSpeedZ = 0;
        c->x = c->goalX;
        c->y = c->goalY;
        (c->z = c->goalZ);
        c->rotX = c->aimX;
        c->rotY = c->aimY;
        c->rotZ = c->aimZ;
        LookupActorCell(0, (Actor *)c, PlayerCameraSetTargetName);
    } else {
        return 0;
    }
    RegisterActorInCell2((Actor *)c, 0);
    slot->state = 0x1B;
    return 0;
}

// 0x800A82CC
/* Returns the block kind at `pos`, applying the map object's override for kinds 0x64 through 0x83. */
u8 GetBlockKindAtPosition(const TileRec *rec, const Vec3 *pos)
{
    u8 k = 0x40;

    if (rec != 0) {
        MapObj *o;

        k = rec->b0;
        if ((u32)(k - 0x64) < 0x20) {
            o = GetMapObjectAtPos(pos->x, pos->z);
            if (o != 0) {
                k = o->kindOverride[k - 0x64];
            }
        }
    }
    return k;
}

// 0x800A8330
/* Returns 1 when the camera may stay at `pos` inside the block record `rec` (always for NULL, kind 0xFF and the
 * type 0x20), 0 when the block's height 0x4 * 32 is not above pos->y. */
u16 CanCameraStayAt(const TileRec *rec, const Vec3 *pos)
{
    if (rec != 0) {
        if (GetBlockKindAtPosition(rec, pos) != 0xFF) {
            if (rec->b3 == 0x20) {
                return 1;
            }
            return (rec->b4 * 32 - pos->y) > 0;
        }
    }
    return 1;
}

// 0x800A83B4
/* Moves the camera position `pos` by the speed `v` (halfwords x at 0, z at 4, flags at 6) axis by axis; when the new
 * spot is blocked (CanCameraStayAt) the position is snapped to the 0x200 grid (-0x180 or +0x380 depending on the move
 * direction), a direction flag (0x1000 / 0x100 for x, 1 / 0x10 for z) is set and the speed is turned onto the other
 * axis. Returns 0. */
int MoveCameraBySpeed(s32 *pos, CamStep *v)
{
    int t;

    pos[0] += v->x;
    if (CanCameraStayAt(REC_AT(pos[0], pos[2]), (Vec3 *)pos)) {
        t = pos[0] & -0x200;
        if (v->x > 0) {
            pos[0] = t - 0x180;
            v->flags |= 0x1000;
        } else {
            pos[0] = t + 0x380;
            v->flags |= 0x100;
        }
        t = v->z;
        if (t == 0) {
            int a = v->x;

            if (v->flags & 0x10) {
                (v->z = a < 0 ? -a : a);
            } else {
                (v->z = a < 0 ? a : -a);
            }
        } else {
            int a = v->x;
            int m = a < 0 ? -a : a;

            (v->z = t > 0 ? t + m : t - m);
        }
        v->x = 0;
    }
    pos[2] += v->z;
    if (CanCameraStayAt(REC_AT(pos[0], pos[2]), (Vec3 *)pos)) {
        t = pos[2] & -0x200;
        if (v->z > 0) {
            pos[2] = t - 0x180;
            v->flags |= 1;
        } else {
            pos[2] = t + 0x380;
            v->flags |= 0x10;
        }
        t = v->x;
        if (t == 0) {
            int a = v->z;

            if (v->flags & 0x1000) {
                v->x = a < 0 ? a : -a;
            } else {
                v->x = a < 0 ? -a : a;
            }
        } else {
            int a = v->z;
            int m = a < 0 ? -a : a;

            v->x = t > 0 ? t + m : t - m;
        }
        (v->z = 0);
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
        if (CanCameraStayAt(REC_AT(x, pos[2]), (Vec3 *)p)) {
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
        if (CanCameraStayAt(REC_AT(pos[0], z), (Vec3 *)p)) {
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
    const TileRec *rec = REC_AT(pos[0], pos[2]);

    if (rec != 0) {
        int floor = GetMessageVerticalOffset((const u8 *)rec, pos[0], pos[2]);
        int ceil = MsgOffset3((const u8 *)rec, pos[0], pos[2]);

        if (rec->b2 & 8) {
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
    r = c->override;
    if (r == 0) {
        Actor *p = (Actor *)(uptr)(u32)CurrentScene[0]->field38;

        if (p->stateFlags & 4) {
            if ((EffectModeBits[0] & 3) == 0) {
                r = (GameFlags & 2) ? 0x56 : 0x45;
            } else {
                r = 0x52;
            }
        } else {
            r = GetBlockKindAtPosition((const TileRec *)P32_GET(a->tile), (Vec3 *)a);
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
    s16 in[3];
    s16 rot[3];
    CamStep out;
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
    rot[1] = a->rotY;
    rot[2] = 0;
    RotateVectorByAngles(rot, in, (s16 *)&out);
    pos[0] = a->x;
    pos[2] = a->z;
    out.flags = 0;
    n = (s16)n;
    if (n > 0) {
        i = 0;
        do {
            if ((u16)MoveCameraBySpeed(pos, &out)) {
                break;
            }
            i++;
        } while (i < n);
    }
    PushCameraOutOfWalls(pos);
}

// 0x800A8A4C
/* Works out the wanted camera position `pos` for the camera mode `mode` (0x40 / 0 = behind the player, 0x41-0x58 = the
 * special views: lookout, vehicle, scroll, fixed points, ...; every other mode is a view record of the map block table
 * of the actor's map object, which also sets the camera angles 0x68 / 0x6A of `c`). `a` is the actor to follow, `cur`
 * the camera's current position (used by the modes 0x4C / 0xFF). Most views place the camera with PlaceCameraBehindActor (a
 * ray behind the actor, `dir` is the ray direction) and then fit its height with FitCameraHeight. */
void GetWantedCameraPosition(s32 *pos, Actor *a, const s32 *cur, CameraBlock *c, u16 mode)
{
    Actor *p = (Actor *)(uptr)(u32)CurrentScene[0]->field38;
    u32 fl = p->stateFlags;
    int h = ((fl & 0x2020) == 0x20 || (fl & 0x2020) == 0x2000) ? 0x514 : 0x3B6;
    u16 d[3];
    s16 in[3];
    s16 out[3];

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
            Vehicle *r = (Vehicle *)P32_GET(((FileSlot *)(uptr)(u32)p->attacker)->obj);

            if (r->flags & 0x800) {
                int sp = ((s32)r->speed >> 12) << 3;
                int sx = (WAVE(r->moveYaw) * sp) >> 12;
                int sz = (WAVE((s16)r->moveYaw + 0x400) * sp) >> 12;

                a->x += sx;
                (a->z += sz);
                PlaceCameraBehindActor(a, pos, 6, d);
                a->x -= sx;
                (a->z += -(sz));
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
        RotateVectorByAngles(&a->rotX, in, out);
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
        u16 old = a->rotY;

        if (mode == 0x43) {
            a->rotY = ((u32)(old - 0x401) < 0x7FF) ? 0x800 : 0;
        } else {
            a->rotY = ((u32)(old - 1) < 0x7FF) ? 0x400 : 0xC00;
        }
        pos[1] = a->y + h;
        PlaceCameraBehindActor(a, pos, 6, 0);
        FitCameraHeight(pos, 0x200, 0x100);
        a->rotY = old;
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
        MocapObj *q = P32_GET(p->mocap);
        s32 qx = q->pt[6].x;
        s32 qz = q->pt[6].z;
        s32 dx = a->x - qx;
        s32 dz = a->z - qz;
        int near = (dx < 0 ? -dx : dx) < 0xA01;

        if (near) {
            near = (dz < 0 ? -dz : dz) < 0xA01;
        }
        if (near) {
            pos[0] = qx;
            pos[1] = q->pt[6].y;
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
        if (c->flags & 1) {
            u16 yaw = a->rotY;
            s32 v[3];

            v[0] = a->x + (WAVE(yaw) >> 3);
            v[2] = a->z + (WAVE(yaw + 0x400) >> 3);
            v[1] = pos[1];
            if (CanCameraStayAt(REC_AT(v[0], v[2]), (Vec3 *)v) != 0) {
                v[0] = a->x + (WAVE(yaw + 0x800) >> 3);
                v[2] = a->z + (WAVE(yaw + 0x800 + 0x400) >> 3);
                v[1] = pos[1];
                PushCameraOutOfWalls(v);
                if (CanCameraStayAt(REC_AT(v[0], v[2]), (Vec3 *)v) == 0) {
                    pos[0] = v[0];
                    pos[2] = v[2];
                    break;
                }
            }
            pos[0] = a->x;
            pos[2] = a->z;
        } else {
            pos[0] = c->goalX;
            pos[2] = c->goalZ;
            pos[0] += MoveStepX;
            pos[2] += MoveStepZ;
        }
        break;
    }
    case 0x54: {
        PathNode *best = 0;
        s32 bx = 0;
        s32 bz = 0;
        const TileRec *rec = REC_AT(a->x, a->z);
        MapObj *o = GetMapObjectAtPos(a->x, a->z);

        if (o != 0 && rec != 0 && rec->b1 != 0xFF) {
            PathNode *tbl = P32_GET(o->nodes);
            PathNode *base = tbl + rec->b1;
            s16 hh = o->cell;
            s32 q = hh / 128;
            s32 bd = 0x1000;
            s16 i;

            bx = (s16)(hh - q * 128) << 15;
            bz = q << 15;
            for (i = 0; i < 4; i++) {
                u8 idx = base->link[i];

                if (idx != 0xFF) {
                    PathNode *e = tbl + idx;
                    s32 v[3];
                    int ang;
                    int dd;

                    v[0] = e->x + bx;
                    v[2] = e->z + bz;
                    ang = GetDirectionAngleXZ(v, a);
                    dd = GetAngleDifference(ang, (s16)a->rotY);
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
            pos[0] = c->goalX;
            pos[1] = c->goalY;
            pos[2] = c->goalZ;
        } else {
            pos[0] = best->x + bx;
            pos[2] = best->z + bz;
            pos[1] = a->y + h;
            FitCameraHeight(pos, 0x200, 0x80);
        }
        break;
    }
    default: {
        MapObj *map = P32_GET(a->map);
        CameraViewTable *tbl;
        const CameraView *rp;
        const CameraView *a2;
        u32 bit;
        int hh;
        int k;
        int cnt;

        if (map == 0) {
            break;
        }
        c->rot2X = 0;
        c->rot2Y = 0;
        c->rot2Z = 0;
        tbl = P32_GET(map->views);
        cnt = ((u8 *)tbl->count)[mode];
        rp = tbl->views + ((u8 *)tbl->first)[mode];
        a2 = P32_GET(c->view);
        if (a2 == 0) {
            a2 = rp;
        }
        bit = 1 << (7 - (((a->rotY + 0x700) & 0xFFF) >> 9));
        for (k = 0; k < cnt; k++, rp++) {
            if (rp->dirMask & bit) {
                a2 = rp;
            }
        }
        P32_SET(c->view, a2);
        hh = map->cell;
        pos[0] = ((s16)(hh - (hh / 128) * 128) << 15) + (a2->x << 7);
        pos[1] = a2->y << 5;
        pos[2] = ((hh / 128) << 15) + (a2->z << 7);
        if (!(a2->flags & 0x80)) {
            c->aimY = ((0x30 - (a2->flags & 0x1F)) & 0x1F) << 7;
            c->aimZ = 0;
            c->aimX = ((a2->pitch - 0x80) << 3) & 0xFFF;
        }
        break;
    }
    }
}

// 0x800A9684
/* Camera offset of the mode `mode` (the mode 0x4C takes the previous mode of the camera block `c`, unless that is
 * 0x4B): starts at the actor `a`'s position and adds a mode specific lift (pos[1]) and a push along the actor's yaw
 * (wave table or the rotation helper RotateVectorByAngles); the modes 0x45 / 0x52 / 0x53 also tilt the camera by the player's
 * speed, 0x46 follows a target object and 0x4B adds the scroll offsets MoveStepX / MoveStepZ. */
void GetCameraModeOffset(s32 *pos, u32 len, Actor *a, void *unused, CameraBlock *c, u16 mode)
{
    s16 rot[3];
    s16 in[3];
    s16 out[3];

    pos[0] = a->x;
    pos[1] = a->y;
    pos[2] = a->z;
    if (mode == 0x4C && c->savedMode != 0x4B) {
        mode = c->savedMode;
    }
    switch (mode) {
    case 0:
    case 0x40:
    case 0x43:
    case 0x44:
        pos[1] += 0x28A;
        pos[0] += WAVE3(a->rotY);
        pos[2] += WAVE3((s16)a->rotY + 0x400);
        break;
    case 0x41:
        pos[1] += 0x338;
        pos[0] += WAVE3(a->rotY);
        pos[2] += WAVE3((s16)a->rotY + 0x400);
        break;
    case 0x42:
        pos[1] += 0x438;
        pos[0] += WAVE3(a->rotY);
        pos[2] += WAVE3((s16)a->rotY + 0x400);
        break;
    case 0x50:
        pos[1] += 0x200;
        pos[0] += WAVE3(a->rotY);
        pos[2] += WAVE3((s16)a->rotY + 0x400);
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
        Actor *p = (Actor *)(uptr)(u32)CurrentScene[0]->field38;

        pos[1] += 0x438;
        if ((p->stateFlags & 4) && c->mode != 0x4C) {
            Vehicle *r = (Vehicle *)P32_GET(((FileSlot *)(uptr)(u32)p->attacker)->obj);
            int sp = (s32)r->speed >> 12;
            int lo = r->steer * sp;

            c->rot2Z = c->rot2Z + lo / 510;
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
        RotateVectorByAngles(&a->rotX, in, out);
        pos[0] += out[0];
        pos[1] += out[1];
        pos[2] += out[2];
        break;
    case 0x46: {
        FileSlot *o;

        pos[1] += 0x238;
        o = FindNearestEnemy();
        if (o != 0) {
            Actor *q = (Actor *)P32_GET(o->obj);
            s16 d0 = (pos[0] - q->x) / 2;
            s16 d1 = (pos[1] - q->y) / 2;
            s16 d2 = (pos[2] - q->z) / 2;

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
        Actor *p = (Actor *)(uptr)(u32)CurrentScene[0]->field38;
        u32 fl;

        pos[1] = a->y + 0x338;
        pos[0] += MoveStepX;
        pos[2] += MoveStepZ;
        fl = p->stateFlags;
        if (fl & 0x800000) {
            pos[1] = pos[1] + 0xE00 - ClampFloorHeight(0x1000);
        } else if (fl & 2) {
            pos[1] = pos[1] - 0x2D4;
        }
        rot[0] = ((u16)p->lookX + a->rotX - 0x800) & 0xFFF;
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
        rot[1] = ((u16)p->lookY + a->rotY - 0x800) & 0xFFF;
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
    (((CameraBlock *)CameraObjects[0])->target = a);
}

// 0x800A9DA8
/* Whether the camera must cut (return 1) instead of gliding when it changes from mode `from` to mode `to`: always for
 * the modes 0x55 / 0x56, for the mode 0x100, for a view record with bit 0x40 in byte 4 and for transitions that involve
 * 0x4B, 0x4D, 0x4E or 0x55 / 0x56; 0 when the modes are equal. */
int ShouldCameraCut(CameraBlock *c, int fromArg, int toArg)
{
    const CameraView *rec;
    u16 from = fromArg;
    u16 to = toArg;
    u16 t = to;

    if ((u16)(to - 0x55) < 2) {
        return 1;
    }
    if (from == 0x100) {
        return 1;
    }
    rec = P32_GET(c->view);
    if (rec != 0) {
        if (rec->flags & 0x40) {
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
    Actor *t = (Actor *)(uptr)(u32)c->target;
    s32 pos[3];
    s32 pos2[3];
    u16 m;
    int s6;
    int cut;

    if (t == 0) {
        return;
    }
    c->rot2X = 0;
    c->rot2Y = 0;
    c->rot2Z = 0;
    m = GetCameraModeForActor(t, c);
    if ((s16)m != c->mode) {
        c->savedMode = c->mode;
        c->mode = m;
        P32_SET(c->view, 0);
        c->flags |= 1;
    } else {
        c->flags &= ~1;
        if ((s16)m != 0x4C) {
            c->savedMode = m;
        }
    }
    GetWantedCameraPosition(pos, t, (s32 *)c, c, m);
    c->targetDist = SquareRoot0((pos[0] - t->x) * (pos[0] - t->x) + (pos[2] - t->z) * (pos[2] - t->z));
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
        cut = c->targetDist > 0x400;
        break;
    }
    if (cut) {
        c->goalX = pos[0];
        c->goalY = pos[1];
        c->goalZ = pos[2];
    }
    s6 = ShouldCameraCut(c, c->savedMode, m);
    if ((s16)m == 0x40 || (s16)m == 0x54) {
        s16 a1 = GetDirectionAngleXZ(c, pos);
        s16 a2 = GetDirectionAngleXZ(c, t);

        if ((s16)GetAngleDifference(a1, a2) < 0) {
            if (-(s16)GetAngleDifference(a1, a2) < 0x100) {
                goto near;
            }
        } else if ((s16)GetAngleDifference(a1, a2) < 0x100) {
        near:
            if ((u32)(ApproxDistanceXZ((u8 *)t, (u8 *)c) + 0x100) < c->targetDist) {
                s6 = 1;
            }
        }
    }
    if ((u16)s6 != 0) {
        if (c->flags & 2) {
            c->x = c->savedX;
            c->y = c->savedY;
            (c->z = c->savedZ);
            c->goalX = c->savedX;
            c->goalY = c->savedY;
            c->goalZ = c->savedZ;
            c->flags &= ~2;
        } else {
            c->x = pos[0];
            c->y = pos[1];
            (c->z = pos[2]);
            c->goalX = pos[0];
            c->goalY = pos[1];
            c->goalZ = pos[2];
        }
    }
    GetCameraModeOffset(pos2, c->targetDist, t, c, c, m);
    if (!(P32_GET(c->view) != 0 && !(P32_GET(c->view)->flags & 0x80))) {
        s32 v[3];

        v[2] = GetDistanceXZ(c, pos2);
        v[0] = c->y - pos2[1];
        c->aimY = GetDirectionAngleXZ(c, pos2) & 0xFFF;
        c->aimX = GetDirectionAngleXZ(ZeroVector, v) & 0xFFF;
        c->aimZ = 0;
    }
    if ((u16)s6 != 0) {
        c->rotX = c->aimX;
        c->rotY = c->aimY;
        c->rotZ = c->aimZ;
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
        if (c->override != 0x4B) {
            c->savedX = c->goalX;
            c->savedY = c->goalY;
            c->savedZ = c->goalZ;
        }
    } else if (c->override == 0x4B) {
        if (c->savedX != 0 || c->savedZ != 0) {
            c->flags |= 2;
        }
    }
    c->override = mode;
}

// 0x800AA2EC
/* Resets the camera modes 0x84 / 0x86 to 0x100 and the override 0x88 to 0 (NULL is ignored). */
void ResetCameraModes(CameraBlock *c)
{
    if (c != 0) {
        c->mode = 0x100;
        c->savedMode = 0x100;
        c->override = 0;
    }
}

// 0x800AA308
/* Writes a byte selected by the map event's original byte index. Always returns 3. */
int HandleSetMapObjectByteEvent(const u8 *rec, void *obj)
{
    u32 k = rec[1];

    if (k < 0x84) {
        MapObj *t = P32_GET(((MapRefObj *)P32_GET(((FileSlot *)obj)->obj))->map);

        if (t != 0) {
            if (k >= 0x64) {
                t->kindOverride[k - 0x64] = rec[2];
            } else if (k >= 0x5C) {
                t->tableBytes[k - 0x5C] = rec[2];
            } else if (k >= 0x4C) {
                /* The event uses four bytes per field, including the three links. */
                u8 *fields[] = {
                    (u8 *)&t->slots.head,
                    (u8 *)&t->slots.last,
                    (u8 *)&t->slots.cur,
                    (u8 *)&t->slots.count,
                };
                u32 offset = k - 0x4C;

                fields[offset / 4][offset % 4] = rec[2];
            } else {
                ((u8 *)t)[0x624 + k] = rec[2];
            }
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

    if (c->target == 0) {
        v = c->rot2X;
    } else {
        v = c->rotX;
    }
    if ((s16)v > 0x800) {
        v -= 0x1000;
    }
    return ((s16)v * 4) / 10;
}

// 0x800AA3D0
/* Marks a block of map cells: `rows` rows of `cnt` 8 byte entries (row stride 0x200); each entry gets bit 8 and the
 * byte val at +5 when `flag` is set, else bit 4 and val at +4. */
void MarkMapCellBlock(int val, TileRec *base, int cnt, int rows, int flag)
{
    u16 r;
    u16 i;
    TileRec *p;
    u8 n = cnt;
    u8 nr = rows;

    for (r = 0; r < nr; r++) {
        p = base;
        for (i = 0; i < n; i++) {
            if ((u16)flag != 0) {
                p->b2 |= 8;
                p->b5 = val;
            } else {
                p->b2 |= 4;
                p->b4 = val;
            }
            p++;
        }
        base += 0x200 / sizeof(TileRec);
    }
}

// 0x800AA468
/* Floor height of the block record `rec` at the map position (x, z): rec[4] * 32, or, when bit 4 of rec[2] is set,
 * the height of the platform object rec[4] of the map object (0 when there is none). */
int GetBlockFloorHeight(const TileRec *rec, int x, int z)
{
    if (!(rec->b2 & 4)) {
        return rec->b4 << 5;
    } else {
        u8 k = rec->b4;
        MapObj *o = GetMapObjectAtPos(x, z);
        FileSlot *e;

        if (o == 0) {
            return 0;
        }
        e = P32_GET(P32_GET(o->plats)[k].slot);
        if (e == 0) {
            return 0;
        }
        return ((PlatObj *)P32_GET(e->obj))->y;
    }
}

// 0x800AA4FC
/* Ceiling height of the block record `rec` at (x, z): rec[5] * 32 (0 = none = 0x8000), or, when bit 8 of rec[2] is set,
 * the height of the platform object rec[5] of the map object (0x8000 when there is none). */
int GetBlockCeilingHeight(const TileRec *rec, int x, int z)
{
    if (!(rec->b2 & 8)) {
        if (rec->b5 == 0) {
            return 0x8000;
        }
        return rec->b5 << 5;
    } else {
        u8 k = rec->b5;
        MapObj *o = GetMapObjectAtPos(x, z);
        FileSlot *e;

        if (o == 0) {
            return 0x8000;
        }
        e = P32_GET(P32_GET(o->plats)[k].slot);
        if (e == 0) {
            return 0x8000;
        }
        return ((PlatObj *)P32_GET(e->obj))->y;
    }
}
