/* Functions defined in src/reimpl/core/prims.c. */
#ifndef CORE_PRIMS_H
#define CORE_PRIMS_H

#include "game.h"

GVAR(u8, DefaultSpriteColour, []);          /* default colour of DrawTexturedSpriteDefaultColour */

void *DrawPerspectiveSprite(void **out, const s32 *pos, const u8 *rgb, const u8 *tex, int w, int h, const u8 *mat, const s16 *ang);
void DrawShadowQuad(struct Actor *o, const s32 *pos, u32 size, const u8 *rgb);
void *DrawRotatedTexturedQuad(void **out, const s16 *ang, const u8 *rgb, const u8 *tex, int scale, int z);
int DrawTexturedSprite(int x, int y, const TexRect *t, const u8 *rgb, u16 now);
s16 DrawTexturedSpriteFlagged(int x, int y, const TexRect *t, const u8 *rgb);
s16 DrawTexturedSpritePlain(int x, int y, const TexRect *t, const u8 *rgb);
s16 DrawTexturedSpriteDefaultColour(int x, int y, const TexRect *t);
void **QueueSpriteQuad(void **out, int x, int y, const TexRect *t, const u8 *rgb);
void QueueTexturedQuad(void **out, Rect *rect, void *tex, const u8 *rgb, u32 flags);
void **QueueSpriteWithPageChange(void **out, int x, int y, const TexRect *t, const u8 *rgb);
void **QueueFlatQuad(void **out, const Rect *r, const u8 *rgb, u32 flags);
void **QueueTexturedQuadAt(void **out, int x, int y, const TexRect *t, const u8 *rgb, u32 flags);
void QueueScaledTexturedQuad(int x, int y, const TexRect *t, u32 shade, int scale);
void QueueGouraudQuadColours(const Rect *r, const u8 *rgb);
void QueueGouraudQuad(Rect *rect, const u8 *colors, int z);
void OpenMemoryCardEvents(void);
void OpenMemoryCardEvents(void);        /* code behind the three overlay address pairs OverlayAddressTable */

#endif
