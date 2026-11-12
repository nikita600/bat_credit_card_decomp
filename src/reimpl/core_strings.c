/* source/core/strings.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

int func_8002C944(u32 *slot, void *buf, int id, int kind, u16 a, u16 b, u16 c);

#define SLOT_COUNT 4
#define SLOT_WORDS 5

/* 0x8002C844 */
u32 *Strings_FindFreeSlot(void)
{
    u32 *p = Strings_SlotTable;
    int i;

    for (i = 0; i < SLOT_COUNT; i++, p += SLOT_WORDS) {
        if (*p == 0) {
            return p;
        }
    }
    return NULL;
}

/* 0x8002CA7C */
int Strings_Func(int a, int id, int kind_raw, u32 value)
{
    s8 kind = (s8)kind_raw;
    u32 size, saved;
    u32 *slot;
    void *buf;
    int result;

    size = GetMcdAssetPtr(id, kind);
    if (size == 0) {
        return 0;
    }

    slot = Strings_FindFreeSlot();
    if (slot == NULL) {
        CORE_FAIL(D_800234A0, 0x20F);
    }

    buf = Memory_Alloc(size);
    if (buf == NULL) {
        CORE_FAIL(D_800234A0, 0x214);
    }

    saved = D_8006A084;
    D_8006A084 = value;
    result = func_8002C944(slot, buf, id, kind, (u16)a, D_8006A080, D_8006A082);
    D_8006A084 = saved;

    if (result == 0) {
        return 0;
    }
    Asset_Clean_Data(buf);
    return result;
}
