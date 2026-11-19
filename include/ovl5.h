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
extern HintRecord HintRecords[] FAR_DATA;

/* A queued message of the message box (0x210 bytes, six of them at MessageRecords). */
typedef struct MessageRecord {
    char text[0x200];            /* 0x000: the word wrapped text */
    s16 x, y;                    /* 0x200: position of the box */
    Rect box;                    /* 0x204: the box the text is wrapped into */
    u32 font;                    /* 0x20C */
} MessageRecord;
typedef char MessageRecord_size_check[sizeof(MessageRecord) == 0x210 ? 1 : -1];
extern s16 SpinAngle0 FAR_DATA, SpinAngle1 FAR_DATA, SpinAngle2 FAR_DATA;
extern s16 D_800D1C56 FAR_DATA, D_800D1C20 FAR_DATA, D_800D1C58 FAR_DATA, D_800D1C22 FAR_DATA;
extern u32 SavedOrderingTable FAR_DATA;                 /* saved ordering table pointer while the icon strip is drawn */
extern u16 RememberedBatcompId FAR_DATA;
extern u16 D_800D1BFA FAR_DATA, D_800D1BFC FAR_DATA;
extern u32 D_800D3DC8 FAR_DATA, D_800D3DCC FAR_DATA, D_800D3DD0 FAR_DATA;
extern u32 GameFlags FAR_DATA;
extern u16 PadButtons[] FAR_DATA;
extern u16 PadHeldState FAR_DATA;
extern u16 D_80082B7C FAR_DATA, D_80082B7E FAR_DATA, PadMaskPrevious FAR_DATA, PadMaskNext FAR_DATA;
extern AssetEntry D_8006232C[] FAR_DATA;                /* file entry 83 of AssetTable (entry 84 follows) */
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
    void *pics[300];             /* 0x24: packed 32x32 pictures by number (StorePictureSlot) */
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
    void *subPics[256];          /* 0x554: large pictures by number (StoreSubPictureSlot) */
    union {
        char text954[0x400];     /* 0x954 */
        struct {
            char pad954[0x200];
            char line[0x200];    /* 0xB54: formatting buffer of the info line */
        };
    };
    char text_D54[0x80];         /* 0xD54: name / text buffer */
    u8 picBuf[0x8000];           /* 0xDD4: unpacked picture data (UnpackData) */
    char *texts[400];            /* 0x8DD4: the text pointer table (LoadMessagesByIdKind) */
    void (**ovl4Table)(void);    /* 0x9414: the OVERLAY4 function table */
} BatCompState;
typedef char BatCompState_size_check[sizeof(BatCompState) == 0x9418 ? 1 : -1];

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
extern MessageRecord MessageRecords[] FAR_DATA;                /* 6 queued messages */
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
void SetDrawArea(void *p, Rect *r);
int GetTPage(int tp, int abr, int x, int y);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);

/* Functions of the overlay itself, used before their definition or by several files. */

#endif
