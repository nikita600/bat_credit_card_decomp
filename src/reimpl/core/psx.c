/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8002D27C-0x8002DD94: hypothetical source file core/psx.c (likely; extent and name are ours) */

#include "game.h"

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

/* The load addresses of the three overlays (start/end pairs, 8 bytes each) lie in data that the splitter shows as
 * the function OverlayAddressTable (TODO: name, it is a table). */
extern u32 OverlayAddressTable[];

extern OverlayDesc OverlayDescriptors[];     /* [3], 20 bytes each */

extern s16 LoadedOverlayNumber;               /* number of the loaded overlay, -1 = none */

extern u32 D_80069DE4, D_80069DE8;

/* Verified: all functions pass tools/difftest.py (-n 1500, no aborted runs) and a mutation check (a changed constant
 * or operator makes the test fail). The setups are in tools/difftest_setups.py. What the tests rely on:
 *  - LookupArctan is called with 0 <= a <= b and b != 0 (the original traps on a zero divisor, this code does not).
 *  - GetVectorAngle compares the magnitudes unsigned, as the original does (sltu); this only matters for INT_MIN.
 *  - BuildRotationMatrix writes only the 9 halfwords of the matrix; the pad and t[] stay as they were.
 *  - RotateVectorByAngles / RotateVectorByAnglesAdd are tested through the trace of BuildRotationMatrix and ApplyMatrix (stubs that fill
 *    the matrix and the result vector).
 *
 * TODO(integrate):
 *  1. include/game.h: move the declarations from the "local to text_8002DBF0.c" section into game.h and delete
 *     them here (BuildRotationMatrix is already declared there; keep that prototype).
 *  2. symbol_addrs.txt: the purposes below are guesses from the code, rename only when sure, then re-run splat:
 *      FreeDisplayBuffers free the pointers of both display buffers   InitGraphicsSystem GPU/GTE initialisation
 *      ApproxDistance2D 2D octagonal distance of two numbers        ApproxDistanceXZ 2D (x, z) distance of two Vec3
 *      ApproxDistance3D 3D distance approximation                   GetDistanceXZ exact (x, z) distance, scaled
 *      GetDistance3D exact 3D distance with early out            LookupArctan arctangent table lookup
 *      GetVectorAngle angle of a vector (4096 per turn)           GetDirectionAngleXZ angle from b to a in the x/z plane
 *      GetAngleDifference signed shortest difference of two angles    GetSVectorDistance distance of two SVECTORs
 *      BuildRotationMatrix Euler angles -> MATRIX                      AngleToDirectionNumber angle -> 8-way direction (0..6)
 *      LookupDirectionByte byte table lookup, 0xFF out of range        NormalizeAndClampVector normalise and clamp to +-0x1000
 *      NormalizeVectorExact same, returns the length
 */
/* ---- local to text_8002DBF0.c (move to game.h, see above) ---- */
extern void *DisplayBufferPointers[];       /* 8 pointers per display buffer; the second buffer's list is 0xB8 bytes further */

void CopyBytes(void *dst, const void *src, u32 size);

void ResetCallback(void);

void InitGeom(void);

int ResetGraph(int mode);

void SetGraphDebug(int level);

void SetGeomOffset(int x, int y);

void SetGeomScreen(int h);

void StartFrameTimer(void);

int SetVideoMode(int mode);

void SetFarColor(int r, int g, int b);

void SetBackColor(int r, int g, int b);

void SetFogNearFar(int near, int far, int scr);

/* Ends the frame: waits for the drawing, shows the buffer that was drawn into, draws its ordering tables, clears
 * the ones of the other buffer, swaps the two and starts the next frame in the new draw buffer (primitive pool
 * of its slot 4); keeps the highest primitive count of a frame in MaxPrimitiveCount and the last one in LastFramePrimCount. */
// 0x8002D27C
void EndFrame(void)
{
    int i;
    OtBuf *b;
    OtBuf *b2;
    DrawBuf *draw, *show;
    u32 count;

    DrawSync(0);
    ResetRCnt(0xF2000001);
    PutDispEnv(DisplayedBuffer);
    PutDrawEnv(&DisplayedBuffer->clipX);
    for (i = 0; i < 8; i++) {
        b = (OtBuf *)DrawingBuffer->slots[i];
        if (b != NULL) {
            DrawOTag(b->ot + b->length - 1);
        }
        b2 = (OtBuf *)DisplayedBuffer->slots[i];
        if (b2 != NULL) {
            ClearOTagR(b2->ot, ((OtBuf *)DrawingBuffer->slots[i])->length);
            b2 = (OtBuf *)DisplayedBuffer->slots[i];
            b2->f0C = b2->f08;
        }
    }
    draw = DrawingBuffer->next;
    show = DisplayedBuffer->next;
    count = PrimitiveCount;
    DisplayedBuffer = show;
    DrawingBuffer = draw;
    b = (OtBuf *)draw->slots[4];
    PrimitiveBufferCursor = b->f0C;
    CurrentOrderingTable = (u32)b->ot;
    D_8006A094 = 4;
    PrimitiveBufferEnd = ((OtBuf *)draw->slots[4])->f10;
    if ((s32)MaxPrimitiveCount < (s32)count) {
        MaxPrimitiveCount = count;
    }
    LastFramePrimCount = count;
    PrimitiveCount = 0;
}

/* Clears the ordering tables of both buffers (swapping them twice) and restarts the primitive pool of the draw buffer. */
// 0x8002D3E8
void ClearOrderingTables(void)
{
    int k, i;
    OtBuf *b;

    for (k = 0; k < 2; k++) {
        for (i = 0; i < 8; i++) {
            b = (OtBuf *)DisplayedBuffer->slots[i];
            if (b != NULL) {
                ClearOTagR(b->ot, ((OtBuf *)DrawingBuffer->slots[i])->length);
                b = (OtBuf *)DisplayedBuffer->slots[i];
                b->f0C = b->f08;
            }
        }
        DisplayedBuffer = DisplayedBuffer->next;
        DrawingBuffer = DrawingBuffer->next;
    }
    b = (OtBuf *)DrawingBuffer->slots[4];
    PrimitiveBufferCursor = b->f0C;
    CurrentOrderingTable = (u32)b->ot;
    D_8006A094 = 4;
    PrimitiveBufferEnd = ((OtBuf *)DrawingBuffer->slots[4])->f10;
}

// 0x8002D4E0
void SetupOverlays(void)
{
    u16 i = 0;

    do {
        OverlayDescriptors[i].address = OverlayAddressTable[i * 2];
        i++;
    } while (i < 3);
}

/* Loads overlay `idx`; LoadedOverlayNumber is -1 while it loads and holds the number once it succeeded. */
// 0x8002D534
void LoadOverlayByIndex(int idx)
{
    LoadedOverlayNumber = -1;
    if (LoadOverlay(&OverlayDescriptors[(s16)idx]) == 0) {
        LoadedOverlayNumber = idx;
    }
}

/* Gives all three overlay areas the size of the largest one (rounded up to 0x800) and hands what lies behind the
 * largest area, up to D_80069DE8 - D_80069DE4 (with bit 31), to InitMemoryHeap. */
// 0x8002D590
void SizeOverlayAreas(void)
{
    u32 biggest = 0;
    u32 which = 0;
    u32 i, size;

    for (i = 0; i < 3; i++) {
        size = (OverlayAddressTable[i * 2 + 1] - OverlayAddressTable[i * 2] + 0x7FF) & -0x800;
        if (biggest < size) {
            biggest = size;
            which = i;
        }
    }
    for (i = 0; i < 3; i++) {
        OverlayAddressTable[i * 2 + 1] = OverlayAddressTable[i * 2] + biggest;
    }
    InitMemoryHeap((u8 *)OverlayAddressTable[which * 2 + 1],
                  ((D_80069DE8 - D_80069DE4) | 0x80000000) - OverlayAddressTable[which * 2 + 1]);
}

// 0x8002D650
void SetScreenOffset(int x, int y)
{
    SetGeomOffset((s16)x, (s16)y);
}

// 0x8002D67C
void SetDefaultScreenOffset(void)
{
    SetGeomOffset(0xA0, 0x78);
}

/* Allocates an ordering table of `count` words and a primitive area of `size` bytes in one block (header 0x18
 * bytes: table, count, area, area cursor, area end, flags 4 = has table, 2 = has area). NULL when out of memory. */
// 0x8002D6A0
OtBuf *AllocOrderingTable(int count, int size)
{
    OtBuf *b = (OtBuf *)AllocMemory(count * 4 + (size + 0x18));

    if (b == NULL) {
        return NULL;
    }
    b->f08 = 0;
    b->ot = NULL;
    b->length = count;
    b->flags = 0;
    if (count != 0) {
        b->ot = (u32 *)((u8 *)b + 0x18);
        b->flags |= 4;
    }
    if (size != 0) {
        b->f08 = (u32)((u8 *)b + count * 4 + 0x18);
        b->flags |= 2;
    }
    b->f0C = b->f08;
    b->f10 = b->f08 + size;
    return b;
}

/* Sets the background colour of both display buffers to the three bytes at `rgb`. */
// 0x8002D760
void SetBackgroundColour(const u8 *rgb)
{
    DisplayBuffers[0].r0 = rgb[0];
    DisplayBuffers[0].g0 = rgb[1];
    DisplayBuffers[0].b0 = rgb[2];
    DisplayBuffers[1].r0 = rgb[0];
    DisplayBuffers[1].g0 = rgb[1];
    DisplayBuffers[1].b0 = rgb[2];
}

/* Sets up the double-buffered display: two display/draw environments (buffer 0 shows the area of
 * buffer 1 and vice versa), the ordering tables and primitive buffers of both, and puts buffer 0 on
 * screen. Fatal when an allocation fails. */
// 0x8002D7B0
void InitDoubleBuffer(void)
{
    DrawBuf *buf0 = &DisplayBuffers[0];
    DrawBuf *buf1 = &DisplayBuffers[1];
    OtBuf *ot;
    int i;

    for (i = 0; i < 8; i++) {
        buf0->slots[i] = 0;
        buf1->slots[i] = 0;
    }
    MarkVramRecord(&buf0->view);
    MarkVramRecord(&buf1->view);
    AllocVramRegionMode2(&buf0->view, 0x140, 0x100);
    AllocVramRegionMode2(&buf1->view, 0x140, 0x100);

    /* buffer 0: draws into its own area, shows the area of buffer 1 */
    SetDefDrawEnv(&buf0->clipX, buf0->area.x, buf0->area.y, 0x140, 0xF0);
    SetDefDispEnv(buf0->disp, buf1->area.x, buf1->area.y, 0x140, 0xF0);
    buf0->isbg = 1;
    buf0->dtd = 1;
    buf0->r0 = buf0->g0 = buf0->b0 = 0;
    buf0->clipH = 0xF0;
    buf0->clipW = 0x140;
    buf0->clipX = buf0->area.x;
    buf0->clipY = buf0->area.y;
    ot = AllocOrderingTable(0x400, 0x13880);
    buf0->slots[4] = (u32)ot;
    if (ot == NULL) {
        CORE_FAIL(PsxSourceName, 0x27E);
    }
    buf0->slots[7] = (u32)AllocOrderingTable(2, 0x800);
    if (buf0->slots[7] == 0) {
        CORE_FAIL(PsxSourceName, 0x283);
    }
    buf0->next = buf1;

    /* buffer 1 */
    SetDefDrawEnv(&buf1->clipX, buf1->area.x, buf1->area.y, 0x140, 0xF0);
    SetDefDispEnv(buf1->disp, buf0->area.x, buf0->area.y + 0x10, 0x140, 0xF0);
    SetDefDispEnv(buf1->disp, buf0->area.x, buf0->area.y, 0x140, 0xF0);
    buf1->clipH = 0xF0;
    buf1->clipW = 0x140;
    buf1->clipX = buf1->area.x;
    buf1->clipY = buf1->area.y;
    buf1->slots[4] = (u32)AllocOrderingTable(0x400, 0x13880);
    if (buf1->slots[4] == 0) {
        CORE_FAIL(PsxSourceName, 0x29E);
    }
    buf1->slots[7] = (u32)AllocOrderingTable(2, 0x800);
    if (buf1->slots[7] == 0) {
        CORE_FAIL(PsxSourceName, 0x2A3);
    }

    ot = (OtBuf *)buf0->slots[4];
    buf1->r0 = buf1->g0 = buf1->b0 = 0;
    buf1->isbg = 1;
    buf1->dtd = 1;
    buf1->next = buf0;
    DisplayedBuffer = buf0;
    DrawingBuffer = buf1;

    ClearOTagR(ot->ot, ot->length);
    ot = (OtBuf *)buf1->slots[4];
    ClearOTagR(ot->ot, ot->length);
    ot = (OtBuf *)buf0->slots[7];
    ClearOTagR(ot->ot, ot->length);
    ot = (OtBuf *)buf1->slots[7];
    ClearOTagR(ot->ot, ot->length);

    PutDispEnv(DisplayedBuffer);
    PutDrawEnv(&DisplayedBuffer->clipX);

    ot = (OtBuf *)DrawingBuffer->slots[4];
    PrimitiveBufferCursor = ot->f0C;
    MaxPrimitiveCount = 0;
    PrimitiveCount = 0;
    CurrentOrderingTable = (u32)ot->ot;
    PrimitiveBufferEnd = ot->f10;
    D_8006A094 = 4;
}

/* Frees the 8 pointers of each display buffer and lets ReleaseVramEntry handle both buffers. */
// 0x8002DBF0
void FreeDisplayBuffers(void)
{
    void **second = (void **)((u8 *)DisplayBufferPointers + 0xB8);
    int i;

    for (i = 0; i < 8; i++) {
        if (DisplayBufferPointers[i] != NULL) {
            FreeMemory(DisplayBufferPointers[i]);
            DisplayBufferPointers[i] = NULL;
        }
        if (second[i] != NULL) {
            FreeMemory(second[i]);
            second[i] = NULL;
        }
    }
    ReleaseVramEntry(DrawBufferRects);
    ReleaseVramEntry((u8 *)DrawBufferRects + 0xB8);
}

/* Initialises the GPU and the GTE and clears the whole frame buffer (1024 x 512). */
// 0x8002DC98
void InitGraphicsSystem(void)
{
    Rect r;

    ResetCallback();
    InitGeom();
    ResetGraph(0);
    SetGraphDebug(0);
    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x100);
    StartFrameTimer();
    SetVideoMode(0);
    SetFarColor(0, 0, 0);
    SetBackColor(0, 0, 0);
    SetFogNearFar(0x2400, 0x2800, 0x100);
    r.x = 0;
    r.y = 0;
    r.w = 0x400;
    r.h = 0x200;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
}

/* Copies `a` to `b`, or `b` to `a` when `swap` (low 16 bits) is non-zero. */
// 0x8002DD58
void CopyBuffer(void *a, void *b, u32 size, u32 swap)
{
    if ((u16)swap != 0) {
        CopyBytes(b, a, size);
    } else {
        CopyBytes(a, b, size);
    }
}
