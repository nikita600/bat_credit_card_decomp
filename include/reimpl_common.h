/* Small helper types and declarations shared by many files of src/reimpl. */
#ifndef REIMPL_COMMON_H
#define REIMPL_COMMON_H

#include "game.h"

/* A registered animation chunk, or NULL when the slot is empty. */
typedef struct NChunkRec {
    AnimChunk *data;
    u16 unused04;
    u16 pad06;
} NChunkRec;

GVAR(NChunkRec, NChunkTable, []);

#endif
