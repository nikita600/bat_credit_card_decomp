#ifndef OVL1_H
#define OVL1_H
/* Data of OVERLAY1 (front end); all of it lies outside the gp window. */
#include "game.h"

#define CardPresentFlag0 (MenuCursors[0].modelIdx)
#define CardPresentFlag1 (MenuCursors[1].modelIdx)
#define CurrentMenuListTable (ScreenTable[1].items)
#define OptionsList (ScreenTable[1].count)

/* Hooks the primitive into the ordering table slot `n` of the current table (PsyQ addPrim, no bounds check). */
#define OVL1_PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = CurrentOrderingTable + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | OtAddress(p); \
    } while (0)


/* Argument block of GeneratePlasmaTexture (a screen fill / blit request). */
typedef struct Ovl1Blit {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    u8 colTL;
    u8 col[3];
    u32 noiseScale;
    u32 seed;
    u16 x;
    u16 y;
    u16 unused20;
} Ovl1Blit;

/* One menu entry built by BuildScreenMenu. */
typedef struct Ovl1Cursor {
    const char *text;
    u8 len;
    s16 slideX;
    s16 posX;
    s16 depth;
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad0C[2];
#endif
    u16 angle;
    s16 rotY;
    s16 rotZ;
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad14[2];
#endif
    u16 modelIdx;
} Ovl1Cursor;
ORIG_OFFSET(Ovl1Cursor, modelIdx, 0x16);

typedef struct Ovl1Screen {
    u16 id;
    const u16 *items;            /* Text IDs with bit 15 set for special text. */
    u16 count;
    u16 spacing;
    u16 xbase;
} Ovl1Screen;

/* PsyQ LINE_G3: gouraud shaded line strip of three points (0x20 bytes). */
typedef struct LineG3 {
    u8 tagPad[3];
    u8 len;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    u8 r1;
    u8 g1;
    u8 b1;
    u8 pad1;
    s16 x1;
    s16 y1;
    u8 r2;
    u8 g2;
    u8 b2;
    u8 pad2;
    s16 x2;
    s16 y2;
    u32 pad;
} LineG3;

/* PsyQ TILE (flat rectangle, 0x10 bytes) and DR_MODE (draw mode change, 0xC bytes). */
typedef struct Ovl1Tile {
    u8 tagPad[3];
    u8 len;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Ovl1Tile;

/* PsyQ SVECTOR / POLY_FT3 and the data of DrawModelFaces. */
typedef struct Ovl1PolyFT3 {
    u8 tagPad[3];
    u8 len;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    s16 x0;
    s16 y0;
    u8 u0;
    u8 v0;
    u16 clut;
    s16 x1;
    s16 y1;
    u8 u1;
    u8 v1;
    u16 tpage;
    s16 x2;
    s16 y2;
    u8 u2;
    u8 v2;
    u16 pad1E;
} Ovl1PolyFT3;

typedef struct Ovl1Face {        /* one 12 byte face of a model */
    u16 idx[4];                  /* 0x00: vertex numbers */
    u16 tex;                     /* 0x08: texture rectangle number (low 13 bits) */
    u8 flagA;                    /* 0x0A: bit 7 = last face */
    u8 flagB;                    /* 0x0B: bit 0 = triangle, else quad */
} Ovl1Face;

/* Draw request for a front-end model. */
typedef struct Ovl1Model {
    const TexRect *tex;
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad04[0x18];
#endif
    const u8 *colour;
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad20[8];
#endif
    const u16 *xy;
    const u16 *z;
    const Ovl1Face *faces;
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad34[0x14];
#endif
    u32 flags;                   /* Bit 0 brightens and bit 1 darkens. */
} Ovl1Model;
ORIG_SIZE(Ovl1Model, 0x4C);

typedef struct Ovl1Slot16 {      /* 16 byte record of OptionBoxRecords: an option's box and the model vertex of its pointer line */
    u16 x0;
    u16 y0;
    u16 x1;
    u16 y1;
    s16 vtx;                     /* 0x08: vertex of the model the leader line starts from */
    u16 pad0A;
    s32 mode;                    /* 0x0C: 0 = centred, 1 = at the point, 2 = right aligned (mode of DrawLeaderLine) */
} Ovl1Slot16;

typedef struct Ovl1Obj {
    s32 pos[3];
#ifdef BAT_ORIGINAL_LAYOUT
    s32 pad0C;
#endif
    s16 rot[3];
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad16[0x1E];
#endif
    const ModelEntry *model;
} Ovl1Obj;
ORIG_SIZE(Ovl1Obj, 0x38);

typedef struct Ovl1Grad {        /* request of BuildGradientPalette: a looping colour gradient to a palette */
    s32 n;                       /* 0x00: number of key colours (a power of two) */
    const u8 *keys;              /* 0x04: n key colours, 4 bytes each (r, g, b, unused) */
    u16 *dst;                    /* 0x08: copy of the palette (NULL = none) */
    /* 0x0C, 0x0E: CLUT position in VRAM */
    u16 x;
    u16 y;
    u16 flag;                    /* 0x10: set bit 15 (semi transparent) on every colour */
} Ovl1Grad;

/* Object of StepPaletteAnimation: a colour list fed into the animated palette. */
typedef struct Ovl1PalStep {
    const u16 *src;              /* 0x00: the colours */
    u16 step;                    /* 0x04: entries per step */
    u16 pos;                     /* 0x06: position in the list, 0x100 and more = finished */
} Ovl1PalStep;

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

GVAR_FAR(u32, FrontendHeapMark);
GVAR_FAR(u16, FrontEndSoundTable, []);
GVAR_FAR(u8, FrontEndImage0, []);
GVAR_FAR(u8, FrontEndImage1, []);
GVAR_FAR(u8, FrontEndImage2, []);
GVAR_FAR(u8, FrontEndImage3, []);
GVAR_FAR(u32, PlasmaRandomState);         /* random number state */
GVAR_FAR(u16, PlasmaEnabled);
GVAR_FAR(u16, PlasmaColourOffset);
GVAR_FAR(u16, PlasmaRoughness);
GVAR_FAR(u8, PlasmaMap, []);        /* 256 rows of 257 bytes (a 256 x 256 map with one spare byte per row) */

GVAR_FAR(s32, CarouselDirection);
GVAR_FAR(s16, CarouselYOffset);
GVAR_FAR(u16, OrbitSpritesShown);
GVAR_FAR(s32, ItemOrder, []);
GVAR_FAR(u16, ItemOrderTable, []);
GVAR_FAR(u16, ItemIconTable, []);
extern u32 GameStateU PLAT_LABEL("GameState") FAR_DATA;

GVAR_FAR(u16, PaletteBuffer, []);       /* 256 entry palette buffer */
GVAR_FAR(u16, PaletteCache, []);       /* palette cache: 4 rows of 257 u16 (clut id, 256 colours) */
GVAR_FAR(char, FrontendSourceName, []);      /* "source/overlay1/frontend.c"-like file name for asserts */
GVAR_FAR(u8, PaletteCacheRows);          /* rows used in PaletteCache */
GVAR_FAR(u16, CarouselIndex);
GVAR_FAR(u16, CarouselSpinAngle);
GVAR_FAR(u16, CarouselRotation, []);       /* 4 halfwords, an SVECTOR */

GVAR_FAR(s16, CarouselPosition);
GVAR_FAR(s16, CarouselSlidePos);
GVAR_FAR(s32, CardReadResult0);
GVAR_FAR(s32, CardReadResult1);
GVAR_FAR(u16, CardStatusInitPending);
GVAR_FAR(s32, CurrentScreen);
GVAR_FAR(u16, IdleTimer);
GVAR_FAR(s16, CardSlotCooldown, [2]);
GVAR_FAR(s32, PollFrameCounter);         /* frame counter of the device polling */
GVAR_FAR(u16, CardPresenceBits);         /* bit 0 / 1: device in port 0 / 1 */
GVAR_FAR(Ovl1Blit, BackdropBlitRequest);
GVAR_FAR(u8, BackdropPrimPair, []);        /* two POLY_FT4 at +0x28-8 ... see SetupFrontEndBackdrop: prims at BackdropPrimA and BackdropPrimB */
GVAR_FAR(u16, DpadDirection);
GVAR_FAR(u16, BackdropActive);
GVAR_FAR(u16, ScreenState);
GVAR_FAR(s32, MenuCursorState);
GVAR_FAR(s32, PendingScreenMenu);
GVAR_FAR(u8, SelectedEntry);
GVAR_FAR(Ovl1Screen, ScreenTable, [5]);
GVAR_FAR(u8, LanguageTextBuffer, []);
GVAR_FAR(s16, OrbitSpriteDepth);
GVAR_FAR(u16, CurrentMenuEntry);
GVAR_FAR(Ovl1Cursor, MenuCursors, [8]);
GVAR_FAR(s32, MenuTextY);
GVAR_FAR(IffChunkDef, GameFileHandlers, []);
GVAR_FAR(u16, FrontEndMessageGen);
GVAR_FAR(u16, FrontendModelGeneration);
GVAR_FAR(s32, FrontendBlockMark);
GVAR(u16, StartScreenToggleCounter);
GVAR(s8, PendingSelection);
GVAR_FAR(u8, FrontEndSfxTag, []);
GVAR_FAR(u8, FrontEndAscbName, []);
GVAR_FAR(u8, FrontEndAsctName, []);
GVAR_FAR(u8, TexturePageChunkName, []);
GVAR_FAR(u8, ModelChunkName, []);
GVAR_FAR(PadScript, PadInitTable, [30]);
GVAR_FAR(u8, TexSetRecords7, []);
GVAR_FAR(u8, TexSetRecords8, []);
GVAR_FAR(u8, TexSetRecords6, []);
GVAR_FAR(u8, TexSetRecords1, []);
/* Pad state words of the EXE (active low: a pressed button clears its bit) and the button masks of the controls. */
GVAR_FAR(u16, DebugCursorX);
GVAR_FAR(u16, DebugCursorY);
GVAR_FAR(u16, DebugCursorEnabled);
GVAR_FAR(u16, ScrollMinPosition);
GVAR_FAR(u16, ScrollStepAcceleration);
GVAR_FAR(u16, ScrollBlinkCounter);
GVAR_FAR(char, ScrollDebugFormat, []);

GVAR_FAR(u8, WhiteRgb, []);
GVAR_FAR(const char *, PendingText);

GVAR_FAR(char, WrappedTextLines, []);      /* 6 lines of 128 characters */
GVAR_FAR(u32, PlasmaNoiseScale);
GVAR_FAR(u32, SelectionColours, []);
GVAR_FAR(u16, OptionSliderValue);

GVAR_FAR(u16, BackdropVisible);
GVAR_FAR(u16, OrbitSpritesHidden);

GVAR(u8, OverlayLoadArea, []);

GVAR_FAR(u8, PrevEntryIndex);
GVAR(u16, OptionsChangedBits);
GVAR_FAR(u16, OrbitSpritesShown);
GVAR_FAR(u16, ScrollBarPosition);

GVAR_FAR(u16, CurrentMenuEntryText);
GVAR_FAR(u32, SavedStackPointer);

GVAR_FAR(s16, SpriteCorners, [16]);     /* four SVECTORs: the corners of the sprite quad */
GVAR_FAR(u8, MenuRotationAngles, []);        /* rotation angles (SVECTOR) of the menu models */
GVAR_FAR(u8, HighlightColour, []);

GVAR_FAR(const char *, CreditsLines, [107]);      /* 0x6B credits lines */
GVAR_FAR(s32, LightBaseR);
GVAR_FAR(s32, LightBaseG);
GVAR_FAR(s32, LightBaseB);
GVAR_FAR(s32, LightSquareR);
GVAR_FAR(s32, LightSquareG);
GVAR_FAR(s32, LightSquareB);
GVAR_FAR(s32, LightQuarticR);
GVAR_FAR(s32, LightQuarticG);
GVAR_FAR(s32, LightQuarticB);
GVAR_FAR(s32, LightBoostR);
GVAR_FAR(s32, LightBoostG);
GVAR_FAR(s32, LightBoostB);
GVAR_FAR(s16, LightPointX);
GVAR_FAR(s16, LightPointY);
GVAR_FAR(s16, LightPointZ);
GVAR_FAR(const char *, OptionConfirmText);
GVAR_FAR(const MovieDesc, TopMovieDesc, [2]);
GVAR_FAR(u8, FrontEndSfxTag, []);
GVAR_FAR(u8, FrontEndAscbName, []);
GVAR_FAR(u8, FrontEndAsctName, []);
GVAR_FAR(u8, TexturePageChunkName, []);
GVAR_FAR(u8, ModelChunkName, []);
GVAR_FAR(u8, TexSetRecords7, []);
GVAR_FAR(u8, TexSetRecords8, []);
GVAR_FAR(u8, TexSetRecords6, []);
GVAR_FAR(u8, TexSetRecords1, []);
GVAR_FAR(Ovl1Slot16, OptionBoxRecords, []);
GVAR_FAR(u16, MenuTextIdRows, []);       /* rows of 16 text ids: by direction / selection */
GVAR_FAR(u16, ButtonLayoutTable, []);       /* rows of 16 option numbers: which options each selection can reach */
GVAR_FAR(u16, MenuDpadDirections, []);   /* d-pad direction of each of the first 5 option boxes */
GVAR_FAR(char, OptionsPageTitleFormat, []);
GVAR_FAR(s16, OptionSliderMax);
GVAR_FAR(u8, LetterWidths, []);        /* width of each letter model */
GVAR_FAR(u8, CursorBlinkColourA, []);
GVAR_FAR(u8, CursorBlinkColourB, []);
GVAR_FAR(u8, CursorColour, []);
GVAR_FAR(u8, MenuTextColourR);
GVAR_FAR(u8, MenuTextColourG);
GVAR_FAR(u8, MenuTextColourB);
GVAR_FAR(u8, MenuSelTextColourR);
GVAR_FAR(u8, MenuSelTextColourG);
GVAR_FAR(u8, MenuSelTextColourB);
GVAR(u16, FontWindowSwitchEnabled);
GVAR_FAR(s32, WobblePhaseA);
GVAR_FAR(s32, WobblePhaseB);
GVAR_FAR(u8, MenuList3EntriesA, []);
GVAR_FAR(u8, OptionsListDefault, []);
GVAR_FAR(u8, OptionsListAlt, []);
GVAR_FAR(u8, MenuList4Entries, []);
GVAR_FAR(u8, MenuList3EntriesB, []);
GVAR_FAR(u8, MenuList6Entries, []);
GVAR(u16, OptionsMenuBuilt);
GVAR_FAR(s32, EnabledItemCount);         /* number of entries of ItemOrder */
GVAR_FAR(u16, OrbitAnglesA, [2]);
GVAR_FAR(u16, OrbitAnglesB, [2]); /* two orbit angles each (the words at 0x800966B6 / BA have no symbol of their own) */
GVAR_FAR(u8, OrbitSpriteDataA, []);
GVAR_FAR(u8, OrbitSpriteDataB, []);
GVAR_FAR(u8, BackdropPrimA, []);
GVAR_FAR(u8, BackdropPrimB, []);
GVAR_FAR(char, CopyrightText, []);
GVAR_FAR(char, LogosSourceName, []);
GVAR_FAR(u16, AnimatedPalette, []);       /* 256 colour palette being animated */
GVAR_FAR(u16, AnimatedPaletteX);
GVAR_FAR(u16, AnimatedPaletteY);
GVAR_FAR(char, Plasma2SourceName, []);
GVAR_FAR(Ovl1Grad, BackdropPaletteA, []);
GVAR_FAR(Ovl1Grad, BackdropPaletteB, []);
#define FrontEndImage2W (BackdropPaletteA[0].x)
#define FrontEndImage2H (BackdropPaletteA[0].y)
#define FrontEndImage3W (BackdropPaletteB[0].x)
#define FrontEndImage3H (BackdropPaletteB[0].y)
GVAR_FAR(u16, PlasmaRoughnessLast);
GVAR_FAR(u16, PlasmaRoughnessSource);
GVAR_FAR(u8, ViewMatrix, []);        /* a MATRIX of the EXE (camera / view) multiplied into the logo matrix */
GVAR_FAR(u8, LogoTextureRecords, []);
GVAR_FAR(u8, LogoBChunkName, []);
GVAR_FAR(u8, LogoGChunkName, []);
GVAR_FAR(u8, PlasmaEdgeColours, [4]);       /* plasma: edge midpoint colours: top, right, bottom, left */
GVAR_FAR(u8, PlasmaMidAverage);
GVAR_FAR(u8, PlasmaCornerA);
GVAR_FAR(u8, PlasmaCornerB);
GVAR_FAR(u8, PlasmaMidValue);
GVAR_FAR(s32, PlasmaLastSize);
GVAR_FAR(u16, PlasmaAverageEnabled);

s16 GetAngleDifference(int a, int b);
void UpdateChannels(void);
void DisableStickAsDpad(void);
void FreeLevelSfxBank(void);
void LoadAllTextureSlots(void);
void FreeDisplayBuffers(void);
void SelectPadLayout(u16 a);
int CreateVramSlotTable(u32 size);
u32 SetCurrentFontWindowIfAllowed(u32 a);
void EnableStickAsDpad(void);
void InitFrontEnd(void);
void ShutdownSoundSystem(void);
void DrawCredits(void);
void SetChannelVolumeScale(u16 volume);
u8 GetColourScale(void);
void SetColourScale(u8 v);
int CreateVramSlotTable(u32 size);
u32 SetCurrentFontWindowIfAllowed(u32 a);
void EnableStickAsDpad(void);
void InitFrontEnd(void);
int AllocVramRegionMode3(void *entry, int w, int h);
void SetTextArea(int x, int y, int w, int h);

void DrawCentredText(int x, char *s);
void FreeAllPooledSlots(void);
void PlaySoundFlat(u32 a);
#ifdef BAT_ORIGINAL_LAYOUT
GVAR_FAR(void **, DeviceOps);   /* function table of a loaded overlay (overlay_tables.h) */
#endif

#endif
