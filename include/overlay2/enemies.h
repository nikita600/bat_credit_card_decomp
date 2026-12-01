/* Functions defined in src/reimpl/overlay2/enemies.c. */
#ifndef OVERLAY2_ENEMIES_H
#define OVERLAY2_ENEMIES_H

#include "ovl2.h"

void MoveArrayElement(u32 *arr, int from, int to, int count);
void InsertionSortWords(u32 *arr, u16 count, EnemyCmp cmp);
s8 CompareSceneObjects(FileSlot *a, FileSlot *b);
void ArrangeObjectsByNode(void);
u32 IsNotInEncounterTable(const void *v);
void ClearObjectHalfwords(EnemyObj *obj);
s16 GetKindRecordHalfword(u8 a, u8 b);
int ClassifyEdgeColumn(const PathNode *p);
int TurnObjectTowards(void *object, int angle, int step);
u8 ChooseNextNode(EnemyObj *obj, s16 *out, u8 mode);
u8 PickRandomNeighbourNode(EnemyObj *obj, u16 noBack, s16 *out);
void GetNeighbourCellOffset(s32 *x, s32 *z, s16 a, s16 b);
int GetSquaredDistanceToNode(EnemyObj *obj, u8 idx, s16 *outA, s16 *outB, void *other);
u32 GetBlockRecordByte1(EnemyObj *obj);
void EnemyHitReaction(Actor *from, FileSlot *slot, FileSlot *src, int anim, u16 power);
int GetDistance3DExact(const Vec3 *a, const void *obj, void *c);
int IsNearCellEdge(const s32 *p);
int GetFacingCosine(const s32 *a, const s32 *b);
u32 GetAngleToTarget(EnemyObj *obj, const void *pos);
int IsFacingWithinLimit(const s32 *a, const s32 *b, int limit);
u32 PickWeightedValue(FileSlot *s, s16 id, u16 mode);
void SetNodeStepNumber(u8 idx, u8 val, MapObj *g);
u32 HasStepNumber(const PathNode *n);
void NumberGraphNodes(u8 id, u8 depth, MapObj *g);
void MoveWalkerToNode(EnemyObj *obj, s16 cell, u8 node);
void ClearWalkerNodes(EnemyObj *obj);
int FindExtraLinkTarget(u32 index, MapObj *g, MapObj **outGraph, PathNode **outNode);
int RebuildNodeNumbering(void);
int WalkAlongPathState(EnemyObj *obj, u8 dirIn, u8 mode);
int PlayAnimationState(EnemyObj *obj, u8 anim, u16 unused);
int PlayAnimationOnceState(EnemyObj *obj, s16 anim, u16 flag);
int PlayAnimationOnceStateAlt(EnemyObj *obj, s16 anim, u16 flag);
s16 EnemyTurnState(EnemyObj *obj);
s16 EnemyTurnAnim6State(EnemyObj *obj);
int AttackAnimationState(EnemyObj *obj, u8 anim);
s16 WalkToPlayerAnim1State(EnemyObj *obj);
int WalkToPlayerState(EnemyObj *obj, u8 anim);
FileSlot *CreateEnemyFromChunk(void *list, MapObj *world, u16 idx);
u32 AddToByteList(u8 v, u8 *list, u8 count);
void FreeEnemyTable(void);
u32 FindInByteList(u8 v, const u8 *list, u8 count);
void LoadEnemyData(u32 level);
u32 FindGraphNodeAt(u8 col, u8 row, MapObj *g);
void JoinNodeWithNeighbourGraph(u8 idx, u8 side, MapObj *g1, MapObj *g2, u8 col, u8 row);

#endif
