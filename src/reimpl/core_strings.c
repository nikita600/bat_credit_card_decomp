/* source/core/strings.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define SLOT_COUNT 4
#define SLOT_WORDS 5

/* 0x8002C844 */
u32 *FindFreeMessageSlot(void)
{
    u32 *p = MessageSlotTable;
    int i;

    for (i = 0; i < SLOT_COUNT; i++, p += SLOT_WORDS) {
        if (*p == 0) {
            return p;
        }
    }
    return NULL;
}

/* 0x8002CA7C */
int LoadMessages(int a, int id, int kind_raw, u32 value)
{
    s8 kind = (s8)kind_raw;
    u32 size, saved;
    u32 *slot;
    void *buf;
    int result;

    size = GetMessageFileSize(id, kind);
    if (size == 0) {
        return 0;
    }

    slot = FindFreeMessageSlot();
    if (slot == NULL) {
        CORE_FAIL(StringsSourceName, 0x20F);
    }

    buf = AllocMemory(size);
    if (buf == NULL) {
        CORE_FAIL(StringsSourceName, 0x214);
    }

    saved = D_8006A084;
    D_8006A084 = value;
    result = LoadMessageSlot(slot, buf, id, kind, (u16)a, CurrentMessageId, D_8006A082);
    D_8006A084 = saved;

    if (result == 0) {
        return 0;
    }
    FreeMemory(buf);
    return result;
}
