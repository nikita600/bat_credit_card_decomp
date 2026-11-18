/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls */
/* OVERLAY2.OVL 0x800A7290: tail of the camera code (source/overlay2/cameras.c-like): camera set-up. */
#include "ovl2.h"

// 0x800A7290
/* Creates the two camera file slots (state functions PlayerCameraTask and CameraTask, both with parameter 0x8C): each
 * slot gets its camera block initialised by ResetCameraBlock and is queued in the game slot list D_800D2AA8[0]. The request
 * of the first slot goes to D_800D2AD4[0], the one of the second to D_800D2AD0; the first camera is then set up with
 * SetCurrentCameraBlock. A failed slot allocation is a fatal error. */
void CreateCameraSlots(void)
{
    FileSlot *slot;

    slot = AllocFileSlot((FileCb)PlayerCameraTask, 0x8C);
    if (slot == 0) {
        CORE_FAIL(D_8008E4F0, 0x26D);
    }
    ResetCameraBlock(slot->request, slot);
    AppendSlot(D_800D2AA8[0], slot);
    D_800D2AD4[0] = (u8 *)slot->request;
    slot = AllocFileSlot((FileCb)CameraTask, 0x8C);
    if (slot == 0) {
        CORE_FAIL(D_8008E4F0, 0x277);
    }
    ResetCameraBlock(slot->request, slot);
    AppendSlot(D_800D2AA8[0], slot);
    D_800D2AD0 = (u32)slot->request;
    SetCurrentCameraBlock(D_800D2AD4[0]);
}
