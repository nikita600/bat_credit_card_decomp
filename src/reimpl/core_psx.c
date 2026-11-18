/* source/core/psx.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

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
