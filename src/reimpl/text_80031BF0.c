/* cflags: -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-jump-tables -fno-ipa-icf -fno-tree-switch-conversion */
/* Unattributed code 0x80031BF0-0x8003A71C (segment text_80031BF0): the world code that follows source/core/map.c
 * (map objects, units and their loading, start positions).
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u16 WorldObjectCount[];         /* [0]: number of map objects in use */
extern u16 MapUnitsInUse[];         /* [0]: number of map units in use */
extern u32 StartPosX[], StartPosZ[];     /* start position (x, z) of the level, 0 = none */
extern u16 D_8007C880[];                   /* its rotation */
extern u32 D_8007C728[], D_8007C72C[];     /* default start position */
extern u16 D_8007C730[];
extern u32 MapUpdateQueue[];         /* [0]: queue handed to the file slot functions */
extern u16 NeighbourCellOffsets[];         /* [5]: cell index offsets of the neighbours */
extern char D_800236C0[];        /* debug format string */
#define SQ() ((SlotQueue *)MapUpdateQueue[0])
int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */
extern u16 CurrentLevelId;           /* index of the current level, 0xFF = none */
int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */
extern void D_8009B978(void);    /* callback in an overlay (TODO: name) */

/* Level table at LevelTable: start of the level in 1/512ths and a pointer to its data. */
typedef struct LevelRec {
    u16 x, z;
    u32 *data;
} LevelRec;
extern LevelRec LevelTable[];

/* Object that carries a position record at 0x38. */
typedef struct PosRec {
    s32 x;
    u32 pad4;
    s32 z;
    u8 padC[6];
    u16 rot;                     /* 0x12 */
} PosRec;
typedef struct PosObj {
    u8 pad0[0x38];
    PosRec *rec;
} PosObj;

/* Ages every map object and unit that is idle (counters used to pick the oldest one to reuse). */
// 0x80031BF0
void AgeMapObjects(void)
{
    s16 i;

    for (i = 0; i < WorldObjectCount[0]; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o->f04 == 0 && o->f06 == 0) {
            o->f00++;
        }
    }
    for (i = 0; i < MapUnitsInUse[0]; i++) {
        MapUnit *u = &MapUnits[i];

        if ((u->flags & 7) == 0) {
            u->f0A++;
        }
    }
}

/* Queues a file slot for every cell of the 8x8 block that starts at (y, z) (cells with nothing to load are
 * skipped), then a slot for BindUnitWindowContexts that remembers the block origin. `queue` is the slot queue. */
// 0x80031D64
void QueueMapBlockSlots(int x, u32 queue, int y, int z)
{
    FileSlot *slot;
    s32 *args;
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
        args = (s32 *)slot->request;
        slot->flags = (u8)slot->flags | 0x1800;
        args[0] = (s16)x;
        args[1] = (s16)y;
        args[2] = (s16)z;
        AppendSlot(queue, slot);
    }
}

/* Queues a file slot for the callback in the overlay. */
// 0x80031D1C
void QueueOverlayCallbackSlot(void)
{
    FileSlot *slot = AllocFileSlot((FileCb)D_8009B978, -1);

    if (slot) {
        slot->flags = (u8)slot->flags | 0x1700;
        AppendSlot(MapUpdateQueue[0], slot);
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
            MapCtx *c = u->ctx[j];

            if (c == NULL) {
                u->ctx2[j] = NULL;
            } else if (c->count != 0) {
                u->ctx2[j] = (MapCtx *)c->entries;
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
        out->z = (StartPosZ[0] << 9) + 0x100;
        out->rot = D_8007C880[0];
    } else {
        out->x = (D_8007C728[0] << 9) + 0x100;
        out->z = (D_8007C72C[0] << 9) + 0x100;
        out->rot = D_8007C730[0];
    }
}

/* Remembers the position of an object as the start position of the level (kinds 0, 0x10, 0x11), or forgets it
 * when the object is of kind 0x43 with a value of 0x32/0x33 in its third word. */
// 0x80032034
void RememberLevelStartPos(int type, void *obj)
{
    PosRec *rec = ((PosObj *)obj)->rec;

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
        D_8007C880[0] = (rec->rot + 0x800) & 0xFFF;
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

        if (o->f08 != 0) {
            RunSlotList((u32)o->req670);
            sum += o->f67C;
        }
    }
    return sum;
}

/* First word of the data of the current level, 0 when there is none. */
// 0x800321D8
u32 GetLevelDataWord(int id)
{
    if (CurrentLevelId == 0xFF) {
        return 0;
    }
    return *LevelTable[(u16)id].data;
}

/* Position of the level's start cell in world units (y = 0), zero for 0xFF. */
// 0x80032238
void GetLevelStartWorldPos(int id, Vec3 *out)
{
    if ((u16)id == 0xFF) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
    } else {
        LevelRec *r = &LevelTable[(u16)id];

        out->y = 0;
        out->x = r->x << 9;
        out->z = r->z << 9;
    }
}

/* The same for the current level. */
// 0x80032288
void GetCurrentLevelStartWorldPos(Vec3 *out)
{
    GetLevelStartWorldPos(CurrentLevelId, out);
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
        MapObj *obj = (MapObj *)((u32 *)slot->request)[4];

        if (obj != NULL) {
            obj->f680[idx] = msg[2];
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
            u32 *req = (u32 *)slot->request;

            req[0x2C / 4] = msg[1];
            req[0x30 / 4] = msg[2];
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

    for (q->cur = q->head; q->cur != NULL; q->cur = q->cur->next) {
        if ((q->cur->flags & 0xFF00) == 0x1400) {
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
        busy = (cells[level->f28 - 1] >> 20) & 1;
    }
    if (x >= 0x3C) {
        found = 1;
        busy = (cells[level->f28 + 1] >> 20) & 1;
    }
    if (z < 5) {
        found = 1;
        busy = (cells[level->f28 - 0x80] >> 20) & 1;
    }
    if (z >= 0x3C) {
        found = 1;
        busy = (cells[level->f28 + 0x80] >> 20) & 1;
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
        int idx = level->f28 + (s16)NeighbourCellOffsets[i];
        u32 cell = cells[idx];

        sprintf(buf, D_800236C0, idx, cell, (cell >> 20) & 1 ? 0x4C : 0x20);
        DrawText(0xFF, 200, y, buf);
        y += 8;
    }
}

// 0x800331D0
void DrawLevelDebugInfo(void)
{
    u8 scene = CurrentLevelNumber[0];

    if (scene == 0 || (u8)(scene - 0x10) < 2) {
        if (CurrentScene[0] != NULL) {
            DrawLoaderDebugInfo((LevelInfo *)CurrentScene[0]->field38);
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

    cur = q->head;
    q->cur = cur;
    *out = 0xF;
    if (cur == NULL) {
        return NULL;
    }
    cls = (u16)cls;
    do {
        if ((cur->flags & 0xFF00) == cls) {
            u8 *req = (u8 *)cur->request;
            u8 a;
            s16 b;

            if ((cur->flags & 0xFF00) == 0x1600) {
                a = req[0x2C];
                b = *(u16 *)(req + 0x30);
            } else {
                b = *(u16 *)(req + 0x2C);
                a = req[0x30];
            }
            if (b == k) {
                *out = (s8)a;
                return cur;
            }
        }
        q = SQ();
        if (q->cur != NULL) {
            q->cur = q->cur->next;
        }
        cur = SQ()->cur;
    } while (cur != NULL);
    return NULL;
}

/* Unloads the slots of the 0x14/0x16 classes that are not in the NULL-terminated list `keep`: asks
 * ReleaseMapObject to drop the object they were loading and removes them from the queue. */
// 0x80033300
void UnloadUnusedSlots(FileSlot **keep)
{
    SlotQueue *q = SQ();
    FileSlot *cur = q->head;

    q->cur = cur;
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
                    u8 *req = (u8 *)cur->request;
                    s8 obj = (cls == 0x1600) ? req[0x2C] : req[0x30];

                    ReleaseMapObject((u16)obj, 1);
                    UnlinkSlot(MapUpdateQueue[0], cur);
                }
            }
        }
        q = SQ();
        if (q->cur != NULL) {
            q->cur = q->cur->next;
        }
        cur = SQ()->cur;
    } while (cur != NULL);
}

/* The map object of the cell at world position (x, z), NULL when the cell has none. */
// 0x80033758
MapObj *GetMapObjectAtPos(int x, int z)
{
    u32 *cells = (u32 *)OverlayLoadArea;
    u32 obj = cells[(s16)((x >> 15) + ((z >> 15) << 7))] & 0xF;

    return obj == 0xF ? NULL : MAP_OBJ(obj);
}

/* Address of the 8 byte record of the object's table (RayObj.params) that belongs to position (x, z) inside the
 * cell; NULL when the cell has no object. */
// 0x800337C8
u8 *GetObjectRecordAtPos(int x, int z)
{
    u32 *cells = (u32 *)OverlayLoadArea;
    u32 obj = cells[(s16)((x >> 15) + ((z >> 15) << 7))] & 0xF;
    MapObj *o;

    if (obj == 0xF) {
        return NULL;
    }
    o = MAP_OBJ(obj);
    return o->table + o->f218 * ((z & 0x7FFF) >> 9) * 8 + (((u32)x >> 6) & 0x1F8);
}

/* Byte `(msg[3] >> 5)` of the table at 0x680 of the object under (x, z), when the message is of kind 0x15;
 * msg[3] itself for other kinds; 0x20 when there is no message or no object. */
// 0x80033864
int GetObjectTableByteForMessage(const u8 *msg, int x, int z)
{
    MapObj *obj;

    if (msg == NULL) {
        return 0x20;
    }
    if ((msg[3] & 0x1F) != 0x15) {
        return msg[3];
    }
    obj = GetMapObjectAtPos(x, z);
    if (obj == NULL) {
        return 0x20;
    }
    return obj->f680[msg[3] >> 5];
}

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
            MAP_OBJ(obj)->f00 = 0;
            MAP_OBJ(obj)->unit->f0A = 0;
            list[i] = -1;
        }
        slot = FindQueuedSlotForUnit(list[i], 0x1400, &obj);
        if (slot != NULL) {
            keys[n++] = slot;
            MAP_OBJ(obj)->f00 = 0;
            MAP_OBJ(obj)->unit->f0A = 0;
            list[i] = -1;
        }
        slot = FindQueuedSlotForUnit(list[i], 0x1600, &obj);
        if (slot != NULL) {
            keys[n++] = slot;
            MAP_OBJ(obj)->f00 = 0;
            MAP_OBJ(obj)->unit->f0A = 0;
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
        ((s32 *)slot->request)[0] = (s16)cell;
        ((s32 *)slot->request)[1] = 0xFF;
        AppendSlot(queue, slot);
    }
    QueueOverlayCallbackSlot();
}

extern u32 D_800627EC[];         /* [4]: offsets per quarter of the cell */
extern u32 D_800627FC[];         /* [4] */
extern u8 D_800D28B8[];
int GetBlockFloorHeight(void);         /* overlay functions, TODO: names */
int GetBlockCeilingHeight(void);
FileSlot *FindObjectInBox(void *pos, void *list, int a, int b);

/* Picks the vertical offset of a message object (msg[4] * 32 plus an adjustment) from the kind that
 * GetObjectTableByteForMessage reports for the position: halves of the cell (x = a1, z = a2 inside a 0x200 cell) select among two
 * offset tables or add/subtract the position. Messages with bit 2 set in byte 2 are handled by the overlay. */
// 0x800338DC
int GetMessageVerticalOffset(const u8 *msg, int x, int z)
{
    u32 px, pz, base;
    u32 kind;

    if (msg == NULL) {
        return 0;
    }
    if (msg[2] & 4) {
        return GetBlockFloorHeight();
    }
    px = x & 0x1FF;
    pz = z & 0x1FF;
    base = msg[4] << 5;
    kind = GetObjectTableByteForMessage(msg, x, z) & 0xFF;
    switch (kind) {
    case 0x0E: return base + D_800627EC[3 - (pz >> 7)];
    case 0x8E: return base + D_800627EC[pz >> 7];
    case 0x4E: return base + D_800627EC[px >> 7];
    case 0xCE: return base + D_800627EC[3 - (px >> 7)];
    case 0x0F: return base + D_800627FC[3 - (pz >> 7)];
    case 0x8F: return base + D_800627FC[pz >> 7];
    case 0x4F: return base + D_800627FC[px >> 7];
    case 0xCF: return base + D_800627FC[3 - (px >> 7)];
    case 0x0D: return pz < 0x101 ? base + 0x100 : base + 0x80;
    case 0x8D: return pz < 0x101 ? base + 0x80 : base + 0x100;
    case 0x4D: return px < 0x101 ? base + 0x80 : base + 0x100;
    case 0xCD: return px < 0x101 ? base + 0x100 : base + 0x80;
    case 0x85:
    case 0x87: return base - 0x1FF + pz;
    case 0x05:
    case 0x07: return base - pz;
    case 0xC5:
    case 0xC7: return base - px;
    case 0x45:
    case 0x47: return base - 0x1FF + px;
    case 0x84:
    case 0x88: return base - ((0x1FF - pz) >> 1);
    case 0x04:
    case 0x08: return base - (pz >> 1);
    case 0xC4:
    case 0xC8: return base - (px >> 1);
    case 0x44:
    case 0x48: return base - ((0x1FF - px) >> 1);
    case 0x0A: case 0x10: case 0x11:
    case 0x2A: case 0x30: case 0x4A: case 0x50: case 0x51:
    case 0x6A: case 0x70: case 0x86: case 0x8A: case 0x90: case 0x91:
    case 0xAA: case 0xB0: case 0xCA: case 0xD0: case 0xD1: case 0xEA: case 0xF0:
        return base + D_800D28B8[0] - 0x100;
    default:
        return base;
    }
}

/* GetMessageVerticalOffset plus the height of the object that the message points at, when message bit 0 is set and the
 * overlay finds a slot for it. */
// 0x80033ACC
int GetMessageTargetHeight(const u8 *msg, int x, int z)
{
    int y = GetMessageVerticalOffset(msg, x, z);

    if (msg != NULL && (msg[2] & 1)) {
        s32 pos[3];
        MapObj *obj;
        FileSlot *slot;

        pos[0] = x;
        pos[1] = y;
        pos[2] = z;
        obj = GetMapObjectAtPos(x, z);
        if (obj != NULL) {
            slot = FindObjectInBox(pos, obj->req670, 2, 0x400);
            if (slot != NULL) {
                if ((slot->flags & 0xFF00) == 0x1A00) {
                    return y;
                }
                y += *(s16 *)((u8 *)((u32 *)slot->request)[0x38 / 4] + 0x1E);
            }
        }
    }
    return y;
}

/* Offset (byte 5 * 32) of a message, 0x8000 when it is zero or there is no message. */
// 0x80033B94
int GetMessageOffset(const u8 *msg)
{
    int v;

    if (msg == NULL) {
        return 0x8000;
    }
    if (msg[2] & 8) {
        return GetBlockCeilingHeight();
    }
    v = msg[5] << 5;
    return v != 0 ? v : 0x8000;
}

#define CLAMP_CELL(t) ((t) >= 0x200 ? 0x1FF : (t) < 0 ? 0 : (t))

/* Slope of the ground in the cell at (x, z): the cell's record gives a kind, and the height inside the cell
 * (0..0x1FF along x) is limited by a line over z. Kinds 2/3/0x22/0x23/0x42/0x43/0x62/0x63 raise x to the line
 * (max), the same kinds xor 0xC0 and the kinds 0x81/0xC1 lower it (min); 1 and 0x41 are the diagonals. Returns x
 * with its position inside the cell replaced. Other kinds leave x as it is. `rec` NULL = look it up. */
// 0x80033BEC
int GetCellSlopeByZ(const u8 *rec, int x, int z)
{
    int px = x & 0x1FF;
    int pz = z & 0x1FF;
    int s0 = px;
    int t;
    int lo;                      /* 1 = the result is the minimum of x and the line */

    if (rec == NULL) {
        rec = GetObjectRecordAtPos(x, z);
    }
    switch (GetObjectTableByteForMessage(rec, x, z) & 0xFF) {
    case 0x01:
        t = 0x1FF - pz;
        s0 = px < t ? t : px;
        break;
    case 0x41:
        s0 = px < pz ? pz : px;
        break;
    case 0x81:
        s0 = pz < px ? pz : px;
        break;
    case 0xC1:
        t = 0x1FF - pz;
        s0 = t < px ? t : px;
        break;
    case 0x02: t = 0x3FE - pz * 2; lo = 0; goto line;
    case 0x03: t = 0x1FF - (pz >> 1); lo = 0; goto line;
    case 0x22: t = 0x1FF - pz * 2; lo = 0; goto line;
    case 0x23: t = 0xFF - (pz >> 1); lo = 0; goto line;
    case 0x42: t = pz * 2; lo = 0; goto line;
    case 0x43: t = pz >> 1; lo = 0; goto line;
    case 0x62: t = pz * 2 - 0x1FF; lo = 0; goto line;
    case 0x63: t = (pz >> 1) + 0xFF; lo = 0; goto line;
    case 0xC2: t = 0x3FE - pz * 2; lo = 1; goto line;
    case 0xC3: t = 0x1FF - (pz >> 1); lo = 1; goto line;
    case 0xE2: t = 0x1FF - pz * 2; lo = 1; goto line;
    case 0xE3: t = 0xFF - (pz >> 1); lo = 1; goto line;
    case 0x82: t = pz * 2; lo = 1; goto line;
    case 0x83: t = pz >> 1; lo = 1; goto line;
    case 0xA2: t = pz * 2 - 0x1FF; lo = 1; goto line;
    case 0xA3: t = (pz >> 1) + 0xFF; lo = 1; goto line;
    default:
        break;
    line:
        s0 = CLAMP_CELL(t);
        if (lo) {
            s0 = s0 < px ? s0 : px;
        } else {
            s0 = px < s0 ? s0 : px;
        }
        break;
    }
    return (x & -0x200) | s0;
}

/* Like GetCellSlopeByZ, but the limiting line runs over the first coordinate and the result keeps the high bits of
 * the second one: the kinds 2/0x22/0x82/0xA2/3/0x23/0x83/0xA3 raise the position inside the cell (second
 * coordinate) to the line (max), 0x42/0x62/0xC2/0xE2/0x43/0x63/0xC3/0xE3 lower it (min); 1/0xC1 and 0x41/0x81 are
 * the diagonals. */
// 0x80034050
int GetCellSlopeByX(const u8 *rec, int a, int b)
{
    int l = a & 0x1FF;
    int c = b & 0x1FF;
    int s0 = b;
    int t;
    int lo;                      /* 1 = the result is the minimum of c and the line */

    if (rec == NULL) {
        rec = GetObjectRecordAtPos(a, b);
    }
    switch (GetObjectTableByteForMessage(rec, a, b) & 0xFF) {
    case 0x01:
        t = 0x1FF - l;
        s0 = c < t ? t : c;
        break;
    case 0x41:
        s0 = l < c ? l : c;
        break;
    case 0x81:
        s0 = c < l ? l : c;
        break;
    case 0xC1:
        t = 0x1FF - l;
        s0 = t < c ? t : c;
        break;
    case 0x02: t = 0x1FF - (l >> 1); lo = 0; goto line;
    case 0x22: t = 0xFF - (l >> 1); lo = 0; goto line;
    case 0x82: t = l >> 1; lo = 0; goto line;
    case 0xA2: t = (l >> 1) + 0xFF; lo = 0; goto line;
    case 0x03: t = 0x3FE - l * 2; lo = 0; goto line;
    case 0x23: t = 0x1FF - l * 2; lo = 0; goto line;
    case 0x83: t = l * 2; lo = 0; goto line;
    case 0xA3: t = l * 2 - 0x1FF; lo = 0; goto line;
    case 0x42: t = l >> 1; lo = 1; goto line;
    case 0x62: t = (l >> 1) + 0xFF; lo = 1; goto line;
    case 0xC2: t = 0x1FF - (l >> 1); lo = 1; goto line;
    case 0xE2: t = 0xFF - (l >> 1); lo = 1; goto line;
    case 0x43: t = l * 2; lo = 1; goto line;
    case 0x63: t = l * 2 - 0x1FF; lo = 1; goto line;
    case 0xC3: t = 0x3FE - l * 2; lo = 1; goto line;
    case 0xE3: t = 0x1FF - l * 2; lo = 1; goto line;
    default:
        break;
    line:
        s0 = CLAMP_CELL(t);
        if (lo) {
            s0 = s0 < c ? s0 : c;
        } else {
            s0 = c < s0 ? s0 : c;
        }
        break;
    }
    return (b & -0x200) | s0;
}

extern u16 SlopePushStrengths[];         /* slope push strength per step of 10 of the speed */
int IsEnemyDeadOrMissing(int a);        /* overlay function, TODO: name */

/* Ground interaction of an actor: looks at the cell under it and decides the slide (obj+0x20/0x24 halfwords: the
 * push along the cell's slope) and the result code (0: nothing, 5/10/15: edge kinds, -1: too deep below), which is
 * also flagged in the player's flags (bit 0x10000000). `flags` selects the player mode when its high byte is 1. */
// 0x800344E4
int UpdateActorGroundInteraction(u8 *obj, int flags, int speed, int a3)
{
    s16 saved[3];
    s16 out[4];
    u8 *pl;
    u8 tile;
    int h;
    int plr = (flags & 0xFF00) == 0x100;
    int hurt = 0;                /* player flags 0x800002 */
    int air;                     /* more than 0x28 above the ground */
    int fp = 0;
    int s1 = 0;                  /* push strength */
    int res = 0;
    int a0;
    int v;

    if ((speed & 0xFF) >= 0x97) {
        speed = 0x96;
    }
    saved[0] = *(s16 *)(obj + 0x20);
    saved[1] = *(s16 *)(obj + 0x22);
    saved[2] = *(s16 *)(obj + 0x24);
    *(s16 *)(obj + 0x22) = 0;
    if (*(u32 *)(obj + 0x30) == 0) {
        return 0;
    }
    pl = (u8 *)CurrentScene[0]->field38;
    if (plr) {
        hurt = (*(u32 *)(pl + 0x58) & 0x800002) != 0;
    }
    tile = GetObjectTableByteForMessage(*(const u8 **)(obj + 0x30), *(s32 *)obj, *(s32 *)(obj + 8));
    h = GetMessageVerticalOffset(*(const u8 **)(obj + 0x30), *(s32 *)obj, *(s32 *)(obj + 8));
    air = (u32)(*(s32 *)(obj + 4) - h) >= 0x29;
    if (!plr && (u16)IsEnemyDeadOrMissing(a3) == 1) {
        switch (tile) {
        case 0x4E: case 0x0E: case 0x8E: case 0xCE:
            s1 = -0xC6;
            break;
        case 0x0D: case 0x4D: case 0x8D: case 0xCD:
            s1 = -0x5B;
            break;
        }
    }
    if (!(air && !hurt && (s16)s1 == 0)) {
        switch (tile) {
        case 230:
            if (!plr) {
                break;
            }
            /* fall through */
        case 18: case 134: case 140: case 198:
            RotateVectorByAngles(obj + 0x10, (const s16 *)(obj + 0x18), out);
            *(s16 *)(obj + 0x20) = -(out[0] / 2);
            *(s16 *)(obj + 0x24) = -(out[2] / 2);
            break;
        case 10: case 42: case 74: case 106: case 138: case 170: case 202: case 234:
            s1 = SlopePushStrengths[(speed & 0xFF) / 10] >> 1;
            break;
        case 16: case 17: case 80: case 81: case 144: case 145: case 208: case 209:
            s1 = SlopePushStrengths[(speed & 0xFF) / 10];
            break;
        case 7: case 39: case 71: case 103: case 135: case 167: case 199: case 231:
            s1 = -0x84;
            break;
        case 8: case 72: case 136: case 200:
            s1 = -0x3D;
            break;
        case 11: case 75: case 139: case 203:
            s1 = 0x35;
            break;
        case 6:
            fp = 1;
            break;
        default:
            if (plr && CurrentLevelNumber[0] == 0x11 && !air) {
                fp = 1;
            } else {
                *(s16 *)(obj + 0x20) = saved[0];
                *(s16 *)(obj + 0x22) = saved[1];
                *(s16 *)(obj + 0x24) = saved[2];
            }
            break;
        }
    }
    if (plr && fp && !(*(u32 *)(*(u8 **)(pl + 0x64) + 0x30) & 0x10)) {
        *(s16 *)(obj + 0x20) = saved[0];
        *(s16 *)(obj + 0x22) = saved[1];
        *(s16 *)(obj + 0x24) = saved[2];
    }
    if ((s16)s1 != 0) {
        switch (tile & 0xE0) {
        case 0x00:
            *(s16 *)(obj + 0x24) = -s1;
            break;
        case 0x20:
            *(s16 *)(obj + 0x20) = s1;
            *(s16 *)(obj + 0x24) = -s1;
            break;
        case 0x40:
            *(s16 *)(obj + 0x20) = s1;
            break;
        case 0x60:
            *(s16 *)(obj + 0x20) = s1;
            *(s16 *)(obj + 0x24) = s1;
            break;
        case 0x80:
            *(s16 *)(obj + 0x24) = s1;
            break;
        case 0xA0:
            *(s16 *)(obj + 0x20) = -s1;
            *(s16 *)(obj + 0x24) = s1;
            break;
        case 0xC0:
            *(s16 *)(obj + 0x20) = -s1;
            break;
        case 0xE0:
            *(s16 *)(obj + 0x20) = -s1;
            *(s16 *)(obj + 0x24) = -s1;
            break;
        }
    }
    a0 = 0;
    if (plr) {
        a0 = (*(u32 *)(*(u8 **)(pl + 0x64) + 0x30) & 0xA) != 0;
    }
    v = air && !hurt;            /* the player does not stand on it */
    switch (tile) {
    case 0x0C: case 0x11: case 0x51: case 0x8C: case 0x91: case 0xD1:
        if (!(v || a0)) {
            res = 5;
        }
        break;
    case 0x2C:
        if (!(v || a0)) {
            res = 10;
        }
        break;
    case 0x4C:
        if (!(v || a0)) {
            res = 15;
        }
        break;
    case 0x6C:
        if (!((u32)(h + 0x200) < *(u32 *)(obj + 4) && !hurt)) {
            res = -1;
        }
        break;
    }
    if (res != 0) {
        *(u32 *)(pl + 0x58) |= 0x10000000;
    }
    return res;
}

extern u16 SlopeStepLength[];         /* [0]: step length of a slope */
int CreateEffectEmitter(void *pos, int a);                  /* overlay function, TODO: name */
int ApproxDistance3D(const void *obj, void *pos);

/* Step vector of a slope cell: the length (SlopeStepLength, or half of it, depending on the kind of the cell) is
 * stored with signs chosen by the top three bits of the kind into out[0] / out[2]. */
// 0x80034B74
void GetSlopeStepVector(const u8 *rec, const s32 *pos, s16 *out)
{
    u32 kind = GetObjectTableByteForMessage(rec, pos[0], pos[2]);
    int step;

    if ((kind & 0x1F) == 0x0A) {
        step = SlopeStepLength[0] >> 1;
    } else if ((kind & 0x3E) == 0x10) {
        step = SlopeStepLength[0];
    } else {
        step = 0;
    }
    if (step == 0) {
        return;
    }
    switch (kind & 0xE0) {
    case 0x00: out[2] = -step; break;
    case 0x20: out[0] = step; out[2] = -step; break;
    case 0x40: out[0] = step; break;
    case 0x60: out[0] = step; out[2] = step; break;
    case 0x80: out[2] = step; break;
    case 0xA0: out[0] = -step; out[2] = step; break;
    case 0xC0: out[0] = -step; break;
    case 0xE0: out[0] = -step; out[2] = -step; break;
    }
}

/* Looks for the model records (vertex pairs) of the cell under obj whose kind is 0x38/0x3A, and when the object
 * is closer than `range` to the middle of such an edge, counts a hit, changes the kind to 0x30/0x32 and plays
 * the effect at that point. */
// 0x80034D9C
void CheckEdgeModelRecords(const s32 *obj, int range)
{
    MapObj *o = GetMapObjectAtPos(obj[0], obj[2]);
    s32 x, z;
    s32 baseX, baseZ;
    s16 limit = range;
    u8 *rec;

    if (o == NULL) {
        return;
    }
    x = obj[0];
    z = obj[2];
    baseX = ((x >> 15) << 15) + 0x4000;
    baseZ = ((z >> 15) << 15) + 0x4000;
    rec = o->models + ((*(u32 *)(o->f230 + ((z >> 3) & 0xF80) + ((x >> 8) & 0x7C)) >> 4) & 0x1FFF) * 12;
    for (;;) {
        u8 kind = rec[0xB];

        if (kind == 0x38 || kind == 0x3A) {
            s16 *a = o->vertices + *(u16 *)rec * 2;
            s16 *b = o->vertices + *(u16 *)(rec + 4) * 2;
            s32 pos[3];

            pos[0] = ((a[0] + b[0]) >> 1) + baseX;
            pos[1] = (a[1] + b[1]) >> 1;
            pos[2] = o->heights[*(u16 *)rec] + baseZ;
            if (ApproxDistance3D(obj, pos) < limit) {
                (*(u16 *)(rec + 8))++;
                rec[0xB] = kind == 0x3A ? 0x32 : 0x30;
                CreateEffectEmitter(pos, 0x52);
            }
        }
        if (rec[0x16] & 0x80) {
            break;
        }
        rec += 0x18;
    }
}

// 0x80034F74
int IsOnSlopeCellKindA(const void *obj)
{
    return (u16)IsOnSlopeCellKind(obj, 0);
}

// 0x80034F94
int IsOnSlopeCellKindB(const void *obj)
{
    return (u16)IsOnSlopeCellKind(obj, 1);
}

/* Whether the object stands on a cell whose kind is one of the slope kinds 0x0A, 0x11, 0x2A, 0x4A, 0x51, 0x6A,
 * 0x86, 0x8A, 0x8C, 0x91, 0xAA, 0xCA, 0xD1, 0xEA; 0 when it has no cell record or (flag 1) is lying lower than the
 * ground height (obj word 1 unsigned-above it). */
// 0x80034FB4
int IsOnSlopeCellKind(const void *obj, int flag)
{
    const s32 *o = (const s32 *)obj;
    const u8 *rec = (const u8 *)o[0x30 / 4];
    u32 kind;
    u32 height;

    if (rec == NULL) {
        return 0;
    }
    kind = GetObjectTableByteForMessage(rec, o[0], o[2]);
    height = GetMessageVerticalOffset(rec, o[0], o[2]);
    if (o[1] >= 0 && height < (u32)o[1] && (u16)flag == 1) {
        return 0;
    }
    switch (kind & 0xFF) {
    case 0x0A: case 0x11: case 0x2A: case 0x4A: case 0x51: case 0x6A: case 0x86:
    case 0x8A: case 0x8C: case 0x91: case 0xAA: case 0xCA: case 0xD1: case 0xEA:
        return 1;
    default:
        return 0;
    }
}

/* Plays the effect at the position, raised by 0x200. */
// 0x8003513C
int PlayEffectAtPosition(const s32 *pos, int a)
{
    s32 p[3];

    p[0] = pos[0];
    p[1] = pos[1] + 0x200;
    p[2] = pos[2];
    return CreateEffectEmitter(p, (u16)a);
}

/* Plays the sound that is stored in bits 2..5 of the first byte of the second object's record (+ 0x3E). */
// 0x80035184
void PlayObjectRecordSound(const s32 *pos, const void *obj)
{
    const u8 *rec = (const u8 *)((const u32 *)obj)[0x38 / 4];

    if (rec != NULL) {
        PlaySoundAtPosition(pos, ((rec[0] >> 2) & 0xF) + 0x3E);
    }
}

/* Fsm, FsmParams and StateStack are in game.h. */
extern u32 ReactionStateTable[];         /* per reaction: state to switch to, 0 = none */
extern u32 MarkedBitSet[];
extern u32 ScriptSlotList[];
void StartObjectScript(void *pos, u32 a, int b);              /* overlay function, TODO: name */

#define FSM_SWITCH(f, obj, s3, s2)                                   \
    do {                                                             \
        if ((obj)[0x4C / 4] == 0) {                                  \
            *(u16 *)((u8 *)(obj) + 0x50) = (s3);                     \
            (obj)[0x4C / 4] = (f)->w08;                              \
        }                                                            \
        (f)->state = 0xF;                                            \
        (f)->w08 = ReactionStateTable[s2];                                   \
    } while (0)

/* One step of the reaction state machine: pops the last two states, handles the damage that the first one
 * carries (limit from the parameter block, lower energy), plays the effect and switches to the reaction state
 * of the table. Returns 1 when it switched. */
// 0x800351C4
int HitReactionState(Fsm *f, void *pos, u32 *obj, FsmParams *p)
{
    u32 a1, s3, lim, s0;
    u32 s2;

    f->sp--;
    a1 = f->stack[f->sp].value;
    f->sp--;
    s3 = f->stack[f->sp].value;
    if (s3 == 0x19 || s3 == 0x23) {
        f->state = s3;
        return 0;
    }
    s0 = 0;
    if (f->state == 0xD) {
        s0 = 3;
    } else {
        u32 amount;

        lim = ((p->b9 & 0x20) || (MarkedBitSet[0] & 2)) ? p->h16 : p->h18;
        amount = (u16)a1;
        if (amount < (lim >> 1)) {
            if (!(p->b9 & 0x10)) {
                s0 = p->bD;
            }
        } else if ((int)amount < (int)(lim * 3) / 4) {
            if (!(p->b9 & 0x10)) {
                s0 = p->bE;
            }
        } else {
            s0 = p->bF;
        }
        if (s0 & 0x40) {
            if (p->h16 < a1) {
                p->h16 = 0;
            } else {
                p->h16 = p->h16 - a1;
            }
        }
        if (p->b9 & 0x80) {
            u8 c = p->bC;

            if (c != 0 && c < 0x80) {
                StartObjectScript(pos, ScriptSlotList[0], c);
            }
        }
    }
    if (s0 & 0x80) {
        PlayObjectRecordSound((const s32 *)pos, obj);
    }
    s2 = s0 & 0x3F;
    if (s2 == 0) {
        f->state = s3;
        return 0;
    }
    if (ReactionStateTable[s2] == 0) {
        return 0;
    }
    FSM_SWITCH(f, obj, s3, s2);
    return 1;
}

/* Reaction of the actor of the state machine to a hit of strength `amount` with the flags `flags`. */
// 0x80035430
void ReactToHit(Fsm *f, u32 amount, u32 flags)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];
    u32 s2;

    if (f->state == 0x19 || f->state == 0x23 || (u32)(f->state - 0xF) < 5) {
        return;
    }
    if ((u16)amount != 0) {
        if (p->h16 < (u16)amount) {
            p->h16 = 0;
        } else {
            p->h16 = p->h16 - amount;
        }
    }
    s2 = flags & 0x3F;
    if (flags & 0x80) {
        PlayObjectRecordSound((s32 *)obj, obj);
    }
    if (ReactionStateTable[s2] != 0) {
        FSM_SWITCH(f, obj, f->state, s2);
    }
}

void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);
int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);
int ApproxDistance2D(int dx, int dz);
void PlaySoundAtSource(u32 *obj, int a, s16 *slot, int flag);
void StopSourceSoundInSlot(u32 *obj, int a, s16 *slot);
void BreakModelIntoDebris(u32 *obj, u32 a);                 /* overlay function, TODO: name */
extern u32 RenderCameraPosition[], RenderCameraPositionZ[];               /* position of the player */

/* Applies the offsets `y1` / `y2` to the object's height word, plays the effect for each (unless its id is -1),
 * and returns the machine to the state that the object stored (clearing the stored one). Returns 0. */
// 0x80035534
int ApplyHeightOffsetEffects(Fsm *f, int y1, int id1, int y2, int id2)
{
    u32 *obj = (u32 *)f->obj;

    if ((s16)id1 != -1) {
        obj[1] += (s16)y1;
        PlayEffectAtPosition((s32 *)obj, (u16)id1);
        obj[1] -= (s16)y1;
    }
    if ((s16)id2 != -1) {
        obj[1] += (s16)y2;
        PlayEffectAtPosition((s32 *)obj, (u16)id2);
        obj[1] -= (s16)y2;
    }
    f->state = *(u16 *)((u8 *)obj + 0x50);
    f->w08 = obj[0x4C / 4];
    obj[0x4C / 4] = 0;
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Walks the machine of a moving object: reacts to the distance to the player (RenderCameraPosition/F0) with the
 * states 3, 0x19..0x1B, 0x22 and 0x23, plays the sound effects. Returns 2 when the object's cell is empty. */
// 0x80035654
int MovingObjectProximityState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    int e = p->bA == 0xB;
    int dist = ApproxDistance2D(RenderCameraPosition[0] - ((u32 *)obj)[0], RenderCameraPositionZ[0] - ((u32 *)obj)[2]);

    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    switch (f->state) {
    case 0x03:
        *(s16 *)(obj + 0x3E) = -1;
        f->state = p->b13 < 0x80 ? 0x22 : 0x1A;
        break;
    case 0x1A:
        if (dist < 0x2C00) {
            PlaySoundAtSource((u32 *)obj, p->h1A, (s16 *)(obj + 0x3E), e);
            f->state = 0x1B;
        }
        break;
    case 0x19:
    case 0x23:
        StopSourceSoundInSlot((u32 *)obj, -1, (s16 *)(obj + 0x3E));
        f->state = 0x22;
        break;
    case 0x22:
        if (p->b13 >= 0x80) {
            f->state = 0x1A;
        }
        break;
    case 0x1B:
        if (dist > 0x2C00) {
            StopSourceSoundInSlot((u32 *)obj, -1, (s16 *)(obj + 0x3E));
            f->state = 0x1A;
        }
        break;
    default:
        break;
    }
    return 0;
}

/* Calls the overlay for the attached effect if byte 0xC is a valid id, clears the first word of the parameters
 * and sets byte 0x13 to 0x7F. Returns 2. */
// 0x800357D8
s32 EffectDoneState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];

    if (p->bC != 0 && p->bC < 0x80) {
        StartObjectScript(obj, ScriptSlotList[0], p->bC);
    }
    p->w0 = 0;
    p->b13 = 0x7F;
    return 2;
}

/* Once the machine is in state 0xF, plays the effect of byte 0xC and marks it used (0xFF); then runs
 * CountdownState. */
// 0x80035844
int PlayStoredEffectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];

    if (f->state == 0xF && p->bC != 0 && p->bC < 0x80) {
        StartObjectScript(obj, ScriptSlotList[0], p->bC);
        p->bC = 0xFF;
    }
    return (s16)CountdownState(f, obj, p, obj, 5, 1);
}

// 0x800358F8
int ReleaseObjectEffectDoneState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    return (s16)EffectDoneState(f);
}

// 0x80035940
int ClearEffectByteState(Fsm *f)
{
    FsmParams *p = (FsmParams *)((u32 *)f->obj)[0x34 / 4];

    p->bC = 0xFF;
    return (s16)PlayStoredEffectState(f);
}

void ApplyAreaDamage(Fsm *f, u32 *obj, int a, int b, int c);      /* overlay functions, TODO: names */
void ApplyHit(void *who, Fsm *f, int a, int b);

/* The reaction handlers below play an effect for the object of the machine, hand the object to the overlay and
 * return the new state of the machine (func at 0x800357D8). */

// 0x80035974
int ReactionEffectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    PlayEffectAtPosition((s32 *)obj, 0x41);
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x800359E4
int PlayEffect17State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    PlayEffectAtPosition((s32 *)obj, 0x17);
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

// 0x80035A54
int ReleaseObjectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    return (s16)EffectDoneState(f);
}

// 0x80035A9C
int PlayEffects40And42State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x40);
    PlayEffectAtPosition((s32 *)obj, 0x42);
    ApplyAreaDamage(f, obj, 0xA00, 0x14, 0);
    return (s16)EffectDoneState(f);
}

/* Like PlayEffects40And42State, but hands the level (scene object) to the overlay together with a duration taken from the
 * level (half of byte 0x26 of its record at 0x64, or half of the halfword 0xF6 of the record behind word 0x4C), at
 * least 1. */
// 0x80035B1C
int ReactionLevelDurationState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u32 *level = (u32 *)CurrentScene[0]->field38;
    u32 who;
    u32 time;

    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x40);
    PlayEffectAtPosition((s32 *)obj, 0x42);
    if (level[0x4C / 4] == 0) {
        time = *(u8 *)(level[0x64 / 4] + 0x26) >> 1;
        who = (u32)CurrentScene[0];
    } else {
        time = *(u16 *)(((u32 *)level[0x4C / 4])[0x38 / 4] + 0xF6) >> 1;
        who = level[0x4C / 4];
    }
    if (time == 0) {
        time = 1;
    }
    ApplyHit((void *)who, f, time, 5);
    return (s16)EffectDoneState(f);
}

// 0x80035C04
int PlayEffect41State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    ((FsmParams *)obj[0x34 / 4])->bC = 0xFF;
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x41);
    ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
    return (s16)EffectDoneState(f);
}

u32 GetGroundDistanceShifted(u32 *obj, u32 *level);                   /* overlay function, TODO: name */
void StopSourceSound(const void *pos, int sound);

#define FSM_RESTORE(f, obj)                                          \
    do {                                                             \
        (f)->state = *(u16 *)((u8 *)(obj) + 0x50);                   \
        (f)->w08 = (obj)[0x4C / 4];                                  \
        (obj)[0x4C / 4] = 0;                                         \
        StartObjectModelEffect((f), (obj), (obj), 0);                         \
    } while (0)

/* When the object is within 0xA00 of the level's focus, asks the overlay for the effect (duration depends on the
 * pause bit of MarkedBitSet), then returns the machine to the state that the object stored. */
// 0x80035C8C
int NearFocusEffectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u32 *level = (u32 *)CurrentScene[0]->field38;

    if (GetGroundDistanceShifted(obj, level) < 0xA00) {
        if (!(MarkedBitSet[0] & 2)) {
            ApplyHit((void *)CurrentScene[0], NULL, 5, 0xC);
        } else {
            ApplyHit((void *)level[0x4C / 4], NULL, 5, 5);
        }
    }
    FSM_RESTORE(f, obj);
    return 0;
}

/* Burst of effects around the object: the sound 0x1A and the effect 0x19 at the four sides (x +-0x400, z +-0x400). */
// 0x80035D80
int EffectBurstState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    StopSourceSound(obj, -1);
    BreakModelIntoDebris(obj, obj[0x38 / 4]);
    PlayEffectAtPosition((s32 *)obj, 0x40);
    PlayEffectAtPosition((s32 *)obj, 0x42);
    PlayEffectAtPosition((s32 *)obj, 0x1A);
    obj[0] += 0x400;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[0] -= 0x800;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[0] += 0x400;
    obj[2] += 0x400;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[2] -= 0x800;
    PlayEffectAtPosition((s32 *)obj, 0x19);
    obj[2] += 0x400;
    return (s16)EffectDoneState(f);
}

/* State 0xF: picks a random delay (0x14..0x53) and waits in state 0x11; when it has run down, plays the effect
 * and hands the object to the overlay. Otherwise just runs StartObjectModelEffect. */
// 0x80035E74
int RandomDelayState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    s16 *timer = (s16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        *timer = (GetRandomNumber() & 0x3F) + 0x14;
        f->state = 0x11;
    } else if (f->state == 0x11) {
        (*(u16 *)timer)--;
        if (*timer <= 0) {
            BreakModelIntoDebris(obj, obj[0x38 / 4]);
            PlayEffectAtPosition((s32 *)obj, 0x41);
            ApplyAreaDamage(f, obj, 0x600, 0xA, 0);
            return (s16)EffectDoneState(f);
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* State 0xF: sets the timer to 0x1000 and goes to 0x10; there it counts the timer down by 0x40, and when it is
 * used up clears bit 4 of byte 9 of the parameters and restores the stored state. */
// 0x80035F6C
int LongTimerState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];
    s16 *timer = (s16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        *timer = 0x1000;
        f->state = 0x10;
    }
    if (f->state == 0x10) {
        *(u16 *)timer -= 0x40;
        if (*timer <= 0) {
            p->b9 &= 0xEF;
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}


/* Countdown state of a reaction: state 0xF loads the timer (obj+0x3E) with `timer` and goes to 0x11; while the
 * timer runs it jitters the object by up to +-0x20 in x and z (the offset vector goes to StartObjectModelEffect). When it
 * runs out, `flag` set = hand obj2 to the overlay and run the state function, else restore the stored state. */
// 0x80036010
int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag)
{
    s16 offset[3];
    u16 *t = (u16 *)((u8 *)obj + 0x3E);

    offset[0] = 0;
    offset[1] = 0;
    offset[2] = 0;
    if (f->state == 0xF) {
        *t = (u16)timer;
        f->state = 0x11;
    }
    if (f->state == 0x11) {
        (*t)--;
        if ((s16)*t > 0) {
            offset[0] = (GetRandomNumber() & 0x3F) - 0x20;
            offset[2] = (GetRandomNumber() & 0x3F) - 0x20;
        } else if ((u16)flag != 0) {
            BreakModelIntoDebris(obj2, obj[0x38 / 4]);
            return (s16)EffectDoneState(f);
        } else {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj2, offset);
    return 0;
}

// 0x8003612C
int ShortCountdownState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    return (s16)CountdownState(f, obj, (FsmParams *)obj[0x34 / 4], obj, 0xF, 0);
}

// 0x80036164
int PlayEffect12State(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;

    ApplyHeightOffsetEffects(f, 0, 0x12, 0, -1);
    ApplyAreaDamage(f, obj, 0xA00, 0x14, 0);
    return (s16)ReleaseObjectEffectDoneState(f);
}

// 0x800361D4
int PlayEffect13State(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0, 0x13, 0, -1);
}

// 0x80036208
int PlayEffect11State(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0, 0x11, 0x300, 4);
}

// 0x8003623C
int PlayEffect5State(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0, 5, 0, -1);
}

// 0x80036270
int PlayEffect4CState(Fsm *f)
{
    return (s16)ApplyHeightOffsetEffects(f, 0x300, 0x4C, 0, -1);
}

/* Sets the wait time (0x40) of the machine from the parameter byte 0x13: 0x3C plus a random part below
 * (b13 * 60 - 128) / 3, nothing random for 0xFF. */
// 0x80036578
void SetRandomWaitTime(Fsm *f, FsmParams *p)
{
    int range = (p->b13 * 60 - 0x80) / 3;
    int extra = 0;

    if (p->b13 != 0xFF && (s16)range > 0) {
        extra = (u16)GetRandomNumber() % (u16)range;
    }
    *(u16 *)((u8 *)f + 0x40) = 0x3C + extra;
}

// 0x80036A68
int PlayEffect1BState(Fsm *f)
{
    ApplyHeightOffsetEffects(f, 0, 0x1B, 0, -1);
    return (s16)ReleaseObjectEffectDoneState(f);
}

// 0x80036F70
int StartObjectMove(Fsm *f, const u16 *v, int timer)
{
    u8 *obj = f->obj;

    *(u16 *)(obj + 0x3E) = timer;
    *(u16 *)(obj + 0x18) = v[0];
    *(u16 *)(obj + 0x1A) = v[1];
    *(u16 *)(obj + 0x1C) = v[2];
    f->w08 = (u32)TwoPhaseState;
    return (s16)TwoPhaseState(f);
}

// 0x80037068
int StartRollQuarterBackSlow(Fsm *f)
{
    return (s16)StartRolling(f, -0x400, -0x3C);
}

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);
void PlayEffectSound14(void);
int IsKindInEffectRange(int a);
void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */
extern u16 PadButtons[], D_80082B7E[];

/* Two-phase state function: state 0xF starts the sounds and goes to 0x11; in 0x11 asks the overlay (which fills
 * `out`) and, while it reports nothing, counts the timer (obj+0x3E) down; when it has run out restores the stored
 * state and plays the last sound. Then runs StartObjectModelEffect. Returns 0. */
// 0x80036C64
int TwoPhaseState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 out[2];
    u16 *timer = (u16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        f->state = 0x11;
        PlayObjectSoundByKind(obj, obj, 0);
        PlayObjectSoundByKind(obj, obj, 1);
    }
    if (f->state == 0x11) {
        MoveActorWithoutCollision(f, obj, obj, out);
        if (out[0] == 0) {
            (*timer)--;
            if ((s16)*timer <= 0) {
                f->state = *(u16 *)((u8 *)obj + 0x50);
                f->w08 = obj[0x4C / 4];
                obj[0x4C / 4] = 0;
                PlayObjectSoundByKind(obj, obj, 2);
            }
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Starts the rolling state: stores the wait time, turns the object's direction (halfword 0x12) by `turn`, sets
 * RollingObjectState as the state function and starts the sound; marks the slot as class 0x1A when the parameters name
 * a used effect. Returns the result of RollingObjectState. */
// 0x80036FCC
int StartRolling(Fsm *f, int turn, int wait)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];

    *(u16 *)(obj + 0x40) = wait;
    *(u16 *)(obj + 0x3E) = (*(u16 *)(obj + 0x12) + turn) & 0xFFF;
    f->w08 = (u32)RollingObjectState;
    PlayObjectSoundByKind(obj, obj, 0);
    if ((u16)IsKindInEffectRange(p->b8)) {
        ((FileSlot *)f)->flags = (u8)((FileSlot *)f)->flags | 0x1A00;
    }
    return (s16)RollingObjectState(f);
}

// 0x800371A8
void PlayRollingSound(void)
{
    u8 scene = CurrentLevelNumber[0];

    if (scene == 2 || scene == 9) {
        if (!(PadButtons[0] & D_80082B7E[0])) {
            PlayEffectSound14();
            ChangeSpawnKindWithFade(0);
        }
    }
}

/* State function of a rolling object: runs PlayRollingSound, in state 0xF starts StartRolling and remembers `next`
 * as the pending argument, in 0xF/0x11 follows the ground (height word) and runs RollingObjectState; in other states
 * only StartObjectModelEffect. Returns 0. */
// 0x80037210
int RollingFollowState(Fsm *f, u32 next)
{
    u32 *obj = (u32 *)f->obj;

    PlayRollingSound();
    if (f->state == 0xF) {
        StartRolling(f, 0x1000, 0x14);
        f->w08 = next;
    } else if (f->state != 0x11) {
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    }
    obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
    RollingObjectState(f);
    return 0;
}

// 0x800372D0
int RollingFollowStateEntry(Fsm *f)
{
    return (s16)RollingFollowState(f, (u32)RollingFollowStateEntry);
}

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */
void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);
extern u32 ObjectQueue[];

/* Rolling object: state 0xF picks the turn direction from the sign of the wait value (+-4) and starts the
 * sounds; state 0x11 turns the object by obj+0x40 per frame until it points at the target direction (obj+0x3E),
 * then goes to 0x12 for class 0x1A slots or restores the stored state; state 0x12 asks the overlay twice with a
 * limit of 0x600 and restores the state (class 0x19) when neither finds anything. Returns 0. */
// 0x80036D68
int RollingObjectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 *dir = (u16 *)((u8 *)obj + 0x12);
    s16 step = *(s16 *)((u8 *)obj + 0x40);
    s32 limit[3];

    if (f->state == 0xF || f->state == 0x11) {
        if (f->state == 0xF) {
            int d = *(s16 *)dir;

            f->state = 0x11;
            if (step != 0) {
                d += step > 0 ? 4 : -4;
            }
            *dir = d;
            *dir &= 0xFFF;
            PlayObjectSoundByKind(obj, obj, 0);
            PlayObjectSoundByKind(obj, obj, 1);
        }
        {
            int diff, absstep;

            *dir = (*dir + *(u16 *)((u8 *)obj + 0x40)) & 0xFFF;
            diff = *dir - *(s16 *)((u8 *)obj + 0x3E);
            if (diff < 0) {
                diff = -diff;
            }
            absstep = step < 0 ? -step : step;
            if (!(absstep < diff)) {
                PlayObjectSoundByKind(obj, obj, 2);
                *dir = *(u16 *)((u8 *)obj + 0x3E);
                if ((((FileSlot *)f)->flags & 0xFF00) == 0x1A00) {
                    f->state = 0x12;
                } else {
                    f->state = *(u16 *)((u8 *)obj + 0x50);
                    f->w08 = obj[0x4C / 4];
                    obj[0x4C / 4] = 0;
                }
            }
        }
    } else if (f->state == 0x12) {
        limit[0] = 0x600;
        limit[1] = 0x600;
        limit[2] = 0x600;
        if (FindObjectNearPoint(obj, GameSlotQueue[0], limit) == 0 && FindObjectNearPoint(obj, ObjectQueue[0], limit) == 0) {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
            ((FileSlot *)f)->flags = (u8)((FileSlot *)f)->flags | 0x1900;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Falling object: state 0xF starts the fall (vertical speed word 0x22 = 0xC0, 6 frames); each frame the overlay
 * reports in `out` whether it hit something; the object turns by 0x5A, and when it reaches the ground (height of
 * the cell not below it) or the overlay says 2, it stops and goes to state 0x12; otherwise the speed decreases
 * (limit -0x180) and a counter runs out into an effect. State 0x12 restores the stored state. */
// 0x80036AB4
int FallingObjectState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 out[2];
    int ground = 0;
    u16 *speed = (u16 *)((u8 *)obj + 0x22);
    u16 *timer = (u16 *)((u8 *)obj + 0x3E);

    if (f->state == 0xF) {
        *speed = 0xC0;
        f->state = 0x11;
        *timer = 6;
    } else if (f->state == 0x12) {
        f->state = *(u16 *)((u8 *)obj + 0x50);
        f->w08 = obj[0x4C / 4];
        obj[0x4C / 4] = 0;
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    } else if (f->state != 0x11) {
        StartObjectModelEffect(f, obj, obj, 0);
        return 0;
    }
    MoveActorWithCollision(f, obj, obj, out);
    if (obj[0x30 / 4] != 0) {
        ground = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
        if (!(ground < (s32)obj[1])) {
            out[0] = 2;
        }
    }
    *(u16 *)((u8 *)obj + 0x12) = (*(u16 *)((u8 *)obj + 0x12) + 0x5A) & 0xFFF;
    if (out[0] == 2) {
        *speed = 0;
        obj[1] = ground;
        f->state = 0x12;
    } else {
        *speed -= 0x2A;
        if ((s16)*speed < -0x180) {
            *speed = -0x180;
        }
    }
    (*timer)--;
    if ((s16)*timer <= 0) {
        BreakModelIntoDebris(obj, obj[0x38 / 4]);
        PlayEffectAtPosition((s32 *)obj, 0x41);
        return (s16)EffectDoneState(f);
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Rolling object that sinks 0x66 below its height and rises again: state 0xF stores the target (obj+0x3E) and
 * drops the object by 0x600; in 0x11 it rises by 0x11 per frame until the target is reached, then restores the
 * stored state. */
// 0x800372FC
int SinkAndRiseState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    s16 *target = (s16 *)((u8 *)obj + 0x3E);

    PlayRollingSound();
    if (f->state == 0xF) {
        s32 y = obj[1];

        *target = y - 0x66;
        f->state = 0x11;
        obj[1] = y - 0x600;
    } else if (f->state == 0x11) {
        obj[1] += 0x11;
        if (!((s32)obj[1] < *target)) {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* The opposite: state 0xF goes to 0x12 with the target 0x66 above; in 0x12 the speed (halfword 0x10) drops by 10 and the
 * object rises 0x11 while it is below the target; below -0x238 the stored state is restored. */
// 0x800373D4
int RiseAndSinkState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    u16 *speed = (u16 *)((u8 *)obj + 0x10);

    PlayRollingSound();
    if (f->state == 0xF) {
        f->state = 0x12;
        *(u16 *)((u8 *)obj + 0x3E) = obj[1] + 0x66;
    } else if (f->state == 0x12) {
        *speed -= 0xA;
        if (!(*(s16 *)((u8 *)obj + 0x3E) < (s32)obj[1])) {
            obj[1] += 0x11;
        }
        if ((s16)*speed < -0x238) {
            f->state = *(u16 *)((u8 *)obj + 0x50);
            f->w08 = obj[0x4C / 4];
            obj[0x4C / 4] = 0;
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Start of a move by (x, y, z) over `timer` frames. */
// 0x800374C0
int StartMoveBy(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = -16;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x800374F8
int StartMovePlusZ(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = 16;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x80037530
int StartMovePlusX(Fsm *f)
{
    u16 v[3];

    v[0] = 16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x80037568
int StartMoveMinusX(Fsm *f)
{
    u16 v[3];

    v[0] = -16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x20);
}

// 0x800375A0
int StartMoveMinusZ(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = -16;
    return (s16)StartObjectMove(f, v, 0x40);
}

// 0x800375D8
int StartMovePlusZSecond(Fsm *f)
{
    u16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = 16;
    return (s16)StartObjectMove(f, v, 0x40);
}

// 0x80037610
int StartMovePlusXSecond(Fsm *f)
{
    u16 v[3];

    v[0] = 16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x40);
}

// 0x80037648
int StartMoveMinusXSecond(Fsm *f)
{
    u16 v[3];

    v[0] = -16;
    v[1] = 0;
    v[2] = 0;
    return (s16)StartObjectMove(f, v, 0x40);
}

/* Start of a turn by the angle over the given time. */
// 0x80037090
int StartTurnOverTime(Fsm *f)
{
    return (s16)StartRolling(f, 0x400, 0x3C);
}

// 0x800370B8
int StartRollQuarterBackFast(Fsm *f)
{
    return (s16)StartRolling(f, -0x400, -0x12);
}

// 0x800370E0
int StartRollQuarterFast(Fsm *f)
{
    return (s16)StartRolling(f, 0x400, 0x12);
}

// 0x80037108
int StartRollHalfFast(Fsm *f)
{
    return (s16)StartRolling(f, 0x800, 0x12);
}

// 0x80037130
int StartRollHalfSlow(Fsm *f)
{
    return (s16)StartRolling(f, 0x800, 0x3C);
}

// 0x80037158
int StartRollHalfBackFast(Fsm *f)
{
    return (s16)StartRolling(f, -0x800, -0x12);
}

// 0x80037180
int StartRollHalfBackSlow(Fsm *f)
{
    return (s16)StartRolling(f, -0x800, -0x3C);
}

/* Whether the mode bits EffectModeBits allow the effect: 0 = never, 2 = unless the area variant is 2, else always. */
// 0x80037680
int IsEffectEnabledByMode(void)
{
    u32 mode = EffectModeBits[0] & 3;

    if (mode == 0) {
        return 0;
    }
    if (mode == 2) {
        return AreaVariant[0] != 2;
    }
    return 1;
}

FileSlot *RewindListCursor(u32 cursor);                       /* (exe_small.c takes the cursor struct) */
void StartMusic(int mode, void *music);
void SetEffectMode(int a);
void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */
void UpdateHelperObject(void);
void FreeHelperObject(void);
void CreateMuzzleFlash(u32 *obj, int a);
void EndMuzzleFlash(u32 *obj);
extern u32 VisibleObjectList[];
extern u32 SteeringInputMask[];
extern u32 D_800D29B4[];
extern u16 D_80069E82;
extern u16 D_80069E84;

/* Main state function of the player's special moves (state 0xF starts, 0x11 runs, 0x12 waits for the end):
 * flagA = the move may be cancelled by the ground, flagB = the reverse variant. Returns 2 when the move has ended
 * (the machine is done), 0 otherwise. `next` is the state function to continue with (kept in word 8). */
// 0x800376DC
int SpecialMoveState(Fsm *f, u32 flagA, u32 flagB, u32 next)
{
    u32 *obj = (u32 *)f->obj;
    u16 *h1C = (u16 *)((u8 *)obj + 0x1C);
    u16 *timer = (u16 *)((u8 *)obj + 0x3E);
    u16 a = flagA;
    u16 b = flagB;
    u16 out[2];
    int dy, limit;

    PlayRollingSound();
    if (f->state == 0x11) {
        goto run;
    }
    if (f->state == 0xF) {
        u16 *flags;
        u32 *scene;
        FileSlot *slot;

        f->w08 = next;
        if (b == 1) {
            SetEffectMode(0);
        }
        flags = (u16 *)(obj[0x38 / 4] + 2);
        *flags |= 0x100;
        flags = (u16 *)(obj[0x38 / 4] + 2);
        *flags &= 0xFDFF;
        scene = (u32 *)CurrentScene[0]->field38;
        scene[0x58 / 4] &= 0xFFEFFFFF;
        if ((u16)IsEffectEnabledByMode() == 1) {
            ReplaceHelperObject(obj);
        }
        if ((EffectModeBits[0] & 3) != 0 && a != 0) {
            *timer = 0x28;
            f->state = 0x12;
            goto call;
        }
        slot = RewindListCursor(VisibleObjectList[0]);
        if (slot != NULL) {
            slot->state = 0x1F;
        }
        goto begin;
    } else if (f->state == 0x12) {
        obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
        if ((u16)IsEffectEnabledByMode() == 1) {
            UpdateHelperObject();
        }
        (*timer)--;
        if ((s16)*timer > 0) {
            goto call;
        }
        goto begin;
    } else {
        goto call;
    }

begin:
    CreateMuzzleFlash(obj, 1);
    *timer = 0x3C;
    f->state = 0x11;
    {
        int mode = EffectModeBits[0] & 3;

        StartMusic(mode == 1 ? 2 : mode == 2 ? 1 : 0, SteeringInputMask);
    }
run:
    dy = 0x12;
    limit = 0x199;
    SteeringInputMask[0] = 4;
    if (b != 0) {
        dy = -0x12;
    }
    if (a == 0 && b == 0) {
        limit = 0x200;
    }
    *h1C += dy;
    if ((s16)*h1C > limit) {
        *h1C = limit;
    } else if ((s16)*h1C < -limit) {
        *h1C = -limit;
    }
    D_80069E82 = *h1C;
    MoveActorWithoutCollision(f, obj, obj, out);
    if ((u16)IsEffectEnabledByMode() == 1) {
        UpdateHelperObject();
    }
    if ((s16)*timer > 0) {
        (*timer)--;
    }
    if (a == 0 && (s16)*timer <= 0) {
        goto finish;
    }
    if (obj[0x30 / 4] != 0) {
        obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
        goto call;
    }
finish:
    EndMuzzleFlash(obj);
    if ((u16)IsEffectEnabledByMode() == 1) {
        FreeHelperObject();
    }
    if (a != 0) {
        ChangeSpawnKindWithFade(0);
    } else if (b == 0) {
        FileSlot *slot = RewindListCursor(VisibleObjectList[0]);

        if (slot != NULL) {
            u32 *dst;

            slot->state = 0x1B;
            dst = (u32 *)slot->request;
            dst[0] = obj[0];
            dst[1] = obj[1];
            dst[2] = obj[2];
        }
    }
    StartObjectModelEffect(f, obj, obj, 0);
    return 2;
call:
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

// 0x80037AE4
int SpecialMoveStateA(Fsm *f)
{
    return (s16)SpecialMoveState(f, 1, 0, (u32)SpecialMoveStateA);
}

// 0x80037B14
int SpecialMoveStateB(Fsm *f)
{
    return (s16)SpecialMoveState(f, 0, (D_800D29B4[0] & 0x10) ? 0 : 1, (u32)SpecialMoveStateB);
}

/* Wandering state function: random wait (0x46..0x85, either sign) in state 0xF, then in 0x15 (and 5/0xE) turns
 * the object by half the counter per frame while the counter runs to zero (random jitter below 0x100 when it
 * returns from the stack states 5/0xE), and restores the stored state when it reaches 0. Returns 0. */
// 0x80037B64
int WanderingState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    s16 *counter = (s16 *)((u8 *)obj + 0x3E);

    switch (f->state) {
    case 0xE:
    case 5:
        goto pop;
    case 0xF: {
        u32 r = GetRandomNumber();
        s16 v = (r & 0x3F) + 0x46;

        *counter = v;
        if (r & 1) {
            *counter = -v;
        }
        f->state = 0x15;
        goto turn;
    }
    case 0x15:
        goto turn;
    default:
        goto call;
    }
pop:
    f->sp -= 2;
    f->state = f->stack[f->sp].value;
    {
        int t = *counter;

        if ((t < 0 ? -t : t) < 0x100) {
            u32 r = GetRandomNumber();

            t = *counter;
            if (t == 0) {
                *counter = 0;
            } else if (t > 0) {
                *counter = t + (r & 0xF);
            } else {
                *counter = t - (r & 0xF);
            }
        }
    }
turn:
    *(u16 *)((u8 *)obj + 0x12) = (*(u16 *)((u8 *)obj + 0x12) + (*counter / 2)) & 0xFFF;
    if (*counter != 0) {
        if (*counter < 0) {
            (*counter)++;
            if (*counter > 0) {
                *counter = 0;
            }
        } else {
            (*counter)--;
            if (*counter < 0) {
                *counter = 0;
            }
        }
        if (*counter != 0) {
            goto call;
        }
    }
    f->state = *(u16 *)((u8 *)obj + 0x50);
    f->w08 = obj[0x4C / 4];
    obj[0x4C / 4] = 0;
call:
    StartObjectModelEffect(f, obj, obj, 0);
    return 0;
}

/* Reaction of a standing object: depending on the state (3, 5, 0xD, 0xE, 0x19, 0x1A, 0x23) goes on to
 * the state function HitReactionState or to the states 0x19/0x1A/0x1B/0x23 by the energy byte (0x13, >= 0x80 = dead)
 * and the parameter bit 2 of byte 9; keeps the object on the ground when `ground` is set. Returns 2 for an empty
 * cell, 0 otherwise. */
// 0x80037D74
int StandingReactionState(Fsm *f, u32 ground, u32 unused)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];
    u16 run = 1;

    if ((((u32 *)OverlayLoadArea)[*(s16 *)((u8 *)obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    switch (f->state) {
    case 3:
        if (p->b13 < 0x80) {
            run = 0;
            f->state = (p->b9 & 4) ? 0x23 : 0x19;
            ground = 0;
        } else {
            f->state = 0x1B;
        }
        break;
    case 0x19:
        run = 0;
        /* fall through */
    case 0x23:
        ground = 0;
        if (p->b13 >= 0x80) {
            f->state = 0x1B;
        }
        break;
    case 0x1A:
        f->state = 0x1B;
        break;
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, obj, p);
        break;
    default:
        break;
    }
    if ((u16)ground != 0 && obj[0x30 / 4] != 0) {
        obj[1] = GetMessageVerticalOffset((u8 *)obj[0x30 / 4], obj[0], obj[2]);
    }
    if (run) {
        StartObjectModelEffect(f, obj, obj, 0);
    }
    return 0;
}

// 0x80037EEC
int StandingReactionStateA(Fsm *f)
{
    return (s16)StandingReactionState(f, 0, 0);
}

// 0x80037F14
int StandingReactionStateB(Fsm *f)
{
    return (s16)StandingReactionState(f, 1, 0);
}

// 0x80037F3C
int StandingReactionStateC(Fsm *f)
{
    return (s16)StandingReactionState(f, 1, 1);
}

extern u32 GameSlotList[], D_800D2AB4[];
extern u32 D_80069E88;

// 0x800384BC
int HitReactionEntryState(Fsm *f)
{
    u32 *obj = (u32 *)f->obj;
    FsmParams *p = (FsmParams *)obj[0x34 / 4];

    if (f->state == 5) {
        if ((u16)HitReactionState(f, obj, obj, p) != 0) {
            p->b13 = 0x7F;
            *(u16 *)((u8 *)obj + 0x50) = 0x19;
        }
    }
    return (s16)StandingReactionStateA(f);
}

/* Puts every slot of class 0x300 of the queue whose object's effect byte is 0x66/0x67 and which is dead (byte 0x13
 * >= 0x80) into state 0x1C, keeping the old state on its stack. */
// 0x800387B8
void SetDeadSlotsToHitState(SlotQueue *q)
{
    FileSlot *node = q->head;

    q->cur = node;
    while (node != NULL) {
        if ((node->flags & 0xFF00) == 0x300) {
            FsmParams *p = (FsmParams *)((u32 *)node->request)[0x34 / 4];

            if ((u8)(p->b8 - 0x66) < 2 && p->b13 >= 0x80 && node->state != 0x1C) {
                Fsm *m = (Fsm *)node;

                *(u32 *)&m->stack[m->sp] = m->state;
                m->sp++;
                node->state = 0x1C;
            }
        }
        if (q->cur != NULL) {
            q->cur = q->cur->next;
        }
        node = q->cur;
    }
}

// 0x80038888
void SetAllObjectsDeadHitState(void)
{
    u16 i;

    for (i = 0; i < WorldObjectCount[0]; i++) {
        SetDeadSlotsToHitState((SlotQueue *)MAP_OBJ(i)->req670);
    }
    SetDeadSlotsToHitState((SlotQueue *)GameSlotList[0]);
    SetDeadSlotsToHitState((SlotQueue *)D_800D2AB4[0]);
}

/* Empty debug function of the original: the arguments are not used, only two countdown loops of the original
 * remain (they delay by a few iterations). */
// 0x80038930
void EmptyDebugFunc(int a0, int a1, int a2, int a3, int a4)
{
    volatile int n;

    n = a4;
    while ((s16)n > 0) {
        n--;
    }
    n = a3;
    while ((s16)n > 0) {
        n--;
    }
}

// 0x80038974
void CallEmptyDebugFunc(u8 *obj, int a1)
{
    u8 *rec = *(u8 **)(*(u8 **)(obj + 0x228) + 4);

    D_80069E88 = 0;
    EmptyDebugFunc(a1, *(s32 *)(obj + 0x248), *(s32 *)(obj + 0x24C), *(u16 *)(rec + 0x5A), *(u16 *)(rec + 0x5C));
}

// 0x800389C4
void SetDebugObject(u8 *who, int a1)
{
    if (who != NULL) {
        D_80069E88 = (u32)who;
    } else {
        who = (u8 *)D_80069E88;
    }
    if (who != NULL) {
        u8 *rec = *(u8 **)(who + 4);
        u8 *base = rec + *(u32 *)rec;

        EmptyDebugFunc(a1, (s32)(base + *(u32 *)(rec + 0x28)), (s32)(base + *(u32 *)(rec + 0x2C)), *(u16 *)(rec + 0x5A), *(u16 *)(rec + 0x5C));
    }
}

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);
void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */
extern char D_80023F44[], D_80023F50[], D_80023F68[];

#define MSG_HOST(holder) ((u32 *)((u32 *)((u32 *)(holder))[0x38 / 4])[0x10 / 4])
#define HOST_REC(host, idx) ((u8 *)((u32 *)(host))[0x24C / 4] + (idx) * 28)

// 0x80038F44
void ResetActorRecordState(void *a)
{
    u8 *obj = a;
    s16 n;
    u16 i;

    UpdateLevelState(obj);
    n = *(s16 *)(*(u8 **)(*(u8 **)(obj + 0x228) + 4) + 0x5C);
    if (n > 0) {
        i = n - 1;
        for (;;) {
            s16 prev;

            CreateActorFromRecord(D_800D2AB4[0], obj, i);
            prev = i;
            i = prev - 1;
            if (!(prev > 0)) {
                break;
            }
        }
    }
}

/* Message: adds msg[2] to the energy byte (13) of record msg[1] of the host; when that brings a live record
 * (< 0x80) over the limit... i.e. kills it: a record with an actor gets state 0x1A, one without is cleared via
 * CreateActorFromRecord. Always returns 3. */
// 0x80038FE4
int HandleAddEnergyMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F44)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    old = rec[0x13];
    rec[0x13] = old + msg[2];
    actor = *(FileSlot **)rec;
    if (rec[0x13] < 0x80) {
        return 3;
    }
    if (old < 0x80) {
        if (actor == NULL) {
            CreateActorFromRecord(D_800D2AB4[0], (u8 *)host, msg[1]);
            return 3;
        }
        actor->state = 0x1A;
    }
    return 3;
}

/* The opposite message: subtracts; a dead record that gets back to life (< 0x80) gets the state 0x19, or 0x23
 * when bit 2 of byte 9 is set. Always returns 3. */
// 0x800390B8
int HandleSubEnergyMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F50)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    old = rec[0x13];
    actor = *(FileSlot **)rec;
    rec[0x13] = old - msg[2];
    if (actor == NULL || rec[0x13] >= 0x80 || old < 0x80) {
        return 3;
    }
    actor->state = (rec[9] & 4) ? 0x23 : 0x19;
    return 3;
}

/* 2 when the record does not exist, 3 when it exists and is dead (>= 0x80), else 2. */
// 0x80039270
int HandleQueryRecordMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);

    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F68)) {
        return 2;
    }
    if (HOST_REC(host, msg[1])[0x13] < 0x80) {
        return 2;
    }
    return 3;
}

extern char D_80023F74[], D_80069E8C[];

/* Message: copies the three position words (0x14..0x1C) of the sender's object to the object of the actor of
 * record msg[1] of the host. Always returns 3. */
// 0x800392F8
int HandleCopyPositionMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u32 *actor;

    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F74)) {
        return 3;
    }
    actor = *(u32 **)HOST_REC(host, msg[1]);
    if (actor != NULL) {
        u32 *src = (u32 *)((u32 *)holder)[0x38 / 4];
        u32 *dst = (u32 *)actor[0x38 / 4];

        dst[0] = src[0x14 / 4];
        dst[1] = src[0x18 / 4];
        dst[2] = src[0x1C / 4];
    }
    return 3;
}

extern u8 D_8007D228[], D_8007CF68[];
extern u16 ModelGeneration, D_8006A0CA;

// 0x80039768
void InitEffectTable(void)
{
    ModelGeneration = 0;
    D_8006A0CA = 0;
    ModelEntryPool = NULL;
    InitIdList(ModelList, 0x260, 0xAF, D_8007D228, (void **)D_8007CF68, (IListInitFn)ClearModelListEntry);
}

/* Message: tells the actor of record msg[1] (when it is alive and not busy: state outside 0xF..0x18) to react to
 * a hit of strength msg[3] with the flags msg[2]. Always returns 3. */
// 0x800394E0
int HandleHitActorMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    Fsm *actor;

    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80069E8C)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    actor = *(Fsm **)rec;
    if (actor == NULL || (u32)(actor->state - 0xF) < 0xA || rec[0x13] < 0x80) {
        return 3;
    }
    ReactToHit(actor, msg[3], msg[2]);
    return 3;
}

extern char D_80023F5C[], D_80023F84[];

/* Message: sets the energy byte of record msg[1] to msg[2]: a record that dies (>= 0x80) gets state 0x1A (or is
 * cleared via CreateActorFromRecord when it has no actor), one that comes back to life gets 0x19 / 0x23 (bit 2 of byte 9).
 * Always returns 3. */
// 0x8003917C
int HandleSetEnergyMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u8 *rec;
    u8 old;
    FileSlot *actor;

    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F5C)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    old = rec[0x13];
    actor = *(FileSlot **)rec;
    rec[0x13] = msg[2];
    if (rec[0x13] >= 0x80) {
        if (old >= 0x80) {
            return 3;
        }
        if (actor == NULL) {
            CreateActorFromRecord(D_800D2AB4[0], (u8 *)host, msg[1]);
            return 3;
        }
        actor->state = 0x1A;
    } else {
        if (old < 0x80) {
            return 3;
        }
        if (actor == NULL) {
            return 3;
        }
        actor->state = (rec[9] & 4) ? 0x23 : 0x19;
    }
    return 3;
}

/* Condition message: asks something about record msg[1] depending on msg[2] (0 has an actor, 1 has none, 2 dead,
 * 3 alive, 4 actor busy, 5 actor not busy; others true); returns 3 when the condition holds, else 1. */
// 0x800393B4
int HandleRecordConditionMessage(const u8 *msg, void *holder)
{
    u32 *host = MSG_HOST(holder);
    u16 cond = 1;

    if ((u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80023F84)) {
        u8 *rec = HOST_REC(host, msg[1]);
        Fsm *actor = *(Fsm **)rec;

        switch (msg[2]) {
        case 0: cond = actor != NULL; break;
        case 1: cond = actor == NULL; break;
        case 2: cond = rec[0x13] >> 7; break;
        case 3: cond = rec[0x13] < 0x80; break;
        case 4:
            cond = 0;
            if (actor != NULL) {
                cond = (u32)(actor->state - 0xF) < 0xA;
            }
            break;
        case 5:
            cond = 1;
            if (actor != NULL) {
                cond = !((u32)(actor->state - 0xF) < 0xA);
            }
            break;
        default:
            break;
        }
    }
    return cond ? 3 : 1;
}

void ApplyRotMatrix(s16 *v, s32 *out);                  /* PsyQ: rotates the vector by the GTE rotation matrix */

/* Places the (up to 12) rotated points of the shape `rec` around the position `pos`: each point is a vertex of
 * the object (x, y at 0x20 + 4*i, z at 0x5E8 + 2*i), rotated into the 16 byte slot i at 0x10F8 and moved by pos. */
// 0x8003998C
void PlaceShapePoints(const s32 *pos, u8 *obj, u8 *rec)
{
    int n = rec[5];
    const u16 *list = *(const u16 **)(rec + 0x18);
    int i;

    if (n >= 0xD) {
        n = 0xC;
    }
    for (i = 0; i < n; i++) {
        s16 v[3];
        s32 *out = (s32 *)(obj + 0x10F8 + 0x10 * i);

        v[0] = *(u16 *)(obj + 0x20 + list[i] * 4);
        v[1] = *(u16 *)(obj + 0x22 + list[i] * 4);
        v[2] = *(u16 *)(obj + 0x5E8 + list[i] * 2);
        ApplyRotMatrix(v, out);
        out[0] += pos[0];
        out[1] += pos[1];
        out[2] += pos[2];
    }
}

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);
s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);
s16 GetAngleDifference(int from, int to);

/* State 0x1C (hit by the player's attack): returns to the saved state, and when the player (the level object)
 * is in front of the actor within the reach (0x400, 0x240 for effect 0x66; the angle differences must be below
 * 0x200 / 0xAA) plays the effect, lowers the energy and kills the actor (state 0x19/0x23 when the energy falls
 * under 0x80). Then runs StandingReactionStateA. Returns 2 for an empty cell. */
// 0x8003853C
int HitByPlayerAttackState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];

    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    if (f->state == 0x1C) {
        f->sp--;
        f->state = f->stack[f->sp].value;
        if (p->h1A != 0 && p->h1A != 0xFF && CurrentScene[0] != NULL) {
            u8 *lvl = (u8 *)CurrentScene[0]->field38;
            s32 reach = ApproxDistanceXZ((const Vec3 *)lvl, (const Vec3 *)obj);
            s32 dir = GetDirectionAngleXZ((const Vec3 *)lvl, (const Vec3 *)obj);
            int ahead = (s16)(dir + 0x800);
            int dBack;
            int dFront;
            int limit, maxReach, quiet;

            if (GetAngleDifference(*(u16 *)(obj + 0x12) & 0xFFF, ahead) < 0) {
                dBack = -GetAngleDifference(*(u16 *)(obj + 0x12) & 0xFFF, ahead);
            } else {
                dBack = GetAngleDifference(*(u16 *)(obj + 0x12) & 0xFFF, ahead);
            }
            if (GetAngleDifference(*(s16 *)(lvl + 0x12), (s16)dir) < 0) {
                dFront = -GetAngleDifference(*(s16 *)(lvl + 0x12), (s16)dir);
            } else {
                dFront = GetAngleDifference(*(s16 *)(lvl + 0x12), (s16)dir);
            }
            if (p->b8 == 0x66) {
                maxReach = 0x240;
                limit = 0xAA;
                quiet = 1;
            } else {
                maxReach = 0x400;
                limit = 0x200;
                quiet = 0;
            }
            if ((s16)dFront < limit && (s16)dBack < limit && reach < maxReach) {
                StartObjectScript(obj, ScriptSlotList[0], p->h1A);
                if (!quiet) {
                    PlaySoundAtPosition((const s32 *)obj, 4);
                }
                if (p->b13 != 0xFF) {
                    p->b13 = p->b13 - 1;
                }
                if (p->b13 < 0x80) {
                    f->state = (p->b9 & 4) ? 0x23 : 0x19;
                }
            }
        }
    }
    return (s16)StandingReactionStateA(f);
}

extern SpawnRec RunningEffects[];

/* Starts the effect with the model `kind` for the object `who`: finds the model, checks that it has a record
 * and that the table is not full, takes the cost from the object (a halfword of its word 0x2C in areas 2 and 9,
 * WasTileSeenThunk otherwise; nothing without cost) and fills the next table entry. Returns it, or NULL. */
// 0x800397CC
SpawnRec *StartEffect(u8 *who, int kind)
{
    u32 *model = (u32 *)ModelEntryTable[0][ModelList[0].slots[(u16)kind]];
    u16 cost;
    u16 n;
    SpawnRec *r;

    if (model == NULL) {
        return NULL;
    }
    if (model[8 / 4] == 0) {
        return NULL;
    }
    if (D_8006A0CA >= 0x28) {
        return NULL;
    }
    if (CurrentLevelNumber[0] == 2 || CurrentLevelNumber[0] == 9) {
        u32 w = ((u32 *)who)[0x2C / 4];

        cost = w ? *(u16 *)(w + 8) : 0;
    } else {
        cost = WasTileSeenThunk((Vec3 *)who);
    }
    if (cost == 0) {
        return NULL;
    }
    n = D_8006A0CA;
    r = &RunningEffects[n];
    r->model = model;
    r->who = who;
    r->wC = model[0x10 / 4];
    r->w10 = model[0x14 / 4];
    r->w14 = 0;
    r->sub[0] = 0;
    r->sub[1] = 0;
    r->sub[2] = 0;
    r->fn = *(s16 *)(who + 0x10) ? (u32)DrawEffectModelNoOffset : (u32)DrawEffectModel;
    r->h24 = 0;
    D_8006A0CA = n + 1;
    r->w08 = model[0xC / 4];
    r->h26 = *(u16 *)((u8 *)model + 2);
    return r;
}

extern u32 RenderCameraPositionY[];                                    /* camera position (x = RenderCameraPosition, y, z = RenderCameraPositionZ) */

/* Draws the effect of a table entry as a model at the position of its object, shifted by the entry's offsets
 * (halfwords 0x18..0x1C), when it lies within 0x4000 of the camera in x and z and in front of it (or within
 * 0x400 of it); the model is turned like the object (matrix from the object's angles at 0x10). */
// 0x80039D64
void DrawEffectModel(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    s32 view[4];
    s32 pos[3];
    u8 m[0x20];
    u32 ax, az;
    s32 dx = ((s32 *)who)[0] - RenderCameraPosition[0] + *(s16 *)((u8 *)rec + 0x18);
    s32 dz;
    s32 dy;

    ax = dx < 0 ? -dx : dx;
    pos[0] = dx;
    if (!(ax < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0] + *(s16 *)((u8 *)rec + 0x1C);
    az = dz < 0 ? -dz : dz;
    pos[2] = dz;
    if (!(az < 0x4000)) {
        return;
    }
    dy = ((s32 *)who)[1] - RenderCameraPositionY[0] + *(s16 *)((u8 *)rec + 0x1A);
    pos[1] = dy;
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0 || (az < 0x400 && ax < 0x400)) {
        BuildRotationMatrix(who + 0x10, m);
        MulMatrix2(DefaultCameraMatrix, m);
        SetRotMatrix(m);
        TransMatrix(m, view);
        SetTransMatrix(m);
        ((u32 *)req)[0x28 / 4] = rec->wC;
        ((u32 *)req)[0x2C / 4] = rec->w10;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* The same without offsets, drawn only in front of the camera, and the turn is built from the angles at 0x12 (around
 * y) and 0x10 (around x) separately. */
// 0x80039ED4
void DrawEffectModelNoOffset(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    s32 view[4];
    s32 pos[3];
    u8 m1[0x20], m2[0x20];
    s16 r[3];
    s32 dx = ((s32 *)who)[0] - RenderCameraPosition[0];
    s32 dz;
    s32 dy;

    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    dy = ((s32 *)who)[1] - RenderCameraPositionY[0];
    pos[1] = dy;
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        r[0] = 0;
        r[2] = 0;
        r[1] = *(u16 *)(who + 0x12);
        BuildRotationMatrix(r, m1);
        r[1] = 0;
        r[2] = 0;
        r[0] = *(u16 *)(who + 0x10);
        BuildRotationMatrix(r, m2);
        MulMatrix2(m1, m2);
        MulMatrix2(DefaultCameraMatrix, m2);
        SetRotMatrix(m2);
        TransMatrix(m1, view);
        SetTransMatrix(m1);
        ((u32 *)req)[0x28 / 4] = rec->wC;
        ((u32 *)req)[0x2C / 4] = rec->w10;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

u16 GetPlayerWord(void);                                     /* overlay function, TODO: name */
void DrawObjectShadow(u8 *who, u32 *shape);

/* Draws a moving shape of the effect table (a list of points, see PlaceShapePoints): when the object is within 0x4000
 * of the camera in x and z and in front of it, builds the matrix from the object's angles (and the effect's own
 * angles at +0xAE when it has some), renders the shape, places its points and, unless the effect says otherwise,
 * draws its shadow (DrawObjectShadow). */
// 0x8003A088
void DrawMovingShapeEffect(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    u32 *shape = (u32 *)rec->w14;
    u32 *model = rec->model;
    s32 view[4];
    s32 pos[3];
    u8 m1[0x20], m2[0x20];
    u8 *rot;
    int shadow = 1;
    s32 dx, dz;

    if (rec->w20 == 0) {
        shadow = GetPlayerWord() != 0;
    }
    if (shape == NULL || *(u16 *)((u8 *)shape + 2) == 0xFFFF) {
        return;
    }
    dx = ((s32 *)who)[0] - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = ((s32 *)who)[1] - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        u8 *rotm = m1;

        BuildRotationMatrix(who + 0x10, m1);
        if (rec->w20 != 0) {
            BuildRotationMatrix((u8 *)rec->w20 + 0xAE, m2);
            MulMatrix2(m1, m2);
            rotm = m2;
        }
        SetRotMatrix(rotm);
        PushMatrix();
        MulMatrix2(DefaultCameraMatrix, rotm);
        TransMatrix(m1, view);
        SetRotMatrix(rotm);
        SetTransMatrix(m1);
        ((u32 *)req)[0x28 / 4] = (u32)shape + 0x20;
        ((u32 *)req)[0x2C / 4] = (u32)shape + 0x5E8;
        ((u32 *)req)[0x48 / 4] |= 0x40;
        RenderPolyCommands(req);
        PopMatrix();
        PlaceShapePoints((const s32 *)who, (u8 *)shape, (u8 *)model);
        PrimitiveBufferCursor = req->v34;
        PrimitiveCount = req->s3E;
        if ((u16)shadow == 1) {
            DrawObjectShadow(who, shape);
        }
        req->v34 = PrimitiveBufferCursor;
        req->s3E = PrimitiveCount;
        (void)rot;
    }
    PopMatrix();
}

s16 GetObjectFacingAngle(u8 *shape);                                /* overlay function, TODO: name */
extern s16 D_8006A0AA;

/* Draws a rotating part of the effect: like DrawEffectModel (position offsets 0x18..0x1C), but the turn is built
 * from the angles at 0x38..0x3C of the shape word 0x20 (the first one negated), and the vertical frame count
 * (halfword 0x40 of the request) comes from the shape's byte 0xDC halved. */
// 0x8003A2E8
void DrawRotatingPartEffect(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    u8 *shape = (u8 *)rec->w20;
    s32 p[3];
    s32 pos[3];
    s32 view[4];
    s16 ang[3];
    u8 m1[0x20], m2[0x20];
    s32 dx, dz;

    p[0] = ((s32 *)who)[0];
    p[1] = ((s32 *)who)[1];
    p[2] = ((s32 *)who)[2];
    p[0] += *(s16 *)((u8 *)rec + 0x18);
    p[1] += *(s16 *)((u8 *)rec + 0x1A);
    p[2] += *(s16 *)((u8 *)rec + 0x1C);
    dx = p[0] - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = p[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = p[1] - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    ang[0] = -*(u16 *)(shape + 0x38) & 0xFFF;
    ang[1] = *(u16 *)(shape + 0x3A);
    ang[2] = *(u16 *)(shape + 0x3C);
    if (view[2] > 0) {
        BuildRotationMatrix(who + 0x10, m1);
        BuildRotationMatrix(ang, m2);
        MulMatrix2(m1, m2);
        MulMatrix2(DefaultCameraMatrix, m2);
        SetRotMatrix(m2);
        TransMatrix(m1, view);
        SetTransMatrix(m1);
        ((u32 *)req)[0x28 / 4] = rec->wC;
        ((u32 *)req)[0x2C / 4] = rec->w10;
        *(s16 *)((u8 *)req + 0x40) = (s8)shape[0xDC] >> 1;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* Draws the 0x38 points of a shape as a polygon list: packs the (x, y) and z halfwords of its 8 byte entries at
 * 0x38 into the two arrays at +0x508 and +0x5E8 and hands them to the renderer with a shift (halfword 0x3C of
 * the request) of -0xE8 when the angle to D_8006A0AA is within 0x400, else 0. */
// 0x8003A4F4
void DrawShapePolygons(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    u8 *shape = (u8 *)rec->w20;
    s32 pos[3];
    s32 view[4];
    u8 m[0x20];
    s32 dx, dz;
    int d;

    ((u32 *)req)[0x48 / 4] = 0xFFFF0440;
    req->f18 = (u32)(shape + 0x38);
    ((u32 *)req)[0x30 / 4] = (u32)(shape + 0x1F8);
    dx = ((s32 *)who)[0] - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = ((s32 *)who)[1] - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        u16 *xy;
        u16 *z;
        u8 *src;
        int i;

        BuildRotationMatrix(who + 0x10, m);
        MulMatrix2(DefaultCameraMatrix, m);
        SetRotMatrix(m);
        TransMatrix(m, view);
        SetTransMatrix(m);
        d = (s16)GetAngleDifference(GetObjectFacingAngle(shape), D_8006A0AA);
        if ((d < 0 ? -d : d) < 0x400) {
            *(s16 *)((u8 *)req + 0x3C) = -0xE8;
        } else {
            *(s16 *)((u8 *)req + 0x3C) = 0;
        }
        xy = (u16 *)(shape + 0x508);
        z = (u16 *)(shape + 0x5E8);
        ((u32 *)req)[0x28 / 4] = (u32)xy;
        ((u32 *)req)[0x2C / 4] = (u32)z;
        src = shape;
        for (i = 0; i < 0x38; i++) {
            *xy++ = *(u16 *)(src + 0x38);
            *xy++ = *(u16 *)(src + 0x3A);
            *z++ = *(u16 *)(src + 0x3C);
            src += 8;
        }
        RenderPolyCommands(req);
    }
    PopMatrix();
}

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */
extern u8 D_80062938[], LightColourTable[];

/* Draws all running effects (table RunningEffects): for each entry whose object has a world object (word 0x2C) builds
 * the render request on the stack (parameters from the entry or the world object, flags from the entry, the data
 * block from a table or the world object) and calls the entry's draw function; then empties the table and restores
 * the primitive pool pointer and count. */
// 0x80039AB4
void DrawEffects(void)
{
    RenderReq req;
    u32 savedPool = PrimitiveBufferCursor;
    s16 savedCount = PrimitiveCount;
    u16 i;

    req.params[0] = 0x01010101;
    req.params[1] = 0x01010101;
    req.params[2] = 0x01010101;
    req.params[3] = 0x01010101;
    req.params[4] = 0x01010101;
    req.data = LightColourTable;
    req.s44 = 8;
    req.v34 = PrimitiveBufferCursor;
    req.v38 = PrimitiveBufferEnd - 0xA00;
    req.s3E = PrimitiveCount;
    for (i = 0; i < D_8006A0CA; i++) {
        SpawnRec *rec = &RunningEffects[i];
        u8 *obj = (u8 *)((u32 *)rec->who)[0x2C / 4];
        u32 a0;
        u16 h24;
        u8 *a2;

        if (obj == NULL) {
            continue;
        }
        if (rec->w08 != 0) {
            req.params[0] = rec->w08;
        } else {
            u16 k;

            for (k = 0; k < 6; k++) {
                req.params[k] = ((u32 *)*(u32 *)(obj + 0x228))[0x28 / 4 + k];
            }
        }
        h24 = rec->h24;
        a2 = (u8 *)((u32 *)rec->who)[0x30 / 4];
        a0 = (u32)rec->h26 << 16;
        a0 |= (h24 & 0x8000) ? 0xC00 : 0x400;
        req.f48 = a0;
        if (!(*(u8 *)rec->model & 0x40)) {
            req.f48 = a0 | 0x40;
        }
        if ((h24 & 0x7FFF) != 0) {
            req.data = BlendGlobalLights(D_80062938 + ((h24 >> 11) & 0xC), h24 & 0x3FFF);
        } else if (a2 != NULL) {
            req.data = BlendGlobalLights(obj + a2[6] * 4 + 0xC, 0xC00);
        } else {
            req.data = LightColourTable;
        }
        req.s3C = 0;
        *(s16 *)((u8 *)&req + 0x40) = 0;
        req.f660 = ((u32 *)obj)[0x660 / 4];
        req.f668 = ((u32 *)obj)[0x668 / 4];
        req.model = (u8 *)rec->model[8 / 4];
        ((void (*)(RenderReq *, SpawnRec *))rec->fn)(&req, rec);
    }
    D_8006A0CA = 0;
    PrimitiveBufferCursor = savedPool;
    PrimitiveCount = savedCount;
}

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);
void LookupActorCell(Fsm *f, u8 *obj, const void *table);       /* overlay functions, TODO: names */
void RegisterActorInCell(u8 *obj, int a);
void SetupCameraFromActorAndJump(u32 a, u8 *obj, s16 *rot, s16 *pos);
void SetCurrentCameraBlock(u32 a);
extern char D_80023EB4[], D_80023ED0[];
extern u32 SecondCameraObject[];
extern u16 D_80082B5E[];

#define PUSHW(f, v) (*(u32 *)&(f)->stack[(f)->sp++] = (u32)(v))

/* The player's roll/dodge: state 3 starts (state 0x1C); 0x20 saves the position, angles and the "keep" byte of the
 * level on the stack and goes to 0x1E; 0x1E moves the object with the speed of the parameters while a counter
 * runs (and leaves to 0x22 when it ends); 0x22 restores everything from the stack and goes to 0x1D. Returns 2 for an
 * empty cell, 0 otherwise. */
// 0x80037F64
int PlayerRollState(Fsm *f)
{
    u8 *lvl;
    u8 *obj;
    FsmParams *p;
    int first = 1;
    int s6;
    s16 *timer;
    u16 *flags3C;

    if (CurrentScene[0] == NULL) {
        return 0;
    }
    lvl = (u8 *)CurrentScene[0]->field38;
    obj = f->obj;
    p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    s6 = p->bD * 2;
    timer = (s16 *)(obj + 0x3E);
    flags3C = (u16 *)(obj + 0x3C);
    switch (f->state) {
    case 3:
        f->state = 0x1C;
        return 0;
    case 0x20:
        *(u16 *)timer += s6 + 1;
        PUSHW(f, *(s16 *)(obj + 0x40));
        PUSHW(f, *(s16 *)(obj + 0x12));
        PUSHW(f, ((u32 *)obj)[2]);
        PUSHW(f, ((u32 *)obj)[1]);
        PUSHW(f, ((u32 *)obj)[0]);
        if (((u32 *)lvl)[0x30 / 4] != 0) {
            PUSHW(f, *(u8 *)((u32 *)lvl)[0x30 / 4]);
        } else {
            PUSHW(f, 0xFF);
        }
        if (!(*flags3C & 1)) {
            ((u32 *)lvl)[0x58 / 4] |= 0x80;
        }
        f->state = 0x1E;
        first = 0;
        goto run;
    case 0x1E:
    run:
        if (first && !(*flags3C & 2) && !(PadButtons[0] & D_80082B5E[0])) {
            PlayEffectSound14();
            *timer = 1;
        }
        if (*timer > 0) {
            (*timer)--;
            if (*timer > 0) {
                goto move;
            }
        }
        if (*flags3C & 4) {
            u32 top;

            f->sp--;
            top = *(u8 *)&f->stack[f->sp].value;
            if (((u32 *)lvl)[0x30 / 4] != 0 && top == *(u8 *)((u32 *)lvl)[0x30 / 4]) {
                *timer = 1;
            }
            PUSHW(f, top);
        }
        if (*timer <= 0) {
            f->state = 0x22;
        }
    move:
        if (s6 < *timer) {
            s16 delta[3];

            *(u16 *)(obj + 0x40) = (*(u16 *)(obj + 0x40) - (s8)p->b14) & 0xFFF;
            *(u16 *)(obj + 0x12) = (*(u16 *)(obj + 0x12) - (s8)p->bB) & 0xFFF;
            RotateVectorByAngles(obj + 0x10, (const s16 *)(obj + 0x18), delta);
            ((s32 *)obj)[0] += delta[0];
            ((s32 *)obj)[1] += delta[1];
            ((s32 *)obj)[2] += delta[2];
        } else if (*flags3C & 8) {
            ((u32 *)lvl)[0x58 / 4] &= ~0x80u;
        }
        {
            s16 rot[3];
            s16 pos[3];

            LookupActorCell(f, obj, D_80023EB4);
            RegisterActorInCell(obj, 0);
            pos[0] = 0;
            pos[1] = 0;
            pos[2] = p->bC << 8;
            rot[0] = *(u16 *)(obj + 0x40);
            rot[1] = 0;
            rot[2] = 0;
            SetupCameraFromActorAndJump(SecondCameraObject[0], obj, rot, pos);
            SetCurrentCameraBlock(SecondCameraObject[0]);
        }
        if (!(*flags3C & 0x10)) {
            GameStateFlags[0] &= ~4u;
        }
        return 0;
    case 0x22:
        f->sp -= 2;
        ((u32 *)obj)[0] = *(u32 *)&f->stack[f->sp];
        f->sp--;
        ((u32 *)obj)[1] = *(u32 *)&f->stack[f->sp];
        f->sp--;
        ((u32 *)obj)[2] = *(u32 *)&f->stack[f->sp];
        f->sp--;
        *(u16 *)(obj + 0x12) = *(u32 *)&f->stack[f->sp];
        f->sp--;
        *(u16 *)(obj + 0x40) = *(u32 *)&f->stack[f->sp];
        LookupActorCell(f, obj, D_80023ED0);
        RegisterActorInCell(obj, 0);
        f->state = 0x1D;
        return 0;
    default:
        return 0;
    }
}

void SetVehicleMode(u8 *obj);                                  /* overlay functions, TODO: names */
void ResetCameraModes(u32 a);
extern char D_80069E94[];

/* Message: starts the roll (state 0x1C -> 0x20, counter msg[2] * 2, flags msg[3]) or the stop of it (state 0x1D ->
 * 0x1C) of the actor of record msg[1] when its type byte (0xA) is 4. Returns 1 when the roll was started or the state
 * is not one of those handled, else 3. */
// 0x800395A0
int HandleRollActorMessage(const u8 *msg, void *holder)
{
    u32 *host;
    u8 *rec;
    Fsm *actor;
    u8 *obj;
    u32 *level;

    if (CurrentScene[0] == NULL) {
        return 3;
    }
    host = MSG_HOST(holder);
    level = (u32 *)CurrentScene[0]->field38;
    if (!(u16)IsRecordIndexInRange(host, (void *)((u32 *)holder)[0x38 / 4], msg[1], D_80069E94)) {
        return 3;
    }
    rec = HOST_REC(host, msg[1]);
    actor = *(Fsm **)rec;
    if (actor == NULL) {
        return 3;
    }
    obj = actor->obj;
    if (rec[0xA] != 4) {
        return 3;
    }
    switch (actor->state) {
    case 0x1C:
        *(u16 *)(obj + 0x3E) = msg[2] << 1;
        actor->state = 0x20;
        SetVehicleMode(obj);
        *(u16 *)(obj + 0x3C) = msg[3];
        PlayerRollState(actor);
        return 1;
    case 0x1D:
        actor->state = 0x1C;
        SetVehicleMode(NULL);
        SetCurrentCameraBlock((u32)CameraObjects[0]);
        GameStateFlags[0] |= 4;
        ResetCameraModes((u32)CameraObjects[0]);
        level[0x58 / 4] &= ~0x80u;
        return 3;
    case 0x19:
    case 0x23:
        return 3;
    default:
        return 1;
    }
}

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */
u16 IsInMissionProgressWindow(u8 a, u8 b);
extern u32 RecordStateFunctions[];
extern char D_80023EE8[], D_80023F08[], D_80023F24[];
void SetupModelPlacement(int model, u8 *obj);
void MarkModelCells(int model, u8 *cell, u8 *obj, int a);
void InsertSlotAtFront(void *list, void *node);

/* Creates the actor for record `index` of the host (see the record layout in HandleAddEnergyMessage): checks that the record
 * is alive or hidden (bit 2 of byte 9), picks the state function by the kind byte (0x58, 0x59, 0x65, 0x68, others
 * by table RecordStateFunctions of the type byte 0xA), fills the new object (cell, position from the host's half-word 2,
 * angle from byte 0x12, height from the cell, model and sound set-up) and queues it. Returns the new slot or NULL. */
// 0x80038A30
FileSlot *CreateActorFromRecord(u32 queue, u8 *host, u32 index)
{
    u8 *rec;
    int angle;
    u8 kind;
    FileSlot *slot;
    u8 *obj;
    int s0;
    int a, row;
    u8 *cell;

    if (!((u16)index < *(u16 *)(*(u8 **)(*(u8 **)(host + 0x228) + 4) + 0x5C))) {
        return NULL;
    }
    rec = (u8 *)((u32 *)host)[0x24C / 4] + (u16)index * 28;
    angle = ((0x30 - rec[0x12]) & 0x1F) << 7;
    if (!(rec[9] & 4) && rec[0x13] < 0x80) {
        return NULL;
    }
    kind = rec[8];
    a = *(s16 *)(host + 2);
    row = a / 128;
    if (kind == 0x65 || kind == 0x59) {
        goto create;
    }
    if (kind == 0x68) {
        slot = SpawnObjectOfType(*(u16 *)(rec + 0x1A),
                             (int)((u32)(a - (row << 7)) << 16) / 2 + *(u16 *)(rec + 4),
                             (row << 15) + *(u16 *)(rec + 6), angle);
        if (slot == NULL) {
            return NULL;
        }
        *(u16 *)((u8 *)slot->request + 0xF6) = *(u16 *)(rec + 0x16);
        return NULL;
    }
    if (!(u16)IsInMissionProgressWindow(rec[0x14], rec[0xB])) {
        return NULL;
    }
    if (rec[0xA] == 0xC) {
        if (AreaVariant[0] != 2 && CurrentLevelNumber[0] != 0x12) {
            return NULL;
        }
    }
create:
    if (!(rec[0xA] < 0xD)) {
        return NULL;
    }
    slot = AllocFileSlot((FileCb)RecordStateFunctions[rec[0xA]], -1);
    if (slot == NULL) {
        return NULL;
    }
    obj = (u8 *)slot->request;
    ((u32 *)obj)[0x34 / 4] = (u32)rec;
    *(FileSlot **)rec = slot;
    slot->flags = (u16)(index | 0x300);
    s0 = rec[0x11] + 0xA0;
    if ((u16)IsKindInEffectRange(rec[8])) {
        s0 = rec[0x11] + 0x1E0;
        slot->flags = (u8)slot->flags | 0x1900;
    } else if (rec[8] == 0x58) {
        s0 = rec[0x11];
    }
    ((u32 *)obj)[0x2C / 4] = (u32)host;
    *(u16 *)(obj + 0x2A) = *(u16 *)(host + 2);
    *(u16 *)(obj + 0x28) = *(u16 *)(host + 2);
    ((s32 *)obj)[0] = (int)((u32)(*(s16 *)(host + 2) - (row << 7)) << 16) / 2 + *(u16 *)(rec + 4);
    ((s32 *)obj)[2] = (row << 15) + *(u16 *)(rec + 6);
    if (rec[9] & 1) {
        ((s32 *)obj)[0] = (((s32 *)obj)[0] & -0x200) + 0x100;
        ((s32 *)obj)[2] = (((s32 *)obj)[2] & -0x200) + 0x100;
    }
    *(u16 *)(obj + 0x10) = 0;
    *(u16 *)(obj + 0x12) = 0;
    *(u16 *)(obj + 0x14) = 0;
    *(u16 *)(obj + 0x12) = angle;
    cell = GetObjectRecordAtPos(((s32 *)obj)[0], ((s32 *)obj)[2]);
    ((u8 **)obj)[0x30 / 4] = cell;
    if (cell == NULL) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    if (rec[9] & 0x40) {
        ((s32 *)obj)[1] = GetMessageOffset(cell);
    } else {
        ((s32 *)obj)[1] = GetMessageVerticalOffset(cell, ((s32 *)obj)[0], ((s32 *)obj)[2]);
    }
    if (CurrentLevelNumber[0] == 0x11) {
        rec[9] |= 0x10;
    }
    if (rec[8] == 0x59) {
        ((s32 *)obj)[1] = rec[0x11] << 5;
        LookupActorCell(NULL, obj, D_80023F08);
        RegisterActorInCell(obj, *(u16 *)(obj + 0x3C));
        *(u16 *)(obj + 0x20) = 0;
        *(u16 *)(obj + 0x22) = 0;
        *(u16 *)(obj + 0x24) = 0;
        *(u16 *)(obj + 0x18) = 0;
        *(u16 *)(obj + 0x1A) = 0;
        *(u16 *)(obj + 0x1C) = 0;
        ((u32 *)obj)[0x44 / 4] = 0;
        ((u32 *)obj)[0x48 / 4] = 0;
        ((u32 *)obj)[0x38 / 4] = 0x01010101;
    } else if (rec[8] == 0x65) {
        ((s32 *)obj)[1] = rec[0x11] << 5;
        LookupActorCell(NULL, obj, D_80023EE8);
        RegisterActorInCell(obj, 0);
        *(u16 *)(obj + 0x20) = 0;
        *(u16 *)(obj + 0x22) = 0;
        *(u16 *)(obj + 0x24) = 0;
        *(u16 *)(obj + 0x1C) = *(u16 *)(rec + 0x16);
        *(u16 *)(obj + 0x18) = 0;
        *(u16 *)(obj + 0x1A) = *(u16 *)(rec + 0x1A);
        *(u16 *)(obj + 0x40) = (s8)rec[0x10] - (s8)rec[0x10] * 12;
    } else {
        *(u16 *)(obj + 0x50) = 3;
        ((u32 *)obj)[0x4C / 4] = 0;
        *(u16 *)(obj + 0x3C) = rec[0x10];
        ((u32 *)obj)[0x38 / 4] = GetModelEntry((u16)s0);
        SetupModelPlacement((u16)s0, obj);
        LookupActorCell(NULL, obj, D_80023F24);
        RegisterActorInCell(obj, *(u16 *)(obj + 0x3C));
        *(u16 *)(obj + 0x20) = 0;
        *(u16 *)(obj + 0x22) = 0;
        *(u16 *)(obj + 0x24) = 0;
        *(u16 *)(obj + 0x18) = 0;
        *(u16 *)(obj + 0x1A) = 0;
        *(u16 *)(obj + 0x1C) = 0;
        MarkModelCells((u16)s0, ((u8 **)obj)[0x30 / 4], obj, 0);
    }
    if (queue != 0) {
        InsertSlotAtFront((rec[9] & 2) ? (void *)(host + 0x670) : (void *)queue, slot);
    }
    return slot;
}

u32 GetGroundDistance(u8 *obj, u8 *level, s32 *out);
u16 TryIncrementEffectCounter(void);
FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);
extern u32 GameSlotList[];

/* State function of the big enemy (types 9/10/12): by the state 3 (alive/dead dispatch), 0x1A/0x24 (wait until the
 * player is close, then the attack 0x25), 0x25/0x26 (attack and effect, drop of the object), 0x27 (death
 * fade, spawns the drop), 5/0xD/0xE (hit reactions through HitReactionState). Returns 2 for an empty cell or a dead
 * type-0xC object, else 0. */
// 0x8003662C
int BigEnemyState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    u8 *level = (u8 *)CurrentScene[0]->field38;
    int big;
    int d;
    s32 tmp[3];

    if ((((u32 *)OverlayLoadArea)[*(s16 *)(obj + 0x2A)] & 0xF) == 0xF) {
        return 2;
    }
    big = (u8)(((u8 *)p)[0xA] - 9) < 2;
    d = GetGroundDistanceShifted((u32 *)obj, (u32 *)level);
    if (d < 0x5000) {
        d = GetGroundDistance(obj, level, tmp);
    }
    if (AreaVariant[0] != 2 && ((u8 *)p)[0xA] == 0xC && p->b13 != 0xFF) {
        return 2;
    }
    switch (f->state) {
    case 3:
        if (p->b13 < 0x80) {
            f->state = (p->b9 & 4) ? 0x23 : 0x19;
            goto done;
        }
        if (((u8 *)p)[0xA] == 0xC) {
            goto big12;
        }
        f->state = 0x24;
        goto done;
    case 0x1A:
        if (((u8 *)p)[0xA] == 0xC) {
            goto big12;
        }
        f->state = 0x24;
        /* fall through */
    case 0x24:
        if (d < ((u8 *)p)[0x10] << 9) {
            *(s16 *)(obj + 0x40) = p->h1A * 20;
            f->state = 0x25;
            goto done;
        }
        goto done;
    case 0x25: {
        s16 *t = (s16 *)(obj + 0x40);

        if (*t > 0) {
            *t -= 1;
            if (*t > 0) {
                goto done;
            }
        }
        if (((u8 *)p)[0xA] == 9) {
            ((s32 *)obj)[1] -= 0x200;
            ReactToHit(f, 0xA, 0x29);
            goto done;
        }
        CreateEffectEmitter(obj, 0x16);
        *t = 0x78;
        f->state = 0x26;
        ((FileSlot *)f)->flags = (u8)((FileSlot *)f)->flags | 0x4000;
        goto done;
    }
    case 0x26: {
        s16 *t = (s16 *)(obj + 0x40);

        if (*t > 0) {
            *t -= 1;
        }
        ((s32 *)obj)[1] -= 1;
        if (*t <= 0) {
            BreakModelIntoDebris((u32 *)obj, ((u32 *)obj)[0x38 / 4]);
            return (s16)EffectDoneState(f);
        }
        if (d < 0x300 && !(*(u32 *)(((u32 *)level)[0x64 / 4] + 0x30) & 1)) {
            ((u32 *)level)[0x58 / 4] |= 0x200000;
            goto done;
        }
        goto done;
    }
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, (u32 *)obj, p);
        goto done;
    case 0x27: {
        s16 *t = (s16 *)(obj + 0x40);

        if (*t > 0) {
            *t -= 1;
            goto done;
        }
        if (TryIncrementEffectCounter() != 1) {
            *t = (u16)GetRandomNumber() % 40;
            goto done;
        }
        SetRandomWaitTime((Fsm *)obj, p);
        {
            s32 pos[3];
            FileSlot *spawned;

            pos[0] = ((s32 *)obj)[0];
            pos[1] = ((s32 *)obj)[1] + 0x3200;
            pos[2] = ((s32 *)obj)[2];
            spawned = SpawnProjectile(obj, 0, pos, 0x21);
            if (spawned != NULL) {
                u16 *w = (u16 *)(((u32 *)spawned->request)[0x44 / 4] + 0xC);

                if (p->b13 == 0xFF) {
                    *w |= 0x80;
                } else {
                    *w &= 0xFF7F;
                }
                InsertSlotAtFront((void *)GameSlotList[0], spawned);
            }
            if (p->b13 != 0xFF) {
                goto done;
            }
            return 2;
        }
    }
    case 0x23:
        goto done;
    default:
        big = 0;
        goto done;
    }
big12:
    SetRandomWaitTime((Fsm *)obj, p);
    f->state = 0x27;
done:
    if ((u16)big) {
        StartObjectModelEffect(f, (u32 *)obj, (u32 *)obj, 0);
    }
    return 0;
}

extern u8 D_800D2924[], D_800D28B0[];
extern u16 D_80062914[];
extern u16 D_800D1A00[];
extern u16 D_80069E7E, D_80069E80;

/* State function of the swinging object: state 3 picks 0x19/0x23 (alive) or the hit reaction (dead), 0x1A starts
 * the dead state 0x24 with a sound, 5/0xD/0xE are hit reactions (HitReactionState), 0x24 swings the angle with the
 * triangle wave D_80069E7E/E80 (amplitude 0x96) and every few ticks throws a shot ahead of the object, 0x23 and
 * all other states play the idle sound (StopSourceSound) and, except the others, run StartObjectModelEffect. Returns 0. */
// 0x800362A4
int SwingingObjectState(Fsm *f)
{
    u8 *obj = f->obj;
    FsmParams *p = (FsmParams *)((u32 *)obj)[0x34 / 4];
    int run = 1;

    if ((u32)(f->state - 3) >= 0x22) {
        goto idle;
    }
    switch (f->state) {
    case 3:
        if (p->b13 >= 0x80) {
            goto dead;
        }
        f->state = (p->b9 & 4) ? 0x23 : 0x19;
        break;
    case 0x1A:
    dead:
        f->state = 0x24;
        *(u16 *)(obj + 0x12) = 0;
        PlaySoundAtPosition((const s32 *)obj, 0x55);
        break;
    case 5:
    case 0xD:
    case 0xE:
        HitReactionState(f, obj, (u32 *)obj, p);
        break;
    case 0x23:
        StopSourceSound(obj, -1);
        break;
    case 0x24: {
        u16 a0 = D_80069E80;
        int hit = D_800D28B0[0] % D_80062914[D_800D2924[0]] == 0;
        s16 sum;
        u16 angle;

        D_80069E7E += a0;
        sum = D_80069E7E;
        if (sum >= 0x97) {
            D_80069E7E = 0x96;
            D_80069E80 = -a0;
        } else if (sum < -0x96) {
            D_80069E7E = -0x96;
            D_80069E80 = -a0;
        }
        angle = (*(u16 *)(obj + 0x12) + D_80069E7E) & 0xFFF;
        *(u16 *)(obj + 0x12) = angle;
        if (hit) {
            s32 vec[3];
            int half;
            u16 saved;
            FileSlot *spawned;

            half = *(s16 *)(((u32 *)obj)[0x38 / 4] + 0x20);
            half = (half + ((u16)half >> 15)) >> 1;
            half += 1;
            vec[0] = ((s32 *)obj)[0] + ((half * SineTable[*(u16 *)(obj + 0x12) & 0xFFF]) >> 12);
            vec[2] = ((s32 *)obj)[2] + ((half * SineTable[(*(s16 *)(obj + 0x12) + 0x400) & 0xFFF]) >> 12);
            vec[1] = ((s32 *)obj)[1] + 0x200;
            saved = D_800D1A00[0];
            D_800D1A00[0] = saved | 8;
            spawned = SpawnProjectile(obj, 0, vec, 0x1D);
            D_800D1A00[0] = saved;
            if (spawned != NULL) {
                InsertSlotAtFront((void *)GameSlotList[0], spawned);
                PlaySoundAtPosition((const s32 *)obj, 0x54);
            }
        }
        break;
    }
    default:
        goto idle;
    }
    goto tail;
idle:
    run = 0;
    StopSourceSound(obj, -1);
tail:
    if (run) {
        StartObjectModelEffect(f, (u32 *)obj, (u32 *)obj, 0);
    }
    return 0;
}

u16 GetMissionTableByte(void);                                      /* overlay function, TODO: name */
int AngleToDirectionNumber(int angle);
extern u8 D_800D28AE[], D_800D28AD[], MissionProgress[];
extern char D_800234FC[], D_800234FE[];

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect { u16 x, y, w, h; } MapRect;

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
    u8 *level = (u8 *)CurrentScene[0]->field38;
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
            rgb[0] = D_800D28AE[0] <= 0x20 ? 0x8C : 0xF0;
            rgb[1] = 0;
            rgb[2] = 0x50;
            tile = 0x4C;
            sw = sh = 0xD;
            cx = (u32)start[0] >> 15;
            cz = (u32)start[2] >> 15;
        } else if (s2 == 0x38) {
            rgb[0] = 0x64;
            rgb[1] = 0x64;
            rgb[2] = D_800D28AE[0] <= 0x20 ? 0xFF : 0xC8;
            switch (CurrentLevelNumber[0]) {
            case 2: case 9: case 0x1A: case 0x1D: case 0x1E:
                if (StartPosX[0] != 0 || StartPosZ[0] != 0) {
                    cx = StartPosX[0] >> 6;
                    cz = StartPosZ[0] >> 6;
                } else {
                    int a = *(u16 *)D_800234FC;
                    int b = *(u16 *)D_800234FE;

                    cx = (u32)(a - 0x20 < 0 ? a + 0x1F : a - 0x20) >> 6;
                    cz = (u32)(b - 0x20 < 0 ? b + 0x1F : b - 0x20) >> 6;
                }
                break;
            default:
                cx = ((u32 *)level)[0] >> 15;
                cz = ((u32 *)level)[2] >> 15;
                break;
            }
            switch (AngleToDirectionNumber(*(s16 *)(level + 0x12)) & 0xFF) {
            case 0: flags = 0x2800; break;
            case 2: flags = 0x801; break;
            case 6: flags = 0x4801; break;
            default: break;
            }
            {
                int v = D_800D28AD[0] >> 1;

                tile = 0x4A;
                sw = v - 7 >= 0 ? v - 5 : 9 - v;
                sw &= 0xFFFE;
                sh = sw;
            }
        } else {
            u16 a = *(u16 *)((u8 *)LevelTable + s2 * 8);
            u16 b = *(u16 *)((u8 *)LevelTable + s2 * 8 + 2);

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
        draw = MissionProgress[0] < 7 || current != s2 || D_800D28AE[0] < 0x20;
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

void SetDrawArea(void *p, Rect *r);                           /* PsyQ */
extern u32 D_800627D4[];
extern u8 TileGroupToTextureIndex[];

#define LINK_TAG(p, slot) do {                                                    \
        *(u32 *)(p) = (*(u32 *)(p) & 0xFF000000) | ((slot)[0] & 0xFFFFFF);       \
        (slot)[0] = ((slot)[0] & 0xFF000000) | ((u32)(p) & 0xFFFFFF);            \
    } while (0)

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
    u8 *buf = (u8 *)DisplayedBuffer;

    if ((s16)r->y >= 0xF0) {
        return 0xFF;
    }
    saveOt = (u32 *)CurrentOrderingTable;
    area.x = *(u16 *)(buf + 0x14) + r->x;
    area.y = *(u16 *)(buf + 0x16) + r->y;
    area.w = r->w;
    area.h = r->h;
    prim = (u8 *)PrimitiveBufferCursor;
    CurrentOrderingTable = (u32)(saveOt + 0x10);
    PrimitiveCount += 1;
    PrimitiveBufferCursor += 0xC;
    SetDrawArea(prim, &area);
    ot = (u32 *)CurrentOrderingTable;
    *(u32 *)prim = (*(u32 *)prim & 0xFF000000) | (ot[1] & 0xFFFFFF);
    ot[1] = (ot[1] & 0xFF000000) | ((u32)prim & 0xFFFFFF);
    prim = (u8 *)PrimitiveBufferCursor;
    PrimitiveCount += 1;
    PrimitiveBufferCursor += 0xC;
    SetDrawArea(prim, (Rect *)(buf + 0x14));
    ot = (u32 *)CurrentOrderingTable;
    *(u32 *)prim = (*(u32 *)prim & 0xFF000000) | (ot[-1] & 0xFFFFFF);
    ot[-1] = (ot[-1] & 0xFF000000) | ((u32)prim & 0xFFFFFF);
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
                QueueSpriteQuad((void **)rgb, (s16)(sx - 6), (s16)(sy - 6), (const TexRect *)(tex + id * 16), (const u8 *)(D_800627D4 + group));
            }
        }
    }
    CurrentOrderingTable = (u32)saveOt;
    return nearest;
}
