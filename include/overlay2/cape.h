/* Functions defined in src/reimpl/overlay2/cape.c. */
#ifndef OVERLAY2_CAPE_H
#define OVERLAY2_CAPE_H

#include "ovl2.h"

u32 FillObjectVertexCache(u8 *o);
u16 ClearObjectVertexCache(u8 *o);
u16 BuildCapeMesh(void *obj);
void CopyParentPlacement(u8 *o);
void AttachToParent(u8 *o);
void DetachFromParent(u8 *o);
u32 FindNearestCacheVertex(u8 *o, s16 *v);
void PullPointTowards(u16 *dst, s16 *src, u32 dist);
u32 StepRopeVertex(u8 *o, s16 *v);
void DragRopeToBodyModel(u8 *o, u8 *player);
void DragRopeToModelEntry0(u8 *o);
void UpdateCapeSimulation(void *obj);
int ClothHelperState(FileSlot *s);

#endif
