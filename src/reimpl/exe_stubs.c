/* Trivial functions of the main EXE: empty handlers, constant returns, one setter.
 * Reimplementation (behaviour-equivalent, not byte-matching).
 * Not here: RenderPolys_2 (0x80020A98) is a jump into the hand-written GTE routine RenderPolys
 * with its own register convention and stays in asm until the GTE phase. */
#include "game.h"

// 0x80020004
void func_80020004(void)
{
}

// 0x80025AE0
void func_80025AE0(void)
{
}

// 0x80026FF0
void SsUtVibrateOn(void)
{
}

// 0x80026FF8
void Actors_Empty(void)
{
}

// 0x800277A0
void func_800277A0(void)
{
}

// 0x80027864
void func_80027864(void)
{
}

/* Stores `value` at offset 0x14 of `obj` (called from the player code in OVL2). */
// 0x80027E24
void func_80027E24(u32 *obj, u32 value)
{
    obj[5] = value;
}

// 0x8002E978
int UnkHandler(void)
{
    return 0;
}

// 0x80035C84
int func_80035C84(void)
{
    return 0;
}

// 0x8003E5BC
void func_8003E5BC(void)
{
}

// 0x8004C3D4
int func_8004C3D4(s16 *flag)
{
    return 2;
}

// 0x8004D444
void func_8004D444(void)
{
}

// 0x8004FC48
int func_8004FC48(void)
{
    return 1;
}

// 0x800502D8
int func_800502D8(void)
{
    return 0;
}

// 0x800502E0
int func_800502E0(void)
{
    return 0;
}

// 0x800502E8
int Core_Load_Config(const char *name, char *buf)
{
    return 0;
}
