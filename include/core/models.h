/* Functions defined in src/reimpl/core/models.c. */
#ifndef CORE_MODELS_H
#define CORE_MODELS_H

#include "game.h"

GVAR(u32, ModelFileA, []);
GVAR(u32, ModelFileB, []); /* [0]: level number of the models, two model files (outside gp range) */
GVAR(u8, ModelSelectorA, []);
GVAR(u8, ModelSelectorB, []); /* sub-file selectors of the two model files */
GVAR(u8, GlobalLightSettings, []);                                  /* [0..2]: three limits, see LoadMcdModels */
GVAR(u16, StartVariantOffsetZ, []);

void SetupModel(u32 num, u32 flag, void *data, s16 *verts, s16 *arrB, void *arr6, void *unk, ModelHeader *hdr);
void ReleaseModel(u32 num);
int NextModelGeneration(void);
void ReleaseModelsFromGeneration(u32 level);
void CreateEmptyModelEntries(void);
void DetachModelEntries(void);
ModelEntry *ModelChunkHandler(ModelHeader *hdr, const char *id, u32 size, u32 arg);
int ModelChunkHandler2(const u8 *data, const char *id, u32 size, void *arg);
int ModelChunkHandlerLarge(const u8 *data, const char *id, u32 size, void *arg);
void *LoadModelsSubFile(int file, const u8 *sub);
void LoadMcdModels(u32 mode);
void ReleaseSceneModels(u32 mode);
void *GetModelData(u32 id);
u16 ModifyModelFlags(u32 id, u32 clear, u32 set);
void SetEffectOffset(struct SpawnRec *rec, void *obj);
void StartRotatingPartEffect(void *who, void *obj, u32 kind, u32 unused, u32 arg5);
void DrawModelAtScreenPos(int x, int y, u32 id, void *matrix, u8 *buf, int flag);
void StartShapeEffect(void *who, u32 arg);
void SpawnMovingShapeEffect(struct MocapObj *mo, s32 *pos, u32 kind, u32 a3, u32 a4, const AngledObj *angled);
void RotateModelRect(const struct ModelEntry *a, const struct Actor *obj, s16 *out16, s32 *out32);
void PackModelHalfwords(struct ModelEntry *entry, MapUnit *unit);
int ModelLoadTask(FileSlot *slot);

#endif
