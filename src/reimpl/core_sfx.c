/* source/core/sfx.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* IFF chunk handler of a sound bank: the chunk id is "<letter><number>"; the number selects the sound.
 * `arg` points to a u16, the slot of Sfx_Handles that receives the new handle. A handle of -1 is fatal. */
// 0x8003FC54
int SFX_Handler(const u8 *data, const char *id, u32 size, u32 arg)
{
    const u16 *slot = (const u16 *)arg;
    s32 handle;
    s16 number;

    number = (s16)Core_NumStrToInt(id + 1);
    handle = func_8003F7D4(number, data, Sfx_Handles[*slot]);
    if (handle == -1) {
        CORE_FAIL(D_80024708, 0x2E8);
    }
    Sfx_Handles[*slot] = handle;
    return 0;
}

/* Reserves `size` bytes of SPU memory in Sfx_Handles[2]; reserving twice is fatal. */
// 0x8003FD20
void SFX_AllocSpuMemory(s32 size)
{
    if (Sfx_Handles[2] != -1) {
        CORE_FAIL(D_80024708, 0x301);
    }
    Sfx_Handles[2] = SpuMalloc(size);
}

/* Loads the sound bank `sub` of file `file` into SPU slot `slot` unless it is already loaded
 * (slot 2 is always loaded). Does nothing when sound loading is disabled. */
// 0x8003FDA4
void SFX_Setup(int file, const u8 *sub, int slot)
{
    u16 slot16 = (u16)slot;
    AssetEntry *entry;
    int size;
    void *buffer;

    if (slot16 != 2 && Sfx_Handles[slot16] != -1) {
        return;
    }

    entry = &D_80061CB0[file];
    size = Mcd_GetSubFileSize((u32)entry, sub);
    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    if (size <= 0) {
        return;
    }

    buffer = Memory_Alloc(size);
    if (buffer == NULL) {
        CORE_FAIL(D_80024708, 0x329);
    }
    if (Asset_Setup_2(entry, buffer, sub) != 0) {
        CORE_FAIL(D_80024708, 0x32E);
    }
    IFF_Setup(buffer, D_80062994, (u32)&slot16);
    Asset_Clean_Data(buffer);
}
