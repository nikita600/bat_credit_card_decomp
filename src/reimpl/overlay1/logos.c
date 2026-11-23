/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* OVL1 0x80094C54-0x8009563C: hypothetical source file overlay1/logos.c (anchored by an assert string; extent and name are ours) */

#include "ovl1.h"
#include "overlay1/logos.h"
#include "core/font.h"
#include "core/loadscr.h"
#include "core/maths.h"
#include "core/movie.h"
#include "core/pad.h"
#include "core/psx.h"
#include "core/render.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/vram.h"
#include "overlay1/frontend.h"
#include "core/debug.h"

// 0x80094C54
/* Movie abort callback: returns 1 and requests game state 14 as soon as a button of the mask is pressed. */
s16 MovieAbortCallback(void)
{
    UpdatePadPorts();
    if ((PadPorts[0].maskB[BTN_START] & PadPorts[0].pressed) == 0) {
        GameStateU = 0xE;
        return 1;
    }
    return 0;
}

// 0x80094CA8
/* Plays the movie with the standard 480 x 256 target rectangle and abort callback MovieAbortCallback. */
void PlayStandardMovie(const MovieDesc *movie, int timeout)
{
    Rect r[2];
    r[0].x = 0;
    r[0].y = 0;
    r[0].w = 0x1E0;
    r[0].h = 256;
    r[1].x = 0;
    r[1].y = 256;
    r[1].w = 0x1E0;
    r[1].h = 256;
    PlayMovieFile(MovieAbortCallback, movie, &r[0], &r[0], timeout);
}

// 0x80094D08
/* Play a movie at the top of the screen with a temporary 320 x 256 VRAM area: allocate the area (fatal error when it does not fit),
 * play the movie `movie` with the standard abort callback (MovieAbortCallback), the source rectangle being the allocated area and the
 * target the current display buffer's view, then release the area. `timeout` is passed through. */
void PlayMovieAtTop(const MovieDesc *movie, int timeout)
{
    u8 entry[0x28];
    Rect src;
    Rect dst;
    int buf = GetDrawBufferIndex();

    MarkVramRecord((Rect *)entry);
    if ((u16)AllocVramRegionMode3(entry, 0x140, 0x100) == 0) {
        CORE_FAIL(LogosSourceName, 0x183);
    }
    src.x = ((Rect *)entry)->x;
    src.y = ((Rect *)entry)->y;
    src.w = 0x140;
    src.h = 0x100;
    dst.x = DisplayBuffers[(s16)buf].view.x;
    dst.y = DisplayBuffers[(s16)buf].view.y;
    dst.w = 0x140;
    dst.h = 0x100;
    PlayMovieFile(MovieAbortCallback, movie, &src, &dst, timeout);
    ReleaseVramEntry(entry);
}

// 0x80094E28
/* Credits scroller: draws the 107 credit lines CreditsLines (8 pixels apart, only those inside the 320 x 240 window) starting at the
 * scroll position, redraws every frame (vblank, frame end, pad read) and scrolls by speed / 4 pixels per frame; two direction buttons
 * change the speed (-0x18 .. 0x18) and it eases back to 0 when none is held. Ends when one of the two exit buttons is pressed. */
void DrawCredits(void)
{
    int speed = 0;
    int scroll = 0x10;
    int done;
    int y;
    int line;
    u16 held;

    SetTextArea(0, 0, 0x140, 0xF0);
    do {
        VSync(0);
        EndFrame();
        done = 0;
        UpdatePadPorts();
        if ((PadPorts[0].maskB[BTN_CROSS] & PadPorts[0].pressed) == 0 || (PadPorts[0].maskB[BTN_START] & PadPorts[0].pressed) == 0) {
            done = 1;
        }
        y = scroll;
        for (line = 0; (u16)line < 0x6B; line++) {
            if ((u16)(y - 1) < 0x13F) {
                DrawText(0xFF, 0x10, (s16)y, CreditsLines[(s16)line]);
            }
            y += 8;
        }
        held = PadPorts[0].heldButtons;
        if (PadPorts[0].maskB[BTN_UP] & held) {
            if (PadPorts[0].maskB[BTN_DOWN] & held) {
                if ((s16)speed != 0) {
                    if ((s16)speed >= 0) {
                        speed--;
                        if ((s16)speed < 0) {
                            speed = 0;
                        }
                    } else {
                        speed++;
                        if ((s16)speed > 0) {
                            speed = 0;
                        }
                    }
                }
            } else {
                speed++;
                if ((s16)speed >= 0x19) {
                    speed = 0x18;
                }
            }
        } else {
            speed--;
            if ((s16)speed < -0x18) {
                speed = -0x18;
            }
        }
        scroll += (s16)speed >> 2;
    } while (done == 0);
}

// 0x80095028
/* Draw the logo sprite `tex` as a rotated, scaled quad (like DrawSprite3D but without a position): the quad size is the texture
 * rectangle times scale / ONE, rotated by `rot` and multiplied with the view matrix ViewMatrix, translated to (0, 0, z); the quad is
 * a POLY_FT4 with the colour word of `rgb`, subdivided and linked into the ordering table by SubdividePolyC, and the primitive
 * pointer is stored in *out. */
void DrawLogoSprite(PolyFT4 **out, const void *rot, const u8 *rgb, const u8 *tex, int scale, int z)
{
    s32 vec[3];
    u8 mat[0x20];
    s32 sink0;
    s32 sink1;
    PolyFT4 *p;
    int sw = ((tex[4] - tex[0]) * (s16)scale) / ONE;
    int sh = ((tex[9] - tex[1]) * (s16)scale) / ONE;

    vec[0] = 0;
    vec[1] = 0;
    vec[2] = (s16)z;
    PushMatrix();
    BuildRotationMatrix(rot, mat);
    SpriteCorners[0] = -sw;
    SpriteCorners[4] = sw;
    SpriteCorners[8] = -sw;
    SpriteCorners[12] = sw;
    SpriteCorners[1] = -sh;
    SpriteCorners[5] = -sh;
    SpriteCorners[9] = sh;
    SpriteCorners[13] = sh;
    SpriteCorners[2] = 0;
    SpriteCorners[6] = 0;
    SpriteCorners[10] = 0;
    SpriteCorners[14] = 0;
    MulMatrix2(ViewMatrix, mat);
    SetRotMatrix(mat);
    TransMatrix(mat, vec);
    SetTransMatrix(mat);
    PRIM_TAKE(p, PolyFT4);
    RotTransPers4(&SpriteCorners[0], &SpriteCorners[4], &SpriteCorners[12], &SpriteCorners[8], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x3,
                  (s32 *)&p->x2, &sink0, &sink1);
    *(u32 *)&p->r = *(const u32 *)rgb;
    *(u32 *)&p->u0 = *(const u32 *)tex;
    *(u32 *)&p->u1 = *(const u32 *)(tex + 4);
    *(u32 *)&p->u2 = *(const u16 *)(tex + 8);
    *(u32 *)&p->u3 = *(const u16 *)(tex + 12);
    SetPolyFT4(p);
    PrimitiveBufferCursor += SubdividePolyC((u8 *)p, CurrentOrderingTable, 2) * 4;
    PopMatrix();
    SpriteCorners[2] = 0;
    SpriteCorners[6] = 0;
    SpriteCorners[10] = 0;
    SpriteCorners[14] = 0;
    *out = p;
}

// 0x80095298
/* State function of a spinning logo half (slot state D_..32): state 3 = reset and start (-> 0x1B), 0x1B = accelerate the spin and move
 * in until the distance is 0xE75 and the angle is back at 0 (-> 0x1D), 0x1D = wobble, 0x1C = slow down and move out (returns 2, the
 * slot is done, when the distance drops below 0x12C). Every frame draws the logo (DrawLogoSprite) with a brightness from the ramp
 * counter. Returns 0 while running. */
int SpinningLogoState(void *slotp)
{
    FileSlot *slot = (FileSlot *)slotp;
    Ovl1Spin *o = (Ovl1Spin *)slot->request;
    u8 colour[3];
    PolyFT4 *out;

    switch (slot->state) {
    case 0x1B:
        o->wobble = 0;
        o->rot[2] = (o->rot[2] + o->spin) & 0xFFF;
        o->bright++;
        (o->pos += 0x14);
        if (o->bright >= 0xC9) {
            o->bright = 0xC8;
        }
        if (o->pos >= 0xE75 && (s16)o->rot[2] == 0) {
            slot->state = 0x1D;
        }
        break;
    case 3:
        o->rot[0] = 0;
        o->rot[1] = 0;
        o->rot[2] = 0;
        (o->pos = 0);
        o->bright = 0;
        o->wobble = 0;
        slot->state = 0x1B;
        break;
    case 0x1C:
        o->wobble = 0;
        o->rot[2] = (o->rot[2] - o->spin) & 0xFFF;
        o->bright--;
        (o->pos += -(0x14));
        if (o->bright < 0xA) {
            o->bright = 0xA;
        }
        if (o->pos < 0x12C) {
            return 2;
        }
        break;
    case 0x1D:
        o->wobble += 0x22;
        if (o->wobble > 0x2000) {
            o->rot[0] = (o->rot[0] + 0x19) & 0xFFF;
        }
        break;
    default:
        break;
    }
    colour[0] = o->bright + 0x28;
    colour[1] = o->bright + 0x28;
    colour[2] = o->bright + 0x28;
    DrawLogoSprite(&out, o->rot, colour, P32_GET(o->tex), 0x800, (s16)(ONE - o->pos));
    return 0;
}

// 0x80095480
/* Run the logo scene: load the logo textures, create two spinning logo halves (SpinningLogoState, spin +-0x40, the second one on texture
 * +0x10) and run the frame loop until both are finished; a confirm / back button sends them out (state 0x1C), the third button
 * restarts them (state 3). */
void RunLogoScene(void)
{
    SlotList *list;
    FileSlot *a;
    FileSlot *b;
    Ovl1Spin *oa;
    Ovl1Spin *ob;

    SetupTextureSet(6, 10, (TexRecord *)LogoTextureRecords);
    LoadFrontEndAsset(&AssetTable[1], LogoBChunkName, LogoGChunkName);
    list = AllocSlotList();
    a = AllocFileSlot((FileCb)SpinningLogoState, -1);
    oa = (Ovl1Spin *)a->request;
    P32_SET(oa->tex, (u8 *)GetTextureOffset(6) + 0x10);
    oa->spin = -0x40;
    oa->wobble = 1;
    InsertSlotAtFront(list, a);
    b = AllocFileSlot((FileCb)SpinningLogoState, -1);
    ob = (Ovl1Spin *)b->request;
    P32_SET(ob->tex, (u8 *)GetTextureOffset(6));
    ob->spin = 0x40;
    ob->wobble = 1;
    InsertSlotAtFront(list, b);
    while (list->count != 0) {
        VSync(0);
        EndFrame();
        UpdatePadPorts();
        if ((PadPorts[0].maskB[BTN_CROSS] & PadPorts[0].pressed) == 0 || (PadPorts[0].maskB[BTN_START] & PadPorts[0].pressed) == 0) {
            a->state = 0x1C;
            b->state = 0x1C;
        }
        if ((PadPorts[0].maskB[BTN_TRIANGLE] & PadPorts[0].pressed) == 0) {
            a->state = 3;
            b->state = 3;
        }
        RunSlotList(list);
    }
    FreeSlotList(list);
    FreeTextureSet(6);
}
