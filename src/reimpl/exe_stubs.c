/* Trivial functions of the main EXE: empty handlers, constant returns, one setter.
 * Reimplementation (behaviour-equivalent, not byte-matching).
 * Not here: RenderPolyHandler2 (0x80020A98) is a jump into the hand-written GTE routine RenderPolyHandler
 * with its own register convention and stays in asm until the GTE phase. */
#include "game.h"

// 0x80020004
void EmptyRenderFunc(void)
{
}

// 0x80025AE0
void EmptyRayConeFunc(void)
{
}

// 0x80026FF8
void EmptyActorsFunc(void)
{
}

// 0x800277A0
void EmptyActorFunc(void)
{
}

// 0x80027864
void EmptyActorFunc2(void)
{
}

/* Stores `value` at offset 0x14 of `obj` (called from the player code in OVL2). */
// 0x80027E24
void SetObjectField14(u32 *obj, u32 value)
{
    obj[5] = value;
}

// 0x8002E978
int NullChunkHandler(void)
{
    return 0;
}

// 0x80035C84
int NoOpReturnZero(void)
{
    return 0;
}

// 0x8003E5BC
void EmptyMenuFunc(void)
{
}

// 0x8004C3D4
int ReturnTwoCallback(s16 *flag)
{
    return 2;
}

// 0x8004D444
void EmptyDebugFunc2(void)
{
}

// 0x8004FC48
int IsCdAvailable(void)
{
    return 1;
}

// 0x800502D8
int ReturnZeroStub(void)
{
    return 0;
}

// 0x800502E0
int ReturnZeroStub2(void)
{
    return 0;
}

// 0x800502E8
int LoadConfigFile(const char *name, char *buf)
{
    return 0;
}
