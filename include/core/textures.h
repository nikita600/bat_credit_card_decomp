/* Functions defined in src/reimpl/core/textures.c. */
#ifndef CORE_TEXTURES_H
#define CORE_TEXTURES_H

#include "game.h"

int MapTextureSlot(int a);
void ResetAllTextureSets(void);
void SetupTextureSet(int kind, int count, TexRecord *recs);
void FreeTextureSet(int id);
void ResetTextureSet(int id);
void SetTextureSetDepth(int a, int mode);
void *GetTextureOffset(int page);
void *GetTextureListA(int a);
void *GetTextureListB(int a);
int GetTexturePageIndex(int c);
int GetTexturePageIndex(int index);
int GetTextureSetFromName(const u8 *p);
int GetTextureNumberFromName(const u8 *p);
int TextureBoundsHandler(const u8 *list, const u8 *name);
int TextureImageHandler(void *data, const u8 *name);
int TextureClutHandler(u8 *data, const u8 *name);
void TextureHandler(void);

#endif
