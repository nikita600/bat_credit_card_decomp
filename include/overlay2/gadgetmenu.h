/* Functions defined in src/reimpl/overlay2/gadgetmenu.c. */
#ifndef OVERLAY2_GADGETMENU_H
#define OVERLAY2_GADGETMENU_H

#include "ovl2.h"

void DrawGadgetCarousel(HudPane *pane);
void DrawSelectedEntryText(int a, int b, HudItem *it);
void DrawSelectedEntryValueText(int a, int b, HudItem *it);
void ClearMenuEntryFields(HudMenu *m);
int CountVisibleMenuEntries(HudMenu *m);
HudItem *FindMenuEntry(HudMenu *m, u16 mask, s16 key);
HudItem *FindHudItem(u16 mask, s16 key);
void SetHudItemValue(HudItem *it, u32 a1, u32 a2, const u8 *tbl);
void RefreshHudItemLists(void);
void ResetPaneSelection(HudPane *a);
void DrawPanelDescription(int sel);
void DrawGadgetSelectionScreen(void);
void StepPaneKeyRepeat(void *a0, HudPane *pane);
void ClearPaneKeyRepeat(void *a0, HudPane *pane);
void UpdatePane(HudPane *pane);
void UpdatePaneWithText1(HudPane *pane);
void UpdatePaneWithText0(HudPane *pane);
void ScrollPanePrevious(void *a0, HudPane *pane);
void ScrollPaneNext(void *a0, HudPane *pane);
void SelectGadgetItem(HudItem *it);
void ToggleGadgetSelection(HudItem *it);
void CloseGadgetScreen(void);
void StartGadgetPanelSlideOut(void);
void OnOtherPanelClosed(void);
void StartOtherPanelSlide(void);
void ShowSecondListMenu(void);
void StartSecondListSlide(void);
void ShowFirstListMenu(void);
void StartFirstListSlide(void);
void ShowThirdMenu(void);
void StartThirdMenuSlide(void);
void DrawTiledBackdrop(u16 cx, u16 cy, s16 scale, u16 idx);
void MoveBackdropLight(void);
void BeginGadgetScreenFrame(void);
void BeginGadgetScreenFrame(void);
void OpenGadgetScreen(void);
void OpenGadgetScreen(void);
void DrawGadgetInfoWindow(HudPane *pane);
void RedrawGadgetBackdrop(void);
void OpenPauseMenu(void);
void ForgetCursorMenu(void);
void DrawSpinningModel(void);
void StartSpinningModel(int v);
void DrawHudItemName(u16 *x, u16 *y, HudItem *it);
void DrawHudSliderRow(u16 *x, u16 *y, HudItem *it);
void ActivateMainPauseMenu(void);
void ActivateSoundSubMenu(HudItem *it);
void DrawSoundOptionHelp(void *a0, void *a1, HudItem *it, HudPane *pane);
void PauseMenuAction(HudItem *it, HudPane *pane);
void ChangeSliderVolume(HudItem *it, void *unused, int delta);
void SliderStepUp(HudItem *it, void *a1);
void SliderStepDown(HudItem *it, void *a1);

#endif
