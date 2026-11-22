/* PC backend: software GTE (the PS1 geometry coprocessor) and the PsyQ libgte calls built on it.
 * Register numbers and command words are the hardware's (see include/gte.h). Saturation flags are not tracked. The libgte functions work on
 * raw pointers (no game headers): MATRIX = { s16 m[3][3]; s16 pad; s32 t[3]; }, SVECTOR = { s16 x, y, z, pad }, VECTOR = { s32 x, y, z }. */
#include <string.h>
#include <math.h>
#include "gte.h"

#define VXY(n)  D[(n) * 2]
#define VZ(n)   ((s16)D[(n) * 2 + 1])
#define RGBC    D[6]
#define OTZ     D[7]
#define IR(n)   ((s16)D[8 + (n)])         /* IR0..IR3 */
#define SXY(n)  D[12 + (n)]
#define SZ(n)   ((u16)D[16 + (n)])
#define MAC(n)  ((s32)D[24 + (n)])        /* MAC0..MAC3 */

typedef long long s64;

static u32 D[32];   /* data registers */
static u32 C[32];   /* control registers */

static s32 SatS16(s64 v, int lm)
{
    s64 lo = lm ? 0 : -0x8000;

    return (s32)(v < lo ? lo : v > 0x7FFF ? 0x7FFF : v);
}

static int Clz32(u32 v, int neg)
{
    int n = 0;
    u32 m = 0x80000000u;

    if (neg) v = ~v;
    while (m != 0 && (v & m)) {
        n++;
        m >>= 1;
    }
    return n;
}

void Gte_Mtc2(int n, u32 v)
{
    n &= 31;
    switch (n) {
    case 15:
        D[12] = D[13];
        D[13] = D[14];
        D[14] = v;
        D[15] = v;
        break;
    case 28:
        D[28] = v;
        D[9] = (u32)(s32)((v & 0x1F) << 7);
        D[10] = (u32)(s32)(((v >> 5) & 0x1F) << 7);
        D[11] = (u32)(s32)(((v >> 10) & 0x1F) << 7);
        break;
    case 30:
        D[30] = v;
        D[31] = (u32)((s32)v < 0 ? Clz32(v, 1) : Clz32(v, 0));
        if (v == 0) D[31] = 32;
        break;
    case 29:
    case 31:
        break;
    default:
        D[n] = v;
        break;
    }
}

u32 Gte_Mfc2(int n)
{
    n &= 31;
    switch (n) {
    case 1: case 3: case 5: case 8: case 9: case 10: case 11:
        return (u32)(s32)(s16)D[n];
    case 7: case 16: case 17: case 18: case 19:
        return D[n] & 0xFFFF;
    case 15:
        return D[14];
    case 28:
    case 29: {
        int r = IR(1) >> 7;
        int g = IR(2) >> 7;
        int b = IR(3) >> 7;

        r = r < 0 ? 0 : r > 31 ? 31 : r;
        g = g < 0 ? 0 : g > 31 ? 31 : g;
        b = b < 0 ? 0 : b > 31 ? 31 : b;
        return (u32)(r | (g << 5) | (b << 10));
    }
    default:
        return D[n];
    }
}

void Gte_Lwc2(int n, const void *p)
{
    u32 v;

    memcpy(&v, p, 4);
    Gte_Mtc2(n, v);
}

void Gte_Swc2(int n, void *p)
{
    u32 v = Gte_Mfc2(n);

    memcpy(p, &v, 4);
}

void Gte_Ctc2(int n, u32 v)
{
    C[n & 31] = v;
}


void Gte_SetRot(const void *m)
{
    memcpy(&C[0], m, 5 * 4);   /* control registers 0..4: the 3x3 rotation matrix */
}

/* ---- commands ---- */
static s32 Mat(int base, int i, int j)
{
    int idx = i * 3 + j;

    return (s16)(C[base + idx / 2] >> ((idx & 1) * 16));
}

static void PushSxy(s64 x, s64 y)
{
    x = x < -0x400 ? -0x400 : x > 0x3FF ? 0x3FF : x;
    y = y < -0x400 ? -0x400 : y > 0x3FF ? 0x3FF : y;
    D[12] = D[13];
    D[13] = D[14];
    D[14] = (u32)(u16)(s16)x | ((u32)(u16)(s16)y << 16);
}

static void PushSz(s64 z)
{
    D[16] = D[17];
    D[17] = D[18];
    D[18] = D[19];
    D[19] = (u32)(z < 0 ? 0 : z > 0xFFFF ? 0xFFFF : z);
}

static void PushColor(s32 m1, s32 m2, s32 m3)
{
    int r = m1 >> 4;
    int g = m2 >> 4;
    int b = m3 >> 4;

    r = r < 0 ? 0 : r > 255 ? 255 : r;
    g = g < 0 ? 0 : g > 255 ? 255 : g;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    D[20] = D[21];
    D[21] = D[22];
    D[22] = (u32)r | ((u32)g << 8) | ((u32)b << 16) | (RGBC & 0xFF000000);
}

/* Perspective transform of vertex n (RTPS); the depth queue part only when `last`. */
static void Rtps(int n, int sf, int lm)
{
    s64 vx = (s16)VXY(n);
    s64 vy = (s16)(VXY(n) >> 16);
    s64 vz = VZ(n);
    s64 m[3];
    s64 q;
    s64 h = C[26] & 0xFFFF;
    s64 div;
    int i;

    for (i = 0; i < 3; i++) {
        s64 t = ((s64)(s32)C[5 + i] << 12) + Mat(0, i, 0) * vx + Mat(0, i, 1) * vy + Mat(0, i, 2) * vz;

        m[i] = t >> (sf * 12);
        D[25 + i] = (u32)(s32)m[i];
    }
    D[9] = (u32)SatS16(m[0], lm);
    D[10] = (u32)SatS16(m[1], lm);
    D[11] = (u32)SatS16(m[2], lm);
    {
        s64 z = m[2] >> ((1 - sf) * 12);

        PushSz(z);
    }
    {
        u32 sz3 = D[19];

        if (sz3 == 0 || h * 2 > (s64)sz3 * 2 + 0xFFFF * 2) {
            div = 0x1FFFF;
        } else {
            div = ((h * 0x20000 / sz3) + 1) / 2;
            if (div > 0x1FFFF) div = 0x1FFFF;
        }
    }
    q = div;
    PushSxy(((s64)(s32)C[24] + (s64)IR(1) * q) >> 16, ((s64)(s32)C[25] + (s64)IR(2) * q) >> 16);
    {
        s64 m0 = (s64)(s32)C[28] + (s64)(s32)C[27] * q;

        D[24] = (u32)(s32)m0;
        D[8] = (u32)SatS16(m0 >> 12, 1) & 0xFFFF;
        if ((s64)(m0 >> 12) > 0x1000) D[8] = 0x1000;
    }
}

static void Nclip(void)
{
    s32 x0 = (s16)SXY(0);
    s32 y0 = (s16)(SXY(0) >> 16);
    s32 x1 = (s16)SXY(1);
    s32 y1 = (s16)(SXY(1) >> 16);
    s32 x2 = (s16)SXY(2);
    s32 y2 = (s16)(SXY(2) >> 16);

    D[24] = (u32)(s32)(x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1);
}

static void SetMacIr(int i, s64 value, int sf, int lm)
{
    s32 result = (s32)(value >> (sf * 12));

    D[25 + i] = (u32)result;
    D[9 + i] = (u32)SatS16(result, lm);
}

static void TransformVector(int matrix, int translation, int v, int sf, int lm)
{
    s64 vec[3];
    int i;

    if (v == 3) {
        vec[0] = IR(1); vec[1] = IR(2); vec[2] = IR(3);
    } else {
        vec[0] = (s16)VXY(v); vec[1] = (s16)(VXY(v) >> 16); vec[2] = VZ(v);
    }
    for (i = 0; i < 3; i++) {
        s32 x;
        s32 y;
        s32 z;
        s64 value = 0;

        if (matrix != 3) {
            x = Mat(matrix * 8, i, 0);
            y = Mat(matrix * 8, i, 1);
            z = Mat(matrix * 8, i, 2);
        } else if (i == 0) {
            /* The reserved matrix selector exposes these register values. */
            y = (RGBC & 0xFF) * 16;
            x = -y;
            z = IR(0);
        } else {
            x = y = z = i == 1 ? Mat(0, 0, 2) : Mat(0, 1, 1);
        }
        /* The far-color selector drops its translation and first product. */
        if (translation != 2) {
            value = x * vec[0];
            if (translation != 3) {
                value += (s64)(s32)C[5 + translation * 8 + i] * ONE;
            }
        }
        SetMacIr(i, value + y * vec[1] + z * vec[2], sf, lm);
    }
}

/* Interpolates unshifted color products towards the far color using IR0. */
static void DepthCue(const s64 color[3], int sf, int lm)
{
    int i;

    for (i = 0; i < 3; i++) {
        s64 d = ((s64)(s32)C[21 + i] * ONE - color[i]) >> (sf * 12);
        s64 ir = SatS16(d, 0);

        SetMacIr(i, color[i] + (s64)IR(0) * ir, sf, lm);
    }
}

static void Dpc(u32 c, int sf, int lm)
{
    const s64 color[3] = { (c & 0xFF) << 16, ((c >> 8) & 0xFF) << 16, ((c >> 16) & 0xFF) << 16 };

    DepthCue(color, sf, lm);
    PushColor(MAC(1), MAC(2), MAC(3));
}

static void ModulateColor(int depthCue, int sf, int lm)
{
    s64 color[3];
    int i;

    for (i = 0; i < 3; i++) {
        color[i] = (s32)((RGBC >> (i * 8)) & 0xFF) * IR(1 + i) * 16;
    }
    if (depthCue) {
        DepthCue(color, sf, lm);
    } else {
        for (i = 0; i < 3; i++) {
            SetMacIr(i, color[i], sf, lm);
        }
    }
}

static void LightColor(int vertices, int modulate, int depthCue, int sf, int lm)
{
    int i;
    int iterations = vertices != 0 ? vertices : 1;

    /* A zero vector count selects the existing IR vector for CC/CDP. */
    for (i = 0; i < iterations; i++) {
        if (vertices != 0) {
            TransformVector(1, 3, i, sf, lm);   /* light matrix times normal */
        }
        TransformVector(2, 1, 3, sf, lm);       /* color matrix plus background */
        if (modulate) {
            ModulateColor(depthCue, sf, lm);
        }
        PushColor(MAC(1), MAC(2), MAC(3));
    }
}

static void AverageDepth(int count)
{
    s32 sum = SZ(1) + SZ(2) + SZ(3);
    s32 depth;
    s64 result;

    if (count == 4) {
        sum += SZ(0);
    }
    result = (s64)(s16)C[count == 3 ? 29 : 30] * sum;
    D[24] = (u32)result;
    depth = (s32)(result >> 12);
    OTZ = depth < 0 ? 0 : depth > 0xFFFF ? 0xFFFF : (u32)depth;
}

void Gte_Command(u32 w)
{
    int sf = (w >> 19) & 1;
    int lm = (w >> 10) & 1;
    int i;

    switch (w & 0x3F) {
    case 0x01: Rtps(0, sf, lm); break;
    case 0x30: Rtps(0, sf, lm); Rtps(1, sf, lm); Rtps(2, sf, lm); break;
    case 0x06: Nclip(); break;
    case 0x0C: {   /* OP: cross product of the rotation diagonal and IR */
        s32 x = IR(1);
        s32 y = IR(2);
        s32 z = IR(3);
        s32 dx = Mat(0, 0, 0);
        s32 dy = Mat(0, 1, 1);
        s32 dz = Mat(0, 2, 2);

        SetMacIr(0, dy * z - dz * y, sf, lm);
        SetMacIr(1, dz * x - dx * z, sf, lm);
        SetMacIr(2, dx * y - dy * x, sf, lm);
        break;
    }
    case 0x10: Dpc(RGBC, sf, lm); break;
    case 0x11: {   /* INTPL */
        const s64 color[3] = { IR(1) * ONE, IR(2) * ONE, IR(3) * ONE };

        DepthCue(color, sf, lm);
        PushColor(MAC(1), MAC(2), MAC(3));
        break;
    }
    case 0x12: TransformVector((w >> 17) & 3, (w >> 13) & 3, (w >> 15) & 3, sf, lm); break;
    case 0x13: LightColor(1, 1, 1, sf, lm); break;   /* NCDS */
    case 0x14: LightColor(0, 1, 1, sf, lm); break;   /* CDP */
    case 0x16: LightColor(3, 1, 1, sf, lm); break;   /* NCDT */
    case 0x1B: LightColor(1, 1, 0, sf, lm); break;   /* NCCS */
    case 0x1C: LightColor(0, 1, 0, sf, lm); break;   /* CC */
    case 0x1E: LightColor(1, 0, 0, sf, lm); break;   /* NCS */
    case 0x20: LightColor(3, 0, 0, sf, lm); break;   /* NCT */
    case 0x28:   /* SQR */
        for (i = 0; i < 3; i++) {
            s32 ir = IR(1 + i);

            SetMacIr(i, ir * ir, sf, lm);
        }
        break;
    case 0x29:   /* DCPL */
        ModulateColor(1, sf, lm);
        PushColor(MAC(1), MAC(2), MAC(3));
        break;
    case 0x2A:
        for (i = 0; i < 3; i++) {
            Dpc(D[20], sf, lm);
        }
        break;
    case 0x2D: AverageDepth(3); break;
    case 0x2E: AverageDepth(4); break;
    case 0x3D:   /* GPF */
    case 0x3E: { /* GPL */
        s64 m[3];

        for (i = 0; i < 3; i++) {
            s64 base = (w & 0x3F) == 0x3E ? ((s64)MAC(1 + i) << (sf * 12)) : 0;

            m[i] = (base + (s64)IR(0) * IR(1 + i)) >> (sf * 12);
            D[25 + i] = (u32)(s32)m[i];
            D[9 + i] = (u32)SatS16(m[i], lm);
        }
        PushColor((s32)m[0], (s32)m[1], (s32)m[2]);
        break;
    }
    case 0x3F: LightColor(3, 1, 0, sf, lm); break;   /* NCCT */
    default: break;   /* Reserved opcodes have no defined operation. */
    }
}

/* ---- libgte (PsyQ) ---- */
typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} PMat;
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} SVec;
typedef struct {
    s32 x;
    s32 y;
    s32 z;
} LVec;

static u32 MatStack[20][8];
static int MatSp;

void InitGeom(void)
{
    C[24] = 0; C[25] = 0;          /* OFX, OFY */
    C[26] = 1000;                  /* H */
    C[27] = 0; C[28] = 0;
    C[29] = 0x155; C[30] = 0x100;  /* ZSF3, ZSF4 */
}

void SetGeomOffset(s32 x, s32 y)
{
    C[24] = (u32)(x << 16);
    C[25] = (u32)(y << 16);
}

void SetGeomScreen(int h)
{
    C[26] = (u32)h;
}

void SetRotMatrix(void *m)
{
    Gte_SetRot(m);
}

void SetTransMatrix(void *m)
{
    const PMat *p = (const PMat *)m;
    C[5] = (u32)p->t[0];
    C[6] = (u32)p->t[1];
    C[7] = (u32)p->t[2];
}

void TransMatrix(void *m, void *t)
{
    memcpy(((PMat *)m)->t, t, 12);
}

void SetBackColor(int r, int g, int b)
{
    C[13] = (u32)(r << 4);
    C[14] = (u32)(g << 4);
    C[15] = (u32)(b << 4);
}

void SetFarColor(int r, int g, int b)
{
    C[21] = (u32)(r << 4);
    C[22] = (u32)(g << 4);
    C[23] = (u32)(b << 4);
}


void SetFogNearFar(int a, int b, int h)
{
    if (b == a || h == 0) return;
    C[27] = (u32)(s32)((((s64)-a * b / (b - a)) * 256) / h);
    C[28] = (u32)(s32)(((s64)b * 4096 / (b - a)) * 4096);
}

void PushMatrix(void)
{
    if (MatSp < 20) memcpy(MatStack[MatSp++], &C[0], 8 * 4);
}

void PopMatrix(void)
{
    if (MatSp > 0) memcpy(&C[0], MatStack[--MatSp], 8 * 4);
}

static void Rot(const PMat *m, const s64 v[3], s64 out[3])
{
    int i;

    for (i = 0; i < 3; i++) {
        out[i] = ((s64)m->m[i][0] * v[0] + (s64)m->m[i][1] * v[1] + (s64)m->m[i][2] * v[2]) >> 12;
    }
}

void ApplyMatrix(void *m, const s16 *in, void *out)
{
    s64 v[3] = { in[0], in[1], in[2] };
    s64 o[3];
    LVec *r = (LVec *)out;

    Gte_SetRot(m);
    Rot((const PMat *)m, v, o);
    r->x = (s32)o[0]; r->y = (s32)o[1]; r->z = (s32)o[2];
}

void ApplyMatrixLV(void *m, void *in, void *out)
{
    const LVec *i = (const LVec *)in;
    s64 v[3] = { i->x, i->y, i->z };
    s64 o[3];
    LVec *r = (LVec *)out;

    Gte_SetRot(m);
    Rot((const PMat *)m, v, o);
    r->x = (s32)o[0]; r->y = (s32)o[1]; r->z = (s32)o[2];
}

void ApplyMatrixSV(void *m, void *in, void *out)
{
    const SVec *i = (const SVec *)in;
    s64 v[3] = { i->x, i->y, i->z };
    s64 o[3];
    SVec *r = (SVec *)out;

    Gte_SetRot(m);
    Rot((const PMat *)m, v, o);
    r->x = (s16)SatS16(o[0], 0); r->y = (s16)SatS16(o[1], 0); r->z = (s16)SatS16(o[2], 0);
}

void ApplyRotMatrix(s16 *in, s32 *out)
{
    PMat rt;
    s64 v[3] = { in[0], in[1], in[2] };
    s64 o[3];

    memcpy(&rt, &C[0], 20);
    Rot(&rt, v, o);
    out[0] = (s32)o[0]; out[1] = (s32)o[1]; out[2] = (s32)o[2];
}

void ApplyRotMatrixLV(void *in, void *out)
{
    PMat rt;
    const LVec *i = (const LVec *)in;
    s64 v[3] = { i->x, i->y, i->z };
    s64 o[3];
    LVec *r = (LVec *)out;

    memcpy(&rt, &C[0], 20);
    Rot(&rt, v, o);
    r->x = (s32)o[0]; r->y = (s32)o[1]; r->z = (s32)o[2];
}

/* r = a * b (3x3, 4096 = 1.0) */
static void MulM(const PMat *a, const PMat *b, PMat *r)
{
    PMat t;
    int i;
    int j;

    memset(&t, 0, sizeof(t));
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            t.m[i][j] = (s16)(((s32)a->m[i][0] * b->m[0][j] + (s32)a->m[i][1] * b->m[1][j] + (s32)a->m[i][2] * b->m[2][j]) >> 12);
        }
    }
    memcpy(r->m, t.m, sizeof(t.m));
}

void MulMatrix(void *a, void *b)   /* a = a * b */
{
    MulM((PMat *)a, (PMat *)b, (PMat *)a);
}
void MulMatrix2(void *a, void *b)   /* b = a * b */
{
    MulM((PMat *)a, (PMat *)b, (PMat *)b);
}

void MulRotMatrix(void *m0)   /* m0 = RT * m0, also loaded into RT */
{
    PMat rt;

    memset(&rt, 0, sizeof(rt));
    memcpy(&rt, &C[0], 20);
    MulM(&rt, (PMat *)m0, (PMat *)m0);
    Gte_SetRot(m0);
}

void ScaleMatrix(void *m, void *s)
{
    PMat *p = (PMat *)m;
    const LVec *v = (const LVec *)s;
    int i;

    for (i = 0; i < 3; i++) {
        p->m[i][0] = (s16)(((s32)p->m[i][0] * v->x) >> 12);
        p->m[i][1] = (s16)(((s32)p->m[i][1] * v->y) >> 12);
        p->m[i][2] = (s16)(((s32)p->m[i][2] * v->z) >> 12);
    }
}

void ScaleMatrixL(void *m, void *s)
{
    ScaleMatrix(m, s);
}


long RotTransPers(void *v0, s32 *sxy, s32 *p, s32 *flag)
{
    D[0] = ((u32 *)v0)[0]; D[1] = ((u32 *)v0)[1];
    Rtps(0, 1, 0);
    *sxy = (s32)D[14];
    *p = (s32)(s16)D[8];
    *flag = 0;
    return (long)(SZ(3) >> 2);
}

long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *s0, s32 *s1, s32 *s2, s32 *s3, s32 *p, s32 *flag)
{
    D[0] = ((u32 *)v0)[0]; D[1] = ((u32 *)v0)[1];
    D[2] = ((u32 *)v1)[0]; D[3] = ((u32 *)v1)[1];
    D[4] = ((u32 *)v2)[0]; D[5] = ((u32 *)v2)[1];
    Gte_Command(0x4A280030);
    *s0 = (s32)D[12]; *s1 = (s32)D[13]; *s2 = (s32)D[14];
    D[0] = ((u32 *)v3)[0]; D[1] = ((u32 *)v3)[1];
    Rtps(0, 1, 0);
    *s3 = (s32)D[14];
    *p = (s32)(s16)D[8];
    *flag = 0;
    return (long)(SZ(3) >> 2);
}

static s32 Avsz3(void)
{
    s64 v = ((s64)(s32)C[29] * (SZ(1) + SZ(2) + SZ(3))) >> 12;

    return (s32)(v < 0 ? 0 : v > 0xFFFF ? 0xFFFF : v);
}

long RotNclip3(void *v0, void *v1, void *v2, s32 *s0, s32 *s1, s32 *s2, s32 *p, s32 *otz, s32 *flag)
{
    D[0] = ((u32 *)v0)[0]; D[1] = ((u32 *)v0)[1];
    D[2] = ((u32 *)v1)[0]; D[3] = ((u32 *)v1)[1];
    D[4] = ((u32 *)v2)[0]; D[5] = ((u32 *)v2)[1];
    Gte_Command(0x4A280030);
    Nclip();
    *s0 = (s32)D[12]; *s1 = (s32)D[13]; *s2 = (s32)D[14];
    *p = (s32)(s16)D[8];
    *otz = Avsz3() ;
    *flag = 0;
    return (long)(s32)D[24];
}

long RotNclip4(void *v0, void *v1, void *v2, void *v3, s32 *s0, s32 *s1, s32 *s2, s32 *s3, s32 *p, s32 *otz, s32 *flag)
{
    long r = RotNclip3(v0, v1, v2, s0, s1, s2, p, otz, flag);
    s64 z4;

    D[0] = ((u32 *)v3)[0]; D[1] = ((u32 *)v3)[1];
    Rtps(0, 1, 0);
    *s3 = (s32)D[14];
    z4 = ((s64)(s32)C[30] * (SZ(0) + SZ(1) + SZ(2) + SZ(3))) >> 12;
    *otz = (s32)(z4 < 0 ? 0 : z4 > 0xFFFF ? 0xFFFF : z4);
    return r;
}

long RotTransSV(void *v0, void *v1, s32 *flag)
{
    const SVec *i = (const SVec *)v0;
    SVec *o = (SVec *)v1;
    s64 m[3];
    int k;

    for (k = 0; k < 3; k++) {
        m[k] = (((s64)(s32)C[5 + k] << 12) + Mat(0, k, 0) * i->x + Mat(0, k, 1) * i->y + Mat(0, k, 2) * i->z) >> 12;
    }
    o->x = (s16)SatS16(m[0], 0); o->y = (s16)SatS16(m[1], 0); o->z = (s16)SatS16(m[2], 0);
    *flag = 0;
    return 0;
}

void DpqColor(const u8 *v, s32 p, u8 *out)
{
    u32 col = v[0] | (v[1] << 8) | (v[2] << 16) | ((u32)v[3] << 24);
    int k;

    RGBC = col;
    D[8] = (u32)p;
    Dpc(col, 1, 1);
    for (k = 0; k < 3; k++) out[k] = (u8)(D[22] >> (8 * k));
    out[3] = v[3];
}

void LoadAverage12(s32 *a, s32 *b, int pa, int pb, s32 *out)
{
    int i;

    for (i = 0; i < 3; i++) out[i] = (s32)(((s64)a[i] * pa + (s64)b[i] * pb) >> 12);
}

void LoadAverageCol(u8 *a, u8 *b, int pa, int pb, u8 *out)
{
    int i;

    for (i = 0; i < 3; i++) {
        int v = (a[i] * pa + b[i] * pb) >> 12;

        out[i] = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
}

void OuterProduct0(void *v0, void *v1, void *v2)
{
    const LVec *a = (const LVec *)v0;
    const LVec *b = (const LVec *)v1;
    LVec *r = (LVec *)v2;
    LVec t;

    t.x = (s32)(((s64)a->y * b->z - (s64)a->z * b->y) >> 12);
    t.y = (s32)(((s64)a->z * b->x - (s64)a->x * b->z) >> 12);
    t.z = (s32)(((s64)a->x * b->y - (s64)a->y * b->x) >> 12);
    *r = t;
}

s32 SquareRoot0(s32 v)
{
    return v <= 0 ? 0 : (s32)sqrt((double)(u32)v);
}

s32 VectorNormal(void *v0, void *v1)
{
    const LVec *a = (const LVec *)v0;
    LVec *r = (LVec *)v1;
    double len = sqrt((double)a->x * a->x + (double)a->y * a->y + (double)a->z * a->z);
    LVec t;

    if (len < 1.0) {
        t.x = t.y = t.z = 0;
    } else {
        t.x = (s32)(a->x * 4096.0 / len); t.y = (s32)(a->y * 4096.0 / len); t.z = (s32)(a->z * 4096.0 / len);
    }
    *r = t;
    return (s32)len;
}

void VectorNormalSS(const void *v0, void *v1)
{
    const SVec *a = (const SVec *)v0;
    SVec *r = (SVec *)v1;
    double len = sqrt((double)a->x * a->x + (double)a->y * a->y + (double)a->z * a->z);
    SVec t;

    if (len < 1.0) {
        t.x = t.y = t.z = 0;
    } else {
        t.x = (s16)(a->x * 4096.0 / len); t.y = (s16)(a->y * 4096.0 / len); t.z = (s16)(a->z * 4096.0 / len);
    }
    t.pad = 0;
    *r = t;
}
