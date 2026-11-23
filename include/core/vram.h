/* Functions defined in src/reimpl/core/vram.c. */
#ifndef CORE_VRAM_H
#define CORE_VRAM_H

#include "game.h"

GVAR(u32, VramBlockCounter);
GVAR(P32(s16), TextureSlotTable);          /* table of texture slots (-1 = free), allocated by CreateVramSlotTable */
GVAR(u16, TextureSlotCursor);
GVAR(u16, TextureSlotRows);
GVAR(u8, VramCellMap, [64][32]);
GVAR(char, NewlineText, []);
GVAR(char, EmptyCellText, []);
GVAR(char, OwnerCellFormat, []);

void ResetVramMap(void);
void MarkVramRecord(Rect *rect);
int AllocVramPicture(void *entry, int x, int y);
int AllocVramPictureAligned(void *entry, int x, int y);
int AllocVramRegionMode2(Rect *rect, int w, int h);
void FreeVramEntry(void *entry);
void ReleaseVramEntry(void *entry);
int AllocVramSlot(void *entry);

#endif
