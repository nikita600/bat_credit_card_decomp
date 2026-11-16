/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls */
/* OVERLAY2.OVL 0x800A7290: tail of the camera code (source/overlay2/cameras.c-like): camera set-up. */
#include "ovl2.h"

// 0x800A7290
/* Creates the two camera file slots (state functions func_800A7FC0 and func_800A7918, both with parameter 0x8C): each
 * slot gets its camera block initialised by func_800A71F8 and is queued in the game slot list D_800D2AA8[0]. The request
 * of the first slot goes to D_800D2AD4[0], the one of the second to D_800D2AD0; the first camera is then set up with
 * func_800A73C8. A failed slot allocation is a fatal error. */
void func_800A7290(void)
{
    FileSlot *slot;

    slot = func_80050364((FileCb)func_800A7FC0, 0x8C);
    if (slot == 0) {
        CORE_FAIL(D_8008E4F0, 0x26D);
    }
    func_800A71F8(slot->request, slot);
    func_800507C8(D_800D2AA8[0], slot);
    D_800D2AD4[0] = (u8 *)slot->request;
    slot = func_80050364((FileCb)func_800A7918, 0x8C);
    if (slot == 0) {
        CORE_FAIL(D_8008E4F0, 0x277);
    }
    func_800A71F8(slot->request, slot);
    func_800507C8(D_800D2AA8[0], slot);
    D_800D2AD0 = (u32)slot->request;
    func_800A73C8(D_800D2AD4[0]);
}
