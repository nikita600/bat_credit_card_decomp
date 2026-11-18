/* cflags: -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-jump-tables -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80033758-0x8003513C: hypothetical source file core/mapquery.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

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

extern u32 D_800627EC[];         /* [4]: offsets per quarter of the cell */

extern u32 D_800627FC[];         /* [4] */

extern u8 D_800D28B8[];

int GetBlockFloorHeight(void);         /* overlay functions, TODO: names */

int GetBlockCeilingHeight(void);

FileSlot *FindObjectInBox(void *pos, void *list, int a, int b);

#define CLAMP_CELL(t) ((t) >= 0x200 ? 0x1FF : (t) < 0 ? 0 : (t))

extern u16 SlopePushStrengths[];         /* slope push strength per step of 10 of the speed */

int IsEnemyDeadOrMissing(int a);        /* overlay function, TODO: name */

extern u16 SlopeStepLength[];         /* [0]: step length of a slope */

int CreateEffectEmitter(void *pos, int a);                  /* overlay function, TODO: name */

int ApproxDistance3D(const void *obj, void *pos);

void StartObjectScript(void *pos, u32 a, int b);              /* overlay function, TODO: name */

void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);

int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);

void PlaySoundAtSource(u32 *obj, int a, s16 *slot, int flag);

void StopSourceSoundInSlot(u32 *obj, int a, s16 *slot);

void BreakModelIntoDebris(u32 *obj, u32 a);                 /* overlay function, TODO: name */

void ApplyAreaDamage(Fsm *f, u32 *obj, int a, int b, int c);      /* overlay functions, TODO: names */

void ApplyHit(void *who, Fsm *f, int a, int b);

u32 GetGroundDistanceShifted(u32 *obj, u32 *level);                   /* overlay function, TODO: name */

void StopSourceSound(const void *pos, int sound);

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);

void SetEffectMode(int a);

void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */

void CreateMuzzleFlash(u32 *obj, int a);

void EndMuzzleFlash(u32 *obj);

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */

void ApplyRotMatrix(s16 *v, s32 *out);                  /* PsyQ: rotates the vector by the GTE rotation matrix */

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);

s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);

void DrawObjectShadow(u8 *who, u32 *shape);

s16 GetObjectFacingAngle(u8 *shape);                                /* overlay function, TODO: name */

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);

void LookupActorCell(Fsm *f, u8 *obj, const void *table);       /* overlay functions, TODO: names */

void RegisterActorInCell(u8 *obj, int a);

void SetupCameraFromActorAndJump(u32 a, u8 *obj, s16 *rot, s16 *pos);

void SetCurrentCameraBlock(u32 a);

void SetVehicleMode(u8 *obj);                                  /* overlay functions, TODO: names */

void ResetCameraModes(u32 a);

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */

u16 IsInMissionProgressWindow(u8 a, u8 b);

void SetupModelPlacement(int model, u8 *obj);

void MarkModelCells(int model, u8 *cell, u8 *obj, int a);

void InsertSlotAtFront(void *list, void *node);

u32 GetGroundDistance(u8 *obj, u8 *level, s32 *out);

FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);

int AngleToDirectionNumber(int angle);

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect { u16 x, y, w, h; } MapRect;

void SetDrawArea(void *p, Rect *r);                           /* PsyQ */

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
