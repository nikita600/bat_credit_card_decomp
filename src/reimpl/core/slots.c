/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8005030C-0x80050AF4: hypothetical source file core/slots.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "core/slots.h"
#include "core/debug.h"
#include "core/memory.h"
#ifdef PLATFORM_PC
#include <stdio.h>
#endif

#define POOL_FREE_ALL(pool) \
    do { \
        FileSlot *n_ = P32_GET(FreeSlotLists[pool].free); \
        while (n_ != NULL) { \
            FileSlot *nx_ = P32_GET(n_->next); \
            FreeMemory(n_); \
            n_ = nx_; \
        } \
        P32_SET(FreeSlotLists[pool].free, NULL); \
    } while (0)

GVAR(u32, DefaultSlotBlockSize, []);

GVAR(SlotPool, FreeSlotLists, [8]);

GVAR(s32, SlotHeaderSize);           /* size of the slot header, 0x3C */

GVAR(char, IllegalTaskFunctionFormat, []);        /* "Illegal task function, %lx" */

GVAR(char, StateTypeFormat, []);        /* "State: %d, Type %x" */

void SetDefaultSlotBlockSizeRounded(u32 size);    // 0x8005030C
/* fragment: rounds the size up to 4 and runs into SetDefaultSlotBlockSize */
void SetDefaultSlotBlockSize(u32 z)
{
    DefaultSlotBlockSize[0] = z;
}

// 0x8005031C
/* Reserves a pool for slots with a data block of `size` bytes (rounded up to 4) in the first unused entry 2..7. */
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

// 0x80050364
/* Takes a slot with a data block of `arg` bytes (-1 = the default size of pool 1) from its pool, or allocates one.
 * Returns the cleared slot (callback `cb`), or 0 when the allocation fails. */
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

    slot = P32_GET(FreeSlotLists[pool].free);
    if (slot != NULL) {
        P32_SET(FreeSlotLists[pool].free, P32_GET(slot->next));
    } else {
        slot = AllocMemory(SlotHeaderSize + size);
        if (slot == NULL) {
            return NULL;
        }
        if (size == 0) {
            P32_SET(slot->request, NULL);
            slot->pool = 0;
            slot->size = 0;
        } else {
            slot->pool = pool | 0x10;
            slot->size = size;
            P32_SET(slot->request, (FileRequest *)((u8 *)slot + SlotHeaderSize));
        }
    }
    P32_SET(slot->next, NULL);
    P32_SET(slot->prev, NULL);
    P32_SET(slot->callback, (int (*)(FileSlot *))cb);
    slot->sp = 0;
    slot->flags = 0;
    slot->state = 0;
    return slot;
}

// 0x80050494
/* Gives a slot back to its pool; a slot without a pool is freed. */
void ReleaseFileSlot(FileSlot *slot)
{
    if (slot != NULL) {
        if (slot->pool & 0x10) {
            int pool = slot->pool & 7;

            P32_SET(slot->next, P32_GET(FreeSlotLists[pool].free));
            P32_SET(FreeSlotLists[pool].free, slot);
        } else {
            FreeMemory(slot);
        }
    }
}

// 0x800504F8
/* Frees a slot for good (also a pooled one); a slot without a pool frees its data block first. */
void FreeFileSlot(FileSlot *slot)
{
    if (slot != NULL) {
        if (!(slot->pool & 0x10)) {
            FreeMemory(P32_GET(slot->request));
            P32_SET(slot->request, (FileRequest *)0x01010101);
        }
        FreeMemory(slot);
    }
}

// 0x80050558
/* Frees every pooled slot. */
void FreeAllPooledSlots(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        POOL_FREE_ALL(i);
    }
}

// 0x800505D0
/* Frees the pooled slots of the pool with the block size `size` (-1 = the default one); 0 frees all pools. */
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

// 0x80050690
/* Allocates an empty list. */
SlotList *AllocSlotList(void)
{
    SlotList *list = AllocMemory(sizeof(SlotList));

    if (list == NULL) {
        return NULL;
    }
    P32_SET(list->head, NULL);
    P32_SET(list->last, NULL);
    P32_SET(list->cur, NULL);
    list->count = 0;
    return list;
}

// 0x800506D0
void InitListCursor(LCursor *c)
{
    P32_SET(c->head, NULL);
    c->unk4 = 0;
    P32_SET(c->cur, NULL);
    c->unkC = 0;
}

// 0x800506E4
/* Gives every slot of the list back and frees the list. */
void FreeSlotList(SlotList *list)
{
    FileSlot *n = P32_GET(list->head);

    while (n != NULL) {
        FileSlot *next = P32_GET(n->next);

        ReleaseFileSlot(n);
        n = next;
    }
    FreeMemory(list);
}

// 0x80050740
/* Rewinds the cursor to the head; returns the head. */
LNode *RewindListCursor(LCursor *c)
{
    P32_SET(c->cur, P32_GET(c->head));
    return P32_GET(c->head);
}

// 0x80050758
/* Moves to the next node; returns it, or 0 at the end (the cursor then stays where it was). */
LNode *AdvanceListCursor(LCursor *c)
{
    if (P32_GET(c->cur) != NULL) {
        P32_SET(c->cur, P32_GET(P32_GET(c->cur)->next));
        return P32_GET(c->cur);
    }
    return NULL;
}

// 0x80050780
/* Inserts a node at the front. */
void InsertSlotAtFront(void *listp, void *nodep)
{
    SlotList *list = listp;
    FileSlot *node = nodep;

    P32_SET(node->prev, NULL);
    P32_SET(node->next, P32_GET(list->head));
    if (P32_GET(list->head) != NULL) {
        P32_SET(P32_GET(list->head)->prev, node);
    }
    P32_SET(list->head, node);
    if (P32_GET(list->last) == NULL) {
        P32_SET(list->last, node);
    }
    list->count++;
}

// 0x800507C8
/* Appends a node at the end. */
void AppendSlot(u32 queue, void *nodep)
{
    SlotList *list = (SlotList *)(uptr)(u32)queue;
    FileSlot *node = nodep;

    P32_SET(node->next, NULL);
    P32_SET(node->prev, P32_GET(list->last));
    if (P32_GET(list->last) != NULL) {
        P32_SET(P32_GET(list->last)->next, node);
    }
    if (P32_GET(list->head) == NULL) {
        P32_SET(list->head, node);
    }
    P32_SET(list->last, node);
    list->count++;
}

// 0x80050814
/* Unlinks a node (the cursor steps back when it was on it) and gives the slot back. */
void UnlinkSlot(u32 queue, void *nodep)
{
    SlotList *list = (SlotList *)(uptr)(u32)queue;
    FileSlot *node = nodep;
    FileSlot *prev = P32_GET(node->prev);
    FileSlot *next = P32_GET(node->next);

    if (P32_GET(list->head) == node) {
        P32_SET(list->head, next);
    }
    if (P32_GET(list->last) == node) {
        P32_SET(list->last, prev);
    }
    if (P32_GET(list->cur) == node) {
        P32_SET(list->cur, prev);
    }
    if (prev != NULL) {
        P32_SET(prev->next, next);
    }
    if (next != NULL) {
        P32_SET(next->prev, prev);
    }
    ReleaseFileSlot(node);
    list->count--;
}

// 0x800508AC
/* Gives every slot of the list back and empties the list (the list itself stays). */
void ClearSlotList(SlotList *list)
{
    FileSlot *n = P32_GET(list->head);

    while (n != NULL) {
        FileSlot *next = P32_GET(n->next);

        ReleaseFileSlot(n);
        n = next;
    }
    InitListCursor(list);
}

// 0x80050908
/* Runs the state function of a slot: state 0 becomes 3 and runs it, 1 and 2 do nothing, above runs it. A result of 2
 * switches the state to 1 (done). Returns the function's result. A callback outside the executable is an error. */
int RunSlotState(FileSlot *slot)
{
    int result = 0;

    if (slot->state == 0) {
        slot->state = 3;
    } else if (slot->state < 3) {
        return 0;
    }
    if (P32_GET(slot->callback) == NULL) {
        return 0;
    }
#ifdef PLATFORM_PC
    /* callbacks are host functions here, not PS1 addresses: valid = inside the program's code */
    if ((u32)(uptr)P32_GET(slot->callback) < 0x401000u || (u32)(uptr)P32_GET(slot->callback) >= 0x1000000u) {
        fprintf(stderr, "[slots] illegal task function %p in slot %p (state %d, flags 0x%X, pool 0x%X)\n", (void *)P32_GET(slot->callback), (void *)slot,
                (int)slot->state, (unsigned)slot->flags, (unsigned)slot->pool);
#else
    if ((u32)P32_GET(slot->callback) - 0x80010000 > 0xDC000) {
#endif
        DebugPrintf((u32)(uptr)IllegalTaskFunctionFormat, (u32)(uptr)P32_GET(slot->callback));
        DebugPrintf((u32)(uptr)StateTypeFormat, slot->state, slot->flags);
        PLAT_TRAP_V0_ZERO();   /* the trap leaves the last call's result (0) in v0 */
        return 0;
    }
    result = (s16)P32_GET(slot->callback)(slot);
    if (result == 2) {
        slot->state = 1;
    }
    return result;
}

// 0x800509EC
/* Runs all slots of the list (stops after a result of 1); slots in state 1 are removed. */
void RunSlotList(u32 a)
{
    SlotList *list = (SlotList *)(uptr)(u32)a;
    FileSlot *n = P32_GET(list->head);
    int result = 0;

    while (n != NULL) {
        FileSlot *next;

        if ((s16)result == 1) {
            break;
        }
        if (n->state == 1) {
            next = P32_GET(n->next);
            UnlinkSlot((u32)(uptr)list, n);
        } else {
            result = RunSlotState(n);
            next = P32_GET(n->next);
        }
        n = next;
    }
}

// 0x80050A8C
/* Initialises the pools: default block size 0, header size 0x3C, all pools empty and unused. */
void InitSlotPools(void)
{
    int i;

    SetDefaultSlotBlockSizeRounded(0);
    SlotHeaderSize = 0x3C;
    for (i = 0; i < 8; i++) {
        P32_SET(FreeSlotLists[i].free, NULL);
        FreeSlotLists[i].size = 0;
    }
}
