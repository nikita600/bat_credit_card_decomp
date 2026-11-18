/* Functions defined in src/reimpl/core/RayCone.c. */
#ifndef CORE_RAYCONE_H
#define CORE_RAYCONE_H

#include "game.h"

u32 *ZeroWord(u32 *p);
void EmptyRayConeFunc(void);
u32 WasTileSeen(Vec3 *p);
u16 WasTileSeenThunk(Vec3 *p);
void ClearSeenTiles(void);
void WalkRay(int angle, Vec3 *pos, int scale);     /* walks one ray over the map, adds model indices to the cells' lists */
void DrawVisibleCells(void);

#endif
