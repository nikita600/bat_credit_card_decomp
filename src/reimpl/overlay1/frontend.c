/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns -fno-jump-tables -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* OVL1 0x8008E010-0x80094C54: hypothetical source file overlay1/frontend.c (likely; extent and name are ours) */

#ifdef PLATFORM_PC
#include <stdio.h>
#endif

#include "ovl1.h"
#include "overlay1/frontend.h"
#include "core/asset.h"
#include "core/cdaudio.h"
#include "core/font.h"
#include "core/ifffile.h"
#include "main.h"
#include "core/maths.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/models.h"
#include "core/music_sm.h"
#include "core/pad.h"
#include "core/prims.h"
#include "core/psx.h"
#include "core/sfx.h"
#include "core/spu.h"
#include "core/strings.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "core/vram.h"
#include "overlay1/logos.h"
#include "overlay1/plasma2.h"
#include "core/debug.h"

#define RD16(sym, off) (*(u16 *)((u8 *)(sym) + (off)))

/* forward declarations: the functions are in address order */
void ResetMenuCursor(void);

void CarouselStateMachine(void);

void CardStatusScreen(void);

// 0x8008E010
/* Remember the current heap mark (NextMemorySerial) in FrontendHeapMark so the front end can release everything it allocates later. */
void RememberFrontEndHeapMark(void)
{
    FrontendHeapMark = NextMemorySerial();
}

// 0x8008E038
/* Release the front end's allocations: drop back to the heap mark saved by RememberFrontEndHeapMark. */
void ReleaseFrontEndHeap(void)
{
    FreeAllPooledSlots();
    FreeAgedBlocks(FrontendHeapMark);
    MergeFreeBlocks();
}

// 0x8008E070
/* Convert a lower case ASCII letter to upper case (other characters unchanged). */
s8 ToUpperCase(int c)
{
    if ((u8)(c - 'a') < 26) {
        return c - ' ';
    }
    return c;
}

// 0x8008E098
/* Draw the same centred text twice (title screen text, once per display buffer) and run EndFrontEndFrame after each. */
void DrawTitleTextTwice(void)
{
    DrawText(0xFF, 0x80, 0x64, P32_GET(PauseText));
    EndFrontEndFrame();
    DrawText(0xFF, 0x80, 0x64, P32_GET(PauseText));
    EndFrontEndFrame();
}

// 0x8008E0F8
/* Poll the two controller / memory card ports (selected by the frame counter PollFrameCounter) and update the presence bits of CardPresenceBits (bit 0 = port 0, bit 1 = port 1). */
void PollCardPorts(int second)
{
    int mask = second ? 7 : 0x1F;
    int want0 = second ? 3 : 0xF;
    int want1 = 0;
    u16 old;

    if ((PollFrameCounter & mask) == want0) {
        CardPresenceBits &= 0xFFFE;
        old = CardPresenceBits;
        CardPresenceBits = ((u16)P32_GET(P32_GET(DeviceOps)->status)(0) != 0) ? (old | 1) : old;
    }
    if ((PollFrameCounter & mask) == want1) {
        CardPresenceBits &= 0xFFFD;
        old = CardPresenceBits;
        CardPresenceBits = ((u16)P32_GET(P32_GET(DeviceOps)->status)(1) != 0) ? (old | 2) : old;
    }
    PollFrameCounter++;
}

// 0x8008E220
/* Set up the front end backdrop: copy the sprite positions, fill the two background blits (BackdropBlitRequest request) and build the two full screen POLY_FT4 quads (320 x 240) at BackdropPrimA / BackdropPrimB. */
void SetupFrontEndBackdrop(void)
{
    PolyFT4 *a = (PolyFT4 *)(BackdropPrimPair - 8);       /* 0x80096988 */
    PolyFT4 *b = (PolyFT4 *)(BackdropPrimPair + 0x28);    /* 0x800969B8 */

    FrontEndImage2W = RD16(FrontEndImage2, 0);
    FrontEndImage2H = RD16(FrontEndImage2, 2);
    FrontEndImage3W = RD16(FrontEndImage3, 0);
    FrontEndImage3H = RD16(FrontEndImage3, 2);
    BuildGradientPalette(BackdropPaletteA);
    BuildGradientPalette(BackdropPaletteB);
    SetupPlasmaEffect(0, 0);
    SetPlasmaColourOffset(0);
    ClearPlasmaMap();
    BackdropBlitRequest.col[0] = 100;
    BackdropBlitRequest.col[1] = 130;
    BackdropBlitRequest.col[2] = 200;
    BackdropBlitRequest.colTL = 0;
    BackdropBlitRequest.x0 = 0;
    BackdropBlitRequest.x1 = 255;
    BackdropBlitRequest.y1 = 255;
    BackdropBlitRequest.y0 = 0;
    BackdropBlitRequest.noiseScale = 0x10000;
    BackdropBlitRequest.unused20 = 1;
    BackdropBlitRequest.seed = 0xDFB38D2;
    BackdropBlitRequest.x = RD16(FrontEndImage0, 0);
    BackdropBlitRequest.y = RD16(FrontEndImage0, 2);
    GeneratePlasmaTexture(&BackdropBlitRequest);
    BackdropBlitRequest.noiseScale = 0x10000;
    BackdropBlitRequest.seed = 0x87A23;
    BackdropBlitRequest.x = RD16(FrontEndImage1, 0);
    BackdropBlitRequest.y = RD16(FrontEndImage1, 2);
    DrawSync(0);
    ClearPlasmaMap();
    GeneratePlasmaTexture(&BackdropBlitRequest);

    b->y2 = 239;
    a->y2 = 239;
    b->y3 = 239;
    a->y3 = 239;
    b->u1 = 255;
    a->u1 = 255;
    b->u2 = 0;
    a->u2 = 0;
    b->v2 = 255;
    a->v2 = 255;
    b->v1 = 0;
    a->v1 = 0;
    b->v3 = 255;
    a->v3 = 255;
    b->u3 = 255;
    a->u3 = 255;
    b->x1 = 319;
    a->x1 = 319;
    b->x3 = 319;
    a->x3 = 319;
    b->x0 = 0;
    a->x0 = 0;
    b->y0 = 0;
    a->y0 = 0;
    b->y1 = 0;
    a->y1 = 0;
    b->x2 = 0;
    a->x2 = 0;
    b->u0 = 0;
    a->u0 = 0;
    b->v0 = 0;
    a->v0 = 0;
    b->r = 128;
    a->r = 128;
    a->len = 9;
    b->len = 9;
    b->g = 128;
    a->g = 128;
    b->b = 128;
    a->b = 128;
    a->code = 0x2C;
    b->code = 0x2E;
    a->tpage = RD16(FrontEndImage0, 0x1A);
    a->clut = RD16(FrontEndImage2, 0x1C);
    b->tpage = RD16(FrontEndImage1, 0x16);
    b->clut = RD16(FrontEndImage3, 0x1C);
}

// 0x8008E560
/* Allocate and upload the four front end VRAM images (FrontEndImage0 / E48 / E78 / EA8), then build the backdrop (SetupFrontEndBackdrop). */
void LoadFrontEndImages(void)
{
    MarkVramRecord((Rect *)FrontEndImage0);
    MarkVramRecord((Rect *)FrontEndImage1);
    MarkVramRecord((Rect *)FrontEndImage2);
    MarkVramRecord((Rect *)FrontEndImage3);
    AllocVramPicture(FrontEndImage0, 0x100, 0x100);
    AllocVramPicture(FrontEndImage1, 0x100, 0x100);
    AllocVramSlot(FrontEndImage2);
    AllocVramSlot(FrontEndImage3);
    SetupFrontEndBackdrop();
}

// 0x8008E610
/* Unload the four front end VRAM images (the two framebuffer ones and the two texture ones). */
void UnloadFrontEndImages(void)
{
    ReleaseVramEntry(FrontEndImage0);
    ReleaseVramEntry(FrontEndImage1);
    FreeVramEntry(FrontEndImage2);
    FreeVramEntry(FrontEndImage3);
}

// 0x8008E668
/* Start a random one of six front end sound effects / songs (FrontEndSoundTable table). */
void PlayRandomFrontEndSound(void)
{
    u16 v = GetRandomNumber();
    PlaySoundFlat(FrontEndSoundTable[(u16)(v % 6)]);
}

// 0x8008E6CC
/* Front end initialisation: apply a pending saved selection (PendingSelection -> SelectedEntry and SelectPadLayout), reset the item order, remember
 * the heap mark, check that 0x20 bytes of VRAM bookkeeping can be allocated, reset the palette cache, start the front end music
 * (SetupSfx), load the main assets (file 0x30 / texture sets 7, 8, 6, 1 with their model files), upload the font textures, build the
 * backdrop, load the memory card / pad device table (LoadEntryToBuffer at 0x80017000) and call its init function, and finally start the
 * entry animation (OrbitSpritesShown = 1) and a random sound (PlayRandomFrontEndSound). */
void InitFrontEnd(void)
{
    int saved = PendingSelection;
    TexRect *tex;

    if (saved != -1) {
        SelectedEntry = saved;
        SelectPadLayout((u16)saved);
        PendingSelection = -1;
    }
    ResetItemOrder();
    FrontendBlockMark = NextMemorySerial();
    if ((u16)CreateVramSlotTable(0x20) == 0) {
        CORE_FAIL(FrontendSourceName, 0x734);
    }
    PaletteCacheRows = 0;
    InitDoubleBuffer();
    ShutdownSoundSystem();
    SetupSfx(1, FrontEndSfxTag, 3);
    SetSoundVolume(0x1000);
    GameStateU = 3;
    FrontendModelGeneration = NextModelGeneration();
    FrontEndMessageGen = NextMessageSerial();
    if (LoadScreenMessages(0x30, &AssetTable[1], 0x45) != 0) {
        CORE_FAIL(FrontendSourceName, 0x74A);
    }
    SetupTextureSet(7, 0x1F4, (TexRecord *)TexSetRecords7);
    LoadFrontEndAsset(&AssetTable[0], FrontEndAscbName, FrontEndAsctName);
    tex = (TexRect *)GetTextureOffset(7);
    SetFontWindow(0, (u8 *)tex, 0, 0x21);
    SetFontWindow(1, (u8 *)(tex + 0xD6), 0, 0x21);
    SetTextOption((u32)(uptr)DrawTexturedSpritePlain);
    DrawTitleTextTwice();
    SetCurrentFontWindowIfAllowed(0);
    SetupTextureSet(8, 0x200, (TexRecord *)TexSetRecords8);
    SetupTextureSet(6, 0x100, (TexRecord *)TexSetRecords6);
    SetupTextureSet(1, 0x100, (TexRecord *)TexSetRecords1);
    LoadFrontEndAsset(&AssetTable[1], TexturePageChunkName, TexturePageChunkName);
    LoadModelsSubFile(1, ModelChunkName);
    LoadFrontEndImages();
    P32_SET(DeviceOps, (DevOps *)(uptr)(u32)LoadEntryToBuffer((AssetEntry *)DeviceOpsAsset, OVERLAY_AREA_6));
    P32_GET(P32_GET(DeviceOps)->init)();
    InitPadPorts(PadInitTable);
    EnableStickAsDpad();
    OrbitSpritesShown = 1;
    OrbitSpritesHidden = 0;
    OptionsChangedBits = 0;
    PlayRandomFrontEndSound();
}

// 0x8008E988
/* Front end shutdown: stop sound and music, close the device table, free the asset files and release the heap back to the saved mark. */
void ShutdownFrontEnd(void)
{
    DisableStickAsDpad();
    InitPadPorts(0);
    ReleaseSceneModels(0xFE);
    ReleaseModelsFromGeneration(FrontendModelGeneration);
    FreeLevelSfxBank();
    if (P32_GET(DeviceOps) != 0) {
        P32_GET(P32_GET(DeviceOps)->close)();
        DeviceOpsOpen = 0;
        UnloadAsset((AssetEntry *)DeviceOpsAsset);
    }
    LoadAllTextureSlots();
    FreeDisplayBuffers();
    ShutdownSoundSystem();
    UnloadAsset(&AssetTable[0]);
    UnloadAsset(&AssetTable[1]);
    FreeMessageSlotsFromGeneration(FrontEndMessageGen);
    UnloadFrontEndImages();
    FreeAllPooledSlots();
    FreeAgedBlocks(FrontendBlockMark);
    MergeFreeBlocks();
}

// 0x8008EA78
/* Load the two sub files (a, b) of a front end asset file: allocate a buffer for each, read it, parse its IFF chunks and free the temporary data. */
void LoadFrontEndAsset(AssetEntry *entry, const u8 *subA, const u8 *subB)
{
    u32 size;
    void *buf;

    SetTextureSetDepth(8, 0x100);
    size = GetSubFileSize((u32)(uptr)entry, subA);
    if (size != 0) {
        buf = AllocMemory(size);
        if (LoadSubFile(entry, buf, subA) != 0) {
            CORE_FAIL(FrontendSourceName, 0x7CB);
        }
        ParseIffFile(buf, (const IffChunkDef *)GameFileHandlers, 0);
        FreeMemory(buf);
    }
    size = GetSubFileSize((u32)(uptr)entry, subB);
    if (size != 0) {
        buf = AllocMemory(size);
        if (LoadSubFile(entry, buf, subB) != 0) {
            CORE_FAIL(FrontendSourceName, 0x7DD);
        }
        ParseIffFile(buf, (const IffChunkDef *)TextureHandlerTable, 0);
        FreeMemory(buf);
        UnloadAsset(entry);
    }
}

// 0x8008EBE8
/* Stub that always returns 0 (a disabled debug hook). */
int DisabledDebugHook(void)
{
    return 0;
}

// 0x8008EBF0
/* Front end main loop: update the screen dispatcher and the current screen until a screen sets the exit state (CurrentScreen == 0xE); waits 30 vblanks when DisabledDebugHook asks for it. */
void RunFrontEnd(void)
{
    CurrentScreen = 0;
    ScreenState = 0;
    do {
        UpdateScreenDispatcher();
        if ((u16)DisabledDebugHook() != 0) {
            VSync(0x1E);
        }
        MenuTextY = 0x78;
        UpdateFrontEnd();
        GetRandomNumber();
    } while (CurrentScreen != 0xE);
}

// 0x8008EC80
/* Front end screen dispatcher: counts idle frames (after ~900 idle frames it switches to the attract mode screens) and calls the update function of the current screen CurrentScreen (0..15), or sets the next game state in GameStateU. */
void UpdateScreenDispatcher(void)
{
    UpdatePadPorts();
    IdleTimer++;
    if (PadHeldState[0] == 0xFFFF) {
        if ((s16)IdleTimer >= 0x385) {
            IdleTimer = 0;
            StartScreenToggleCounter++;
            CurrentScreen = ((StartScreenToggleCounter & 7) == 3 || (StartScreenToggleCounter & 7) == 7) ? 1 : 7;
        }
    } else {
        IdleTimer = 0;
    }
    if (ScreenState == 2) {
        return;
    }
    switch (CurrentScreen) {
    case 0:
        StartMusicByFlags(0x4000);
        break;
    case 1:
        GameStateU = 2;
        break;
    case 2:
        MainMenuScreen();
        break;
    case 3:
        SettingsScreen();
        break;
    case 4:
        OptionsScreen();
        break;
    case 5:
        GameStateU = 6;
        break;
    case 6:
        GameStateU = 0x11;
        break;
    case 7:
        GameStateU = 0xC;
        SelectedEntry = 0;
        PendingSelection = SavedSelection;
        SelectPadLayout(0);
        break;
    case 8:
        EnterMemoryCardScreen();
        break;
    case 9:
        SaveToCardScreen();
        break;
    case 10:
#ifndef PLATFORM_PC
        PollFrameCounter = 0;
#endif
        LoadFromCardScreen();
        break;
    case 11:
        CarouselInput();
        break;
    case 12:
        LeaveScreenOnBack();
        break;
    case 13:
        EnterCardScreenOnButton();
        break;
    case 14:
        UpdateCdAudioChannels();
        break;
    case 15:
        GameStateU = 0xD;
        break;
    default:
        CORE_FAIL(FrontendSourceName, 0x926);
    }
}

// 0x8008EEDC
/* Per frame drawing of the front end backdrop (while BackdropActive is set): optionally rotate the two palettes (BackdropPaletteA / D0 by 1 and 2
 * colours) when BackdropVisible is set, link the two full screen backdrop quads BackdropPrimA / BackdropPrimB into the last two ordering table
 * slots, and, when the screen is shown (OrbitSpritesShown) and not hidden (OrbitSpritesHidden == 0), draw the two orbiting sprites (positions from
 * the sine table, moving by 0x28 / 0x32 and 0x37 / -0x23 per frame) in semi transparent mode, then the title text and the scroll
 * marker. */
void DrawFrontEndBackdrop(void)
{
    TexRect *tex = (TexRect *)GetTextureOffset(8);
    s16 posA[3];
    s16 posB[3];
    PolyFT4 *out;
    int a;
    int b;

    if (BackdropActive == 0) {
        return;
    }
    if (BackdropVisible != 0) {
        RotatePalette(BackdropPaletteA, 1);
        RotatePalette(BackdropPaletteB, 2);
    }
    OVL1_PRIM_LINK_AT((u32 *)BackdropPrimB, 0x3FE);
    OVL1_PRIM_LINK_AT((u32 *)BackdropPrimA, 0x3FF);
    BackdropActive = 0;
    if (OrbitSpritesShown == 0) {
        return;
    }
    if (OrbitSpritesHidden == 0) {
        if (BackdropVisible != 0) {
            OrbitAnglesA[0] = OrbitAnglesA[0] + 0x28;
            OrbitAnglesA[1] = OrbitAnglesA[1] + 0x32;
            a = OrbitAnglesA[0] & 0xFFF;
            b = ((s16)OrbitAnglesA[1] + ANGLE_QUARTER) & 0xFFF;
            posA[0] = SineTable[a] >> 3;
            posA[1] = (SineTable[b] >> 3) + 0xC8;
            posA[2] = OrbitSpriteDepth + (SineTable[b] >> 3) + 0x400;
        }
        DrawSprite3D(&out, posA, OrbitSpriteDataA, tex + 0x10, OrbitSpriteDataB, 0x3000, 0);
        out->code |= 2;
        if (BackdropVisible != 0) {
            OrbitAnglesB[0] = OrbitAnglesB[0] + 0x37;
            OrbitAnglesB[1] = OrbitAnglesB[1] - 0x23;
            a = ((s16)OrbitAnglesB[0] + ANGLE_QUARTER) & 0xFFF;
            b = OrbitAnglesB[1] & 0xFFF;
            posB[0] = SineTable[a] >> 3;
            posB[1] = (SineTable[b] >> 3) + 0xC8;
            posB[2] = OrbitSpriteDepth + (SineTable[b] >> 3) + 0x400;
        }
        DrawSprite3D(&out, posB, OrbitSpriteDataA, tex + 0xF, OrbitSpriteDataB, 0x3000, 0);
        out->code |= 2;
    }
    DrawText(0xFF, 0x40, 0xDA, CopyrightText);
    DrawFlatSprite(&out, 0x62, 0x1E, tex + 0x11, WhiteRgb, (s16)OrbitSpriteDepth);
}

// 0x8008F244
/* Per frame update of the front end: advance the two wobble phases (WobblePhaseB += 0x30, WobblePhaseA += 0x40) and derive the light point
 * LightPointX / DA / DC from the sine table, then run the screen selected by CurrentScreen: 0 = start screen (enters the language / card
 * list, depending on EnabledItemCount and OptionsMenuBuilt), 2 / 3 / 9 / 10 / 12 = menu lists (UpdateMenuListScreens with their tables), 4 = scroll
 * animation, 11 = carousel, 13 = card status, 8 = backdrop only, 14 = nothing, others = leave (DrawTitleTextTwice, state 0xE).
 * Fatal error for a state >= 0x10. */
void UpdateFrontEnd(void)
{
    WobblePhaseB += 0x30;
    LightPointY = ((s16)SineTable[WobblePhaseB & 0xFFF] >> 5) + 0x80;
    WobblePhaseA += 0x40;
    LightPointZ = OrbitSpriteDepth - 0x8C;
    LightPointX = (s16)SineTable[WobblePhaseA & 0xFFF] >> 4;
    switch (CurrentScreen) {
    case 0:
        BackdropVisible = 1;
        if (EnabledItemCount < 2) {
            OptionsList = 6;
            CurrentMenuListTable = (u32)(uptr)OptionsListAlt;
            CurrentScreen = 0xD;
            OptionsMenuBuilt = 1;
        } else {
            OptionsList = 7;
            CurrentMenuListTable = (u32)(uptr)OptionsListDefault;
            BuildScreenMenu(OptionsMenuBuilt != 0 ? 2 : 0xB);
            CarouselIndex = 0;
            OptionsMenuBuilt = 1;
        }
        break;
    case 2:
        BackdropVisible = 1;
        UpdateMenuListScreens((u32)(uptr)MenuList3EntriesA, 3, 1);
        break;
    case 3:
        BackdropVisible = 1;
        UpdateMenuListScreens(CurrentMenuListTable, OptionsList, 1);
        break;
    case 4:
        BackdropVisible = 1;
        UpdateScrollAnimation();
        EnterScreen();
        break;
    case 8:
        BackdropActive = 1;
        EnterScreen();
        break;
    case 9:
        UpdateMenuListScreens((u32)(uptr)MenuList4Entries, 4, 1);
        break;
    case 10:
        BackdropActive = 1;
        UpdateMenuListScreens((u32)(uptr)MenuList3EntriesB, 3, 1);
        break;
    case 11:
        BackdropVisible = 1;
        BackdropActive = 1;
        CarouselStateMachine();
        EnterScreen();
        break;
    case 12:
        UpdateMenuListScreens((u32)(uptr)MenuList6Entries, 6, 1);
        break;
    case 13:
        CardStatusScreen();
        EnterScreen();
        break;
    case 14:
        break;
    case 1:
    case 5:
    case 6:
    case 7:
    case 15:
        DrawTitleTextTwice();
        CurrentScreen = 0xE;
        break;
    default:
        CORE_FAIL(FrontendSourceName, 0xA57);
    }
}

// 0x8008F520
/* Fetch a text from the device (DeviceOps->info(a, buf)) and word-wrap it into the six 128 character lines of WrappedTextLines: a space
 * starts a new line when the current one is already 14 or more characters long, a literal "\n" (backslash + n) or a newline
 * character ends the line. Returns 2 when the device gave nothing, otherwise 0xC. */
int WrapDeviceText(int a)
{
    char buf[0x88];
    char *src;
    char *line;
    int col;
    int row;
    int i;

    for (row = 0; row < 6; row++) {
        for (i = 0x7F; i >= 0; i--) {
            WrappedTextLines[row * 0x80 + i] = 0;
        }
    }
    if ((u16)P32_GET(P32_GET(DeviceOps)->info)(a, buf) == 0) {
        return 2;
    }
#ifdef PLATFORM_PC
    fprintf(stderr, "[dbg] WrapDeviceText(%d) buf=[%s]\n", a, buf);
#endif
    src = buf;
    col = 0;
    row = 0;
    if (*src != 0) {
        line = WrappedTextLines;
        do {
            if (*src == ' ') {
                if (strlen(line) >= 0xE) {
                    line += 0x80;
                    row++;
                    col = 0;
                }
            }
            if (*src == '\\' && src[1] == 'n') {
                line += 0x80;
                row++;
                col = 0;
                src++;
            } else if (*src == '\n') {
                line += 0x80;
                row++;
                col = 0;
            } else {
                line[col] = *src;
                col++;
            }
            if (row >= 6) {
                break;
            }
            src++;
        } while (*src != 0);
    }
    return 0xC;
}

// 0x8008F688
/* Move the menu selection CurrentMenuEntry with the two direction buttons (masks PadPorts[0].maskB[BTN_UP] = previous, PadPorts[0].maskB[BTN_DOWN] = next) while the screen
 * is in state 0..2: plays sound 0x56 and wraps between `lo` and `hi`. */
void MoveMenuSelection(int lo, int hi)
{
    if (ScreenState < 2 || (s16)ScreenState == 2) {
        if ((PadPorts[0].maskB[BTN_UP] & PadButtons[0]) == 0) {
            PlaySoundFlat(0x56);
            CurrentMenuEntry--;
            if ((s16)CurrentMenuEntry < (s16)lo) {
                CurrentMenuEntry = hi;
            }
        }
        if ((PadPorts[0].maskB[BTN_DOWN] & PadButtons[0]) == 0) {
            PlaySoundFlat(0x56);
            CurrentMenuEntry++;
            if ((s16)hi < (s16)CurrentMenuEntry) {
                CurrentMenuEntry = lo;
            }
        }
    }
}

// 0x8008F7A8
/* Screen 2 (main menu): move the selection between 0 and 2 (MoveMenuSelection) and, when a select button is pressed in the idle state,
 * open the screen belonging to the selected entry: 0 -> 5, 1 -> 8, 2 -> 3 (anything else -> 2). */
void MainMenuScreen(void)
{
    int sel;
    int next;

    MoveMenuSelection(0, 2);
    if (ScreenState != 0) {
        return;
    }
    if ((PadPorts[0].maskB[BTN_CROSS] & PadButtons[0]) != 0 && (PadPorts[0].maskB[BTN_START] & PadButtons[0]) != 0) {
        return;
    }
    sel = CurrentMenuEntry;
    if (sel == 1) {
        next = 8;
    } else if (sel < 2) {
        next = (sel == 0) ? 5 : 2;
    } else {
        next = (sel == 2) ? 3 : 2;
    }
    OpenSubMenu(next);
}

// 0x8008F87C
/* Enter the memory card screen: ask the device (DeviceOps) which of the two ports hold a card and pick the next screen: no card ->
 * WrapDeviceText(1) result, two cards -> 0xA, exactly one card -> the result of the device's port lookup run through WrapDeviceText
 * (or 9 when the lookup fails); then build that screen (BuildScreenMenu). */
void EnterMemoryCardScreen(void)
{
    u16 st[2];
    int cnt;
    int next;
    int r;

    BackdropVisible = 0;
    OrbitSpritesHidden = 1;
    EnterScreen();
    OrbitSpritesHidden = 0;
    st[0] = P32_GET(P32_GET(DeviceOps)->status)(0);
    st[1] = P32_GET(P32_GET(DeviceOps)->status)(1);
    cnt = (st[0] != 0);
    if (st[1] != 0) {
        cnt++;
    }
    if (ScreenState != 0) {
        return;
    }
#ifdef PLATFORM_PC
    /* The hosted overlay can be reloaded after the startup card check. Seed both ports before the first staggered poll. */
    CardPresenceBits = (st[0] != 0) | ((st[1] != 0) << 1);
    PollFrameCounter = 0;
#endif
    if ((u16)cnt == 0) {
        next = WrapDeviceText(1);
    } else if ((u16)cnt >= 2) {
        next = 0xA;
    } else {
        r = P32_GET(P32_GET(DeviceOps)->find)(st[0] == 0, 0);   /* the original leaves the second argument unset */
        next = (r != 0) ? WrapDeviceText(r) : 9;
    }
    BuildScreenMenu(next);
}

// 0x8008F98C
/* Screen 10 (load from a memory card): move the selection (0..2), refresh the card present flags CardPresentFlag0 / CardPresentFlag1 from
 * CardPresenceBits (set when the port has NO card), go back to the main menu when no card is present at all or the back button is
 * pressed (selection 2); on a select button read the card of the selected port (0 or 1) through the device, run the result through
 * WrapDeviceText and open the next screen (9 when the card gave nothing). */
void LoadFromCardScreen(void)
{
    int sel;
    int next;
    int r;

    MoveMenuSelection(0, 2);
    if (ScreenState != 0) {
        return;
    }
    PollCardPorts(0);
    if (CardPresenceBits == 0) {
        OpenSubMenu(2);
    }
    CardPresentFlag0 = (CardPresenceBits ^ 1) & 1;
    CardPresentFlag1 = ((CardPresenceBits >> 1) ^ 1) & 1;
    if ((PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0) {
        CurrentMenuEntry = 2;
        OpenSubMenu(2);
        return;
    }
    if ((PadPorts[0].maskB[BTN_CROSS] & PadButtons[0]) != 0 && (PadPorts[0].maskB[BTN_START] & PadButtons[0]) != 0) {
        return;
    }
    sel = CurrentMenuEntry;
    next = 2;
    if (sel == 0 || sel == 1) {
        if ((u16)P32_GET(P32_GET(DeviceOps)->status)(sel) != 0) {
            r = P32_GET(P32_GET(DeviceOps)->find)(sel, 0);
            next = WrapDeviceText(r);
            if (r == 0) {
                next = 9;
            }
        }
    }
    OpenSubMenu(next);
}

// 0x8008FB54
/* Screen 12 (save to a memory card): like LoadFromCardScreen but with three entries (0..3); the back button selects entry 3 and leaves,
 * a select button on entry 0..2 checks the card of that port (DeviceOps->check) and, when it is usable, writes to it
 * (DeviceOps->io) and opens screen 6. */
void SaveToCardScreen(void)
{
    int sel;

    BackdropVisible = 1;
    OrbitSpritesHidden = 0;
    MoveMenuSelection(0, 3);
    if (ScreenState != 0) {
        return;
    }
    if ((PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0) {
        CurrentMenuEntry = 3;
        OpenSubMenu(2);
        return;
    }
    if ((PadPorts[0].maskB[BTN_CROSS] & PadButtons[0]) != 0 && (PadPorts[0].maskB[BTN_START] & PadButtons[0]) != 0) {
        return;
    }
    sel = CurrentMenuEntry;
    if (sel == 0 || sel == 1 || sel == 2) {
        if ((u16)P32_GET(P32_GET(DeviceOps)->check)(sel) == 0) {
            return;
        }
        P32_GET(P32_GET(DeviceOps)->io)(sel, OverlayLoadArea);
        OpenSubMenu(6);
        return;
    }
    OpenSubMenu(2);
}

// 0x8008FD48
/* Change the value *value with the two direction buttons (PadPorts[0].maskB[BTN_LEFT] = down by `step` but not below 0, PadPorts[0].maskB[BTN_RIGHT] = up by `step`
 * but not above `max`), mirror it into OptionSliderValue and play sound 0x56 when it changed. Returns 1 when a button was pressed. */
int AdjustValueWithButtons(u16 *value, int step, int max)
{
    int cur = *value;
    int v;

    if ((PadPorts[0].maskB[BTN_LEFT] & PadButtons[0]) == 0) {
        v = cur - (u16)step >= 0 ? cur - step : 0;
        *value = v;
        OptionSliderValue = v;
    } else if ((PadPorts[0].maskB[BTN_RIGHT] & PadButtons[0]) == 0) {
        v = cur + (u16)step;
        if (v >= (u16)max) {
            v = (u16)max;
        }
        *value = v;
        OptionSliderValue = v;
    } else {
        return 0;
    }
    if (cur != *value) {
        PlaySoundFlat(0x56);
    }
    return 1;
}

// 0x8008FE0C
/* Settings screen (options list OptionsList entries): move the selection (MoveMenuSelection), in the adjust state 5 change the value of
 * the selected entry with the direction buttons (0 = music volume, 1 = sound volume, 3 = a 0..0xFF value; each step plays / stores
 * through the sound functions and sets a changed bit in OptionsChangedBits); a select button then acts on the entry: 0 / 1 / 3 open or
 * confirm the value (state 4 / 7 with the text of the entry and the start value for the slider OptionSliderMax / B6), 2 = back to
 * the main options (OpenSubMenu(4)), 4 = run the movie (credits) with the screen rebuilt afterwards, 5 = leave, others = back;
 * the back button always leaves to the previous screen. */
void SettingsScreen(void)
{
    int is7 = (OptionsList == 7);
    int state;
    int sel;
    u16 v;
    int next;

    MoveMenuSelection(0, (s16)(OptionsList - 1));
    state = ScreenState;
    if (state == 0 || state == 5) {
        if (state == 5) {
            sel = CurrentMenuEntry;
            if (sel == 1) {
                v = GetMasterVolumeSetting();
                if ((u16)AdjustValueWithButtons(&v, 0x100, 0x1000) != 0) {
                    SetChannelVolumeScale(v);
                    OptionsChangedBits |= 8;
                    PlaySoundFlat(0x56);
                }
            } else if (sel == 0) {
                v = GetMusicVolume();
                if ((u16)AdjustValueWithButtons(&v, 0x100, 0x1000) != 0) {
                    SetMusicVolume(v);
                    OptionsChangedBits |= 4;
                }
            } else if (sel == 3) {
                v = GetColourScale();
                if ((u16)AdjustValueWithButtons(&v, 0xF, 0xFF) != 0) {
                    SetColourScale((u8)v);
                    OptionsChangedBits |= 2;
                    ReuploadTexturePalettes(7);
                    ReuploadTexturePalettes(8);
                }
            }
        }
        if ((PadPorts[0].maskB[BTN_CROSS] & PadButtons[0]) == 0 || (PadPorts[0].maskB[BTN_START] & PadButtons[0]) == 0) {
            sel = CurrentMenuEntry;
            switch (sel) {
            case 0:
            case 1:
            case 3:
                if (ScreenState == 5) {
                    ScreenState = 4;
                    if (CurrentMenuEntry == 1) {
                        P32_SET(PendingText, P32_GET(OptionEntry1Text));
                    } else if (CurrentMenuEntry == 0) {
                        P32_SET(PendingText, P32_GET(OptionEntry0Text));
                    } else if (CurrentMenuEntry == 3) {
                        P32_SET(PendingText, P32_GET(OptionEntry3Text));
                    } else {
                        break;
                    }
                    PlaySoundFlat(0x56);
                } else {
                    ScreenState = 7;
                    P32_SET(PendingText, P32_GET(OptionConfirmText));
                    if (CurrentMenuEntry == 1) {
                        OptionSliderValue = GetMasterVolumeSetting();
                        OptionSliderMax = 0x1000;
                    } else if (CurrentMenuEntry == 0) {
                        OptionSliderValue = GetMusicVolume();
                        OptionSliderMax = 0x1000;
                    } else if (CurrentMenuEntry == 3) {
                        OptionSliderValue = GetColourScale();
                        OptionSliderMax = 0xFF;
                    } else {
                        break;
                    }
                    PlaySoundFlat(0x56);
                }
                break;
            case 2:
                ResetMenuCursor();
                OpenSubMenu(4);
                PlaySoundFlat(0x56);
                break;
            case 4:
                UnloadFrontEndImages();
                MergeFreeBlocks();
                ShowMemoryInfo();
                PlayMovieAtTop(TopMovieDesc, 0);
                SetDispMask(0);
                DrawSync(0);
                ClearOrderingTables();
                VSync(0);
                EndFrontEndFrame();
                EndFrontEndFrame();
                MergeFreeBlocks();
                LoadFrontEndImages();
                ShowMemoryInfo();
                SetDispMask(1);
                StartMusicByFlags(0x4000);
                break;
            case 5:
                next = 0xB;
                if (!is7) {
                    CurrentMenuEntry = OptionsList - 1;
                    next = 2;
                }
                OpenSubMenu(next);
                break;
            default:
                OpenSubMenu(2);
                break;
            }
        }
        if ((PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0) {
            OpenSubMenu(2);
            CurrentMenuEntry = OptionsList - 1;
        }
    }
    if (ScreenState == 0 && (PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0) {
        OpenSubMenu(2);
        CurrentMenuEntry = 6;
        CurrentMenuEntry = OptionsList - 1;
    }
}

// 0x80090318
/* Debug cursor: a button toggles the cursor on / off (DebugCursorEnabled); while on, the d-pad moves it over the 320 x 240 screen
 * (DebugCursorX = x, DebugCursorY = y, wrapping at the edges; step 0x10 / 8 / 1 depending on the held modifier buttons) and two more
 * buttons change the value ScrollMinPosition by an accelerating step (ScrollStepAcceleration doubles every 16th repeat, reset to 1 on release). */
void UpdateDebugCursor(void)
{
    int step;

    if ((PadPorts[1].maskB[BTN_TRIANGLE] & PadPorts[1].pressed) == 0) {
        DebugCursorEnabled = (DebugCursorEnabled == 0);
    }
    if (DebugCursorEnabled == 0) {
        return;
    }
    if ((PadPorts[1].maskB[BTN_SQUARE] & PadPorts[1].prev) == 0) {
        step = 0x10;
    } else if ((PadPorts[1].maskB[BTN_CIRCLE] & PadPorts[1].prev) != 0) {
        step = 1;
    } else {
        step = 8;
    }
    if ((PadPorts[1].maskB[BTN_LEFT] & PadPorts[1].prev) == 0) {
        DebugCursorX -= step;
        if ((s16)DebugCursorX < 0) {
            DebugCursorX = 0x13F;
        }
    } else if ((PadPorts[1].maskB[BTN_RIGHT] & PadPorts[1].prev) == 0) {
        DebugCursorX += step;
        if ((s16)DebugCursorX >= 0x140) {
            DebugCursorX = 0;
        }
    }
    if ((PadPorts[1].maskB[BTN_UP] & PadPorts[1].prev) == 0) {
        DebugCursorY -= step;
        if ((s16)DebugCursorY < 0) {
            DebugCursorY = 0xEF;
        }
    } else if ((PadPorts[1].maskB[BTN_DOWN] & PadPorts[1].prev) == 0) {
        DebugCursorY += step;
        if ((s16)DebugCursorY >= 0xF0) {
            DebugCursorY = 1;
        }
    }
    if ((PadPorts[1].maskB[BTN_L2] & PadPorts[1].prev) == 0) {
        u16 old = ScrollStepAcceleration;
        ScrollMinPosition += old;
        ScrollBlinkCounter++;
        if ((ScrollBlinkCounter & 0xF) == 0xF) {
            ScrollStepAcceleration = old * 2;
        }
    } else if ((PadPorts[1].maskB[BTN_L1] & PadPorts[1].prev) == 0) {
        u16 old = ScrollStepAcceleration;
        ScrollMinPosition -= old;
        ScrollBlinkCounter++;
        if ((ScrollBlinkCounter & 0xF) == 0xF) {
            ScrollStepAcceleration = old * 2;
        }
    } else {
        ScrollStepAcceleration = 1;
        ScrollBlinkCounter = 0;
    }
}

// 0x800905BC
/* Draw the debug cursor (see UpdateDebugCursor) while it is enabled: a red / grey gouraud crosshair of two 8 pixel lines at (DebugCursorX,
 * DebugCursorY) linked into the first ordering table slot, plus the text with x, y and the value ScrollMinPosition at (16, 16). */
void DrawDebugCursor(void)
{
    char buf[0x40];
    LineG3 *p;
    u16 x;
    u16 y;

    if (DebugCursorEnabled == 0) {
        return;
    }
    y = DebugCursorY;
    PRIM_TAKE(p, LineG3);
    x = DebugCursorX;
    *(u32 *)&p->r0 = 0xAAAAAA;
    *(u32 *)&p->r1 = 0xFF0000;
    *(u32 *)&p->r2 = 0xAAAAAA;
    p->y0 = y - 4;
    p->y1 = y;
    p->y2 = y + 4;
    p->x0 = x;
    p->x1 = x;
    p->x2 = x;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 0);
    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xAAAAAA;
    *(u32 *)&p->r1 = 0xFF0000;
    *(u32 *)&p->r2 = 0xAAAAAA;
    p->x0 = x - 4;
    p->y0 = y;
    p->x1 = x;
    p->y1 = y;
    p->x2 = x + 4;
    SetLineG3(p);
    p->y2 = y;
    OVL1_PRIM_LINK_AT(p, 0);
    sprintf(buf, ScrollDebugFormat, (s16)x, (s16)y, (s16)ScrollMinPosition);
    DrawText(1, 0x10, 0x10, buf);
}

// 0x800907A0
/* Reset the menu cursor state (MenuCursorState = 1, DpadDirection = 0) and remember the saved selection SavedSelection. */
void ResetMenuCursor(void)
{
    DpadDirection = 0;
    MenuCursorState = 1;
    SelectedEntry = SavedSelection;
}

// 0x800907CC
/* Decode the controller d-pad into a direction: 1 = up, 2 = left, 3 = right, 4 = down, 0 = none. */
int DecodeDpadDirection(void)
{
    switch (~PadHeldState[0] & 0xF00) {
    case 0x200:
        return 4;
    case 0x100:
        return 2;
    case 0x400:
        return 1;
    case 0x800:
        return 3;
    default:
        return 0;
    }
}

// 0x80090838
/* Screen 4 (options): in the idle state (MenuCursorState == 0) read the d-pad direction (DpadDirection) and step the selected entry
 * SelectedEntry through the six entries 0..5 with the two shoulder buttons (wrapping, click sound 0x56, state 3 = moving); run the debug
 * cursor; a confirm button (PadPorts[0].maskB[BTN_START], optionally saved through SelectPadLayout with the entry number and flag bit 0 of OptionsChangedBits)
 * or the other confirm / back buttons leave with state 6. State 7 returns to the main menu list (BuildScreenMenu(3)). */
void OptionsScreen(void)
{
    int st;

    IdleTimer = 0;
    if (ScreenState != 0) {
        return;
    }
    st = MenuCursorState;
    if (st != 0) {
        if (st == 7) {
            BuildScreenMenu(3);
            CurrentMenuEntry = 0;
            OrbitSpritesShown = 1;
        }
        return;
    }
    DpadDirection = DecodeDpadDirection();
    if ((PadPorts[0].maskB[BTN_LEFT] & PadButtons[0]) == 0) {
        PrevEntryIndex = SelectedEntry - 1;
        if ((s8)PrevEntryIndex < 0) {
            PrevEntryIndex = 5;
        }
        PlaySoundFlat(0x56);
        MenuCursorState = 3;
    } else if ((PadPorts[0].maskB[BTN_RIGHT] & PadButtons[0]) == 0) {
        PrevEntryIndex = SelectedEntry + 1;
        if ((s8)PrevEntryIndex == 6) {
            PrevEntryIndex = 0;
        }
        PlaySoundFlat(0x56);
        MenuCursorState = 3;
    }
    UpdateDebugCursor();
    if ((PadPorts[0].maskB[BTN_START] & PadButtons[0]) == 0 || (PadPorts[0].maskB[BTN_SELECT] & PadButtons[0]) == 0 || (PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0) {
        PlaySoundFlat(0x56);
        if ((PadPorts[0].maskB[BTN_START] & PadButtons[0]) == 0) {
            SelectPadLayout((u16)(s8)SelectedEntry);
            OptionsChangedBits |= 1;
        }
        MenuCursorState = 6;
    }
}

// 0x80090A3C
/* Draw the selection marker model (id 0x136, 64 units) at screen position (x, y) with depth z: rotation of -0x400 around x and
 * angle / 2 around z, colour taken from the table SelectionColours by the saved selection SelectedEntry. */
void DrawSelectionMarker(int x, int y, int z, int angle)
{
    s16 rot[3];
    Matrix mat;

    rot[0] = -ANGLE_QUARTER;
    rot[1] = 0;
    rot[2] = (s16)angle / 2;
    BuildRotationMatrix(rot, &mat);
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = z;
    DrawModelAtScreenPos((s16)x, (s16)y, 0x136, &mat, (u8 *)&SelectionColours[(s8)SelectedEntry], 0x40);
}

// 0x80090AF4
/* Draw a semi-transparent shade over the rectangle `box` (the highlight / drop shadow of a menu entry): a TILE linked into ordering
 * table slot 3 followed by a draw mode change. With `shadow` == 0 the rectangle is grown by 1 / 2 pixels horizontally and drawn
 * dark (colour 0x111111, blend mode 2), otherwise it is grown by 3 / 2 pixels and drawn with colour 0x800000 (blend mode 0).
 * The first two arguments are not used. */
void DrawMenuShade(int unused0, int unused1, const Rect *box, int shadow)
{
    Rect r;
    Ovl1Tile *tile;
    u32 *mode;
    u32 colour;
    u16 tpage;

    r.x = box->x;
    r.y = box->y;
    r.w = box->w;
    r.h = box->h;
    if ((u16)shadow == 0) {
        colour = 0x111111;
        tpage = GetTPage(1, 2, 0, 0) & 0xFFFF;
        r.x = r.x - 1;
        r.w = r.w + 2;
    } else {
        colour = 0x800000;
        tpage = GetTPage(1, 0, 0, 0) & 0xFFFF;
        r.x = r.x - 3;
        r.y = r.y - 2;
        r.w = r.w + 6;
        r.h = r.h + 4;
    }
    PRIM_TAKE(tile, Ovl1Tile);
    *(u32 *)&tile->r = colour;
    tile->x = r.x;
    tile->y = r.y;
    tile->w = r.w;
    tile->h = r.h;
    SetTile(tile);
    tile->code |= 2;
    OVL1_PRIM_LINK_AT(tile, 3);
    mode = (u32 *)(uptr)(u32)PrimitiveBufferCursor;
    PrimitiveBufferCursor += 0xC;
    PrimitiveCount++;
    SetDrawMode(mode, 0, 1, tpage, 0);
    OVL1_PRIM_LINK_AT(mode, 3);
}

// 0x80090CFC
/* Draw the leader line from a menu entry's box (x, y, w, h in `e`) to the point (x1, y2): two one pixel apart LINE_G3 strips, white
 * to light red to red, starting at the left edge (mode 1 and others), the right edge (mode 2) or the nearer edge (mode 0), running
 * horizontally to the middle between the start and x1 and then to (x1, y2); linked into ordering table slot 2. */
void DrawLeaderLine(const u16 *e, int x1, int y2, int mode)
{
    int start;
    int half;
    int ymid;
    u16 ex1 = x1;
    u16 ey2 = y2;
    LineG3 *p;

    if (mode == 1 || (mode != 0 && mode != 2)) {
        start = e[0];
    } else if (mode == 2) {
        start = e[0] + e[2];
    } else {
        int w = (s16)e[2];
        start = e[0] - 2;
        if ((s16)start + w < (s16)x1) {
            start = w + e[0];
        }
    }
    half = ((s16)ex1 - (s16)start) / 2;
    ymid = e[1] + (s16)e[3] / 2;

    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xFFFFFF;
    *(u32 *)&p->r1 = 0xFFAAAA;
    p->x0 = start;
    p->y0 = ymid - 1;
    p->x1 = start + half;
    p->y1 = ymid - 1;
    *(u32 *)&p->r2 = 0xFF4040;
    p->x2 = ex1;
    p->y2 = ey2;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 2);

    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xFFFFFF;
    *(u32 *)&p->r1 = 0xFFAAAA;
    *(u32 *)&p->r2 = 0xFF4040;
    p->x0 = start;
    p->y0 = ymid;
    p->x1 = start + half;
    p->y1 = ymid;
    p->x2 = ex1;
    p->y2 = ey2 + 1;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 2);
}

// 0x80090F70
/* Draw the options screen: the page title "<n>" (OptionsPageTitleFormat with the page SelectedEntry + 1) with its frame at the top, then the 12 option
 * boxes (records OptionBoxRecords): the text of every option (picked by the d-pad direction DpadDirection and the page from the tables
 * MenuTextIdRows / ButtonLayoutTable) is placed between the start and end point of its record, scaled by `progress` (ONE = at the end), aligned
 * by the record's mode, framed (DrawMenuShade, highlighted for the current option) and printed; with `draw` set the leader line to
 * the option's vertex of the model 0x136 is drawn too (DrawLeaderLine). Finally the footer text and the restored screen offset. */
void DrawOptionsScreen(int draw, int progress)
{
    const ModelEntry *model = (const ModelEntry *)(uptr)(u32)GetModelEntry(0x136);
    const s16 *vtxIdx = (const s16 *)P32_GET(model->arr6);
    const u16 *xy = (const u16 *)P32_GET(model->verts);
    const u16 *zt = (const u16 *)P32_GET(model->arr5);
    s16 rot[3];
    Matrix mat;
    char buf[0x20];
    Rect rect;
    Ovl1SVec sv;
    s32 sxy;
    s32 pp;
    const char *text;
    int i;
    int k;
    int x;
    int y;
    int flag;
    const Ovl1Slot16 *rec;

    rot[0] = -ANGLE_QUARTER;
    rot[1] = 0;
    rot[2] = 0;
    BuildRotationMatrix(rot, &mat);
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = (s16)ScrollMinPosition;
    PushMatrix();
    SetGeomOffset(0xA0, 0x8C);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    sprintf(buf, OptionsPageTitleFormat, P32_GET(OptionsPageTitleText), (s8)SelectedEntry + 1);
    MeasureText(0xFF, buf, &rect);
    rect.x = rect.x + 0x88;
    rect.y = rect.y + 0x1E - (((s16)progress * 15 * 2 + 0xA) >> 12);
    DrawMenuShade((int)(uptr)buf, 0xFF, &rect, 0);
    DrawText(0xFF, rect.x, rect.y, buf);
    text = P32_GET(OptionsItemText);
    for (i = 0; (s16)i < 12; i++) {
        switch (DpadDirection) {
        case 1:
        case 2:
            text = (const char *)(uptr)(u32)TextStrings[MenuTextIdRows[DpadDirection * 16 + i]];
            break;
        default:
            for (k = 0; (s16)k < 16; k++) {
                if ((s16)i == ButtonLayoutTable[(s8)SelectedEntry * 16 + k]) {
                    text = (const char *)(uptr)(u32)TextStrings[MenuTextIdRows[DpadDirection * 16 + k]];
                    break;
                }
            }
            break;
        }
        MeasureText(1, text, &rect);
        rec = &OptionBoxRecords[(s16)i];
        x = rec->x0 + (((s16)progress * (s16)(rec->x1 - rec->x0)) >> 12);
        y = rec->y0 + (((s16)progress * (s16)(rec->y1 - rec->y0)) >> 12);
        flag = 0;
        if (rec->mode == 1) {
            flag = 0;
        } else if (rec->mode == 0) {
            x = x - (s16)rect.w / 2;
            y = y - (s16)rect.h / 2;
        } else if (rec->mode == 2) {
            x = x - (u16)rect.w;
        }
        rect.x = x;
        rect.y = y;
        if ((s16)i < 5) {
            flag = (DpadDirection == MenuDpadDirections[(s16)i]);
        }
        DrawMenuShade((int)(uptr)text, 1, &rect, flag);
        DrawText(1, (s16)x, (s16)y, text);
        if ((u16)draw != 0) {
            rec = &OptionBoxRecords[(s16)i];
            k = vtxIdx[rec->vtx];
            sv.x = xy[k * 2];
            sv.y = xy[k * 2 + 1];
            (sv.z = zt[k]);
            RotTransPers(&sv, &sxy, &pp, &pp);
            DrawLeaderLine((const u16 *)&rect, (s16)sxy, (s16)(sxy >> 16), rec->mode);
        }
    }
    DrawText(1, 0x24, 0xD4, P32_GET(OptionsHintText));
    SetGeomOffset(0xA0, 0x78);
    PopMatrix();
}

// 0x800913F4
/* Draw the scroll bar marker: map the position `pos` between ScrollMinPosition and 0xCE4 onto the bar (ONE based fraction) and draw the
 * marker sprite of texture page 8 at x = 0x62 (DrawFlatSprite). */
void DrawScrollBarMarker(int pos)
{
    int base = (s16)ScrollMinPosition;
    int frac = (s16)((((s16)pos - base) << 12) / (0xCE4 - base));
    int y = ((frac * 39) >> 11) - 0x30;
    PolyFT4 *prim;
    TexRect *tex = GetTextureOffset(8);

    DrawFlatSprite(&prim, 0x62, y, tex + 0x11, WhiteRgb, OrbitSpriteDepth);
}

// 0x800914B4
/* Per frame update of the options / credits scroll animation (state MenuCursorState): the marker model (DrawSelectionMarker) and the scroll bar
 * (DrawScrollBarMarker) move between the positions ScrollMinPosition and 0xCE4 in steps of 0xE6 (ScrollBarPosition = current position):
 * 0 = idle (draws the page with DrawOptionsScreen(1, 0)), 1 = start moving down, 2 = moving down (back to idle at the top),
 * 3 = start moving up (state 5 follows), 5 = moving up with a rotating marker, 4 = moving back, 6 = moving to the end,
 * 7 = finished. Always ends with the debug cursor drawing (DrawDebugCursor). */
void UpdateScrollAnimation(void)
{
    int base;
    int q;

    switch (MenuCursorState) {
    case 1:
        MenuCursorState = 2;
        OrbitSpritesShown = 0;
        ScrollBarPosition = 0xCE4;
        DrawScrollBarMarker(0xCE4);
        break;
    case 2:
        ScrollBarPosition -= 0xE6;
        base = (s16)ScrollMinPosition;
        if (!(base < (s16)ScrollBarPosition)) {
            MenuCursorState = 0;
            ScrollBarPosition = base;
        }
        DrawSelectionMarker(0xA0, 0x8C, (s16)ScrollBarPosition, 0);
        DrawScrollBarMarker((s16)ScrollBarPosition);
        break;
    case 6:
        ScrollBarPosition += 0xE6;
        if ((s16)ScrollBarPosition >= 0xCE4) {
            MenuCursorState = 7;
            ScrollBarPosition = 0xCE4;
        }
        DrawSelectionMarker(0xA0, 0x8C, (s16)ScrollBarPosition, 0);
        DrawScrollBarMarker((s16)ScrollBarPosition);
        break;
    case 0:
        DrawSelectionMarker(0xA0, 0x8C, (s16)ScrollMinPosition, 0);
        DrawOptionsScreen(1, 0);
        break;
    case 3:
        MenuCursorState = 5;
        ScrollBarPosition = ScrollMinPosition;
        /* fall through */
    case 5:
        ScrollBarPosition += 0xE6;
        if ((s16)ScrollBarPosition >= 0xCE4) {
            ScrollBarPosition = 0xCE4;
            MenuCursorState = 4;
            SelectedEntry = PrevEntryIndex;
        }
        base = (s16)ScrollMinPosition;
        q = (s16)((((s16)ScrollBarPosition - base) << 12) / (0xCE4 - base));
        DrawSelectionMarker(0xA0, 0x8C, (s16)ScrollBarPosition, q);
        DrawOptionsScreen(0, q);
        break;
    case 4:
        ScrollBarPosition -= 0xE6;
        base = (s16)ScrollMinPosition;
        if (!(base < (s16)ScrollBarPosition)) {
            MenuCursorState = 0;
            ScrollBarPosition = base;
        }
        base = (s16)ScrollMinPosition;
        q = (((s16)ScrollBarPosition - base) << 12) / (0xCE4 - base);
        DrawSelectionMarker(0xA0, 0x8C, (s16)ScrollBarPosition, (s16)(0x2000 - q));
        DrawOptionsScreen(0, (s16)q);
        break;
    default:
        break;
    }
    DrawDebugCursor();
}

// 0x80091794
/* Leave the current screen (OpenSubMenu with state 2) as soon as any of the three 'back' buttons (masks PadPorts[0].maskB[BTN_START], PadPorts[0].maskB[BTN_TRIANGLE],
 * PadPorts[0].maskB[BTN_CROSS]) is pressed. */
void LeaveScreenOnBack(void)
{
    u16 pad = PadButtons[0];
    if ((PadPorts[0].maskB[BTN_START] & pad) == 0 || (PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0 || (PadPorts[0].maskB[BTN_CROSS] & PadButtons[0]) == 0) {
        OpenSubMenu(2);
    }
}

// 0x80091810
/* Input handling of the carousel screen: in states 1..3 the two shoulder-type buttons (masks PadPorts[0].maskB[BTN_LEFT] / PadPorts[0].maskB[BTN_RIGHT]) start turning
 * the carousel (state 1 / 2, click sound 0x56); in state 3 (idle) the 'back' button (PadPorts[0].maskB[BTN_TRIANGLE]) leaves with state 5, and the
 * 'select' buttons (PadPorts[0].maskB[BTN_CROSS] / PadPorts[0].maskB[BTN_START]) confirm the front item: sound 0x56, state 5, SetCurrentMessageId with the item number and
 * StartMusicByFlags(0x4000). */
void CarouselInput(void)
{
    int state = CarouselDirection;

    IdleTimer = 0;
    if (state < 4 && state != 0) {
        if ((PadPorts[0].maskB[BTN_LEFT] & PadButtons[0]) == 0) {
            CarouselDirection = 1;
            PlaySoundFlat(0x56);
        }
        if ((PadPorts[0].maskB[BTN_RIGHT] & PadButtons[0]) == 0) {
            CarouselDirection = 2;
            PlaySoundFlat(0x56);
        }
    }
    if (CarouselDirection != 3) {
        return;
    }
    if ((PadPorts[0].maskB[BTN_TRIANGLE] & PadButtons[0]) == 0) {
        CarouselDirection = 5;
        return;
    }
    if ((PadPorts[0].maskB[BTN_CROSS] & PadButtons[0]) != 0 && (PadPorts[0].maskB[BTN_START] & PadButtons[0]) != 0) {
        return;
    }
    PlaySoundFlat(0x56);
    CarouselDirection = 5;
    SetCurrentMessageId((u16)ItemOrder[(s16)CarouselIndex]);
    StartMusicByFlags(0x4000);
}

// 0x8009196C
/* Frame end of the front end: draw the sprite layer (DrawFrontEndBackdrop), wait for the GPU and the vblank, show the finished buffer
 * (PutDispEnv / PutDrawEnv), swap the two display buffers, send the ordering tables of the buffer that was just finished to the GPU
 * and clear the tables of the new drawing buffer, then point the primitive allocator (CurrentOrderingTable / 98 / 9C) at its main table. */
void EndFrontEndFrame(void)
{
    int i;
    OtBuf *ob;

    DrawFrontEndBackdrop();
    DrawSync(0);
    VSync(0);
    ResetRCnt(0xF2000001);
    PutDispEnv(P32_GET(DisplayedBuffer));
    PutDrawEnv(&P32_GET(DisplayedBuffer)->clipX);
    P32_SET(DisplayedBuffer, P32_GET(P32_GET(DisplayedBuffer)->next));
    P32_SET(DrawingBuffer, P32_GET(P32_GET(DrawingBuffer)->next));
    for (i = 0; i < 8; i++) {
        ob = (OtBuf *)(uptr)(u32)P32_GET(DisplayedBuffer)->slots[i];
        if (ob != 0) {
            DrawOTag(P32_GET(ob->ot) + ob->length - 1);
        }
        ob = (OtBuf *)(uptr)(u32)P32_GET(DrawingBuffer)->slots[i];
        if (ob != 0) {
            ClearOTagR(P32_GET(ob->ot), ob->length);
            ob->primCursor = ob->primStart;
        }
    }
    ob = (OtBuf *)(uptr)(u32)P32_GET(DrawingBuffer)->slots[4];
    PrimitiveBufferCursor = ob->primCursor;
    CurrentOrderingTable = (u32)(uptr)P32_GET(ob->ot);
    OtBufferSlot = 4;
    PrimitiveBufferEnd = ob->primEnd;
}

// 0x80091AE0
/* Draw the 3D object `obj` (position VECTOR at +0, rotation at +0x10, model header pointer at +0x34) when it is far enough in front
 * (z > 0x100): build the draw request from the model header (texture rectangles, vertex tables, faces) and the flags
 * (bit 0 = `bright` != 0, bit 1 = `dark` != 0), set the rotation / translation matrices and render it with DrawModelFaces. */
void DrawModelObject(Ovl1Obj *obj, u16 bright, u16 dark, const u8 *colour)
{
    Ovl1Model req;
    Matrix mat;
    const ModelEntry *hdr = P32_GET(obj->model);
    u32 flags = (bright != 0);

    if (dark != 0) {
        flags |= 2;
    }
    P32_SET(req.tex, (const TexRect *)P32_GET(hdr->unk));
    P32_SET(req.colour, colour);
    P32_SET(req.xy, (const u16 *)P32_GET(hdr->verts));
    P32_SET(req.z, (const u16 *)P32_GET(hdr->arr5));
    P32_SET(req.faces, (const Ovl1Face *)P32_GET(hdr->data));
    req.flags = flags;
    PushMatrix();
    if (obj->pos[2] > 0x100) {
        BuildRotationMatrix(obj->rot, &mat);
        TransMatrix(&mat, obj->pos);
        SetRotMatrix(&mat);
        SetTransMatrix(&mat);
        DrawModelFaces(&req);
    }
    PopMatrix();
}

// 0x80091BA8
/* Draw a model: for every face of the list (12 byte records, until one with bit 7 of flagA) transform its three or four vertices
 * (RotTransSV into camera space for the shading, RotNclip3 / 4 for the screen coordinates and the back face test); visible
 * faces get a flat shaded POLY_FT3 / FT4 (code 0x24 / 0x2C) whose colour comes from the angle between the face normal and the
 * direction to the light point LightPointX..DC: with a base colour (r->colour[0] != 0) the colour is lightened by the squared
 * and fourth power of the lighting factor, without one it is taken from the colour table LightBaseR.., optionally brightened /
 * darkened by r->flags. The primitive is linked into the ordering table at depth / 8. */
void DrawModelFaces(Ovl1Model *r)
{
    const Ovl1Face *face = P32_GET(r->faces);
    Ovl1SVec in[4];
    Ovl1SVec out[4];
    Vec3 e1;
    Vec3 e2;
    Vec3 cross;
    Vec3 nrm;
    Vec3 lnrm;
    s32 nclipP;
    s32 otz;
    s32 flag;
    long nclip;
    u8 col[4];
    int n;
    int i;
    int t;
    int sq;
    int sq2;
    int sq4;
    int dot;
    int R;
    int G;
    int B;
    const TexRect *tex;
    PolyFT4 *prim;

    do {
        n = (face->flagB & 1) ? 3 : 4;
        for (i = 0; i < n; i++) {
            in[i].x = P32_GET(r->xy)[face->idx[i] * 2];
            in[i].y = P32_GET(r->xy)[face->idx[i] * 2 + 1] - 0x18;
            (in[i].z = P32_GET(r->z)[face->idx[i]]);
            RotTransSV(&in[i], &out[i], &flag);
        }
        if (n == 4) {
            PolyFT4 *p;
            PRIM_TAKE(p, PolyFT4);
            prim = p;
            nclip = RotNclip4(&in[1], &in[0], &in[2], &in[3], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2, (s32 *)&p->x3, &nclipP,
                              &otz, &flag);
        } else {
            Ovl1PolyFT3 *p;
            PRIM_TAKE(p, Ovl1PolyFT3);
            prim = (PolyFT4 *)p;
            nclip = RotNclip3(&in[1], &in[0], &in[2], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2, &nclipP, &otz, &flag);
        }
        if (nclip > 0) {
            e1.x = out[0].x - out[1].x;
            e1.y = out[0].y - out[1].y;
            (e1.z = out[0].z - out[1].z);
            e2.x = out[2].x - out[1].x;
            e2.y = out[2].y - out[1].y;
            (e2.z = out[2].z - out[1].z);
            OuterProduct0(&e2, &e1, &cross);
            VectorNormal(&cross, &nrm);
            e1.x = LightPointX - out[0].x;
            e1.y = LightPointY - out[0].y;
            (e1.z = LightPointZ - out[0].z);
            VectorNormal(&e1, &lnrm);
            dot = ((nrm.x * lnrm.x) >> 12) + ((nrm.y * lnrm.y) >> 12) + ((nrm.z * lnrm.z) >> 12);
            t = (dot + ONE) >> 1;
            if (t > ONE) {
                t = ONE;
            } else if (t < 0) {
                t = 0;
            }
            sq = (t * t) >> 12;
            if (P32_GET(r->colour)[0] != 0) {
                int c0 = P32_GET(r->colour)[0];
                int c1 = P32_GET(r->colour)[1];
                int c2 = P32_GET(r->colour)[2];

                col[0] = c0 + ((c0 * sq) >> 12);
                col[1] = c1 + ((c1 * sq) >> 12);
                col[2] = c2 + ((c2 * sq) >> 12);
                sq2 = (sq * sq) >> 12;
                sq4 = (sq2 * sq2) >> 12;
                R = col[0] + ((c0 * sq4) >> 12);
                if (R >= 0x100) {
                    R = 0xFF;
                }
                col[0] = R;
                G = col[1] + ((c1 * sq4) >> 12);
                if (G >= 0x100) {
                    G = 0xFF;
                }
                col[1] = G;
                B = col[2] + ((c2 * sq4) >> 12);
                if (B >= 0x100) {
                    B = 0xFF;
                }
                col[2] = B;
            } else {
                sq2 = (sq * sq) >> 12;
                sq4 = (sq2 * sq2) >> 12;
                col[0] = LightBaseR + ((u32)(LightSquareR * sq) >> 12);
                col[1] = LightBaseG + ((u32)(LightSquareG * sq) >> 12);
                col[2] = LightBaseB + ((u32)(LightSquareB * sq) >> 12);
                col[0] = col[0] + ((u32)(LightQuarticR * sq4) >> 12);
                col[1] = col[1] + ((u32)(LightQuarticG * sq4) >> 12);
                col[2] = col[2] + ((u32)(LightQuarticB * sq4) >> 12);
                if (r->flags & 1) {
                    R = col[0] + LightBoostR;
                    if (R >= 0x100) {
                        R = 0xFF;
                    }
                    col[0] = R;
                    G = col[1] + LightBoostG;
                    if (G >= 0x100) {
                        G = 0xFF;
                    }
                    col[1] = G;
                    B = col[1] + LightBoostB;
                    if (B >= 0x100) {
                        B = 0xFF;
                    }
                    col[2] = B;
                }
                if (r->flags & 2) {
                    R = col[0] - LightBoostR;
                    if (R < 0x50) {
                        R = 0x50;
                    }
                    col[0] = R;
                    G = col[1] - LightBoostG;
                    if (G < 0x50) {
                        G = 0x50;
                    }
                    col[1] = G;
                    B = col[1] - LightBoostB;
                    if (B < 0x50) {
                        B = 0x50;
                    }
                    col[2] = B;
                }
            }
            tex = P32_GET(r->tex) + (face->tex & 0x1FFF);
            prim->r = col[0];
            prim->g = col[1];
            prim->b = col[2];
            prim->u0 = tex->u0;
            prim->v0 = tex->v0;
            prim->clut = tex->clut;
            prim->u1 = tex->u1;
            prim->v1 = tex->v1;
            prim->tpage = tex->tpage;
            prim->u2 = tex->u2;
            prim->v2 = tex->v2;
            prim->pad1E = 0;
            if (n == 4) {
                prim->u3 = tex->u3;
                prim->v3 = tex->v3;
                prim->pad26 = 0;
                prim->len = 9;
                prim->code = 0x2C;
            } else {
                prim->len = 7;
                prim->code = 0x24;
            }
            OVL1_PRIM_LINK_AT(prim, otz / 8);
        }
    } while (!((face++)->flagA & 0x80));
}

// 0x8009235C
/* Move menu entry i one step towards its resting place: slide f06 to 0 in steps of 10, grow f0A by a quarter of the spacing until it
 * reaches the spacing, then spin f10 away (+-0x100 depending on the entry parity, with a click sound when it wraps). Returns 1 when
 * the entry is at rest, 0 while it still moves. */
int SlideMenuEntryIn(int i)
{
    Ovl1Cursor *cur = &MenuCursors[i];
    int rest = 1;

    if (cur->slideX > 0) {
        cur->slideX = cur->slideX - 10;
        rest = 0;
    } else if (cur->slideX < 0) {
        cur->slideX = cur->slideX + 10;
        rest = 0;
    }
    cur = &MenuCursors[i];
    if (cur->depth < OrbitSpriteDepth) {
        cur->depth = cur->depth + OrbitSpriteDepth / 4;
        return 0;
    }
    if ((u16)(cur->rotY - 1) < 0xFF || (s16)cur->rotY >= 0xF01) {
        cur->rotY = 0;
        PlaySoundFlat(0x58);
    }
    cur = &MenuCursors[i];
    if (cur->rotY != 0) {
        cur->rotY = (i & 1) ? cur->rotY + 0x100 : cur->rotY - 0x100;
        rest = 0;
    }
    return rest;
}

// 0x8009248C
/* Animate entry i of a menu list while it flies out (screen state 2): spin its angle by 0x100 per frame until it reaches 0xC00 and
 * draw its sprite (DrawSprite3D) shrinking while it turns (the scale follows the angle); once the angle is 0xC00 let it drift
 * down by a twelfth of the list spacing per frame, scaling its horizontal offset, and finally draw it one last time in the
 * highlighted colour (HighlightColour). Returns 1 when the entry has finished, 0 while it moves. Fatal error in any other state. */
int FlyOutMenuEntry(int i)
{
    int rest = 1;
    TexRect *tex;
    Ovl1Cursor *cur;
    PolyFT4 *out;
    int a;
    int step;
    int d;
    int q;
    u8 colour[4];

    if (ScreenState != 2) {
        CORE_FAIL(FrontendSourceName, 0x1154);
    }
    tex = (TexRect *)GetTextureOffset(8);
    cur = &MenuCursors[i];
    if ((u32)((cur->angle & 0xFFF) - 0xB01) < 0x1FF) {
        cur->angle = 0xC00;
    }
    if ((s16)cur->angle != 0xC00) {
        cur->angle = cur->angle + 0x100;
        a = (s16)cur->angle;
        rest = 0;
        step = a - 0x800;
        if (step < 0) {
            step = a - 0x701;
        }
        DrawSprite3D(&out, &cur->slideX, MenuRotationAngles, tex + 0x12, WhiteRgb, (int)((u32)(step >> 8) << 26) >> 16, 0);
        return rest;
    }
    d = (s16)OrbitSpriteDepth / 12;
    cur->depth = cur->depth - d;
    if ((s16)d < (s16)cur->depth) {
        q = (s16)cur->depth / (s16)d;
        if (q != 0) {
            cur->posX = (s16)cur->posX - (s16)cur->posX / q;
        }
        DrawSprite3D(&out, &cur->slideX, MenuRotationAngles, tex + 0x12, WhiteRgb, ONE, 0);
        return 0;
    }
    colour[0] = HighlightColour[0];
    colour[1] = HighlightColour[1];
    colour[2] = HighlightColour[2];
    colour[3] = HighlightColour[3];
    cur->depth = 0;
    cur->posX = 0;
    DrawSprite3D(&out, &cur->slideX, MenuRotationAngles, tex + 0x12, colour, ONE / 2, 1);
    return rest;
}

// 0x80092710
/* Advance the rotation angle of menu entry i by 1/16 turn; returns non-zero while it is in the upper half-turn window (0xB01..0xCFF). */
int AdvanceEntryRotation(int i)
{
    MenuCursors[i].angle += ONE / 16;
    return (u32)((MenuCursors[i].angle & 0xFFF) - 0xB01) < 0x1FF;
}

// 0x80092748
/* Step the rotation of menu entry i: when it reaches the 0x701..0x8FF window snap it to 0x800, play sound 0x58 and return 1; otherwise advance by 1/16 turn and return 0. */
int StepEntryRotation(int i)
{
    u16 a = MenuCursors[i].angle;
    if ((u32)((a & 0xFFF) - 0x701) < 0x1FF) {
        MenuCursors[i].angle = 0x800;
        PlaySoundFlat(0x58);
        return 1;
    }
    MenuCursors[i].angle = a + ONE / 16;
    return 0;
}

// 0x800927C4
/* Advance the frame tick counter by 2, flush the sound queue and update the screen timer. */
void AdvanceFrontEndTick(void)
{
    VoiceTickCounter[0] += 2;
    UpdateVoices();
    UpdateChannels();
}

// 0x80092800
/* Draw the text of the current menu entry CurrentMenuEntryText as 3D letters: the width of the text (sum of the letter widths LetterWidths, a
 * space is 0x1E, plus 4 per letter) centres it on the entry's position; every letter model (GetModelEntry) is rotated with the
 * entry's rotation and drawn with DrawModelObject (the selected entry is drawn bright, in the select states 5 / 6 with the blinking
 * colour tables). For the selected entry in state 0xA with some device results (GetCurrentMessageId == 2 / 3) the flat text is
 * printed instead (DrawCentredText) and the cursor advances by 0xE. */
void DrawMenuEntryText(void)
{
    Ovl1Cursor *cur = &MenuCursors[CurrentMenuEntryText];
    int selected = (CurrentMenuEntryText == CurrentMenuEntry);
    int blink = 0;
    int width = 0;
    int i;
    int len;
    Ovl1SVec vec;
    Ovl1SVec outv;
    u8 mat[0x20];
    Ovl1Obj obj;
    u8 c;
    const u8 *colour;

    if (OptionSliderMax != 0) {
        blink = ((s8)cur->len * (s16)OptionSliderValue) / OptionSliderMax;
    }
    len = (s8)cur->len;
    for (i = 0; i < len; i++) {
        c = ToUpperCase(P32_GET(MenuCursors[CurrentMenuEntryText].text)[i]);
        if (c == ' ') {
            width += 0x1E;
        } else {
            width = LetterWidths[c] + width + 4;
        }
        len = (s8)MenuCursors[CurrentMenuEntryText].len;
    }
    cur = &MenuCursors[CurrentMenuEntryText];
    obj.rot[0] = cur->angle;
    obj.rot[1] = cur->rotY;
    obj.rot[2] = cur->rotZ;
    BuildRotationMatrix(&cur->angle, mat);
    vec.x = -((u16)width >> 1);
    vec.y = 0;
    (vec.z = 0);
    if ((GetCurrentMessageId() == 2 || GetCurrentMessageId() == 3) && CurrentScreen == 0xA) {
        if (selected) {
            SetFontWindowColour(0xFF, MenuSelTextColourR, MenuSelTextColourG, MenuSelTextColourB);
        } else {
            SetFontWindowColour(0xFF, MenuTextColourR, MenuTextColourG, MenuTextColourB);
        }
        FontWindowSwitchEnabled = 0;
        DrawCentredText((s16)MenuTextY, P32_GET(MenuCursors[CurrentMenuEntryText].text));
        FontWindowSwitchEnabled = 1;
        SetFontWindowColour(0xFF, 0x80, 0x80, 0x80);
        MenuTextY += 0xE;
        return;
    }
    len = (s8)MenuCursors[CurrentMenuEntryText].len;
    for (i = 0; i < len; i++) {
        c = ToUpperCase(P32_GET(MenuCursors[CurrentMenuEntryText].text)[i]);
        if (c == ' ') {
            vec.x += 0x1E;
        } else {
            ApplyMatrixSV(mat, &vec, &outv);
            cur = &MenuCursors[CurrentMenuEntryText];
            obj.pos[0] = cur->slideX + outv.x;
            obj.pos[1] = cur->posX + outv.y;
            obj.pos[2] = cur->depth + outv.z;
            vec.x = vec.x + LetterWidths[c] + 4;
            P32_SET(obj.model, GetModelEntry(c));
            if (selected && (u16)(ScreenState - 5) < 2) {
                colour = (blink > 0) ? CursorBlinkColourA : CursorBlinkColourB;
                blink--;
            } else {
                colour = CursorColour;
            }
            if (P32_GET(obj.model) != 0) {
                DrawModelObject(&obj, selected, MenuCursors[CurrentMenuEntryText].modelIdx, colour);
            }
        }
        len = (s8)MenuCursors[CurrentMenuEntryText].len;
    }
}

// 0x80092CF0
/* Attach the pending text PendingText to the current menu entry (CurrentMenuEntry): store the pointer and its length, set the entry angle
 * to 0x400, clear the pending text and play sound 0x58. Fatal error when no text is pending. */
void AttachPendingText(void)
{
    char *text;
    int len = 0;

    MenuCursors[CurrentMenuEntry].angle = 0x400;
    if (P32_GET(PendingText) == 0) {
        CORE_FAIL(FrontendSourceName, 0x1272);
    }
    text = P32_GET(PendingText);
    P32_SET(MenuCursors[CurrentMenuEntry].text, text);
    if (*text != 0) {
        while (*++text != 0) {
            len++;
        }
        len++;
    }
    MenuCursors[CurrentMenuEntry].len = len;
    P32_SET(PendingText, 0);
    PlaySoundFlat(0x58);
}

// 0x80092E14
/* Per frame update of the menu list screens: for the `count` entries run the update of the current screen state ScreenState
 * (1 = slide in SlideMenuEntryIn, 2 = FlyOutMenuEntry, 3 / 6 = StepEntryRotation, 4 / 7 = AdvanceEntryRotation, the last three only for the
 * selected entry CurrentMenuEntry), drawing each entry (DrawMenuEntryText) on the scratchpad stack. When an entry update reports completion
 * the screen advances: state 3 builds the next list (BuildScreenMenu), 5 -> 3 / 7 -> 6 after AttachPendingText, 6 -> 5, anything
 * else back to 0. Finishes with the frame end (EndFrontEndFrame) and the tick update (AdvanceFrontEndTick). */
void UpdateMenuListScreens(int unused, int count, int flag)
{
    int i;
    int done = 0;

    BackdropActive = flag;
    for (i = 0; i < (u16)count; i++) {
        switch ((s16)(ScreenState - 1)) {
        case 0:
            done = SlideMenuEntryIn(i);
            break;
        case 1:
            if (i == CurrentMenuEntry) {
                done = FlyOutMenuEntry(i);
            }
            break;
        case 2:
        case 5:
            if (i == CurrentMenuEntry) {
                done = StepEntryRotation(i);
            }
            break;
        case 3:
        case 6:
            if (i == CurrentMenuEntry) {
                done = AdvanceEntryRotation(i);
            }
            break;
        default:
            break;
        }
        CurrentMenuEntryText = i;
        PLAT_STACK_ENTER();
        DrawMenuEntryText();
        PLAT_STACK_LEAVE();
    }
    if ((u16)done != 0) {
        switch (ScreenState) {
        case 2:
            BuildScreenMenu(PendingScreenMenu);
            break;
        case 4:
            AttachPendingText();
            ScreenState = 3;
            break;
        case 6:
            ScreenState = 5;
            break;
        case 7:
            AttachPendingText();
            ScreenState = 6;
            break;
        default:
            ScreenState = 0;
            break;
        }
    }
    EndFrontEndFrame();
    AdvanceFrontEndTick();
}

// 0x80093020
/* Mark the screen as entered (BackdropActive = 1), run EndFrontEndFrame and advance the tick counter (AdvanceFrontEndTick). */
void EnterScreen(void)
{
    BackdropActive = 1;
    EndFrontEndFrame();
    AdvanceFrontEndTick();
}

// 0x80093054
/* Open a sub menu: store the selection a, play sound 0x59 and switch the screen state ScreenState to 2. */
void OpenSubMenu(int a)
{
    PendingScreenMenu = a;
    PlaySoundFlat(0x59);
    ScreenState = 2;
}

// 0x80093088
/* Build the menu of screen `screen`: find its entry in the screen table ScreenTable (an unknown id just clears ScreenState and returns), then
 * for every item create the cursor record MenuCursors[i] (text pointer, text length, start position and angle), the text coming from the
 * language table TextStrings, from LanguageTextBuffer or, for ids 0..6 with bit 15 set, from the device (DeviceOps->getText). */
void BuildScreenMenu(int screen)
{
    int idx;
    int i;
    Ovl1Screen *e;
    Ovl1Cursor *cur;

    for (idx = 0; idx < 5; idx++) {
        if (ScreenTable[idx].id == screen) {
            break;
        }
    }
    CurrentScreen = screen;
    if (idx >= 5) {
        ScreenState = 0;
        return;
    }
    e = &ScreenTable[idx];
    ScreenState = 1;
    CurrentMenuEntry = 0;
    OrbitSpriteDepth = e->spacing;
    for (i = 0; i < (s16)e->count; i++) {
        u16 id = P32_GET(ScreenTable[idx].items)[i];
        char *text;
        int len = 0;

        cur = &MenuCursors[i];
        if (id & 0x8000) {
            id &= 0x7FFF;
            if (id < 7) {
                P32_SET(cur->text, P32_GET(P32_GET(DeviceOps)->getText)(id));
            } else {
                P32_SET(cur->text, (char *)LanguageTextBuffer + id * 0x80);
            }
        } else {
            P32_SET(cur->text, (char *)(uptr)(u32)TextStrings[id]);
        }
        text = P32_GET(cur->text);
#ifdef PLATFORM_PC
        fprintf(stderr, "[dbg] screen %d item %d id=0x%x text=[%s]\n", screen, i, P32_GET(ScreenTable[idx].items)[i], text);
#endif
        if (*text != 0) {
            while (*++text != 0) {
                len++;
            }
            len++;
        }
        cur->len = len;
        cur->modelIdx = 0;
        cur->slideX = 0x50 + 0x28 * i;
        if ((i & 1) == 0) {
            cur->slideX = -(0x50 + 0x28 * i);
        }
        cur->angle = 0x800;
        cur->posX = ScreenTable[idx].xbase + 0x3C * i;
        cur->depth = -(OrbitSpriteDepth * (i + 1));
        cur->rotY = (i & 1) ? 0xC20 : 0x3E0;
        cur->rotZ = 0;
    }
}

// 0x800932D8
/* Draw a flat textured sprite (POLY_FT4, code 0x2C): take a primitive from the buffer, fill the quad at (x, y) with the size of the texture
 * rectangle `tex` (u0, v0 at 0/1, u1 at 4, v1 at 9, clut at 2, tpage at 6), tint `rgb`, link it into the ordering table at depth / 32
 * (no bounds check on the low side) and store the primitive pointer in *out. Returns `out`. */
PolyFT4 **DrawFlatSprite(PolyFT4 **out, int x, int y, const TexRect *tex, const u8 *rgb, int depth)
{
    PolyFT4 *p;
    int w = (u8)(tex->u1 - tex->u0 + 1);
    int h = (u8)(tex->v2 - tex->v0 + 1);
    int slot;

    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex->u0;
    p->v0 = tex->v0;
    p->u1 = tex->u0 + (tex->u1 - tex->u0 + 1);
    p->v1 = tex->v0;
    p->u2 = tex->u0;
    p->v2 = tex->v0 + (tex->v2 - tex->v0 + 1);
    p->u3 = tex->u0 + (tex->u1 - tex->u0 + 1);
    p->v3 = tex->v0 + (tex->v2 - tex->v0 + 1);
    p->clut = tex->clut;
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->tpage = tex->tpage;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->r = rgb[0];
    p->g = rgb[1];
    p->b = rgb[2];
    p->len = 9;
    p->code = 0x2C;
    slot = (s16)depth / 32;
    if (slot >= 0x400) {
        slot = 0x3FF;
    }
    OVL1_PRIM_LINK_AT(p, slot);
    *out = p;
    return out;
}

// 0x800934D0
/* Draw a textured quad of the texture rectangle `tex` as a 3D sprite: its size (in texture pixels, scaled by `scale` / ONE, or
 * divided by it when `mode` is non-zero) gives the corners of a rectangle around the origin (SpriteCorners), which is rotated by
 * `rot` and moved to `pos` with the GTE (BuildRotationMatrix + RotTransPers4); the quad is a semi-transparent POLY_FT4 (code 0x2E) with the
 * colour word of `rgb`, linked into the ordering table at depth / 8 + 1. In mode != 0 the texture rectangle is shrunk to the
 * scaled size around its centre, otherwise the whole rectangle is used. The primitive pointer is returned in *out. */
void DrawSprite3D(PolyFT4 **out, const s16 *pos, const void *rot, const TexRect *tex, const u8 *rgb, int scale, u16 mode)
{
    s32 vec[3];
    Matrix mat;
    s32 sink0;
    s32 sink1;
    PolyFT4 *p;
    int w = tex->u1 - tex->u0;
    int h = tex->v2 - tex->v0;
    int sw;
    int sh;
    long otz;

    vec[0] = pos[0];
    vec[1] = pos[1];
    vec[2] = pos[2];
    if (mode != 0) {
        sw = (int)((u16)w << 12) / (s16)scale;
        sh = (int)((u16)h << 12) / (s16)scale;
    } else {
        sw = (u32)((u16)w * (s16)scale) >> 12;
        sh = (u32)((u16)h * (s16)scale) >> 12;
    }
    SpriteCorners[0] = -sw;
    SpriteCorners[4] = sw;
    SpriteCorners[8] = -sw;
    SpriteCorners[12] = sw;
    SpriteCorners[1] = -sh;
    SpriteCorners[5] = -sh;
    SpriteCorners[9] = sh;
    SpriteCorners[13] = sh;
    PushMatrix();
    TransMatrix(&mat, vec);
    SetTransMatrix(&mat);
    BuildRotationMatrix(rot, &mat);
    SetRotMatrix(&mat);
    PRIM_TAKE(p, PolyFT4);
    otz = RotTransPers4(&SpriteCorners[4], &SpriteCorners[0], &SpriteCorners[8], &SpriteCorners[12], (s32 *)&p->x1, (s32 *)&p->x0,
                        (s32 *)&p->x2, (s32 *)&p->x3, &sink0, &sink1);
    *(u32 *)&p->r = *(const u32 *)rgb;
    if (mode != 0) {
        int dw = ((u16)w - (u16)sw) >> 1;
        int dh = ((u16)h - (u16)sh) >> 1;

        p->u0 = tex->u0 + dw;
        p->v0 = tex->v0 + dh;
        p->u1 = tex->u1 - dw;
        p->v1 = tex->v1 + dh;
        p->u2 = tex->u2 + dw;
        p->v2 = tex->v2 - dh;
        p->u3 = tex->u3 - dw;
        p->v3 = tex->v3 - dh;
        p->clut = tex->clut;
        p->tpage = tex->tpage;
    } else {
        p->u0 = tex->u0;
        p->v0 = tex->v0;
        p->clut = tex->clut;
        p->u1 = tex->u1;
        p->v1 = tex->v1;
        p->tpage = tex->tpage;
        p->u2 = tex->u2;
        p->v2 = tex->v2;
        p->pad1E = 0;
        p->u3 = tex->u3;
        p->v3 = tex->v3;
        p->pad26 = 0;
    }
    p->len = 9;
    p->code = 0x2E;
    OVL1_PRIM_LINK_AT(p, (otz / 8) + 1);
    PopMatrix();
    *out = p;
}

// 0x80093878
/* Search the palette cache PaletteCache for the CLUT id; returns its row index or 0xFF when it is not cached. */
u8 FindPaletteInCache(u16 clut)
{
    u8 i;
    for (i = 0; i < PaletteCacheRows; i++) {
        if (PaletteCache[i * 257] == clut) {
            return i;
        }
    }
    return 0xFF;
}

// 0x800938E0
/* Return the cache row of a CLUT id; when it is not cached yet, store its id and the 256 colours of `pal` in a new row (fatal error when all 4 rows are used). */
u8 GetPaletteCacheRow(u16 clut, u16 *pal)
{
    u8 idx = FindPaletteInCache(clut);
    u16 i;
    if (idx == 0xFF) {
        if (PaletteCacheRows >= 4) {
            CORE_FAIL(FrontendSourceName, 0x143F);
        }
        PaletteCache[PaletteCacheRows * 257] = clut;
        for (i = 0; i < 256; i++) {
            PaletteCache[PaletteCacheRows * 257 + 1 + i] = pal[i];
        }
        idx = PaletteCacheRows;
        PaletteCacheRows++;
    }
    return idx;
}

// 0x80093A04
/* Re-upload every used palette of texture set `set` to VRAM, passing each colour through ScaleColour (colour adjustment, e.g. fade / tint). */
void ReuploadTexturePalettes(int set)
{
    TexSlot *ts = &TextureSets[set];
    u8 n;
    for (n = 0; n < 14; n++) {
        VramEntry *e = &ts->entriesB[n];
        Rect *r = &e->rect;
        if (e->state != 6) {
            u16 *row;
            s16 k;
            StoreImage(r, PaletteBuffer);
            DrawSync(0);
            row = &PaletteCache[(GetPaletteCacheRow(GetClut(r->x, r->y), PaletteBuffer) & 0xFF) * 257];
            for (k = 0; k < 256; k++) {
                PaletteBuffer[k] = row[k + 1];
                ScaleColour(&PaletteBuffer[k]);
            }
            LoadImage(r, PaletteBuffer);
            DrawSync(0);
        }
    }
}

// 0x80093B68
/* Reset the item order table ItemOrder (7 entries) and count the enabled items (mask 0x20 -> item 5) into EnabledItemCount. */
void ResetItemOrder(void)
{
    int i;
    for (i = 6; i >= 0; i--) {
        ItemOrder[i] = 1;
    }
    EnabledItemCount = 0;
    for (i = 0; i < 7; i++) {
        if ((0x20 >> i) & 1) {
            ItemOrder[EnabledItemCount++] = i;
        }
    }
}

// 0x80093BEC
/* Return the text pointer (TextStrings table) of menu item i, translated through the local item order table ItemOrderTable. */
u32 GetMenuItemText(u16 i)
{
    u16 tab[7];
    tab[0] = ItemOrderTable[0];
    tab[1] = ItemOrderTable[1];
    tab[2] = ItemOrderTable[2];
    tab[3] = ItemOrderTable[3];
    tab[4] = ItemOrderTable[4];
    tab[5] = ItemOrderTable[5];
    tab[6] = ItemOrderTable[6];
    return TextStrings[tab[i]];
}

// 0x80093C64
/* Return the icon / model id of menu item i from the local table ItemIconTable. */
u16 GetMenuItemIcon(u16 i)
{
    u16 tab[7];
    tab[0] = ItemIconTable[0];
    tab[1] = ItemIconTable[1];
    tab[2] = ItemIconTable[2];
    tab[3] = ItemIconTable[3];
    tab[4] = ItemIconTable[4];
    tab[5] = ItemIconTable[5];
    tab[6] = ItemIconTable[6];
    return tab[i];
}

// 0x80093CC8
/* Draw one 3D menu item: build the rotation matrix and the shading colours from its position (a0), draw the model, and for the selected item (flag, state 3) remember it and print its name centred at y = 0xC0. */
void DrawMenuItem3D(int a0, u16 a1, int a2, int a3, int unused, u16 ang, u16 flag)
{
    u8 col[3];          /* 0x78 */
    u8 colA[3];
    u8 colB[3];
    s32 vecA[3];
    s32 vecB[3];
    s32 vecC[3];
    u16 rot[4];
    Matrix mat;
    Rect box;
    int pos = (s16)a0;
    int s;

    rot[0] = CarouselRotation[0];
    rot[1] = CarouselRotation[1];
    rot[2] = CarouselRotation[2];
    rot[3] = CarouselRotation[3];
    if (flag != 0) {
        col[0] = 0x96;
        col[1] = 0x96;
        col[2] = 0x96;
    } else {
        colA[0] = colA[1] = colA[2] = 0x50;
        colB[0] = colB[1] = colB[2] = 0x14;
        LoadAverageCol(colA, colB, ONE - pos, pos, col);
    }
    vecA[0] = vecA[1] = vecA[2] = 0x2AA;
    vecB[0] = vecB[1] = vecB[2] = 0x200;
    LoadAverage12(vecA, vecB, ONE - pos, pos, vecC);
    rot[1] = ang;
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = pos / 16 + 0x100;
    BuildRotationMatrix(rot, &mat);
    ScaleMatrixL(&mat, vecC);
    DrawModelAtScreenPos((s16)a2, (s16)a3, GetMenuItemIcon(a1), &mat, col, 0x40);
    if (flag != 0 && CarouselDirection == 3) {
        u32 str;
        for (s = 0; s < 7; s++) {
            if (ItemOrder[s] == a1) {
                CarouselIndex = s;
            }
        }
        str = GetMenuItemText(a1);
        MeasureText(0xFF, (void *)(uptr)(u32)str, &box);
        DrawText(0xFF, (s16)(0xA0 - box.w / 2), 0xC0, (void *)(uptr)(u32)str);
    }
}

// 0x80093F18
/* Place menu item `a1` on the rotating carousel: compute its angle from the scroll offset a2 and the item spacing, derive screen x / y with the sine table, then draw it (DrawMenuItem3D). */
void PlaceCarouselItem(int unused, u16 a1, int a2, int a3)
{
    int t2;
    int per;
    int t3;
    int ang;
    int sn;
    int cs;
    int x;
    int y;
    s16 p2 = a2;

    CarouselSpinAngle = (CarouselSpinAngle + 6) & 0xFFF;
    t2 = CarouselSpinAngle;
    per = ONE / EnabledItemCount;
    t3 = p2 / 256;
    ang = (((per * t3) & 0xFFF) + (per * (a2 & 0xFF)) / 256) & 0xFFF;
    ang = ONE - ang;
    sn = SineTable[ang & 0xFFF];
    cs = SineTable[((s16)ang + ANGLE_QUARTER) & 0xFFF];
    x = ONE - (cs + ONE) / 2;
    y = (cs * 30) / ONE + (s16)a3;
    DrawMenuItem3D((s16)x, a1, 0xA0 + (sn * 120) / ONE, (s16)y, 0, t2, t3 == 0);
}

// 0x80094080
/* Carousel scrolling: from the current scroll position a0 and the requested step a1 find the item that will be at the front and return the (negated) distance to snap to; stores the new front item in CarouselIndex. */
s16 GetCarouselSnapDistance(int a0, int a1)
{
    int step = ONE / EnabledItemCount;
    int q0 = (s16)a0 / step;
    int r0 = (s16)a0 % step;
    int ang = (a0 + a1) & 0xFFF;
    int q1 = ang / step;
    int r1 = ang % step;
    int s0;
    int s1;
    int s5;
    int v;
    int pick;

    if (r0 == 0) {
        return -ang;
    }
    if (r1 == 0) {
        pick = ((s16)q1 < EnabledItemCount) ? q1 : 0;
        CarouselIndex = pick;
        return ang;
    }
    s0 = (s16)q0;
    if (s0 == (s16)q1) {
        return -ang;
    }
    if (GetAngleDifference(ang, (s16)(s0 * step)) < 0) {
        s5 = -GetAngleDifference(ang, (s16)(s0 * (ONE / EnabledItemCount)));
    } else {
        s5 = GetAngleDifference(ang, (s16)(s0 * (ONE / EnabledItemCount)));
    }
    s1 = (s16)q1;
    if (GetAngleDifference(ang, (s16)(s1 * (ONE / EnabledItemCount))) < 0) {
        v = -GetAngleDifference(ang, (s16)(s1 * (ONE / EnabledItemCount)));
    } else {
        v = GetAngleDifference(ang, (s16)(s1 * (ONE / EnabledItemCount)));
    }
    pick = ((s16)s5 < (s16)v) ? q0 : q1;
    CarouselIndex = pick;
    return (s16)pick * (ONE / EnabledItemCount);
}

// 0x80094440
/* Move the carousel one animation step (direction CarouselDirection: 1 = right, 2 = left, +-0x10 per frame) and wrap the position; switches to state 3 when an item boundary is reached. */
s16 StepCarousel(int a)
{
    int d;
    if (CarouselDirection == 1) {
        d = 0x10;
    } else if (CarouselDirection == 2) {
        d = -0x10;
    } else {
        d = 0;
    }
    CarouselYOffset = d;
    a += d;
    if ((s16)a < 0) {
        a += EnabledItemCount << 8;
    }
    if ((s16)a >= (EnabledItemCount << 8)) {
        a -= EnabledItemCount << 8;
    }
    if ((a & 0xFF) == 0) {
        CarouselDirection = 3;
    }
    return a;
}

// 0x800944DC
/* Carousel state machine: state 0 picks the start item, 4 = slide in, 5 = slide out, 1/2 = turning; then draws every item. */
void CarouselStateMachine(void)
{
    u16 i = 0;
    int s0;

    if (CarouselDirection == 0) {
        u16 r = GetCurrentMessageId();
        if (EnabledItemCount > 0) {
            do {
                if (r == ItemOrder[i]) {
                    CarouselPosition = (EnabledItemCount - i) << 8;
                }
                i++;
            } while (i < EnabledItemCount);
        }
        CarouselSlidePos = -0x32;
        CarouselDirection = 4;
    }
    if (CarouselDirection == 4) {
        if (CarouselSlidePos + 0xB < 0xA0) {
            CarouselSlidePos = CarouselSlidePos + 0xB;
        } else {
            CarouselIndex = 0;
            CarouselSlidePos = 0xA0;
            CarouselDirection = 3;
        }
    } else if (CarouselDirection == 5) {
        if (CarouselSlidePos + 0xB < 0x136) {
            CarouselSlidePos = CarouselSlidePos + 0xB;
        } else {
            CurrentScreen = 0xD;
            CarouselDirection = 0;
        }
    } else if (CarouselDirection == 1 || CarouselDirection == 2) {
        CarouselPosition = StepCarousel(CarouselPosition);
    }
    i = 0;
    s0 = CarouselPosition;
    if (EnabledItemCount > 0) {
        do {
            s0 = s0 % (EnabledItemCount << 8);
            PlaceCarouselItem(0, ItemOrder[i], (s16)s0, CarouselSlidePos);
            i++;
            s0 += 0x100;
        } while (i < EnabledItemCount);
    }
}

// 0x80094734
/* If no button of the mask is pressed: play sound 0x56, enter the memory card screen and set the 'card screen active' flags. */
void EnterCardScreenOnButton(void)
{
    if ((PadPorts[0].maskB[BTN_START] & PadButtons[0]) == 0) {
        PlaySoundFlat(0x56);
        BuildScreenMenu(2);
        OrbitSpritesShown = 1;
        CardStatusScreenDone = 1;
    }
}

// 0x80094794
/* Print the status text of one memory card slot at line x (no card, not formatted, ... depending on the result code `a3`). */
void PrintCardSlotStatus(int x, u16 kind, int a2, int a3)
{
    char buf[0x68];
    if (kind == 0) {
        sprintf(buf, P32_GET(CardAbsentFormat), a2, a3);
    } else if (a3 & 0x8000) {
        sprintf(buf, P32_GET(CardFlaggedFormat), a2, a3);
    } else if ((u16)a3 == 0) {
        sprintf(buf, P32_GET(CardResult0Format), a2, 0);
    } else if ((u16)a3 == 1) {
        sprintf(buf, P32_GET(CardResult1Format), a2, 1);
    } else {
        sprintf(buf, P32_GET(CardResultOtherFormat), a2, (u16)a3);
    }
    DrawCentredText((s16)x, buf);
}

// 0x80094854
/* Memory card status screen: poll both ports, read their results, leave to the error screen on a card error, otherwise print the status of both slots and the screen labels. */
void CardStatusScreen(void)
{
    char buf[0x90];
    u16 s0;
    u16 s1;

    if (CardStatusScreenDone == 0) {
        if (CardStatusInitPending != 0) {
            CardSlotCooldown[0] = 0;
            CardSlotCooldown[1] = 0;
            CardPresenceBits = 0;
            CardPresenceBits = (u16)P32_GET(P32_GET(DeviceOps)->status)(0) != 0;
            s1 = CardPresenceBits;
            CardPresenceBits = ((u16)P32_GET(P32_GET(DeviceOps)->status)(1) != 0) ? (s1 | 2) : s1;
            DisableFrameTimerEvent();
            CardReadResult0 = (u16)P32_GET(P32_GET(DeviceOps)->read)(0, TextStrings[0]);
            CardReadResult1 = (u16)P32_GET(P32_GET(DeviceOps)->read)(1, TextStrings[0]);
            EnableFrameTimerEvent();
            if ((CardPresenceBits & 1) && (CardReadResult0 >= 2 || (CardReadResult0 & 0x8000))) {
                CardStatusScreenDone = 1;
                BuildScreenMenu(2);
                return;
            }
            if ((CardPresenceBits & 2) && (CardReadResult1 >= 2 || (CardReadResult1 & 0x8000))) {
                CardStatusScreenDone = 1;
                BuildScreenMenu(2);
                return;
            }
            CardStatusInitPending = 0;
        }
        OrbitSpritesShown = 0;
        IdleTimer = 0;
        s0 = CardPresenceBits;
        PollCardPorts(1);
        if (((CardPresenceBits ^ s0) & 1) != 0) {
            CardSlotCooldown[0] = 10;
        }
        if (((CardPresenceBits ^ s0) & 2) != 0) {
            CardSlotCooldown[1] = 10;
        }
        if (CardSlotCooldown[0] == 1) {
            DisableFrameTimerEvent();
            CardReadResult0 = (u16)P32_GET(P32_GET(DeviceOps)->read)(0, TextStrings[0]);
            EnableFrameTimerEvent();
        }
        if (CardSlotCooldown[1] == 1) {
            DisableFrameTimerEvent();
            CardReadResult1 = (u16)P32_GET(P32_GET(DeviceOps)->read)(1, TextStrings[0]);
            EnableFrameTimerEvent();
        }
        if (CardSlotCooldown[0] > 0) {
            CardSlotCooldown[0]--;
        }
        if (CardSlotCooldown[1] > 0) {
            CardSlotCooldown[1]--;
        }
        if (CardSlotCooldown[0] == 0) {
            PrintCardSlotStatus(0x91, CardPresenceBits & 1, (int)(uptr)P32_GET(CardSlot1StatusText), (u16)CardReadResult0);
        } else {
            sprintf(buf, P32_GET(CardSlotLabelFormat), 1);
            DrawCentredText(0x91, buf);
        }
        if (CardSlotCooldown[1] == 0) {
            PrintCardSlotStatus(0x9B, (CardPresenceBits >> 1) & 1, (int)(uptr)P32_GET(CardSlot2StatusText), (u16)CardReadResult1);
        } else {
            sprintf(buf, P32_GET(CardSlotLabelFormat), 2);
            DrawCentredText(0x9B, buf);
        }
        DrawCentredText(0x55, P32_GET(CardMessageLine1));
        DrawCentredText(0x64, P32_GET(CardMessageLine2));
        DrawCentredText(0x6E, P32_GET(CardMessageLine3));
        DrawCentredText(0x78, P32_GET(CardMessageLine4));
        DrawCentredText(0x82, P32_GET(CardMessageLine5));
        DrawCentredText(0xC3, P32_GET(CardPromptText));
    } else {
        BuildScreenMenu(2);
    }
}
