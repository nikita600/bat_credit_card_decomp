/* Functions defined in src/reimpl/core/psx.c. */
#ifndef CORE_PSX_H
#define CORE_PSX_H

#include "game.h"

GVAR(const u32, OverlayAddressTable, [6]);
GVAR(OverlayDesc, OverlayDescriptors, [3]);
GVAR(s16, LoadedOverlayNumber);               /* number of the loaded overlay, -1 = none */
GVAR(u32, HeapAreaStart);
GVAR(u32, HeapAreaEnd);

void EndFrame(void);
void ClearOrderingTables(void);
void SetupOverlays(void);
int LoadOverlay(OverlayDesc *desc);
void LoadOverlayByIndex(int idx);
void SizeOverlayAreas(void);
OtBuf *AllocOrderingTable(int a, int size);
void SetBackgroundColour(const u8 *rgb);
void InitDoubleBuffer(void);
void InitGraphicsSystem(void);

#endif
