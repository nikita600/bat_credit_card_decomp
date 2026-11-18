/* source/overlay1/frontend.c (OVERLAY1.OVL): the front end (menus), reimplementation.
 * Functions are in ascending address order; the block text_8008E010 (0x8008E010-0x8008E610) is the head of the file. */
/* cflags: -fno-inline -fno-ipa-pure-const */
#include "ovl1.h"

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
    DrawText(0xFF, 0x80, 0x64, PauseText);
    EndFrontEndFrame();
    DrawText(0xFF, 0x80, 0x64, PauseText);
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
        CardPresenceBits = ((u16)DeviceOps->status(0) != 0) ? (old | 1) : old;
    }
    if ((PollFrameCounter & mask) == want1) {
        CardPresenceBits &= 0xFFFD;
        old = CardPresenceBits;
        CardPresenceBits = ((u16)DeviceOps->status(1) != 0) ? (old | 2) : old;
    }
    PollFrameCounter++;
}

#define RD16(sym, off) (*(u16 *)((u8 *)(sym) + (off)))

// 0x8008E220
/* Set up the front end backdrop: copy the sprite positions, fill the two background blits (BackdropBlitRequest request) and build the two full screen POLY_FT4 quads (320 x 240) at BackdropPrimA / BackdropPrimB. */
void SetupFrontEndBackdrop(void)
{
    PolyFT4 *a = (PolyFT4 *)(D_80096990 - 8);       /* 0x80096988 */
    PolyFT4 *b = (PolyFT4 *)(D_80096990 + 0x28);    /* 0x800969B8 */

    D_800965C8 = RD16(FrontEndImage2, 0);
    D_800965CA = RD16(FrontEndImage2, 2);
    D_800965DC = RD16(FrontEndImage3, 0);
    D_800965DE = RD16(FrontEndImage3, 2);
    BuildGradientPalette((Ovl1Grad *)BackdropPaletteA);
    BuildGradientPalette((Ovl1Grad *)BackdropPaletteB);
    SetupPlasmaEffect(0, 0);
    SetPlasmaColourOffset(0);
    ClearPlasmaMap();
    BackdropBlitRequest.col[0] = 100;
    BackdropBlitRequest.col[1] = 130;
    BackdropBlitRequest.col[2] = 200;
    BackdropBlitRequest.f10 = 0;
    BackdropBlitRequest.f00 = 0;
    BackdropBlitRequest.f08 = 255;
    BackdropBlitRequest.f0C = 255;
    BackdropBlitRequest.f04 = 0;
    BackdropBlitRequest.f14 = 0x10000;
    BackdropBlitRequest.f20 = 1;
    BackdropBlitRequest.f18 = 0xDFB38D2;
    BackdropBlitRequest.x = RD16(FrontEndImage0, 0);
    BackdropBlitRequest.y = RD16(FrontEndImage0, 2);
    GeneratePlasmaTexture(&BackdropBlitRequest);
    BackdropBlitRequest.f14 = 0x10000;
    BackdropBlitRequest.f18 = 0x87A23;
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
 * entry animation (D_80096ED0 = 1) and a random sound (PlayRandomFrontEndSound). */
void InitFrontEnd(void)
{
    int saved = PendingSelection;
    u8 *tex;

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
    SetupSfx(1, D_8008CEA4, 3);
    SetSoundVolume(0x1000);
    GameStateU = 3;
    FrontendModelGeneration = NextModelGeneration();
    D_80096EE8 = NextMessageSerial();
    if (LoadScreenMessages(0x30, &AssetTable[1], 0x45) != 0) {
        CORE_FAIL(FrontendSourceName, 0x74A);
    }
    SetupTextureSet(7, 0x1F4, (TexRecord *)D_80096614);
    LoadFrontEndAsset(&AssetTable[0], D_8008CEAC, D_8008CEB4);
    tex = (u8 *)GetTextureOffset(7);
    SetFontWindow(0, tex, 0, 0x21);
    SetFontWindow(1, tex + 0xD60, 0, 0x21);
    SetTextOption((u32)DrawTexturedSpritePlain);
    DrawTitleTextTwice();
    SetCurrentFontWindowIfAllowed(0);
    SetupTextureSet(8, 0x200, (TexRecord *)D_80096634);
    SetupTextureSet(6, 0x100, (TexRecord *)D_80096674);
    SetupTextureSet(1, 0x100, (TexRecord *)D_80096694);
    LoadFrontEndAsset(&AssetTable[1], D_8008CEBC, D_8008CEBC);
    LoadModelsSubFile(1, D_8008CEC4);
    LoadFrontEndImages();
    DeviceOps = (DevOps *)LoadEntryToBuffer((AssetEntry *)DeviceOpsAsset, 0x80017000);
    DeviceOps->init();
    InitPadPorts(D_8008DF20);
    EnableStickAsDpad();
    D_80096ED0 = 1;
    D_80096ED2 = 0;
    OptionsChangedBits = 0;
    PlayRandomFrontEndSound();
}

// 0x8008EBE8
/* Stub that always returns 0 (a disabled debug hook). */
int DisabledDebugHook(void)
{
    return 0;
}
