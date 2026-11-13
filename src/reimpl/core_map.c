/* source/core/map.c: reimplementation (behaviour-equivalent, not byte-matching). Batches 1-2 of core_map. */
/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const */
#include "game.h"

/* TODO(integrate): this file was written without touching other files. Remove this block when done.
 *  - include/game.h: move the declarations from the "local to core_map.c" section below into game.h
 *    (section "source/core/map.c"); delete them here. D_800236AC is the rodata string
 *    "source/core/map.c" (needs the name D_800236AC in symbol_addrs.txt as it is; no rename needed).
 *  - tools/difftest_setups.py: add setups for the 9 functions of this batch:
 *      func_8002EDBC (writes 0x4000 words at D_80010000: check memory content, not the stack),
 *      Map_Handler, MBX_Handler, MCL_Handler (these three use the IFF handler signature, `arg` points to
 *      a MapArg with .ctx = a MapCtx; MCL_Handler calls LoadImage/DrawSync/func_8003D514/func_8004E864),
 *      Map_FindMbxCtx and func_8002F86C (read the array D_80072428 of 6 MapCtx, 0x1248 bytes each),
 *      Map_MapEntrySetup, LevelData_Setup, MAP_LevelDataBND_Setup (calls Asset_Load, IFF_Setup, Asset_Setup).
 *    Fatal paths (Debug_Exception, Core_HaltProgram) are stubs in difftest: check that both versions call
 *    them with the same line number (0x33F, 0x398, 0x457, 0xC6C).
 *  - Batch 2 (func_8002EDE8, func_8002EED4, func_8002F074, func_8002F0A8, func_8002F170, func_8002F190,
 *    Map_UnkSetup, func_8002F574): declarations in the same local section. Globals D_80069E18/1C/1E/20 are
 *    gp-relative scalars (declared as scalars, not arrays). func_8002EDE8 and func_8002F074 are file-load
 *    callbacks (FileSlot* -> int, passed to FileIoHandler as u32 addresses). func_8002F0A8 calls FileIoHandler
 *    with name bytes "NME" + digit; func_8002F574 only forwards its argument to 8 overlay functions
 *    (stub them in difftest, declare in game.h with the other overlay functions).
 *    Memory_Alloc(0x11980) in func_8002EED4 can fail: the fatal path must be stubbed (line 0x530).
 *  - Mutation checks: change a constant in each function, difftest must fail.
 */

/* ---- local to core_map.c (move to game.h, see above) ---- */
#define MAP_FAIL(line) CORE_FAIL(D_800236AC, line)
extern char D_800236AC[];        /* "source/core/map.c" */

/* One 16 byte record of a map context (only the two halfwords that are written are known). */
typedef struct MapEntry {
    u16 pad0;
    u16 a;                       /* 0x02 */
    u16 pad4;
    u16 b;                       /* 0x06 */
    u8 pad8[8];
} MapEntry;

/* Destination of a palette block in video memory: 0x24 byte records, x/y at +8/+0xA (a Rect-like prefix). */
typedef struct MapClutDst {
    u8 pad0[8];
    u16 x;                       /* 0x08 */
    u16 y;                       /* 0x0A */
    u8 pad0C[0x10];
    u16 f1C;                     /* 0x1C: only meaningful for record 0, MBX_Handler reads it as ctx->f44 */
    u8 pad1E[6];
} MapClutDst;

/* Map loading context, six of them at D_80072428 (0x1248 bytes each). */
typedef struct MapCtx {
    u16 f00;                     /* 0x00: priority, func_8002F86C picks the highest */
    u8 pad02[0x16];
    u16 f18;                     /* 0x18 */
    u8 pad1A[0x0E];
    MapClutDst clut[4];          /* 0x28: ends at 0xB8; clut[0].f1C is the word at 0x44 */
    u16 busy;                    /* 0xB8: non-zero = in use */
    u16 key;                     /* 0xBA: Map_FindMbxCtx looks the context up by this */
    u16 padBC;
    u16 count;                   /* 0xBE: number of entries */
    u16 kind;                    /* 0xC0: 4 or 8 */
    u16 padC2;
    u16 *table;                  /* 0xC4: remap table for chunk type '4' */
    MapEntry entries[0x118];     /* 0xC8 */
} MapCtx;
extern MapCtx D_80072428[];      /* [6] */

/* The `arg` of the map chunk handlers. */
typedef struct MapArg {
    u8 pad0[4];
    const u8 *data;              /* 0x04: set by Map_Handler */
    u8 pad8[0x14];
    MapClutDst *clutDst;         /* 0x1C */
    MapCtx *ctx;                 /* 0x20 */
} MapArg;

extern u32 D_8007C754[];         /* [0]: size of the map buffer (outside gp range) */
extern AssetEntry D_80061D64[];  /* level data file; its `buffer` word is D_80061D6C */
extern IffChunkDef D_8006276C[]; /* chunk handlers of the level data file */
extern u8 D_8007C718[];

void Core_CopyTo(void *dst, const void *src, u32 size);

/* Tail of the FileSlot request used by the map loaders (FileRequest only describes the first 0x20 bytes). */
typedef struct MapFileReq {
    u8 pad0[0x30];
    s32 f30;                     /* 0x30: bit number to mark as used in D_800D29A8, 0 = none */
    u32 f34;                     /* 0x34: map id (0..5), read as a halfword */
} MapFileReq;

extern u8 *D_80069E18;           /* buffer of the map file (0x11980 bytes), NULL = not allocated */
extern u8 D_80069E1C;            /* id of the map that is loaded */
extern s16 D_80069E1E;           /* bit number set in D_800D29A8 for it, -1 = none */
extern s16 D_80069E20;           /* result of func_8003ABC4 when it was loaded, -1 = none */
extern u32 D_800D29A8[];         /* bit set, 32 per word (outside gp range) */

FileSlot *FileIoHandler(int id, const u8 *sub, u32 buffer, u32 arg14, u32 arg1c);
void func_800397C0(void *a, int b);
void func_8002773C(int a, int b);
void func_800506D0(void *a);
void func_800A2264(void *a);
void func_800C61D0(void *a);
void func_800AABA4(void *a);
void func_80038F44(void *a);
void func_800B7C9C(void *a);
void func_800B560C(void *a);
void func_800A21C4(void *a);
void func_800C5DE4(void *a);
int func_8002EDE8(FileSlot *slot);
int func_8002F074(FileSlot *slot);
/* ---- end of local declarations ---- */

#define MAP_TYPE_4 '4'          /* chunk id "MBX4"/"MCL4": the variant with a remap table / several palette blocks */

/* Chunk MBX: a list of 16 byte records (up to 0x1180 bytes) copied into the context; every record gets the
 * two halfwords a and b filled in (for type '4' `a` is looked up in the context's remap table). */
// 0x8002E9A8
int MBX_Handler(const u8 *data, const char *id, u32 size, u32 arg)
{
    MapCtx *ctx;
    s16 i;

    if (size > 0x1180) {
        MAP_FAIL(0x33F);
    }
    ctx = ((MapArg *)arg)->ctx;
    ctx->count = size >> 4;
    Core_CopyTo(ctx->entries, data, size);
    if (id[3] == MAP_TYPE_4) {
        for (i = 0; i < ctx->count; i++) {
            MapEntry *e = &ctx->entries[i];

            e->a = ctx->table[e->a];
            e->b = ctx->f18;
        }
    } else {
        for (i = 0; i < ctx->count; i++) {
            MapEntry *e = &ctx->entries[i];

            e->b = ctx->f18;
            e->a = ctx->clut[0].f1C;
        }
    }
    return 0;
}

/* Chunk MCL: palettes (16 bit colours) of the map. The colours are converted in place (bit 15 set, 0 becomes
 * 0x421 or stays transparent), then uploaded to video memory. Without '4' a single block of up to two
 * palettes goes to arg->clutDst; with '4' up to four blocks of 16 palettes go to ctx->clut[k]. */
// 0x8002EB00
int MCL_Handler(const u8 *data, const char *id, u32 size, u32 arg)
{
    MapArg *a = (MapArg *)arg;
    MapCtx *ctx = a->ctx;
    int count = func_8004E864((void *)data);     /* number of palettes */
    u16 *src = (u16 *)(data + 4);                /* converted in place */
    Rect rect;
    int bytes, n, i;

    if (id[3] != MAP_TYPE_4) {
        u16 *p = src;

        if (count > 2) {
            count = 2;
        }
        bytes = count << 9;
        if (bytes == 0) {
            MAP_FAIL(0x398);
        }
        n = bytes >> 1;
        for (i = 0; i < n; i++, p++) {
            if ((i & 0xFF) == 0) {
                *p = 0;
            } else if ((i & 0xFF) < 0x11) {
                *p |= 0x8000;
            } else if (*p == 0) {
                *p = 0x421;
            }
            func_8003D514(p);
        }
        rect.x = a->clutDst->x;
        rect.y = a->clutDst->y;
        rect.w = bytes >> 1;
        rect.h = 1;
        LoadImage(&rect, src);
        return 0;
    }

    rect.h = 1;
    if (count > 0x40) {
        count = 0x40;
    }
    for (i = 0; count > 0; i++, count -= 16) {
        MapClutDst *dst = &ctx->clut[i];
        u16 *p = src;
        int j;

        bytes = count < 0x11 ? count << 5 : 0x200;
        n = bytes >> 1;
        for (j = 0; j < n; j++, p++) {
            *p = *p == 0x1F ? 0 : *p | 0x8000;
            func_8003D514(p);
        }
        rect.x = dst->x;
        rect.y = dst->y;
        rect.w = bytes >> 1;
        LoadImage(&rect, src);
        DrawSync(0);
        src = (u16 *)((u8 *)src + bytes);
    }
    return 0;
}

/* Generic map chunk handler: remembers the data pointer and checks that the chunk fits the map buffer. */
// 0x8002ED50
int Map_Handler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ((MapArg *)arg)->data = data;
    if (D_8007C754[0] < size + 8) {
        MAP_FAIL(0x457);
    }
    return 0;
}

/* Fills the first 64 KB of the overlay load area with the word 0xF. */
// 0x8002EDBC
void func_8002EDBC(void)
{
    u32 *p = (u32 *)D_80010000;
    u32 *end = p + 0x4000;

    do {
        *p = 0xF;
        p++;
    } while (p != end);
}

/* Resets a map slot: no entries, default scale 0x800, the eight bytes at 0x40 set to 0xF, both pointer tables
 * of six words cleared. */
// 0x8002F1F4
void Map_MapEntrySetup(u8 *slot)
{
    s16 i;

    *(s16 *)(slot + 0xA) = 0x800;
    slot[0xC] = 0;
    *(s16 *)(slot + 0x8) = 0;
    *(u32 *)(slot + 0x4) = 0;
    slot[0x48] = 1;
    for (i = 0; i < 8; i++) {
        slot[0x40 + i] = 0xF;
    }
    for (i = 0; i < 6; i++) {
        *(u32 *)(slot + 0x10 + i * 4) = 0;
        *(u32 *)(slot + 0x28 + i * 4) = 0;
    }
}

/* Finds the map context whose key is `key` (0xFFFF = none), NULL when there is none. */
// 0x8002F7F4
MapCtx *Map_FindMbxCtx(u32 key)
{
    s16 i;

    key &= 0xFFFF;
    if (key == 0xFFFF) {
        return NULL;
    }
    for (i = 0; i < 6; i++) {
        if (D_80072428[i].key == key) {
            return &D_80072428[i];
        }
    }
    return NULL;
}

/* Picks a free context (not busy) of kind 4 when bit 15 of `flags` is set, else of kind 8; of those, the one
 * with the highest f00. NULL when there is none. */
// 0x8002F86C
MapCtx *func_8002F86C(u32 flags)
{
    s16 best = 0;
    int bestIdx = -1;
    s16 i;
    u16 want = (flags & 0x8000) ? 4 : 8;

    for (i = 0; i < 6; i++) {
        MapCtx *c = &D_80072428[i];

        if (c->busy != 0) {
            continue;
        }
        if (c->kind != want) {
            continue;
        }
        if (best < (int)c->f00) {
            best = c->f00;
            bestIdx = i;
        }
    }
    if ((s16)bestIdx == -1) {
        return NULL;
    }
    return &D_80072428[(s16)bestIdx];
}

/* Chunk handler of the level data: when the two digits of the chunk id (the last two characters, "..NN")
 * equal the current level, the 0x154 bytes are copied to arg+0xC and the three words at arg are cleared. */
// 0x80030C20
int LevelData_Setup(const u8 *data, const char *id, u32 size, u32 arg)
{
    u8 *dst = (u8 *)arg;

    if ((id[2] - '0') * 10 + (id[3] - '0') != D_800D28C7[0]) {
        return 0;
    }
    Core_CopyTo(dst + 0xC, data, 0x154);
    *(u32 *)(dst + 0) = 0;
    *(u32 *)(dst + 4) = 0;
    *(u32 *)(dst + 8) = 0;
    return 1;
}

/* Loads the level data file of `level` and runs its chunk handlers. */
// 0x80030C9C
void MAP_LevelDataBND_Setup(u8 level)
{
    D_800D28C7[0] = level;
    if (Asset_Load(&D_80061D64[0])) {
        MAP_FAIL(0xC6C);
    }
    IFF_Setup((const u8 *)D_80061D64[0].buffer, D_8006276C, (u32)D_8007C718);
    Asset_Setup(&D_80061D64[0]);
}

/* Callback of the map file load: marks the bit the request carries as used, sets up the file's chunks and
 * clears the actors. Does nothing when the request's map id is out of range. */
// 0x8002EDE8
int func_8002EDE8(FileSlot *slot)
{
    MapFileReq *req = (MapFileReq *)slot->request;

    if ((u16)req->f34 < 6) {
        s32 bit = req->f30;

        if (bit != 0) {
            s16 idx = bit;

            D_80069E1E = idx;
            D_800D29A8[idx / 32] |= 1 << (bit & 0x1F);
        }
        D_80069E20 = func_8003ABC4();
        func_800397C0(D_80069E18 + 0x9000, 0x800);
        IFF_Setup(D_80069E18, (const IffChunkDef *)D_80062920, 0);
        IFF_Setup(D_80069E18, (const IffChunkDef *)D_80061BDC, 0);
        Actors_Empty();
        func_800397C0(NULL, 0);
    }
    return 2;
}

/* Switches the loaded map to `id`: releases what the previous one held (its bit, its model set) and prepares
 * the buffer. Ids 0..5 are maps (returns 0, they are loaded afterwards), 0xFC allocates the map buffer, 0xFD
 * frees it, everything else just records the id. Returns 1 when `id` is already current. */
// 0x8002EED4
int func_8002EED4(u32 id)
{
    int result = 1;

    id &= 0xFFFF;
    if (D_80069E1C == id) {
        return 1;
    }
    if (D_80069E1E != -1) {
        s16 bit = D_80069E1E;

        D_800D29A8[bit / 32] &= ~(1 << (bit & 0x1F));
    }
    if (D_80069E20 != -1) {
        func_8003ABDC((u16)D_80069E20);
        func_8002773C(0x70, 0x10);
        Actors_Empty();
    }
    if (id == 0xFC) {
        if (D_80069E18 == NULL) {
            D_80069E18 = Memory_Alloc(0x11980);
            if (D_80069E18 == NULL) {
                MAP_FAIL(0x530);
            }
        }
    } else if (id == 0xFD) {
        if (D_80069E18 != NULL) {
            Asset_Clean_Data(D_80069E18);
            D_80069E18 = NULL;
        }
    } else if (id < 6) {
        result = 0;
    }
    D_80069E1C = id;
    D_80069E1E = -1;
    D_80069E20 = -1;
    return result;
}

/* Callback after a map file was found: returns 2 when switching to the request's map needs a load, else 0. */
// 0x8002F074
int func_8002F074(FileSlot *slot)
{
    return (u16)func_8002EED4((u16)((MapFileReq *)slot->request)->f34) != 0 ? 2 : 0;
}

/* Starts loading map `id` (0..5) from the file "NME<id>"; ids 0xFC and above are only passed to
 * func_8002EED4 (0xFE does nothing). Returns the file slot of the load, NULL when none was started. */
// 0x8002F0A8
FileSlot *func_8002F0A8(u32 arg)
{
    u32 id = arg & 0xFFFF;
    FileSlot *slot = NULL;
    u8 *buffer = D_80069E18;

    if (id < 0xFE) {
        if (id < 0xFC && id < 6) {
            u8 name[4];

            name[0] = 'N';
            name[1] = 'M';
            name[2] = 'E';
            name[3] = arg + '0';
            slot = FileIoHandler((s16)D_8007C750[0], name, (u32)buffer, (u32)func_8002EDE8, (u32)func_8002F074);
            if (slot != NULL) {
                ((MapFileReq *)slot->request)->f34 = id;
            }
            return slot;
        }
    } else if (id == 0xFE) {
        return NULL;
    }
    func_8002EED4(id);
    return NULL;
}

// 0x8002F170
FileSlot *func_8002F170(void)
{
    return func_8002F0A8(0xFF);
}

// 0x8002F190
FileSlot *func_8002F190(void)
{
    return func_8002F0A8(0xFD);
}

/* Resets the first fields of a map object (scale 0x800, 0xFFF, 1, ...) and clears the table pointer at 0x228. */
// 0x8002F1B0
void Map_UnkSetup(u8 *obj)
{
    *(s16 *)(obj + 0x0) = 0x800;
    *(s16 *)(obj + 0x2) = 0xFFF;
    *(s16 *)(obj + 0x4) = 1;
    *(s16 *)(obj + 0x6) = 0;
    *(s16 *)(obj + 0x8) = 0;
    *(u32 *)(obj + 0x228) = 0;
    func_800506D0(obj + 0x670);
}

/* Runs the per-map setup of eight overlay modules in a fixed order. */
// 0x8002F574
void func_8002F574(void *map)
{
    func_800A2264(map);
    func_800C61D0(map);
    func_800AABA4(map);
    func_80038F44(map);
    func_800B7C9C(map);
    func_800B560C(map);
    func_800A21C4(map);
    func_800C5DE4(map);
}
