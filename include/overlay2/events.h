/* Functions defined in src/reimpl/overlay2/events.c. */
#ifndef OVERLAY2_EVENTS_H
#define OVERLAY2_EVENTS_H

#include "ovl2.h"

void ShuffleEventOrder(void);
u16 FireEvent(u16 id);
void ResetEvent(u16 id);
void MarkCompletedGroups(void);
u16 CountGroupMatches(const EventRecord *rec, const u16 *arr, u16 *out);
void CloseEventGroup(const EventRecord *rec);
u16 CollectEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind, u16 mode);
u16 CollectUnfiredEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind);
u16 CollectFiredEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind);
u16 FireRandomUnfiredEvent(u16 b03, u16 b02, u16 kind);
u16 FireKind1EventForSlot(void);
u16 FireKind1EventMarker(void);
u16 FireFirstUnfiredEvent(u16 kind, s16 b02);
u16 FireNextKind2Event(void);
u16 CheckKind2Kind3Events(void);
u16 CheckKind6Event(u16 id);
u16 FireKind7Event(s16 b02);
u16 FireRandomKind4Event(void);
u16 FireRandomKind5Event(void);
u16 FireRandomKind0Event(void);
u16 FireNextKind0Event(void);
void TestCluePickup(void *unused, u8 *obj);

#endif
