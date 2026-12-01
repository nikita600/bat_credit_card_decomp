/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800BED5C-0x800C007C: hypothetical source file overlay2/events.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/events.h"
#include "core/RayCone.h"
#include "core/asset.h"
#include "core/screenfx.h"
#include "core/unpack.h"
#include "overlay2/clues.h"
#include "overlay2/mission.h"

#define EV_KIND(r) (((r)->flags >> 9) & 7)

// 0x800BED5C
/* Returns the event record with the given id, NULL for 0xFF. */
EventRecord *GetEventRecord(u16 id)
{
    if (id == 0xFF) {
        return 0;
    }
    return &EventRecords[id];
}

// 0x800BED90
/* Returns the event group with the given id, NULL for 0xFF. */
EventGroup *GetEventGroup(u16 id)
{
    if (id == 0xFF) {
        return 0;
    }
    return &EventGroups[id];
}

// 0x800BEDC4
/* Position of an event on the map screen: *x = 3 * record byte 0, *y = 2 * record byte 1; both -1 for the id 0xFF. */
void GetEventMapPosition(u16 id, s16 *x, s16 *y)
{
    if (id == 0xFF) {
        *x = -1;
        *y = -1;
        return;
    }
    *x = EventPositions[id].x * 3;
    *y = EventPositions[id].y * 2;
}

// 0x800BEE14
/* Halfword of the position record of an event (0xFFFF for the id 0xFF). */
u16 GetEventPositionHalfword(u16 id)
{
    if (id == 0xFF) {
        return 0xFFFF;
    }
    return EventPositions[id].w;
}

// 0x800BEE44
/* Shuffles the four bytes of EventOrder with three random swaps and sets the three bytes EventShuffleFlags.. to bit 2 of GameFlags. */
void ShuffleEventOrder(void)
{
    int i;
    u8 *p;

    for (i = 0; i < 3; i++) {
        int a = GetRandomNumber() & 3;
        int b = GetRandomNumber() & 3;

        if (b != a) {
            u8 t = EventOrder[b];

            EventOrder[b] = EventOrder[a];
            EventOrder[a] = t;
        }
    }
    for (p = EventShuffleFlags; p < EventShuffleFlags + 3; p++) {
        *p = (GameFlags >> 2) & 1;
    }
}

// 0x800BEEF8
/* Fires an event: kind 6 records run ChangeEventRecordCounter first; a record that has not fired yet gets 0x1000 / 0x80 set and bumps
 * the counter FiredEventCount. Returns 1 when it fired just now, 0 when it had fired before. */
int FireEvent(u16 id)
{
    EventRecord *r = &EventRecords[id];

    if (EV_KIND(r) == 6) {
        ChangeEventRecordCounter(r, 1);
    }
    if (r->flags & 0x1000) {
        return 0;
    }
    r->flags |= 0x1000;
    r->b0B |= 0x80;
    FiredEventCount++;
    return 1;
}

// 0x800BEF94
/* Resets an event: kind 6 records ask ChangeEventRecordCounter (-1) whether to keep the fired state (never for the sub types 0xD and
 * 0x10); when not, 0x1000 is cleared and the sub type becomes 0xFE for the other kinds. */
void ResetEvent(u16 id)
{
    EventRecord *r = &EventRecords[id];
    u16 keep = 0;

    if (EV_KIND(r) == 6) {
        keep = ChangeEventRecordCounter(r, -1);
        if (r->b02 == 0xD || r->b02 == 0x10) {
            keep = 0;
        }
    }
    if (keep == 0) {
        r->flags &= 0xEFFF;
        if (EV_KIND(r) != 6) {
            r->b02 = 0xFE;
        }
    }
}

// 0x800BF044
/* Probably: can the event be started at all. 0 for a record without a condition (b0C == 0xFF) or disabled (0x8000), 1 when
 * bit 2 of GameFlags is set, otherwise 1 when LookupLevelPair (condition of b03) returns non-zero. */
u16 CanStartEvent(u16 id)
{
    EventRecord *r = &EventRecords[id];
    u16 x;
    u16 y;

    if (r->b0C == 0xFF) {
        return 0;
    }
    if (r->flags & 0x8000) {
        return 0;
    }
    if (GameFlags & 4) {
        return 1;
    }
    if (LookupLevelPair(r->b03, &x, &y) != 0) {
        return 1;
    }
    return 0;
}

// 0x800BF0D4
/* Probably: is the fired, not yet armed event ready to be armed. A kind 1 record whose sub type 1..4 has a zero flag in
 * EventShuffleFlags gives 0; otherwise 1 when the record is fired (0x1000, not armed 0x2000) and its mode is non-zero. */
u16 IsEventReadyToArm(u16 id)
{
    EventRecord *r = &EventRecords[id];
    u32 mode = (r->flags >> 3) & 7;

    if (EV_KIND(r) == 1) {
        u32 sub = (u8)(r->b02 - 1);

        if (sub < 4 && EventShuffleFlags[sub] == 0) {
            return 0;
        }
    }
    if ((r->flags & 0x3000) == 0x1000) {
        return mode != 0;
    }
    return 0;
}

// 0x800BF16C
/* Arms an event when IsEventReadyToArm allows it: mode 3 fires the event named in byte 0xA, the record gets 0x2000. Returns 1
 * when armed. */
u16 ArmEvent(u16 id)
{
    EventRecord *r = &EventRecords[id];
    u16 done = 0;
    u8 mode = (r->flags >> 3) & 7;

    if (IsEventReadyToArm(id) != 0) {
        if (mode != 0 && mode == 3) {
            FireEvent(r->b0A);
        }
        r->flags |= 0x2000;
        done++;
    }
    return done;
}

// 0x800BF208
/* Marks the groups whose events have all fired: for each of the 50 groups without bit 0x10 the bit 0x20 is cleared and set
 * again when every used entry (low byte != 0xFF) refers to a fired record (0x1000). */
void MarkCompletedGroups(void)
{
    s16 i;

    for (i = 0; i < 0x32; i++) {
        EventGroup *g = &EventGroups[i];

        if ((g->flags & 0x10) == 0) {
            u16 all = 1;
            s16 j;

            g->flags &= 0xFFDF;
            for (j = 0; j < 4; j++) {
                u8 id = (u8)g->ent[j];

                if (id != 0xFF && (GetEventRecord(id)->flags & 0x1000) == 0) {
                    all = 0;
                }
            }
            if (all != 0) {
                g->flags |= 0x20;
            }
        }
    }
}

// 0x800BF328
/* Counts how many entries of the group of `rec` (byte 5) appear in the four-element id list `arr` (0xFF entries are
 * ignored). The group must not be done (0x40) and the count must equal the group's bits 0..2; then *out = count and the
 * halfword 0 of the group is returned, else 0xFF. *out is 0 meanwhile. */
u16 CountGroupMatches(const EventRecord *rec, const u16 *arr, u16 *out)
{
    EventGroup *g;
    u16 hits = 0;
    s16 i;
    s16 j;

    *out = 0;
    if (rec->group == 0xFF) {
        return 0xFF;
    }
    g = &EventGroups[rec->group];
    if (g->flags & 0x40) {
        return 0xFF;
    }
    for (i = 0; i < 4; i++) {
        u16 want = arr[i];

        for (j = 0; j < 4; j++) {
            u8 have = (u8)g->ent[j];

            if (have != 0xFF && want != 0xFF && have == want) {
                hits++;
            }
        }
    }
    if (hits != (g->flags & 7)) {
        return 0xFF;
    }
    *out = hits;
    return g->first;
}

// 0x800BF410
/* Closes the group of `rec`: sets its done bit (0x40) and resets every fired event (0x1000 of the entry) of it. */
void CloseEventGroup(const EventRecord *rec)
{
    EventGroup *g;
    s32 i;

    if (rec->group == 0xFF) {
        return;
    }
    g = &EventGroups[rec->group];
    g->flags |= 0x40;
    for (i = 0; i < 4; i++) {
        u16 e = g->ent[i];

        if ((u8)e != 0xFF && (e & 0x1000) != 0) {
            ResetEvent((u8)e);
        }
    }
}

// 0x800BF4B0
/* Picks the best matching group for the four-element id list `arr`: the group (via CountGroupMatches) with the most matches
 * wins; its record is closed with CloseEventGroup. *out gets the winning id (0xFF when none; the group's low byte when its
 * result has the top three bits == 3, which is also fired). Returns the group result (0xFF = none). */
u16 PickBestMatchingGroup(const u16 *arr, u16 *out)
{
    u32 best = 0;
    u16 res = 0xFF;
    EventRecord *bestRec = 0;
    u16 bestId = 0xFF;
    u16 i;
    u16 r;

    *out = 0xFF;
    MarkCompletedGroups();
    for (i = 0; i < 4; i++) {
        if (arr[i] != 0xFF) {
            EventRecord *rec = GetEventRecord(arr[i]);
            u16 cnt;

            r = CountGroupMatches(rec, arr, &cnt);
            if (r != 0xFF && best < cnt) {
                best = cnt;
                res = r;
                bestRec = rec;
                bestId = arr[i];
            }
        }
    }
    *out = bestId;
    if (res != 0xFF) {
        CloseEventGroup(bestRec);
        if ((u32)res >> 13 == 3) {
            *out = (u8)res;
            FireEvent((u8)res);
        }
    }
    return res;
}

// 0x800BF5FC
/* Collects up to `max` record indices into `list`: records with flags != 0 whose fired bit (0x1000) matches `mode` (1 =
 * not fired, 0 = fired, others both), of the given kind, and with b03 == `b03` (0xFF = any) and b02 == `b02` (-1 = any).
 * Returns the number found. */
u16 CollectEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind, u16 mode)
{
    u16 n = 0;
    u16 i;
    EventRecord *events;

    for (i = 0, events = EventRecords; i < 0xC8; i++) {
        if (n >= (u16)max) {
            continue;
        }
        if (events[i].flags == 0) {
            continue;
        }
        if (events[i].flags & 0x1000) {
            if (mode == 1) {
                continue;
            }
        } else if (mode == 0) {
            continue;
        }
        if (kind != EV_KIND(&events[i])) {
            continue;
        }
        if (b03 != 0xFF && b03 != events[i].b03) {
            continue;
        }
        if (b02 != -1 && b02 != events[i].b02) {
            continue;
        }
        list[n] = i;
        n++;
    }
    return n;
}

// 0x800BF6F8
/* CollectEvents for the events that have not fired yet (mode 1). */
u16 CollectUnfiredEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind)
{
    return CollectEvents(list, max, b03, b02, kind, 1);
}

// 0x800BF734
/* CollectEvents for the events that have fired (mode 0). */
u16 CollectFiredEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind)
{
    return CollectEvents(list, max, b03, b02, kind, 0);
}

// 0x800BF76C
/* Fires one random unfired event of the given kind / b03 / b02 (up to 32 candidates). Returns the number of candidates. */
u16 FireRandomUnfiredEvent(u16 b03, u16 b02, u16 kind)
{
    u16 list[0x20];
    u16 n = CollectUnfiredEvents(list, 0x20, b03, (s16)b02, kind);

    if (n != 0) {
        u32 r = (u16)GetRandomNumber();

        FireEvent(list[r % n]);
    }
    return n;
}

// 0x800BF7F4
/* Fires an event of the kind 1 for the current slot GetCurrentMissionLevel: tries the sub types in the order EventOrder starting at
 * the index EventOrderCursor (wrapping at 4); a sub type with fewer than 2 candidates is marked in EventSubTypeMarks. Returns 1 on the
 * first hit, 0 when none. */
u16 FireKind1EventForSlot(void)
{
    u16 slot = GetCurrentMissionLevel();
    u8 start;

    if (slot == 0xFF) {
        return 0;
    }
    start = EventOrderCursor;
    for (;;) {
        u8 sub = EventOrder[EventOrderCursor];
        u16 n = FireRandomUnfiredEvent(slot, sub, 1);

        if (n < 2) {
            EventSubTypeMarks[sub] = 1;
        }
        if (n != 0) {
            return 1;
        }
        EventOrderCursor = (EventOrderCursor + 1) & 3;
        if (start == EventOrderCursor) {
            return 0;
        }
    }
}

// 0x800BF8B8
/* Fires a b02 == 0x1E event of kind 1 for the slot GetCurrentMissionLevel; 1 when there was a candidate. */
u16 FireKind1EventMarker(void)
{
    u16 slot = GetCurrentMissionLevel();

    if (slot == 0xFF) {
        return 0;
    }
    return FireRandomUnfiredEvent(slot, 0x1E, 1) != 0;
}

// 0x800BF900
/* Fires the first unfired event of the given kind and b02 (any b03); 1 when there was one. */
u16 FireFirstUnfiredEvent(u16 kind, s16 b02)
{
    u16 list[0x20];

    if (CollectUnfiredEvents(list, 0x20, 0xFF, b02, kind) != 0) {
        FireEvent(list[0]);
        return 1;
    }
    return 0;
}

// 0x800BF954
/* Fires the next event of kind 2 with b02 = EventKind2Index, resets the first fired kind 3 one with the same b02 and advances
 * EventKind2Index. Returns the result of the kind 2 lookup. */
u16 FireNextKind2Event(void)
{
    u16 list[0x20];
    u16 first = FireFirstUnfiredEvent(2, EventKind2Index);

    if (CollectFiredEvents(list, 0x20, 0xFF, EventKind2Index, 3) != 0) {
        ResetEvent(list[0]);
    }
    EventKind2Index++;
    return first;
}

// 0x800BF9D8
/* For each b02 in 0..31 checks that a kind 2 event has fired and no kind 3 event has; fires the first kind 3 event of the
 * first b02 where this holds. Returns the result of FireFirstUnfiredEvent, 0 when none qualifies. */
u16 CheckKind2Kind3Events(void)
{
    u16 ok[0x20];
    u16 tmp[0x20];
    s32 i;

    for (i = 0; i < 0x20; i++) {
        u16 a = CollectFiredEvents(tmp, 1, 0xFF, (s16)i, 2);
        u16 b = CollectFiredEvents(tmp, 1, 0xFF, (s16)i, 3);
        u16 v = 0;

        if (a == 0) {
            v = b == 0;
        }
        ok[i] = v;
    }
    for (i = 0; i < 0x20; i++) {
        if (ok[i] != 0) {
            return FireFirstUnfiredEvent(3, (u16)i);
        }
    }
    return 0;
}

// 0x800BFAC8
/* Fires a kind 6 event of b02 = id (1 when any), otherwise compares the flag byte GlobalByteTable[MapEventIdToIndex(id)] with
 * ChangeEventCounter(id, 1, 1). Returns 1 when something was fired or the two differ. */
u16 CheckKind6Event(u16 id)
{
    u16 res = FireRandomUnfiredEvent(0xFF, id, 6) != 0;

    if (res == 0) {
        u16 idx = MapEventIdToIndex(id);

        if (idx < 0x100) {
            res = GlobalByteTable[idx];
            res = (res ^ ChangeEventCounter(id, 1, 1)) != 0;
        }
    }
    return res;
}

// 0x800BFB5C
/* Fires the first unfired kind 7 event with b02 == `b02`; 1 when there was one. */
u16 FireKind7Event(s16 b02)
{
    u16 list[0x20];

    if (CollectUnfiredEvents(list, 0x20, 0xFF, b02, 7) != 0) {
        FireEvent(list[0]);
        return 1;
    }
    return 0;
}

// 0x800BFBB0
/* Fires a random unfired kind 4 event (any b03, b02 = 0xFFFF); 1 when there was a candidate. */
u16 FireRandomKind4Event(void)
{
    return FireRandomUnfiredEvent(0xFF, 0xFFFF, 4) != 0;
}

// 0x800BFBDC
/* Fires a random unfired kind 5 event with b02 = 0; 1 when there was a candidate. */
u16 FireRandomKind5Event(void)
{
    return FireRandomUnfiredEvent(0xFF, 0, 5) != 0;
}

// 0x800BFC08
/* Fires one random event among the unfired kind 0 ones, with b02 = 0..31 (one candidate per b02 value). Returns the result
 * of FireEvent (0 when none). */
u16 FireRandomKind0Event(void)
{
    u16 list[0x20];
    u16 found;
    u16 n = 0;
    u16 at = 0;
    u16 i;

    for (i = 0; i < 0x20; i++) {
        if (CollectUnfiredEvents(&found, 1, 0xFF, (s16)i, 0) != 0) {
            list[at] = found;
            at++;
            n++;
        }
    }
    if (n != 0) {
        return FireEvent(list[(u16)GetRandomNumber() % n]);
    }
    return 0;
}

// 0x800BFCEC
/* Walks b02 = EventKind0Index upwards (to 0x3F) until an unfired kind 0 event with that b02 exists and fires it. Returns 1 then. */
u16 FireNextKind0Event(void)
{
    u16 list[0x20];
    u16 hit;

    do {
        hit = CollectUnfiredEvents(list, 0x20, 0xFF, EventKind0Index, 0) != 0;
        if (hit) {
            FireEvent(list[0]);
        }
        EventKind0Index = EventKind0Index + 1;
    } while (!hit && EventKind0Index < 0x40);
    return hit;
}

// 0x800BFD78
/* Probably: clue pick-up test for the object `obj` (its pointer at 0x2C = the map record): plays a sound, counts Var(0x7B)
 * down, then walks the 64 six byte records behind obj's pointer at 0x258; every record with bit 0x20 in byte 4 whose point
 * is hit (WasTileSeen, position from the object's halfword 2 and the record bytes) fires a kind 7 event with the b02 of
 * byte 5. When nothing was hit, CheckKind6Event(0x1B) runs. */
void TestCluePickup(void *unused, u8 *obj_)
{
    Actor *obj = (Actor *)obj_;
    MapObj *map = obj->map;
    u16 hit = 0;

    if (map != 0) {
        CameraView *rec;
        s32 i;

        StartScreenTransition(5, 0, 0, 0);
        PlaySoundFlat(0x33);
        if (GlobalByteTable[VAR_SCANNER_USES] != 0) {
            GlobalByteTable[VAR_SCANNER_USES]--;
        }
        rec = map->views->views;
        for (i = 0; i < 0x40; i++, rec++) {
            if (rec->flags & 0x20) {
                Vec3 v;
                s32 pos = map->cell;
                s32 cell = pos / 0x80;

                v.x = ((pos - cell * 0x80) << 15) + (rec->x << 7);
                v.y = rec->y << 5;
                (v.z = (cell << 15) + (rec->z << 7));
                if ((u16)WasTileSeen(&v) != 0) {
                    hit = 1;
                    FireKind7Event(rec->pitch);
                }
            }
        }
    }
    if (hit == 0) {
        CheckKind6Event(0x1B);
    }
}

// 0x800BFEDC
/* Resets the first fired kind 6 event with b02 == 0x1B. */
void ResetKind6Event1B(void)
{
    u16 list[0x20];

    if (CollectFiredEvents(list, 0x20, 0xFF, 0x1B, 6) != 0) {
        ResetEvent(list[0]);
    }
}

// 0x800BFF28
/* Saves the event state into the buffer `dst`: records (+0xC4), groups (+0xBB4), the four order bytes (+0xE14) and the three
 * counters EventKind2Index / EventKind3Index / EventOrderCursor as halfwords (+0xE0C / +0xE0E / +0xE10). */
void SaveEventState(u8 *dst_)
{
    SaveSlot *dst = (SaveSlot *)dst_;

    CopyBytes(dst->evRecords, EventRecords, 0xAF0);
    CopyBytes(dst->evGroups, EventGroups, 0x258);
    CopyBytes(dst->evOrder, EventOrder, 4);
    dst->evCount0 = EventKind2Index;
    dst->evCount1 = EventKind3Index;
    dst->evCount2 = EventOrderCursor;
}

// 0x800BFFAC
/* Loads the event state from the buffer `src` (see SaveEventState): runs ReloadClueData for the current level, restores
 * records, groups, order bytes and counters, clears FiredEventCount and unloads the clue asset. */
void LoadEventState(void *buf)
{
    SaveSlot *src = (SaveSlot *)buf;
    u8 level;
    u16 a;
    u16 b;
    u16 c;

    LastLoadedClueLevel = 0xFF;
    ReloadClueData(AreaVariant[0]);
    CopyBytes(EventRecords, src->evRecords, 0xAF0);
    CopyBytes(EventGroups, src->evGroups, 0x258);
    CopyBytes(EventOrder, src->evOrder, 4);
    a = src->evCount0;
    b = src->evCount1;
    c = src->evCount2;
    level = AreaVariant[0];
    FiredEventCount = 0;
    EventKind2Index = a;
    EventKind3Index = b;
    EventOrderCursor = c;
    LastLoadedClueLevel = level;
    UnloadAsset(&AssetTable[ASSET_CLUES]);
}
