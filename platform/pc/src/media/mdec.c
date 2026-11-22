/* PC backend: the MDEC (libpress DecDCT* calls). The chip is emulated in software (mdec_core.c):
 *   DecDCTvlc2   frame bitstream (from StGetNext) -> MDEC run-length codes
 *   DecDCTin     hands the codes to the chip (mode bit 0 = 24 bit output, bit 1 = set bit 15 of 15 bit pixels)
 *   DecDCTout    decodes the next macroblock column into the buffer, then calls the output callback
 * On the hardware the output is a DMA that ends with an interrupt; here it completes at once, inside DecDCTout, so the
 * game's callback (which uploads the column and starts the next DecDCTout) runs recursively down to the last column. */
#include <stdio.h>
#include <string.h>
#include "types.h"
#include "plat_host.h"
#include "mdec_core.h"

#define MAX_CODES 200000

typedef void (*DecoderCb)(void);

static DecoderCb OutCb;
static uint16_t Codes[MAX_CODES];
static const uint16_t *Cur;
static const uint16_t *End;
static int InMode;

u32 Strmovie_FrameBytes(const void *addr);   /* strmovie.c: size of the frame handed out by StGetNext */

void DecDCTReset(int mode)
{
    (void)mode;
    OutCb = NULL;
    Cur = End = NULL;
}

void DecDCTvlcSize2(int size)
{
    (void)size;
}

int DecDCTvlcBuild(void *buf)
{
    (void)buf;
    return 0;
}

void DecDCToutCallback(DecoderCb cb)
{
    OutCb = cb;
}

/* out[0] = 0x3800 << 16 | number of 32 bit words that follow, then the halfword codes (padded to a word) */
void DecDCTvlc2(u32 *bs, u32 *out, void *table)
{
    u32 bytes = Strmovie_FrameBytes(bs);
    int n = bytes != 0 ? Mdec_VlcDecode((const uint8_t *)bs, bytes, (uint16_t *)(out + 1), 0x20400 / 2 - 2) : 0;

    (void)table;
    if (n & 1) {
        ((uint16_t *)(out + 1))[n++] = 0xFE00;
    }
    out[0] = 0x38000000u | (u32)(n / 2);
}

void DecDCTin(void *data, int mode)
{
    const u32 *in = (const u32 *)data;
    int n = (int)(in[0] & 0xFFFF) * 2;

    if (n > MAX_CODES) {
        n = MAX_CODES;
    }
    memcpy(Codes, in + 1, (size_t)n * 2);
    Cur = Codes;
    End = Codes + n;
    InMode = mode;
}

/* size is in 32 bit words */
void DecDCTout(void *data, int size)
{
    int is24 = InMode & 1;
    int bpp = is24 ? 3 : 2;
    int stride = 16 * bpp;
    int rows = size * 4 / stride;
    int mbs = rows / 16;
    int i;
    uint8_t *d = (uint8_t *)data;

    for (i = 0; i < mbs; i++) {
        const uint16_t *p = Cur;

        Mdec_Macroblock(&p, End, is24, (InMode & 2) != 0, d + i * 16 * stride, stride);
        Cur = p;
    }
    if (OutCb != NULL) {
        OutCb();
    }
}
