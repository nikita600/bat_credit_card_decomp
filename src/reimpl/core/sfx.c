/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8003FB9C-0x8003FF00: hypothetical source file core/sfx.c (anchored by an assert string; extent and name are ours) */

#include "game.h"

extern u16 D_800629A4, D_800629A6, StickDpadBits1;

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

/* Bookkeeping of one SPU voice (12 bytes). */
typedef struct VoiceSlot {
    u16 timeLeft;                /* 0x00: ticks left, 0 = free, 0xFFFF = endless */
    u16 prio;                    /* 0x02 */
    u16 sound;                   /* 0x04: index into SoundBankEntries */
    u16 gen;                     /* 0x06: generation of the handle */
    u16 vol;                     /* 0x08 */
    u16 pitch;                   /* 0x0A */
} VoiceSlot;

extern VoiceSlot VoiceSlots[];   /* VOICES entries */

extern char D_800246FC[];        /* config file name */

/* A sound bank file: 0x38 byte entries and then the sample data. */
typedef struct SfxEntry {
    u32 prio;                    /* 0x00 */
    u32 len;                     /* 0x04 */
    u32 offset;                  /* 0x08: of the sample in the SPU memory of the bank */
    u32 flags;                   /* 0x0C */
    u32 vol;                     /* 0x10 */
    u32 pitch;                   /* 0x14 */
    u32 ar;                      /* 0x18 */
    u32 aMode;                   /* 0x1C: 0 = 1 */
    u32 dr;                      /* 0x20 */
    u32 sr;                      /* 0x24 */
    u32 sMode;                   /* 0x28: 0 = 1 */
    u32 sl;                      /* 0x2C */
    u32 rr;                      /* 0x30 */
    u32 rMode;                   /* 0x34: 0 = 3 */
} SfxEntry;

typedef struct SfxBank {
    u32 count;
    u32 size;                    /* bytes of sample data */
    SfxEntry entries[1];
} SfxBank;

/* Menu with items of 0x1C bytes. */
struct Menu;

struct MenuItem;

typedef void (*MenuFn)(struct Menu *menu);

typedef void (*MenuItemFn)(struct MenuItem *item, struct Menu *menu);

typedef void (*MenuItemDrawFn)(s16 *x, s16 *y, struct MenuItem *item, struct Menu *menu);

typedef struct MenuItem {
    u16 flags;                   /* 0x00: 1 = enabled, 4 = selected (only while drawing) */
    u8 pad02[0x0A];
    MenuItemFn onEnter;          /* 0x0C */
    MenuItemDrawFn onDraw;       /* 0x10 */
    u8 pad14[8];
} MenuItem;

typedef struct Menu {
    u8 pad00[4];
    MenuItem *items;             /* 0x04 */
    u16 count;                   /* 0x08 */
    u16 cursor;                  /* 0x0A: selected item in the high byte */
    MenuFn onUpdate;             /* 0x0C */
    MenuFn onSelect;             /* 0x10 */
    u16 f14;
    u8 pad16[4];
    u16 defX;                    /* 0x1A */
    u16 defY;                    /* 0x1C */
} Menu;

/* Reads the sound config file; returns 1 when it gave nothing (the buffer stayed empty). */
// 0x8003FB9C
int LoadSoundConfig(void)
{
    char buf[0x800];
    char *p = buf;

    do {
        *p++ = 0;
    } while (p < buf + 0x800);
    LoadConfigFile(D_800246FC, buf);
    return (u8)buf[0] == 0;
}

/* Stores a new value, returns the old one. */
// 0x8003FBE4
u16 ExchangeSoundOption(int a)
{
    u16 old = D_800629A4;

    D_800629A4 = a;
    return old;
}

// 0x8003FBF8
int GetSoundEntryFlag2(int i)
{
    return (SoundBankEntries[(u16)i].flags >> 2) & 1;
}

// 0x8003FC1C
s16 GetSoundEntryVolume(int i)
{
    return SoundBankEntries[(u16)i].vol;
}

// 0x8003FC38
s16 GetSoundEntryPitch(int i)
{
    return SoundBankEntries[(u16)i].pitch;
}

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
