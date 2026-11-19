/* Functions defined in src/reimpl/core/effects.c. */
#ifndef CORE_EFFECTS_H
#define CORE_EFFECTS_H

#include "game.h"

u32 AddModelListEntry(IList *list, int id, int arg);
void ClearModelListEntry(IList *list, int id);
void InitEffectTable(void);
void PlaceShapePoints(const s32 *pos, struct MocapObj *obj, struct ModelEntry *rec);
void DrawEffects(void);
void DrawEffectModel(RenderReq *req, struct SpawnRec *rec);
void DrawEffectModelNoOffset(RenderReq *req, struct SpawnRec *rec);
void DrawMovingShapeEffect(RenderReq *req, struct SpawnRec *rec);
void DrawRotatingPartEffect(RenderReq *req, struct SpawnRec *rec);
void DrawShapePolygons(RenderReq *req, struct SpawnRec *rec);

#endif
