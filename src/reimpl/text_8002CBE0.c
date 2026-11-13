/* Unattributed code 0x8002CBE0-... (segment text_8002CBE0): reimplementation (behaviour-equivalent, not byte-matching). */
/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const */
#include "game.h"

/* A text slot of Strings_SlotTable (20 bytes). */
typedef struct StringSlot {
    u32 buffer;                   /* 0 = free */
    u32 unk4;
    u32 id;
    u16 c;
    u16 a;
    u16 unk10;
    s8 kind;
    u8 pad13;
} StringSlot;

/* 0x8002CBE0 */
int Asset_Frontend_Load(int a, AssetEntry *entry, int b)
{
    /* The loaders take the asset by address in an int, as the original does (32-bit target). */
    return Strings_Func((u16)a, (int)entry, (s8)b, D_8006A084);
}

/* 0x8002CC0C */
int func_8002CC0C(int id, int kind, u32 value)
{
    return Strings_Func(0, id, (s8)kind, value);
}

/* Resets the message state and loads the message strings (file D_8007C750) unless `which` is 0xFF. */
// 0x8002CC40
int func_8002CC40(int which)
{
    int result = 0;

    D_80069D9C = 0;
    D_80069DA0 = 0;
    D_80069DA4 = func_8002C59C();

    if ((u16)which != 0xFF) {
        result = Strings_Func(0, (int)&D_80061CB0[D_8007C750[0]], 0x30, (u32)D_80071CB8);
    }

    D_80069D9C = 0;
    D_80069DA0 = 0;
    D_80069DA6 = -1;
    return result;
}

/* Hands every used text slot to func_8002C944 until one of them accepts; returns its result or 0. */
// 0x8002CCCC
int func_8002CCCC(int arg)
{
    StringSlot *slot = (StringSlot *)Strings_SlotTable;
    u16 i;

    for (i = 0; i < 4; i++, slot++) {
        if (slot->buffer != 0) {
            int r = func_8002C944((u32 *)slot, (void *)slot->buffer, slot->id, slot->kind,
                                  slot->a, (u16)arg, slot->c);
            if (r != 0) {
                return r;
            }
        }
    }
    return 0;
}

// 0x8002CD74
u16 func_8002CD74(void)
{
    return D_8006A080;
}

// 0x8002CD80
void func_8002CD80(int a)
{
    if (func_8002CCCC((u16)a) == 0) {
        D_8006A080 = a;
    }
}

/* Selects message `id` (0xFF = the special one) and how long it stays: count * 2 (made even, 16 bits)
 * * 1.25 frames. Messages 0..7 can only be shown as often as their counter allows. */
// 0x8002CDB8
void func_8002CDB8(int id, int count)
{
    u32 id16 = id & 0xFFFF;

    if (id16 == 0xFF) {
        D_80069D9C = 0x7D00;
        D_80069DA6 = (s16)id;
        D_80069DA0 = D_80071DF0[0];
        return;
    }

    if (id16 < 8) {
        u8 left = D_80069D94[id16];

        if (left == 0) {
            return;
        }
        if (left != 0xFF) {
            D_80069D94[id16] = left - 1;
        }
    }

    D_80069DA6 = (s16)id;
    D_80069DA0 = D_80071CB8[id16];
    D_80069D9C = (((count * 2) & 0xFFFE) * 125) / 100;
}

/* Clears the current message if it is `id`, or if `id` is 0xFE. */
// 0x8002CE7C
void func_8002CE7C(int id)
{
    id &= 0xFFFF;                 /* the original masks the argument itself */
    if (id == D_80069DA6 || id == 0xFE) {
        D_80069DA0 = 0;
        D_80069D9C = 0;
        D_80069DA6 = -1;
    }
}
