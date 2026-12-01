/* Functions defined in src/reimpl/overlay2/gadgetmenu.c. */
#ifndef OVERLAY2_GADGETMENU_H
#define OVERLAY2_GADGETMENU_H

#include "ovl2.h"

void DrawGadgetCarousel(Menu *pane);
void DrawSelectedEntryText(int a, int b, MenuItem *it);
void DrawSelectedEntryValueText(int a, int b, MenuItem *it);
void ClearMenuEntryFields(Menu *m);
int CountVisibleMenuEntries(Menu *m);
MenuItem *FindMenuEntry(Menu *m, u16 mask, s16 key);
MenuItem *FindHudItem(u16 mask, s16 key);
void SetHudItemValue(MenuItem *it, u32 a1, u32 a2, const u8 *tbl);
void RefreshHudItemLists(void);
void ResetPaneSelection(Menu *a);
void DrawPanelDescription(int sel);
void DrawGadgetSelectionScreen(void);
void StepPaneKeyRepeat(void *a0, Menu *pane);
void ClearPaneKeyRepeat(void *a0, Menu *pane);
void UpdatePane(Menu *pane);
void UpdatePaneWithText1(Menu *pane);
void UpdatePaneWithText0(Menu *pane);
void ScrollPanePrevious(void *a0, Menu *pane);
void ScrollPaneNext(void *a0, Menu *pane);
void SelectGadgetItem(MenuItem *it);
void ToggleGadgetSelection(MenuItem *it);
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
void DrawGadgetInfoWindow(Menu *pane);
void RedrawGadgetBackdrop(void);
void OpenPauseMenu(void);
void ForgetCursorMenu(void);
void DrawSpinningModel(void);
void StartSpinningModel(int v);
void DrawHudItemName(u16 *x, u16 *y, MenuItem *it);
void DrawHudSliderRow(u16 *x, u16 *y, MenuItem *it);
void ActivateMainPauseMenu(void);
void ActivateSoundSubMenu(MenuItem *it);
void DrawSoundOptionHelp(void *a0, void *a1, MenuItem *it, Menu *pane);
void PauseMenuAction(MenuItem *it, Menu *pane);
void ChangeSliderVolume(MenuItem *it, void *unused, int delta);
void SliderStepUp(MenuItem *it, void *a1);
void SliderStepDown(MenuItem *it, void *a1);

#endif
