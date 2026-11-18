/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8005030C-0x80050AF4: hypothetical source file core/slots.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u32 D_800848B4[];

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

typedef struct SlotPool {
    FileSlot *free;              /* free slots of this size */
    u32 size;                    /* data block size of the slots, 0 = not in use; [0] is always 0, [1] is the default */
} SlotPool;

typedef struct SlotList {
    FileSlot *head;
    FileSlot *tail;
    FileSlot *cursor;            /* rewound to the previous node when its node is removed */
    s32 count;
} SlotList;

extern SlotPool FreeSlotLists[8];

extern s32 SlotHeaderSize;           /* size of the slot header, 0x3C */

extern char IllegalTaskFunctionFormat[];        /* "Illegal task function, %lx" */

extern char StateTypeFormat[];        /* "State: %d, Type %x" */

void SetDefaultSlotBlockSizeRounded(u32 size);    /* fragment: rounds the size up to 4 and runs into SetDefaultSlotBlockSize */

#define POOL_FREE_ALL(pool) \
    do { \
        FileSlot *n_ = FreeSlotLists[pool].free; \
        while (n_ != NULL) { \
            FileSlot *nx_ = n_->next; \
            FreeMemory(n_); \
            n_ = nx_; \
        } \
        FreeSlotLists[pool].free = NULL; \
    } while (0)

// 0x8005030C
void SetDefaultSlotBlockSize(u32 z)
{
    D_800848B4[0] = z;
}

/* Reserves a pool for slots with a data block of `size` bytes (rounded up to 4) in the first unused entry 2..7. */
// 0x8005031C
void ReserveSlotPool(u32 size)
{
    int i;

    size = ((size + 3) >> 2) << 2;
    for (i = 2; i < 8; i++) {
        if (FreeSlotLists[i].size == 0) {
            FreeSlotLists[i].size = size;
            break;
        }
    }
}

/* Takes a slot with a data block of `arg` bytes (-1 = the default size of pool 1) from its pool, or allocates one.
 * Returns the cleared slot (callback `cb`), or 0 when the allocation fails. */
// 0x80050364
FileSlot *AllocFileSlot(FileCb cb, int arg)
{
    u32 size;
    int pool;
    int i;
    FileSlot *slot;

    if (arg == -1) {
        size = FreeSlotLists[1].size;
        pool = 1;
    } else {
        pool = 0;
        size = (((u32)arg + 3) >> 2) << 2;
        for (i = 2; i < 8; i++) {
            if (size == FreeSlotLists[i].size) {
                pool = i;
            }
        }
    }

    slot = FreeSlotLists[pool].free;
    if (slot != NULL) {
        FreeSlotLists[pool].free = slot->next;
    } else {
        slot = AllocMemory(SlotHeaderSize + size);
        if (slot == NULL) {
            return NULL;
        }
        if (size == 0) {
            slot->request = NULL;
            slot->pool = 0;
            slot->size = 0;
        } else {
            slot->pool = pool | 0x10;
            slot->size = size;
            slot->request = (FileRequest *)((u8 *)slot + SlotHeaderSize);
        }
    }
    slot->next = NULL;
    slot->prev = NULL;
    slot->callback = (int (*)(FileSlot *))cb;
    slot->unk30 = 0;
    slot->flags = 0;
    slot->state = 0;
    return slot;
}

/* Gives a slot back to its pool; a slot without a pool is freed. */
// 0x80050494
void ReleaseFileSlot(FileSlot *slot)
{
    if (slot != NULL) {
        if (slot->pool & 0x10) {
            int pool = slot->pool & 7;

            slot->next = FreeSlotLists[pool].free;
            FreeSlotLists[pool].free = slot;
        } else {
            FreeMemory(slot);
        }
    }
}

/* Frees a slot for good (also a pooled one); a slot without a pool frees its data block first. */
// 0x800504F8
void FreeFileSlot(FileSlot *slot)
{
    if (slot != NULL) {
        if (!(slot->pool & 0x10)) {
            FreeMemory(slot->request);
            slot->request = (FileRequest *)0x01010101;
        }
        FreeMemory(slot);
    }
}

/* Frees every pooled slot. */
// 0x80050558
void FreeAllPooledSlots(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        POOL_FREE_ALL(i);
    }
}

/* Frees the pooled slots of the pool with the block size `size` (-1 = the default one); 0 frees all pools. */
// 0x800505D0
void FreePooledSlots(int size)
{
    int i;

    if (size == -1) {
        size = FreeSlotLists[1].size;
    }
    for (i = 0; i < 8; i++) {
        if (size == (int)FreeSlotLists[i].size || size == 0) {
            POOL_FREE_ALL(i);
        }
    }
}

/* Allocates an empty list. */
// 0x80050690
SlotList *AllocSlotList(void)
{
    SlotList *list = AllocMemory(sizeof(SlotList));

    if (list == NULL) {
        return NULL;
    }
    list->head = NULL;
    list->tail = NULL;
    list->cursor = NULL;
    list->count = 0;
    return list;
}

// 0x800506D0
void InitListCursor(LCursor *c)
{
    c->head = NULL;
    c->unk4 = 0;
    c->cur = NULL;
    c->unkC = 0;
}

/* Gives every slot of the list back and frees the list. */
// 0x800506E4
void FreeSlotList(SlotList *list)
{
    FileSlot *n = list->head;

    while (n != NULL) {
        FileSlot *next = n->next;

        ReleaseFileSlot(n);
        n = next;
    }
    FreeMemory(list);
}

/* Rewinds the cursor to the head; returns the head. */
// 0x80050740
LNode *RewindListCursor(LCursor *c)
{
    c->cur = c->head;
    return c->head;
}

/* Moves to the next node; returns it, or 0 at the end (the cursor then stays where it was). */
// 0x80050758
LNode *AdvanceListCursor(LCursor *c)
{
    if (c->cur != NULL) {
        c->cur = c->cur->next;
        return c->cur;
    }
    return NULL;
}

/* Inserts a node at the front. */
// 0x80050780
void InsertSlotAtFront(void *listp, void *nodep)
{
    SlotList *list = listp;
    FileSlot *node = nodep;

    node->prev = NULL;
    node->next = list->head;
    if (list->head != NULL) {
        list->head->prev = node;
    }
    list->head = node;
    if (list->tail == NULL) {
        list->tail = node;
    }
    list->count++;
}

/* Appends a node at the end. */
// 0x800507C8
void AppendSlot(u32 queue, void *nodep)
{
    SlotList *list = (SlotList *)queue;
    FileSlot *node = nodep;

    node->next = NULL;
    node->prev = list->tail;
    if (list->tail != NULL) {
        list->tail->next = node;
    }
    if (list->head == NULL) {
        list->head = node;
    }
    list->tail = node;
    list->count++;
}

/* Unlinks a node (the cursor steps back when it was on it) and gives the slot back. */
// 0x80050814
void UnlinkSlot(u32 queue, void *nodep)
{
    SlotList *list = (SlotList *)queue;
    FileSlot *node = nodep;
    FileSlot *prev = node->prev;
    FileSlot *next = node->next;

    if (list->head == node) {
        list->head = next;
    }
    if (list->tail == node) {
        list->tail = prev;
    }
    if (list->cursor == node) {
        list->cursor = prev;
    }
    if (prev != NULL) {
        prev->next = next;
    }
    if (next != NULL) {
        next->prev = prev;
    }
    ReleaseFileSlot(node);
    list->count--;
}

/* Gives every slot of the list back and empties the list (the list itself stays). */
// 0x800508AC
void ClearSlotList(SlotList *list)
{
    FileSlot *n = list->head;

    while (n != NULL) {
        FileSlot *next = n->next;

        ReleaseFileSlot(n);
        n = next;
    }
    InitListCursor(list);
}

/* Runs the state function of a slot: state 0 becomes 3 and runs it, 1 and 2 do nothing, above runs it. A result of 2
 * switches the state to 1 (done). Returns the function's result. A callback outside the executable is an error. */
// 0x80050908
int RunSlotState(FileSlot *slot)
{
    int result = 0;

    if (slot->state == 0) {
        slot->state = 3;
    } else if (slot->state < 3) {
        return 0;
    }
    if (slot->callback == NULL) {
        return 0;
    }
    if ((u32)slot->callback - 0x80010000 > 0xDC000) {
        DebugPrintf((u32)IllegalTaskFunctionFormat, (u32)slot->callback);
        DebugPrintf((u32)StateTypeFormat, slot->state, slot->flags);
        {
            register int zero __asm__("v0") = 0;   /* the trap leaves the last call's result in v0 */

            __asm__ volatile("break 1, 7" : : "r"(zero));
        }
        return 0;
    }
    result = (s16)slot->callback(slot);
    if (result == 2) {
        slot->state = 1;
    }
    return result;
}

/* Runs all slots of the list (stops after a result of 1); slots in state 1 are removed. */
// 0x800509EC
void RunSlotList(u32 a)
{
    SlotList *list = (SlotList *)a;
    FileSlot *n = list->head;
    int result = 0;

    while (n != NULL) {
        FileSlot *next;

        if ((s16)result == 1) {
            break;
        }
        if (n->state == 1) {
            next = n->next;
            UnlinkSlot((u32)list, n);
        } else {
            result = RunSlotState(n);
            next = n->next;
        }
        n = next;
    }
}

/* Initialises the pools: default block size 0, header size 0x3C, all pools empty and unused. */
// 0x80050A8C
void InitSlotPools(void)
{
    int i;

    SetDefaultSlotBlockSizeRounded(0);
    SlotHeaderSize = 0x3C;
    for (i = 0; i < 8; i++) {
        FreeSlotLists[i].free = NULL;
        FreeSlotLists[i].size = 0;
    }
}
