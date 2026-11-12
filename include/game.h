#ifndef GAME_H
#define GAME_H

#include "types.h"

/* Declarations for code and data that still live in the original assembly.
 * Names come from symbol_addrs.txt; D_<addr> names are data we do not understand yet. */

/* source/core/strings.c */
extern char D_800234A0[];       /* "source/core/strings.c" */
extern u32 D_80069F88;          /* debug context passed to Debug_Exception */
extern u32 D_80069F90;          /* debug context passed to Debug_Exception_2 */
extern u16 D_8006A080;
extern u16 D_8006A082;
extern u32 D_8006A084;
extern u32 Strings_SlotTable[]; /* 4 entries of 5 words; first word 0 = free */

int GetMcdAssetPtr(int id, int kind);
void *Memory_Alloc(u32 size);
void Asset_Clean_Data(void *ptr);
void Debug_Exception(u32 ctx);
void Debug_Exception_2(u32 ctx, int a, const char *file, int line, int b);
void Core_HaltProgram(void);

/* Report a fatal error the way the original asserts do, then halt. */
#define CORE_FAIL(file, line)                                  \
    do {                                                       \
        Debug_Exception(D_80069F88);                           \
        Debug_Exception_2(D_80069F90, 1, (file), (line), 0);   \
        Core_HaltProgram();                                    \
    } while (0)

#endif
