/* Functions defined in src/reimpl/overlay2/cape.c. */
#ifndef OVERLAY2_CAPE_H
#define OVERLAY2_CAPE_H

#include "ovl2.h"

u32 FillObjectVertexCache(CapeObj *o);
u16 ClearObjectVertexCache(CapeObj *o);
u16 BuildCapeMesh(void *obj);
void CopyParentPlacement(CapeObj *o);
void AttachToParent(CapeObj *o);
void DetachFromParent(CapeObj *o);
u32 FindNearestCacheVertex(CapeObj *o, s16 *v);
void PullPointTowards(u16 *dst, s16 *src, u32 dist);
u32 StepRopeVertex(CapeObj *o, s16 *v);
void DragRopeToBodyModel(CapeObj *o, Actor *player);
void DragRopeToModelEntry0(CapeObj *o);
void UpdateCapeSimulation(void *obj);
int ClothHelperState(Fsm *s);

#endif
