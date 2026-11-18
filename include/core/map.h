/* Functions defined in src/reimpl/core/map.c. */
#ifndef CORE_MAP_H
#define CORE_MAP_H

#include "game.h"

void FillOverlayArea(void);
FileSlot *StartMapLoad(u32 arg);
void ReleaseMapObject(u32 id, u32 flag);
FileSlot *StartCellLoad(int cellArg);
void AgeMapObjects(void);
void QueueOverlayCallbackSlot(void);
void QueueMapBlockSlots(int x, u32 queue, int y, int z);
void LinkUnitContexts(void);
void GetLevelStartPos(int type, StartPos *out);
void RememberLevelStartPos(int type, void *obj);
u32 SumVisibleObjectBufferSizes(void);
u32 GetLevelDataWord(int id);   /* first word of the data of level `id`, 0 when no level is loaded; see text_80031BF0.c */
u32 GetCurrentLevelDataWord(void);   /* the same for the level number in CurrentLevelId */
void GetLevelStartWorldPos(int id, Vec3 *out);
void GetCurrentLevelStartWorldPos(Vec3 *out);
u16 DrawMapMarkers(struct MapRect *r, int px, int pz);
u16 DrawOverviewMap(int x, int z, struct MapRect *r, u32 *cells);
int MapCellTypeToByte(int a);
u16 GetAreaSpawnKind(int type);
void SetSceneSpawnKind(int type);
int HandleSetTableByteMessage(const u8 *msg, FileSlot *slot);
int HandleRequestMapSlotMessage(const u8 *msg);
int CountQueuedLoadSlots(void);
void DrawLoaderDebugInfo(LevelInfo *level);
void DrawCellWordDebug(LevelInfo *level);
void DrawLevelDebugInfo(void);
FileSlot *FindQueuedSlotForUnit(int key, int cls, int *out);
void UnloadUnusedSlots(FileSlot **keep);
void StartLoadingAroundCell(int cell, u32 queue);

#endif
