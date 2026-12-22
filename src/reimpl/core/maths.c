/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8002DD94-0x8002E978: hypothetical source file core/maths.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "core/asset.h"
#include "core/maths.h"
#include "core/fileiocd.h"
#ifdef PLATFORM_PC
#include "plat_host.h"
#endif

#define ABS(x) ((x) < 0 ? -(x) : (x))

#define SIN(a) SineTable[(a) & 0xFFF]

#define COS(a) SineTable[((a) + 0x400) & 0xFFF]

GVAR(s16, SineTable, []);         /* sine table, 4096 entries (outside gp range) */

GVAR(s16, ArctanTable, []);         /* arctangent table (outside gp range) */

// 0x8002DD94
/* Chunk handler: remembers the data pointer in the second word of the request. */
int StoreSecondWordChunkHandler(const u8 *data, const char *id, u32 size, uptr arg)
{
    ((const u8 **)arg)[1] = data;
    return 0;
}

// 0x8002DDA0
/* Chunk handler: remembers the data pointer in the first word of the request. */
int StoreFirstWordChunkHandler(const u8 *data, const char *id, u32 size, uptr arg)
{
    ((const u8 **)arg)[0] = data;
    return 0;
}

// 0x8002DDAC
/* Loads an asset into the specified buffer and prepares host overlay entry points. Returns the buffer or 0 on failure. */
void *LoadEntryToBuffer(AssetEntry *entry, void *buffer)
{
#ifdef PLATFORM_PC
    /* The overlay code is part of the program: the file only supplies data, so it is read into a temporary buffer. */
    void *file = Plat_HeapAlloc(PLAT_OVERLAY_FILE_BYTES);

    (void)buffer;
    if (file == NULL) {
        return 0;
    }
    entry->buffer = file;
    if (LoadAsset(entry) || entry->size > PLAT_OVERLAY_FILE_BYTES - 0x800) {
        entry->buffer = NULL;
        Plat_HeapFree(file);
        return 0;
    }
    if (!Plat_OverlayAssetLoaded(entry, file)) {
        entry->flags &= ~1;
        entry->buffer = NULL;
        Plat_HeapFree(file);
        PLAT_TRAP();
        return 0;
    }
    entry->buffer = NULL;
    Plat_HeapFree(file);
    return entry;   /* only tested against 0: the host calls the overlay functions directly */
#else
    (entry->buffer = buffer);
    if (LoadAsset(entry)) {
        return 0;
    }
    return buffer;
#endif
}

// 0x8002DDE8
/* Octagonal distance approximation: larger + smaller / 2. */
s32 ApproxDistance2D(s32 a, s32 b)
{
    a = ABS(a);
    b = ABS(b);
    if (a < b) {
        return b + (a >> 1);
    }
    return a + (b >> 1);
}

// 0x8002DE2C
/* Same in the x/z plane of two vectors. */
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

// 0x8002DE88
/* 3D approximation: largest + (middle + smallest / 2) / 2 of the absolute differences. */
s32 ApproxDistance3D(const Vec3 *a, const Vec3 *b)
{
    s32 dx = a->x - b->x;
    s32 dy = a->y - b->y;
    s32 dz = a->z - b->z;
    s32 max;
    s32 mid;
    s32 min;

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

// 0x8002DF6C
/* Rotates the SVECTOR `in` by the Euler angles `rot` and stores the result as halfwords. */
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

// 0x8002DFE4
/* Rotates the SVECTOR `in` by the Euler angles `rot` and adds `base`: out = base + R * in. */
void RotateVectorByAnglesAdd(const void *rot, const s16 *in, const Vec3 *base, Vec3 *out)
{
    Matrix m;
    Vec3 v;

    BuildRotationMatrix(rot, &m);
    ApplyMatrix(&m, in, &v);
    out->x = base->x + v.x;
    out->y = base->y + v.y;
    (out->z = base->z + v.z);
}

// 0x8002E080
/* Distance in the x/z plane. The differences are halved until |dx| + |dz| fits 16 bits, the root is shifted back. */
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

// 0x8002E134
/* 3D distance. When one component differs by more than 0x4000 the result is 0x4000. `delta` (may be NULL)
 * receives the absolute differences. */
s32 GetDistance3D(const Vec3 *a, const Vec3 *b, Vec3 *delta)
{
    s32 t;
    u32 dx;
    u32 dy;
    u32 dz;
    u32 max;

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
        (delta->z = dz);
    }
    return SquareRoot0(dx * dx + dz * dz + dy * dy);
}

// 0x8002E210
/* Arctangent table lookup for a / b (a <= b, b != 0): ArctanTable[724 * a / b]. */
s32 LookupArctan(s32 a, s32 b)
{
    return ArctanTable[(a * 724) / b];
}

// 0x8002E274
/* Angle (4096 per turn) of the vector (x, z): z < 0 gives 0, x < 0 gives 0x400, z > 0 gives 0x800, x > 0 gives 0xC00. */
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

// 0x8002E3B4
/* Angle of the direction from `b` to `a` in the x/z plane. */
s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b)
{
    return (s16)GetVectorAngle(a->x - b->x, a->z - b->z);
}

// 0x8002E3EC
/* Signed shortest difference of two angles (4096 per turn), to - from. */
s16 GetAngleDifference(int from, int to)
{
    u32 fwd = (to - from) & 0xFFF;
    u32 back = (from - to) & 0xFFF;

    if (fwd < back) {
        return fwd;
    }
    return -(s32)back;
}

// 0x8002E420
/* Distance of two SVECTORs; the (truncated) difference is stored in `diff`. */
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

// 0x8002E494
/* Builds the rotation matrix of the Euler angles rot[0..2] (4096 per turn, fixed point 1.12). */
void BuildRotationMatrix(const void *rotp, void *matp)
{
    const s16 *rot = rotp;
    s16 *m = matp;
    s32 s0 = SIN(rot[0]);
    s32 c0 = COS(rot[0]);
    s32 s1 = SIN(rot[1]);
    s32 c1 = COS(rot[1]);
    s32 s2 = SIN(rot[2]);
    s32 c2 = COS(rot[2]);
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

// 0x8002E6AC
/* Angle (as a short) to a direction number: 0 below 0x200, 6, 4, 2 for the next three quarter turns of 0x400, then 0. */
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

// 0x8002E6E8
/* Byte table lookup (8 bytes at DirectionByteTable); 0xFF when the index (low 8 bits) is 8 or more. */
u8 LookupDirectionByte(u32 index)
{
    index &= 0xFF;
    if (index < 8) {
        return DirectionByteTable[index];
    }
    return 0xFF;
}

// 0x8002E73C
/* Normalises the vector (PsyQ VectorNormal) and clamps every component to +-0x1000. */
void NormalizeAndClampVector(Vec3 *v)
{
    VectorNormal(v, v);
    if (v->x > 0x1000 || v->x < -0x1000) v->x = v->x > 0x1000 ? 0x1000 : -0x1000;
    if (v->y > 0x1000 || v->y < -0x1000) v->y = v->y > 0x1000 ? 0x1000 : -0x1000;
    if (v->z > 0x1000 || v->z < -0x1000) (v->z = v->z > 0x1000 ? 0x1000 : -0x1000);
}

// 0x8002E7E0
/* Normalises the vector to 1.12 fixed point with an exact length, clamps to +-0x1000, returns the length.
 * A zero length leaves the vector alone. */
s32 NormalizeVectorExact(Vec3 *v)
{
    s32 len = SquareRoot0(v->x * v->x + v->y * v->y + v->z * v->z);

    if (len > 0) {
        s32 x = (s32)((u32)v->x << 12) / len;
        s32 y = (s32)((u32)v->y << 12) / len;
        s32 z = (s32)((u32)v->z << 12) / len;

        v->x = x;
        v->y = y;
        (v->z = z);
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
            (v->z = 0x1000);
        } else if (v->z < -0x1000) {
            (v->z = -0x1000);
        }
    }
    return len;
}
