/* Code between source/mocap/mocap.c and source/mocap/bsf_bmc.c: matrix builders and small helpers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))
#define WAVE(angle) ((int)D_80062C50[(angle) & (ANGLE_FULL - 1)])     /* sine of a 12-bit angle, result scaled by ONE */
#define COS(angle) WAVE((angle) + ANGLE_QUARTER)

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

/* Identity matrix (1.0 = ONE), no translation. */
// 0x8002940C
void func_8002940C(Matrix *m)
{
    m->m[0][0] = ONE;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = ONE;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = ONE;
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

    m->m[0][0] = ONE;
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
    m->m[1][1] = ONE;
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
    m->m[2][2] = ONE;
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

/* Symmetric matrix 1 + k * p * p^T for a vector p of three 16-bit values, scaled by value - ONE. */
// 0x80029750
void func_80029750(int value, void *extra, Matrix *m)
{
    const s16 *p = (const s16 *)extra;
    int k = value - ONE;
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
    m->m[0][0] = (p00 >> 12) + ONE;
    m->m[1][1] = (p11 >> 12) + ONE;
    m->m[2][1] = (u32)p12 >> 12;
    m->m[1][2] = (u32)p12 >> 12;
    m->m[2][2] = (p22 >> 12) + ONE;
}

/* Command byte queues of the units (three bytes at 0x11BC of the state block) and their interpreters. */
extern const u16 D_80022A88[], D_80022A98[];       /* sound ids by command nibble */
extern u32 D_800D2A9C[];
void func_8004215C(const s32 *pos, int sound, int a, int b);
void *func_800BDDD4(const s32 *pos, void *obj, void *queue, int id);       /* overlay function, TODO: name */
void func_80094D6C(void *obj);                                             /* overlay function, TODO: name */
void func_800965E8(void *obj, const s32 *pos);                             /* overlay function, TODO: name */
void func_80041B14(void *obj, int sound);
void func_800C1798(void *obj);                                             /* overlay function, TODO: name */
int func_800C8630(void *obj);                                              /* overlay function, TODO: name */

#define QBYTE(state, i) (((u8 *)(state))[0x11BC + (i)])

/* Runs the three queued command bytes of the player's state block (obj + 0x68), clearing each one. */
// 0x80028E18
void func_80028E18(int unused, u8 *obj, s32 *pos)
{
    u8 *info = *(u8 **)(obj + 0x64);
    u8 *state = *(u8 **)(obj + 0x68);
    u16 i;

    for (i = 0; i < 3; i++) {
        int cmd = QBYTE(state, i);
        int low = cmd & 0xF;

        if (cmd >= 0xD8) {
            if (cmd >= 0xF0) {
                if (cmd == 0xF9) {
                    ((s16 *)pos)[9] = (((u16 *)pos)[9] - ANGLE_QUARTER) & (ANGLE_FULL - 1);
                } else if (cmd == 0xF8) {
                    ((s16 *)pos)[9] = (((u16 *)pos)[9] + ANGLE_QUARTER) & (ANGLE_FULL - 1);
                } else if (cmd == 0xFA) {
                    ((s16 *)pos)[9] = (((u16 *)pos)[9] + (ANGLE_FULL / 2)) & (ANGLE_FULL - 1);
                }
            } else if (cmd >= 0xE8) {
                ModelEntry *e = Models_GetEntry(6);
                e->link &= ~(1 << (cmd & 7));
            } else if (cmd >= 0xE0) {
                ModelEntry *e = Models_GetEntry(6);
                e->link |= 1 << (low & 7);
            } else {
                func_800420E4(pos, D_80022A88[low]);
            }
        } else if (cmd >= 0xD2) {
            func_800420E4(pos, D_80022A88[low]);
        } else if (cmd == 0x20 || (cmd >= 0x10 && cmd < 0x13)) {
            if (info[0x38 + info[0x27]] != 0) {
                u32 *q = (u32 *)(state + 0x1108);

                if (q[0] != 0 || q[1] != 0 || q[2] != 0) {
                    void *r = func_800BDDD4(pos, obj, q, info[0x27]);

                    if (r != NULL) {
                        func_80050780((void *)D_800D2A9C[0], r);
                        func_80094D6C(info);
                    }
                }
            }
        } else if (cmd == 0x1F) {
            func_80038888();
        } else if (cmd == 0x44) {
            func_800965E8(obj, pos);
        } else if (cmd >= 0xD0 && cmd < 0xD2) {
            if (!(*(u32 *)(obj + 0x58) & 0x200)) {
                *(u16 *)state |= 0x1000;
                func_8004215C(pos, (*(u32 *)(obj + 0x58) & 1) ? 0x24 : D_80022A88[low], 0, 0x96);
            }
        }
        QBYTE(state, i) = 0;
    }
}

/* Same for an enemy/actor: the queue is at obj + 0x38, results go to the flags u16 at 0x86. */
// 0x8002914C
void func_8002914C(int unused, u8 *obj, s32 *pos)
{
    u8 *state = *(u8 **)(obj + 0x38);
    u16 i;

    for (i = 0; i < 3; i++) {
        int cmd = QBYTE(state, i);
        int low = cmd & 0xF;
        int attack = 0;

        if (cmd >= 0xD8) {
            if (cmd >= 0xF0) {
                if (cmd == 0xFB) {
                    func_800C1798(obj);
                }
            } else if (cmd >= 0xE8) {
                *(u16 *)(obj + 0x86) &= ~(1 << (low - 8));
            } else if (cmd >= 0xE0) {
                *(u16 *)(obj + 0x86) |= 1 << low;
            } else {
                func_80041B14(obj, D_80022A98[low]);
            }
        } else if (cmd >= 0xD0) {
            func_800420E4(pos, D_80022A88[low]);
        } else if (cmd == 0x14 || cmd == 0x40 || (cmd >= 0x10 && cmd < 0x13)) {
            attack = 1;
        } else if (cmd == 0x18) {
            *(u16 *)(obj + 0x86) = 0xFFFF;
        } else if (cmd == 0x17) {
            *(u16 *)(obj + 0x86) = 0;
        }
        if (attack) {
            u16 id = 0x19;

            if (QBYTE(state, i) != 0x14) {
                id = func_800C8630(obj);
            }
            if (id != 0xFF) {
                u32 *q = (u32 *)(state + (QBYTE(state, i) == 0x40 ? 0x1148 : 0x1108));

                if (q[0] != 0 || q[1] != 0 || q[2] != 0) {
                    void *r = func_800BDDD4(pos, NULL, q, id);

                    if (r != NULL) {
                        func_80050780((void *)D_800D2A9C[0], r);
                    }
                }
                obj[0x65] = 0x3C;
            }
        }
        QBYTE(state, i) = 0;
    }
}
