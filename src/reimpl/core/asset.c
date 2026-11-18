/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004E7B4-0x8004E930: hypothetical source file core/asset.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u16 D_8006A128, D_80069F94, AssetDebugFlags, D_80069FAC, D_80069FE4, D_8006A154;

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

extern u16 D_80069F94;           /* line being written */

extern u16 D_8006A128;           /* line written last */

/* ---- VRAM texture entries (0x24 bytes, the entries of a TexSlot) ---- */
typedef struct VramEntry {
    s16 x, y, w, h;              /* 0x00: rectangle in VRAM (pixels as the GPU sees them) */
    s16 cellX, cellY;            /* 0x08: position as given to the cell map */
    u16 pixW, pixH;              /* 0x0C: size of the picture in pixels */
    s16 pageX, pageY;            /* 0x10: position inside the texture page (x % 64, y % 256) */
    u16 tpage[4];                /* 0x14: texture page words for the four blend modes */
    u16 clut;                    /* 0x1C */
    u16 slot;                    /* 0x1E: index in the slot table TextureSlotTable */
    u32 state;                   /* 0x20: 0..3 allocated in VRAM, 4/5 slot only, 6 = empty */
} VramEntry;

extern VramEntry VramEmptyEntry[];   /* [0]: the empty template entry */

int GetTPage(int tp, int abr, int x, int y);

int FindVramPlace(int x, int y, VramEntry *entry, u32 mode, u32 w, u32 h, u32 alignX, u32 alignY);

extern char D_80024BD4[];

// 0x8004E7B4
u16 SetAssetTraceFlag(int a)
{
    u16 old = AssetDebugFlags;

    AssetDebugFlags = a;
    return old;
}

// 0x8004E7C4
u16 SetAssetTraceFlag2(int a)
{
    u16 old = D_80069FAC;

    D_80069FAC = a;
    return old;
}

/* Frees an asset entry that is marked loaded: prints a message (debug flag 1), releases its buffer and clears the
 * flag. */
// 0x8004E7D4
void UnloadAsset(AssetEntry *entry)
{
    if (!(entry->flags & 1)) {
        return;
    }
    if (AssetDebugFlags & 1) {
        DebugPrintf((u32)D_80024BD4, entry->id, entry->size);
    }
    if (entry->buffer) {
        FreeMemory((void *)entry->buffer);
        entry->buffer = 0;
    }
    entry->flags &= ~1;
}

/* Little-endian 32-bit value (bytes are read one by one, no alignment needed). */
// 0x8004E864
int ReadLittleEndianU32(void *data)
{
    const u8 *p = (const u8 *)data;

    return p[0] + (p[1] << 8) + (p[2] << 16) + (p[3] << 24);
}

/* Big-endian 32-bit value. */
// 0x8004E890
u32 ReadBigEndianU32(const u8 *p)
{
    return (p[0] << 24) + (p[1] << 16) + (p[2] << 8) + p[3];
}

// 0x8004E8BC
void CopyFourBytes(const u8 *src, char *dst)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[4] = 0;
    dst[3] = src[3];
}

/* Decimal digits to int (no sign, no checking). */
// 0x8004E8F0
int ParseDecimal(const char *s)
{
    int v = 0;

    while (*s) {
        v = v * 10 + (u8)*s - '0';
        s++;
    }
    return v;
}
