/* cflags: -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x80026DAC-0x80028800: small helpers of the mocap actors (selector tables, IFF handlers that
 * register actor data, pose bookkeeping).
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Field `off` of the object `o` as type T (the full actor structure is not known yet). */
#define FLD(o, off, T) (*(T *)((u8 *)(o) + (off)))

extern u8 D_800D28AE[];
extern s16 D_8006A048, D_8006A04A;
extern u32 D_8006A040, D_8006A044;

typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;
extern AssetRec8 D_80070D20[];

void nAsset_nEntrySetup(u8 *p);

/* Keeps the maximum of the two time counters (they are cleared every call; also while D_800D28AE is zero). */
// 0x80027184
void func_80027184(void)
{
    if (D_800D28AE[0] == 0) {
        D_8006A04A = 0;
        D_8006A048 = 0;
    }
    if (D_8006A04A < (s16)D_8006A03A) {
        D_8006A04A = D_8006A03A;
    }
    if (D_8006A048 < (s16)D_8006A03C) {
        D_8006A048 = D_8006A03C;
    }
    D_8006A03A = 0;
    D_8006A03C = 0;
}

/* Searches the table behind f8CC (u16 count at +2, 4 byte entries from +8) for an entry that has the letter 'C'
 * in one of its last three bytes; returns the first byte of that entry times 256, 0 if there is none. */
// 0x800271EC
int func_800271EC(MocapObj *obj)
{
    u8 *table = (u8 *)obj->f8CC;
    int i;

    if (table != 0) {
        int count = FLD(table, 2, u16);

        for (i = 0; i < count; i++) {
            u8 *e = table + 8 + i * 4;

            if (e[1] == 'C' || e[2] == 'C' || e[3] == 'C') {
                return e[0] << 8;
            }
        }
    }
    return 0;
}

/* Releases the two selector table slots a model entry holds. */
// 0x80027278
void func_80027278(ModelEntry *entry)
{
    if (entry->f6 != 0xFF) {
        D_80070CF0[entry->f6] = 0;
        entry->f6 = 0xFF;
    }
    if (entry->f7 != 0xFF) {
        D_80070CC0[entry->f7] = 0;
        entry->f7 = 0xFF;
    }
}

/* IFF handler "WEI": stores the data in the first free slot of D_80070CC0 (10 slots) and remembers the slot in the
 * model entry named by the id. Returns 0. */
// 0x800272C8
int Actor_WEI_Handler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ModelEntry *entry = Models_GetEntry((u16)Core_NumStrToInt(id + 1));
    s16 i;

    if (entry != 0) {
        for (i = 0; i < 10; i++) {
            if (D_80070CC0[i] == 0) {
                D_80070CC0[i] = (u32)data;
                entry->f7 = i;
                break;
            }
        }
    }
    return 0;
}

/* IFF handler for skeletons: like Actor_WEI_Handler, but with D_80070CF0 and the model entry's f6. */
// 0x8002735C
int Actor_SkeletonHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ModelEntry *entry = Models_GetEntry((u16)Core_NumStrToInt(id + 1));
    s16 i;

    if (entry != 0) {
        for (i = 0; i < 10; i++) {
            if (D_80070CF0[i] == 0) {
                D_80070CF0[i] = (u32)data;
                entry->f6 = i;
                break;
            }
        }
    }
    return 0;
}

/* IFF handler that byte swaps four halfwords of the data and registers it under the number in the id. Returns 0. */
// 0x80027404
int Actor_N_Handler(u8 *data, const char *id, u32 size, u32 arg)
{
    u16 num = Core_NumStrToInt(id + 1);

    nAsset_nEntrySetup(data);
    nAsset_nEntrySetup(data + 2);
    nAsset_nEntrySetup(data + 4);
    nAsset_nEntrySetup(data + 6);
    D_80070D20[num].data = (u32)data;
    FLD(&D_80070D20[num], 4, u16) = 0;
    return 0;
}

/* Resets an actor to its initial state. */
// 0x8002760C
void func_8002760C(u8 *a)
{
    int i;

    FLD(a, 2, u16) = 0xFFFF;
    FLD(a, 0x10D0, u16) = 0xFFFF;
    FLD(a, 0x10D2, u16) = 0xFFFF;
    FLD(a, 0x11BA, u16) = 0xFFFF;
    FLD(a, 0x11BF, u8) = 0xFF;
    FLD(a, 0x11C2, u16) = 0x400;
    FLD(a, 0x8CC, u32) = 0;
    FLD(a, 0x14, u32) = 0;
    FLD(a, 8, u16) = 0;
    FLD(a, 0x11B8, u16) = 0;
    FLD(a, 6, u16) = ONE;
    FLD(a, 0xC, u32) = 0;
    FLD(a, 0x10, u32) = 0;
    for (i = 0; i < 3; i++) {
        FLD(a, 0x11BC + i, u8) = 0;
    }
    FLD(a, 0, u16) &= 0xFFD5;
}

/* Clears `count` records of D_80070D20 from `first` on. */
// 0x8002773C
void func_8002773C(u16 first, u16 count)
{
    u16 i;

    for (i = 0; i < count; i++) {
        D_80070D20[first + i].data = 0;
    }
}

/* Splits the two position accumulators into whole units (/256, toward zero): the whole parts go to out[0] and
 * out[2] and are taken off the accumulators. */
// 0x80027898
void func_80027898(u8 *a, s16 *out)
{
    out[0] = FLD(a, 0x10E8, s32) / 256;
    out[2] = FLD(a, 0x10F0, s32) / 256;
    FLD(a, 0x10E8, s32) -= out[0] << 8;
    FLD(a, 0x10F0, s32) -= out[2] << 8;
}

/* Second value of the registered record the u16 at +2 points to, 0 if there is none. */
// 0x80027930
int nAsset_GetAsset(const u16 *p)
{
    u8 *rec = (u8 *)D_80070D20[p[1]].data;

    return rec != 0 ? FLD(rec, 4, u16) : 0;
}

/* Fixed chain of scalings: a * 127 * 1024 / 100 * 90 / 60 * 256 / 10000. */
// 0x8002796C
int func_8002796C(int a)
{
    int x = (int)((u32)a * 127u << 10);
    int q1 = x / 100;
    int q2 = (int)((u32)q1 * 90u) / 60;

    return (int)((u32)q2 << 8) / 10000;
}

/* Starts the movement of a stopped actor: clears the flags that were set while it ran. */
// 0x80027F4C
void func_80027F4C(MocapObj *obj)
{
    u8 *a = (u8 *)obj;

    if (obj->f8CC != 0 && (FLD(a, 0, u16) & 0x20)) {
        FLD(a, 0x11C4, u16) = 0;
        FLD(a, 0, u16) &= 0xF727;
        obj->f10D4 = FLD(obj->f8CC, 0, u16) << 8;
    }
}

/* While D_80069D76 is 1: adds the change of the two global positions since the last call (/16) to the actor's
 * accumulators and remembers the new positions. */
// 0x800287B4
void func_800287B4(u8 *a)
{
    u32 x, y;

    if (D_80069D76 != 1) {
        return;
    }
    x = D_8006A040;
    y = D_8006A044;
    FLD(a, 0x10E8, s32) += (s32)(x - FLD(a, 0xC, u32)) >> 4;
    FLD(a, 0x10F0, s32) += (s32)(y - FLD(a, 0x10, u32)) >> 4;
    FLD(a, 0xC, u32) = x;
    FLD(a, 0x10, u32) = y;
}

extern u8 D_8006A1F0[];          /* six actors, 0x11CC bytes each */

/* Resets an actor and sets its bit 0 (active). */
// 0x80027688
void func_80027688(u8 *a)
{
    func_8002760C(a);
    FLD(a, 0, u16) |= 1;
}

/* Resets the six actors of D_8006A1F0. */
// 0x800276C0
void func_800276C0(void)
{
    s16 i;

    for (i = 0; i < 6; i++) {
        func_8002760C(D_8006A1F0 + i * 0x11CC);
    }
}

/* ---- level setup and actor control ------------------------------------------------------------------------------ */

extern RayObj *D_8006A024;       /* the world object of the current map selector */
extern u32 D_8006A088;           /* the stack pointer that SetSp returned */
extern u16 D_8006A02A;           /* size of the angle table in bytes */
extern u16 D_8006A030, D_8006A032;
extern u16 D_8007C7F0[], D_8007C7F2[], D_8007C7F4[], D_8007C7F8[];     /* fog / view values and the angle table */
extern u16 D_80061A1C[];         /* nine entries of 0x28 bytes, the first two halfwords are cleared */
extern u32 D_800721E8[], D_800721F0[];                                  /* camera position */
u32 SetSp(u32 sp);
void SetFogNearFar(int near, int far, int scr);
int nAsset_Exist(u16 id);
int func_80027BE4(MocapObj *obj, u32 id, u32 speed);
int func_800279EC(u8 *a, u32 id, u32 speed);
void func_80027688(u8 *a);

/* Finds the middle cell of the map from the camera position, picks the world object of map selector `sel` and runs the
 * two view set-up steps on the stack of the scratchpad. */
// 0x80026DAC
void func_80026DAC(s16 sel)
{
    s16 row, col;

    col = (s32)D_800721E8[0] / 0x8000;
    D_8006A020 = col;
    row = (s32)D_800721F0[0] / 0x8000;
    D_8006A022 = row;
    D_8006A01E = col + (row << 7);
    D_8006A024 = &D_800791D8[*(u32 *)(D_80010000 + sel * 4) & 0xF];
    D_8006A088 = SetSp(0x1F8003F8);
    func_80025BE8();
    func_8002634C();
    SetSp(D_8006A088);
}

/* Reads the table of (angle, scale) pairs at D_8007C7F8: remembers the table, the last angle and its size, derives the
 * view distance from the largest scale and the cosine of the last angle, sets the fog and clears nine slots. */
// 0x80026E80
void func_80026E80(void)
{
    u16 *p = D_8007C7F8;
    s16 maxScale = 0;
    u16 angle;
    s16 scale;
    s16 i;

    D_8006A018 = p;
    D_8006A02A = 0;
    do {
        angle = *p++;
        scale = *p++;
        D_8006A028 = angle;
        if (maxScale < scale) {
            maxScale = scale;
        }
        D_8006A02A += 2;
    } while ((s16)angle > 0);
    angle = -angle;
    D_8006A02C = (maxScale << 22) / D_80062C50[((((s16)angle) >> 1) + 0x400) & 0xFFF];
    D_8006A032 = D_8007C7F0[0];
    D_8006A030 = D_8007C7F2[0];
    D_8006A028 = angle;
    D_8006A01C = D_8007C7F4[0];
    SetFogNearFar(D_8007C7F0[0], D_8007C7F2[0], 0x100);
    for (i = 0; i < 9; i++) {
        D_80061A1C[i * 0x14 + 1] = 0;
        D_80061A1C[i * 0x14] = 0;
    }
}

/* Selects the actors: 0xFE resets the whole set (func_80027000), otherwise every actor that is not bit 2 marked is reset
 * and activated and the table records 0x70.. (0xF4 of them) are cleared. */
// 0x800277A8
void func_800277A8(u16 which)
{
    s16 i;

    if (which == 0xFE) {
        func_80027000();
        return;
    }
    for (i = 0; i < 6; i++) {
        u8 *a = D_8006A1F0 + i * 0x11CC;

        if (!(FLD(a, 0, u16) & 4)) {
            func_80027688(a);
        }
    }
    func_8002773C(0x70, 0xF4);
}

// 0x8002786C
void func_8002786C(void)
{
    func_800276C0();
    func_8002773C(0, 0x70);
}

/* Sets the movement data of the animation `id` for an actor: speed `speed` (1/4096 units), sizes from the animation's
 * record: the step length (record +0xC / 10 * actor +4, scaled by the speed) and the two ground speeds from the
 * wave function of the record's angles (or a timing when flag 0x2000 is set). Returns the step length. */
// 0x800279EC
int func_800279EC(u8 *a, u32 id, u32 speed)
{
    u8 *rec = (u8 *)D_80070D20[(u16)id].data;
    int step, len;
    s32 q;

    FLD(a, 6, u16) = speed;
    step = (s16)(((s16)((s16)FLD(rec, 0xC, u16) / 20) * FLD(a, 4, u16)) / ONE);
    len = (step * (u16)speed) / ONE;
    if (FLD(a, 0, u16) & 0x2000) {
        q = (s16)(((FLD(rec, 8, u16) + 1) << 8) / (s16)len);
        FLD(a, 0x10D8, u32) = 0;
        FLD(a, 0x10E0, u32) = 0;
        FLD(a, 0x10DC, s32) = 0x800 / (q + 1);
    } else {
        len = (s16)len;
        FLD(a, 0x10D8, s32) = func_8002796C((s16)FLD(rec, 0, u16)) * len / 256;
        FLD(a, 0x10E0, s32) = func_8002796C((s16)FLD(rec, 2, u16)) * len / 256;
        FLD(a, 0x10DC, u32) = 0;
    }
    if ((FLD(a, 0, u16) & 0x800) && FLD(a, 2, u16) != 1) {
        FLD(a, 0x10E0, s32) += 0x7D0;
    }
    return (s16)len;
}

/* Switches the actor to the animation `id` at `speed`; 0 when it is refused (the current one cannot be interrupted, the
 * id is 0xFFFF / unknown, or the actor is blocked), else 1. */
// 0x80027BE4
int func_80027BE4(MocapObj *obj, u32 id, u32 speed)
{
    u8 *a = (u8 *)obj;
    int i;

    if ((s32)(obj->f10D4 >> 8) < FLD(obj->f8CC, 0, u16) && (FLD(a, 0, u16) & 0x80)) {
        return 0;
    }
    if ((u16)id == 0xFFFF) {
        return 0;
    }
    if (!(u16)nAsset_Exist((u16)id)) {
        return 0;
    }
    if (FLD(a, 0, u16) & 8) {
        return 0;
    }
    if (FLD(a, 0x11BF, s8) != -1 && FLD(a, 0x11C2, s16) > 0) {
        FLD(a, 0x11C0, u16) = FLD(a, 0x11C2, s16);
        FLD(a, 0x10D0 + FLD(a, 0x11BF, s8) * 2, u16) = 0xFFFE;
        FLD(a, 0x10D0 + (1 - FLD(a, 0x11BF, s8)) * 2, u16) = 0xFFFF;
    } else {
        FLD(a, 0x11C0, u16) = 0;
        FLD(a, 0x10D0, u16) = 0xFFFF;
        FLD(a, 0x10D2, u16) = 0xFFFF;
    }
    FLD(a, 0x10D4, u32) = 0;
    FLD(a, 2, u16) = id;
    obj->f8CC = D_80070D20[(u16)id].data + 8;
    func_800279EC(a, (u16)id, (u16)speed);
    FLD(a, 0x10E8, u32) = 0;
    FLD(a, 0x10EC, u32) = 0;
    FLD(a, 0x10F0, u32) = 0;
    FLD(a, 0xC, u32) = 0;
    FLD(a, 0x10, u32) = 0;
    FLD(a, 0x11C8, u32) = 0;
    FLD(a, 0x11B8, u16) = 0;
    FLD(a, 0, u16) = (FLD(a, 0, u16) & 0xDB27) | 0x20;
    for (i = 0; (s16)i < 3; i++) {
        FLD(a, 0x11BC + (s16)i, u8) = 0;
    }
    return 1;
}

/* Starts animation `id` at normal speed unless it is already running. Returns the result of func_80027BE4 or 0. */
// 0x80027D7C
int func_80027D7C(u8 *a, u32 id)
{
    int r = 0;

    if (FLD(a, 2, u16) != (u16)id) {
        r = func_80027BE4((MocapObj *)a, (u16)id, ONE) & 0xFFFF;
        FLD(a, 0x14, u32) = 0;
        FLD(a, 8, u16) = 0;
    }
    return r;
}

/* Like func_80027D7C with a speed; when `id` is already running only the speed changes (func_800279EC). */
// 0x80027DC4
int func_80027DC4(u8 *a, u32 id, u32 speed)
{
    if (FLD(a, 2, u16) != (u16)id) {
        int r = func_80027BE4((MocapObj *)a, (u16)id, (u16)speed) & 0xFFFF;

        FLD(a, 0x14, u32) = 0;
        FLD(a, 8, u16) = 0;
        return r;
    }
    func_800279EC(a, FLD(a, 2, u16), (u16)speed);
    return 0;
}

/* Resets all six actors (movement state, bit 0 kept/set) and empties the three registration tables (D_80070D20 with 0x164
 * records, D_80070CC0 and D_80070CF0 with 10 slots each). */
// 0x80027000
void func_80027000(void)
{
    s16 i, j;

    for (i = 0; i < 6; i++) {
        u8 *a = D_8006A1F0 + i * 0x11CC;
        u16 flags = FLD(a, 0, u16);

        FLD(a, 0x11C2, u16) = 0x400;
        FLD(a, 0x8CC, u32) = 0;
        FLD(a, 2, u16) = 0xFFFF;
        FLD(a, 0x14, u32) = 0;
        FLD(a, 8, u16) = 0;
        FLD(a, 4, u16) = ONE;
        FLD(a, 6, u16) = ONE;
        FLD(a, 0x10D0, u16) = 0xFFFF;
        FLD(a, 0x10D2, u16) = 0xFFFF;
        FLD(a, 0x11C0, u16) = 0;
        FLD(a, 0x11BF, u8) = 0xFF;
        FLD(a, 0xC, u32) = 0;
        FLD(a, 0x10, u32) = 0;
        FLD(a, 0, u16) = flags | 1;
        for (j = 0; j < 3; j++) {
            FLD(a, 0x11BC + j, u8) = 0;
        }
    }
    for (i = 0; i < 0x164; i++) {
        D_80070D20[i].data = 0;
    }
    for (i = 0; i < 10; i++) {
        D_80070CC0[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        D_80070CF0[i] = 0;
    }
}

/* Releases the first active actor (bit 0): clears its movement state and flags and the twelve 16 byte records at +0x10F8
 * (three words each). Returns the actor, 0 if none is active. */
// 0x8002747C
u8 *func_8002747C(void)
{
    s16 i, j;

    for (i = 0; i < 6; i++) {
        u8 *a = D_8006A1F0 + i * 0x11CC;

        if (FLD(a, 0, u16) & 1) {
            FLD(a, 4, u16) = ONE;
            FLD(a, 6, u16) = ONE;
            FLD(a, 0, u16) = 0;
            FLD(a, 0x18, u32) = 0;
            FLD(a, 0x1C, u32) = 0;
            FLD(a, 0x8CC, u32) = 0;
            FLD(a, 2, u16) = 0xFFFF;
            FLD(a, 0x14, u32) = 0;
            FLD(a, 8, u16) = 0;
            FLD(a, 0x10D4, u32) = 0;
            FLD(a, 0x10D0, u16) = 0xFFFF;
            FLD(a, 0x10D2, u16) = 0xFFFF;
            FLD(a, 0x11BA, u16) = 0xFFFF;
            FLD(a, 0x11BF, u8) = 0xFF;
            FLD(a, 0x11C0, u16) = 0;
            FLD(a, 0x11C2, u16) = 0x400;
            FLD(a, 0x11B8, u16) = 0;
            FLD(a, 0xA, u8) = 0;
            FLD(a, 0x11C4, u16) = 0xFFFF;
            FLD(a, 0xC, u32) = 0;
            FLD(a, 0x10, u32) = 0;
            FLD(a, 0x11C8, u32) = 0;
            for (j = 0; j < 3; j++) {
                FLD(a, 0x11BC + j, u8) = 0;
            }
            for (j = 0; j < 12; j++) {
                FLD(a, 0x10F8 + j * 16, u32) = 0;
                FLD(a, 0x10FC + j * 16, u32) = 0;
                FLD(a, 0x1100 + j * 16, u32) = 0;
            }
            return a;
        }
    }
    return 0;
}
