/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004C5B0-0x8004CE88: hypothetical source file core/loadscr.c (anchored by an assert string; extent and name are ours) */

#include "game.h"

/* Display rectangle of draw buffer `i` (the buffers are 0xB8 bytes apart, the rectangle comes first). */
#define DRAWBUF(i) ((Rect *)((u8 *)DrawBufferRects + (i) * 0xB8))

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Returns which of the two draw buffers DrawBufferRects[] is the one to draw into: the two display rectangles
 * must share their y and lie side by side, anything else is fatal. */
// 0x8004C5B0
int GetDrawBufferIndex(void)
{
    int back = !(DRAWBUF(0)->x < DRAWBUF(1)->x);
    Rect *cur = DRAWBUF(back);
    Rect *other = DRAWBUF(1 - back);

    if (DRAWBUF(0)->y != DRAWBUF(1)->y) {
        CORE_FAIL(LoadscrSourceName, 0x94);
    }
    if (cur->x + cur->w != other->x) {
        CORE_FAIL(LoadscrSourceName, 0x9B);
    }
    return back;
}

/* Fills the rectangle `rect` with the colour `rgb` (3 bytes) using a flat quad and waits for the GPU. */
// 0x8004C6E8
void FillRectWithColour(Rect *rect, const u8 *rgb)
{
    PolyF4 poly;

    poly.x0 = rect->x;
    poly.y0 = rect->y;
    poly.x1 = rect->x + rect->w;
    poly.y1 = rect->y;
    poly.x2 = rect->x;
    poly.y2 = rect->y + rect->h;
    poly.x3 = rect->x + rect->w;
    poly.y3 = rect->y + rect->h;
    poly.r = rgb[0];
    poly.g = rgb[1];
    poly.b = rgb[2];
    poly.len = 5;
    poly.code = 0x28;
    DrawPrim(&poly);
    DrawSync(0);
}

/* Shows a loading screen: picks the screen image (one or two compressed pictures in the file of the
 * current level) by `flags` and `id`, decompresses them, puts the first one on the free draw buffer,
 * draws a progress bar frame and releases everything again. */
// 0x8004C7BC
void LoadScreenHandler(u32 flags, u16 id)
{
    char name[8];                /* name of the main picture in the file */
    char name2[8];               /* name of the second (overlay) picture, empty = none */
    u8 disp[20];                 /* DISPENV */
    u8 draw[92];                 /* DRAWENV */
    Rect bar, area, image;
    u8 color[3];
    void *packed, *unpacked, *packed2 = NULL, *unpacked2 = NULL;
    AssetEntry *entry;
    s16 pick = -1;
    int back;

    name2[0] = 0;
    name[0] = 0;
    entry = &AssetTable[LoadingScreenFileIds[AreaVariant[0]]];
    LoadingBarCounter[0] = 0;
    LoadingTarget[0] = 0;

    if ((u32)(GameState - 12) >= 2) {
        if (!(GameStateFlags[0] & 0x4000) && (flags & 4)) {
            pick = (D_800D28DB[0] < 0x81) ? D_8007C76C[0] : D_8007C76E[0];
        }
    }

    if (pick == -1) {
        s16 info = LoadingScreenInfo[id];
        u16 number;

        if (info == pick) {
            sprintf(name, Lod0Name);
            name2[0] = 0;
        } else {
            number = info & 0xFF;
            entry = &AssetTable[LoadingScreenFileIds[(info >> 8) & 0xF]];
            sprintf(name, LoadingScreenNameFormat, number < 10 ? 'V' : number / 10 + '0', number % 10);
        }
    } else {
        u16 v;

        strcpy(name2, GetCurrentMessageName());
        v = GetRandomNumber();
        sprintf(name, PapFormat, v % 3);
        if (pick >= 10) {
            name2[2] = pick / 10 + '0';
        }
        name2[3] = pick % 10 + '0';
    }

    back = (u16)GetDrawBufferIndex();
    image.x = DRAWBUF(back)->x;
    image.y = DRAWBUF(back)->y;
    image.w = 0x280;
    image.h = 0xF0;

    if (name[0] == 0) {
        CORE_FAIL(LoadscrSourceName, 0x126);
    }
    packed = AllocMemory(GetSubFileSize((u32)entry, (const u8 *)name));
    if (LoadSubFile(entry, packed, (const u8 *)name) != 0) {
        CORE_FAIL(LoadscrSourceName, 0x12B);
    }
    unpacked = AllocMemory(GetUnpackedSize(packed));
    if (unpacked == NULL) {
        CORE_FAIL(LoadscrSourceName, 0x130);
    }
    UnpackData(packed, unpacked);

    if (name2[0] != 0) {
        packed2 = AllocMemory(GetSubFileSize((u32)entry, (const u8 *)name2));
        if (LoadSubFile(entry, packed2, (const u8 *)name2) != 0) {
            CORE_FAIL(LoadscrSourceName, 0x13C);
        }
        unpacked2 = AllocMemory(GetUnpackedSize(packed2));
        if (unpacked2 == NULL) {
            CORE_FAIL(LoadscrSourceName, 0x141);
        }
        UnpackData(packed2, unpacked2);
    }

    SetDispMask(0);
    area.x = image.x;
    area.y = image.y + 0x45;
    area.w = 0x280;
    area.h = 0x64;
    LoadImage(&image, unpacked);
    if (name2[0] != 0) {
        LoadImage(&area, unpacked2);
    }

    SetDefDispEnv(disp, image.x, image.y, image.w, image.h);
    SetDefDrawEnv(draw, image.x, image.y, image.w, image.h);
    DrawSync(0);
    VSync(0);
    PutDispEnv(disp);
    PutDrawEnv(draw);

    bar.x = 0x76;
    bar.y = 0xD6;
    bar.w = 0x194;
    bar.h = 7;
    color[0] = color[1] = color[2] = 0x1E;
    FillRectWithColour(&bar, color);
    SetDispMask(1);

    if (name2[0] != 0) {
        FreeMemory(packed2);
        FreeMemory(unpacked2);
    }
    FreeMemory(packed);
    FreeMemory(unpacked);
    UnloadAsset(entry);
    MergeFreeBlocks();
}

/* Waits until the frame counters agree (LoadingBarCounter >> 4 reaches LoadingTarget), clears them, blanks the display, draws
 * three frames while it is off and turns it on again. */
// 0x8004CDCC
void FinishLoadingScreen(void)
{
    int i;

    while ((LoadingBarCounter[0] >> 4) < LoadingTarget[0]) {
        VSync(0);
    }
    LoadingBarCounter[0] = 0;
    LoadingTarget[0] = 0;

    VSync(0);
    SetDispMask(0);
    for (i = 0; i < 3; i++) {
        EndFrame();
        DrawSync(0);
    }
    VSync(0);
    SetDispMask(1);
}

// 0x8004CE78
void SetLoadingProgress(int a)
{
    LoadingTarget[0] = a;
}
