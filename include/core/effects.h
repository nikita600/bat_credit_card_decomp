/* Functions defined in src/reimpl/core/effects.c. */
#ifndef CORE_EFFECTS_H
#define CORE_EFFECTS_H

#include "game.h"

GVAR(u32, RenderCameraPositionZ, []); /* position of the player */
GVAR(u8, ModelListIds, []);
GVAR(ModelEntry *, ModelListSlots, [MODEL_ENTRY_CAPACITY]);
GVAR(u16, RunningEffectCount);
GVAR(u32, RenderCameraPositionY, []);                                    /* camera position (x = RenderCameraPosition, y, z = RenderCameraPositionZ) */

u32 AddModelListEntry(IList *list, int id, ModelEntry **model);
void ClearModelListEntry(IList *list, int id);
void InitEffectTable(void);
void SetModelPool(ModelEntry *pool);
ModelEntry *GetModelEntry(int id);
void PlaceShapePoints(const s32 *pos, struct MocapObj *obj, struct ModelEntry *rec);
void DrawEffects(void);
void DrawEffectModel(RenderReq *req, struct SpawnRec *rec);
void DrawEffectModelNoOffset(RenderReq *req, struct SpawnRec *rec);
void DrawMovingShapeEffect(RenderReq *req, struct SpawnRec *rec);
void DrawRotatingPartEffect(RenderReq *req, struct SpawnRec *rec);
void DrawShapePolygons(RenderReq *req, struct SpawnRec *rec);

#endif
