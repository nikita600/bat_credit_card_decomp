/* source/core/sfx.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* IFF chunk handler of a sound bank: the chunk id is "<letter><number>"; the number selects the sound.
 * `arg` points to a u16, the slot of SfxHandles that receives the new handle. A handle of -1 is fatal. */
// 0x8003FC54
int SfxChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    const u16 *slot = (const u16 *)arg;
    s32 handle;
    s16 number;

    number = (s16)ParseDecimal(id + 1);
    handle = LoadSoundBank(number, data, SfxHandles[*slot]);
    if (handle == -1) {
        CORE_FAIL(SfxSourceName, 0x2E8);
    }
    SfxHandles[*slot] = handle;
    return 0;
}

/* Reserves `size` bytes of SPU memory in SfxHandles[2]; reserving twice is fatal. */
// 0x8003FD20
void AllocSfxSpuMemory(s32 size)
{
    if (SfxHandles[2] != -1) {
        CORE_FAIL(SfxSourceName, 0x301);
    }
    SfxHandles[2] = SpuMalloc(size);
}

/* Loads the sound bank `sub` of file `file` into SPU slot `slot` unless it is already loaded
 * (slot 2 is always loaded). Does nothing when sound loading is disabled. */
// 0x8003FDA4
void SetupSfx(int file, const u8 *sub, int slot)
{
    u16 slot16 = (u16)slot;
    AssetEntry *entry;
    int size;
    void *buffer;

    if (slot16 != 2 && SfxHandles[slot16] != -1) {
        return;
    }

    entry = &AssetTable[file];
    size = GetSubFileSize((u32)entry, sub);
    if (!(SfxFlags[0] & 1)) {
        return;
    }
    if (size <= 0) {
        return;
    }

    buffer = AllocMemory(size);
    if (buffer == NULL) {
        CORE_FAIL(SfxSourceName, 0x329);
    }
    if (LoadSubFile(entry, buffer, sub) != 0) {
        CORE_FAIL(SfxSourceName, 0x32E);
    }
    ParseIffFile(buffer, SoundBankChunkHandlers, (u32)&slot16);
    FreeMemory(buffer);
}
