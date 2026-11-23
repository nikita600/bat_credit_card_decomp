/* Functions defined in src/reimpl/overlay1/frontend.c. */
#ifndef OVERLAY1_FRONTEND_H
#define OVERLAY1_FRONTEND_H

#include "ovl1.h"

void PollCardPorts(int a);
void SetupFrontEndBackdrop(void);
void UnloadFrontEndImages(void);
void LoadFrontEndAsset(AssetEntry *entry, const u8 *subA, const u8 *subB);
int DisabledDebugHook(void);
void UpdateScreenDispatcher(void);
void DrawFrontEndBackdrop(void);
void UpdateFrontEnd(void);
int WrapDeviceText(int a);
void MoveMenuSelection(int lo, int hi);
void MainMenuScreen(void);
void MainMenuScreen(void);
void EnterMemoryCardScreen(void);
void EnterMemoryCardScreen(void);
void LoadFromCardScreen(void);
void LoadFromCardScreen(void);
void SaveToCardScreen(void);
void SaveToCardScreen(void);
int AdjustValueWithButtons(u16 *value, int step, int max);
void SettingsScreen(void);
void SettingsScreen(void);
void UpdateDebugCursor(void);
void DrawDebugCursor(void);
void OptionsScreen(void);
void OptionsScreen(void);
void DrawSelectionMarker(int x, int y, int z, int angle);
void DrawMenuShade(const void *unused0, int unused1, const Rect *box, int shadow);
void DrawLeaderLine(const u16 *e, int x1, int y2, int mode);
void DrawOptionsScreen(int draw, int progress);
void DrawScrollBarMarker(int pos);
void UpdateScrollAnimation(void);
void LeaveScreenOnBack(void);
void LeaveScreenOnBack(void);
void CarouselInput(void);
void CarouselInput(void);
void EndFrontEndFrame(void);
void DrawModelObject(Ovl1Obj *obj, u16 bright, u16 dark, const u8 *colour);
void DrawModelFaces(Ovl1Model *r);
int SlideMenuEntryIn(int i);
int FlyOutMenuEntry(int i);
void DrawMenuEntryText(void);
void DrawMenuEntryText(void);
void AttachPendingText(void);
void UpdateMenuListScreens(const void *unused, int count, int flag);
void EnterScreen(void);
void EnterScreen(void);
void OpenSubMenu(int a);
void BuildScreenMenu(int a);
void BuildScreenMenu(int screen);
PolyFT4 **DrawFlatSprite(PolyFT4 **out, int x, int y, const TexRect *tex, const u8 *rgb, int depth);
void DrawSprite3D(PolyFT4 **out, const s16 *pos, const void *rot, const TexRect *tex, const u8 *rgb, int scale, u16 mode);
u8 FindPaletteInCache(u16 clut);
u8 GetPaletteCacheRow(u16 clut, u16 *pal);
void ReuploadTexturePalettes(int set);
void ResetItemOrder(void);
void ResetItemOrder(void);
void DrawMenuItem3D(int a0, u16 a1, int a2, int a3, int unused, u16 ang, u16 flag);
void EnterCardScreenOnButton(void);

#endif
