/* PC backend: small pieces of the original that exist only as asm fragments (no C function in src/reimpl). */

void SetDefaultSlotBlockSize(unsigned size);

/* 0x80050300: rounds the size up to 4 and runs into SetDefaultSlotBlockSize (a fragment in the original EXE). */
void SetDefaultSlotBlockSizeRounded(unsigned size)
{
    SetDefaultSlotBlockSize((size + 3) & ~3u);
}
