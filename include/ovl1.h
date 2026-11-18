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
extern s16 D_800966F0 FAR_DATA;
extern u16 D_80096ED0 FAR_DATA;
extern s32 ItemOrder[] FAR_DATA;
extern u16 ItemOrderTable[] FAR_DATA;
extern u16 ItemIconTable[] FAR_DATA;
extern u32 TextStrings[] FAR_DATA;
extern u32 GameStateU __asm__("GameState") FAR_DATA;
extern u16 PadButtons[];
extern u16 D_80082B8E FAR_DATA;
extern char *D_80071F78 FAR_DATA;
extern char *D_80071F7C FAR_DATA;
extern char *D_80071F80 FAR_DATA;
extern char *D_80071F84 FAR_DATA;
extern char *D_80071F8C FAR_DATA;

extern u16 PaletteBuffer[] FAR_DATA;       /* 256 entry palette buffer */
extern u16 PaletteCache[] FAR_DATA;       /* palette cache: 4 rows of 257 u16 (clut id, 256 colours) */
extern char FrontendSourceName[] FAR_DATA;      /* "source/overlay1/frontend.c"-like file name for asserts */
extern u8 PaletteCacheRows FAR_DATA;          /* rows used in PaletteCache */
extern u16 CarouselIndex FAR_DATA;
extern u16 D_800966F2 FAR_DATA;
extern u16 D_8008D044[] FAR_DATA;       /* 4 halfwords, an SVECTOR */

int StoreImage(Rect *rect, void *data);
void LoadAverageCol(u8 *a, u8 *b, int pa, int pb, u8 *out);
void LoadAverage12(s32 *a, s32 *b, int pa, int pb, s32 *out);
u8 FindPaletteInCache(u16 clut);
u8 GetPaletteCacheRow(u16 clut, u16 *pal);
void DrawMenuItem3D(int a0, u16 a1, int a2, int a3, int unused, u16 ang, u16 flag);

extern s16 CarouselPosition FAR_DATA;
extern s16 D_800966F6 FAR_DATA;
extern s32 CardReadResult0 FAR_DATA;
extern s32 CardReadResult1 FAR_DATA;
extern u16 D_80096700 FAR_DATA;
extern s32 CurrentScreen FAR_DATA;
extern u16 D_80096578 FAR_DATA;
extern s16 D_8009695C[2] FAR_DATA;
extern s32 PollFrameCounter FAR_DATA;         /* frame counter of the device polling */
extern u16 CardPresenceBits FAR_DATA;         /* bit 0 / 1: device in port 0 / 1 */
extern char *D_80071F64 FAR_DATA, *D_80071F68 FAR_DATA, *D_80071F6C FAR_DATA, *D_80071F70 FAR_DATA, *D_80071F74 FAR_DATA, *D_80071F88 FAR_DATA;
extern char *D_80071DE4 FAR_DATA, *D_80071DE8 FAR_DATA, *D_80071DEC FAR_DATA;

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
void PollCardPorts(int a);

/* Argument block of GeneratePlasmaTexture (a screen fill / blit request). */
typedef struct Ovl1Blit {
    s32 f00, f04, f08, f0C;
    u8 f10, col[3];
    u32 f14, f18;
    u16 x, y, f20;
} Ovl1Blit;
extern Ovl1Blit BackdropBlitRequest FAR_DATA;
extern u8 D_80096990[] FAR_DATA;        /* two POLY_FT4 at +0x28-8 ... see SetupFrontEndBackdrop: prims at BackdropPrimA and BackdropPrimB */
extern u16 D_800965C8 FAR_DATA, D_800965CA FAR_DATA, D_800965DC FAR_DATA, D_800965DE FAR_DATA;
extern u8 BackdropPaletteA[] FAR_DATA, BackdropPaletteB[] FAR_DATA;
extern char *PauseText FAR_DATA;

void SetupFrontEndBackdrop(void);
void UpdateChannels(void);
extern u16 DpadDirection FAR_DATA, D_80096ECC FAR_DATA, ScreenState FAR_DATA;
extern s32 MenuCursorState FAR_DATA, D_800974B8 FAR_DATA;
extern u8 SelectedEntry FAR_DATA;
extern u16 PadHeldState[];
typedef struct Ovl1Cursor {      /* one menu entry, 0x18 bytes each (built by BuildScreenMenu) */
    char *text;                  /* 0x00 */
    u8 len;                      /* 0x04: text length */
    u8 pad05;
    s16 f06;                     /* 0x06 */
    s16 f08, f0A;                /* 0x08, 0x0A: position */
    u8 pad0C[2];
    u16 angle;                   /* 0x0E */
    s16 f10, f12;                /* 0x10, 0x12 */
    u8 pad14[2];
    u16 f16;                     /* 0x16 */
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
extern s16 D_80096454 FAR_DATA;
extern u16 CurrentMenuEntry FAR_DATA;
PolyFT4 **DrawFlatSprite(PolyFT4 **out, int x, int y, const u8 *tex, const u8 *rgb, int depth);
void BuildScreenMenu(int screen);

/* Hooks the primitive into the ordering table slot `n` of the current table (PsyQ addPrim, no bounds check). */
#define OVL1_PRIM_LINK_AT(p, n)     do {         u32 *ot_ = (u32 *)CurrentOrderingTable + (n);         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)
extern Ovl1Cursor MenuCursors[] FAR_DATA;

void DisableStickAsDpad(void);
void InitPadPorts(const void *a);
void FreeLevelSfxBank(void);
void LoadAllTextureSlots(void);
void FreeDisplayBuffers(void);
extern u8 DeviceOpsAsset[] FAR_DATA;
extern u32 D_80062348 FAR_DATA;
extern s32 D_80096EEC FAR_DATA;
extern u8 GameFileHandlers[] FAR_DATA;
extern u16 D_80096EE8 FAR_DATA, FrontendModelGeneration FAR_DATA;
extern s32 FrontendBlockMark FAR_DATA;
void UpdateScreenDispatcher(void);
void UpdateFrontEnd(void);
int DisabledDebugHook(void);
void LoadFrontEndAsset(AssetEntry *entry, const u8 *subA, const u8 *subB);

void SelectPadLayout(u16 a);
extern u16 D_80069D80;
extern s8 PendingSelection;
void MainMenuScreen(void);
void SettingsScreen(void);
int CreateVramSlotTable(u32 size);
void SetFontWindow(int index, u8 *font, u16 a, u8 first);
void SetTextOption(u32 a);
u32 SetCurrentFontWindowIfAllowed(u32 a);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);
void EnableStickAsDpad(void);
extern u8 D_8008CEA4[] FAR_DATA, D_8008CEAC[] FAR_DATA, D_8008CEB4[] FAR_DATA, D_8008CEBC[] FAR_DATA, D_8008CEC4[] FAR_DATA, D_8008DF20[] FAR_DATA;
extern u8 D_80096614[] FAR_DATA, D_80096634[] FAR_DATA, D_80096674[] FAR_DATA, D_80096694[] FAR_DATA;
void InitFrontEnd(void);
void ResetItemOrder(void);
void OptionsScreen(void);
void CarouselInput(void);
void LeaveScreenOnBack(void);
void EnterCardScreenOnButton(void);
void EnterMemoryCardScreen(void);
void LoadFromCardScreen(void);
void EnterScreen(void);
void SaveToCardScreen(void);

/* Pad state words of the EXE (active low: a pressed button clears its bit) and the button masks of the controls. */
extern u16 D_80082C2A FAR_DATA, D_80082C2C FAR_DATA;
extern u16 D_80082C5A FAR_DATA, D_80082C5E FAR_DATA, D_80082C60 FAR_DATA, D_80082C64 FAR_DATA, D_80082C66 FAR_DATA;
extern u16 D_80082C68 FAR_DATA, D_80082C6A FAR_DATA, D_80082C6C FAR_DATA, D_80082C6E FAR_DATA;
extern u16 DebugCursorX FAR_DATA, DebugCursorY FAR_DATA, DebugCursorEnabled FAR_DATA, ScrollMinPosition FAR_DATA, ScrollStepAcceleration FAR_DATA, D_800966D2 FAR_DATA;
void UpdateDebugCursor(void);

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
extern char D_8008CF90[] FAR_DATA;
void DrawDebugCursor(void);

extern u16 D_80082B7C FAR_DATA, D_80082B7E FAR_DATA;
extern u8 WhiteRgb[] FAR_DATA;
extern char *PendingText FAR_DATA;
void AttachPendingText(void);
int SlideMenuEntryIn(int i);
void DrawScrollBarMarker(int pos);
void LeaveScreenOnBack(void);

extern u16 PadMaskDown FAR_DATA, PadMaskUp FAR_DATA;
void CarouselInput(void);

void DrawFrontEndBackdrop(void);
void EndFrontEndFrame(void);

extern char WrappedTextLines[] FAR_DATA;      /* 6 lines of 128 characters */
extern u16 PadMaskPrevious FAR_DATA, PadMaskNext FAR_DATA;
int WrapDeviceText(int a);
void ShutdownSoundSystem(void);
void UnloadFrontEndImages(void);
void OpenSubMenu(int a);
void MoveMenuSelection(int lo, int hi);

extern u32 D_80096940 FAR_DATA;
extern u32 SelectionColours[] FAR_DATA;
extern u16 D_800974B6 FAR_DATA;
int GetPlasmaNoise(u32 n, int base);
void DrawSelectionMarker(int x, int y, int z, int angle);
int AdjustValueWithButtons(u16 *value, int step, int max);

extern u16 D_80096ECE FAR_DATA, D_80096ED2 FAR_DATA;
void MainMenuScreen(void);
void EnterMemoryCardScreen(void);

extern u8 OverlayLoadArea[];
extern u16 CardPresentFlag0 FAR_DATA, CardPresentFlag1 FAR_DATA;
void LoadFromCardScreen(void);
void EnterScreen(void);
void SaveToCardScreen(void);

extern u8 D_80096EE5 FAR_DATA;
extern u16 OptionsChangedBits;
extern u16 D_80082B8C FAR_DATA;
extern u16 D_80096ED0 FAR_DATA;
void OptionsScreen(void);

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
void DrawLeaderLine(const u16 *e, int x1, int y2, int mode);
void DrawMenuShade(int unused0, int unused1, const Rect *box, int shadow);

extern u16 ScrollBarPosition FAR_DATA;
void UpdateScrollAnimation(void);

extern u16 CurrentMenuEntryText FAR_DATA;
extern u32 SavedStackPointer FAR_DATA;
u32 SetSp(u32 sp);
int FlyOutMenuEntry(int i);
void DrawMenuEntryText(void);
void UpdateMenuListScreens(int unused, int count, int flag);

extern s16 SpriteCorners[16] FAR_DATA;     /* four SVECTORs: the corners of the sprite quad */
extern u8 MenuRotationAngles[] FAR_DATA;        /* rotation angles (SVECTOR) of the menu models */
extern u8 HighlightColour[] FAR_DATA;
long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void DrawSprite3D(PolyFT4 **out, const s16 *pos, const void *rot, const u8 *tex, const u8 *rgb, int scale, u16 mode);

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
    const u8 *tex;               /* 0x00: texture rectangles, 16 bytes each */
    u8 pad04[0x18];
    const u8 *colour;            /* 0x1C: base colour (r, g, b) or 0 */
    u8 pad20[8];
    const u16 *xy;               /* 0x28: vertex x / y pairs */
    const u16 *z;                /* 0x2C: vertex z */
    const Ovl1Face *faces;       /* 0x30 */
    u8 pad34[0x14];
    u32 flags;                   /* 0x48: bit 0 = brighten, bit 1 = darken */
} Ovl1Model;
extern s32 D_8009638C FAR_DATA, D_80096390 FAR_DATA, D_80096394 FAR_DATA, D_80096398 FAR_DATA, D_8009639C FAR_DATA, D_800963A0 FAR_DATA;
extern s32 D_800963A4 FAR_DATA, D_800963A8 FAR_DATA, D_800963AC FAR_DATA, D_800963B0 FAR_DATA, SetPlayerH56Plus100 FAR_DATA, D_800963B8 FAR_DATA;
extern s16 D_80096ED8 FAR_DATA, D_80096EDA FAR_DATA, D_80096EDC FAR_DATA;
long RotTransSV(Ovl1SVec *v0, Ovl1SVec *v1, s32 *flag);
long RotNclip4(Ovl1SVec *v0, Ovl1SVec *v1, Ovl1SVec *v2, Ovl1SVec *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *otz, s32 *flag);
long RotNclip3(Ovl1SVec *v0, Ovl1SVec *v1, Ovl1SVec *v2, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *p, s32 *otz, s32 *flag);
void OuterProduct0(Vec3 *v0, Vec3 *v1, Vec3 *v2);
void VectorNormal(Vec3 *v0, Vec3 *v1);
void DrawModelFaces(Ovl1Model *r);
void SetChannelVolumeScale(u16 volume);
u8 GetColourScale(void);
void SetColourScale(u8 v);
extern char *D_80071E8C FAR_DATA, *D_80071E88 FAR_DATA, *D_80071E94 FAR_DATA, *D_80096570 FAR_DATA;
extern u8 D_800968D4[] FAR_DATA;
void ReuploadTexturePalettes(int set);
void SettingsScreen(void);
int CreateVramSlotTable(u32 size);
void SetFontWindow(int index, u8 *font, u16 a, u8 first);
void SetTextOption(u32 a);
u32 SetCurrentFontWindowIfAllowed(u32 a);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);
void EnableStickAsDpad(void);
extern u8 D_8008CEA4[] FAR_DATA, D_8008CEAC[] FAR_DATA, D_8008CEB4[] FAR_DATA, D_8008CEBC[] FAR_DATA, D_8008CEC4[] FAR_DATA, D_8008DF20[] FAR_DATA;
extern u8 D_80096614[] FAR_DATA, D_80096634[] FAR_DATA, D_80096674[] FAR_DATA, D_80096694[] FAR_DATA;
void InitFrontEnd(void);
void ResetItemOrder(void);
typedef struct Ovl1Slot16 {      /* 16 byte record of OptionBoxRecords: an option's box and the model vertex of its pointer line */
    u16 x0, y0, x1, y1;
    s16 vtx;                     /* 0x08: vertex of the model the leader line starts from */
    u16 pad0A;
    s32 mode;                    /* 0x0C: 0 = centred, 1 = at the point, 2 = right aligned (mode of DrawLeaderLine) */
} Ovl1Slot16;
extern Ovl1Slot16 OptionBoxRecords[] FAR_DATA;
extern u16 MenuTextIdRows[] FAR_DATA;       /* rows of 16 text ids: by direction / selection */
extern u16 D_80024880[] FAR_DATA;       /* rows of 16 option numbers: which options each selection can reach */
extern u16 PlayerJumpStart[] FAR_DATA;
extern char D_8008CF9C[] FAR_DATA;
extern char *D_80071F60 FAR_DATA, *D_80071F18 FAR_DATA, *D_80071F5C FAR_DATA;
void SetGeomOffset(int x, int y);
long RotTransPers(Ovl1SVec *v0, s32 *sxy, s32 *p, s32 *flag);
void DrawOptionsScreen(int draw, int progress);
extern s16 D_800974B4 FAR_DATA;
extern u8 LetterWidths[] FAR_DATA;        /* width of each letter model */
extern u8 D_800966DC[] FAR_DATA, D_800966E0[] FAR_DATA, D_800966E4[] FAR_DATA;
extern u8 D_800966E8 FAR_DATA, D_800966E9 FAR_DATA, D_800966EA FAR_DATA, D_800966EC FAR_DATA, D_800966ED FAR_DATA, D_800966EE FAR_DATA;
extern u16 D_80069F0C;
void ApplyMatrixSV(void *m, void *in, void *out);
typedef struct Ovl1Obj {         /* a 3D object as DrawModelObject expects it */
    s32 pos[3];                  /* 0x00 */
    s32 pad0C;
    s16 rot[3];                  /* 0x10 */
    u8 pad16[0x1E];
    void *model;                 /* 0x34 */
} Ovl1Obj;
void DrawMenuEntryText(void);
extern s32 WobblePhaseA FAR_DATA, WobblePhaseB FAR_DATA;
extern u8 D_800963BC[] FAR_DATA, D_800963C4[] FAR_DATA, D_800963D4[] FAR_DATA, D_800963E8[] FAR_DATA, D_800963F0[] FAR_DATA, D_800963F8[] FAR_DATA;
extern u32 D_80096418 FAR_DATA;
extern u16 OptionsList FAR_DATA, D_80069D88;
extern s32 EnabledItemCount FAR_DATA;         /* number of entries of ItemOrder */
extern u16 D_800966B4[2] FAR_DATA, D_800966B8[2] FAR_DATA;     /* two orbit angles each (D_800966B6 / BA have no symbol of their own) */
extern u8 D_80096468[] FAR_DATA, D_800966BC[] FAR_DATA, BackdropPrimA[] FAR_DATA, BackdropPrimB[] FAR_DATA;
extern char D_8008CF0C[] FAR_DATA;
void RotatePalette(u8 *obj, int n);
void DrawModelObject(u8 *obj, u16 bright, u16 dark, const u8 *colour);
extern char D_8008D618[] FAR_DATA;
void PlayMovieAtTop(void *movie, int timeout);
int AllocVramRegionMode3(void *entry, int w, int h);
extern u16 AnimatedPalette[] FAR_DATA;       /* 256 colour palette being animated */
extern u16 D_800A80DA FAR_DATA, D_800A80DC FAR_DATA;
extern char D_8008D640[] FAR_DATA;
typedef struct Ovl1Grad {        /* request of BuildGradientPalette: a looping colour gradient to a palette */
    s32 n;                       /* 0x00: number of key colours (a power of two) */
    const u8 *keys;              /* 0x04: n key colours, 4 bytes each (r, g, b, unused) */
    u16 *dst;                    /* 0x08: copy of the palette (NULL = none) */
    u16 x, y;                    /* 0x0C, 0x0E: CLUT position in VRAM */
    u16 flag;                    /* 0x10: set bit 15 (semi transparent) on every colour */
} Ovl1Grad;
extern u16 D_800A82F0 FAR_DATA, D_800A82F2 FAR_DATA;
void BuildGradientPalette(Ovl1Grad *g);
void GeneratePlasmaTexture(Ovl1Blit *b);
int StepPaletteAnimation(u16 *obj);
void RotatePalette(u8 *obj, int n);
int LoadClut(const u16 *clut, int x, int y);
void SetupPlasmaEffect(u16 a, u16 b);
void SetPlasmaColourOffset(u16 a);
void ClearPlasmaMap(void);
extern u8 ViewMatrix[] FAR_DATA;        /* a MATRIX of the EXE (camera / view) multiplied into the logo matrix */
int SubdividePolyC(void *prim, u32 ot, int flag);
void SetPolyFT4(void *prim);
void DrawLogoSprite(PolyFT4 **out, const void *rot, const u8 *rgb, const u8 *tex, int scale, int z);
int SpinningLogoState(void *slot);
void RunLogoScene(void);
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
extern u8 D_8009691C[] FAR_DATA, D_8008D630[] FAR_DATA, D_8008D638[] FAR_DATA;
void *AllocSlotList(void);
void FreeSlotList(void *list);
extern u8 PlasmaEdgeColours[4] FAR_DATA;       /* plasma: edge midpoint colours: top, right, bottom, left */
extern u8 D_800A80E4 FAR_DATA, PlasmaCornerA FAR_DATA, PlasmaCornerB FAR_DATA, PlasmaMidValue FAR_DATA;
extern s32 D_800A80E8 FAR_DATA;
extern u16 D_80096944 FAR_DATA;
u8 ReadPlasmaByte(u16 x, u16 y);
void WritePlasmaByte(u16 x, u16 y, u8 v);
int AverageColourBytes(u8 a, u8 b);
int ManhattanDistance(int x0, int y0, int x1, int y1);
void SubdividePlasma(int x0, int y0, int x1, int y1);
void SetTextArea(int x, int y, int w, int h);

void DrawCentredText(int x, char *s);
void BuildScreenMenu(int a);
s16 MovieAbortCallback(void);
void FreeAllPooledSlots(void);
void PlaySoundFlat(u32 a);
#endif
