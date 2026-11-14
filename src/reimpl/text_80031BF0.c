/* cflags: -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks */
/* Unattributed code 0x80031BF0-0x8003A71C (segment text_80031BF0): the world code that follows source/core/map.c
 * (map objects, units and their loading, start positions).
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u16 D_8007C75C[];         /* [0]: number of map objects in use */
extern u16 D_8007C75E[];         /* [0]: number of map units in use */
extern u32 D_8007C878[], D_8007C87C[];     /* start position (x, z) of the level, 0 = none */
extern u16 D_8007C880[];                   /* its rotation */
extern u32 D_8007C728[], D_8007C72C[];     /* default start position */
extern u16 D_8007C730[];
extern u32 D_800D2AB0[];         /* [0]: queue handed to the file slot functions */
extern u16 D_800234CC[];         /* [5]: cell index offsets of the neighbours */
extern char D_800236C0[];        /* debug format string */
#define SQ() ((SlotQueue *)D_800D2AB0[0])
int func_8002F990(void *slot);   /* file slot callback, core_map.c */
extern u16 D_8006A0C0;           /* index of the current level, 0xFF = none */
int func_8002FDEC(void *slot);   /* file slot callback, core_map.c */
extern void D_8009B978(void);    /* callback in an overlay (TODO: name) */

/* Level table at D_800234F4: start of the level in 1/512ths and a pointer to its data. */
typedef struct LevelRec {
    u16 x, z;
    u32 *data;
} LevelRec;
extern LevelRec D_800234F4[];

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
void func_80031BF0(void)
{
    s16 i;

    for (i = 0; i < D_8007C75C[0]; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o->f04 == 0 && o->f06 == 0) {
            o->f00++;
        }
    }
    for (i = 0; i < D_8007C75E[0]; i++) {
        MapUnit *u = &D_800722A8[i];

        if ((u->flags & 7) == 0) {
            u->f0A++;
        }
    }
}

/* Queues a file slot for every cell of the 8x8 block that starts at (y, z) (cells with nothing to load are
 * skipped), then a slot for func_8002FDEC that remembers the block origin. `queue` is the slot queue. */
// 0x80031D64
void func_80031D64(int x, u32 queue, int y, int z)
{
    FileSlot *slot;
    s32 *args;
    int i, j;
    s16 zz = z;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            slot = func_8003178C((s16)(y + i + ((j + zz) << 7)));
            if (slot) {
                func_800507C8(queue, slot);
            }
        }
    }
    slot = func_80050364((FileCb)func_8002FDEC, -1);
    if (slot) {
        args = (s32 *)slot->request;
        slot->flags = (u8)slot->flags | 0x1800;
        args[0] = (s16)x;
        args[1] = (s16)y;
        args[2] = (s16)z;
        func_800507C8(queue, slot);
    }
}

/* Queues a file slot for the callback in the overlay. */
// 0x80031D1C
void func_80031D1C(void)
{
    FileSlot *slot = func_80050364((FileCb)D_8009B978, -1);

    if (slot) {
        slot->flags = (u8)slot->flags | 0x1700;
        func_800507C8(D_800D2AB0[0], slot);
    }
}

/* For every unit: points each of its six second-table entries at the data of the matching context (+0xC8, the
 * entries), or clears it when the context is missing; contexts without entries leave the old value. */
// 0x80031E7C
void func_80031E7C(void)
{
    s16 i;
    s16 j;

    for (i = 0; i < D_8007C75E[0]; i++) {
        MapUnit *u = &D_800722A8[i];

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
 * func_80032034 when there is one, everything else the default one). */
// 0x80031F40
void func_80031F40(int type, StartPos *out)
{
    if (((u16)type == 0 || (u16)(type - 0x10) < 2) && (D_8007C878[0] != 0 || D_8007C87C[0] != 0)) {
        out->x = (D_8007C878[0] << 9) + 0x100;
        out->z = (D_8007C87C[0] << 9) + 0x100;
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
void func_80032034(int type, void *obj)
{
    PosRec *rec = ((PosObj *)obj)->rec;

    if ((rec->x >> 15) == 0x43 && (u32)((rec->z >> 15) - 0x32) < 2) {
        func_80031FF4();
        return;
    }
    if (obj == NULL) {
        return;
    }
    if ((u16)type == 0 || (u16)(type - 0x10) < 2) {
        D_8007C878[0] = rec->x >> 9;
        D_8007C87C[0] = rec->z >> 9;
        D_8007C880[0] = (rec->rot + 0x800) & 0xFFF;
    }
}

/* Adds up the sizes (word at 0x67C) of the work buffers of all visible map objects, after calling
 * func_800509EC for each. */
// 0x800320F4
u32 func_800320F4(void)
{
    u16 i;
    u16 sum = 0;

    for (i = 0; i < D_8007C75C[0]; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o->f08 != 0) {
            func_800509EC((u32)o->req670);
            sum += o->f67C;
        }
    }
    return sum;
}

/* First word of the data of the current level, 0 when there is none. */
// 0x800321D8
u32 __builtin_delete(int id)
{
    if (D_8006A0C0 == 0xFF) {
        return 0;
    }
    return *D_800234F4[(u16)id].data;
}

/* Position of the level's start cell in world units (y = 0), zero for 0xFF. */
// 0x80032238
void func_80032238(int id, Vec3 *out)
{
    if ((u16)id == 0xFF) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
    } else {
        LevelRec *r = &D_800234F4[(u16)id];

        out->y = 0;
        out->x = r->x << 9;
        out->z = r->z << 9;
    }
}

/* The same for the current level. */
// 0x80032288
void func_80032288(Vec3 *out)
{
    func_80032238(D_8006A0C0, out);
}

/* Maps the kind of spawn to the kind used for the current area (D_800D28C3 = 1 or 2 selects a variant). */
// 0x80032CFC
u16 func_80032CFC(int type)
{
    u16 t = type;
    u8 variant = D_800D28C3[0];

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
void func_80032DB4(int type)
{
    D_800D28C7[0] = func_80032CFC((u16)type);
}

// 0x80032DDC
void func_80032DDC(int type)
{
    if ((u16)func_8004A734() != 2) {
        func_8004B328(2, (FxCallbackFn)func_80032DB4, (u16)type, 0);
    }
}

/* Message handler: stores byte 2 of the message at index byte 1 of the table at 0x680 in the object of the
 * slot's request. Always returns 3. */
// 0x80032E28
int func_80032E28(const u8 *msg, FileSlot *slot)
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
int func_80032E68(const u8 *msg)
{
    if (SQ()->count < 4) {
        FileSlot *slot = func_8002F0A8(msg[1]);

        if (slot != NULL) {
            u32 *req = (u32 *)slot->request;

            req[0x2C / 4] = msg[1];
            req[0x30 / 4] = msg[2];
            func_800507C8(D_800D2AB0[0], slot);
        }
    }
    return 3;
}

/* Number of queued file slots of priority class 0x14 (walks the queue with its cursor, which ends up cleared). */
// 0x80032EE0
int func_80032EE0(void)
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
 * 0x400 of D_800D2A94 while busy (announcing it once), clears it otherwise. */
// 0x80032F4C
void func_80032F4C(LevelInfo *level)
{
    u16 busy = 0;
    u16 found = 0;
    int queued = func_80032EE0();
    int x = (level->x >> 9) & 0x3F;
    int z = (level->z >> 9) & 0x3F;
    u32 *cells = (u32 *)D_80010000;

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
        if (!(D_800D2A94[0] & 0x400)) {
            func_8002CDB8(0xFF, 1000);
            func_8002CEAC(1);
        }
        D_800D2A94[0] |= 0x400;
    } else {
        D_800D2A94[0] &= ~0x400;
    }
}

/* Debug overlay: prints the cell word of the five cells around the player, one per line. */
// 0x800330EC
void func_800330EC(LevelInfo *level)
{
    char buf[0x30];
    u32 *cells = (u32 *)D_80010000;
    int i;
    int y = 0xB4;

    for (i = 0; i < 5; i++) {
        int idx = level->f28 + (s16)D_800234CC[i];
        u32 cell = cells[idx];

        sprintf(buf, D_800236C0, idx, cell, (cell >> 20) & 1 ? 0x4C : 0x20);
        Text_Draw(0xFF, 200, y, buf);
        y += 8;
    }
}

// 0x800331D0
void func_800331D0(void)
{
    u8 scene = D_800D28C7[0];

    if (scene == 0 || (u8)(scene - 0x10) < 2) {
        if (D_800D26F8[0] != NULL) {
            func_80032F4C((LevelInfo *)D_800D26F8[0]->field38);
        }
    }
}

/* Finds a queued slot of class `cls` whose request names the unit `key` (the key is at 0x2C as a byte and at 0x30
 * as a halfword for class 0x16, the other way round for the rest). Returns the slot and its other value in *out
 * (0xF when none). */
// 0x80033224
FileSlot *func_80033224(int key, int cls, int *out)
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
 * func_8003027C to drop the object they were loading and removes them from the queue. */
// 0x80033300
void func_80033300(FileSlot **keep)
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

                    func_8003027C((u16)obj, 1);
                    func_80050814(D_800D2AB0[0], cur);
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
MapObj *func_80033758(int x, int z)
{
    u32 *cells = (u32 *)D_80010000;
    u32 obj = cells[(s16)((x >> 15) + ((z >> 15) << 7))] & 0xF;

    return obj == 0xF ? NULL : MAP_OBJ(obj);
}

/* Address of the 8 byte record of the object's table (RayObj.params) that belongs to position (x, z) inside the
 * cell; NULL when the cell has no object. */
// 0x800337C8
u8 *func_800337C8(int x, int z)
{
    u32 *cells = (u32 *)D_80010000;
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
int func_80033864(const u8 *msg, int x, int z)
{
    MapObj *obj;

    if (msg == NULL) {
        return 0x20;
    }
    if ((msg[3] & 0x1F) != 0x15) {
        return msg[3];
    }
    obj = func_80033758(x, z);
    if (obj == NULL) {
        return 0x20;
    }
    return obj->f680[msg[3] >> 5];
}

/* Starts loading everything around the cell `cell`: first the neighbours that are wanted (flag bits 16..19 of the
 * cell and bit 4), dropping the objects that already show the cell and the slots that already load them. Class
 * 0x14 and 0x16 slots found for a neighbour are kept, all other slots of those classes are cancelled. Then a slot
 * is queued for every neighbour, one for func_8002F990 (the neighbour check) and the overlay one. */
// 0x80033454
void func_80033454(int cell, u32 queue)
{
    s16 list[5];
    FileSlot *keys[11];
    int obj;
    u32 *cells = (u32 *)D_80010000;
    u16 want;
    u16 i;
    u16 n = 0;
    FileSlot *slot;
    s32 *req;

    keys[5] = NULL;
    func_80031BF0();
    want = ((cells[(s16)cell] >> 16) & 0xF) | 0x10;
    for (i = 0; i < 5; i++) {
        list[i] = -1;
        keys[i] = NULL;
        if ((want & (1 << i)) == (1u << i)) {
            list[i] = cell + D_800234CC[i];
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
        slot = func_80033224(list[i], 0x1400, &obj);
        if (slot != NULL) {
            keys[n++] = slot;
            MAP_OBJ(obj)->f00 = 0;
            MAP_OBJ(obj)->unit->f0A = 0;
            list[i] = -1;
        }
        slot = func_80033224(list[i], 0x1600, &obj);
        if (slot != NULL) {
            keys[n++] = slot;
            MAP_OBJ(obj)->f00 = 0;
            MAP_OBJ(obj)->unit->f0A = 0;
            list[i] = -1;
        }
    }
    func_80033300(keys);
    for (i = 0; i < 5; i++) {
        if (list[i] != -1) {
            slot = func_8003178C(list[i]);
            if (slot != NULL) {
                func_800507C8(queue, slot);
            }
        }
    }
    slot = func_80050364((FileCb)func_8002F990, -1);
    if (slot != NULL) {
        slot->flags = (u8)slot->flags | 0x1800;
        ((s32 *)slot->request)[0] = (s16)cell;
        ((s32 *)slot->request)[1] = 0xFF;
        func_800507C8(queue, slot);
    }
    func_80031D1C();
}
