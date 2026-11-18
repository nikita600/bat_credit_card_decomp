/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion */
/* OVERLAY2.OVL 0x800A6388-0x800A7290: option / debug menu of the game (settings saved and restored around the screen,
 * the four line menu with its pad handling, the debug text lines), the start position reader and the camera block reset. */
#include "ovl2.h"

// 0x800A6388
/* Restores the sound / video settings that SaveSoundVideoSettings saved in the block `a` (volumes at 0x12D8 / 0x12DA, 0x12DE,
 * 0x12DF, 0x12DC): each part is skipped when its bit (4, 8, 1, 2, 0x10) of OptionsChangedBits is set; the last part also
 * calls UnloadAsset on the second file entry. */
void RestoreSoundVideoSettings(void *a)
{
    u8 *p = (u8 *)a;

    if (!(OptionsChangedBits & 4)) {
        SetMusicVolume(*(u16 *)(p + 0x12D8));
    }
    if (!(OptionsChangedBits & 8)) {
        SetChannelVolumeScale(*(u16 *)(p + 0x12DA));
    }
    if (!(OptionsChangedBits & 1)) {
        SelectPadLayout((u16)(s8)p[0x12DE]);
    }
    if (!(OptionsChangedBits & 2)) {
        SetColourScale(p[0x12DF]);
    }
    if (!(OptionsChangedBits & 0x10)) {
        SetCurrentMessageId(*(u16 *)(p + 0x12DC));
        UnloadAsset(&AssetTable[1]);
    }
}

// 0x800A6474
/* Saves the current sound / video settings into the block `slot` (the counterpart of RestoreSoundVideoSettings). */
void SaveSoundVideoSettings(u8 *slot)
{
    *(u16 *)(slot + 0x12D8) = GetMusicVolume();
    *(u16 *)(slot + 0x12DA) = GetMasterVolumeSetting();
    slot[0x12DE] = SavedSelection;
    slot[0x12DF] = GetColourScale();
    *(u16 *)(slot + 0x12DC) = GetCurrentMessageId();
}

// 0x800A64C4
/* Draws the string `s` at x = 0x14 on the current menu line (y = MenuLineY) in font 0xFF. */
void DrawMenuText(const char *s)
{
    DrawText(0xFF, 0x14, MenuLineY, s);
}

// 0x800A64F4
/* Draws the menu line "<s>: <DebugMenuLabels[idx]>" at x = 0x14 on the current line. */
void DrawMenuLineWithValue(const char *s, int idx)
{
    char buf[0x40];

    sprintf(buf, D_8008E328, s, DebugMenuLabels[idx]);
    DrawText(0xFF, 0x14, MenuLineY, buf);
}

// 0x800A6548
/* Draws the menu line "<s>: None" / "All" / "Polys" for idx 0 / 1 / 2 on the current line (any other idx draws an
 * uninitialised buffer). */
void DrawMenuLineMode(const char *s, int idx)
{
    char buf[0x40];

    switch (idx) {
    case 0:
        sprintf(buf, D_8008E330, s);
        break;
    case 1:
        sprintf(buf, D_8008E33C, s);
        break;
    case 2:
        sprintf(buf, D_8008E344, s);
        break;
    default:
        break;
    }
    DrawText(0xFF, 0x14, MenuLineY, buf);
}

// 0x800A65E4
/* Menu value getter that returns its argument unchanged. */
int MenuIdentityGetter(int a)
{
    return a;
}

// 0x800A65EC
/* Sets the current level number CurrentLevelNumber to the low byte of the entry `a` of the level table LevelNumberTable. */
void SetLevelFromMenu(int a)
{
    CurrentLevelNumber[0] = LevelNumberTable[a];
}

// 0x800A6610
/* Stores `a` in D_800D2ACC and returns it. */
int StoreMenuValue(int a)
{
    D_800D2ACC = a;
    return a;
}

// 0x800A6624
/* Menu value getter that returns its argument unchanged. */
int MenuIdentityGetter2(int a)
{
    return a;
}

// 0x800A662C
/* Draws one page of the debug menu (counter DebugMenuCounter): sets the text window up (SetDebugLineIndex / SendConsoleLinesToHook) and,
 * when `a` is non-zero, steps DebugMenuCounter down / up (wrapping at 0x40) while the pad buttons of PadMaskPrevious / PadMaskNext
 * are not held. */
void DrawDebugMenuPage(int a)
{
    u16 on = (u16)a;

    SetDebugLineIndex(DebugMenuCounter);
    SendConsoleLinesToHook(0x19);
    if (on) {
        if (!(PadHeldState[0] & PadMaskPrevious)) {
            DebugMenuCounter = (DebugMenuCounter - 1) & 0x3F;
        }
        if (!(PadHeldState[0] & PadMaskNext)) {
            DebugMenuCounter = (DebugMenuCounter + 1) & 0x3F;
        }
    }
}

// 0x800A66E4
/* Draws the four line menu DebugMenuLines (a cursor "->" in front of the selected line) and handles the pad: up / down
 * move the selection, right / left step the value of the line inside its min / max range; when a line's value
 * changed its init function is called and its result becomes the value. */
void DrawDebugMenu(void)
{
    s16 i;
    PauseEnt *e;

    for (i = 0; i < 4; i++) {
        MenuLineY = i * 8 + 0x18;
        if (i == D_800D1292) {
            DrawText(0xFF, 8, MenuLineY, D_8008E350);
        }
        e = &DebugMenuLines[i];
        e->draw(*e->obj, e->cur);
    }
    if (!(PadButtons[0] & PadMaskPrevious)) {
        D_800D1292--;
        if (D_800D1292 < 0) {
            D_800D1292 = 3;
        }
    }
    if (!(PadButtons[0] & PadMaskNext)) {
        D_800D1292++;
        if (D_800D1292 >= 4) {
            D_800D1292 = 0;
        }
    }
    if (!(PadButtons[0] & PadMaskUp)) {
        e = &DebugMenuLines[D_800D1292];
        e->cur++;
        if (e->max < e->cur) {
            e->cur = e->min;
        }
    }
    if (!(PadButtons[0] & PadMaskDown)) {
        e = &DebugMenuLines[D_800D1292];
        e->cur--;
        if (e->cur < e->min) {
            e->cur = e->max;
        }
    }
    e = &DebugMenuLines[D_800D1292];
    if (e->cur != e->prev) {
        s32 r = e->init();

        DebugMenuLines[D_800D1292].cur = r;
        DebugMenuLines[D_800D1292].prev = r;
    }
}

// 0x800A69A0
/* The debug pause loop: runs frames (VSync, render, pad, sound) until the exit button of the pad words is released;
 * a button combination takes a debug screenshot of the frame info, two buttons step the page DebugPage (over the
 * enabled pages of DebugPageEnabled, 0x11 of them) and page 0 / 1 are drawn by DrawDebugMenuPage / DrawDebugMenu + DrawGameStateDebugLine. */
void DebugPauseLoop(void)
{
    D_800D2AC8 = EffectModeBits[0] & 3;
    D_800D12D4 = EffectModeBits[0] & 3;
    for (;;) {
        VSync(0);
        EndFrame();
        UpdatePadPorts();
        UpdateSound();
        UpdateXaVolume();
        if (!(PadButtons[0] & PadButtons[0x23])) {
            break;
        }
        if (!(PadHeldState[0] & PadButtons[0x22]) && !(PadButtons[0] & D_80082B76)) {
            u16 s = SetMemoryFlags(0x58);

            MergeFreeBlocks();
            ShowMemoryInfo();
            PrintVramMapCompact();
            DumpHeap();
            SetMemoryFlags(s);
        }
        if (!(PadButtons[0] & PadButtons[0x1A])) {
            do {
                DebugPage++;
                if (DebugPage >= 0x11) {
                    DebugPage = 0;
                }
            } while (DebugPageEnabled[DebugPage] == 0);
        }
        if (!(PadButtons[0] & D_80082B7E)) {
            do {
                DebugPage--;
                if (DebugPage < 0) {
                    DebugPage = 0x10;
                }
            } while (DebugPageEnabled[DebugPage] == 0);
        }
        switch (DebugPage) {
        case 0:
            DrawDebugMenuPage(1);
            break;
        case 1:
            DrawDebugMenu();
            DrawGameStateDebugLine(1);
            break;
        default:
            DebugPage = 0;
            break;
        }
    }
}

// 0x800A6BBC
/* Empty function. */
void EmptyDebugFunc3(void)
{
}

// 0x800A6BC4
/* Empty function (the symbol name comes from a wrong Ghidra label). */
void EmptyPlayerFunc(void)
{
}

// 0x800A6BCC
/* Empty function (the symbol name comes from a wrong Ghidra label). */
void EmptyPlayerFunc2(void)
{
}

// 0x800A6BD4
/* Clears D_800D2ACA. */
void ClearDebugFlag(void)
{
    D_800D2ACA = 0;
}

// 0x800A6BE4
/* Empty function. */
void EmptyDebugFunc4(void)
{
}

// 0x800A6BEC
/* Empty function. */
void EmptyDebugFunc5(void)
{
}

// 0x800A6BF4
/* Reads the next decimal number of a text: `s` (when not NULL) restarts the cursor NumberReaderCursor, non-digit characters are
 * skipped, then up to 0x1F digits are copied and converted with atol. Returns 0 at the end of the text. */
int ReadNextDecimal(char *s)
{
    char buf[0x28];
    s16 n = 0;

    if (s) {
        NumberReaderCursor = s;
    }
    while (!(CharClassTable[(u8)*NumberReaderCursor] & 4)) {
        if (*NumberReaderCursor == 0) {
            return 0;
        }
        NumberReaderCursor++;
    }
    do {
        buf[n] = *NumberReaderCursor;
        n++;
        NumberReaderCursor++;
    } while (n < 0x1F && (CharClassTable[(u8)*NumberReaderCursor] & 4));
    buf[n] = 0;
    return atol(buf);
}

// 0x800A6D38
/* Loads the text file "startpt.cfg" with LoadConfigFile; when it is not empty its first two numbers (x, z of a start
 * position) are converted into the fixed point values StartPosX / StartPosZ (<< 6, + 0x20) and bit 0x2000 of
 * GameStateFlags is set. */
void LoadStartPointConfig(void)
{
    char buf[0x800];
    s16 i;
    int x;
    int z;

    for (i = 0; i < 0x800; i++) {
        buf[i] = 0;
    }
    LoadConfigFile(D_8008E354, buf);
    if (buf[0] != 0) {
        x = ReadNextDecimal(buf);
        z = ReadNextDecimal(0);
        StartPosX = (u32)(((s32)((u32)x << 15) >> 9) + 0x20);
        StartPosZ = (u32)(((s32)((u32)z << 15) >> 9) + 0x20);
        GameStateFlags[0] |= 0x2000;
    }
}

// 0x800A6DF8
/* Draws the debug text line "<mode>: <name>" at (0x14, 0xD2) for the camera mode (the override 0x88 of the camera block,
 * else its mode 0x86): known modes 0, 0x40..0x56 and 0xFF have a fixed name string, other modes below 0x40 show the three
 * flags of the record at 0x38 of the block. */
void DrawCameraModeLine(void)
{
    CameraBlock *c = (CameraBlock *)GetCameraBlock();
    u16 mode;
    const char *name;
    char buf[0x50];
    char buf2[0x50];

    mode = c->f88;
    if (mode == 0) {
        mode = c->f86;
    }
    switch ((s16)mode) {
    case 0x00: name = D_8008E360; break;
    case 0x40: name = D_8008E368; break;
    case 0x47: name = D_8008E378; break;
    case 0x51: name = D_8008E388; break;
    case 0x53: name = D_8008E398; break;
    case 0x52: name = D_8008E3A0; break;
    case 0x45: name = D_8008E3AC; break;
    case 0x56: name = D_8008E3BC; break;
    case 0x48: name = D_8008E3C8; break;
    case 0x41: name = D_8008E3D4; break;
    case 0x42: name = D_8008E3E4; break;
    case 0x46: name = D_8008E3F0; break;
    case 0x43: name = D_8008E400; break;
    case 0x44: name = D_8008E414; break;
    case 0x4A: name = D_8008E428; break;
    case 0x49: name = D_8008E438; break;
    case 0x50: name = D_8008E448; break;
    case 0x4D: name = D_8008E454; break;
    case 0x55: name = D_8008E464; break;
    case 0x4E: name = D_8008E470; break;
    case 0x4C: name = D_8008E478; break;
    case 0xFF: name = D_8008E480; break;
    case 0x4B: name = D_8008E488; break;
    case 0x54: name = D_8008E490; break;
    default:
        if ((s16)mode < 0x40 && c->f38 != 0) {
            u8 fl = c->f38[4];
            const char *a2 = (fl & 0x80) ? D_8008E4AC : D_8008E4B4;
            const char *a3 = (fl & 0x40) ? D_8008E4BC : D_8008E4C4;
            const char *a4 = (fl & 0x20) ? D_8008E4CC : D_8008E4D4;

            sprintf(buf2, D_8008E498, a2, a3, a4);
            name = buf2;
        } else {
            name = D_8008E4D8;
        }
        break;
    }
    sprintf(buf, D_8008E4E0, (s16)mode, name);
    DrawText(0xFF, 0x14, 0xD2, buf);
}

// 0x800A71E4
/* Sets the field 0x82 of the first camera block (CameraObjects[0]) to 10. */
void SetCameraField82(void)
{
    ((CameraBlock *)CameraObjects[0])->f82 = 10;
}

// 0x800A71F8
/* Resets the camera block `req` (position, angles, vectors and counters cleared, cell indices -1, mode 0x40, flag bit 1
 * cleared) and sets the priority bits 0x600 of the file slot `slot`. */
void ResetCameraBlock(void *req, FileSlot *slot)
{
    CameraBlock *c = (CameraBlock *)req;

    c->f44 = 0;
    c->f48 = 0;
    c->f4C = 0;
    c->f68 = 0;
    c->f6A = 0;
    c->f6C = 0;
    c->x = 0;
    c->y = 0;
    c->z = 0;
    c->f18 = 0;
    c->f1A = 0;
    c->f1C = 0;
    c->f54 = 0;
    c->f58 = 0;
    c->f5C = 0;
    c->f7A = 0;
    c->f7C = 0;
    c->f7E = 0;
    c->f82 = 0;
    c->f80 = 0;
    c->f60 &= ~2;
    slot->flags = (u8)slot->flags | 0x600;
    c->f28 = -1;
    c->f2A = -1;
    c->f2C = 0;
    c->f30 = 0;
    c->f86 = 0x40;
    c->f88 = 0;
    c->f34 = 0;
}
