#ifndef OVL5_H
#define OVL5_H
/* Data and prototypes of OVERLAY5 (Batcomputer screens, source/overlay5/batcomp2.c, loaded at 0x80010000).
 * Overlay data lies outside the gp window, hence FAR_DATA. */
#include "game.h"

/* Hooks the primitive into the ordering table slot `n` (in words) of the current table CurrentOrderingTable. */
#define PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = CurrentOrderingTable + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | OtAddress(p); \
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



/* Batcomputer screen state. The offset comments identify fields in the original. */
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
    u8 *buf20;                   /* 0x20 */
    const void *pics[300];           /* Packed 32x32 pictures by number. */
    const void *curSrc;             /* Last large picture unpacked into picBuf. */
    s16 curId;                    /* 0x4D8 */
    u16 multiSelect;                    /* 0x4DA */
    u16 slotFlag;                    /* 0x4DC */
    s16 curItem;                    /* 0x4DE */
    u16 menuDataReady;                    /* 0x4E0 */
    u8 pad4E2[2];
    const char *groupText;                    /* 0x4E4 */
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
    u32 *menuData;
    const void *subPics[256];        /* Large pictures by number. */
    union {
        char text954[0x400];     /* 0x954 */
        struct {
            char pad954[0x200];
            char line[0x200];    /* 0xB54: formatting buffer of the info line */
        };
    };
    char text_D54[0x80];         /* 0xD54: name / text buffer */
    u8 picBuf[0x8000];           /* 0xDD4: unpacked picture data (UnpackData) */
    const char *texts[400];            /* 0x8DD4: the text pointer table (LoadMessagesByIdKind) */
#ifdef BAT_ORIGINAL_LAYOUT
    void **ovl4Table;                  /* 0x9414: the OVERLAY4 function words (overlay_tables.h) */
#endif
} BatCompState;
ORIG_SIZE(BatCompState, 0x9418);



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
GVAR_FAR(u32 *, SavedOrderingTable);                 /* saved ordering table pointer while the icon strip is drawn */
GVAR_FAR(u16, RememberedBatcompId);
GVAR_FAR(u16, PanelOriginX);
GVAR_FAR(u16, PanelOriginY);
GVAR_FAR(u32, Ovl5HookSlot2);
GVAR_FAR(u32, Ovl5HookSlot3);
GVAR_FAR(u32, Ovl5HookSlot4);
GVAR_FAR(u32, GameFlags);
GVAR_FAR(struct BatCompState *, BatCompStateBlock);
GVAR_FAR(u16, MessageCopyMode);
GVAR_FAR(u16, MessageRecordCount);
GVAR_FAR(u16, MessageScanIndex);
GVAR_FAR(MessageRecord, MessageRecords, []);                /* 6 queued messages */
GVAR_FAR(u16, View3dSpinX);
GVAR_FAR(u16, View3dSpinY);
GVAR_FAR(u16, View3dSpinZ);
GVAR_FAR(u16, PadSlot0State);
GVAR_FAR(u16, PadSlot1State);
GVAR_FAR(s16, RecordImageTable, []);
GVAR_FAR(u8, FlatQuadColour, []);                /* colour triple */
GVAR_FAR(IffChunkDef, BatcompIffHandlersA, [2]);
GVAR_FAR(IffChunkDef, BatcompIffHandlersB, [2]); /* IFF chunk tables */
/* Menu records of the screens. */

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
void CopyBytes(void *dst, const void *src, u32 n);
void PlaySoundFlat(u32 a);
void PlayXaChannel(int a);
void StopXaStreamNow(void);
void InitPadPort(int a);
int IsScreenFxActive(void);
void PopMenu(void);

/* Functions of the overlay itself, used before their definition or by several files. */

/* ---- menus: input tables, items and menu records (imported into native objects) ---- */
GVAR_FAR(MenuInput, BcInputs, [23]);
GVAR_FAR(MenuItem, BcTopItems, [8]);
GVAR_FAR(Menu, BcMenuTop);
GVAR_FAR(MenuInput, BcChoiceInputs, [5]);
GVAR_FAR(MenuItem, BcChoiceItems, [2]);
GVAR_FAR(Menu, BcMenuChoice);
GVAR_FAR(MenuInput, BcResultInputs, [5]);
GVAR_FAR(MenuItem, BcResultItems, [3]);
GVAR_FAR(Menu, BcMenuResult);
GVAR_FAR(MenuInput, BcMainInputs, [4]);
GVAR_FAR(MenuItem, BcMainItems, [1]);
GVAR_FAR(Menu, BcMenuMain);
GVAR_FAR(MenuInput, BcAltPreInputs, [2]);
GVAR_FAR(MenuItem, BcAltPreItems, [1]);
GVAR_FAR(Menu, BcMenuAlt);
GVAR_FAR(MenuInput, BcEntryInputs, [12]);
GVAR_FAR(MenuItem, BcEntryItems, [1]);
GVAR_FAR(Menu, BcMenuEntryList);
GVAR_FAR(Menu, EntryListMenu);
GVAR_FAR(MenuInput, EntryListMain, [6]);
GVAR_FAR(MenuInput, EntryListSub, [12]);
GVAR_FAR(MenuInput, EntryListAlt, [7]);
#define ViewerDefaultBuffer (BcTopItems)
#define ViewerPadFlags (BcTopItems[5].flags)
#define ViewerFlags (BcTopItems[6].flags)
#define ViewerBufferAddr (BcMenuTop.items)
#define ViewerBufferMode (BcMenuTop.count)
#define MinigamePadFlagsA (BcChoiceItems[0].flags)
#define MinigamePadFlagsB (BcChoiceItems[1].flags)
#define DriverMessageId (BcMainItems[0].text2)
#define DriverMessageDone (*(u16 *)&BcMainItems[0].arg)
#define LastSelectedItemId (*(u16 *)&BcEntryItems[0].arg)
#define ListScrollPhase (BcMenuEntryList.cursor)
#define BatcompEntries (EntryListMenu.items)
#define EntryListCount (*(s16 *)&EntryListMenu.count)
#define EntryListPosition (EntryListMenu.cursor)
#define ListOriginX (EntryListMenu.defX)
#define ListOriginY (EntryListMenu.defY)
#define ListScrollX (*(u16 *)&EntryListMenu.pageMode)
#define ListScrollY (EntryListMenu.action)

#ifdef BAT_ORIGINAL_LAYOUT
GVAR_FAR(void **, ViewerDriverTable);   /* function table of a loaded overlay (overlay_tables.h) */
#endif

#endif
