/* Functions defined in src/reimpl/overlay2/batcomp.c. */
#ifndef OVERLAY2_BATCOMP_H
#define OVERLAY2_BATCOMP_H

#include "ovl2.h"

void PlaceCursorOnPlayer(int unused, MenuCursor *c);
void PlaceCursorOnScene(int unused, MenuCursor *c);
void ApplyCursorEntry(int unused, MenuCursor *c);
void OpenCursorMenu(int a, u32 b);
void MoveCursorLeft(int unused, MenuCursor *c);
void MoveCursorRight(int unused, MenuCursor *c);
void MoveCursorUp(int unused, MenuCursor *c);
void MoveCursorDown(int unused, MenuCursor *c);
void DrawInfoCoordinateLines(void);
void FindMapEntryUnderCursor(int a0, int a1, int a2, MenuCursor *c);
void RunOverlay5(u32 level);
void ShutdownOverlay5(void);
void TimedRunOverlay5Function(void);
void SetOverlay5Byte(u8 v);
int MapCommandCodeToValue(u16 a);
int GetObjectKindByte(void *obj);
int GetObjectKindWord(void *p);
void ResetPathGraph(PathGraph *g);
u16 IsKnownGraph(const void *g);
void RegisterGraph(void *g);
void RebuildGraphList(PathGraph *g);
void MarkNodeStep(PathNode *n, u32 mask);
void StepNodeMarking(PathGraph *g, u32 start);
void MarkNeighbourNodes(PathGraph *g);
u32 GetPartnerNodeStep(FileSlot *s);
FileSlot *GetEncounterSlot(void);
FileSlot *GetEncounterSlot2(void);
void SetEncounterSlot(FileSlot *s);
void SetEncounterPointer(void *p);
int CheckEncounterHeight(void);
void MarkNearbyObjects(u32 limit, Actor *a);
void FindNearestEncounterObject(Actor *a);
void AppendEncounterEntry(u32 v);

#endif
