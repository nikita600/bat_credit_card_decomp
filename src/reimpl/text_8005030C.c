/* cflags: -fno-inline -fno-ipa-pure-const */
/* Slot pools and slot lists (code 0x8005031C-0x80050AF4, segment text_8005030C).
 * Slots (FileSlot) are taken from eight free lists D_800848A8[] by block size; a slot that is not pooled is a plain
 * heap block. The lists (SlotList) are doubly linked with a head, a tail, a cursor and a count.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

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

extern SlotPool D_800848A8[8];
extern s32 D_8006A170;           /* size of the slot header, 0x3C */
extern char D_80024E90[];        /* "Illegal task function, %lx" */
extern char D_80024EAC[];        /* "State: %d, Type %x" */

void func_80050300(u32 size);    /* fragment: rounds the size up to 4 and runs into GsSetNearClip */
void func_800506D0(void *list);

#define POOL_FREE_ALL(pool) \
    do { \
        FileSlot *n_ = D_800848A8[pool].free; \
        while (n_ != NULL) { \
            FileSlot *nx_ = n_->next; \
            Asset_Clean_Data(n_); \
            n_ = nx_; \
        } \
        D_800848A8[pool].free = NULL; \
    } while (0)

/* Reserves a pool for slots with a data block of `size` bytes (rounded up to 4) in the first unused entry 2..7. */
// 0x8005031C
void func_8005031C(u32 size)
{
    int i;

    size = ((size + 3) >> 2) << 2;
    for (i = 2; i < 8; i++) {
        if (D_800848A8[i].size == 0) {
            D_800848A8[i].size = size;
            break;
        }
    }
}

/* Takes a slot with a data block of `arg` bytes (-1 = the default size of pool 1) from its pool, or allocates one.
 * Returns the cleared slot (callback `cb`), or 0 when the allocation fails. */
// 0x80050364
FileSlot *func_80050364(FileCb cb, int arg)
{
    u32 size;
    int pool;
    int i;
    FileSlot *slot;

    if (arg == -1) {
        size = D_800848A8[1].size;
        pool = 1;
    } else {
        pool = 0;
        size = (((u32)arg + 3) >> 2) << 2;
        for (i = 2; i < 8; i++) {
            if (size == D_800848A8[i].size) {
                pool = i;
            }
        }
    }

    slot = D_800848A8[pool].free;
    if (slot != NULL) {
        D_800848A8[pool].free = slot->next;
    } else {
        slot = Memory_Alloc(D_8006A170 + size);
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
            slot->request = (FileRequest *)((u8 *)slot + D_8006A170);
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
void func_80050494(FileSlot *slot)
{
    if (slot != NULL) {
        if (slot->pool & 0x10) {
            int pool = slot->pool & 7;

            slot->next = D_800848A8[pool].free;
            D_800848A8[pool].free = slot;
        } else {
            Asset_Clean_Data(slot);
        }
    }
}

/* Frees a slot for good (also a pooled one); a slot without a pool frees its data block first. */
// 0x800504F8
void func_800504F8(FileSlot *slot)
{
    if (slot != NULL) {
        if (!(slot->pool & 0x10)) {
            Asset_Clean_Data(slot->request);
            slot->request = (FileRequest *)0x01010101;
        }
        Asset_Clean_Data(slot);
    }
}

/* Frees every pooled slot. */
// 0x80050558
void func_80050558(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        POOL_FREE_ALL(i);
    }
}

/* Frees the pooled slots of the pool with the block size `size` (-1 = the default one); 0 frees all pools. */
// 0x800505D0
void func_800505D0(int size)
{
    int i;

    if (size == -1) {
        size = D_800848A8[1].size;
    }
    for (i = 0; i < 8; i++) {
        if (size == (int)D_800848A8[i].size || size == 0) {
            POOL_FREE_ALL(i);
        }
    }
}

/* Allocates an empty list. */
// 0x80050690
SlotList *func_80050690(void)
{
    SlotList *list = Memory_Alloc(sizeof(SlotList));

    if (list == NULL) {
        return NULL;
    }
    list->head = NULL;
    list->tail = NULL;
    list->cursor = NULL;
    list->count = 0;
    return list;
}

/* Gives every slot of the list back and frees the list. */
// 0x800506E4
void func_800506E4(SlotList *list)
{
    FileSlot *n = list->head;

    while (n != NULL) {
        FileSlot *next = n->next;

        func_80050494(n);
        n = next;
    }
    Asset_Clean_Data(list);
}

/* Inserts a node at the front. */
// 0x80050780
void func_80050780(void *listp, void *nodep)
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
void func_800507C8(u32 queue, void *nodep)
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
void func_80050814(u32 queue, void *nodep)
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
    func_80050494(node);
    list->count--;
}

/* Gives every slot of the list back and empties the list (the list itself stays). */
// 0x800508AC
void func_800508AC(SlotList *list)
{
    FileSlot *n = list->head;

    while (n != NULL) {
        FileSlot *next = n->next;

        func_80050494(n);
        n = next;
    }
    func_800506D0(list);
}

/* Runs the state function of a slot: state 0 becomes 3 and runs it, 1 and 2 do nothing, above runs it. A result of 2
 * switches the state to 1 (done). Returns the function's result. A callback outside the executable is an error. */
// 0x80050908
int func_80050908(FileSlot *slot)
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
        Debug_Info((u32)D_80024E90, (u32)slot->callback);
        Debug_Info((u32)D_80024EAC, slot->state, slot->flags);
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
void func_800509EC(u32 a)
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
            func_80050814((u32)list, n);
        } else {
            result = func_80050908(n);
            next = n->next;
        }
        n = next;
    }
}

/* Initialises the pools: default block size 0, header size 0x3C, all pools empty and unused. */
// 0x80050A8C
void func_80050A8C(void)
{
    int i;

    func_80050300(0);
    D_8006A170 = 0x3C;
    for (i = 0; i < 8; i++) {
        D_800848A8[i].free = NULL;
        D_800848A8[i].size = 0;
    }
}
