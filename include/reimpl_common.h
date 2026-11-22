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

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable {
    u8 pad00[0x5C];
    u16 count;
} SizeTable;

typedef struct SizeHolder {
    u32 unk0;
    SizeTable *table;
} SizeHolder;

typedef struct ObjMid {
    u8 pad00[0x228];
    SizeHolder *holder;
} ObjMid;

typedef struct HostObj {
    u8 pad00[0x10];
    ObjMid *mid;
} HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    P32(struct_LNode) head;
    u32 unk4;
    P32(struct_LNode) cur;
    u32 unkC;
} LCursor;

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
