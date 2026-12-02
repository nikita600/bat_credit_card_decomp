/* Host build of the software GTE of the PC port, for tools/difftest.py (loaded with ctypes). The difftest only needs
 * a deterministic GTE that behaves the same for the original code and the C code. Built by tools/difftest_gte.py. */
#include "../platform/pc/src/graphics/gte.c"

void Host_SetState(const unsigned int *regs)      /* 32 data registers, then 32 control registers */
{
    memcpy(D, regs, sizeof(D));
    memcpy(C, regs + 32, sizeof(C));
}

void Host_GetState(unsigned int *regs)
{
    memcpy(regs, D, sizeof(D));
    memcpy(regs + 32, C, sizeof(C));
}

unsigned int Host_Cfc2(int n)
{
    return C[n & 31];
}
