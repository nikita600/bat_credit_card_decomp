/* OVERLAY3.OVL (20 bytes, load address unconfirmed, placeholder 0x80010000): a stub overlay, probably stripped developer cheats.
 * The file is a header word (6), then two empty functions (`jr ra; nop`). The C version of func_80010000 replaces the word and
 * the first return with one empty function, which behaves the same when called; the header word is not kept (reimplementation,
 * not byte matching). */
#include "game.h"

// 0x80010000
/* Empty handler (the original slot starts with the header word 6, then returns at once). */
void func_80010000(void)
{
}

// 0x8001000C
/* Empty handler. */
void func_8001000C(void)
{
}
