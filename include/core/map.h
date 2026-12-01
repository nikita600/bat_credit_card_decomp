/* Functions defined in src/reimpl/core/map.c. */
#ifndef CORE_MAP_H
#define CORE_MAP_H

#include "game.h"


GVAR(char, MapSourceName, []);        /* "source/core/map.c" */
GVAR(u32, MapBufferSize, []);         /* [0]: size of the map buffer (outside gp range) */
GVAR(u8, LoadedMapId);            /* id of the map that is loaded */
GVAR(s16, MarkedBitIndex);           /* bit number set in MarkedBitSet for it, -1 = none */
GVAR(s16, MarkedModelGeneration);           /* result of NextModelGeneration when it was loaded, -1 = none */
GVAR(u32, MapDataBufferSize, []);         /* [0]: size of the map data buffer */
GVAR(u8, HexDigits, []);          /* hex digit table */
GVAR(u16, MapUnitsInUse, []);         /* [0]: number of map units in use */
GVAR(u32, MapDataFileId, []);         /* [0]: file id (0xFFFF = none) of the map data file */
GVAR(u32, MapTextureFileIds, []);         /* [6]: file ids (0xFFFF = none) of the map texture files */
GVAR(u16, NeighbourCellOffsets, []);         /* [5]: cell index offsets of the neighbours that LoadCellNeighbourContexts looks at */
GVAR(u8, TileGroupToTextureIndex, []);          /* tile group -> index into MapTextureFileIds */
GVAR(u8, MapColourTable, []);          /* 32 colours of 4 bytes */
GVAR(u8, MapSubFileNameA, []);
GVAR(u8, MapSubFileNameB, []); /* sub-file names of the map files */
GVAR(u16, CurrentLevelId);           /* a counter/state, 0xFF is never stored */
GVAR(u16, SavedStartRot, []);
GVAR(u32, DefaultStartX, []);
GVAR(u32, DefaultStartZ, []); /* default start position */
GVAR(u16, DefaultStartRot, []);
GVAR(char, CellDebugFormat, []);        /* debug format string */
GVAR(char, FallbackStartCellX, []);
GVAR(char, FallbackStartCellZ, []);
GVAR(u32, MinimapGroupColours, []);

void ReserveMapSlotPools(void);
int LoadCellNeighbourContexts(FileSlot *slot);
int BindUnitWindowContexts(FileSlot *slot);
void FillOverlayArea(void);
FileSlot *StartMapLoad(u32 arg);
void ReleaseMapObject(u32 id, u32 flag);
FileSlot *StartCellLoad(int cellArg);
void AgeMapObjects(void);
void QueueOverlayCallbackSlot(void);
void QueueMapBlockSlots(int x, SlotList *queue, int y, int z);
void LinkUnitContexts(void);
void GetLevelStartPos(int type, StartPos *out);
void RememberLevelStartPos(int type, const FileSlot *slot);
u32 SumVisibleObjectBufferSizes(void);
const char *GetLevelDataWord(int id);   /* first word of the data of level `id`, 0 when no level is loaded; see text_80031BF0.c */
const char *GetCurrentLevelDataWord(void);   /* the same for the level number in CurrentLevelId */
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
void StartLoadingAroundCell(int cell, SlotList *queue);

#endif
