#ifndef OVL5_H
#define OVL5_H
/* Data and prototypes of OVERLAY5 (Batcomputer screens, source/overlay5/batcomp2.c, loaded at 0x80010000).
 * Overlay data lies outside the gp window, hence FAR_DATA. */
#include "game.h"

extern char D_8001005C[] FAR_DATA;              /* "source/overlay5/batcomp2.c" */
extern u8 D_80069DEC[] FAR_DATA;                /* white colour triple for the texture quad drawer */
extern const char *D_80071DB8[] FAR_DATA;       /* command name strings (EXE data) */
extern u8 D_800D28B1 FAR_DATA;                  /* frame step (EXE data) */
extern u8 D_800D1BAC[] FAR_DATA;                /* controller button table, 54 bytes per entry */
extern s16 D_800D3DB8 FAR_DATA, D_800D3DBA FAR_DATA, D_800D3DBC FAR_DATA;
extern s16 D_800D1C56 FAR_DATA, D_800D1C20 FAR_DATA, D_800D1C58 FAR_DATA, D_800D1C22 FAR_DATA;
extern u32 D_800D1BA4 FAR_DATA;                 /* saved ordering table pointer while the icon strip is drawn */

/* One entry of the list that func_80010FE4 builds from the bat computer's data records (0x1C bytes). */
typedef struct BcEntry {
    s16 id;                      /* 0x00 */
    s16 f02;
    s16 f04;
    s16 pad06;
    u32 w08;                     /* 0x08 */
    u32 w0C;
    int (*fn)(void);             /* 0x10 */
    s16 index;                   /* 0x14: index of the record */
    s16 f16;
    s16 f18;
    s16 pad1A;
} BcEntry;

/* The big state of the bat computer (D_800159A0 points to it, 0x15E0 bytes). Only the fields the ported code uses. */
typedef struct BcState {
    u8 pad00[0x0A];
    s16 f0A;                     /* 0x0A */
    u16 f0C;                     /* 0x0C */
    u16 f0E;                     /* 0x0E */
    u8 pad10[4];
    u16 f14;                     /* 0x14 */
    u16 f16;                     /* 0x16 */
    s16 f18;                     /* 0x18 */
    u8 f1A;                      /* 0x1A */
    u8 f1B;                      /* 0x1B */
    u8 pad1C[4];
    u8 *buf20;                   /* 0x20 */
    u8 pad24[0x4D8 - 0x24];
    s16 f4D8;                    /* 0x4D8 */
    u8 pad4DA[0x4E4 - 0x4DA];
    u32 f4E4;                    /* 0x4E4 */
    u16 f4E8[4];                 /* 0x4E8 */
    u16 f4F0[4];                 /* 0x4F0 */
    u8 pad4F8[0x540 - 0x4F8];
    u16 f540;
    u16 f542;
    u8 pad544[4];
    u16 f548;
    u16 f54A;
    u16 f54C;
    u8 pad54E[2];
    u32 f550;
    u8 pad554[0x954 - 0x554];
    char text954[0x400];         /* 0x954 */
    char text_D54[1];            /* 0xD54: name / text buffer */
} BcState;

extern BcState *D_800159A0 FAR_DATA;
extern BcEntry *D_800158A4 FAR_DATA;
extern s16 D_800158A8 FAR_DATA;
extern u16 D_800158AA FAR_DATA;
extern u16 D_800159B0 FAR_DATA, D_800159B2 FAR_DATA, D_8001661C FAR_DATA;
extern u8 D_800159B8[] FAR_DATA;                /* 6 records of 0x210 bytes (text lines of the message box) */

u16 func_800BF044(u16 pad);
u16 func_800BF0D4(u16 pad);
u16 *func_800BED5C(u16 id);
void func_8003D748(u32 index, u8 r, u8 g, u8 b);
void func_8003D730(int x, int y, int w, int h);
u16 func_8003D814(u32 index, int ch);
void Core_CopyTo(void *dst, const void *src, u32 n);
void func_80010214(u32 v);
void func_80010734(void);
void func_80010380(void);
void func_80010398(void);

#endif
