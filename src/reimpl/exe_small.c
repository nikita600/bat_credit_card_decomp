/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const */
/* Small leaf functions of the main EXE (getters, setters, byte helpers) from many segments.
 * Reimplementation (behaviour-equivalent, not byte-matching).
 * Not here: RenderCommandStats / SetDefaultSlotBlockSizeRounded (fragments without a return, they run into the next
 * function), AdvancePrimPointer (hand-written, uses the caller's s1) and RenderPolyHandler2 (see exe_stubs.c). */
#include "game.h"

/* ---- globals local to this file (scalars outside the gp range are declared as arrays, see game.h) ---- */
extern u16 CurrentLevelId;           /* a counter/state, 0xFF is never stored */
extern u16 D_80069E84;
extern u8 ColourScale;            /* packed: (value >> 1) + 0x60 */
extern u32 GlyphDrawCallback;
extern s16 D_8006A0D8, D_8006A0DA, D_8006A0DC, D_8006A0DE;
extern u32 CurrentFontWindow;
extern u16 D_80069F0C;
extern u16 D_800629A4, D_800629A6, StickDpadBits1;
extern u32 D_800629FC[];         /* indexed by a signed halfword */
extern u32 MessageFileNames[];         /* names, indexed by CurrentMessageId */
extern u32 D_8006A0F4, D_8006A0F8;
extern s16 D_8006A0FC;
extern u16 D_8006A0E8, D_8006A0EA, D_8006A0EC;
extern u16 TransitionRunning, TransitionStarted, GradientEffectFlags;
extern u32 PrintCharHook, D_8006A12C, D_8006A130, D_8006A134, D_8006A138;
extern u16 D_8006A128, D_80069F94, AssetDebugFlags, D_80069FAC, D_80069FE4, D_8006A154;
extern u32 D_80069FD8, D_80069FDC, D_80069FE0;
extern u32 StartPosX[], StartPosZ[];       /* outside gp range: array form, use [0] */
extern u16 D_8007C880[];
extern u16 D_80080870[], D_80080872[];
extern u32 HeapParams[];         /* 6 words */
extern u32 *HeapCursor;
extern u8 TileGroupToTextureIndex[];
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

/* Swaps the first two bytes. */
// 0x800273F0
void SwapBytePair(u8 *p)
{
    u8 t = p[0];

    p[0] = p[1];
    p[1] = t;
}

/* Name of the current message, NULL for the 0xFF "none" id. */
// 0x8002C56C
char *GetCurrentMessageName(void)
{
    if (CurrentMessageId == 0xFF) {
        return NULL;
    }
    return (char *)MessageFileNames[CurrentMessageId];
}

// 0x8002C59C
u16 NextMessageSerial(void)
{
    return ++D_8006A082;
}

// 0x80032014
void StoreStartPos(u32 a, u32 b, int c)
{
    StartPosX[0] = a;
    StartPosZ[0] = b;
    D_8007C880[0] = c;
}

/* Stores the value unless it is 0xFF. */
// 0x800321B0
void SetCurrentLevelId(int a)
{
    if ((u16)a != 0xFF) {
        CurrentLevelId = a;
    }
}

// 0x800321CC
u16 GetCurrentLevelId(void)
{
    return CurrentLevelId;
}

// 0x800376C4
void SetEffectMode(int a)
{
    D_80069E84 = a;
}

// 0x800376D0
u16 GetEffectMode(void)
{
    return D_80069E84;
}

/* Is `index` below the size of the table that hangs four pointers deep off `obj`? (`unused` is not read.) */
// 0x80038FBC
int IsRecordIndexInRange(void *unused, HostObj *obj, int index)
{
    return (u16)index < obj->mid->holder->table->count;
}

// 0x8003970C
int IsKindInEffectRange(int a)
{
    return (u16)(a - 0x5A) < 10;
}

/* Clears entry `id` of the entry pointers of a model list (the free callback of ReleaseIdListEntry). */
// 0x80039750
void ClearModelListEntry(IList *list, int id)
{
    list->entries[(u16)id] = NULL;
}

// 0x800397C0
void SetModelPool(struct ModelEntry *pool)
{
    ModelEntryPool = pool;
}

/* Entry of model number `id` in the model list. */
// 0x8003A704
struct ModelEntry *GetModelEntry(int id)
{
    return ModelEntryTable[0][ModelList[0].slots[(u16)id]];
}

/* Slots 0x80..0x89 all map to slot 3, anything else is unchanged. */
// 0x8003C134
int MapTextureSlot(int a)
{
    if ((u32)(a - 0x80) < 10) {
        return 3;
    }
    return a;
}

// 0x8003D4D8
void SetColourScale(int a)
{
    ColourScale = ((a & 0xFF) >> 1) + 0x60;
}

// 0x8003D4F0
int GetColourScale(void)
{
    return ((ColourScale - 0x60) << 1) & 0xFE;
}

// 0x8003D508
u8 GetColourScaleRaw(void)
{
    return ColourScale;
}

// 0x8003D724
void SetTextOption(u32 a)
{
    GlyphDrawCallback = a;
}

// 0x8003D730
void SetTextArea(int a, int b, int c, int d)
{
    D_8006A0D8 = a;
    D_8006A0DA = b;
    D_8006A0DC = c;
    D_8006A0DE = d;
}

/* Replaces CurrentFontWindow only while D_80069F0C is non-zero; returns the previous value. */
// 0x8003D780
u32 SetCurrentFontWindowIfAllowed(u32 a)
{
    u32 old = CurrentFontWindow;

    if (D_80069F0C != 0) {
        CurrentFontWindow = a;
    }
    return old;
}

/* Bit 0 set, bits 3 and 4 clear. */
// 0x8003E8E8
int IsListEntrySelectable(const u16 *flags)
{
    u32 v = *flags;

    if ((v & 1) == 0 || (v & 8) != 0) {
        return 0;
    }
    return (v & 0x10) == 0;
}

// 0x8003EC60
void ClearMenuStack(void)
{
    MenuDepth = 0;
}

/* Toggles bit 1. */
// 0x8003EC6C
void ToggleMenuFlag(u16 *p)
{
    *p ^= 2;
}

/* Makes `menu` the only entry of the menu stack. */
// 0x8003EC80
void SetOnlyMenu(u32 menu)
{
    CurrentMenu = menu;
    MenuStack[0] = menu;
    MenuDepth = 1;
}

// 0x8003EC9C
u32 GetCurrentMenu(void)
{
    return CurrentMenu;
}

/* Stores a new value, returns the old one. */
// 0x8003FBE4
u16 ExchangeSoundOption(int a)
{
    u16 old = D_800629A4;

    D_800629A4 = a;
    return old;
}

// 0x80040120
u16 GetSoundVolumeSetting(void)
{
    return D_80080870[0];
}

// 0x80040160
u16 GetMasterVolumeSetting(void)
{
    return D_80080872[0];
}

// 0x80040368
int GetEnvelopeLevelFromRate(int a)
{
    return ((u16)a >> 2) + 0x320;
}

// 0x80041178
u16 GetReverbOption(void)
{
    return D_800629A6;
}

// 0x80041188
void SetReverbOption(int a)
{
    D_800629A6 = a;
}

// 0x80041CDC
void ClearSoundSlot(u16 *p)
{
    *p = 0xFFFF;
}

/* Adds D_8006A0FC to D_8006A0F4 when `a` is 1. */
// 0x80042710
void AdvanceXaPosition(int a)
{
    if (a == 1) {
        D_8006A0F4 += D_8006A0FC;
    }
}

// 0x80042738
void ResetXaState(void)
{
    D_8006A0F4 = -1;
    D_8006A0F8 = -1;
    D_8006A0EA = 0;
    D_8006A0EC = 0;
}

// 0x80043030
u16 GetMusicVolume(void)
{
    return D_8006A0E8;
}

// 0x800433CC
int IsKnownPadType(int a)
{
    return a == 4 || a == 7;
}

/* Resets the "none" markers of an object. */
// 0x80043484
void ResetPadMarkers(u8 *obj)
{
    *(u16 *)(obj + 0x98) = 0xFFFF;
    *(u16 *)(obj + 0x9A) = 0xFFFF;
    *(u16 *)(obj + 0x96) = 0xFFFF;
    *(u16 *)(obj + 0x0C) = 0xFFFF;
    obj[0x9E] = 0x80;
    obj[0x9F] = 0x80;
    obj[0xA0] = 0x80;
    obj[0xA1] = 0x80;
}

// 0x80044460
void DisableStickAsDpad(void)
{
    StickDpadBits1 = 0;
}

// 0x80044470
void EnableStickAsDpad(void)
{
    StickDpadBits1 = 1;
}

/* Default values of a 5 byte record. */
// 0x800445DC
void SetDefaultNoteRecord(u8 *p)
{
    p[1] = 0x7F;
    p[0] = 0;
    p[2] = 0x40;
    p[3] = 0;
    p[4] = 0;
}

// 0x8004A720
int IsScreenFxActive(void)
{
    return TransitionStarted >= 2;
}

// 0x8004A734
u16 GetScreenFxState(void)
{
    return TransitionRunning;
}

// 0x8004B604
void SetScreenFxCallback(u32 a)
{
    IdleHook = (void (*)(void))a;
}

// 0x8004B610
void ClearScreenFxCallback(void)
{
    GradientEffectFlags = 0;
}

// 0x8004C484
int GetDisplayDepthMode(void)
{
    return MovieContext.depth ? 3 : 2;
}

// 0x8004CE78
void SetLoadingProgress(int a)
{
    LoadingTarget[0] = a;
}

// 0x8004D034
void SetDebugOutputFunc(u32 fn)
{
    PrintCharHook = fn;
}

// 0x8004D040
void SetDebugFlagWord(u32 a)
{
    D_8006A12C = a;
}

// 0x8004D04C
void SetHaltFunc(u32 a)
{
    D_8006A130 = a;
}

// 0x8004D058
void SetPauseFunc(u32 a)
{
    D_8006A134 = a;
}

// 0x8004D190
void SetDebugLineIndex(int a)
{
    D_8006A128 = a & 0x3F;
}

// 0x8004D1A0
int GetDebugMessageIndex(void)
{
    return D_80069F94 & 0x3F;
}

// 0x8004DB24
void MarkVramRecord(Rect *rect)
{
    *(u32 *)((u8 *)rect + 0x20) = 6;
}

/* Post-increment counter. */
// 0x8004E0F4
u32 NextVramSerial(void)
{
    return D_8006A138++;
}

// 0x8004E10C
void SetVramOption(u32 a)
{
    D_8006A138 = a;
}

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

/* Byte copy, forwards. */
// 0x8004F190
void CopyBytes(u8 *dst, const u8 *src, u32 n)
{
    while (n != 0) {
        *dst++ = *src++;
        n--;
    }
}

/* memset */
// 0x8004F1B8
void FillBytes(u8 *dst, u32 n, int value)
{
    while (n != 0) {
        *dst++ = value;
        n--;
    }
}

// 0x8004F1D8
void ClearBytes(u8 *dst, u32 n)
{
    while (n != 0) {
        *dst++ = 0;
        n--;
    }
}

// 0x8004F1F8
u16 SetMemoryFlags(int a)
{
    u16 old = D_80069FE4;

    D_80069FE4 = a;
    return old;
}

/* Sets each of the three words unless its argument is -1. */
// 0x8004F2E8
void SetMemoryLimits(int a, int b, int c)
{
    if (a != -1) {
        D_80069FD8 = a;
    }
    if (b != -1) {
        D_80069FDC = b;
    }
    if (c != -1) {
        D_80069FE0 = c;
    }
}

// 0x8004F854
u16 NextMemorySerial(void)
{
    return ++D_8006A154;
}

// 0x8004F8CC
void SetHeapParams(const u32 *src)
{
    int i;

    for (i = 0; i < 6; i++) {
        HeapParams[i] = src[i];
    }
}

// 0x80050094
int AssetNoOp(void)
{
    return 0;
}

// 0x800502F0
void EmptyCoreFunc(void)
{
}

// 0x8005030C
void SetDefaultSlotBlockSize(u32 z)
{
    D_800848B4[0] = z;
}

// 0x800506D0
void InitListCursor(LCursor *c)
{
    c->head = NULL;
    c->unk4 = 0;
    c->cur = NULL;
    c->unkC = 0;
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

/* ---- thin wrappers and a few more small functions ---- */
extern char ConfigFileName[];        /* config file name */
extern const u32 DefaultHeapParams[];   /* 6 words, see SetDefaultHeapParams */

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;
typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

// 0x800278FC
void GetScrollDelta(ScrollObj *obj, ScrollOut *out)
{
    s32 whole = obj->pos / 256;

    out->delta = whole;
    obj->pos = obj->pos - ((s16)whole << 8);
}

// 0x80026FAC
void AllocModelLists(void)
{
    ModelIndexLists = AllocMemory(0x2000);
}

// 0x8002C10C
int LoadDebugConfig(void)
{
    char buf[0x800];

    buf[0] = 0;
    LoadConfigFile(ConfigFileName, buf);
    return buf[0] != 0;
}

// 0x8002D650
void SetScreenOffset(int x, int y)
{
    SetGeomOffset((s16)x, (s16)y);
}

// 0x8002D67C
void SetDefaultScreenOffset(void)
{
    SetGeomOffset(0xA0, 0x78);
}

/* Data word of the current level (its first instruction, the load of CurrentLevelId, used to show up as a separate 4 byte symbol). */
// 0x80032214
u32 GetCurrentLevelDataWord(void)
{
    return GetLevelDataWord(CurrentLevelId);
}

/* Stores `*arg` as entry `id` if that entry is still empty; returns 1 when it did. */
// 0x8003971C
u32 AddModelListEntry(IList *list, int id, int arg)
{
    void **entry = &list->entries[(u16)id];

    if (*entry != NULL) {
        return 0;
    }
    *entry = *(void **)arg;
    return 1;
}

// 0x8003F9F8
s32 FreeSpuMemory(u32 addr)
{
    return SpuFree(addr);
}

/* Reads a big-endian signed halfword through a byte cursor and advances it by 2. */
// 0x80044554
s16 ReadBigEndianS16(const u8 **cursor)
{
    const u8 *p = *cursor;

    *cursor = p + 2;
    return (s16)((p[0] << 8) + p[1]);
}

// 0x8004C4A8
void *AllocMemory2(u32 size)
{
    return AllocMemory(size);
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

// 0x8004F8FC
void SetDefaultHeapParams(void)
{
    SetHeapParams(DefaultHeapParams);
}

// 0x8004FC18
void InitCdLoader(void)
{
    CdLoadState = 4;
    CdInit();
    CdSetDebug(0);
}

// 0x80035D5C
s16 EffectDoneStateThunk(Fsm *f)
{
    return EffectDoneState(f);
}

/* ---- functions that do not fit their slot with this GCC (linked into the overflow area, see reimpl_build.py) ---- */

// 0x80027784
int NChunkExists(int id)
{
    return NChunkTable[(u16)id].data != 0;
}

/* Sets all 8 message usage counters to 3. */
// 0x8002C81C
void ResetMessageUsage(void)
{
    int i;

    for (i = 7; i >= 0; i--) {
        MessageShowCounts[i] = 3;
    }
}

/* Clears the three words that StoreStartPos sets (start position and rotation of the level). */
// 0x80031FF4
void ClearPlayerStartPoint(void)
{
    StartPosX[0] = 0;
    StartPosZ[0] = 0;
    D_8007C880[0] = 0;
}

/* Maps bits 12..15 of a map cell to a byte through a table. */
// 0x80032CCC
int MapCellTypeToByte(int cellArg)
{
    u32 cell = ((u32 *)OverlayLoadArea)[(s16)cellArg];

    return TileGroupToTextureIndex[(cell >> 12) & 0xF];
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

// 0x800433B0
u32 GetPadLayoutEntry(int a)
{
    return D_800629FC[(s16)a];
}

/* Marks the 12 byte header in front of `data` as cleaned (bit 0 of its first word) and remembers it. */
// 0x8004F5FC
void FreeMemory(void *data)
{
    u32 *header;

    if (data == NULL) {
        return;
    }
    header = (u32 *)((u8 *)data - 0xC);
    *(u16 *)((u8 *)data - 8) = 0;
    HeapCursor = header;
    header[0] |= 1;
}

/* Frees the model index lists allocated by AllocModelLists. */
// 0x80026FD0
void FreeModelLists(void)
{
    FreeMemory(ModelIndexLists);
    ModelIndexLists = NULL;
}

/* Master volume (both channels) of the SPU. */
// 0x8003F3F0
void SetSpuMasterVolume(s16 volume)
{
    SpuCommonAttr attr;

    attr.mvol.left = volume;
    attr.mvol.right = volume;
    attr.mask = 3;
    SpuSetCommonAttr(&attr);
}

/* CD audio volume (both channels) of the SPU. */
// 0x8003F420
void SetSpuCdVolume(s16 volume)
{
    SpuCommonAttr attr;

    attr.cd.volume.left = volume;
    attr.cd.volume.right = volume;
    attr.mask = 0xC0;
    SpuSetCommonAttr(&attr);
}
