#ifndef OVL5_H
#define OVL5_H
/* Data and prototypes of OVERLAY5 (Batcomputer screens, source/overlay5/batcomp2.c, loaded at 0x80010000).
 * Overlay data lies outside the gp window, hence FAR_DATA. */
#include "game.h"

/* Hooks the primitive into the ordering table slot `n` (in words) of the current table CurrentOrderingTable. */
#define PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = (u32 *)(uptr)(u32)CurrentOrderingTable + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(uptr)(p) & 0xFFFFFF); \
    } while (0)

/* One entry of the controller button table (54 bytes): which command icons are lit and where the text / area boxes of the page lie. */
typedef struct HintRecord {
    u16 f00;
    u16 lit[5];                  /* 0x02: button codes of the five command icons (non-zero = lit) */
    u16 icon[5];                 /* 0x0C: texture rectangle of the lit icon */
    u8 pad16[0x26 - 0x16];
    Rect text;                   /* 0x26: box of the text */
    Rect area;                   /* 0x2E: box of the picture area */
} HintRecord;

typedef char HintRecord_size_check[sizeof(HintRecord) == 54 ? 1 : -1];

/* A queued message of the message box (0x210 bytes, six of them at MessageRecords). */
typedef struct MessageRecord {
    char text[0x200];            /* 0x000: the word wrapped text */
    /* 0x200: position of the box */
    s16 x;
    s16 y;
    Rect box;                    /* 0x204: the box the text is wrapped into */
    u32 font;                    /* 0x20C */
} MessageRecord;

typedef char MessageRecord_size_check[sizeof(MessageRecord) == 0x210 ? 1 : -1];

/* One entry of the list that BuildEntryList builds from the bat computer's data records (0x1C bytes). */
typedef int (*IntVoidFn)(void);

P32_DEFINE_F(IntVoidFn);

typedef struct BatCompEntry {
    s16 id;                      /* 0x00 */
    s16 unused02;
    s16 unused04;
    s16 pad06;
    u32 w08;                     /* 0x08 */
    u32 w0C;
    P32F(IntVoidFn) fn;             /* 0x10 */
    s16 index;                   /* 0x14: index of the record */
    s16 unused16;
    s16 unused18;
    s16 pad1A;
} BatCompEntry;

/* The big state of the bat computer (BatCompStateBlock points to it, 0x9418 bytes). Only the fields the ported code uses;
 * 0x24: 300 picture pointers, 0x554: 256 sub picture pointers, 0x8DD4: text pointer table, 0x9414: OVERLAY4 table. */
typedef void (*Ovl4Fn)(void);

P32_DEFINE(Ovl4Fn);

typedef struct BatCompState {
    u32 serialMem;                     /* 0x00: saved frame state (NextMemorySerial) */
    u16 serialMsg;                     /* 0x04: saved NextMessageSerial result */
    u16 modelGen;                     /* 0x06: saved level */
    u8 pad08[2];
    s16 lineTime;                     /* 0x0A */
    u16 rectX;                     /* 0x0C */
    u16 rectY;                     /* 0x0E */
    u16 heldFrames;                     /* 0x10 */
    u16 idleFrames;                     /* 0x12 */
    u16 timeMin;                     /* 0x14 */
    u16 timeSec;                     /* 0x16 */
    s16 scroll;                     /* 0x18 */
    u8 flags;                      /* 0x1A */
    u8 drawFlags;                      /* 0x1B */
    u16 lastPad;                     /* 0x1C */
    s16 xaStarted;                     /* 0x1E */
    P32(u8) buf20;                   /* 0x20 */
    P32(void) pics[300];             /* 0x24: packed 32x32 pictures by number (StorePictureSlot) */
    u32 curSrc;                    /* 0x4D4 */
    s16 curId;                    /* 0x4D8 */
    u16 multiSelect;                    /* 0x4DA */
    u16 slotFlag;                    /* 0x4DC */
    s16 curItem;                    /* 0x4DE */
    u16 menuDataReady;                    /* 0x4E0 */
    u8 pad4E2[2];
    u32 groupText;                    /* 0x4E4 */
    u16 slotsA[4];                 /* 0x4E8 */
    u16 slotsB[4];                 /* 0x4F0 */
    u16 vramX;                    /* 0x4F8: VRAM record (0x24 bytes) */
    u16 vramY;
    u8 pad4FC[0x508 - 0x4FC];
    u16 texU;
    u16 texV;
    u8 pad50C[0x512 - 0x50C];
    u16 tpage;
    u8 pad514[0x51C - 0x514];
    u16 vram2X;                    /* 0x51C: second VRAM record */
    u16 vram2Y;
    u8 pad520[0x538 - 0x520];
    u16 clut;
    u8 pad53A[0x540 - 0x53A];
    u16 viewX;
    u16 viewY;
    s16 viewMaxX;
    s16 viewMaxY;
    s16 unused548;
    s16 cursorStep;
    s16 unused54C;
    u8 pad54E[2];
    u32 menuData;
    P32(void) subPics[256];          /* 0x554: large pictures by number (StoreSubPictureSlot) */
    union {
        char text954[0x400];     /* 0x954 */
        struct {
            char pad954[0x200];
            char line[0x200];    /* 0xB54: formatting buffer of the info line */
        };
    };
    char text_D54[0x80];         /* 0xD54: name / text buffer */
    u8 picBuf[0x8000];           /* 0xDD4: unpacked picture data (UnpackData) */
    P32(char) texts[400];            /* 0x8DD4: the text pointer table (LoadMessagesByIdKind) */
    P32(Ovl4Fn) ovl4Table;       /* 0x9414: the OVERLAY4 function table */
} BatCompState;

typedef char BatCompState_size_check[sizeof(BatCompState) == 0x9418 ? 1 : -1];

/* Function table of the viewer driver overlay (OVERLAY6 area, returned by LoadEntryToBuffer; ViewerDriverTable). */
typedef void (*BatCompFn00)(void);

P32_DEFINE_F(BatCompFn00);

typedef void (*BatCompFn04)(void);

P32_DEFINE_F(BatCompFn04);

typedef const char *(*BatCompFn08)(int id);

P32_DEFINE_F(BatCompFn08);

typedef int (*BatCompFn0C)(int id, u8 *buf);

P32_DEFINE_F(BatCompFn0C);

typedef int (*BatCompFn14)(int id, u8 *buf);

P32_DEFINE_F(BatCompFn14);

typedef int (*BatCompFn18)(int id);

P32_DEFINE_F(BatCompFn18);

typedef int (*BatCompFn1C)(int id);

P32_DEFINE_F(BatCompFn1C);

typedef int (*BatCompFn20)(int id);

P32_DEFINE_F(BatCompFn20);

typedef int (*BatCompFn24)(int id);

P32_DEFINE_F(BatCompFn24);

typedef int (*BatCompFn28)(int id, u8 *buf);

P32_DEFINE_F(BatCompFn28);

typedef struct BatCompVtbl {
    P32F(BatCompFn00) fn00;
    P32F(BatCompFn04) fn04;
    P32F(BatCompFn08) fn08;
    P32F(BatCompFn0C) fn0C;
    u32 pad10;
    P32F(BatCompFn14) fn14;
    P32F(BatCompFn18) fn18;
    P32F(BatCompFn1C) fn1C;
    P32F(BatCompFn20) fn20;
    P32F(BatCompFn24) fn24;
    P32F(BatCompFn28) fn28;
} BatCompVtbl;

/* Strings and tables of the overlay's own data (rodata head). */
GVAR_FAR(char, Batcomp2SourceName, []);              /* "source/overlay5/batcomp2.c" */
GVAR_FAR(u32, BatcompFileIds, []);               /* file index by AreaVariant */
GVAR_FAR(u32, MinimumSubFileSizes, []);               /* minimum sub file size by AreaVariant */
GVAR_FAR(const char, HexIdFormat, []);        /* "%4.4x" */
GVAR_FAR(const char, TwoStringsFormat, []);        /* "%s   %s" */
GVAR_FAR(const char, ItemCountFormat, []);        /* "%s (%s %d)" */
GVAR_FAR(const char, StringFormat, []);        /* "%s" */
GVAR_FAR(const char, ThreeStringsFormat, []);        /* "%s%s%s" */
GVAR_FAR(const char, SmallModelNameFormat, []);
GVAR_FAR(const char, ModelNameFormat, []);
GVAR_FAR(const char, ClockFormat, []);
GVAR_FAR(const char, CmapChunkName, []);

/* EXE data. */
GVAR_FAR(u8, WhiteRgb, []);                /* white colour triple for the texture quad drawer */
GVAR_FAR(const char *, TextStrings, []);       /* command name strings */
GVAR_FAR(u32, ValueLabelText);
GVAR_FAR(u32, NoControllerText);
GVAR_FAR(u8, MissionProgress);
GVAR_FAR(u8, ClockHours);
GVAR_FAR(u8, ClockMinutes);
GVAR_FAR(u8, ClockSeconds);
GVAR_FAR(u8, GlobalByteTable, []);
GVAR_FAR(HintRecord, HintRecords, []);
GVAR_FAR(s16, SpinAngle0);
GVAR_FAR(s16, SpinAngle1);
GVAR_FAR(s16, SpinAngle2);
GVAR_FAR(s16, ButtonCodeLeftA);
GVAR_FAR(s16, ButtonCodeLeftB);
GVAR_FAR(s16, ButtonCodeCursorA);
GVAR_FAR(s16, ButtonCodeCursorB);
GVAR_FAR(u32, SavedOrderingTable);                 /* saved ordering table pointer while the icon strip is drawn */
GVAR_FAR(u16, RememberedBatcompId);
GVAR_FAR(u16, PanelOriginX);
GVAR_FAR(u16, PanelOriginY);
GVAR_FAR(u32, Ovl5HookSlot2);
GVAR_FAR(u32, Ovl5HookSlot3);
GVAR_FAR(u32, Ovl5HookSlot4);
GVAR_FAR(u32, GameFlags);
GVAR_FAR(u16, PadButtons, []);
GVAR_FAR(u16, PadHeldState);
GVAR_FAR(AssetEntry, ViewerAssetEntries, []);                /* file entry 83 of AssetTable (entry 84 follows) */
GVAR_FAR(const char *, CardSlotLabelFormat);
GVAR_FAR(P32(struct_BatCompState), BatCompStateBlock);
GVAR_FAR(P32(struct_BatCompVtbl), ViewerDriverTable);
GVAR_FAR(P32(struct_BatCompEntry), BatcompEntries);
GVAR_FAR(s16, EntryListCount);
GVAR_FAR(u16, EntryListPosition);
GVAR_FAR(u16, MessageCopyMode);
GVAR_FAR(u16, MessageRecordCount);
GVAR_FAR(u16, MessageScanIndex);
GVAR_FAR(MessageRecord, MessageRecords, []);                /* 6 queued messages */
GVAR_FAR(u16, EntryListMenu);                 /* first halfword of the entry list menu (a Menu at 0x800158A0) */
GVAR_FAR(u16, ListOriginX);
GVAR_FAR(u16, ListOriginY);
GVAR_FAR(u16, ListScrollX);
GVAR_FAR(u16, ListScrollY);
GVAR_FAR(u8, EntryListMain, []);
GVAR_FAR(u8, EntryListSub, []);
GVAR_FAR(u8, EntryListAlt, []);
GVAR_FAR(u16, View3dSpinX);
GVAR_FAR(u16, View3dSpinY);
GVAR_FAR(u16, View3dSpinZ);
GVAR_FAR(u16, ListScrollPhase);
GVAR_FAR(u16, LastSelectedItemId);
GVAR_FAR(u16, PadSlot0State);
GVAR_FAR(u16, PadSlot1State);
GVAR_FAR(u16, ViewerPadFlags);
GVAR_FAR(u16, ViewerFlags);
GVAR_FAR(u16, MinigamePadFlagsA);
GVAR_FAR(u16, MinigamePadFlagsB);
GVAR_FAR(u16, DriverMessageId);
GVAR_FAR(u16, DriverMessageDone);
GVAR_FAR(u32, ViewerBufferAddr);
GVAR_FAR(u16, ViewerBufferMode);
GVAR_FAR(s16, RecordImageTable, []);
GVAR_FAR(u8, FlatQuadColour, []);                /* colour triple */
GVAR_FAR(u8, BatcompIffHandlersA, []);
GVAR_FAR(u8, BatcompIffHandlersB, []); /* IFF chunk tables */
GVAR_FAR(u8, ViewerDefaultBuffer, []);
/* Menu records of the screens. */
GVAR_FAR(u8, BcMenuEntryList, []);
GVAR_FAR(u8, BcMenuTop, []);
GVAR_FAR(u8, BcMenuChoice, []);
GVAR_FAR(u8, BcMenuResult, []);
GVAR_FAR(u8, BcMenuMain, []);
GVAR_FAR(u8, BcMenuAlt, []);

/* EXE / driver functions called by the screens. */
u16 CanStartEvent(u16 pad);
u16 IsEventReadyToArm(u16 pad);
EventRecord *GetEventRecord(u16 id);
EventGroup *GetEventGroup(u8 id);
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
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);

/* Functions of the overlay itself, used before their definition or by several files. */

#endif
