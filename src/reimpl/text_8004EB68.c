/* Unattributed code 0x8004EB68-0x8004EC00 (segment text_8004EB68): memory card file name decoding.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Turns the first four characters of `name` into a byte: every character selects a 16 bit value from a table
 * (index = (c - '0') & 0x1F); the first and the third value are scaled by 16, the four are added. */
// 0x8004EB68
int HashSubFileName(const u8 *name)
{
    u32 a = CardNameCharTable[(name[0] - '0') & 0x1F];
    u32 b = CardNameCharTable[(name[1] - '0') & 0x1F];
    u32 c = CardNameCharTable[(name[2] - '0') & 0x1F];
    u32 d = CardNameCharTable[(name[3] - '0') & 0x1F];

    return (u8)(d + (c << 4) + b + (a << 4));
}
