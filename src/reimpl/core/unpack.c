/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004F924-0x8004FC18: hypothetical source file core/unpack.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "core/unpack.h"

GVAR(u32, HeapParams, []);         /* 6 words, see SetHeapParams */

/* One step of a lagged add-with-carry checksum over HeapParams[0..5]; returns the new low 16 bits. */
// 0x8004F924
int GetRandomNumber(void)
{
    u32 a = HeapParams[4];
    u32 b = HeapParams[1];
    u32 sum = a + b;
    int i;

    if (sum < a) {
        sum++;
    }
    HeapParams[0] = sum + HeapParams[5] + 1;
    for (i = 0; i < 5; i++) {
        HeapParams[i + 1] = HeapParams[i];
    }
    return (u16)HeapParams[0];
}

/* Unpacks `src` to `dst`; a leading "LZNP" header (8 bytes: magic and big endian size) is skipped. */
// 0x8004F99C
void UnpackData(void *src, void *dst)
{
    const u8 *p = src;

    if (p[0] == 'L' && p[1] == 'Z' && p[2] == 'N' && p[3] == 'P') {
        p += 8;
    }
    DecompressData(p, dst);
}

/* Size of the unpacked data: the big endian word of an "LZNP" header, otherwise counted by GetDecompressedSize. */
// 0x8004FA00
int GetUnpackedSize(void *a)
{
    const u8 *p = a;

    if (p[0] == 'L' && p[1] == 'Z' && p[2] == 'N' && p[3] == 'P') {
        return (p[4] << 24) + (p[5] << 16) + (p[6] << 8) + p[7];
    }
    return GetDecompressedSize(p);
}

/* Data decompressor (LZSS variant). Control bytes come in groups of 8 flags (LSB first, refilled with the next
 * source byte): flag 0 = copy one literal, flag 1 = back reference. A reference starts with byte b: b >= 0x60 ->
 * length 2, distance 0x100 - b; otherwise length b >> 4 (+3, or 8 + next byte when it is 5), distance
 * ((b & 15) << 8) | next byte; distance 0 ends the stream. */
// 0x8004FA94
void DecompressData(const u8 *src, u8 *dst)
{
    u32 flags = 0;
    u32 b, len, dist;
    const u8 *from;

    for (;;) {
        flags >>= 1;
        for (;;) {
            if (!(flags & 0xFF00)) {
                flags = *src++ | 0xFF00;
            }
            if (!(flags & 1)) {
                *dst++ = *src++;
                break;
            }
            b = *src++;
            if (b >= 0x60) {
                dist = 0x100 - b;
                len = 2;
            } else {
                len = b >> 4;
                dist = ((b & 0xF) << 8) | *src;
                src++;
                if (dist == 0) {
                    return;
                }
                if (len == 5) {
                    len = *src++ + 8;
                } else {
                    len += 3;
                }
            }
            if (len == 0) {
                break;
            }
            from = dst - dist;
            do {
                *dst++ = *from++;
            } while (--len != 0);
            flags >>= 1;
        }
    }
}

/* Same walk as DecompressData without writing: returns the size of the unpacked data. */
// 0x8004FB64
u32 GetDecompressedSize(const u8 *src)
{
    u32 flags = 0;
    u32 size = 0;
    u32 b, len, dist;

    for (;;) {
        flags >>= 1;
        for (;;) {
            if (!(flags & 0xFF00)) {
                flags = *src++ | 0xFF00;
            }
            if (!(flags & 1)) {
                src++;
                size++;
                break;
            }
            b = *src++;
            if (b >= 0x60) {
                len = 2;
            } else {
                len = b >> 4;
                dist = ((b & 0xF) << 8) | *src;
                src++;
                if (dist == 0) {
                    return size;
                }
                if (len == 5) {
                    len = *src++ + 8;
                } else {
                    len += 3;
                }
            }
            if (len == 0) {
                break;
            }
            do {
                size++;
            } while (--len != 0);
            flags >>= 1;
        }
    }
}
