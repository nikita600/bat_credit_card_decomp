#ifndef OVL5_H
#define OVL5_H
/* Data and prototypes of OVERLAY5 (Batcomputer screens, source/overlay5/batcomp2.c, loaded at 0x80010000).
 * Overlay data lies outside the gp window, hence FAR_DATA. */
#include "game.h"

/* Hooks the primitive into the ordering table slot `n` (in words) of the current table CurrentOrderingTable. */
#define PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = (u32 *)CurrentOrderingTable + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF); \
    } while (0)

/* Strings and tables of the overlay's own data (rodata head). */
extern char Batcomp2SourceName[] FAR_DATA;              /* "source/overlay5/batcomp2.c" */
extern u32 BatcompFileIds[] FAR_DATA;               /* file index by AreaVariant */
extern u32 MinimumSubFileSizes[] FAR_DATA;               /* minimum sub file size by AreaVariant */
extern const char HexIdFormat[] FAR_DATA;        /* "%4.4x" */
extern const char TwoStringsFormat[] FAR_DATA;        /* "%s   %s" */
extern const char D_80010194[] FAR_DATA;        /* "%s (%s %d)" */
extern const char D_800101A0[] FAR_DATA;        /* "%s" */
extern const char D_800101A4[] FAR_DATA;        /* "%s%s%s" */
extern const char D_800101EC[] FAR_DATA, D_800101F4[] FAR_DATA, D_800101FC[] FAR_DATA, D_8001020C[] FAR_DATA;

/* EXE data. */
extern u8 WhiteRgb[] FAR_DATA;                /* white colour triple for the texture quad drawer */
extern const char *TextStrings[] FAR_DATA;       /* command name strings */
extern u32 D_80071FC4 FAR_DATA, D_80071E24 FAR_DATA;
extern u8 D_800D28B1 FAR_DATA, MissionProgress FAR_DATA, ClockHours FAR_DATA, ClockMinutes FAR_DATA, ClockSeconds FAR_DATA;
extern u8 D_800D28AE FAR_DATA;
extern u8 GlobalByteTable[] FAR_DATA;
extern u8 HintRecords[] FAR_DATA;                /* controller button table, 54 bytes per entry */
extern s16 SpinAngle0 FAR_DATA, SpinAngle1 FAR_DATA, SpinAngle2 FAR_DATA;
extern s16 D_800D1C56 FAR_DATA, D_800D1C20 FAR_DATA, D_800D1C58 FAR_DATA, D_800D1C22 FAR_DATA;
extern u32 SavedOrderingTable FAR_DATA;                 /* saved ordering table pointer while the icon strip is drawn */
extern u16 D_800D1BA8 FAR_DATA;
extern u16 D_800D1BFA FAR_DATA, D_800D1BFC FAR_DATA;
extern u32 D_800D3DC8 FAR_DATA, D_800D3DCC FAR_DATA, D_800D3DD0 FAR_DATA;
extern u32 GameFlags FAR_DATA;
extern u16 PadButtons[] FAR_DATA;
extern u16 PadHeldState FAR_DATA;
extern u16 D_80082B7C FAR_DATA, D_80082B7E FAR_DATA, PadMaskPrevious FAR_DATA, PadMaskNext FAR_DATA;
extern u8 D_8006232C[] FAR_DATA;                /* file entry 83 of AssetTable (entry 84 follows) */
extern const char *D_80071DEC FAR_DATA;

/* One entry of the list that BuildEntryList builds from the bat computer's data records (0x1C bytes). */
typedef struct BatCompEntry {
    s16 id;                      /* 0x00 */
    s16 f02;
    s16 f04;
    s16 pad06;
    u32 w08;                     /* 0x08 */
    u32 w0C;
    int (*fn)(void);             /* 0x10 */
    s16 index;                   /* 0x14: index of the record */
    s16 f16;
    s16 f18;
    s16 pad1A;
} BatCompEntry;

/* The big state of the bat computer (BatCompStateBlock points to it, 0x9418 bytes). Only the fields the ported code uses;
 * 0x24: 300 picture pointers, 0x554: 256 sub picture pointers, 0x8DD4: text pointer table, 0x9414: OVERLAY4 table. */
typedef struct BatCompState {
    u32 f00;                     /* 0x00: saved frame state (NextMemorySerial) */
    u16 f04;                     /* 0x04: saved NextMessageSerial result */
    u16 f06;                     /* 0x06: saved level */
    u8 pad08[2];
    s16 f0A;                     /* 0x0A */
    u16 f0C;                     /* 0x0C */
    u16 f0E;                     /* 0x0E */
    u16 f10;                     /* 0x10 */
    u16 f12;                     /* 0x12 */
    u16 f14;                     /* 0x14 */
    u16 f16;                     /* 0x16 */
    s16 f18;                     /* 0x18 */
    u8 f1A;                      /* 0x1A */
    u8 f1B;                      /* 0x1B */
    u16 f1C;                     /* 0x1C */
    s16 f1E;                     /* 0x1E */
    u8 *buf20;                   /* 0x20 */
    u8 pad24[0x4D4 - 0x24];
    u32 f4D4;                    /* 0x4D4 */
    s16 f4D8;                    /* 0x4D8 */
    u16 f4DA;                    /* 0x4DA */
    u16 f4DC;                    /* 0x4DC */
    s16 f4DE;                    /* 0x4DE */
    u16 f4E0;                    /* 0x4E0 */
    u8 pad4E2[2];
    u32 f4E4;                    /* 0x4E4 */
    u16 f4E8[4];                 /* 0x4E8 */
    u16 f4F0[4];                 /* 0x4F0 */
    u16 f4F8;                    /* 0x4F8: VRAM record (0x24 bytes) */
    u16 f4FA;
    u8 pad4FC[0x508 - 0x4FC];
    u16 f508;
    u16 f50A;
    u8 pad50C[0x512 - 0x50C];
    u16 f512;
    u8 pad514[0x51C - 0x514];
    u16 f51C;                    /* 0x51C: second VRAM record */
    u16 f51E;
    u8 pad520[0x538 - 0x520];
    u16 f538;
    u8 pad53A[0x540 - 0x53A];
    u16 f540;
    u16 f542;
    s16 f544;
    s16 f546;
    s16 f548;
    s16 f54A;
    s16 f54C;
    u8 pad54E[2];
    u32 f550;
    u8 pad554[0x954 - 0x554];
    char text954[0x400];         /* 0x954 */
    char text_D54[1];            /* 0xD54: name / text buffer */
} BatCompState;

/* Function table of the viewer driver overlay (OVERLAY6 area, returned by LoadEntryToBuffer; ViewerDriverTable). */
typedef void (*BatCompFn00)(void);
typedef void (*BatCompFn04)(void);
typedef const char *(*BatCompFn08)(int id);
typedef int (*BatCompFn0C)(int id, u8 *buf);
typedef int (*BatCompFn14)(int id, u8 *buf);
typedef int (*BatCompFn18)(int id);
typedef int (*BatCompFn1C)(int id);
typedef int (*BatCompFn20)(int id);
typedef int (*BatCompFn24)(int id);
typedef int (*BatCompFn28)(int id, u8 *buf);
typedef struct BatCompVtbl {
    BatCompFn00 fn00;
    BatCompFn04 fn04;
    BatCompFn08 fn08;
    BatCompFn0C fn0C;
    u32 pad10;
    BatCompFn14 fn14;
    BatCompFn18 fn18;
    BatCompFn1C fn1C;
    BatCompFn20 fn20;
    BatCompFn24 fn24;
    BatCompFn28 fn28;
} BatCompVtbl;

extern BatCompState *BatCompStateBlock FAR_DATA;
extern BatCompVtbl *ViewerDriverTable FAR_DATA;
extern BatCompEntry *BatcompEntries FAR_DATA;
extern s16 D_800158A8 FAR_DATA;
extern u16 D_800158AA FAR_DATA;
extern u16 D_800159B0 FAR_DATA, D_800159B2 FAR_DATA, D_8001661C FAR_DATA;
extern u8 MessageRecords[] FAR_DATA;                /* 6 records of 0x210 bytes (text lines of the message box) */
extern u16 D_800158A0 FAR_DATA;                 /* first halfword of the entry list menu (a Menu at 0x800158A0) */
extern u16 D_800158BA FAR_DATA, D_800158BC FAR_DATA, D_800158C0 FAR_DATA, D_800158C2 FAR_DATA;
extern u8 D_800158C4[] FAR_DATA, D_800158F4[] FAR_DATA, D_80015954[] FAR_DATA;
extern u16 View3dSpinX FAR_DATA, View3dSpinY FAR_DATA, D_800159AC FAR_DATA, D_80015886 FAR_DATA, D_80015874 FAR_DATA;
extern u16 PadSlot0State FAR_DATA, PadSlot1State FAR_DATA, D_800155B4 FAR_DATA;
extern u16 D_800155D0 FAR_DATA, D_80015654 FAR_DATA, D_80015670 FAR_DATA, D_80015772 FAR_DATA, D_80015784 FAR_DATA;
extern u32 D_8001560C FAR_DATA;
extern u16 D_80015610 FAR_DATA;
extern s16 D_80015990[] FAR_DATA;
extern u8 D_80015998[] FAR_DATA;                /* colour triple */
extern u8 BatcompIffHandlersA[] FAR_DATA, BatcompIffHandlersB[] FAR_DATA;     /* IFF chunk tables */
extern u8 D_80015528[] FAR_DATA;
/* Menu records of the screens. */
extern u8 D_8001587C[] FAR_DATA, D_80015608[] FAR_DATA, D_8001568C[] FAR_DATA, D_8001572C[] FAR_DATA, D_8001578C[] FAR_DATA,
          D_800157DC[] FAR_DATA;

/* EXE / driver functions called by the screens. */
u16 CanStartEvent(u16 pad);
u16 IsEventReadyToArm(u16 pad);
u16 *GetEventRecord(u16 id);
u8 *GetEventGroup(u8 id);
u16 GetEventPositionHalfword(u8 id);
u16 MapEventIdToIndex(u16 id);
void GetEventMapPosition(u8 id, s16 *x, s16 *y);
u16 ArmEvent(u16 id);
u16 PickBestMatchingGroup(void *arr, u16 *out);
s16 GetCursorStep(int dir, u16 pos);
void DrawHintRecord(int a);
void DrawModelAsPicture(int a, int b, int c, int d);
void ResetKind6Event1B(void);
u16 LookupLevelPair(u8 a, u16 *x, u16 *y);
void SetFontWindowColour(u32 index, u8 r, u8 g, u8 b);
void SetTextArea(int x, int y, int w, int h);
u16 GetCharHeight(u32 index, int ch);
void SetTextOption(u32 a);
void CopyBytes(void *dst, const void *src, u32 n);
u32 SetCurrentMenu(void *menu);
void DrawMenu(void *menu, int x, int y);
u32 GetCurrentMenu(void);
void SetOnlyMenu(u32 menu);
void SelectFirstListEntry(void *a);
void PlaySoundFlat(u32 a);
void PlayXaChannel(int a);
void StopXaStreamNow(void);
void InitPadPort(int a);
int IsScreenFxActive(void);
void PushMenu(int unused, u32 menu);
void PopMenu(void);
void SetDrawArea(void *p, Rect *r);
int GetTPage(int tp, int abr, int x, int y);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);

/* Functions of the overlay itself, used before their definition or by several files. */
void ResetEntryList(u32 v);
void SetButtonMarkers(void);
void SetCursorMarkersOn(void);
void ClearLeftButtonCodes(void);
void ClearCursorMarkers(void);
void ResetMessageState(void);
void ClearSelectedRecordsA(void);
void ClearSelectedRecordsB(void);
void QueueMessage(u32 font, Rect *r, const char *src);
void DrawShadedLine(char *str, u32 flag);
void UpdateLineDisplayTime(void);
void ShowLine(char *s, u32 flag);
void BuildEntryList(int target);
int LoadScreenSubFile(AssetEntry *entry, u32 id);
void SpinViewRightStep(void);
void SpinViewLeftStep(void);
void TiltViewUpStep(void);
void TiltViewDownStep(void);
void LeaveViewerPage(u32 a, u8 *menu);
void DrawPictureGrid(int x0, int y0, s16 *pos);
void DrawLargePicture(int cx, int cy, int w, int h, u32 which);
void DrawRecordImage(int x, int y, u8 *rec, u8 *obj);
int RecordKindHasPicture(u32 id);
void DrawRecordListLine(u16 *yp, u32 unused, u8 *item, u8 *page);
void LoadRecordGroup(u8 *rec);
void DrawRecordDetail(u32 pidx, u32 a1, u32 a2, u8 *rec, u32 mode, u32 arg, u32 sel, u32 extra);
void SetButtonCodes(int which, int btn);
void DrawCommandIconStrip(int sel);
void DrawButton(u16 *x, u16 *y, u16 *state, u32 unused, const char *text, u32 flag);
void InitScreen(void);
void ShowDriverMessage(int a);
void RunDriverAction(u32 a);
void ShowSlotLineMessage(void);
void DrawListItem(u32 a0, u32 a1, u8 *item, u8 *page);

#endif
