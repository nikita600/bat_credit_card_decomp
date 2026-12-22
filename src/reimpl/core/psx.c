/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8002D27C-0x8002DD94: hypothetical source file core/psx.c (likely; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/psx.h"
#include "core/memory.h"
#include "core/vram.h"
#include "core/debug.h"

#ifdef PLATFORM_PC
#include "plat_host.h"
#endif

/* Verified: all functions pass tools/difftest.py (-n 1500, no aborted runs) and a mutation check (a changed constant
 * or operator makes the test fail). The setups are in tools/difftest_cases/registry.py. What the tests rely on:
 *  - LookupArctan is called with 0 <= a <= b and b != 0 (the original traps on a zero divisor, this code does not).
 *  - GetVectorAngle compares the magnitudes unsigned, as the original does (sltu); this only matters for INT_MIN.
 *  - BuildRotationMatrix writes only the 9 halfwords of the matrix; the pad and t[] stay as they were.
 *  - RotateVectorByAngles / RotateVectorByAnglesAdd are tested through the trace of BuildRotationMatrix and ApplyMatrix (stubs that fill
 *    the matrix and the result vector).
 *
 * TODO(integrate):
 *  1. include/game.h: move the declarations from the "local to text_8002DBF0.c" section into game.h and delete
 *     them here (BuildRotationMatrix is already declared there; keep that prototype).
 *  2. config/symbols/symbol_addrs.txt: the purposes below are guesses from the code, rename only when sure, then re-run splat:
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
void CopyBytes(void *dst, const void *src, u32 size);

void StartFrameTimer(void);

// 0x8002D27C
/* Ends the frame: waits for the drawing, shows the buffer that was drawn into, draws its ordering tables, clears
 * the ones of the other buffer, swaps the two and starts the next frame in the new draw buffer (primitive pool
 * of its slot 4); keeps the highest primitive count of a frame in MaxPrimitiveCount and the last one in LastFramePrimCount. */
void EndFrame(void)
{
    int i;
    OtBuf *b;
    OtBuf *b2;
    DrawBuf *draw;
    DrawBuf *show;
    u32 count;

    DrawSync(0);
    ResetRCnt(0xF2000001);
    PutDispEnv(DisplayedBuffer);
    PutDrawEnv(&DisplayedBuffer->clipX);
    for (i = 0; i < 8; i++) {
        b = DrawingBuffer->slots[i];
        if (b != NULL) {
            DrawOTag(b->ot + b->length - 1);
        }
        b2 = DisplayedBuffer->slots[i];
        if (b2 != NULL) {
            ClearOTagR(b2->ot, DrawingBuffer->slots[i]->length);
            b2 = DisplayedBuffer->slots[i];
            b2->primCursor = b2->primStart;
        }
    }
    draw = DrawingBuffer->next;
    show = DisplayedBuffer->next;
    count = PrimitiveCount;
    DisplayedBuffer = show;
    DrawingBuffer = draw;
    b = draw->slots[4];
    PrimitiveBufferCursor = b->primCursor;
    CurrentOrderingTable = b->ot;
    OtBufferSlot = 4;
    PrimitiveBufferEnd = draw->slots[4]->primEnd;
    if ((s32)MaxPrimitiveCount < (s32)count) {
        MaxPrimitiveCount = count;
    }
    LastFramePrimCount = count;
    PrimitiveCount = 0;
}

// 0x8002D3E8
/* Clears the ordering tables of both buffers (swapping them twice) and restarts the primitive pool of the draw buffer. */
void ClearOrderingTables(void)
{
    int k;
    int i;
    OtBuf *b;

    for (k = 0; k < 2; k++) {
        for (i = 0; i < 8; i++) {
            b = DisplayedBuffer->slots[i];
            if (b != NULL) {
                ClearOTagR(b->ot, DrawingBuffer->slots[i]->length);
                b = DisplayedBuffer->slots[i];
                b->primCursor = b->primStart;
            }
        }
        DisplayedBuffer = DisplayedBuffer->next;
        DrawingBuffer = DrawingBuffer->next;
    }
    b = DrawingBuffer->slots[4];
    PrimitiveBufferCursor = b->primCursor;
    CurrentOrderingTable = b->ot;
    OtBufferSlot = 4;
    PrimitiveBufferEnd = DrawingBuffer->slots[4]->primEnd;
}

#ifdef PLATFORM_PC
#define FREE_OT_BUFFER(p) Plat_PacketFree(p)
/* The PS1 heap size behind the overlay areas: HeapAreaEnd - HeapAreaStart (0x801FC000) minus the start of the first overlay area. */
#define HEAP_BYTES_TOTAL (0x801FC000u - 0x8008CC90u)
#else
#define FREE_OT_BUFFER(p) FreeAlignedMemory(p)
#endif

// 0x8002D4E0
/* Resolves the imported load addresses for the three overlay slots. */
void SetupOverlays(void)
{
    u16 i = 0;

    do {
#ifdef PLATFORM_PC
        OverlayDescriptors[i].address = NULL;   /* the file is read into a temporary buffer by LoadOverlay */
#else
        OverlayDescriptors[i].address = (u8 *)OverlayAddressTable[i * 2];
#endif
        i++;
    } while (i < 3);
}

// 0x8002D534
/* Loads overlay `idx`; LoadedOverlayNumber is -1 while it loads and holds the number once it succeeded. */
void LoadOverlayByIndex(int idx)
{
    LoadedOverlayNumber = -1;
    if (LoadOverlay(&OverlayDescriptors[(s16)idx]) == 0) {
        LoadedOverlayNumber = idx;
    }
}

// 0x8002D590
/* Gives all three overlay areas the size of the largest one (rounded up to 0x800) and hands what lies behind the
 * largest area, up to HeapAreaEnd - HeapAreaStart (with bit 31), to InitMemoryHeap. */
void SizeOverlayAreas(void)
{
    u32 biggest = 0;
    u32 which = 0;
    u32 i;
    u32 size;
#ifndef PLATFORM_PC
    u8 *heapStart;
#endif

    for (i = 0; i < 3; i++) {
        size = (OverlayAddressTable[i * 2 + 1] - OverlayAddressTable[i * 2] + 0x7FF) & -0x800;
        if (biggest < size) {
            biggest = size;
            which = i;
        }
    }
#ifdef BAT_ORIGINAL_LAYOUT
    for (i = 0; i < 3; i++) {                  /* the original also records the new ends of the areas */
        OverlayAddressTable[i * 2 + 1] = OverlayAddressTable[i * 2] + biggest;
    }
    heapStart = (u8 *)OverlayAddressTable[which * 2 + 1];
#elif !defined(PLATFORM_PC)
    heapStart = OverlayDescriptors[which].address + biggest;
#endif
#ifdef PLATFORM_PC
    /* The host heap keeps the size of the PS1 one (the game is tuned to it): HEAP_BYTES_TOTAL minus the biggest overlay area. */
    (void)which;
    InitMemoryHeap(NULL, HEAP_BYTES_TOTAL - biggest);
#else
    InitMemoryHeap(heapStart, (u8 *)HEAP_TOP_ADDRESS - heapStart);
#endif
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

// 0x8002D6A0
/* Allocates an ordering table of `count` words and a primitive area of `size` bytes in one block with their descriptor.
 * Returns NULL when out of memory. */
OtBuf *AllocOrderingTable(int count, int size)
{
#ifdef PLATFORM_PC
    OtBuf *b = Plat_PacketAlloc(sizeof(*b) + count * sizeof(*b->ot) + size);   /* tags hold 24 address bits: see ram.c */
#else
    OtBuf *b = AllocAlignedMemory(sizeof(*b) + count * sizeof(*b->ot) + size);
#endif

    if (b == NULL) {
        return NULL;
    }
    b->primStart = 0;
    b->ot = NULL;
    b->length = count;
    b->flags = 0;
    if (count != 0) {
        b->ot = (u32 *)(b + 1);
        b->flags |= 4;
    }
    if (size != 0) {
        b->primStart = (u8 *)((u32 *)(b + 1) + count);
        b->flags |= 2;
    }
    b->primCursor = b->primStart;
    b->primEnd = b->primStart != NULL ? b->primStart + size : NULL;
    return b;
}

// 0x8002D760
/* Sets the background colour of both display buffers to the three bytes at `rgb`. */
void SetBackgroundColour(const u8 *rgb)
{
    DisplayBuffers[0].r0 = rgb[0];
    DisplayBuffers[0].g0 = rgb[1];
    DisplayBuffers[0].b0 = rgb[2];
    DisplayBuffers[1].r0 = rgb[0];
    DisplayBuffers[1].g0 = rgb[1];
    DisplayBuffers[1].b0 = rgb[2];
}

// 0x8002D7B0
/* Sets up the double-buffered display: two display/draw environments (buffer 0 shows the area of
 * buffer 1 and vice versa), the ordering tables and primitive buffers of both, and puts buffer 0 on
 * screen. Fatal when an allocation fails. */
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
    buf0->slots[4] = ot;
    if (ot == NULL) {
        CORE_FAIL(PsxSourceName, 0x27E);
    }
    buf0->slots[7] = AllocOrderingTable(2, 0x800);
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
    buf1->slots[4] = AllocOrderingTable(0x400, 0x13880);
    if (buf1->slots[4] == 0) {
        CORE_FAIL(PsxSourceName, 0x29E);
    }
    buf1->slots[7] = AllocOrderingTable(2, 0x800);
    if (buf1->slots[7] == 0) {
        CORE_FAIL(PsxSourceName, 0x2A3);
    }

    ot = buf0->slots[4];
    buf1->r0 = buf1->g0 = buf1->b0 = 0;
    buf1->isbg = 1;
    buf1->dtd = 1;
    buf1->next = buf0;
    DisplayedBuffer = buf0;
    DrawingBuffer = buf1;

    ClearOTagR(ot->ot, ot->length);
    ot = buf1->slots[4];
    ClearOTagR(ot->ot, ot->length);
    ot = buf0->slots[7];
    ClearOTagR(ot->ot, ot->length);
    ot = buf1->slots[7];
    ClearOTagR(ot->ot, ot->length);

    PutDispEnv(DisplayedBuffer);
    PutDrawEnv(&DisplayedBuffer->clipX);

    ot = DrawingBuffer->slots[4];
    PrimitiveBufferCursor = ot->primCursor;
    MaxPrimitiveCount = 0;
    PrimitiveCount = 0;
    CurrentOrderingTable = ot->ot;
    PrimitiveBufferEnd = ot->primEnd;
    OtBufferSlot = 4;
}

// 0x8002DBF0
/* Frees the 8 pointers of each display buffer and lets ReleaseVramEntry handle both buffers. */
void FreeDisplayBuffers(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (DisplayBuffers[0].slots[i] != 0) {
            FREE_OT_BUFFER(DisplayBuffers[0].slots[i]);
            DisplayBuffers[0].slots[i] = 0;
        }
        if (DisplayBuffers[1].slots[i] != 0) {
            FREE_OT_BUFFER(DisplayBuffers[1].slots[i]);
            DisplayBuffers[1].slots[i] = 0;
        }
    }
    ReleaseVramEntry(&DisplayBuffers[0].view);
    ReleaseVramEntry(&DisplayBuffers[1].view);
}

// 0x8002DC98
/* Initialises the GPU and the GTE and clears the whole frame buffer (1024 x 512). */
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

// 0x8002DD58
/* Copies `a` to `b`, or `b` to `a` when `swap` (low 16 bits) is non-zero. */
void CopyBuffer(void *a, void *b, u32 size, u32 swap)
{
    if ((u16)swap != 0) {
        CopyBytes(b, a, size);
    } else {
        CopyBytes(a, b, size);
    }
}
