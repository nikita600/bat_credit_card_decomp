/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls */
/* OVERLAY2.OVL 0x800BE780-0x800BED5C: loading of the clue / event data of a level (records for the event, group and
 * position tables) from a sub file of the level file. */
#include "ovl2.h"

#ifndef EV_KIND
#define EV_KIND(r) (((r)->flags >> 9) & 7)
#endif

// 0x800BE780
/* Clears the event tables (positions D_800D3D30, records D_800D2FE0, groups D_800D3AD0), loads the sub file `sub` of the
 * file `key` and copies its records into those tables: each record is 0x14 bytes, the first word is the tag (bit 0x10000 =
 * group, 0x20000 = position, otherwise event record; the low halfword is the index), the data follows. A fatal error is
 * reported for a missing sub file, a failed allocation or an index out of range. Returns 0, or the non-zero result of
 * Asset_Setup_2 when the sub file cannot be set up. */
int CluesHandler(u32 key, const u8 *sub)
{
    AssetEntry *entry;
    s32 size;
    int res;
    u8 *buf;
    s16 i;
    u32 *tag;
    u8 *data;

    D_800D3DB0 = 0;
    for (i = 0; i < 0x20; i++) {
        D_800D3D30[i].x = 0;
        D_800D3D30[i].y = 0;
    }
    for (i = 0; i < 200; i++) {
        D_800D2FE0[i].flags = 0;
    }
    for (i = 0; i < 0x32; i++) {
        D_800D3AD0[i].f00 = 0xFF;
        D_800D3AD0[i].flags = 0x10;
    }

    entry = &D_80061CB0[key];
    size = Mcd_GetSubFileSize((u32)entry, sub);
    if (size == 0) {
        CORE_FAIL(D_8008F4F8, 0x1E2);
    }
    buf = Memory_Alloc(size);
    if (buf == 0) {
        CORE_FAIL(D_8008F4F8, 0x1E7);
    }
    res = Asset_Setup_2(entry, buf, sub);
    if (res != 0) {
        return res;
    }

    tag = (u32 *)buf;
    data = buf + 4;
    while ((s32)*tag != -1) {
        u32 t = *tag;
        s16 idx = (s16)t;

        if (t & 0x10000) {
            EvGroup *g;

            if (idx >= 0x32) {
                CORE_FAIL(D_8008F4F8, 0x208);
            }
            g = &D_800D3AD0[idx];
            Core_CopyTo(g, data, 0xC);
            if (Core_Flags & 0x400) {
                g->flags |= 0x60;
            }
        } else if (t & 0x20000) {
            if (idx >= 0x20) {
                CORE_FAIL(D_8008F4F8, 0x21F);
            }
            Core_CopyTo(&D_800D3D30[idx], data, 4);
        } else {
            EvRec *r;

            if (idx >= 200) {
                CORE_FAIL(D_8008F4F8, 0x22B);
            }
            r = &D_800D2FE0[idx];
            Core_CopyTo(r, data, 0xE);
            if (Core_Flags & 4) {
                r->flags |= 0x1000;
            }
            if (r->flags & 0x1000) {
                r->b0B |= 0x80;
            }
        }
        tag += 5;
        data += 0x14;
    }
    Asset_Clean_Data(buf);
    return 0;
}

// 0x800BEB7C
/* Reloads the clue data of the current level (D_800D28C3) when it differs from the last loaded one (D_800D1B94): builds the
 * sub file name with sprintf from the level number, collects the sub types of the fired kind 7 events (unless `keep` is
 * 0xFF), runs CluesHandler(2, name), sets up D_80061CD8, re-fires the kind 7 events that were collected, then reshuffles
 * with func_800BEE44. Always clears D_800D1B97. */
void func_800BEB7C(u32 keepArg)
{
    struct {
        char name[8];
        u16 list[36];
    } l;
    u16 keep = keepArg;
    u16 level = D_800D28C3[0];
    u32 n;
    u16 skip;
    u16 i;

    if (D_800D1B94 != level) {
        D_800D1B94 = level;
        n = 0;
        sprintf(l.name, D_8008F510, level + 0x31);
        skip = (keep == 0xFF);
        if (!skip) {
            for (i = 0; i < 200; i++) {
                if (EV_KIND(&D_800D2FE0[i]) == 7 && (D_800D2FE0[i].flags & 0x1000)) {
                    l.list[n] = D_800D2FE0[i].b02;
                    n++;
                }
            }
        }
        if (CluesHandler(2, (u8 *)l.name) != 0) {
            CORE_FAIL(D_8008F4F8, 0x282);
        }
        Asset_Setup(&D_80061CD8);
        if (!skip) {
            for (i = 0; i < 200; i++) {
                if (EV_KIND(&D_800D2FE0[i]) == 7 && n != 0) {
                    u32 j;

                    for (j = 0; j < n; j++) {
                        if (l.list[j] == D_800D2FE0[i].b02) {
                            func_800BEEF8(i);
                            l.list[j] = 0;
                        }
                    }
                }
            }
        }
        func_800BEE44();
    }
    D_800D1B97 = 0;
}
