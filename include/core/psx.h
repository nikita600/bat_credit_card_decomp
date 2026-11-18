/* Functions defined in src/reimpl/core/psx.c. */
#ifndef CORE_PSX_H
#define CORE_PSX_H

#include "game.h"

void EndFrame(void);
void ClearOrderingTables(void);
void SetupOverlays(void);
void LoadOverlayByIndex(int idx);
void SizeOverlayAreas(void);
OtBuf *AllocOrderingTable(int a, int size);
void SetBackgroundColour(const u8 *rgb);
void InitDoubleBuffer(void);
void InitGraphicsSystem(void);

#endif
