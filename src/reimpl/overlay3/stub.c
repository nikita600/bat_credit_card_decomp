/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* OVL3 0x80010000-0x80010014: hypothetical source file overlay3/stub.c (likely; extent and name are ours) - name is a guess */

#include "game.h"

// 0x80010000
/* Empty handler (the original slot starts with the header word 6, then returns at once). */
void EmptyOverlay3Handler(void)
{
}

// 0x8001000C
/* Empty handler. */
void EmptyOverlay3Handler2(void)
{
}
