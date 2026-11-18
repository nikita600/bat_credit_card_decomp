/* Unattributed code 0x8002DBF0-0x8002E980 (segment text_8002DBF0): reimplementation (behaviour-equivalent, not byte-matching). */
/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const */
#include "game.h"

/* Verified: all functions pass tools/difftest.py (-n 1500, no aborted runs) and a mutation check (a changed constant
 * or operator makes the test fail). The setups are in tools/difftest_setups.py. What the tests rely on:
 *  - LookupArctan is called with 0 <= a <= b and b != 0 (the original traps on a zero divisor, this code does not).
 *  - GetVectorAngle compares the magnitudes unsigned, as the original does (sltu); this only matters for INT_MIN.
 *  - BuildRotationMatrix writes only the 9 halfwords of the matrix; the pad and t[] stay as they were.
 *  - RotateVectorByAngles / RotateVectorByAnglesAdd are tested through the trace of BuildRotationMatrix and ApplyMatrix (stubs that fill
 *    the matrix and the result vector).
 *
 * TODO(integrate):
 *  1. include/game.h: move the declarations from the "local to text_8002DBF0.c" section into game.h and delete
 *     them here (BuildRotationMatrix is already declared there; keep that prototype).
 *  2. symbol_addrs.txt: the purposes below are guesses from the code, rename only when sure, then re-run splat:
 *      FreeDisplayBuffers free the pointers of both display buffers   InitGraphicsSystem GPU/GTE initialisation
 *      ApproxDistance2D 2D octagonal distance of two numbers        ApproxDistanceXZ 2D (x, z) distance of two Vec3
 *      ApproxDistance3D 3D distance approximation                   GetDistanceXZ exact (x, z) distance, scaled
 *      GetDistance3D exact 3D distance with early out            LookupArctan arctangent table lookup
 *      GetVectorAngle angle of a vector (4096 per turn)           GetDirectionAngleXZ angle from b to a in the x/z plane
 *      GetAngleDifference signed shortest difference of two angles    GetSVectorDistance distance of two SVECTORs
 *      BuildRotationMatrix Euler angles -> MATRIX                      AngleToDirectionNumber angle -> 8-way direction (0..6)
 *      LookupDirectionByte byte table lookup, 0xFF out of range        NormalizeAndClampVector normalise and clamp to +-0x1000
 *      NormalizeVectorExact same, returns the length
 */

/* ---- local to text_8002DBF0.c (move to game.h, see above) ---- */
extern void *DisplayBufferPointers[];       /* 8 pointers per display buffer; the second buffer's list is 0xB8 bytes further */
extern s16 SineTable[];         /* sine table, 4096 entries (outside gp range) */
extern s16 ArctanTable[];         /* arctangent table (outside gp range) */

void CopyBytes(void *dst, const void *src, u32 size);
s32 SquareRoot0(s32 v);
s32 VectorNormal(Vec3 *in, Vec3 *out);
void ApplyMatrix(Matrix *m, const s16 *in, Vec3 *out);   /* out = m * in */
void ResetCallback(void);
void InitGeom(void);
int ResetGraph(int mode);
void SetGraphDebug(int level);
void SetGeomOffset(int x, int y);
void SetGeomScreen(int h);
void StartFrameTimer(void);
int SetVideoMode(int mode);
void SetFarColor(int r, int g, int b);
void SetBackColor(int r, int g, int b);
void SetFogNearFar(int near, int far, int scr);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SIN(a) SineTable[(a) & 0xFFF]
#define COS(a) SineTable[((a) + 0x400) & 0xFFF]

/* Frees the 8 pointers of each display buffer and lets ReleaseVramEntry handle both buffers. */
// 0x8002DBF0
void FreeDisplayBuffers(void)
{
    void **second = (void **)((u8 *)DisplayBufferPointers + 0xB8);
    int i;

    for (i = 0; i < 8; i++) {
        if (DisplayBufferPointers[i] != NULL) {
            FreeMemory(DisplayBufferPointers[i]);
            DisplayBufferPointers[i] = NULL;
        }
        if (second[i] != NULL) {
            FreeMemory(second[i]);
            second[i] = NULL;
        }
    }
    ReleaseVramEntry(DrawBufferRects);
    ReleaseVramEntry((u8 *)DrawBufferRects + 0xB8);
}

/* Initialises the GPU and the GTE and clears the whole frame buffer (1024 x 512). */
// 0x8002DC98
void InitGraphicsSystem(void)
{
    Rect r;

    ResetCallback();
    InitGeom();
    ResetGraph(0);
    SetGraphDebug(0);
    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x100);
    StartFrameTimer();
    SetVideoMode(0);
    SetFarColor(0, 0, 0);
    SetBackColor(0, 0, 0);
    SetFogNearFar(0x2400, 0x2800, 0x100);
    r.x = 0;
    r.y = 0;
    r.w = 0x400;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
}

/* Copies `a` to `b`, or `b` to `a` when `swap` (low 16 bits) is non-zero. */
// 0x8002DD58
void CopyBuffer(void *a, void *b, u32 size, u32 swap)
{
    if ((u16)swap != 0) {
        CopyBytes(b, a, size);
    } else {
        CopyBytes(a, b, size);
    }
}

/* Chunk handler: remembers the data pointer in the second word of the request. */
// 0x8002DD94
int StoreSecondWordChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ((const u8 **)arg)[1] = data;
    return 0;
}

/* Chunk handler: remembers the data pointer in the first word of the request. */
// 0x8002DDA0
int StoreFirstWordChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ((const u8 **)arg)[0] = data;
    return 0;
}

/* Sets the buffer address of the entry and loads it; returns the buffer, or 0 when LoadAsset reports non-zero. */
// 0x8002DDAC
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer)
{
    entry->buffer = buffer;
    return LoadAsset(entry) ? 0 : buffer;
}

/* Octagonal distance approximation: larger + smaller / 2. */
// 0x8002DDE8
s32 ApproxDistance2D(s32 a, s32 b)
{
    a = ABS(a);
    b = ABS(b);
    if (a < b) {
        return b + (a >> 1);
    }
    return a + (b >> 1);
}

/* Same in the x/z plane of two vectors. */
// 0x8002DE2C
s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b)
{
    s32 dx = a->x - b->x;
    s32 dz;

    dx = ABS(dx);
    dz = a->z - b->z;
    dz = ABS(dz);
    if (dx < dz) {
        return dz + (dx >> 1);
    }
    return dx + (dz >> 1);
}

/* 3D approximation: largest + (middle + smallest / 2) / 2 of the absolute differences. */
// 0x8002DE88
s32 ApproxDistance3D(const Vec3 *a, const Vec3 *b)
{
    s32 dx = a->x - b->x;
    s32 dy = a->y - b->y;
    s32 dz = a->z - b->z;
    s32 max, mid, min;

    dx = ABS(dx);
    dy = ABS(dy);
    dz = ABS(dz);
    if (dy < dx) {
        if (dz < dx) {
            max = dx;
            if (dz < dy) {
                mid = dy;
                min = dz;
            } else {
                mid = dz;
                min = dy;
            }
        } else {
            max = dz;
            mid = dx;
            min = dy;
        }
    } else {
        if (dz < dy) {
            max = dy;
            if (dz < dx) {
                mid = dx;
                min = dz;
            } else {
                mid = dz;
                min = dx;
            }
        } else {
            max = dz;
            mid = dy;
            min = dx;
        }
    }
    return max + ((mid + (min >> 1)) >> 1);
}

/* Rotates the SVECTOR `in` by the Euler angles `rot` and stores the result as halfwords. */
// 0x8002DF6C
void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out)
{
    Matrix m;
    Vec3 v;

    BuildRotationMatrix(rot, &m);
    ApplyMatrix(&m, in, &v);
    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
}

/* Rotates the SVECTOR `in` by the Euler angles `rot` and adds `base`: out = base + R * in. */
// 0x8002DFE4
void RotateVectorByAnglesAdd(const void *rot, const s16 *in, const Vec3 *base, Vec3 *out)
{
    Matrix m;
    Vec3 v;

    BuildRotationMatrix(rot, &m);
    ApplyMatrix(&m, in, &v);
    out->x = base->x + v.x;
    out->y = base->y + v.y;
    out->z = base->z + v.z;
}

/* Distance in the x/z plane. The differences are halved until |dx| + |dz| fits 16 bits, the root is shifted back. */
// 0x8002E080
s32 GetDistanceXZ(const Vec3 *a, const Vec3 *b)
{
    s32 dx = a->x - b->x;
    s32 dz = a->z - b->z;
    s32 shift = 0;
    s32 r;

    while (1) {
        s32 sum = ABS(dx);
        sum += ABS(dz);
        if (sum <= 0xFFFF) {
            break;
        }
        dx >>= 1;
        dz >>= 1;
        shift++;
    }
    r = SquareRoot0(dx * dx + dz * dz);
    shift = (s16)shift;
    if (shift != 0) {
        r <<= shift;
    }
    return r;
}

/* 3D distance. When one component differs by more than 0x4000 the result is 0x4000. `delta` (may be NULL)
 * receives the absolute differences. */
// 0x8002E134
s32 GetDistance3D(const Vec3 *a, const Vec3 *b, Vec3 *delta)
{
    s32 t;
    u32 dx, dy, dz, max;

    t = a->x - b->x;
    dx = ABS(t);
    t = a->y - b->y;
    dy = ABS(t);
    t = a->z - b->z;
    dz = ABS(t);
    max = dx < dz ? dz : dx;
    if (max < dy) {
        max = dy;
    }
    if (max >= 0x4001) {
        return 0x4000;
    }
    if (delta != NULL) {
        delta->x = dx;
        delta->y = dy;
        delta->z = dz;
    }
    return SquareRoot0(dx * dx + dz * dz + dy * dy);
}

/* Arctangent table lookup for a / b (a <= b, b != 0): ArctanTable[724 * a / b]. */
// 0x8002E210
s32 LookupArctan(s32 a, s32 b)
{
    return ArctanTable[(a * 724) / b];
}

/* Angle (4096 per turn) of the vector (x, z): z < 0 gives 0, x < 0 gives 0x400, z > 0 gives 0x800, x > 0 gives 0xC00. */
// 0x8002E274
s16 GetVectorAngle(int x, int z)
{
    /* unsigned: the original compares the magnitudes with sltu (matters only for INT_MIN) */
    u32 ax = x < 0 ? -(u32)x : (u32)x;
    u32 az = z < 0 ? -(u32)z : (u32)z;
    s32 t;

    if (z == 0) {
        if (x == 0) {
            return 0;
        }
        return x < 0 ? 0x400 : 0xC00;
    }
    if (x == 0) {
        return z >= 0 ? 0x800 : 0;
    }
    if (z < 0) {
        if (x < 0) {
            if (az < ax) {
                return 0x400 - LookupArctan(az, ax);
            }
            return LookupArctan(ax, az);
        }
        if (az < ax) {
            return 0xC00 + LookupArctan(az, ax);
        }
        return 0x1000 - LookupArctan(ax, az);
    }
    if (x < 0) {
        if (az < ax) {
            return 0x400 + LookupArctan(az, ax);
        }
        return 0x800 - LookupArctan(ax, az);
    }
    if (az < ax) {
        return 0xC00 - LookupArctan(az, ax);
    }
    t = LookupArctan(ax, az);
    return 0x800 + t;
}

/* Angle of the direction from `b` to `a` in the x/z plane. */
// 0x8002E3B4
s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b)
{
    return (s16)GetVectorAngle(a->x - b->x, a->z - b->z);
}

/* Signed shortest difference of two angles (4096 per turn), to - from. */
// 0x8002E3EC
s16 GetAngleDifference(int from, int to)
{
    u32 fwd = (to - from) & 0xFFF;
    u32 back = (from - to) & 0xFFF;

    if (fwd < back) {
        return fwd;
    }
    return -(s32)back;
}

/* Distance of two SVECTORs; the (truncated) difference is stored in `diff`. */
// 0x8002E420
s16 GetSVectorDistance(const s16 *a, const s16 *b, s16 *diff)
{
    s32 sq = 0;
    int i;
    for (i = 0; i < 3; i++) {
        s32 d = a[i] - b[i];
        diff[i] = d;
        sq += d * d;
    }
    return SquareRoot0(sq);
}

/* Builds the rotation matrix of the Euler angles rot[0..2] (4096 per turn, fixed point 1.12). */
// 0x8002E494
void BuildRotationMatrix(const void *rotp, void *matp)
{
    const s16 *rot = rotp;
    s16 *m = matp;
    s32 s0 = SIN(rot[0]), c0 = COS(rot[0]);
    s32 s1 = SIN(rot[1]), c1 = COS(rot[1]);
    s32 s2 = SIN(rot[2]), c2 = COS(rot[2]);
    s32 t = (s0 * s1) >> 12;
    s32 u = (c0 * s1) >> 12;

    m[0] = (c1 * c2) >> 12;
    m[1] = -((c1 * s2) >> 12);
    m[2] = s1;
    m[3] = ((c0 * s2) >> 12) + ((c2 * t) >> 12);
    m[4] = ((c0 * c2) >> 12) - ((s2 * t) >> 12);
    m[5] = -((s0 * c1) >> 12);
    m[6] = ((s0 * s2) >> 12) - ((c2 * u) >> 12);
    m[7] = ((s0 * c2) >> 12) + ((s2 * u) >> 12);
    m[8] = (c0 * c1) >> 12;
}

/* Angle (as a short) to a direction number: 0 below 0x200, 6, 4, 2 for the next three quarter turns of 0x400, then 0. */
// 0x8002E6AC
int AngleToDirectionNumber(int angle)
{
    angle = (s16)angle;
    if (angle < 0x200) {
        return 0;
    }
    if (angle < 0x600) {
        return 6;
    }
    if (angle < 0xA00) {
        return 4;
    }
    return (angle < 0xE00) << 1;
}

/* Byte table lookup (8 bytes at D_80069E00); 0xFF when the index (low 8 bits) is 8 or more. */
// 0x8002E6E8
u8 LookupDirectionByte(u32 index)
{
    extern const u8 D_80069E00[];

    index &= 0xFF;
    if (index < 8) {
        return D_80069E00[index];
    }
    return 0xFF;
}

/* Normalises the vector (PsyQ VectorNormal) and clamps every component to +-0x1000. */
// 0x8002E73C
void NormalizeAndClampVector(Vec3 *v)
{
    VectorNormal(v, v);
    if (v->x > 0x1000 || v->x < -0x1000) v->x = v->x > 0x1000 ? 0x1000 : -0x1000;
    if (v->y > 0x1000 || v->y < -0x1000) v->y = v->y > 0x1000 ? 0x1000 : -0x1000;
    if (v->z > 0x1000 || v->z < -0x1000) v->z = v->z > 0x1000 ? 0x1000 : -0x1000;
}

/* Normalises the vector to 1.12 fixed point with an exact length, clamps to +-0x1000, returns the length.
 * A zero length leaves the vector alone. */
// 0x8002E7E0
s32 NormalizeVectorExact(Vec3 *v)
{
    s32 len = SquareRoot0(v->x * v->x + v->y * v->y + v->z * v->z);

    if (len > 0) {
        s32 x = (s32)((u32)v->x << 12) / len;
        s32 y = (s32)((u32)v->y << 12) / len;
        s32 z = (s32)((u32)v->z << 12) / len;

        v->x = x;
        v->y = y;
        v->z = z;
        if (v->x > 0x1000) {
            v->x = 0x1000;
        } else if (v->x < -0x1000) {
            v->x = -0x1000;
        }
        if (v->y > 0x1000) {
            v->y = 0x1000;
        } else if (v->y < -0x1000) {
            v->y = -0x1000;
        }
        if (v->z > 0x1000) {
            v->z = 0x1000;
        } else if (v->z < -0x1000) {
            v->z = -0x1000;
        }
    }
    return len;
}

/* Chunk handler: uploads the data to the video memory rectangle stored at arg + 0x18. */
// 0x8002E980
int MTPChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    LoadImage(*(Rect **)(arg + 0x18), (void *)data);
    return 0;
}
