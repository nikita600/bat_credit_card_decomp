/* Functions defined in src/reimpl/core/unpack.c. */
#ifndef CORE_UNPACK_H
#define CORE_UNPACK_H

#include "game.h"

GVAR(u32, HeapParams, []);         /* 6 words, see SetHeapParams */

int GetRandomNumber(void);
void UnpackData(const void *src, void *dst);
int GetUnpackedSize(void *a);
void DecompressData(const u8 *src, u8 *dst);
u32 GetDecompressedSize(const u8 *src);

#endif
