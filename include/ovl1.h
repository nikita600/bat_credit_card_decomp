#ifndef OVL1_H
#define OVL1_H
/* Data of OVERLAY1 (front end); all of it lies outside the gp window. */
#include "game.h"

extern u32 D_80096950 FAR_DATA;
extern u16 D_80096608[] FAR_DATA;
extern u8 D_80096E18[] FAR_DATA;
extern u8 D_80096E48[] FAR_DATA;
extern u8 D_80096E78[] FAR_DATA;
extern u8 D_80096EA8[] FAR_DATA;
extern u32 D_8009693C FAR_DATA;         /* random number state */
extern u16 D_80096946 FAR_DATA;
extern u16 D_80096948 FAR_DATA;
extern u16 D_8009694A FAR_DATA;
extern u8 D_80097ED8[] FAR_DATA;        /* 256 rows of 257 bytes (a 256 x 256 map with one spare byte per row) */

extern s32 D_80096458 FAR_DATA;         /* number of entries of D_80096968 */
extern s32 D_80096460 FAR_DATA;
extern s16 D_800966F0 FAR_DATA;
extern u16 D_80096ED0 FAR_DATA;
extern s32 D_80096968[] FAR_DATA;
extern u16 D_8008D024[] FAR_DATA;
extern u16 D_8008D034[] FAR_DATA;
extern u32 D_80071DB8[] FAR_DATA;
extern u32 D_8006A070 FAR_DATA;
extern u16 D_80082B48[];
extern u16 D_80082B8E FAR_DATA;
extern char *D_80071F78 FAR_DATA;
extern char *D_80071F7C FAR_DATA;
extern char *D_80071F80 FAR_DATA;
extern char *D_80071F84 FAR_DATA;
extern char *D_80071F8C FAR_DATA;

void func_8004B3E4(int x, char *s);
void func_80093088(int a);
s16 func_80094C54(void);
void func_80050558(void);
void func_8004209C(u32 a);
#endif
