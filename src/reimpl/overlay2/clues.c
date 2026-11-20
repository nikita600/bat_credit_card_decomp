/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800BE5E0-0x800BED5C: hypothetical source file overlay2/clues.c (likely; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/clues.h"
#include "core/asset.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "overlay2/events.h"
#include "core/debug.h"

#ifndef EV_KIND
#define EV_KIND(r) (((r)->flags >> 9) & 7)
#endif

// 0x800BE5E0
/* Maps an id: 0x19 -> 0x77, 0x1B -> 0x100, anything else -> id + 0x78 (16 bit). */
u16 MapEventIdToIndex(u32 id)
{
    u32 v = id & 0xFFFF;

    if (v == 0x19) {
        return 0x77;
    }
    if (v == 0x1B) {
        return 0x100;
    }
    return (id + 0x78) & 0xFFFF;
}

// 0x800BE614
/* Empty function. */
void EmptyOvl2Function(void)
{
}

// 0x800BE61C
/* Event counter access: maps the id with MapEventIdToIndex to an index into the byte table GlobalByteTable (ids of 0x100 and more give 0)
 * and, for the ids below 0x1A, changes the counter by the sign of `delta` by the kind of the id: ids 0, 6..10, 14, 15, 17..22,
 * 24 set the flag to 1 (delta > 0); ids 1..5 count up (below 0xFE) or down (above 0); ids 11, 12, 16, 23, 25 count up below 4 and id
 * 13 up below 6. Returns the counter value. */
u16 ChangeEventCounter(u32 id_, int delta, int unused)
{
    u32 id = id_ & 0xFFFF;
    u32 idx = MapEventIdToIndex(id);
    u8 *t = GlobalByteTable;

    if ((idx & 0xFFFF) >= 0x100) {
        return 0;
    }
    if (id >= 0x1A) {
        return 0;
    }
    switch (id) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if ((s16)delta > 0) {
            if (t[idx & 0xFFFF] < 0xFE) {
                t[idx & 0xFFFF] = t[idx & 0xFFFF] + 1;
            }
        } else if ((s16)delta < 0) {
            if (t[idx & 0xFFFF] != 0) {
                t[idx & 0xFFFF] = t[idx & 0xFFFF] - 1;
            }
        }
        break;
    case 11:
    case 12:
    case 16:
    case 23:
    case 25:
        if ((s16)delta > 0 && t[idx & 0xFFFF] < 4) {
            t[idx & 0xFFFF] = t[idx & 0xFFFF] + 1;
        }
        break;
    case 13:
        if ((s16)delta > 0 && t[idx & 0xFFFF] < 6) {
            t[idx & 0xFFFF] = t[idx & 0xFFFF] + 1;
        }
        break;
    default:
        if ((s16)delta > 0) {
            t[idx & 0xFFFF] = 1;
        }
        break;
    }
    return t[idx & 0xFFFF];
}

// 0x800BE754
/* Event counter access for the event record r (type byte at +2): ChangeEventCounter with the signed step `dir`. */
u16 ChangeEventRecordCounter(EventRecord *r, int dir)
{
    return ChangeEventCounter(r->b02, (s16)dir, 0) & 0xFFFF;
}

// 0x800BE780
/* Clears the event tables (positions EventPositions, records EventRecords, groups EventGroups), loads the sub file `sub` of the
 * file `key` and copies its records into those tables: each record is 0x14 bytes, the first word is the tag (bit 0x10000 =
 * group, 0x20000 = position, otherwise event record; the low halfword is the index), the data follows. A fatal error is
 * reported for a missing sub file, a failed allocation or an index out of range. Returns 0, or the non-zero result of
 * LoadSubFile when the sub file cannot be set up. */
int CluesHandler(u32 key, const u8 *sub)
{
    AssetEntry *entry;
    s32 size;
    int res;
    u8 *buf;
    s16 i;
    u32 *tag;
    u8 *data;

    FiredEventCount = 0;
    for (i = 0; i < 0x20; i++) {
        EventPositions[i].x = 0;
        EventPositions[i].y = 0;
    }
    for (i = 0; i < 200; i++) {
        EventRecords[i].flags = 0;
    }
    for (i = 0; i < 0x32; i++) {
        EventGroups[i].first = 0xFF;
        EventGroups[i].flags = 0x10;
    }

    entry = &AssetTable[key];
    size = GetSubFileSize((u32)(uptr)entry, sub);
    if (size == 0) {
        CORE_FAIL(ClueSourceName, 0x1E2);
    }
    buf = AllocMemory(size);
    if (buf == 0) {
        CORE_FAIL(ClueSourceName, 0x1E7);
    }
    res = LoadSubFile(entry, buf, sub);
    if (res != 0) {
        return res;
    }

    tag = (u32 *)buf;
    data = buf + 4;
    while ((s32)*tag != -1) {
        u32 t = *tag;
        s16 idx = (s16)t;

        if (t & 0x10000) {
            EventGroup *g;

            if (idx >= 0x32) {
                CORE_FAIL(ClueSourceName, 0x208);
            }
            g = &EventGroups[idx];
            CopyBytes(g, data, 0xC);
            if (GameFlags & 0x400) {
                g->flags |= 0x60;
            }
        } else if (t & 0x20000) {
            if (idx >= 0x20) {
                CORE_FAIL(ClueSourceName, 0x21F);
            }
            CopyBytes(&EventPositions[idx], data, 4);
        } else {
            EventRecord *r;

            if (idx >= 200) {
                CORE_FAIL(ClueSourceName, 0x22B);
            }
            r = &EventRecords[idx];
            CopyBytes(r, data, 0xE);
            if (GameFlags & 4) {
                r->flags |= 0x1000;
            }
            if (r->flags & 0x1000) {
                r->b0B |= 0x80;
            }
        }
        tag += 5;
        data += 0x14;
    }
    FreeMemory(buf);
    return 0;
}

// 0x800BEB7C
/* Reloads the clue data of the current level (AreaVariant) when it differs from the last loaded one (LastLoadedClueLevel): builds the
 * sub file name with sprintf from the level number, collects the sub types of the fired kind 7 events (unless `keep` is
 * 0xFF), runs CluesHandler(2, name), sets up ClueAssetEntry, re-fires the kind 7 events that were collected, then reshuffles
 * with ShuffleEventOrder. Always clears EventOrderCursor. */
void ReloadClueData(u32 keepArg)
{
    struct {
        char name[8];
        u16 list[36];
    } l;
    u16 keep = keepArg;
    u16 level = AreaVariant[0];
    u32 n;
    u16 skip;
    u16 i;

    if (LastLoadedClueLevel != level) {
        LastLoadedClueLevel = level;
        n = 0;
        sprintf(l.name, ClueFileNameFormat, level + 0x31);
        skip = (keep == 0xFF);
        if (!skip) {
            for (i = 0; i < 200; i++) {
                if (EV_KIND(&EventRecords[i]) == 7 && (EventRecords[i].flags & 0x1000)) {
                    l.list[n] = EventRecords[i].b02;
                    n++;
                }
            }
        }
        if (CluesHandler(2, (u8 *)l.name) != 0) {
            CORE_FAIL(ClueSourceName, 0x282);
        }
        UnloadAsset(&ClueAssetEntry);
        if (!skip) {
            for (i = 0; i < 200; i++) {
                if (EV_KIND(&EventRecords[i]) == 7 && n != 0) {
                    u32 j;

                    for (j = 0; j < n; j++) {
                        if (l.list[j] == EventRecords[i].b02) {
                            FireEvent(i);
                            l.list[j] = 0;
                        }
                    }
                }
            }
        }
        ShuffleEventOrder();
    }
    EventOrderCursor = 0;
}
