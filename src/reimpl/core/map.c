/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const -fschedule-insns -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8002E978-0x80033758: hypothetical source file core/map.c (likely; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/map.h"
#include "core/asset.h"
#include "core/cdaudio.h"
#include "core/fileiocd.h"
#include "core/font.h"
#include "core/ifffile.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/models.h"
#include "core/prims.h"
#include "core/screenfx.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/vram.h"
#include "mocap/mocap.h"
#include "core/debug.h"

/* Verified: all functions pass tools/difftest.py (-n 1500, under 10% aborted runs) and a mutation check (a changed
 * constant or operator makes the test fail). The setups are in tools/difftest_setups.py (_map_world and friends).
 * What to keep in mind when changing this file:
 *  - ReleaseCellObject and StartCellLoad take `int` and cast to s16 inside: the original sign-extends the halfword
 *    itself, and its callers do not always pass an extended value. With an `s16` parameter GCC drops the extension.
 *  - The fatal paths (AddDebugMessage + HaltProgram, stubs in the tests) report their line numbers
 *    (MAP_FAIL); the trace compares them, so a changed line number fails the test.
 *  - Callbacks are passed as addresses (FileIoHandler arguments, AllocFileSlot's first argument, slot->callback)
 *    and compared by the function they name.
 *  - OverlayLoadArea is the cell array (u32 per cell). The tests keep the cell indices negative so that the array lies
 *    in the unused low RAM and not on the code that is being compared.
 *  - StopXaForLevelKind takes no arguments: the original builds a 4 character name on its stack right before the call,
 *    which is dead code and is not reproduced. RunMapSetupHooks forwards its argument to 8 overlay functions.
 *
 * TODO(integrate): this file was written without touching other files. Remove this block when done.
 *  - include/game.h: move the declarations from the "local to core_map.c" section below into game.h
 *    (section "source/core/map.c") and delete them here. OpenMcdEntry is defined in core_mcdfile.c but not
 *    declared in game.h; FileIoHandler (core_fileio.c) neither.
 *    MapSourceName is the rodata string "source/core/map.c" (name stays as it is).
 */
/* ---- local to core_map.c (move to game.h, see above) ---- */
#define MAP_FAIL(line) CORE_FAIL(MapSourceName, line)

GVAR(char, MapSourceName, []);        /* "source/core/map.c" */

/* MapEntry, MapClutDst, MapCtx, MapUnit, MapObj and MAP_OBJ are in game.h (section "map objects and units"). */
/* The `arg` of the map chunk handlers. */
typedef struct MapArg {
    u8 pad0[4];
    const u8 *data;              /* 0x04: set by MapChunkHandler */
    u8 pad8[0x10];
    Rect *rect;                  /* 0x18: video memory rectangle (MTPChunkHandler) */
    MapClutDst *clutDst;         /* 0x1C */
    MapCtx *ctx;                 /* 0x20 */
} MapArg;

GVAR(u32, MapBufferSize, []);         /* [0]: size of the map buffer (outside gp range) */

GVAR(AssetEntry, LevelDataFile, []);  /* level data file; its `buffer` word is at 0x80061D6C */

GVAR(IffChunkDef, LevelDataChunkHandlers, []); /* chunk handlers of the level data file */

GVAR(u8, LevelModelGeneration, []);

void CopyBytes(void *dst, const void *src, u32 size);

/* Tail of the FileSlot request used by the map loaders (FileRequest only describes the first 0x20 bytes). */
typedef struct MapFileReq {
    u8 pad0[0x30];
    s32 f30;                     /* 0x30: bit number to mark as used in MarkedBitSet, 0 = none */
    u32 f34;                     /* 0x34: map id (0..5), read as a halfword */
} MapFileReq;

GVAR(u8 *, LevelDataBase);           /* buffer of the map file (0x11980 bytes), NULL = not allocated */

GVAR(u8, LoadedMapId);            /* id of the map that is loaded */

GVAR(s16, MarkedBitIndex);           /* bit number set in MarkedBitSet for it, -1 = none */

GVAR(s16, MarkedModelGeneration);           /* result of NextModelGeneration when it was loaded, -1 = none */

GVAR(u32, MarkedBitSet, []);         /* bit set, 32 per word (outside gp range) */

/* Slot of the map load callbacks (a FileSlot with the state word at 0x32 and the request at 0x38). */
typedef struct MapLoadReq {
    s16 id;                      /* 0x00: index into AssetTable */
    u8 pad2[2];
    AssetEntry *entry;           /* 0x04 */
    u8 sub[4];                   /* 0x08: sub-file name, 4 characters */
    u8 padC[4];
    union {
        s32 size;                /* 0x10: from GetSubFileSize */
        MapObj *obj;             /* 0x10: HandleSetTableByteMessage: the object whose table is set */
    };
    u8 pad14[4];
    Rect *ctxRect;               /* 0x18: &ctx->rect */
    MapClutDst *clutDst;         /* 0x1C: ctx + 0x28 (the MapArg fields, the request is the handlers' `arg`) */
    MapCtx *ctx;                 /* 0x20 */
    u8 pad24[8];
    u32 f2C;                     /* 0x2C: textures load: two hex digits (nibbles) naming the sub-file;
                                  *       LoadMapTask: object index; LoadMapObjectTask: map cell index */
    u32 f30;                     /* 0x30: ctx index / cell index / object index, see the users */
    u32 f34;                     /* 0x34: 0xFE / unit index */
} MapLoadReq;

typedef struct MapLoadSlot {
    u8 pad0[8];
    u32 callback;                /* 0x08: the function called every frame (LoadMapObjectTask replaces itself) */
    u8 padC[0x26];
    u16 state;                   /* 0x32: 3 = start, 6 = read, 5 = wait, 7 = finish */
    u8 pad34[2];
    u16 flags36;                 /* 0x36: low byte kept, high byte = priority class (0x14..0x16) */
    MapLoadReq *req;             /* 0x38 */
} MapLoadSlot;

GVAR(u32, MapDataBufferSize, []);         /* [0]: size of the map data buffer */

GVAR(u8, HexDigits, []);          /* hex digit table */

GVAR(IffChunkDef, MapChunkHandlers, []); /* chunk handlers of a map file */


GVAR(u32, MapFlags, []);         /* [0]: map flags (bit 0 = clear, bit 2 = objects need setup, 0x400 = keep going) */

GVAR(u16, WorldObjectCount, []);         /* [0]: number of map objects in use */

GVAR(u16, MapUnitsInUse, []);         /* [0]: number of map units in use */

GVAR(u32, MapDataFileId, []);         /* [0]: file id (0xFFFF = none) of the map data file */

GVAR(u32, MapTextureFileIds, []);         /* [6]: file ids (0xFFFF = none) of the map texture files */

GVAR(u32, MapUpdateQueue, []);         /* [0]: queue handed to the file slot functions */

GVAR(u16, NeighbourCellOffsets, []);         /* [5]: cell index offsets of the neighbours that LoadCellNeighbourContexts looks at */

GVAR(u8, TileGroupToTextureIndex, []);          /* tile group -> index into MapTextureFileIds */

GVAR(u8, MapColourTable, []);          /* 32 colours of 4 bytes */

GVAR(u8, MapSubFileNameA, []); GVAR(u8, MapSubFileNameB, []); /* sub-file names of the map files */

GVAR(IffChunkDef, MapUnitChunkHandlers, []); /* chunk handlers of a map unit file */

GVAR(u16, TextureRecords16, []);         /* 16 records of 4 halfwords (x, y, type, kind), see textures */

void ShowMessageFor(int a, int b);

void DrawMessageBox(int a);

void ClearMessage(int a);

void ClearSlotList(void *a);

void AppendSlot(u32 queue, void *slot);

void ClearPlayerStartPoint(void);

int LoadCellNeighbourContexts(MapLoadSlot *slot);

FileSlot *FileIoHandler(int id, const u8 *sub, u32 buffer, u32 arg14, u32 arg1c);

void SetModelPool(void *a, int b);

void ClearActorRecords(int a, int b);

void InitListCursor(void *a);

void StartPieceScripts(void *a);

void InitWorldAfterLoad(void *a);

void CreatePlatforms(void *a);

void ResetActorRecordState(void *a);

void SpawnPiecePickups(void *a);

void UpdatePieceLights(void *a);

void StartPieceAnimationLoops(void *a);

void JoinBorderNodes(void *a);

int MapFileLoadedCallback(FileSlot *slot);

int MapFileFoundCallback(FileSlot *slot);

/* ---- end of local declarations ---- */
#define MAP_TYPE_4 '4'          /* chunk id "MBX4"/"MCL4": the variant with a remap table / several palette blocks */

/* The six contexts of a unit are looked up by the keys in its header: contexts that exist are marked in use (2),
 * the missing ones are taken from the free ones, set up and loaded by a LoadMapTexturesTask file slot. */
#define UNIT_KEY(unit, j) (((const MapHeader *)P32_GET((unit)->base))->ctx[j].key)

/* Request of LoadCellNeighbourContexts: `cell` is a map cell index, `mask` the neighbours (bit n) that are wanted. */
typedef struct MapNearReq {
    u32 cell;
    u32 mask;
} MapNearReq;

/* Request of BindUnitWindowContexts: the 8x8 window of cells starting at (x, z). */
typedef struct MapGridReq {
    u32 f00;                     /* 0x00: not read by the callback */
    s32 x;
    s32 z;
} MapGridReq;

/* ---- globals local to this file (scalars outside the gp range are declared as arrays, see game.h) ---- */
GVAR(u16, CurrentLevelId);           /* a counter/state, 0xFF is never stored */

GVAR(u32, StartPosX, []); GVAR(u32, StartPosZ, []); /* outside gp range: array form, use [0] */

GVAR(u16, SavedStartRot, []);









GVAR(u32, DefaultStartX, []); GVAR(u32, DefaultStartZ, []); /* default start position */

GVAR(u16, DefaultStartRot, []);

GVAR(char, CellDebugFormat, []);        /* debug format string */

#define SQ() ((SlotQueue *)(uptr)(u32)MapUpdateQueue[0])

extern void BuildMinimapBuffer(void);    /* callback in OVL2 (the minimap buffer builder) */

int ApproxDistance2D(int dx, int dz);

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

u16 GetMissionTableByte(void);                                      /* overlay function, TODO: name */

GVAR(u8, MissionProgress, []);

GVAR(char, FallbackStartCellX, []); GVAR(char, FallbackStartCellZ, []);

GVAR(u32, MinimapGroupColours, []);

/* forward declarations: the functions are in address order */
int LoadMapTexturesTask(MapLoadSlot *slot);

MapCtx *FindMbxContext(u32 key);

MapCtx *PickFreeMapContext(u32 flags);

static inline __attribute__((always_inline)) void map_bind_unit(MapUnit *unit, int line)
{
    s16 j;

    for (j = 0; j < 6; j++) {
        u32 key = UNIT_KEY(unit, j);
        MapCtx *ctx;

        if (key == 0xFFFF) {
            P32_SET(unit->ctx[j], NULL);
            continue;
        }
        ctx = FindMbxContext(key);
        if (ctx == NULL) {
            ctx = PickFreeMapContext(key);
            if (ctx != NULL) {
                MapLoadSlot *ls;
                MapLoadReq *req;

                ctx->priority = 0;
                ctx->count = 0;
                ctx->busy = 1;
                ctx->key = key;
                ls = (MapLoadSlot *)AllocFileSlot((FileCb)LoadMapTexturesTask, 0x38);
                if (ls == NULL) {
                    MAP_FAIL(line);
                }
                ls->flags36 = (u8)ls->flags36 | 0x1500;
                req = ls->req;
                req->f2C = key & 0x7FFF;
                req->f34 = 0xFE;
                req->ctxRect = &ctx->pic.rect;
                req->clutDst = &ctx->clut[0];
                (req->ctx = ctx);
                req->f30 = ctx->index;
                req->id = (s16)MapDataFileId[0];
                AppendSlot(MapUpdateQueue[0], ls);
            }
        }
        P32_SET(unit->ctx[j], ctx);
    }
}

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

// 0x8002E978
int NullChunkHandler(void)
{
    return 0;
}

/* Chunk handler: uploads the data to the video memory rectangle stored at arg + 0x18. */
// 0x8002E980
int MTPChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    LoadImage(((MapArg *)(uptr)(u32)arg)->rect, (void *)data);
    return 0;
}

/* Chunk MBX: a list of 16 byte records (up to 0x1180 bytes) copied into the context; every record gets the
 * two halfwords a and b filled in (for type '4' `a` is looked up in the context's remap table). */
// 0x8002E9A8
int MBXChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    MapCtx *ctx;
    s16 i;

    if (size > 0x1180) {
        MAP_FAIL(0x33F);
    }
    ctx = ((MapArg *)(uptr)(u32)arg)->ctx;
    ctx->count = size >> 4;
    CopyBytes(ctx->entries, data, size);
    if (id[3] == MAP_TYPE_4) {
        for (i = 0; i < ctx->count; i++) {
            MapEntry *e = &ctx->entries[i];

            e->a = P32_GET(ctx->table)[e->a];
            e->b = ctx->pic.tpage[0];
        }
    } else {
        for (i = 0; i < ctx->count; i++) {
            MapEntry *e = &ctx->entries[i];

            e->b = ctx->pic.tpage[0];
            e->a = ctx->clut[0].clut;
        }
    }
    return 0;
}

/* Chunk MCL: palettes (16 bit colours) of the map. The colours are converted in place (bit 15 set, 0 becomes
 * 0x421 or stays transparent), then uploaded to video memory. Without '4' a single block of up to two
 * palettes goes to arg->clutDst; with '4' up to four blocks of 16 palettes go to ctx->clut[k]. */
// 0x8002EB00
int MCLChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    MapArg *a = (MapArg *)(uptr)(u32)arg;
    MapCtx *ctx = a->ctx;
    int count = ReadLittleEndianU32((void *)data);     /* number of palettes */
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
            ScaleColour(p);
        }
        rect.x = a->clutDst->cellX;
        rect.y = a->clutDst->cellY;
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
            ScaleColour(p);
        }
        rect.x = dst->cellX;
        rect.y = dst->cellY;
        rect.w = bytes >> 1;
        LoadImage(&rect, src);
        DrawSync(0);
        src = (u16 *)((u8 *)src + bytes);
    }
    return 0;
}

/* Generic map chunk handler: remembers the data pointer and checks that the chunk fits the map buffer. */
// 0x8002ED50
int MapChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    (((MapArg *)(uptr)(u32)arg)->data = data);
    if (MapBufferSize[0] < size + 8) {
        MAP_FAIL(0x457);
    }
    return 0;
}

/* Fills the first 64 KB of the overlay load area with the word 0xF. */
// 0x8002EDBC
void FillOverlayArea(void)
{
    u32 *p = (u32 *)OverlayLoadArea;
    u32 *end = p + 0x4000;

    do {
        *p = 0xF;
        p++;
    } while (p != end);
}

/* Callback of the map file load: marks the bit the request carries as used, sets up the file's chunks and
 * clears the actors. Does nothing when the request's map id is out of range. */
// 0x8002EDE8
int MapFileLoadedCallback(FileSlot *slot)
{
    MapFileReq *req = (MapFileReq *)P32_GET(slot->request);

    if ((u16)req->f34 < 6) {
        s32 bit = req->f30;

        if (bit != 0) {
            s16 idx = bit;

            MarkedBitIndex = idx;
            MarkedBitSet[idx / 32] |= 1 << (bit & 0x1F);
        }
        MarkedModelGeneration = NextModelGeneration();
        SetModelPool(LevelDataBase + 0x9000, 0x800);
        ParseIffFile(LevelDataBase, (const IffChunkDef *)LevelIffHandlers2, 0);
        ParseIffFile(LevelDataBase, (const IffChunkDef *)LevelIffHandlers, 0);
        EmptyActorsFunc();
        SetModelPool(NULL, 0);
    }
    return 2;
}

/* Switches the loaded map to `id`: releases what the previous one held (its bit, its model set) and prepares
 * the buffer. Ids 0..5 are maps (returns 0, they are loaded afterwards), 0xFC allocates the map buffer, 0xFD
 * frees it, everything else just records the id. Returns 1 when `id` is already current. */
// 0x8002EED4
int SwitchMap(u32 id)
{
    int result = 1;

    id &= 0xFFFF;
    if (LoadedMapId == id) {
        return 1;
    }
    if (MarkedBitIndex != -1) {
        s16 bit = MarkedBitIndex;

        MarkedBitSet[bit / 32] &= ~(1 << (bit & 0x1F));
    }
    if (MarkedModelGeneration != -1) {
        ReleaseModelsFromGeneration((u16)MarkedModelGeneration);
        ClearActorRecords(0x70, 0x10);
        EmptyActorsFunc();
    }
    if (id == 0xFC) {
        if (LevelDataBase == NULL) {
            LevelDataBase = AllocMemory(0x11980);
            if (LevelDataBase == NULL) {
                MAP_FAIL(0x530);
            }
        }
    } else if (id == 0xFD) {
        if (LevelDataBase != NULL) {
            FreeMemory(LevelDataBase);
            LevelDataBase = NULL;
        }
    } else if (id < 6) {
        result = 0;
    }
    LoadedMapId = id;
    MarkedBitIndex = -1;
    MarkedModelGeneration = -1;
    return result;
}

/* Callback after a map file was found: returns 2 when switching to the request's map needs a load, else 0. */
// 0x8002F074
int MapFileFoundCallback(FileSlot *slot)
{
    return (u16)SwitchMap((u16)((MapFileReq *)P32_GET(slot->request))->f34) != 0 ? 2 : 0;
}

/* Starts loading map `id` (0..5) from the file "NME<id>"; ids 0xFC and above are only passed to
 * SwitchMap (0xFE does nothing). Returns the file slot of the load, NULL when none was started. */
// 0x8002F0A8
FileSlot *StartMapLoad(u32 arg)
{
    u32 id = arg & 0xFFFF;
    FileSlot *slot = NULL;
    u8 *buffer = LevelDataBase;

    if (id < 0xFE) {
        if (id < 0xFC && id < 6) {
            u8 name[4];

            name[0] = 'N';
            name[1] = 'M';
            name[2] = 'E';
            name[3] = arg + '0';
            slot = FileIoHandler((s16)TextureFileId[0], name, (u32)(uptr)buffer, (u32)(uptr)MapFileLoadedCallback, (u32)(uptr)MapFileFoundCallback);
            if (slot != NULL) {
                ((MapFileReq *)P32_GET(slot->request))->f34 = id;
            }
            return slot;
        }
    } else if (id == 0xFE) {
        return NULL;
    }
    SwitchMap(id);
    return NULL;
}

// 0x8002F170
FileSlot *StartDefaultMapLoad(void)
{
    return StartMapLoad(0xFF);
}

// 0x8002F190
FileSlot *StartExtraMapLoad(void)
{
    return StartMapLoad(0xFD);
}

/* Resets the first fields of a map object (scale 0x800, 0xFFF, 1, ...) and clears the table pointer at 0x228. */
// 0x8002F1B0
void ResetMapObject(MapObj *obj)
{
    obj->priority = 0x800;
    obj->cell = 0xFFF;
    (obj->free = 1);
    obj->loading = 0;
    obj->visible = 0;
    P32_SET(obj->unit, 0);
    InitListCursor((u8 *)&obj->slots);
}

/* Resets a map unit: no data, free, default priority 0x800, no objects (0xF), no contexts. */
// 0x8002F1F4
void InitMapUnit(MapUnit *unit)
{
    s16 i;

    unit->priority = 0x800;
    unit->users = 0;
    unit->id = 0;
    P32_SET(unit->base, NULL);
    unit->flags = 1;
    for (i = 0; i < 8; i++) {
        unit->objs[i] = 0xF;
    }
    for (i = 0; i < 6; i++) {
        P32_SET(unit->ctx[i], NULL);
        P32_SET(unit->ctx2[i], NULL);
    }
}

/* Fills a map object from the header at `a->base`: halfword parameters, pointers into the block (offsets are
 * relative to the block), the copy of the block's data part, the table of `OBJ16(0x216)` records at 0x25C and
 * the two byte arrays (8 zeros at 0x680, 0x20 times 0x40 at 0x688). */
// 0x8002F27C
void ParseMapHeader(MapUnit *a, MapObj *obj)
{
    const MapHeader *hdr = (const MapHeader *)P32_GET(a->base);
    const u8 *base = P32_GET(a->base);
    const u8 *p;
    s16 i;

    obj->width = hdr->width;
    obj->height = hdr->height;
    obj->nodeCount = hdr->nodeCount;
    obj->lightCount = hdr->lightCount;
    obj->enemyCount = hdr->enemyCount;
    obj->animCount = hdr->animCount;
    obj->classCount = hdr->classCount;
    obj->listCount = hdr->recCount;
    obj->colQuadCount = hdr->colQuadCount;
    P32_SET(obj->vertices, (s16 *)(base + hdr->offVertices));
    P32_SET(obj->heights, (s16 *)(base + hdr->offHeights));
    P32_SET(obj->models, (u8 *)(base + hdr->offModels));
    P32_SET(obj->table, (struct TileRec *)(base + hdr->offTable));
    P32_SET(obj->cellWords, (u32 *)(base + hdr->offCellWords));
    P32_SET(obj->nodes, (struct PathNode *)(base + hdr->offNodes));
    P32_SET(obj->views, (struct CameraViewTable *)(base + hdr->offViews));
    if (MapDataBufferSize[0] < hdr->dataSize) {
        MAP_FAIL(0x656);
    }
    CopyBytes(P32_GET(obj->buffer), base + hdr->dataOffset, hdr->dataSize);
    P32_SET(obj->enemies, (struct EnemyRec *)(P32_GET(obj->buffer) + hdr->offEnemies));
    P32_SET(obj->pickups, (struct PickupEnt *)(P32_GET(obj->buffer) + hdr->offPickups));
    P32_SET(obj->actors, (struct FsmParams *)(P32_GET(obj->buffer) + hdr->offActors));
    P32_SET(obj->plats, (struct PlatEnt *)(P32_GET(obj->buffer) + hdr->offPlats));
    P32_SET(obj->triggers, (struct MapTrigger *)(P32_GET(obj->buffer) + hdr->offTriggers));
    P32_SET(obj->lights, (struct MapLight *)(P32_GET(obj->buffer) + hdr->offLights));
    P32_SET(obj->anims, P32_GET(obj->buffer) + hdr->off660);
    P32_SET(obj->colQuads, P32_GET(obj->buffer) + hdr->off668);
    p = P32_GET(obj->buffer) + hdr->offRecs;
    P32_SET(obj->recs[0], NULL);
    for (i = 0; i < obj->listCount; i++) {
        P32_SET(obj->recs[i], (const u16 *)p);
        p += *(const u16 *)p * 4 + 4;
    }
    obj->width256 = obj->width << 8;
    obj->height256 = obj->height << 8;
    for (i = 0; i < 8; i++) {
        obj->tableBytes[i] = 0;
    }
    for (i = 0; i < 0x20; i++) {
        obj->kindOverride[i] = 0x40;
    }
}

/* Runs the per-map setup of eight overlay modules in a fixed order. */
// 0x8002F574
void RunMapSetupHooks(void *map)
{
    StartPieceScripts(map);
    InitWorldAfterLoad(map);
    CreatePlatforms(map);
    ResetActorRecordState(map);
    SpawnPiecePickups(map);
    UpdatePieceLights(map);
    StartPieceAnimationLoops(map);
    JoinBorderNodes(map);
}

/* Load callback of the map textures file, a state machine on slot->state: 3 finds the sub-file (named by the
 * two nibbles of req->f2C) and sizes it, 6 waits for the CD and starts the read into the map buffer, 5 waits
 * for the read, 7 runs the chunk handlers of the file and frees the context. Returns 1 while waiting, 2 when
 * done. */
// 0x8002F5D4
int LoadMapTexturesTask(MapLoadSlot *slot)
{
    MapLoadReq *req = slot->req;
    MapCtx *ctx = req->ctx;

    switch (slot->state) {
    case 3:
        (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
        RootCounterSamples[PROF_LOAD].total = 0;
        MapFileFoundCallback((FileSlot *)slot);
        (req->entry = &AssetTable[req->id]);
        req->sub[0] = '0';
        req->sub[1] = '0';
        req->sub[2] = HexDigits[(req->f2C >> 4) & 0xF];
        req->sub[3] = HexDigits[req->f2C & 0xF];
        req->size = GetSubFileSize((u32)(uptr)req->entry, req->sub);
        if (req->size <= 0) {
            MAP_FAIL(0x6EA);
        }
        slot->state = 6;
        /* fall through */
    case 6:
        if (LoadAssetFromCd() != 0) {
            return 1;
        }
        StopXaForLevelKind();
        LoadWholeSubFile(req->entry, LevelDataBase, req->sub);
        slot->state = 5;
        return 1;
    case 5:
        if (LoadAssetFromCd() == 0) {
            slot->state = 7;
        }
        return 1;
    case 7:
        (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
        RootCounterSamples[PROF_LOAD].total = 0;
        ParseIffFile(LevelDataBase, MapChunkHandlers, (u32)(uptr)req);
        ctx->busy = 0;
        ctx->priority = 2;
        DrawSync(0);
        return 2;
    default:
        return 1;
    }
}

/* Finds the map context whose key is `key` (0xFFFF = none), NULL when there is none. */
// 0x8002F7F4
MapCtx *FindMbxContext(u32 key)
{
    s16 i;

    key &= 0xFFFF;
    if (key == 0xFFFF) {
        return NULL;
    }
    for (i = 0; i < 6; i++) {
        if (MapContexts[i].key == key) {
            return &MapContexts[i];
        }
    }
    return NULL;
}

/* Picks a free context (not busy) of kind 4 when bit 15 of `flags` is set, else of kind 8; of those, the one
 * with the highest f00. NULL when there is none. */
// 0x8002F86C
MapCtx *PickFreeMapContext(u32 flags)
{
    s16 best = 0;
    int bestIdx = -1;
    s16 i;
    u16 want = (flags & 0x8000) ? 4 : 8;

    for (i = 0; i < 6; i++) {
        MapCtx *c = &MapContexts[i];

        if (c->busy != 0) {
            continue;
        }
        if (c->kind != want) {
            continue;
        }
        if (best < (int)c->priority) {
            best = c->priority;
            bestIdx = i;
        }
    }
    if ((s16)bestIdx == -1) {
        return NULL;
    }
    return &MapContexts[(s16)bestIdx];
}

/* Loads what the neighbours of a cell (the cell itself and four around it) need: ages all contexts, marks the
 * contexts those neighbours already use, and starts loading the missing ones. Returns 2 when the cell is empty
 * or there is nothing to do (the wanted bits that were found are kept in req->mask), 0 otherwise. */
// 0x8002F990
int LoadCellNeighbourContexts(MapLoadSlot *slot)
{
    MapNearReq *req = (MapNearReq *)slot->req;
    u32 *cells = (u32 *)OverlayLoadArea;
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
        MapContexts[i].priority++;
    }
    want = ((((cell >> 16) & 0xF) | 0x10) & req->mask) & 0xFF;
    for (i = 0; i < 5; i++) {
        u32 bit = 1u << i;
        u32 c;

        units[i] = NULL;
        c = cells[(s16)(req->cell + NeighbourCellOffsets[i])];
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
            MapCtx *ctx = FindMbxContext(UNIT_KEY(units[i], j));

            if (ctx != NULL) {
                ctx->priority = 2;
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

/* Binds the units of an 8x8 window of cells (req->x, req->z) to their contexts the way LoadCellNeighbourContexts does for
 * one cell. Returns 2 when none of the cells in the window is still being set up, else 0. */
// 0x8002FDEC
int BindUnitWindowContexts(MapLoadSlot *slot)
{
    MapGridReq *req = (MapGridReq *)slot->req;
    u32 *cells = (u32 *)OverlayLoadArea;
    int found = 0;
    s16 i;
    int x, z;

    for (i = 0; i < 6; i++) {
        MapContexts[i].priority++;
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
 * ParseMapHeader), links cell, object and unit, and runs RunMapSetupHooks unless flag 4 of MapFlags is set.
 * Returns 2 when done, 0 for any other state. */
// 0x800300B4
int LoadMapTask(MapLoadSlot *slot)
{
    MapLoadReq *req = slot->req;
    MapObj *obj = MAP_OBJ(req->f2C);
    MapUnit *unit = &MapUnits[req->f34];
    u32 *cells = (u32 *)OverlayLoadArea;

    (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
    RootCounterSamples[PROF_LOAD].total = 0;
    if (slot->state == 3) {
        slot->state = 5;
    } else if (slot->state != 5) {
        return 0;
    }
    ParseMapHeader(unit, obj);
    unit->flags &= 0xFB;
    cells[req->f30] = (cells[req->f30] & ~0xF) | req->f2C;
    cells[req->f30] &= 0xFFEFFFFF;
    obj->loading = 0;
    obj->priority = 2;
    unit->priority = 2;
    obj->colourEntry = (u32)(uptr)&((u32 *)MapColourTable)[cells[req->f30] >> 28];
    if (!(MapFlags[0] & 4)) {
        RunMapSetupHooks(obj);
    }
    return 2;
}

/* Releases object `id`: resets it, takes it off the units that list it (a unit nobody uses any more becomes
 * free) and marks its cell as empty. `flag` = 0 leaves the units alone. */
// 0x8003027C
void ReleaseMapObject(u32 id, u32 flag)
{
    MapObj *obj = MAP_OBJ(id & 0xFFFF);
    u32 *cells = (u32 *)OverlayLoadArea;
    u16 oldCell;
    u16 u, k;

    ClearSlotList((u8 *)&obj->slots);
    obj->priority = 0x800;
    (obj->free = 1);
    oldCell = obj->cell;
    P32_SET(obj->unit, NULL);
    obj->loading = 0;
    obj->visible = 0;
    obj->cell = 0xFFF;
    if ((flag & 0xFFFF) != 0 && MapUnitsInUse[0] != 0) {
        for (u = 0; u < MapUnitsInUse[0]; u++) {
            MapUnit *unit = &MapUnits[u];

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
void ReleaseCellObject(int cellArg, u32 flag)
{
    u32 *cells = (u32 *)OverlayLoadArea;
    s16 cell = cellArg;
    u32 obj = cells[cell] & 0xF;

    if (obj != 0xF) {
        ReleaseMapObject(obj, flag & 0xFFFF);
    }
}

/* Finds an object to reuse: the first idle one that is not set up (f06 == 0) and has f04 set is returned
 * at once, else the one with the highest f00 (and it is released). 0xF when there is none. */
// 0x80030440
int FindReusableMapObject(void)
{
    int bestIdx = 0xF;
    s16 best = 0;
    u32 count = WorldObjectCount[0];
    u32 idx;
    int i;

    if (count != 0) {
        i = 0;
        do {
            MapObj *obj = MAP_OBJ(i & 0xFF);

            if (obj->loading == 0) {
                if (obj->free != 0) {
                    return i & 0xFF;
                }
                if (best < obj->priority) {
                    best = obj->priority;
                    bestIdx = i;
                }
            }
            i++;
        } while ((i & 0xFF) < count);
    }
    idx = bestIdx & 0xFF;
    if (idx != 0xF) {
        ReleaseCellObject(MAP_OBJ(idx)->cell, 1);
    }
    return idx;
}

/* Frees map unit `idx`: releases the objects that use it and resets it. */
// 0x8003053C
void FreeMapUnit(u32 idx)
{
    MapUnit *unit = &MapUnits[idx & 0xFF];
    s16 k;

    for (k = 0; k < 8; k++) {
        u32 o = unit->objs[k];

        if (o != 0xF) {
            MapObj *obj = MAP_OBJ(o);

            if (obj->free == 0) {
                ReleaseCellObject(obj->cell, 0);
            }
            unit->objs[k] = 0xF;
        }
    }
    unit->priority = 0x800;
    unit->users = 0;
    unit->id = 0;
    unit->flags = 1;
}

/* Finds a free map unit (flag 1) and returns it at once, else - with `flag` set - the loaded unit (not busy,
 * flags 2 and 4 clear) with the highest f0A, which is freed first. 0xF when there is none. */
// 0x80030638
int FindFreeMapUnit(int unused, u32 flag)
{
    int best = 0xF;
    u32 bestVal = 0;
    u32 count = MapUnitsInUse[0];
    u32 idx;
    int i;

    flag &= 0xFFFF;
    if (count != 0) {
        i = 0;
        do {
            MapUnit *unit = &MapUnits[i & 0xFF];
            u32 fl = unit->flags;

            if (fl & 1) {
                return i & 0xFF;
            }
            if (!(fl & 4) && !(fl & 2) && flag != 0 && bestVal < unit->priority) {
                bestVal = unit->priority;
                best = i;
            }
            i++;
        } while ((i & 0xFF) < count);
    }
    idx = best & 0xFF;
    if (idx != 0xF) {
        FreeMapUnit(idx);
    }
    return idx;
}

/* File slot callback that loads a map unit. States 3 and 5 find the unit's sub-file (named by the tile id
 * of the cell, two hex digits) and size it; 6 reads it from the CD into the unit's buffer; 7 runs the chunk
 * handlers and turns the slot into a LoadMapTask slot. Returns 1 while busy; at the end 0, or 1 when
 * bit 0x400 of GameStateFlags is set. */
// 0x80030718
int LoadMapObjectTask(MapLoadSlot *slot)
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
        u32 cell = ((u32 *)OverlayLoadArea)[MAP_OBJ(objIdx)->cell];
        u32 tile = (cell & 0xFFF0) >> 4;

        (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
        RootCounterSamples[PROF_LOAD].total = 0;
        (req->entry = &AssetTable[req->id]);
        req->sub[0] = '0';
        req->sub[1] = '0';
        req->sub[2] = HexDigits[(tile >> 4) & 0xF];
        req->sub[3] = HexDigits[tile & 0xF];
        req->size = GetSubFileSize((u32)(uptr)req->entry, req->sub);
        if (req->size == 0) {
            MAP_FAIL(0xB5F);
        }
        slot->state = 6;
    }
        /* fall through */
    case 6:
        if (LoadAssetFromCd() != 0) {
            return 1;
        }
        StopXaForLevelKind();
        LoadWholeSubFile(req->entry, P32_GET(MapUnits[unitIdx].data), req->sub);
        slot->state = 7;
        return 1;
    case 7:
        (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
        RootCounterSamples[PROF_LOAD].total = 0;
        if (LoadAssetFromCd() != 0) {
            return 1;
        }
        slot->state = 8;
        unit = &MapUnits[unitIdx];
        ParseIffFile(P32_GET(unit->data), MapUnitChunkHandlers, (u32)(uptr)unit);
        unit->flags &= 0xFD;
        {
            u32 old = req->f2C;

            req->f2C = objIdx;
            req->f34 = unitIdx;
            req->f30 = old;
        }
        slot->state = 5;
        (slot->callback = (u32)(uptr)LoadMapTask);
        slot->flags36 = (u8)slot->flags36 | 0x1600;
        if (!(GameStateFlags[0] & 0x400)) {
            result = 0;
        }
        return result;
    default:
        return 1;
    }
}

/* Releases all eight objects that are not being set up. */
// 0x80030A10
void ReleaseAllMapObjects(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        MapObj *obj = MAP_OBJ(i);

        if (obj->free == 0) {
            ReleaseCellObject(obj->cell, 1);
        }
    }
}

/* Clears the object buffers, the unit buffers and the six contexts. */
// 0x80030AA4
void ClearMapBuffers(void)
{
    s16 i;

    for (i = 0; i < 8; i++) {
        P32_SET(MAP_OBJ(i)->buffer, NULL);
    }
    for (i = 0; i < 5; i++) {
        P32_SET(MapUnits[i].data, NULL);
    }
    for (i = 0; i < 6; i++) {
        MapCtx *ctx = &MapContexts[i];
        s16 k;

        ctx->priority = 0x800;
        ctx->busy = 0;
        ctx->key = 0xFFFF;
        ctx->index = i;
        MarkVramRecord(&ctx->pic.rect);
        ctx->kind = 0;
        for (k = 0; k < 4; k++) {
            MarkVramRecord(&ctx->clut[k].rect);
        }
    }
    ClearPlayerStartPoint();
    CurrentLevelId = 1;
}

/* Chunk handler of the level data: when the two digits of the chunk id (the last two characters, "..NN")
 * equal the current level, the 0x154 bytes are copied to arg+0xC and the three words at arg are cleared. */
// 0x80030C20
int LevelDataChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    u8 *dst = (u8 *)(uptr)(u32)arg;

    if ((id[2] - '0') * 10 + (id[3] - '0') != CurrentLevelNumber[0]) {
        return 0;
    }
    CopyBytes(dst + 0xC, data, 0x154);
    *(u32 *)(dst + 0) = 0;
    *(u32 *)(dst + 4) = 0;
    *(u32 *)(dst + 8) = 0;
    return 1;
}

/* Loads the level data file of `level` and runs its chunk handlers. */
// 0x80030C9C
void LoadLevelDataFile(u8 level)
{
    CurrentLevelNumber[0] = level;
    if (LoadAsset(&LevelDataFile[0])) {
        MAP_FAIL(0xC6C);
    }
    ParseIffFile((const u8 *)(uptr)(u32)LevelDataFile[0].buffer, LevelDataChunkHandlers, (u32)(uptr)LevelModelGeneration);
    UnloadAsset(&LevelDataFile[0]);
}

/* Level start: sets up the map cell array, loads the colour table and the buffers of the units and objects, and
 * prepares the files listed in MapTextureFileIds. Fatal when something cannot be allocated or loaded. */
// 0x80030D3C
void LoadCmapFile(void)
{
    AssetEntry *entry;
    u8 *buffer;
    int size;
    u32 i;

    FillOverlayArea();
    entry = &AssetTable[TextureFileId[0]];
    if (LoadSubFile(entry, OverlayLoadArea, MapSubFileNameA) != 0) {
        MAP_FAIL(0xCDB);
    }
    if (StartMapLoad(0xFC) != NULL) {
        MAP_FAIL(0xCEB);
    }
    for (i = 0; i < 0x20; i++) {
        MapColourTable[i * 4 + 0] = 0x80;
        MapColourTable[i * 4 + 1] = 0x80;
        MapColourTable[i * 4 + 2] = 0x80;
    }
    size = GetSubFileSize((u32)(uptr)entry, MapSubFileNameB);
    if (size > 0) {
        buffer = AllocMemory(size);
        if (buffer == NULL) {
            MAP_FAIL(0xCFF);
        }
        if (LoadSubFile(entry, buffer, MapSubFileNameB) != 0) {
            MAP_FAIL(0xD04);
        }
        CopyBytes(MapColourTable, buffer, 0x80);
        FreeMemory(buffer);
    }
    if (MapUnitsInUse[0] != 0) {
        for (i = 0; i < MapUnitsInUse[0]; i++) {
            P32_SET(MapUnits[i].data, AllocMemory(MapBufferSize[0]));
            if (P32_GET(MapUnits[i].data) == NULL) {
                MAP_FAIL(0xD12);
            }
            InitMapUnit(&MapUnits[i]);
        }
    }
    if (WorldObjectCount[0] != 0) {
        for (i = 0; i < WorldObjectCount[0]; i++) {
            P32_SET(MAP_OBJ(i)->buffer, AllocMemory(MapDataBufferSize[0]));
            if (P32_GET(MAP_OBJ(i)->buffer) == NULL) {
                MAP_FAIL(0xD1C);
            }
            ResetMapObject(MAP_OBJ(i));
        }
    }
    for (i = 0; i < 6; i++) {
        if (MapTextureFileIds[i] != 0xFFFF) {
            OpenMcdEntry(&AssetTable[MapTextureFileIds[i]]);
        }
    }
}

/* Resets the six contexts, then gives a context to every texture record of kind 0xFF in TextureRecords16: type 4 gets
 * four palette blocks and a 16 entry CLUT table per block (0x80 bytes), type 8 one block. Fatal when a record
 * cannot be placed or more than 0x10 contexts would be used. */
// 0x80031098
void ResetMapContexts(void)
{
    u32 i;
    int used = 0;

    for (i = 0; i < 6; i++) {
        MapCtx *c = &MapContexts[i];

        c->priority = 0x800;
        c->busy = 0;
        c->count = 0;
        c->key = 0xFFFF;
        c->index = i;
        c->kind = 0;
        P32_SET(c->table, NULL);
    }
    for (i = 0; i < 0x10; i++) {
        u16 *rec = &TextureRecords16[i * 4];

        if (rec[3] != 0xFF) {
            continue;
        }
        if (rec[2] == 4) {
            MapCtx *ctx = &MapContexts[used];
            u16 *table;
            s16 k, off;

            if ((AllocVramPictureAligned(&ctx->pic, (s16)rec[0], (s16)rec[1]) & 0xFFFF) == 0) {
                MAP_FAIL(0xD81);
            }
            ctx->kind = 4;
            P32_SET(ctx->table, AllocMemory(0x80));
            if (P32_GET(ctx->table) == NULL) {
                MAP_FAIL(0xD89);
            }
            table = P32_GET(ctx->table);
            for (k = 0; k < 4; k++) {
                if ((AllocVramSlot(&ctx->clut[k]) & 0xFFFF) == 0) {
                    MAP_FAIL(0xD92);
                }
                for (off = 0; off < 0x100; off += 0x10) {
                    *table++ = GetClut(ctx->clut[k].cellX + off, ctx->clut[k].cellY);
                }
            }
        } else if (rec[2] == 8) {
            MapCtx *ctx = &MapContexts[used];

            if ((AllocVramPicture(&ctx->pic, (s16)rec[0], (s16)rec[1]) & 0xFFFF) == 0) {
                MAP_FAIL(0xD68);
            }
            ctx->kind = 8;
            if ((AllocVramSlot(&ctx->clut[0]) & 0xFFFF) == 0) {
                MAP_FAIL(0xD6F);
            }
            P32_SET(ctx->table, NULL);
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
void EndLevelMap(u32 level)
{
    s16 i;
    u16 k;

    if ((level & 0xFFFF) == 0xFE) {
        level = CurrentLevelNumber[0];
    }
    for (i = 0; i < 5; i++) {
        if (P32_GET(MapUnits[i].data) != NULL) {
            FreeMemory(P32_GET(MapUnits[i].data));
        }
        P32_SET(MapUnits[i].data, NULL);
    }
    for (i = 0; i < 8; i++) {
        ClearSlotList((u8 *)MAP_OBJ(i) + 0x670);
        if (P32_GET(MAP_OBJ(i)->buffer) != NULL) {
            FreeMemory(P32_GET(MAP_OBJ(i)->buffer));
            P32_SET(MAP_OBJ(i)->buffer, NULL);
        }
    }
    if ((level & 0xFFFF) != 0xFF) {
        for (i = 0; i < 6; i++) {
            MapCtx *ctx = &MapContexts[i];

            ReleaseVramEntry(&ctx->pic);
            FreeVramEntry(&ctx->clut[0]);
            FreeVramEntry(&ctx->clut[1]);
            FreeVramEntry(&ctx->clut[2]);
            FreeVramEntry(&ctx->clut[3]);
            if (P32_GET(ctx->table) != NULL) {
                FreeMemory(P32_GET(ctx->table));
                P32_SET(ctx->table, NULL);
            }
        }
        if (MapDataFileId[0] != 0xFFFF) {
            UnloadAsset(&AssetTable[MapDataFileId[0]]);
        }
        if (TextureFileId[0] != 0xFFFF) {
            UnloadAsset(&AssetTable[TextureFileId[0]]);
        }
        for (k = 0; k < 6; k++) {
            if (MapTextureFileIds[k] != 0xFFFF) {
                UnloadAsset(&AssetTable[MapTextureFileIds[k]]);
            }
        }
    }
    FillOverlayArea();
}

/* Per frame: with flag 1 of MapFlags releases the map file slots (StartExtraMapLoad), with flag 4 runs RunMapSetupHooks on
 * every object that is not being set up. */
// 0x800316B8
void UpdateMapFileSlots(void)
{
    u16 i;

    if (MapFlags[0] & 1) {
        StartExtraMapLoad();
    }
    if ((MapFlags[0] & 4) && WorldObjectCount[0] != 0) {
        i = 0;
        do {
            MapObj *obj = MAP_OBJ(i);

            if (obj->free == 0) {
                RunMapSetupHooks(obj);
            }
            i++;
        } while (i < WorldObjectCount[0]);
    }
}

/* Starts putting the map block of a cell into an object. Only for a cell that has a tile (bits 4..15), no
 * object (low nibble 0xF) and is not marked yet (bit 20). Takes a free object (FindReusableMapObject, fatal when
 * none), then either reuses the unit that already holds the tile (a LoadMapTask slot) or takes a free unit,
 * waiting for one (a LoadMapObjectTask slot starts its load), links object, unit and cell, and marks the cell.
 * Returns the file slot, NULL when there was nothing to do. */
// 0x8003178C
/* cellArg is int: the original sign-extends the s16 itself */
FileSlot *StartCellLoad(int cellArg)
{
    u32 *cells = (u32 *)OverlayLoadArea;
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
    obj = (s8)FindReusableMapObject();
    if (obj == 0xF) {
        MAP_FAIL(0xE79);
    }
    unitIdx = 0xF;
    for (i = 0; i < MapUnitsInUse[0]; i++) {
        if (MapUnits[i].id == (s16)tile) {
            isNew = 0;
            unitIdx = i;
            break;
        }
    }
    if (isNew) {
        int waited = 0;

        for (;;) {
            unitIdx = (s8)FindFreeMapUnit(cellIdx, 1);
            if (unitIdx != 0xF) {
                break;
            }
            if (waited == 0) {
                ShowMessageFor(0xFF, 0x3E8);
                DrawMessageBox(1);
            }
            VSync(0);
            RunSlotList(MapUpdateQueue[0]);
            waited++;
        }
        if (waited > 0) {
            ClearMessage(0xFF);
        }
        slot = (MapLoadSlot *)AllocFileSlot((FileCb)LoadMapObjectTask, 0x38);
        if (slot == NULL) {
            MAP_FAIL(0xED2);
        }
        slot->flags36 = (u8)slot->flags36 | 0x1400;
        req = slot->req;
        req->f2C = cellIdx;
        req->f30 = obj;
        req->f34 = unitIdx;
        MapUnits[unitIdx].id = tile;
        req->id = (s16)MapTextureFileIds[TileGroupToTextureIndex[tile >> 8]];
        MapUnits[unitIdx].flags |= 2;
    } else {
        slot = (MapLoadSlot *)AllocFileSlot((FileCb)LoadMapTask, 0x38);
        if (slot == NULL) {
            MAP_FAIL(0xEF4);
        }
        slot->flags36 = (u8)slot->flags36 | 0x1600;
        req = slot->req;
        req->f2C = obj;
        req->f30 = cellIdx;
        req->f34 = unitIdx;
    }
    unit = &MapUnits[unitIdx];
    MAP_OBJ(obj)->priority = 0;
    (MAP_OBJ(obj)->free = 0);
    MAP_OBJ(obj)->loading = 1;
    MAP_OBJ(obj)->cell = cellIdx;
    P32_SET(MAP_OBJ(obj)->unit, unit);
    unit->priority = 0;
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

/* Ages every map object and unit that is idle (counters used to pick the oldest one to reuse). */
// 0x80031BF0
void AgeMapObjects(void)
{
    s16 i;

    for (i = 0; i < WorldObjectCount[0]; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o->free == 0 && o->loading == 0) {
            o->priority++;
        }
    }
    for (i = 0; i < MapUnitsInUse[0]; i++) {
        MapUnit *u = &MapUnits[i];

        if ((u->flags & 7) == 0) {
            u->priority++;
        }
    }
}

/* Queues a file slot for the callback in the overlay. */
// 0x80031D1C
void QueueOverlayCallbackSlot(void)
{
    FileSlot *slot = AllocFileSlot((FileCb)BuildMinimapBuffer, -1);

    if (slot) {
        slot->flags = (u8)slot->flags | 0x1700;
        AppendSlot(MapUpdateQueue[0], slot);
    }
}

/* Queues a file slot for every cell of the 8x8 block that starts at (y, z) (cells with nothing to load are
 * skipped), then a slot for BindUnitWindowContexts that remembers the block origin. `queue` is the slot queue. */
// 0x80031D64
void QueueMapBlockSlots(int x, u32 queue, int y, int z)
{
    FileSlot *slot;
    MapGridReq *args;
    int i, j;
    s16 zz = z;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            slot = StartCellLoad((s16)(y + i + ((j + zz) << 7)));
            if (slot) {
                AppendSlot(queue, slot);
            }
        }
    }
    slot = AllocFileSlot((FileCb)BindUnitWindowContexts, -1);
    if (slot) {
        args = (MapGridReq *)P32_GET(slot->request);
        slot->flags = (u8)slot->flags | 0x1800;
        (args->f00 = (s16)x);
        args->x = (s16)y;
        (args->z = (s16)z);
        AppendSlot(queue, slot);
    }
}

/* For every unit: points each of its six second-table entries at the data of the matching context (+0xC8, the
 * entries), or clears it when the context is missing; contexts without entries leave the old value. */
// 0x80031E7C
void LinkUnitContexts(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < MapUnitsInUse[0]; i++) {
        MapUnit *u = &MapUnits[i];

        for (j = 0; j < 6; j++) {
            MapCtx *c = P32_GET(u->ctx[j]);

            if (c == NULL) {
                P32_SET(u->ctx2[j], NULL);
            } else if (c->count != 0) {
                P32_SET(u->ctx2[j], (MapCtx *)c->entries);
            }
        }
    }
}

/* Start position of the level for the given kind of spawn (kinds 0, 0x10, 0x11 use the position stored by
 * RememberLevelStartPos when there is one, everything else the default one). */
// 0x80031F40
void GetLevelStartPos(int type, StartPos *out)
{
    if (((u16)type == 0 || (u16)(type - 0x10) < 2) && (StartPosX[0] != 0 || StartPosZ[0] != 0)) {
        out->x = (StartPosX[0] << 9) + 0x100;
        (out->z = (StartPosZ[0] << 9) + 0x100);
        out->rot = SavedStartRot[0];
    } else {
        out->x = (DefaultStartX[0] << 9) + 0x100;
        (out->z = (DefaultStartZ[0] << 9) + 0x100);
        out->rot = DefaultStartRot[0];
    }
}

/* Clears the three words that StoreStartPos sets (start position and rotation of the level). */
// 0x80031FF4
void ClearPlayerStartPoint(void)
{
    StartPosX[0] = 0;
    StartPosZ[0] = 0;
    SavedStartRot[0] = 0;
}

// 0x80032014
void StoreStartPos(u32 a, u32 b, int c)
{
    StartPosX[0] = a;
    StartPosZ[0] = b;
    SavedStartRot[0] = c;
}

/* Remembers the position of an object as the start position of the level (kinds 0, 0x10, 0x11), or forgets it
 * when the object is of kind 0x43 with a value of 0x32/0x33 in its third word. */
// 0x80032034
void RememberLevelStartPos(int type, void *obj)
{
    PosRec *rec = P32_GET(((PosObj *)obj)->rec);

    if ((rec->x >> 15) == 0x43 && (u32)((rec->z >> 15) - 0x32) < 2) {
        ClearPlayerStartPoint();
        return;
    }
    if (obj == NULL) {
        return;
    }
    if ((u16)type == 0 || (u16)(type - 0x10) < 2) {
        StartPosX[0] = rec->x >> 9;
        StartPosZ[0] = rec->z >> 9;
        SavedStartRot[0] = (rec->rot + 0x800) & 0xFFF;
    }
}

/* Adds up the sizes (word at 0x67C) of the work buffers of all visible map objects, after calling
 * RunSlotList for each. */
// 0x800320F4
u32 SumVisibleObjectBufferSizes(void)
{
    u16 i;
    u16 sum = 0;

    for (i = 0; i < WorldObjectCount[0]; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o->visible != 0) {
            RunSlotList((u32)(uptr)o->req670);
            sum += o->slots.count;
        }
    }
    return sum;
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

/* First word of the data of the current level, 0 when there is none. */
// 0x800321D8
u32 GetLevelDataWord(int id)
{
    if (CurrentLevelId == 0xFF) {
        return 0;
    }
    return *P32_GET(LevelTable[(u16)id].data);
}

/* Data word of the current level (its first instruction, the load of CurrentLevelId, used to show up as a separate 4 byte symbol). */
// 0x80032214
u32 GetCurrentLevelDataWord(void)
{
    return GetLevelDataWord(CurrentLevelId);
}

/* Position of the level's start cell in world units (y = 0), zero for 0xFF. */
// 0x80032238
void GetLevelStartWorldPos(int id, Vec3 *out)
{
    if ((u16)id == 0xFF) {
        out->x = 0;
        out->y = 0;
        (out->z = 0);
    } else {
        LevelRec *r = &LevelTable[(u16)id];

        out->y = 0;
        out->x = r->x << 9;
        (out->z = r->z << 9);
    }
}

/* The same for the current level. */
// 0x80032288
void GetCurrentLevelStartWorldPos(Vec3 *out)
{
    GetLevelStartWorldPos(CurrentLevelId, out);
}

/* Draws the overview markers into the rectangle `r` (with the map position (x, z) given in `px` / `pz`): one marker
 * for each of the 0x37 places of the level table LevelTable, one for the player (index 0x38, direction
 * from AngleToDirectionNumber) and one for the start (index 0x37), all picked from the tile sheet of texture page 6; the marker
 * nearest to the middle of the rectangle (and within 0x240 squared) is remembered. Finally draws the frame. Returns
 * the index of the nearest marker, 0xFF for none. */
// 0x800322B0
u16 DrawMapMarkers(MapRect *r, int px, int pz)
{
    s32 start[3];
    u8 rgb[3];
    s32 best = 0x13880;
    u16 nearest = 0xFF;
    u16 current;
    u8 *tex;
    Actor *level = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    int halfX = (s16)px / 2;
    int halfZ = (s16)pz / 2;
    int s2;
    s16 dummy;

    (void)dummy;
    GetCurrentLevelStartWorldPos((Vec3 *)start);
    current = GetMissionTableByte();
    tex = (u8 *)GetTextureOffset(6);
    for (s2 = 0x38; s2 >= 0; s2--) {
        int cx, cz;
        int flags = 0x800;
        int tile;
        int sw, sh;
        int sx, sz;
        int draw;

        if (s2 == 0x37) {
            rgb[0] = GlobalByteTable[VAR_FRAME_AND_3F] <= 0x20 ? 0x8C : 0xF0;
            rgb[1] = 0;
            rgb[2] = 0x50;
            tile = 0x4C;
            sw = sh = 0xD;
            cx = (u32)start[0] >> 15;
            cz = (u32)start[2] >> 15;
        } else if (s2 == 0x38) {
            rgb[0] = 0x64;
            rgb[1] = 0x64;
            rgb[2] = GlobalByteTable[VAR_FRAME_AND_3F] <= 0x20 ? 0xFF : 0xC8;
            switch (CurrentLevelNumber[0]) {
            case 2: case 9: case 0x1A: case 0x1D: case 0x1E:
                if (StartPosX[0] != 0 || StartPosZ[0] != 0) {
                    cx = StartPosX[0] >> 6;
                    cz = StartPosZ[0] >> 6;
                } else {
                    int a = *(u16 *)FallbackStartCellX;
                    int b = *(u16 *)FallbackStartCellZ;

                    cx = (u32)(a - 0x20 < 0 ? a + 0x1F : a - 0x20) >> 6;
                    cz = (u32)(b - 0x20 < 0 ? b + 0x1F : b - 0x20) >> 6;
                }
                break;
            default:
                cx = (u32)level->x >> 15;
                cz = (u32)level->z >> 15;
                break;
            }
            switch (AngleToDirectionNumber(level->rotY) & 0xFF) {
            case 0: flags = 0x2800; break;
            case 2: flags = 0x801; break;
            case 6: flags = 0x4801; break;
            default: break;
            }
            {
                int v = GlobalByteTable[VAR_FRAME_AND_1F] >> 1;

                tile = 0x4A;
                sw = v - 7 >= 0 ? v - 5 : 9 - v;
                sw &= 0xFFFE;
                sh = sw;
            }
        } else {
            u16 a = LevelTable[s2].x;
            u16 b = LevelTable[s2].z;

            rgb[0] = 0x96;
            rgb[1] = 0x96;
            rgb[2] = 0x64;
            cx = (u32)(a - 0x20 < 0 ? a + 0x1F : a - 0x20) >> 6;
            cz = (u32)(b - 0x20 < 0 ? b + 0x1F : b - 0x20) >> 6;
            tile = 0x11;
            sw = sh = 0xA;
        }
        {
            int offX = (s16)px < 0 ? (px & 1) << 2 : (1 - (px & 1)) << 2;
            int offY = (s16)pz < 0 ? (pz & 1) : 1 - (pz & 1);

            sx = (u16)r->x + (((s16)cx - halfX) << 3) + offX;
            sz = (u16)r->y + (((s16)cz - halfZ) << 3) + (offY << 2);
        }
        if ((s16)sx < (s16)r->x - 8 || (s16)sz < (s16)r->y - 8 || (s16)r->x + (s16)r->w + 0x10 < (s16)sx ||
            (s16)r->y + (s16)r->h + 0x10 < (s16)sz) {
            continue;
        }
        if (s2 < 0x37) {
            int dx = (s16)sx - ((s16)r->x + (s16)r->w / 2);
            int dz = (s16)sz - ((s16)r->y + (s16)r->h / 2);
            int d = dx * dx + dz * dz;

            if (d < 0x240 && d < best) {
                nearest = s2;
                best = d;
            }
        }
        draw = MissionProgress[0] < 7 || current != s2 || GlobalByteTable[VAR_FRAME_AND_3F] < 0x20;
        if (draw) {
            Rect rect;
            void *out;

            rect.x = sx - sw / 2 - 2;
            rect.y = sz - sh / 2 - 2;
            rect.w = sw;
            rect.h = sh;
            QueueTexturedQuad(&out, &rect, tex + tile * 16, rgb, flags);
        }
    }
    {
        Rect rect;
        void *out;

        rgb[0] = rgb[1] = rgb[2] = 0x3C;
        rect.x = r->x + (s16)r->w / 2 - 0xA;
        rect.w = 0x18;
        rect.h = 0x18;
        rect.y = r->y + (s16)r->h / 2 - 9;
        QueueTexturedQuad(&out, &rect, tex + 0x500, rgb, 0x800);
    }
    return nearest;
}

/* Draws the overview map of the level cells into the rectangle `r` at the map position (x, z): sets the draw area to
 * the rectangle for the markers (DrawMapMarkers) and the cell tiles, then restores it. Returns the nearest marker's
 * index (0xFF when the rectangle is below the screen). */
// 0x800328C0
u16 DrawOverviewMap(int x, int z, MapRect *r, u32 *cells)
{
    Rect area;
    u8 rgb[3];
    u16 nearest;
    u32 *ot;
    u32 *saveOt;
    u8 *prim;
    u8 *tex;
    int col, row;
    int px = (s16)x;
    int halfX, halfZ;

    if ((s16)r->y >= 0xF0) {
        return 0xFF;
    }
    saveOt = (u32 *)(uptr)(u32)CurrentOrderingTable;
    area.x = (u16)P32_GET(DisplayedBuffer)->clipX + r->x;
    area.y = (u16)P32_GET(DisplayedBuffer)->clipY + r->y;
    area.w = r->w;
    area.h = r->h;
    prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
    CurrentOrderingTable = (u32)(uptr)(saveOt + 0x10);
    PrimitiveCount += 1;
    PrimitiveBufferCursor += 0xC;
    SetDrawArea(prim, &area);
    ot = (u32 *)(uptr)(u32)CurrentOrderingTable;
    *(u32 *)prim = (*(u32 *)prim & 0xFF000000) | (ot[1] & 0xFFFFFF);
    ot[1] = (ot[1] & 0xFF000000) | ((u32)(uptr)prim & 0xFFFFFF);
    prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
    PrimitiveCount += 1;
    PrimitiveBufferCursor += 0xC;
    SetDrawArea(prim, &P32_GET(DisplayedBuffer)->clip);
    ot = (u32 *)(uptr)(u32)CurrentOrderingTable;
    *(u32 *)prim = (*(u32 *)prim & 0xFF000000) | (ot[-1] & 0xFFFFFF);
    ot[-1] = (ot[-1] & 0xFF000000) | ((u32)(uptr)prim & 0xFFFFFF);
    nearest = DrawMapMarkers(r, px, (s16)z);
    tex = (u8 *)GetTextureOffset(2) + 0x920;
    halfX = (px + ((u16)x >> 15)) >> 1;
    halfZ = ((s16)z + ((u16)z >> 15)) >> 1;
    for (row = 0; row <= (s16)r->h / 8; row++) {
        for (col = 0; col <= (s16)r->w / 8; col++) {
            int cx = col + halfX;
            int cz = row + halfZ;
            u32 cell;

            if (!((u16)cx < 0x80 && (u16)cz < 0x80)) {
                continue;
            }
            cell = cells[(s16)(cx + ((s16)cz << 7))];
            if ((cell & 0xFFF0) == 0) {
                continue;
            }
            {
                u8 group = TileGroupToTextureIndex[(cell & 0xFFF0) >> 12];
                int offX = (px < 0 ? (u16)x & 1 : ~(u16)x & 1) << 2;
                int offY = ((s16)z < 0 ? z & 1 : ~z & 1) << 2;
                u32 id = (cell >> 22) & 0x3F;
                s16 sx = r->x + (col << 3) + offX;
                s16 sy = r->y + (row << 3) + offY;

                if (id == 0x28) {
                    id = 0x61;
                } else if (id == 0x27) {
                    id = 0x60;
                } else if (id == 0x29) {
                    id = 0x62;
                }
                QueueSpriteQuad((void **)rgb, (s16)(sx - 6), (s16)(sy - 6), (const TexRect *)(tex + id * 16), (const u8 *)(MinimapGroupColours + group));
            }
        }
    }
    CurrentOrderingTable = (u32)(uptr)saveOt;
    return nearest;
}

/* Maps bits 12..15 of a map cell to a byte through a table. */
// 0x80032CCC
int MapCellTypeToByte(int cellArg)
{
    u32 cell = ((u32 *)OverlayLoadArea)[(s16)cellArg];

    return TileGroupToTextureIndex[(cell >> 12) & 0xF];
}

/* Maps the kind of spawn to the kind used for the current area (AreaVariant = 1 or 2 selects a variant). */
// 0x80032CFC
u16 GetAreaSpawnKind(int type)
{
    u16 t = type;
    u8 variant = AreaVariant[0];

    if (t == 0) {
        if (variant == 1) {
            t = 0x10;
        } else if (variant == 2) {
            t = 0x11;
        }
    } else if (t == 0x1A) {
        if (variant == 1) {
            t = 0x1D;
        } else if (variant == 2) {
            t = 0x1E;
        }
    }
    return t;
}

// 0x80032DB4
void SetSceneSpawnKind(int type)
{
    CurrentLevelNumber[0] = GetAreaSpawnKind((u16)type);
}

// 0x80032DDC
void ChangeSpawnKindWithFade(int type)
{
    if ((u16)GetScreenFxState() != 2) {
        StartScreenTransition(2, (FxCallbackFn)SetSceneSpawnKind, (u16)type, 0);
    }
}

/* Message handler: stores byte 2 of the message at index byte 1 of the table at 0x680 in the object of the
 * slot's request. Always returns 3. */
// 0x80032E28
int HandleSetTableByteMessage(const u8 *msg, FileSlot *slot)
{
    u8 idx = msg[1];

    if (idx < 8) {
        MapObj *obj = ((MapLoadReq *)P32_GET(slot->request))->obj;

        if (obj != NULL) {
            obj->tableBytes[idx] = msg[2];
        }
    }
    return 3;
}

/* Message handler: asks for a map slot for object msg[1] and gives it the message bytes 1 and 2. Always returns 3. */
// 0x80032E68
int HandleRequestMapSlotMessage(const u8 *msg)
{
    if (SQ()->count < 4) {
        FileSlot *slot = StartMapLoad(msg[1]);

        if (slot != NULL) {
            MapLoadReq *req = (MapLoadReq *)P32_GET(slot->request);

            req->f2C = msg[1];
            req->f30 = msg[2];
            AppendSlot(MapUpdateQueue[0], slot);
        }
    }
    return 3;
}

/* Number of queued file slots of priority class 0x14 (walks the queue with its cursor, which ends up cleared). */
// 0x80032EE0
int CountQueuedLoadSlots(void)
{
    SlotQueue *q = SQ();
    int n = 0;

    for (P32_SET(q->cur, P32_GET(q->head)); P32_GET(q->cur) != NULL; P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next))) {
        if ((P32_GET(q->cur)->flags & 0xFF00) == 0x1400) {
            n++;
        }
    }
    return n;
}

/* Debug display of the loader state: for the four neighbours of the cell that the player stands in. Checks
 * whether the player is within 4 cells of an edge of its 64x64 block and the cell on the other side of that
 * edge is flagged (bit 20), and with 4 or more class 0x14 slots queued sets the "busy" flag anyway. Sets bit
 * 0x400 of GameStateFlags while busy (announcing it once), clears it otherwise. */
// 0x80032F4C
void DrawLoaderDebugInfo(LevelInfo *level)
{
    u16 busy = 0;
    u16 found = 0;
    int queued = CountQueuedLoadSlots();
    int x = (level->x >> 9) & 0x3F;
    int z = (level->z >> 9) & 0x3F;
    u32 *cells = (u32 *)OverlayLoadArea;

    if (x < 5) {
        found = 1;
        busy = (cells[level->cell - 1] >> 20) & 1;
    }
    if (x >= 0x3C) {
        found = 1;
        busy = (cells[level->cell + 1] >> 20) & 1;
    }
    if (z < 5) {
        found = 1;
        busy = (cells[level->cell - 0x80] >> 20) & 1;
    }
    if (z >= 0x3C) {
        found = 1;
        busy = (cells[level->cell + 0x80] >> 20) & 1;
    }
    if (found && (u32)queued >= 4) {
        busy = 1;
    }
    if (busy) {
        if (!(GameStateFlags[0] & 0x400)) {
            ShowMessageFor(0xFF, 1000);
            DrawMessageBox(1);
        }
        GameStateFlags[0] |= 0x400;
    } else {
        GameStateFlags[0] &= ~0x400;
    }
}

/* Debug overlay: prints the cell word of the five cells around the player, one per line. */
// 0x800330EC
void DrawCellWordDebug(LevelInfo *level)
{
    char buf[0x30];
    u32 *cells = (u32 *)OverlayLoadArea;
    int i;
    int y = 0xB4;

    for (i = 0; i < 5; i++) {
        int idx = level->cell + (s16)NeighbourCellOffsets[i];
        u32 cell = cells[idx];

        sprintf(buf, CellDebugFormat, idx, cell, (cell >> 20) & 1 ? 0x4C : 0x20);
        DrawText(0xFF, 200, y, buf);
        y += 8;
    }
}

// 0x800331D0
void DrawLevelDebugInfo(void)
{
    u8 scene = CurrentLevelNumber[0];

    if (scene == 0 || (u8)(scene - 0x10) < 2) {
        if (P32_GET(CurrentScene[0]) != NULL) {
            DrawLoaderDebugInfo((LevelInfo *)(uptr)(u32)P32_GET(CurrentScene[0])->field38);
        }
    }
}

/* Finds a queued slot of class `cls` whose request names the unit `key` (the key is at 0x2C as a byte and at 0x30
 * as a halfword for class 0x16, the other way round for the rest). Returns the slot and its other value in *out
 * (0xF when none). */
// 0x80033224
FileSlot *FindQueuedSlotForUnit(int key, int cls, int *out)
{
    SlotQueue *q = SQ();
    FileSlot *cur;
    s16 k = key;

    cur = P32_GET(q->head);
    P32_SET(q->cur, cur);
    *out = 0xF;
    if (cur == NULL) {
        return NULL;
    }
    cls = (u16)cls;
    do {
        if ((cur->flags & 0xFF00) == cls) {
            MapLoadReq *req = (MapLoadReq *)P32_GET(cur->request);
            u8 a;
            s16 b;

            if ((cur->flags & 0xFF00) == 0x1600) {
                a = (u8)req->f2C;
                b = (u16)req->f30;
            } else {
                b = (u16)req->f2C;
                a = (u8)req->f30;
            }
            if (b == k) {
                *out = (s8)a;
                return cur;
            }
        }
        q = SQ();
        if (P32_GET(q->cur) != NULL) {
            P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next));
        }
        cur = P32_GET(SQ()->cur);
    } while (cur != NULL);
    return NULL;
}

/* Unloads the slots of the 0x14/0x16 classes that are not in the NULL-terminated list `keep`: asks
 * ReleaseMapObject to drop the object they were loading and removes them from the queue. */
// 0x80033300
void UnloadUnusedSlots(FileSlot **keep)
{
    SlotQueue *q = SQ();
    FileSlot *cur = P32_GET(q->head);

    P32_SET(q->cur, cur);
    if (cur == NULL) {
        return;
    }
    do {
        u16 listed = 0;
        FileSlot **p;

        if (keep[0] != NULL) {
            p = keep;
            do {
                if (cur == *p) {
                    listed = 1;
                    break;
                }
                p++;
            } while (*p != NULL);
        }
        if (!listed) {
            int cls = cur->flags & 0xFF00;

            if (cls == 0x1400 || cls == 0x1600) {
                if (cur->state == 0 || cur->state == 3) {
                    MapLoadReq *req = (MapLoadReq *)P32_GET(cur->request);
                    s8 obj = (cls == 0x1600) ? (u8)req->f2C : (u8)req->f30;

                    ReleaseMapObject((u16)obj, 1);
                    UnlinkSlot(MapUpdateQueue[0], cur);
                }
            }
        }
        q = SQ();
        if (P32_GET(q->cur) != NULL) {
            P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next));
        }
        cur = P32_GET(SQ()->cur);
    } while (cur != NULL);
}
#ifdef PLATFORM_PC
#define CLEAR_UNIT_PRIORITY(o) do { if (P32_GET(MAP_OBJ(o)->unit) != NULL) P32_GET(MAP_OBJ(o)->unit)->priority = 0; } while (0)   /* the PS1 writes through NULL harmlessly */
#else
#define CLEAR_UNIT_PRIORITY(o) (P32_GET(MAP_OBJ(o)->unit)->priority = 0)
#endif


/* Starts loading everything around the cell `cell`: first the neighbours that are wanted (flag bits 16..19 of the
 * cell and bit 4), dropping the objects that already show the cell and the slots that already load them. Class
 * 0x14 and 0x16 slots found for a neighbour are kept, all other slots of those classes are cancelled. Then a slot
 * is queued for every neighbour, one for LoadCellNeighbourContexts (the neighbour check) and the overlay one. */
// 0x80033454
void StartLoadingAroundCell(int cell, u32 queue)
{
    s16 list[5];
    FileSlot *keys[11];
    int obj;
    u32 *cells = (u32 *)OverlayLoadArea;
    u16 want;
    u16 i;
    u16 n = 0;
    FileSlot *slot;
    s32 *req;

    keys[5] = NULL;
    AgeMapObjects();
    want = ((cells[(s16)cell] >> 16) & 0xF) | 0x10;
    for (i = 0; i < 5; i++) {
        list[i] = -1;
        keys[i] = NULL;
        if ((want & (1 << i)) == (1u << i)) {
            list[i] = cell + NeighbourCellOffsets[i];
        }
    }
    for (i = 0; i < 5; i++) {
        if (list[i] == -1) {
            continue;
        }
        obj = cells[list[i]] & 0xF;
        if (obj != 0xF) {
            MAP_OBJ(obj)->priority = 0;
            CLEAR_UNIT_PRIORITY(obj);
            list[i] = -1;
        }
        slot = FindQueuedSlotForUnit(list[i], 0x1400, &obj);
        if (slot != NULL) {
            keys[n++] = slot;
            MAP_OBJ(obj)->priority = 0;
            CLEAR_UNIT_PRIORITY(obj);
            list[i] = -1;
        }
        slot = FindQueuedSlotForUnit(list[i], 0x1600, &obj);
        if (slot != NULL) {
            keys[n++] = slot;
            MAP_OBJ(obj)->priority = 0;
            CLEAR_UNIT_PRIORITY(obj);
            list[i] = -1;
        }
    }
    UnloadUnusedSlots(keys);
    for (i = 0; i < 5; i++) {
        if (list[i] != -1) {
            slot = StartCellLoad(list[i]);
            if (slot != NULL) {
                AppendSlot(queue, slot);
            }
        }
    }
    slot = AllocFileSlot((FileCb)LoadCellNeighbourContexts, -1);
    if (slot != NULL) {
        slot->flags = (u8)slot->flags | 0x1800;
        ((MapNearReq *)P32_GET(slot->request))->cell = (s16)cell;
        ((MapNearReq *)P32_GET(slot->request))->mask = 0xFF;
        AppendSlot(queue, slot);
    }
    QueueOverlayCallbackSlot();
}
