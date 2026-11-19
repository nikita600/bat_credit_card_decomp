#ifndef OVL1_H
#define OVL1_H
/* Data of OVERLAY1 (front end); all of it lies outside the gp window. */
#include "game.h"

extern u32 FrontendHeapMark FAR_DATA;
extern u16 FrontEndSoundTable[] FAR_DATA;
extern u8 FrontEndImage0[] FAR_DATA;
extern u8 FrontEndImage1[] FAR_DATA;
extern u8 FrontEndImage2[] FAR_DATA;
extern u8 FrontEndImage3[] FAR_DATA;
extern u32 PlasmaRandomState FAR_DATA;         /* random number state */
extern u16 PlasmaEnabled FAR_DATA;
extern u16 PlasmaColourOffset FAR_DATA;
extern u16 PlasmaRoughness FAR_DATA;
extern u8 PlasmaMap[] FAR_DATA;        /* 256 rows of 257 bytes (a 256 x 256 map with one spare byte per row) */

extern s32 CarouselDirection FAR_DATA;
extern s16 CarouselYOffset FAR_DATA;
extern u16 OrbitSpritesShown FAR_DATA;
extern s32 ItemOrder[] FAR_DATA;
extern u16 ItemOrderTable[] FAR_DATA;
extern u16 ItemIconTable[] FAR_DATA;
extern u32 TextStrings[] FAR_DATA;
extern u32 GameStateU __asm__("GameState") FAR_DATA;
extern u16 PadButtons[];
extern char *CardResultOtherFormat FAR_DATA;
extern char *CardResult1Format FAR_DATA;
extern char *CardResult0Format FAR_DATA;
extern char *CardAbsentFormat FAR_DATA;
extern char *CardFlaggedFormat FAR_DATA;

extern u16 PaletteBuffer[] FAR_DATA;       /* 256 entry palette buffer */
extern u16 PaletteCache[] FAR_DATA;       /* palette cache: 4 rows of 257 u16 (clut id, 256 colours) */
extern char FrontendSourceName[] FAR_DATA;      /* "source/overlay1/frontend.c"-like file name for asserts */
extern u8 PaletteCacheRows FAR_DATA;          /* rows used in PaletteCache */
extern u16 CarouselIndex FAR_DATA;
extern u16 CarouselSpinAngle FAR_DATA;
extern u16 CarouselRotation[] FAR_DATA;       /* 4 halfwords, an SVECTOR */

int StoreImage(Rect *rect, void *data);
void LoadAverageCol(u8 *a, u8 *b, int pa, int pb, u8 *out);
void LoadAverage12(s32 *a, s32 *b, int pa, int pb, s32 *out);

extern s16 CarouselPosition FAR_DATA;
extern s16 CarouselSlidePos FAR_DATA;
extern s32 CardReadResult0 FAR_DATA;
extern s32 CardReadResult1 FAR_DATA;
extern u16 CardStatusInitPending FAR_DATA;
extern s32 CurrentScreen FAR_DATA;
extern u16 IdleTimer FAR_DATA;
extern s16 CardSlotCooldown[2] FAR_DATA;
extern s32 PollFrameCounter FAR_DATA;         /* frame counter of the device polling */
extern u16 CardPresenceBits FAR_DATA;         /* bit 0 / 1: device in port 0 / 1 */
extern char *CardMessageLine1 FAR_DATA, *CardMessageLine2 FAR_DATA, *CardMessageLine3 FAR_DATA, *CardMessageLine4 FAR_DATA, *CardMessageLine5 FAR_DATA, *CardPromptText FAR_DATA;
extern char *CardSlot1StatusText FAR_DATA, *CardSlot2StatusText FAR_DATA, *CardSlotLabelFormat FAR_DATA;

typedef void (*DevCloseFn)(void);
typedef int (*DevPortFn)(int a, int b);
typedef int (*DevIoFn)(int port, void *buf);
typedef int (*DevCheckFn)(int port);
typedef int (*DevInfoFn)(int a, char *out);
typedef char *(*DevTextFn)(int id);
typedef int (*DevStatusFn)(int port);
typedef int (*DevReadFn)(int port, u32 arg);
typedef struct DevOps {          /* function table of the memory card / controller device DeviceOps points to */
    DevCloseFn init;             /* 0x00 */
    DevCloseFn close;            /* 0x04 */
    DevTextFn getText;           /* 0x08 */
    u8 pad0C[4];
    DevIoFn io;                  /* 0x10 */
    DevPortFn find;              /* 0x14 */
    u8 pad18[4];
    DevStatusFn status;          /* 0x1C */
    u8 pad20[4];
    DevCheckFn check;            /* 0x24 */
    DevInfoFn info;              /* 0x28 */
    u8 pad2C[8];
    DevReadFn read;              /* 0x34 */
} DevOps;
extern DevOps *DeviceOps FAR_DATA;

s16 GetAngleDifference(int a, int b);

/* Argument block of GeneratePlasmaTexture (a screen fill / blit request). */
typedef struct Ovl1Blit {
    s32 x0, y0, x1, y1;
    u8 colTL, col[3];
    u32 noiseScale, seed;
    u16 x, y, unused20;
} Ovl1Blit;
extern Ovl1Blit BackdropBlitRequest FAR_DATA;
extern u8 BackdropPrimPair[] FAR_DATA;        /* two POLY_FT4 at +0x28-8 ... see SetupFrontEndBackdrop: prims at BackdropPrimA and BackdropPrimB */
extern u16 FrontEndImage2W FAR_DATA, FrontEndImage2H FAR_DATA, FrontEndImage3W FAR_DATA, FrontEndImage3H FAR_DATA;
extern char *PauseText FAR_DATA;

void UpdateChannels(void);
extern u16 DpadDirection FAR_DATA, BackdropActive FAR_DATA, ScreenState FAR_DATA;
extern s32 MenuCursorState FAR_DATA, PendingScreenMenu FAR_DATA;
extern u8 SelectedEntry FAR_DATA;
extern u16 PadHeldState[];
typedef struct Ovl1Cursor {      /* one menu entry, 0x18 bytes each (built by BuildScreenMenu) */
    char *text;                  /* 0x00 */
    u8 len;                      /* 0x04: text length */
    u8 pad05;
    s16 slideX;                     /* 0x06 */
    s16 posX, depth;                /* 0x08, 0x0A: position */
    u8 pad0C[2];
    u16 angle;                   /* 0x0E */
    s16 rotY, rotZ;                /* 0x10, 0x12 */
    u8 pad14[2];
    u16 modelIdx;                     /* 0x16 */
} Ovl1Cursor;
typedef struct Ovl1Screen {      /* screen table entry, 0x10 bytes (ScreenTable, 5 entries) */
    u16 id, pad02;
    const u16 *items;            /* 0x04: text ids, bit 15 = special text */
    u16 count;                   /* 0x08 */
    u16 spacing;                 /* 0x0A */
    u16 xbase;                   /* 0x0C */
    u16 pad0E;
} Ovl1Screen;
extern Ovl1Screen ScreenTable[5] FAR_DATA;
extern u8 LanguageTextBuffer[] FAR_DATA;
extern s16 OrbitSpriteDepth FAR_DATA;
extern u16 CurrentMenuEntry FAR_DATA;

/* Hooks the primitive into the ordering table slot `n` of the current table (PsyQ addPrim, no bounds check). */
#define OVL1_PRIM_LINK_AT(p, n)     do {         u32 *ot_ = (u32 *)CurrentOrderingTable + (n);         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)
extern Ovl1Cursor MenuCursors[] FAR_DATA;

void DisableStickAsDpad(void);
void InitPadPorts(const void *a);
void FreeLevelSfxBank(void);
void LoadAllTextureSlots(void);
void FreeDisplayBuffers(void);
extern u8 DeviceOpsAsset[] FAR_DATA;
extern u32 DeviceOpsOpen FAR_DATA;
extern s32 MenuTextY FAR_DATA;
extern u8 GameFileHandlers[] FAR_DATA;
extern u16 FrontEndMessageGen FAR_DATA, FrontendModelGeneration FAR_DATA;
extern s32 FrontendBlockMark FAR_DATA;

void SelectPadLayout(u16 a);
extern u16 StartScreenToggleCounter;
extern s8 PendingSelection;
int CreateVramSlotTable(u32 size);
void SetFontWindow(int index, u8 *font, u16 a, u8 first);
void SetTextOption(u32 a);
u32 SetCurrentFontWindowIfAllowed(u32 a);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);
void EnableStickAsDpad(void);
extern u8 FrontEndSfxTag[] FAR_DATA, FrontEndAscbName[] FAR_DATA, FrontEndAsctName[] FAR_DATA, TexturePageChunkName[] FAR_DATA, ModelChunkName[] FAR_DATA, PadInitTable[] FAR_DATA;
extern u8 TexSetRecords7[] FAR_DATA, TexSetRecords8[] FAR_DATA, TexSetRecords6[] FAR_DATA, TexSetRecords1[] FAR_DATA;
void InitFrontEnd(void);

/* Pad state words of the EXE (active low: a pressed button clears its bit) and the button masks of the controls. */
extern u16 DebugCursorX FAR_DATA, DebugCursorY FAR_DATA, DebugCursorEnabled FAR_DATA, ScrollMinPosition FAR_DATA, ScrollStepAcceleration FAR_DATA, ScrollBlinkCounter FAR_DATA;

/* PsyQ LINE_G3: gouraud shaded line strip of three points (0x20 bytes). */
typedef struct LineG3 {
    u8 tagPad[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
    u32 pad;
} LineG3;
void SetLineG3(void *prim);
extern char ScrollDebugFormat[] FAR_DATA;

extern u8 WhiteRgb[] FAR_DATA;
extern char *PendingText FAR_DATA;


extern char WrappedTextLines[] FAR_DATA;      /* 6 lines of 128 characters */
void ShutdownSoundSystem(void);

extern u32 PlasmaNoiseScale FAR_DATA;
extern u32 SelectionColours[] FAR_DATA;
extern u16 OptionSliderValue FAR_DATA;

extern u16 BackdropVisible FAR_DATA, OrbitSpritesHidden FAR_DATA;

extern u8 OverlayLoadArea[];
extern u16 CardPresentFlag0 FAR_DATA, CardPresentFlag1 FAR_DATA;

extern u8 PrevEntryIndex FAR_DATA;
extern u16 OptionsChangedBits;
extern u16 OrbitSpritesShown FAR_DATA;

/* PsyQ TILE (flat rectangle, 0x10 bytes) and DR_MODE (draw mode change, 0xC bytes). */
typedef struct Ovl1Tile {
    u8 tagPad[3];
    u8 len;
    u8 r, g, b, code;
    s16 x, y, w, h;
} Ovl1Tile;
int GetTPage(int tp, int abr, int x, int y);
void SetTile(void *prim);
void SetDrawMode(void *prim, int dfe, int dtd, int tpage, void *tw);

extern u16 ScrollBarPosition FAR_DATA;

extern u16 CurrentMenuEntryText FAR_DATA;
extern u32 SavedStackPointer FAR_DATA;
u32 SetSp(u32 sp);

extern s16 SpriteCorners[16] FAR_DATA;     /* four SVECTORs: the corners of the sprite quad */
extern u8 MenuRotationAngles[] FAR_DATA;        /* rotation angles (SVECTOR) of the menu models */
extern u8 HighlightColour[] FAR_DATA;
long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);

extern char *CreditsLines[] FAR_DATA;      /* 0x6B credits lines */
void DrawCredits(void);
/* PsyQ SVECTOR / POLY_FT3 and the data of DrawModelFaces. */
typedef struct Ovl1SVec { s16 x, y, z, pad; } Ovl1SVec;
typedef struct Ovl1PolyFT3 {
    u8 tagPad[3];
    u8 len;
    u8 r, g, b, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1E;
} Ovl1PolyFT3;
typedef struct Ovl1Face {        /* one 12 byte face of a model */
    u16 idx[4];                  /* 0x00: vertex numbers */
    u16 tex;                     /* 0x08: texture rectangle number (low 13 bits) */
    u8 flagA;                    /* 0x0A: bit 7 = last face */
    u8 flagB;                    /* 0x0B: bit 0 = triangle, else quad */
} Ovl1Face;
typedef struct Ovl1Model {       /* draw request of DrawModelFaces, built by DrawModelObject */
    const TexRect *tex;          /* 0x00: texture rectangles, 16 bytes each */
    u8 pad04[0x18];
    const u8 *colour;            /* 0x1C: base colour (r, g, b) or 0 */
    u8 pad20[8];
    const u16 *xy;               /* 0x28: vertex x / y pairs */
    const u16 *z;                /* 0x2C: vertex z */
    const Ovl1Face *faces;       /* 0x30 */
    u8 pad34[0x14];
    u32 flags;                   /* 0x48: bit 0 = brighten, bit 1 = darken */
} Ovl1Model;
extern s32 LightBaseR FAR_DATA, LightBaseG FAR_DATA, LightBaseB FAR_DATA, LightSquareR FAR_DATA, LightSquareG FAR_DATA, LightSquareB FAR_DATA;
extern s32 LightQuarticR FAR_DATA, LightQuarticG FAR_DATA, LightQuarticB FAR_DATA, LightBoostR FAR_DATA, SetPlayerH56Plus100 FAR_DATA, LightBoostB FAR_DATA;
extern s16 LightPointX FAR_DATA, LightPointY FAR_DATA, LightPointZ FAR_DATA;
long RotTransSV(Ovl1SVec *v0, Ovl1SVec *v1, s32 *flag);
long RotNclip4(Ovl1SVec *v0, Ovl1SVec *v1, Ovl1SVec *v2, Ovl1SVec *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *otz, s32 *flag);
long RotNclip3(Ovl1SVec *v0, Ovl1SVec *v1, Ovl1SVec *v2, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *p, s32 *otz, s32 *flag);
void OuterProduct0(Vec3 *v0, Vec3 *v1, Vec3 *v2);
void VectorNormal(Vec3 *v0, Vec3 *v1);
void SetChannelVolumeScale(u16 volume);
u8 GetColourScale(void);
void SetColourScale(u8 v);
extern char *OptionEntry1Text FAR_DATA, *OptionEntry0Text FAR_DATA, *OptionEntry3Text FAR_DATA, *OptionConfirmText FAR_DATA;
extern u8 TopMovieDesc[] FAR_DATA;
int CreateVramSlotTable(u32 size);
void SetFontWindow(int index, u8 *font, u16 a, u8 first);
void SetTextOption(u32 a);
u32 SetCurrentFontWindowIfAllowed(u32 a);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);
void EnableStickAsDpad(void);
extern u8 FrontEndSfxTag[] FAR_DATA, FrontEndAscbName[] FAR_DATA, FrontEndAsctName[] FAR_DATA, TexturePageChunkName[] FAR_DATA, ModelChunkName[] FAR_DATA, PadInitTable[] FAR_DATA;
extern u8 TexSetRecords7[] FAR_DATA, TexSetRecords8[] FAR_DATA, TexSetRecords6[] FAR_DATA, TexSetRecords1[] FAR_DATA;
void InitFrontEnd(void);
typedef struct Ovl1Slot16 {      /* 16 byte record of OptionBoxRecords: an option's box and the model vertex of its pointer line */
    u16 x0, y0, x1, y1;
    s16 vtx;                     /* 0x08: vertex of the model the leader line starts from */
    u16 pad0A;
    s32 mode;                    /* 0x0C: 0 = centred, 1 = at the point, 2 = right aligned (mode of DrawLeaderLine) */
} Ovl1Slot16;
extern Ovl1Slot16 OptionBoxRecords[] FAR_DATA;
extern u16 MenuTextIdRows[] FAR_DATA;       /* rows of 16 text ids: by direction / selection */
extern u16 ButtonLayoutTable[] FAR_DATA;       /* rows of 16 option numbers: which options each selection can reach */
extern u16 PlayerJumpStart[] FAR_DATA;
extern char OptionsPageTitleFormat[] FAR_DATA;
extern char *OptionsPageTitleText FAR_DATA, *OptionsItemText FAR_DATA, *OptionsHintText FAR_DATA;
void SetGeomOffset(int x, int y);
long RotTransPers(Ovl1SVec *v0, s32 *sxy, s32 *p, s32 *flag);
extern s16 OptionSliderMax FAR_DATA;
extern u8 LetterWidths[] FAR_DATA;        /* width of each letter model */
extern u8 CursorBlinkColourA[] FAR_DATA, CursorBlinkColourB[] FAR_DATA, CursorColour[] FAR_DATA;
extern u8 MenuTextColourR FAR_DATA, MenuTextColourG FAR_DATA, MenuTextColourB FAR_DATA, MenuSelTextColourR FAR_DATA, MenuSelTextColourG FAR_DATA, MenuSelTextColourB FAR_DATA;
extern u16 FontWindowSwitchEnabled;
void ApplyMatrixSV(void *m, void *in, void *out);
typedef struct Ovl1Obj {         /* a 3D object as DrawModelObject expects it */
    s32 pos[3];                  /* 0x00 */
    s32 pad0C;
    s16 rot[3];                  /* 0x10 */
    u8 pad16[0x1E];
    struct ModelEntry *model;    /* 0x34 */
} Ovl1Obj;
extern s32 WobblePhaseA FAR_DATA, WobblePhaseB FAR_DATA;
extern u8 MenuList3EntriesA[] FAR_DATA, OptionsListDefault[] FAR_DATA, OptionsListAlt[] FAR_DATA, MenuList4Entries[] FAR_DATA, MenuList3EntriesB[] FAR_DATA, MenuList6Entries[] FAR_DATA;
extern u32 CurrentMenuListTable FAR_DATA;
extern u16 OptionsList FAR_DATA, OptionsMenuBuilt;
extern s32 EnabledItemCount FAR_DATA;         /* number of entries of ItemOrder */
extern u16 OrbitAnglesA[2] FAR_DATA, OrbitAnglesB[2] FAR_DATA;     /* two orbit angles each (the words at 0x800966B6 / BA have no symbol of their own) */
extern u8 OrbitSpriteDataA[] FAR_DATA, OrbitSpriteDataB[] FAR_DATA, BackdropPrimA[] FAR_DATA, BackdropPrimB[] FAR_DATA;
extern char CopyrightText[] FAR_DATA;
extern char LogosSourceName[] FAR_DATA;
int AllocVramRegionMode3(void *entry, int w, int h);
extern u16 AnimatedPalette[] FAR_DATA;       /* 256 colour palette being animated */
extern u16 AnimatedPaletteX FAR_DATA, AnimatedPaletteY FAR_DATA;
extern char Plasma2SourceName[] FAR_DATA;
typedef struct Ovl1Grad {        /* request of BuildGradientPalette: a looping colour gradient to a palette */
    s32 n;                       /* 0x00: number of key colours (a power of two) */
    const u8 *keys;              /* 0x04: n key colours, 4 bytes each (r, g, b, unused) */
    u16 *dst;                    /* 0x08: copy of the palette (NULL = none) */
    u16 x, y;                    /* 0x0C, 0x0E: CLUT position in VRAM */
    u16 flag;                    /* 0x10: set bit 15 (semi transparent) on every colour */
} Ovl1Grad;
extern Ovl1Grad BackdropPaletteA[] FAR_DATA, BackdropPaletteB[] FAR_DATA;
/* Object of StepPaletteAnimation: a colour list fed into the animated palette. */
typedef struct Ovl1PalStep {
    const u16 *src;              /* 0x00: the colours */
    u16 step;                    /* 0x04: entries per step */
    u16 pos;                     /* 0x06: position in the list, 0x100 and more = finished */
} Ovl1PalStep;
extern u16 PlasmaRoughnessLast FAR_DATA, PlasmaRoughnessSource FAR_DATA;
int LoadClut(const u16 *clut, int x, int y);
extern u8 ViewMatrix[] FAR_DATA;        /* a MATRIX of the EXE (camera / view) multiplied into the logo matrix */
int SubdividePolyC(void *prim, u32 ot, int flag);
void SetPolyFT4(void *prim);
typedef struct Ovl1Spin {        /* data block of a spinning logo object (FileSlot::request) */
    u8 pad00[0x10];
    u16 rot[3];                  /* 0x10: rotation angles */
    u8 pad16[0x26];
    s32 pos;                     /* 0x3C: distance (0x1000 - pos is the depth) */
    s32 bright;                  /* 0x40: brightness / ramp counter */
    s32 spin;                    /* 0x44: spin speed */
    s32 wobble;                  /* 0x48 */
    u8 *tex;                     /* 0x4C: texture record */
} Ovl1Spin;
typedef struct Ovl1List { u32 a, b, c; s32 count; } Ovl1List;
extern u8 LogoTextureRecords[] FAR_DATA, LogoBChunkName[] FAR_DATA, LogoGChunkName[] FAR_DATA;
void *AllocSlotList(void);
void FreeSlotList(void *list);
extern u8 PlasmaEdgeColours[4] FAR_DATA;       /* plasma: edge midpoint colours: top, right, bottom, left */
extern u8 PlasmaMidAverage FAR_DATA, PlasmaCornerA FAR_DATA, PlasmaCornerB FAR_DATA, PlasmaMidValue FAR_DATA;
extern s32 PlasmaLastSize FAR_DATA;
extern u16 PlasmaAverageEnabled FAR_DATA;
void SetTextArea(int x, int y, int w, int h);

void DrawCentredText(int x, char *s);
void FreeAllPooledSlots(void);
void PlaySoundFlat(u32 a);
#endif
