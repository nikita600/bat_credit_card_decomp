/* source/core/map.c: reimplementation (behaviour-equivalent, not byte-matching). All of core_map. */
/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const */
#include "game.h"

/* TODO(integrate): this file was written without touching other files. Remove this block when done.
 *  - include/game.h: move the declarations from the "local to core_map.c" section below into game.h
 *    (section "source/core/map.c") and delete them here. Mcd_SetupEntry is defined in core_mcdfile.c but not
 *    declared in game.h; FileIoHandler (core_fileio.c) neither. Asset_LoadFromCD is declared `void` in game.h
 *    but returns a value that Map_Textures_Setup/Map_Setup_2 test (low 16 bits non-zero = still busy): change the
 *    prototype to `u16` (core_fileiocd.c ignores the result) and delete the alias Asset_LoadFromCD_r.
 *    D_800236AC is the rodata string "source/core/map.c" (name stays as it is).
 *  - tools/difftest_setups.py: setups for all 35 functions. Notes for the setups:
 *      * Fatal paths (Debug_Exception, Core_HaltProgram) are stubs: both versions must report the same line
 *        (0x33F 0x398 0x457 0x530 0x656 0x6EA 0x842 0x8F1 0xB5F 0xC6C 0xCDB 0xCEB 0xCFF 0xD04 0xD12 0xD1C
 *        0xD68 0xD6F 0xD81 0xD89 0xD92 0xDAA 0xE79 0xED2 0xEF4).
 *      * Chunk handlers (IffHandler signature, `arg` = a MapArg/MapLoadReq): MBX_Handler, MCL_Handler,
 *        Map_Handler, LevelData_Setup. MCL_Handler writes the data in place (compare the buffer).
 *      * File slot callbacks (MapLoadSlot*, state machines on slot->state): func_8002EDE8, func_8002F074,
 *        Map_Textures_Setup (3,5,6,7), func_8002F990, func_8002FDEC, Map_Setup (3,5), Map_Setup_2 (3,5,6,7).
 *        Their callees func_80050364/func_800507C8/FileIoHandler are stubs; pass slot->req as a real buffer.
 *      * Callbacks are passed as addresses (FileIoHandler args, func_80050364 first arg, slot->callback):
 *        compare them as the address of the function with the same name in both builds.
 *      * Tables in the setups: D_80072428 (6 MapCtx, 0x1248 bytes), D_800722A8 (5 MapUnit, 0x4C),
 *        D_800791D8 (8 objects, 0x6A8), D_80010000 (cell array of u32, up to 0x4000 entries; func_8002EDBC
 *        writes all of it), D_800D29A8 (bit set), D_8007C770 (16 x 4 u16), D_8007C718, D_8007C724..D_8007C75E.
 *      * func_8002EDBC / CMAP_func / func_8003141C touch D_80010000: check memory content, not just the stack.
 *      * func_80043240 takes no arguments (the original builds a 4 character name on its stack right before
 *        the call, dead code, not reproduced). func_8002F574 forwards its argument to 8 overlay functions.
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
    u16 index;                   /* 0xBC: own index in D_80072428 (set by func_80030AA4) */
    u16 count;                   /* 0xBE: number of entries */
    u16 kind;                    /* 0xC0: 4 or 8 */
    u16 padC2;
    u16 *table;                  /* 0xC4: remap table for chunk type '4' */
    MapEntry entries[0x118];     /* 0xC8 */
} MapCtx;
extern MapCtx D_80072428[];      /* [6] */

/* One loaded map block ("unit", 0x4C bytes, five of them at D_800722A8). RayObj.params of an object points to
 * the unit the object shows. */
typedef struct MapUnit {
    u8 *data;                    /* 0x00: buffer the block was loaded into (Memory_Alloc'ed), NULL = none */
    const u8 *base;              /* 0x04: header of the block, set by the chunk handlers; keys of the six contexts
                                  *       are halfwords at base + 0x6C + 4 * n (0xFFFF = none) */
    s16 id;                      /* 0x08: tile id the block holds, 0 = none */
    u16 f0A;                     /* 0x0A: 0x800 when free, else a priority */
    u8 users;                    /* 0x0C: number of objects that show it */
    u8 pad0D[3];
    MapCtx *ctx[6];              /* 0x10: contexts of the block, NULL = none */
    MapCtx *ctx2[6];             /* 0x28: second table (handed to the renderer with the object's params) */
    u8 objs[8];                  /* 0x40: indices of the objects that use it, 0xF = free entry */
    u8 flags;                    /* 0x48: 1 = free, 2 = loading, 4 = in use */
    u8 pad49[3];
} MapUnit;
extern MapUnit D_800722A8[];     /* [5] */

/* A world object of the map (the RayObj of RayCone, 0x6A8 bytes, eight of them at D_800791D8); only the fields
 * this file uses. Index it through MAP_OBJ so the stride does not depend on the RayObj declaration. */
typedef struct MapObj {
    s16 f00;                     /* 0x00: 0x800 when idle, else 0 or 2 */
    s16 f02;                     /* 0x02: index of the map cell it stands on (0xFFF = none) */
    u16 f04;                     /* 0x04 */
    u16 f06;                     /* 0x06: 1 = being set up */
    s16 f08;
    u8 pad0A[0x20C - 0x0A];
    u32 f20C;                    /* 0x20C: -> D_80072228 colour table entry */
    u8 pad210[0x228 - 0x210];
    MapUnit *unit;               /* 0x228 (RayObj.params) */
    u8 pad22C[0x66C - 0x22C];
    u8 *buffer;                  /* 0x66C: Memory_Alloc'ed work buffer */
    u8 pad670[0x6A8 - 0x670];
} MapObj;
#define MAP_OBJ(i) (((MapObj *)D_800791D8) + (i))
#define MAP_UNIT_OF_OBJ(i) (MAP_OBJ(i)->unit)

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

/* Slot of the map load callbacks (a FileSlot with the state word at 0x32 and the request at 0x38). */
typedef struct MapLoadReq {
    s16 id;                      /* 0x00: index into D_80061CB0 */
    u8 pad2[2];
    AssetEntry *entry;           /* 0x04 */
    u8 sub[4];                   /* 0x08: sub-file name, 4 characters */
    u8 padC[4];
    s32 size;                    /* 0x10: from Mcd_GetSubFileSize */
    u8 pad14[4];
    u8 *ctxRect;                 /* 0x18: ctx + 4 */
    MapClutDst *clutDst;         /* 0x1C: ctx + 0x28 (the MapArg fields, the request is the handlers' `arg`) */
    MapCtx *ctx;                 /* 0x20 */
    u8 pad24[8];
    u32 f2C;                     /* 0x2C: textures load: two hex digits (nibbles) naming the sub-file;
                                  *       Map_Setup: object index; Map_Setup_2: map cell index */
    u32 f30;                     /* 0x30: ctx index / cell index / object index, see the users */
    u32 f34;                     /* 0x34: 0xFE / unit index */
} MapLoadReq;

typedef struct MapLoadSlot {
    u8 pad0[8];
    u32 callback;                /* 0x08: the function called every frame (Map_Setup_2 replaces itself) */
    u8 padC[0x26];
    u16 state;                   /* 0x32: 3 = start, 6 = read, 5 = wait, 7 = finish */
    u8 pad34[2];
    u16 flags36;                 /* 0x36: low byte kept, high byte = priority class (0x14..0x16) */
    MapLoadReq *req;             /* 0x38 */
} MapLoadSlot;

extern u32 D_8007C758[];         /* [0]: size of the map data buffer */
extern u8 D_800234E4[];          /* hex digit table */
extern IffChunkDef D_80062794[]; /* chunk handlers of a map file */
extern u32 D_80083FC8[];         /* [0] = time of the last GetRCnt, [1] cleared (see also RayCone) */
u16 Asset_LoadFromCD_r(void) __asm__("Asset_LoadFromCD");
void func_80043240(void);
void func_8004EF78(AssetEntry *entry, u8 *buffer, const u8 *sub);

extern u32 D_8007C724[];         /* [0]: map flags (bit 0 = clear, bit 2 = objects need setup, 0x400 = keep going) */
extern u16 D_8007C75C[];         /* [0]: number of map objects in use */
extern u16 D_8007C75E[];         /* [0]: number of map units in use */
extern u32 D_8007C734[];         /* [0]: file id (0xFFFF = none) of the map data file */
extern u32 D_8007C738[];         /* [6]: file ids (0xFFFF = none) of the map texture files */
extern u32 D_800D2AB0[];         /* [0]: queue handed to the file slot functions */
extern u16 D_800234CC[];         /* [5]: cell index offsets of the neighbours that func_8002F990 looks at */
extern u8 D_800234D8[];          /* tile group -> index into D_8007C738 */
extern u8 D_80072228[];          /* 32 colours of 4 bytes */
extern u8 D_80069E64[], D_80069E6C[];   /* sub-file names of the map files */
extern IffChunkDef D_80062784[]; /* chunk handlers of a map unit file */
extern s16 D_8006A0C0;           /* gp-relative flag */
extern u16 D_8007C770[];         /* 16 records of 4 halfwords (x, y, type, kind), see textures */

int Mcd_SetupEntry(AssetEntry *entry);
void func_8002CDB8(int a, int b);
void func_8002CEAC(int a);
void func_8002CE7C(int a);
void func_800508AC(void *a);
void func_800507C8(u32 queue, void *slot);
void func_80031FF4(void);
int func_8002F990(MapLoadSlot *slot);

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

/* Resets a map unit: no data, free, default priority 0x800, no objects (0xF), no contexts. */
// 0x8002F1F4
void Map_MapEntrySetup(MapUnit *unit)
{
    s16 i;

    unit->f0A = 0x800;
    unit->users = 0;
    unit->id = 0;
    unit->base = NULL;
    unit->flags = 1;
    for (i = 0; i < 8; i++) {
        unit->objs[i] = 0xF;
    }
    for (i = 0; i < 6; i++) {
        unit->ctx[i] = NULL;
        unit->ctx2[i] = NULL;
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

#define HDR16(off) (*(const u16 *)(hdr + (off)))
#define HDR32(off) (*(const u32 *)(hdr + (off)))
#define OBJ16(off) (*(u16 *)(obj + (off)))
#define OBJPTR(off) (*(const u8 **)(obj + (off)))

/* Fills a map object from the header at `a->base`: halfword parameters, pointers into the block (offsets are
 * relative to the block), the copy of the block's data part, the table of `OBJ16(0x216)` records at 0x25C and
 * the two byte arrays (8 zeros at 0x680, 0x20 times 0x40 at 0x688). */
// 0x8002F27C
void Map_MapAssetSetup(MapUnit *a, u8 *obj)
{
    const u8 *hdr = a->base;
    const u8 *base = a->base;
    const u8 *p;
    s16 i;

    OBJ16(0x218) = HDR16(0x50);
    OBJ16(0x21A) = HDR16(0x52);
    OBJ16(0x210) = HDR16(0x54);
    OBJ16(0x224) = HDR16(0x56);
    OBJ16(0x212) = HDR16(0x58);
    OBJ16(0x220) = HDR16(0x62);
    OBJ16(0x214) = HDR16(0x64);
    OBJ16(0x216) = HDR16(0x66);
    OBJ16(0x222) = HDR16(0x68);
    OBJPTR(0x23C) = base + HDR32(0x04);
    OBJPTR(0x240) = base + HDR32(0x08);
    OBJPTR(0x234) = base + HDR32(0x0C);
    OBJPTR(0x22C) = base + HDR32(0x10);
    OBJPTR(0x230) = base + HDR32(0x14);
    OBJPTR(0x244) = base + HDR32(0x18);
    OBJPTR(0x258) = base + HDR32(0x20);
    if (D_8007C758[0] < HDR32(0x48)) {
        MAP_FAIL(0x656);
    }
    Core_CopyTo((void *)OBJPTR(0x66C), base + HDR32(0x00), HDR32(0x48));
    OBJPTR(0x238) = OBJPTR(0x66C) + HDR32(0x24);
    OBJPTR(0x248) = OBJPTR(0x66C) + HDR32(0x28);
    OBJPTR(0x24C) = OBJPTR(0x66C) + HDR32(0x2C);
    OBJPTR(0x250) = OBJPTR(0x66C) + HDR32(0x30);
    OBJPTR(0x254) = OBJPTR(0x66C) + HDR32(0x34);
    OBJPTR(0x664) = OBJPTR(0x66C) + HDR32(0x3C);
    OBJPTR(0x660) = OBJPTR(0x66C) + HDR32(0x40);
    OBJPTR(0x668) = OBJPTR(0x66C) + HDR32(0x44);
    p = OBJPTR(0x66C) + HDR32(0x38);
    OBJPTR(0x25C) = NULL;
    for (i = 0; i < OBJ16(0x216); i++) {
        *(const u8 **)(obj + 0x25C + i * 4) = p;
        p += *(const u16 *)p * 4 + 4;
    }
    OBJ16(0x21C) = OBJ16(0x218) << 8;
    OBJ16(0x21E) = OBJ16(0x21A) << 8;
    for (i = 0; i < 8; i++) {
        obj[0x680 + i] = 0;
    }
    for (i = 0; i < 0x20; i++) {
        obj[0x688 + i] = 0x40;
    }
}

/* Load callback of the map textures file, a state machine on slot->state: 3 finds the sub-file (named by the
 * two nibbles of req->f2C) and sizes it, 6 waits for the CD and starts the read into the map buffer, 5 waits
 * for the read, 7 runs the chunk handlers of the file and frees the context. Returns 1 while waiting, 2 when
 * done. */
// 0x8002F5D4
int Map_Textures_Setup(MapLoadSlot *slot)
{
    MapLoadReq *req = slot->req;
    MapCtx *ctx = req->ctx;

    switch (slot->state) {
    case 3:
        D_80083FC8[0] = GetRCnt(0xF2000001);
        D_80083FC8[1] = 0;
        func_8002F074((FileSlot *)slot);
        req->entry = &D_80061CB0[req->id];
        req->sub[0] = '0';
        req->sub[1] = '0';
        req->sub[2] = D_800234E4[(req->f2C >> 4) & 0xF];
        req->sub[3] = D_800234E4[req->f2C & 0xF];
        req->size = Mcd_GetSubFileSize((u32)req->entry, req->sub);
        if (req->size <= 0) {
            MAP_FAIL(0x6EA);
        }
        slot->state = 6;
        /* fall through */
    case 6:
        if (Asset_LoadFromCD_r() != 0) {
            return 1;
        }
        func_80043240();
        func_8004EF78(req->entry, D_80069E18, req->sub);
        slot->state = 5;
        return 1;
    case 5:
        if (Asset_LoadFromCD_r() == 0) {
            slot->state = 7;
        }
        return 1;
    case 7:
        D_80083FC8[0] = GetRCnt(0xF2000001);
        D_80083FC8[1] = 0;
        IFF_Setup(D_80069E18, D_80062794, (u32)req);
        ctx->busy = 0;
        ctx->f00 = 2;
        DrawSync(0);
        return 2;
    default:
        return 1;
    }
}

/* The six contexts of a unit are looked up by the keys in its header: contexts that exist are marked in use (2),
 * the missing ones are taken from the free ones, set up and loaded by a Map_Textures_Setup file slot. */
#define UNIT_KEY(unit, j) (*(const u16 *)((unit)->base + 0x6C + (j) * 4))

static inline __attribute__((always_inline)) void map_bind_unit(MapUnit *unit, int line)
{
    s16 j;

    for (j = 0; j < 6; j++) {
        u32 key = UNIT_KEY(unit, j);
        MapCtx *ctx;

        if (key == 0xFFFF) {
            unit->ctx[j] = NULL;
            continue;
        }
        ctx = Map_FindMbxCtx(key);
        if (ctx == NULL) {
            ctx = func_8002F86C(key);
            if (ctx != NULL) {
                MapLoadSlot *ls;
                MapLoadReq *req;

                ctx->f00 = 0;
                ctx->count = 0;
                ctx->busy = 1;
                ctx->key = key;
                ls = (MapLoadSlot *)func_80050364((FileCb)Map_Textures_Setup, 0x38);
                if (ls == NULL) {
                    MAP_FAIL(line);
                }
                ls->flags36 = (u8)ls->flags36 | 0x1500;
                req = ls->req;
                req->f2C = key & 0x7FFF;
                req->f34 = 0xFE;
                req->ctxRect = (u8 *)ctx + 4;
                req->clutDst = &ctx->clut[0];
                req->ctx = ctx;
                req->f30 = ctx->index;
                req->id = (s16)D_8007C734[0];
                func_800507C8(D_800D2AB0[0], ls);
            }
        }
        unit->ctx[j] = ctx;
    }
}

/* Request of func_8002F990: `cell` is a map cell index, `mask` the neighbours (bit n) that are wanted. */
typedef struct MapNearReq {
    u32 cell;
    u32 mask;
} MapNearReq;

/* Request of func_8002FDEC: the 8x8 window of cells starting at (x, z). */
typedef struct MapGridReq {
    u32 pad0;
    s32 x;
    s32 z;
} MapGridReq;

/* Loads what the neighbours of a cell (the cell itself and four around it) need: ages all contexts, marks the
 * contexts those neighbours already use, and starts loading the missing ones. Returns 2 when the cell is empty
 * or there is nothing to do (the wanted bits that were found are kept in req->mask), 0 otherwise. */
// 0x8002F990
int func_8002F990(MapLoadSlot *slot)
{
    MapNearReq *req = (MapNearReq *)slot->req;
    u32 *cells = (u32 *)D_80010000;
    MapUnit *units[5];
    u32 cell = cells[(s16)req->cell];
    u32 used = 0;
    u32 want;
    int found = 0;
    s16 i, j;

    if (!(cell & 0x100000) && (cell & 0xF) == 0xF) {
        return 2;
    }
    for (i = 0; i < 6; i++) {
        D_80072428[i].f00++;
    }
    want = ((((cell >> 16) & 0xF) | 0x10) & req->mask) & 0xFF;
    for (i = 0; i < 5; i++) {
        u32 bit = 1u << i;
        u32 c;

        units[i] = NULL;
        c = cells[(s16)(req->cell + D_800234CC[i])];
        if ((want & bit) != bit || (c & 0xFFF0) == 0) {
            continue;
        }
        if (!(c & 0x100000)) {
            if ((c & 0xF) == 0xF) {
                continue;
            }
            units[i] = MAP_UNIT_OF_OBJ(c & 0xF);
            if (!(units[i]->flags & 2)) {
                continue;
            }
        }
        found = 1;
        used |= bit;
    }
    for (i = 0; i < 5; i++) {
        if (units[i] == NULL) {
            continue;
        }
        for (j = 0; j < 6; j++) {
            MapCtx *ctx = Map_FindMbxCtx(UNIT_KEY(units[i], j));

            if (ctx != NULL) {
                ctx->f00 = 2;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        if (units[i] != NULL) {
            map_bind_unit(units[i], 0x842);
        }
    }
    if (!found) {
        return 2;
    }
    req->mask = used & 0xFF;
    return 0;
}

/* Binds the units of an 8x8 window of cells (req->x, req->z) to their contexts the way func_8002F990 does for
 * one cell. Returns 2 when none of the cells in the window is still being set up, else 0. */
// 0x8002FDEC
int func_8002FDEC(MapLoadSlot *slot)
{
    MapGridReq *req = (MapGridReq *)slot->req;
    u32 *cells = (u32 *)D_80010000;
    int found = 0;
    s16 i;
    int x, z;

    for (i = 0; i < 6; i++) {
        D_80072428[i].f00++;
    }
    for (x = 0; x < 8; x++) {
        for (z = 0; z < 8; z++) {
            u32 c = cells[(s16)(x + req->x + ((z + req->z) << 7))];
            MapUnit *unit = NULL;

            if ((c & 0xFFF0) != 0) {
                if (c & 0x100000) {
                    found = 1;
                } else if ((c & 0xF) == 0xF) {
                    found = 1;
                } else {
                    unit = MAP_UNIT_OF_OBJ(c & 0xF);
                    if (unit->flags & 2) {
                        unit = NULL;
                        found = 1;
                    }
                }
            }
            if (unit != NULL) {
                map_bind_unit(unit, 0x8F1);
            }
        }
    }
    return (found ^ 1) << 1;
}

/* File slot callback: sets an object up from its loaded unit. State 3 or 5: builds the object (via
 * Map_MapAssetSetup), links cell, object and unit, and runs func_8002F574 unless flag 4 of D_8007C724 is set.
 * Returns 2 when done, 0 for any other state. */
// 0x800300B4
int Map_Setup(MapLoadSlot *slot)
{
    MapLoadReq *req = slot->req;
    MapObj *obj = MAP_OBJ(req->f2C);
    MapUnit *unit = &D_800722A8[req->f34];
    u32 *cells = (u32 *)D_80010000;

    D_80083FC8[0] = GetRCnt(0xF2000001);
    D_80083FC8[1] = 0;
    if (slot->state == 3) {
        slot->state = 5;
    } else if (slot->state != 5) {
        return 0;
    }
    Map_MapAssetSetup(unit, (u8 *)obj);
    unit->flags &= 0xFB;
    cells[req->f30] = (cells[req->f30] & ~0xF) | req->f2C;
    cells[req->f30] &= 0xFFEFFFFF;
    obj->f06 = 0;
    obj->f00 = 2;
    unit->f0A = 2;
    obj->f20C = (u32)&((u32 *)D_80072228)[cells[req->f30] >> 28];
    if (!(D_8007C724[0] & 4)) {
        func_8002F574(obj);
    }
    return 2;
}

/* Releases object `id`: resets it, takes it off the units that list it (a unit nobody uses any more becomes
 * free) and marks its cell as empty. `flag` = 0 leaves the units alone. */
// 0x8003027C
void func_8003027C(u32 id, u32 flag)
{
    MapObj *obj = MAP_OBJ(id & 0xFFFF);
    u32 *cells = (u32 *)D_80010000;
    u16 oldCell;
    u16 u, k;

    func_800508AC((u8 *)obj + 0x670);
    obj->f00 = 0x800;
    obj->f04 = 1;
    oldCell = obj->f02;
    obj->unit = NULL;
    obj->f06 = 0;
    obj->f08 = 0;
    obj->f02 = 0xFFF;
    if ((flag & 0xFFFF) != 0 && D_8007C75E[0] != 0) {
        for (u = 0; u < D_8007C75E[0]; u++) {
            MapUnit *unit = &D_800722A8[u];

            for (k = 0; k < 8; k++) {
                if (unit->objs[k] == (id & 0xFFFF)) {
                    unit->objs[k] = 0xF;
                    unit->users--;
                    if ((s8)unit->users <= 0) {
                        unit->id = 0;
                        unit->flags |= 1;
                    }
                }
            }
        }
    }
    cells[(s16)oldCell] = (cells[(s16)oldCell] | 0xF) & 0xFFEFFFFF;
}

/* If the cell holds an object, releases it. */
// 0x800303F8
/* cellArg is int: the original sign-extends the s16 itself (its callers may not) */
void func_800303F8(int cellArg, u32 flag)
{
    u32 *cells = (u32 *)D_80010000;
    s16 cell = cellArg;
    u32 obj = cells[cell] & 0xF;

    if (obj != 0xF) {
        func_8003027C(obj, flag & 0xFFFF);
    }
}

/* Finds an object to reuse: the first idle one that is not set up (f06 == 0) and has f04 set is returned
 * at once, else the one with the highest f00 (and it is released). 0xF when there is none. */
// 0x80030440
int func_80030440(void)
{
    int bestIdx = 0xF;
    s16 best = 0;
    u32 count = D_8007C75C[0];
    u32 idx;
    int i;

    if (count != 0) {
        i = 0;
        do {
            MapObj *obj = MAP_OBJ(i & 0xFF);

            if (obj->f06 == 0) {
                if (obj->f04 != 0) {
                    return i & 0xFF;
                }
                if (best < obj->f00) {
                    best = obj->f00;
                    bestIdx = i;
                }
            }
            i++;
        } while ((i & 0xFF) < count);
    }
    idx = bestIdx & 0xFF;
    if (idx != 0xF) {
        func_800303F8(MAP_OBJ(idx)->f02, 1);
    }
    return idx;
}

/* Frees map unit `idx`: releases the objects that use it and resets it. */
// 0x8003053C
void func_8003053C(u32 idx)
{
    MapUnit *unit = &D_800722A8[idx & 0xFF];
    s16 k;

    for (k = 0; k < 8; k++) {
        u32 o = unit->objs[k];

        if (o != 0xF) {
            MapObj *obj = MAP_OBJ(o);

            if (obj->f04 == 0) {
                func_800303F8(obj->f02, 0);
            }
            unit->objs[k] = 0xF;
        }
    }
    unit->f0A = 0x800;
    unit->users = 0;
    unit->id = 0;
    unit->flags = 1;
}

/* Finds a free map unit (flag 1) and returns it at once, else - with `flag` set - the loaded unit (not busy,
 * flags 2 and 4 clear) with the highest f0A, which is freed first. 0xF when there is none. */
// 0x80030638
int func_80030638(int unused, u32 flag)
{
    int best = 0xF;
    u32 bestVal = 0;
    u32 count = D_8007C75E[0];
    u32 idx;
    int i;

    flag &= 0xFFFF;
    if (count != 0) {
        i = 0;
        do {
            MapUnit *unit = &D_800722A8[i & 0xFF];
            u32 fl = unit->flags;

            if (fl & 1) {
                return i & 0xFF;
            }
            if (!(fl & 4) && !(fl & 2) && flag != 0 && bestVal < unit->f0A) {
                bestVal = unit->f0A;
                best = i;
            }
            i++;
        } while ((i & 0xFF) < count);
    }
    idx = best & 0xFF;
    if (idx != 0xF) {
        func_8003053C(idx);
    }
    return idx;
}

/* File slot callback that loads a map unit. States 3 and 5 find the unit's sub-file (named by the tile id
 * of the cell, two hex digits) and size it; 6 reads it from the CD into the unit's buffer; 7 runs the chunk
 * handlers and turns the slot into a Map_Setup slot. Returns 1 while busy; at the end 0, or 1 when
 * bit 0x400 of D_800D2A94 is set. */
// 0x80030718
int Map_Setup_2(MapLoadSlot *slot)
{
    MapLoadReq *req = slot->req;
    u32 objIdx = (u8)req->f30;
    u32 unitIdx = (u8)req->f34;
    int result = 1;
    MapUnit *unit;

    switch (slot->state) {
    case 3:
        slot->state = 5;
        /* fall through */
    case 5: {
        u32 cell = ((u32 *)D_80010000)[MAP_OBJ(objIdx)->f02];
        u32 tile = (cell & 0xFFF0) >> 4;

        D_80083FC8[0] = GetRCnt(0xF2000001);
        D_80083FC8[1] = 0;
        req->entry = &D_80061CB0[req->id];
        req->sub[0] = '0';
        req->sub[1] = '0';
        req->sub[2] = D_800234E4[(tile >> 4) & 0xF];
        req->sub[3] = D_800234E4[tile & 0xF];
        req->size = Mcd_GetSubFileSize((u32)req->entry, req->sub);
        if (req->size == 0) {
            MAP_FAIL(0xB5F);
        }
        slot->state = 6;
    }
        /* fall through */
    case 6:
        if (Asset_LoadFromCD_r() != 0) {
            return 1;
        }
        func_80043240();
        func_8004EF78(req->entry, D_800722A8[unitIdx].data, req->sub);
        slot->state = 7;
        return 1;
    case 7:
        D_80083FC8[0] = GetRCnt(0xF2000001);
        D_80083FC8[1] = 0;
        if (Asset_LoadFromCD_r() != 0) {
            return 1;
        }
        slot->state = 8;
        unit = &D_800722A8[unitIdx];
        IFF_Setup(unit->data, D_80062784, (u32)unit);
        unit->flags &= 0xFD;
        {
            u32 old = req->f2C;

            req->f2C = objIdx;
            req->f34 = unitIdx;
            req->f30 = old;
        }
        slot->state = 5;
        slot->callback = (u32)Map_Setup;
        slot->flags36 = (u8)slot->flags36 | 0x1600;
        if (!(D_800D2A94[0] & 0x400)) {
            result = 0;
        }
        return result;
    default:
        return 1;
    }
}

/* Releases all eight objects that are not being set up. */
// 0x80030A10
void func_80030A10(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        MapObj *obj = MAP_OBJ(i);

        if (obj->f04 == 0) {
            func_800303F8(obj->f02, 1);
        }
    }
}

/* Clears the object buffers, the unit buffers and the six contexts. */
// 0x80030AA4
void func_80030AA4(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        MAP_OBJ(i)->buffer = NULL;
    }
    for (i = 0; i < 5; i++) {
        D_800722A8[i].data = NULL;
    }
    for (i = 0; i < 6; i++) {
        MapCtx *ctx = &D_80072428[i];
        s16 k;

        ctx->f00 = 0x800;
        ctx->busy = 0;
        ctx->key = 0xFFFF;
        ctx->index = i;
        func_8004DB24((Rect *)((u8 *)ctx + 4));
        ctx->kind = 0;
        for (k = 0; k < 4; k++) {
            func_8004DB24((Rect *)&ctx->clut[k]);
        }
    }
    func_80031FF4();
    D_8006A0C0 = 1;
}

/* Level start: sets up the map cell array, loads the colour table and the buffers of the units and objects, and
 * prepares the files listed in D_8007C738. Fatal when something cannot be allocated or loaded. */
// 0x80030D3C
void CMAP_func(void)
{
    AssetEntry *entry;
    u8 *buffer;
    int size;
    u32 i;

    func_8002EDBC();
    entry = &D_80061CB0[D_8007C750[0]];
    if (Asset_Setup_2(entry, D_80010000, D_80069E64) != 0) {
        MAP_FAIL(0xCDB);
    }
    if (func_8002F0A8(0xFC) != NULL) {
        MAP_FAIL(0xCEB);
    }
    for (i = 0; i < 0x20; i++) {
        D_80072228[i * 4 + 0] = 0x80;
        D_80072228[i * 4 + 1] = 0x80;
        D_80072228[i * 4 + 2] = 0x80;
    }
    size = Mcd_GetSubFileSize((u32)entry, D_80069E6C);
    if (size > 0) {
        buffer = Memory_Alloc(size);
        if (buffer == NULL) {
            MAP_FAIL(0xCFF);
        }
        if (Asset_Setup_2(entry, buffer, D_80069E6C) != 0) {
            MAP_FAIL(0xD04);
        }
        Core_CopyTo(D_80072228, buffer, 0x80);
        Asset_Clean_Data(buffer);
    }
    if (D_8007C75E[0] != 0) {
        for (i = 0; i < D_8007C75E[0]; i++) {
            D_800722A8[i].data = Memory_Alloc(D_8007C754[0]);
            if (D_800722A8[i].data == NULL) {
                MAP_FAIL(0xD12);
            }
            Map_MapEntrySetup(&D_800722A8[i]);
        }
    }
    if (D_8007C75C[0] != 0) {
        for (i = 0; i < D_8007C75C[0]; i++) {
            MAP_OBJ(i)->buffer = Memory_Alloc(D_8007C758[0]);
            if (MAP_OBJ(i)->buffer == NULL) {
                MAP_FAIL(0xD1C);
            }
            Map_UnkSetup((u8 *)MAP_OBJ(i));
        }
    }
    for (i = 0; i < 6; i++) {
        if (D_8007C738[i] != 0xFFFF) {
            Mcd_SetupEntry(&D_80061CB0[D_8007C738[i]]);
        }
    }
}

/* Resets the six contexts, then gives a context to every texture record of kind 0xFF in D_8007C770: type 4 gets
 * four palette blocks and a 16 entry CLUT table per block (0x80 bytes), type 8 one block. Fatal when a record
 * cannot be placed or more than 0x10 contexts would be used. */
// 0x80031098
void func_80031098(void)
{
    u32 i;
    int used = 0;

    for (i = 0; i < 6; i++) {
        MapCtx *c = &D_80072428[i];

        c->f00 = 0x800;
        c->busy = 0;
        c->count = 0;
        c->key = 0xFFFF;
        c->index = i;
        c->kind = 0;
        c->table = NULL;
    }
    for (i = 0; i < 0x10; i++) {
        u16 *rec = &D_8007C770[i * 4];

        if (rec[3] != 0xFF) {
            continue;
        }
        if (rec[2] == 4) {
            MapCtx *ctx = &D_80072428[used];
            u16 *table;
            s16 k, off;

            if ((func_8004E494((u8 *)ctx + 4, (s16)rec[0], (s16)rec[1]) & 0xFFFF) == 0) {
                MAP_FAIL(0xD81);
            }
            ctx->kind = 4;
            ctx->table = Memory_Alloc(0x80);
            if (ctx->table == NULL) {
                MAP_FAIL(0xD89);
            }
            table = ctx->table;
            for (k = 0; k < 4; k++) {
                if ((func_8004E678(&ctx->clut[k]) & 0xFFFF) == 0) {
                    MAP_FAIL(0xD92);
                }
                for (off = 0; off < 0x100; off += 0x10) {
                    *table++ = GetClut((s16)ctx->clut[k].x + off, (s16)ctx->clut[k].y);
                }
            }
        } else if (rec[2] == 8) {
            MapCtx *ctx = &D_80072428[used];

            if ((func_8004E43C((u8 *)ctx + 4, (s16)rec[0], (s16)rec[1]) & 0xFFFF) == 0) {
                MAP_FAIL(0xD68);
            }
            ctx->kind = 8;
            if ((func_8004E678(&ctx->clut[0]) & 0xFFFF) == 0) {
                MAP_FAIL(0xD6F);
            }
            ctx->table = NULL;
        }
        used++;
        if (used >= 0x11) {
            MAP_FAIL(0xDAA);
        }
    }
}

/* Level end: frees the unit and object buffers, the contexts' palette tables and (unless `level` is 0xFF) the
 * map files' entries, then clears the cell array. 0xFE stands for the current level. */
// 0x8003141C
void func_8003141C(u32 level)
{
    s16 i;
    u16 k;

    if ((level & 0xFFFF) == 0xFE) {
        level = D_800D28C7[0];
    }
    for (i = 0; i < 5; i++) {
        if (D_800722A8[i].data != NULL) {
            Asset_Clean_Data(D_800722A8[i].data);
        }
        D_800722A8[i].data = NULL;
    }
    for (i = 0; i < 8; i++) {
        func_800508AC((u8 *)MAP_OBJ(i) + 0x670);
        if (MAP_OBJ(i)->buffer != NULL) {
            Asset_Clean_Data(MAP_OBJ(i)->buffer);
            MAP_OBJ(i)->buffer = NULL;
        }
    }
    if ((level & 0xFFFF) != 0xFF) {
        for (i = 0; i < 6; i++) {
            MapCtx *ctx = &D_80072428[i];

            func_8004E60C((u8 *)ctx + 4);
            func_8004E59C(&ctx->clut[0]);
            func_8004E59C(&ctx->clut[1]);
            func_8004E59C(&ctx->clut[2]);
            func_8004E59C(&ctx->clut[3]);
            if (ctx->table != NULL) {
                Asset_Clean_Data(ctx->table);
                ctx->table = NULL;
            }
        }
        if (D_8007C734[0] != 0xFFFF) {
            Asset_Setup(&D_80061CB0[D_8007C734[0]]);
        }
        if (D_8007C750[0] != 0xFFFF) {
            Asset_Setup(&D_80061CB0[D_8007C750[0]]);
        }
        for (k = 0; k < 6; k++) {
            if (D_8007C738[k] != 0xFFFF) {
                Asset_Setup(&D_80061CB0[D_8007C738[k]]);
            }
        }
    }
    func_8002EDBC();
}

/* Per frame: with flag 1 of D_8007C724 releases the map file slots (func_8002F190), with flag 4 runs func_8002F574 on
 * every object that is not being set up. */
// 0x800316B8
void func_800316B8(void)
{
    u16 i;

    if (D_8007C724[0] & 1) {
        func_8002F190();
    }
    if ((D_8007C724[0] & 4) && D_8007C75C[0] != 0) {
        i = 0;
        do {
            MapObj *obj = MAP_OBJ(i);

            if (obj->f04 == 0) {
                func_8002F574(obj);
            }
            i++;
        } while (i < D_8007C75C[0]);
    }
}

/* Starts putting the map block of a cell into an object. Only for a cell that has a tile (bits 4..15), no
 * object (low nibble 0xF) and is not marked yet (bit 20). Takes a free object (func_80030440, fatal when
 * none), then either reuses the unit that already holds the tile (a Map_Setup slot) or takes a free unit,
 * waiting for one (a Map_Setup_2 slot starts its load), links object, unit and cell, and marks the cell.
 * Returns the file slot, NULL when there was nothing to do. */
// 0x8003178C
/* cellArg is int: the original sign-extends the s16 itself */
FileSlot *func_8003178C(int cellArg)
{
    u32 *cells = (u32 *)D_80010000;
    s16 cellIdx = cellArg;
    u32 cell = cells[cellIdx];
    u32 tile = (cell & 0xFFF0) >> 4;
    MapLoadSlot *slot;
    MapLoadReq *req;
    MapUnit *unit;
    int obj, unitIdx;
    int isNew = 1;
    s16 i;

    if (tile == 0 || (cell & 0xF) != 0xF || (cell & 0x100000) != 0) {
        return NULL;
    }
    obj = (s8)func_80030440();
    if (obj == 0xF) {
        MAP_FAIL(0xE79);
    }
    unitIdx = 0xF;
    for (i = 0; i < D_8007C75E[0]; i++) {
        if (D_800722A8[i].id == (s16)tile) {
            isNew = 0;
            unitIdx = i;
            break;
        }
    }
    if (isNew) {
        int waited = 0;

        for (;;) {
            unitIdx = (s8)func_80030638(cellIdx, 1);
            if (unitIdx != 0xF) {
                break;
            }
            if (waited == 0) {
                func_8002CDB8(0xFF, 0x3E8);
                func_8002CEAC(1);
            }
            VSync(0);
            func_800509EC(D_800D2AB0[0]);
            waited++;
        }
        if (waited > 0) {
            func_8002CE7C(0xFF);
        }
        slot = (MapLoadSlot *)func_80050364((FileCb)Map_Setup_2, 0x38);
        if (slot == NULL) {
            MAP_FAIL(0xED2);
        }
        slot->flags36 = (u8)slot->flags36 | 0x1400;
        req = slot->req;
        req->f2C = cellIdx;
        req->f30 = obj;
        req->f34 = unitIdx;
        D_800722A8[unitIdx].id = tile;
        req->id = (s16)D_8007C738[D_800234D8[tile >> 8]];
        D_800722A8[unitIdx].flags |= 2;
    } else {
        slot = (MapLoadSlot *)func_80050364((FileCb)Map_Setup, 0x38);
        if (slot == NULL) {
            MAP_FAIL(0xEF4);
        }
        slot->flags36 = (u8)slot->flags36 | 0x1600;
        req = slot->req;
        req->f2C = obj;
        req->f30 = cellIdx;
        req->f34 = unitIdx;
    }
    unit = &D_800722A8[unitIdx];
    MAP_OBJ(obj)->f00 = 0;
    MAP_OBJ(obj)->f04 = 0;
    MAP_OBJ(obj)->f06 = 1;
    MAP_OBJ(obj)->f02 = cellIdx;
    MAP_OBJ(obj)->unit = unit;
    unit->f0A = 0;
    unit->flags = (unit->flags | 4) & 0xFE;
    unit->users++;
    for (i = 0; i < 8; i++) {
        if (unit->objs[i] == 0xF) {
            unit->objs[i] = obj;
            break;
        }
    }
    cells[cellIdx] |= 0x100000;
    return (FileSlot *)slot;
}
