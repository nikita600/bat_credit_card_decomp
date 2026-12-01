/* Functions defined in src/reimpl/overlay2/batcomp.c. */
#ifndef OVERLAY2_BATCOMP_H
#define OVERLAY2_BATCOMP_H

#include "ovl2.h"

void PlaceCursorOnPlayer(int unused, Menu *c);
void PlaceCursorOnScene(int unused, Menu *c);
void ApplyCursorEntry(int unused, Menu *c);
void OpenCursorMenu(void *a, Menu *b);
void MoveCursorLeft(int unused, Menu *c);
void MoveCursorRight(int unused, Menu *c);
void MoveCursorUp(int unused, Menu *c);
void MoveCursorDown(int unused, Menu *c);
void DrawInfoCoordinateLines(void);
void FindMapEntryUnderCursor(int a0, int a1, int a2, Menu *c);
void RunOverlay5(u32 level);
void ShutdownOverlay5(void);
void TimedRunOverlay5Function(void);
void SetOverlay5Byte(u8 v);
int MapCommandCodeToValue(u16 a);
int GetObjectKindByte(void *obj);
int GetObjectKindWord(void *p);
void ResetPathGraph(MapObj *g);
u16 IsKnownGraph(const void *g);
void RegisterGraph(void *g);
void RebuildGraphList(MapObj *g);
void MarkNodeStep(PathNode *n, u32 mask);
void StepNodeMarking(MapObj *g, u32 start);
void MarkNeighbourNodes(MapObj *g);
u32 GetPartnerNodeStep(FileSlot *s);
FileSlot *GetEncounterSlot(void);
FileSlot *GetEncounterSlot2(void);
void SetEncounterSlot(FileSlot *s);
void SetEncounterPointer(void *p);
int CheckEncounterHeight(void);
void MarkNearbyObjects(u32 limit, Actor *a);
void FindNearestEncounterObject(Actor *a);
void AppendEncounterEntry(const void *v);

#endif
