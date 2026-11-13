/* Code between source/mocap/mocap.c and source/mocap/bsf_bmc.c: matrix builders and small helpers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))
#define WAVE(angle) ((int)D_80062C50[(angle) & 0xFFF])     /* sine of a 12-bit angle, 12-bit fixed point */
#define COS(angle) WAVE((angle) + 0x400)

/* Returns the flag in D_8006A038 and clears it. */
// 0x80028E08
u8 func_80028E08(void)
{
    u8 v = D_8006A038;

    D_8006A038 = 0;
    return v;
}

/* 3 when any of the six objects has bit 0 of its flags set, otherwise 1. */
// 0x800293C0
int func_800293C0(void)
{
    int i, n = 0;

    for (i = 0; i < 6; i++) {
        if (*(u16 *)(D_8006A1F0 + 0x11CC * i) & 1) {
            n++;
        }
    }
    return n > 0 ? 3 : 1;
}

/* Identity matrix (1.0 = 0x1000), no translation. */
// 0x8002940C
void func_8002940C(Matrix *m)
{
    m->m[0][0] = 0x1000;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = 0x1000;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

/* Rotation about the X axis. */
// 0x80029448
void func_80029448(int angle, Matrix *m)
{
    int c = COS(angle);
    int s = WAVE(angle);

    m->m[0][0] = 0x1000;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[2][0] = 0;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[1][1] = c;
    m->m[1][2] = -s;
    m->m[2][1] = s;
    m->m[2][2] = c;
}

/* Rotation about the Y axis. */
// 0x800294C0
void func_800294C0(int angle, Matrix *m)
{
    int c = COS(angle);
    int s = WAVE(angle);

    m->m[0][1] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][2] = 0;
    m->m[2][1] = 0;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[0][2] = s;
    m->m[2][0] = -s;
    m->m[0][0] = c;
    m->m[2][2] = c;
}

/* Rotation about the Z axis. */
// 0x80029538
void func_80029538(int angle, Matrix *m)
{
    int c = COS(angle);
    int s = WAVE(angle);

    m->m[0][2] = 0;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = 0x1000;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[0][1] = -s;
    m->m[0][0] = c;
    m->m[1][0] = s;
    m->m[1][1] = c;
}

/* Rotation from three angles (a: first, b: middle, c: last); the translation is cleared. */
// 0x800295B0
void func_800295B0(int a, int b, int c, Matrix *m)
{
    int cA = COS(a), cB = COS(b), cC = COS(c);
    int sA = WAVE(a), sB = WAVE(b), sC = WAVE(c);
    int acc = MUL(cA, cC);       /* cos a * cos c */
    int acs = MUL(cA, sC);
    int asc = MUL(sA, cC);
    int ass = MUL(sA, sC);
    int bc = MUL(cB, cC);
    int bs = MUL(cB, sC);
    int asb = MUL(asc >> 12, sB);
    int ssb = MUL(ass >> 12, sB);
    int sab = MUL(sA, cB);
    int ccb = MUL(acc >> 12, sB);
    int csb = MUL(acs >> 12, sB);
    int cab = MUL(cA, cB);

    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[2][0] = -sB;
    m->m[0][0] = bc >> 12;
    m->m[1][0] = bs >> 12;
    m->m[2][1] = sab >> 12;
    m->m[1][1] = (acc + ssb) >> 12;
    m->m[0][1] = (asb - acs) >> 12;
    m->m[0][2] = (ass + ccb) >> 12;
    m->m[2][2] = cab >> 12;
    m->m[1][2] = (csb - asc) >> 12;
}

/* Symmetric matrix 1 + k * p * p^T for a vector p of three 16-bit values, scaled by value - 0x1000. */
// 0x80029750
void func_80029750(int value, void *extra, Matrix *m)
{
    const s16 *p = (const s16 *)extra;
    int k = value - 0x1000;
    int e0 = MUL(p[0], k) >> 12;
    int e1 = MUL(p[1], k) >> 12;
    int e2 = MUL(p[2], k) >> 12;
    int p00 = MUL(p[0], e0);
    int p11 = MUL(p[1], e1);
    int p01 = MUL(p[0], e1);
    int p02 = MUL(p[0], e2);
    int p12 = MUL(p[1], e2);
    int p22 = MUL(p[2], e2);

    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[1][0] = (u32)p01 >> 12;
    m->m[0][1] = (u32)p01 >> 12;
    m->m[2][0] = (u32)p02 >> 12;
    m->m[0][2] = (u32)p02 >> 12;
    m->m[0][0] = (p00 >> 12) + 0x1000;
    m->m[1][1] = (p11 >> 12) + 0x1000;
    m->m[2][1] = (u32)p12 >> 12;
    m->m[1][2] = (u32)p12 >> 12;
    m->m[2][2] = (p22 >> 12) + 0x1000;
}
