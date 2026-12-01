/* Functions defined in src/reimpl/overlay5/batcomp2.c. */
#ifndef OVERLAY5_BATCOMP2_H
#define OVERLAY5_BATCOMP2_H

#include "game.h"

void InitBatComputer(u32 level);
void ExitBatComputer(void);
void UpdateBatComputer(void);
u32 *LoadMenuDataFile(void);

void ResetEntryList(MenuInput *v);
void SetButtonCodes(int which, int btn);
void SetButtonMarkers(void);
void SetCursorMarkersOn(void);
void ClearLeftButtonCodes(void);
void ClearCursorMarkers(void);
void DrawCommandIconStrip(int sel);
void ResetMessageState(void);
void ClearSelectedRecordsA(void);
void ClearSelectedRecordsB(void);
void QueueMessage(u32 font, Rect *r, const char *src);
void DrawShadedLine(const char *str, u32 flag);
void UpdateLineDisplayTime(void);
void ShowLine(const char *s, u32 flag);
void BuildEntryList(int target);
void InitScreen(void);
int LoadScreenSubFile(AssetEntry *entry, u32 id);
void SpinViewRightStep(void);
void SpinViewLeftStep(void);
void TiltViewUpStep(void);
void TiltViewDownStep(void);
void LeaveViewerPage(const void *unused, Menu *menu);
void DrawButton(u16 *x, u16 *y, u16 *state, u32 unused, const char *text, u32 flag);
void DrawPictureGrid(int x0, int y0, s16 *pos);
void DrawLargePicture(int cx, int cy, int w, int h, u32 which);
void DrawRecordImage(int x, int y, EventRecord *rec, Menu *obj);
int RecordKindHasPicture(u32 id);
void DrawRecordListLine(u16 *yp, const void *unused, MenuItem *item, Menu *page);
void LoadRecordGroup(EventRecord *rec);
void DrawRecordDetail(u32 pidx, const void *a1, const void *a2, EventRecord *rec, u32 mode, u32 arg, u32 sel, u32 extra);
void DrawListItem(s16 *a0, s16 *a1, MenuItem *item, Menu *page);
void ShowSlotLineMessage(void);
void ShowDriverMessage(int a);
void RunDriverAction(u32 a);

#endif
