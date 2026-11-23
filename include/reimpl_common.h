/* Small helper types and declarations shared by many files of src/reimpl. */
#ifndef REIMPL_COMMON_H
#define REIMPL_COMMON_H

#include "game.h"

/* 8 byte records at NChunkTable, `data` is non-zero when the animation chunk exists. */
typedef struct NChunkRec {
    P32(struct_AnimChunk) data;
    u16 unused04;
    u16 pad06;
} NChunkRec;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj {
    u8 pad00[0x10F0];
    s32 pos;
} ScrollObj;

typedef struct ScrollOut {
    u8 pad00[4];
    s16 delta;
} ScrollOut;

GVAR(NChunkRec, NChunkTable, []);

#endif
