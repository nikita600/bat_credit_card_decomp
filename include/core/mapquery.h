/* Functions defined in src/reimpl/core/mapquery.c. */
#ifndef CORE_MAPQUERY_H
#define CORE_MAPQUERY_H

#include "game.h"

MapObj *GetMapObjectAtPos(int x, int z);
u8 *GetObjectRecordAtPos(int x, int z);
int GetObjectTableByteForMessage(const u8 *msg, int x, int z);
int GetMessageVerticalOffset(const u8 *msg, int x, int z);
int GetMessageTargetHeight(const u8 *msg, int x, int z);
int GetMessageOffset(const u8 *msg);
int GetCellSlopeByZ(const u8 *rec, int x, int z);
int GetCellSlopeByX(const u8 *rec, int a, int b);
int UpdateActorGroundInteraction(struct Actor *obj, int flags, int speed, int a3);
void GetSlopeStepVector(const u8 *rec, const s32 *pos, s16 *out);
void CheckEdgeModelRecords(const s32 *obj, int range);
int IsOnSlopeCellKindA(const void *obj);
int IsOnSlopeCellKindB(const void *obj);
int IsOnSlopeCellKind(const void *obj, int flag);

#endif
