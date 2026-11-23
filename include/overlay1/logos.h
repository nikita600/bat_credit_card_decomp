/* Functions defined in src/reimpl/overlay1/logos.c. */
#ifndef OVERLAY1_LOGOS_H
#define OVERLAY1_LOGOS_H

#include "ovl1.h"

s16 MovieAbortCallback(void);
void PlayMovieAtTop(const MovieDesc *movie, int timeout);
void DrawLogoSprite(PolyFT4 **out, const void *rot, const u8 *rgb, const u8 *tex, int scale, int z);
int SpinningLogoState(void *slot);
void RunLogoScene(void);

#endif
