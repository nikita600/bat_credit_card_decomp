/* mdec_core.h: software MDEC (macroblock decoder of the PS1) and the STR "version 2" bitstream reader. No SDK or host
 * dependencies, so it can be tested on its own (compare with ffmpeg's psx-mdec decoder). */
#ifndef MDEC_CORE_H
#define MDEC_CORE_H
#include <stdint.h>

/* Decodes the VLC data of one STR frame (bitstream version 2) into MDEC run-length halfwords.
 * `bs` points to the 8 byte bitstream header (u16 code count in words, u16 0x3800, u16 quantiser scale, u16 version) followed
 * by the VLC data; `bytes` is the size of both. Output: `out[0..]` codes, at most `cap` halfwords. Returns the count written
 * (0 for an unsupported or damaged stream). */
int Mdec_VlcDecode(const uint8_t *bs, uint32_t bytes, uint16_t *out, int cap);

/* Decodes one 16x16 macroblock (6 blocks: Cr, Cb, Y0..Y3) from the codes at *pp (advanced). Writes 24 bit RGB (is24) or 15 bit
 * (stp: also sets bit 15) into dst, `stride` bytes per line. A block that runs out of codes is treated as empty. */
void Mdec_Macroblock(const uint16_t **pp, const uint16_t *end, int is24, int stp, uint8_t *dst, int stride);

#endif
