/* Functions defined in src/reimpl/overlay2/triggers_lights.c. */
#ifndef OVERLAY2_TRIGGERS_LIGHTS_H
#define OVERLAY2_TRIGGERS_LIGHTS_H

#include "ovl2.h"

u32 FireTriggerPair(const void *unused, u32 mask, u32 lvl, const TileRec *a3, const TileRec *a4, MapObj *piece);
u32 FireTrigger(const void *unused, u32 mask, u32 lvl, const TileRec *tile, MapObj *piece);
int ScriptSetTriggerRepeat(const ScriptCmd *cmd, Fsm *f);
void SwitchOnMapLight(u32 idx, MapObj *piece);
void SwitchOffMapLight(u32 idx, MapObj *piece);
int ScriptMapLightPowerAdd(const ScriptCmd *cmd, Fsm *f);
int ScriptMapLightPowerSub(const ScriptCmd *cmd, Fsm *f);
int ScriptMapLightPowerSet(const ScriptCmd *cmd, Fsm *f);
void StepLightRecords(MapLight *rec, u8 *out, int n);
void UpdateMapLights(void);
void UpdateMapLights(void);
void UpdateGlobalLights(void);
void UpdateGlobalLights(void);
void ResetGlobalLights(void);
void ResetGlobalLights(void);
int AllocLightFlash(void);
void UpdateLightFlashes(void);
void ClearLightFlashes(void);
void StartCellLightFlashes(s32 *pos, u32 limit);
u32 IsPointInBox(s32 *a, s32 *b, s16 *box);
void *GetPlayerIfInHitBox(s32 *pos);

#endif
