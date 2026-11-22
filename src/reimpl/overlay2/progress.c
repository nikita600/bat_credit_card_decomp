/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800A3E10-0x800A4404: hypothetical source file overlay2/progress.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/progress.h"
#include "core/pad.h"
#include "core/prims.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "overlay2/cameras.h"
#include "overlay2/mission.h"

// 0x800A3E10
/* Restores the game progress from the buffer (CopyGameProgress with mode 0). */
void LoadGameProgress(void *buf)
{
    CopyGameProgress(buf, 0);
}

// 0x800A3E30
/* Saves the game progress into the buffer (CopyGameProgress with mode 1). */
void SaveGameProgress(u8 *buf)
{
    CopyGameProgress(buf, 1);
}

// 0x800A3E50
/* Draws the sky scenery band (7 tiles) when the view angle (rotation y of the work base, normalised to -0x800..0x800) is
 * negative: the tiles sit on a 170 unit grid scrolled by the angle (x from the remainder, tile index from the quotient mod
 * 12). In the levels 0, 0x10, 0x11 the tile at index 0 is the sprite of the scene object chain, else a random decoration
 * (0x40 | rand & 0x3D) from the table BackdropTileOffsets. */
void DrawSkyScenery(void)
{
    Actor *wb = GetCameraBlock();
    int ang = wb->rotX;
    u8 *tex;
    int s5;
    int a2;
    int a1;
    int q1;
    int x;
    int s1;
    int s2;
    int s4;
    int i;

    if (ang > 0x800) {
        ang -= 0x1000;
    }
    if ((s16)ang >= 0) {
        return;
    }
    tex = (u8 *)GetTextureOffset(6);
    s5 = GetCameraYawSpeed();
    a2 = 0x1000 - (u16)wb->rotY;
    a1 = (s16)a2;
    q1 = (s16)(a1 / 170);
    x = (s16)(a1 - q1 * 170);
    a1 = -(x << 6);
    s4 = (u16)(a2 - 0x401) < 0x7FF;
    s1 = q1 % 12;
    s2 = a1 / 170;
    for (i = 0; i < 7; i++) {
        u32 shade;
        u8 *s0;
        int lv = CurrentLevelNumber[0];
        int idx;

        if ((lv == 0 || (u32)(lv - 0x10) < 2) && (s16)s1 == 0 && s4) {
            shade = 0x50;
            s0 = (u8 *)P32_GET(P32_GET(P32_GET(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->map)->unit)->ctx2[1]) + 0x800;
        } else {
            s0 = tex + ((s8)BackdropTileOffsets[(s16)s1 * 2] << 4);
            shade = (GetRandomNumber() & 0x3D) | 0x40;
        }
        idx = (s16)s1 * 2;
        QueueScaledTexturedQuad((s16)s2, (s16)(-BackdropTileOffsets[idx + 1] - s5), (const TexRect *)s0, shade, ONE);
        a1 = (s16)(s1 + 1);
        s1 = a1 % 12;
        s2 += 0x40;
    }
}

// 0x800A40AC
/* Draws a scrolling background of 4 columns by 3 rows of 55 unit tiles (tile numbers from the byte table BackdropTileNumbers, 4 per
 * row) shifted by the view angle (rotation y of the work base) and the scene height GetCameraYawSpeed(). */
void DrawScrollingBackground(void)
{
    Actor *wb = GetCameraBlock();
    u8 *tex = (u8 *)GetTextureOffset(9);
    int v1 = (s16)(0x1000 - (u16)wb->rotY);
    int q = v1 / 256;
    int s3 = q % 8;
    int t;
    u32 s2;
    int s5;
    int s4;
    int s1;
    int s0;

    t = ((s16)(v1 - (q << 8))) << 7;
    t = -t;
    if (t < 0) {
        t += 0xFF;
    }
    s2 = (u32)t >> 8;
    s5 = GetCameraYawSpeed();
    for (s4 = 0; s4 < 4; s4++) {
        s0 = (s16)s3;
        for (s1 = 0; s1 < 3; s1++) {
            int col = s0 % 4;
            int row = s1;

            QueueScaledTexturedQuad((s16)s2, (s16)(row * 55 - (s5 + 0x28)), (const TexRect *)(tex + (BackdropTileNumbers[row * 4 + col] << 4)), 0x46, 0x2000);
        }
        s2 += 0x80;
        s3 = (s16)(s3 + 1) % 8;
    }
}

// 0x800A4270
/* Sets the height of the wipe bar WipeBarHeight to 60 - GetCameraYawSpeed() and draws it (QueueGouraudQuadColours). */
void UpdateWipeBarHeight(void)
{
    WipeBarHeight = 0x3C - GetCameraYawSpeed();
    QueueGouraudQuadColours3(ProgressQuadColoursA, ProgressQuadColoursB, 0);
}

// 0x800A42B8
/* Computes the wipe bar position from the view angle (rotation y + 0x400, 12 bit): (0x800 - angle) / 8 clamped to
 * 0..0xF0, stored minus 0xF0 in WipeBarPosition, then draws the bar (QueueGouraudQuadColours). */
void UpdateWipeBarPosition(void)
{
    int v = (0x800 - ((GetCameraBlock()->rotX + 0x400) & 0xFFF)) >> 3;
    int a;

    if (v > 0xF0) {
        a = 0xF0;
    } else if (v < 0) {
        a = 0;
    } else {
        a = v;
    }
    WipeBarPosition = a - 0xF0;
    QueueGouraudQuadColours3(ProgressQuadColoursC, ProgressQuadColoursD, 0);
}

// 0x800A4334
/* Draws the map effects selected by the map flags MapFlags: bit 0x10 DrawScrollingBackground, bit 8 DrawSkyScenery, then bit 0x20
 * the wipe bar UpdateWipeBarHeight, otherwise bit 0x40 UpdateWipeBarPosition. */
void DrawMapEffects(void)
{
    if (MapFlags[0] & 0x10) {
        DrawScrollingBackground();
    }
    if (MapFlags[0] & 8) {
        DrawSkyScenery();
    }
    if (MapFlags[0] & 0x20) {
        UpdateWipeBarHeight();
    } else if (MapFlags[0] & 0x40) {
        UpdateWipeBarPosition();
    }
}

// 0x800A43C8
/* Polls the pad (UpdatePadPorts) and returns 1 when none of the buttons of PadPorts[0].maskB[BTN_START] is held, else 0. */
int IsNoButtonHeld(void)
{
    UpdatePadPorts();
    return (PadPorts[0].maskB[BTN_START] & PadButtons[0]) == 0;
}
