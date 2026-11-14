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
