/* mdec_core.c: software MDEC. Reads the STR frame bitstream (version 2: 10 bit DC, MPEG-1 run/level codes, 16 bit little
 * endian words read MSB first), turns it into the run-length halfwords the MDEC chip takes, and decodes those (dequantise,
 * inverse DCT, YCbCr -> RGB) with the chip's default quantisation table. The IDCT is floating point: the pictures are not
 * bit exact with the hardware, which uses a fixed-point version. */
#include <math.h>
#include <string.h>
#include "mdec_core.h"

#define EOB_CODE 0xFE00
#define LEN_EOB    254
#define LEN_ESCAPE 255

static const struct {
    uint16_t code;
    uint8_t len;
    uint8_t run;
    uint8_t level;
} Vlc[111] = {
#include "mdec_vlc.inc"
};
static struct {
    uint8_t len;
    uint8_t run;
    uint8_t level;
} VlcLut[65536];   /* indexed by the next 16 bits; len 0 = invalid */
static int LutReady;

static const uint8_t Zigzag[64] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };

/* the MDEC's default table (libpress), in zig-zag order */
static const uint8_t Quant[64] = {
     2, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83 };

static void BuildLut(void)
{
    int i;
    int k;

    for (i = 0; i < 111; i++) {
        int shift = 16 - Vlc[i].len;
        int base = Vlc[i].code << shift;

        for (k = 0; k < (1 << shift); k++) {
            VlcLut[base + k].len = Vlc[i].len;
            VlcLut[base + k].run = Vlc[i].run;
            VlcLut[base + k].level = Vlc[i].level;
        }
    }
    for (k = 0; k < (1 << 14); k++) {
        VlcLut[(2 << 14) + k].len = LEN_EOB;         /* 10 */
    }
    for (k = 0; k < (1 << 10); k++) {
        VlcLut[(1 << 10) + k].len = LEN_ESCAPE;      /* 000001 */
    }
    LutReady = 1;
}

/* bit reader over 16 bit little endian words, MSB first */
typedef struct {
    const uint8_t *p;
    uint32_t bits;
    uint32_t pos;
} Bits;

/* the next 16 bits */
static uint32_t Peek16(const Bits *b)
{
    uint32_t w = b->pos >> 4;
    uint32_t sh = b->pos & 15;
    uint64_t v = 0;
    int k;

    for (k = 0; k < 3; k++) {
        uint32_t o = (w + (uint32_t)k) * 2;
        uint32_t word = (o + 1 < b->bits / 8) ? (uint32_t)(b->p[o] | (b->p[o + 1] << 8)) : 0;

        v = (v << 16) | word;
    }
    return (uint32_t)((v >> (32 - sh)) & 0xFFFF);
}

int Mdec_VlcDecode(const uint8_t *bs, uint32_t bytes, uint16_t *out, int cap)
{
    Bits b;
    int n = 0;
    int want;
    int qscale;
    int version;

    if (bytes < 12) {
        return 0;
    }
    if (!LutReady) {
        BuildLut();
    }
    want = (bs[0] | (bs[1] << 8)) * 2;
    qscale = bs[4] | (bs[5] << 8);
    version = bs[6] | (bs[7] << 8);
    if (version != 2) {
        return 0;
    }
    b.p = bs + 8;
    b.bits = (bytes - 8) * 8;
    b.pos = 0;
    while (n < want && n + 70 < cap && b.pos + 10 <= b.bits) {
        int pos = 0;

        out[n++] = (uint16_t)((qscale << 10) | (Peek16(&b) >> 6));   /* DC: 10 bit signed */
        b.pos += 10;
        for (;;) {
            uint32_t w = Peek16(&b);
            int len = VlcLut[w].len;
            int run;
            int level;

            if (len == LEN_EOB) {
                b.pos += 2;
                break;
            }
            if (len == LEN_ESCAPE) {   /* 6 bit prefix, 6 bit run, 10 bit signed level */
                run = (int)((w >> 4) & 0x3F);
                b.pos += 12;
                level = (int)(Peek16(&b) >> 6);
                b.pos += 10;
                if (level & 0x200) {
                    level -= 0x400;
                }
            } else if (len == 0) {     /* invalid code: give up on the rest of the frame */
                out[n++] = EOB_CODE;
                return n;
            } else {
                run = VlcLut[w].run;
                level = VlcLut[w].level;
                {   /* the sign bit follows the code; for 16 bit codes it is outside the 16 bit window */
                    Bits sb = b;

                    sb.pos += (uint32_t)len;
                    if (Peek16(&sb) & 0x8000) {
                        level = -level;
                    }
                }
                b.pos += (uint32_t)len + 1;
            }
            pos += run + 1;
            if (pos > 63 || b.pos > b.bits) {
                break;
            }
            out[n++] = (uint16_t)((run << 10) | (level & 0x3FF));
        }
        out[n++] = EOB_CODE;
    }
    return n;
}

/* ---- inverse DCT ---- */
static float CosT[8][8];
static int CosReady;

static void IdctBlock(const int *coef, int *outv)
{
    float tmp[64];
    int x;
    int y;
    int u;

    if (!CosReady) {
        for (x = 0; x < 8; x++) {
            for (u = 0; u < 8; u++) {
                CosT[x][u] = (float)(cos((2 * x + 1) * u * 3.14159265358979 / 16.0) * (u == 0 ? 0.35355339059327373 : 0.5));
            }
        }
        CosReady = 1;
    }
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            float s = 0;

            for (u = 0; u < 8; u++) {
                s += (float)coef[y * 8 + u] * CosT[x][u];
            }
            tmp[y * 8 + x] = s;
        }
    }
    for (x = 0; x < 8; x++) {
        for (y = 0; y < 8; y++) {
            float s = 0;
            int v;

            for (u = 0; u < 8; u++) {
                s += tmp[u * 8 + x] * CosT[y][u];
            }
            v = (int)lrintf(s);
            outv[y * 8 + x] = v < -128 ? -128 : v > 127 ? 127 : v;
        }
    }
}

/* reads the codes of one block and returns its 8x8 samples */
static void DecodeBlock(const uint16_t **pp, const uint16_t *end, int *samples)
{
    int coef[64];
    int pos = 0;
    int qscale;
    const uint16_t *p = *pp;

    memset(coef, 0, sizeof(coef));
    if (p < end) {
        uint16_t h = *p++;
        int dc = h & 0x3FF;

        qscale = h >> 10;
        if (dc & 0x200) {
            dc -= 0x400;
        }
        coef[0] = dc * Quant[0];
        while (p < end) {
            int run;
            int level;
            int v;

            h = *p++;
            if (h == EOB_CODE) {
                break;
            }
            run = h >> 10;
            level = h & 0x3FF;
            if (level & 0x200) {
                level -= 0x400;
            }
            pos += run + 1;
            if (pos > 63) {
                continue;
            }
            v = ((level < 0 ? -level : level) * Quant[pos] * qscale) >> 3;
            if (level < 0) {
                v = -v;
            }
            coef[Zigzag[pos]] = v < -1024 ? -1024 : v > 1023 ? 1023 : v;
        }
    }
    *pp = p;
    IdctBlock(coef, samples);
}

static int Clip255(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

void Mdec_Macroblock(const uint16_t **pp, const uint16_t *end, int is24, int stp, uint8_t *dst, int stride)
{
    int cr[64];
    int cb[64];
    int y[4][64];
    int x;
    int yy;

    DecodeBlock(pp, end, cr);
    DecodeBlock(pp, end, cb);
    for (x = 0; x < 4; x++) {
        DecodeBlock(pp, end, y[x]);
    }
    for (yy = 0; yy < 16; yy++) {
        for (x = 0; x < 16; x++) {
            int lum = y[(yy >> 3) * 2 + (x >> 3)][(yy & 7) * 8 + (x & 7)] + 128;
            int cv = cr[(yy >> 1) * 8 + (x >> 1)];
            int cu = cb[(yy >> 1) * 8 + (x >> 1)];
            int r = Clip255(lum + (int)lrintf(1.402f * (float)cv));
            int g = Clip255(lum - (int)lrintf(0.3437f * (float)cu + 0.7143f * (float)cv));
            int b = Clip255(lum + (int)lrintf(1.772f * (float)cu));
            uint8_t *d = dst + yy * stride;

            if (is24) {
                d += x * 3;
                d[0] = (uint8_t)r; d[1] = (uint8_t)g; d[2] = (uint8_t)b;
            } else {
                uint16_t px = (uint16_t)((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | (stp ? 0x8000 : 0));

                d += x * 2;
                d[0] = (uint8_t)px; d[1] = (uint8_t)(px >> 8);
            }
        }
    }
}
