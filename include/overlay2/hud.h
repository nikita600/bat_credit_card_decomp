/* Functions defined in src/reimpl/overlay2/hud.c. */
#ifndef OVERLAY2_HUD_H
#define OVERLAY2_HUD_H

#include "ovl2.h"

u16 IsActorIdListed(Actor *a);
void SetNearClipDistance(FileSlot *v);
void ResetNearClipIfMatches(const FileSlot *v);
void SetHudBlendValue(int a);
u8 RandomByteInRange(u8 lo, u8 hi);
void StartScreenFlash(int a, int b, int c, int d, int e, int f, int g, int h);
void UpdateScreenFlash(u8 idx);
void SetMinimapNibble(s16 x, s16 y, s16 val);
int BuildMinimapBuffer(void);
void UpdateMinimapScroll(void);
void StartMinimapScroll(MapScrollCb cb);
void DrawMinimapDisc(Actor *a, const void *b, Actor *p);
void DrawHudQuadRow(int count, int base);
void DrawHudBoxFrame(int slot, int blend, TexRect *pics, u8 *colA, u8 *colB);
void **AddHudTexturedQuad(void **out, TexRect *base);
void DrawHudBar(FlashRec *box, int value, TexRect *pics, int flag);
void DrawHudClock(int x, int y);
void SetHudLeftPicture(int a);
void SetHudLeftPicture(int v);
void SetHudRightPicture(int a);
void SetHudRightPicture(int v);
void DrawHudPictures(TexRect *pics);
void DrawHudClockAndBoxes(TexRect *pics, int x, int y);
void DrawSlidingTitle(const void *str);
void DrawHudFrameSlideIn(void);
void DrawHudCounters(TexRect *pics);
void DrawHudGauge(TexRect *pics, const u8 *rgb, u16 v2, u16 v1, u16 x, u16 y);
void SelectHudMessageColours(u16 id);
void UpdatePlayerHudGauge(TexRect *pics, Actor *a);
void DrawHudBoxFrames(void);
void DrawHudPictureScaled(TexRect *pics, int x, int y, u16 scale);
void DrawActorHud(Actor *a, FileSlot *slot, Actor *c);

#endif
