/* Functions defined in src/reimpl/core/vram.c. */
#ifndef CORE_VRAM_H
#define CORE_VRAM_H

#include "game.h"

void ResetVramMap(void);
void MarkVramRecord(Rect *rect);
int AllocVramPicture(void *entry, int x, int y);
int AllocVramPictureAligned(void *entry, int x, int y);
int AllocVramRegionMode2(Rect *rect, int w, int h);
void FreeVramEntry(void *entry);
void ReleaseVramEntry(void *entry);
int AllocVramSlot(void *entry);

#endif
