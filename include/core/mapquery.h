/* Functions defined in src/reimpl/core/mapquery.c. */
#ifndef CORE_MAPQUERY_H
#define CORE_MAPQUERY_H

#include "game.h"

GVAR(u32, CellQuarterOffsetsA, []);         /* [4]: offsets per quarter of the cell */
GVAR(u32, CellQuarterOffsetsB, []);         /* [4] */

MapObj *GetMapObjectAtPos(int x, int z);
TileRec *GetObjectRecordAtPos(int x, int z);
int GetObjectTableByteForMessage(const TileRec *msg, int x, int z);
int GetMessageVerticalOffset(const TileRec *msg, int x, int z);
int GetMessageTargetHeight(const TileRec *msg, int x, int z);
int GetMessageOffset(const TileRec *msg);
int GetCellSlopeByZ(const TileRec *rec, int x, int z);
int GetCellSlopeByX(const TileRec *rec, int a, int b);
int UpdateActorGroundInteraction(struct Actor *obj, int flags, int speed, FileSlot *a3);
void GetSlopeStepVector(const TileRec *rec, const s32 *pos, s16 *out);
void CheckEdgeModelRecords(const s32 *obj, int range);
int IsOnSlopeCellKindA(const void *obj);
int IsOnSlopeCellKindB(const void *obj);
int IsOnSlopeCellKind(const void *obj, int flag);

#endif
