/* Code between source/mocap/mocap.c and source/mocap/bsf_bmc.c: matrix builders and small helpers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))
#define WAVE(angle) ((int)SineTable[(angle) & (ANGLE_FULL - 1)])     /* sine of a 12-bit angle, result scaled by ONE */
#define COS(angle) WAVE((angle) + ANGLE_QUARTER)

/* Returns the flag in D_8006A038 and clears it. */
// 0x80028E08
u8 ConsumeScriptFlag(void)
{
    u8 v = D_8006A038;

    D_8006A038 = 0;
    return v;
}

/* 3 when any of the six objects has bit 0 of its flags set, otherwise 1. */
// 0x800293C0
int GetActorsActiveMode(void)
{
    int i, n = 0;

    for (i = 0; i < 6; i++) {
        if (*(u16 *)(ActorTable + 0x11CC * i) & 1) {
            n++;
        }
    }
    return n > 0 ? 3 : 1;
}

/* Identity matrix (1.0 = ONE), no translation. */
// 0x8002940C
void SetIdentityMatrix(Matrix *m)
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
void BuildRotationMatrixX(int angle, Matrix *m)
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
void BuildRotationMatrixY(int angle, Matrix *m)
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
void BuildRotationMatrixZ(int angle, Matrix *m)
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
void BuildRotationMatrixXYZ(int a, int b, int c, Matrix *m)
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
void BuildSymmetricMatrix(int value, void *extra, Matrix *m)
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

/* UNVERIFIED: not verified by difftest (the original runs on the GTE and Unicorn has no COP2; this is plain integer
 * arithmetic with the same rounding and saturation, written from the asm).
 * out = a * b for two rotation + translation matrices: the rotation is a.rot * b.rot (every column goes through the
 * GTE as IR = (a.rot * v) >> 12, saturated to 16 bits); the translation is a.rot * b.t + a.t. The 32 bit translation
 * of b is split into a 15 bit low part and a high part (both with the sign of b.t) because a GTE vector holds only
 * 16 bits: a.rot * hi * 8 + (a.rot * lo >> 12). `out` may be `a` or `b`. */
// 0x80029830
void MultiplyMatricesGte(const Matrix *a, const Matrix *b, Matrix *out)
{
    s16 r[3][3];
    s32 at[3], hi[3], lo[3], col[3];
    int i, j, k;

    for (i = 0; i < 3; i++) {
        at[i] = a->t[i];
        for (j = 0; j < 3; j++) {
            r[i][j] = a->m[i][j];
        }
    }
    for (j = 0; j < 3; j++) {
        for (k = 0; k < 3; k++) {
            col[k] = b->m[k][j];
        }
        for (i = 0; i < 3; i++) {
            long long sum = 0;

            for (k = 0; k < 3; k++) {
                sum += (long long)r[i][k] * col[k];
            }
            sum >>= 12;
            out->m[i][j] = sum > 32767 ? 32767 : (sum < -32768 ? -32768 : (s16)sum);
        }
    }
    for (k = 0; k < 3; k++) {
        s32 v = b->t[k];
        u32 mag = v < 0 ? -(u32)v : (u32)v;

        hi[k] = (s16)(v < 0 ? -(s32)(mag >> 15) : (s32)(mag >> 15));
        lo[k] = v < 0 ? -(s32)(mag & 0x7FFF) : (s32)(mag & 0x7FFF);
    }
    for (i = 0; i < 3; i++) {
        long long h = 0, l = 0;

        for (k = 0; k < 3; k++) {
            h += (long long)r[i][k] * hi[k];
            l += (long long)r[i][k] * lo[k];
        }
        out->t[i] = (s32)(l >> 12) + (s32)h * 8 + at[i];
    }
}

/* Command byte queues of the units (three bytes at 0x11BC of the state block) and their interpreters. */
extern const u16 CommandSoundIds[], CommandSoundIdsB[];       /* sound ids by command nibble */
extern u32 GameSlotList[];
void PlaySoundWithPitchSpread(const s32 *pos, int sound, int a, int b);
void *SpawnProjectile(const s32 *pos, void *obj, void *queue, int id);       /* overlay function, TODO: name */
void CountDownSpecialCharge(void *obj);                                             /* overlay function, TODO: name */
void PlayerJumpStart(void *obj, const s32 *pos);                             /* overlay function, TODO: name */
void PlaySoundFromSource(void *obj, int sound);
void SetupEncounter(void *obj);                                             /* overlay function, TODO: name */
int GetEnemyRecordValue(void *obj);                                              /* overlay function, TODO: name */

#define QBYTE(state, i) (((u8 *)(state))[0x11BC + (i)])

/* Runs the three queued command bytes of the player's state block (obj + 0x68), clearing each one. */
// 0x80028E18
void RunPlayerCommandQueue(int unused, u8 *obj, s32 *pos)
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
                ModelEntry *e = GetModelEntry(6);
                e->link &= ~(1 << (cmd & 7));
            } else if (cmd >= 0xE0) {
                ModelEntry *e = GetModelEntry(6);
                e->link |= 1 << (low & 7);
            } else {
                PlaySoundAtPosition(pos, CommandSoundIds[low]);
            }
        } else if (cmd >= 0xD2) {
            PlaySoundAtPosition(pos, CommandSoundIds[low]);
        } else if (cmd == 0x20 || (cmd >= 0x10 && cmd < 0x13)) {
            if (info[0x38 + info[0x27]] != 0) {
                u32 *q = (u32 *)(state + 0x1108);

                if (q[0] != 0 || q[1] != 0 || q[2] != 0) {
                    void *r = SpawnProjectile(pos, obj, q, info[0x27]);

                    if (r != NULL) {
                        InsertSlotAtFront((void *)GameSlotList[0], r);
                        CountDownSpecialCharge(info);
                    }
                }
            }
        } else if (cmd == 0x1F) {
            SetAllObjectsDeadHitState();
        } else if (cmd == 0x44) {
            PlayerJumpStart(obj, pos);
        } else if (cmd >= 0xD0 && cmd < 0xD2) {
            if (!(*(u32 *)(obj + 0x58) & 0x200)) {
                *(u16 *)state |= 0x1000;
                PlaySoundWithPitchSpread(pos, (*(u32 *)(obj + 0x58) & 1) ? 0x24 : CommandSoundIds[low], 0, 0x96);
            }
        }
        QBYTE(state, i) = 0;
    }
}

/* Same for an enemy/actor: the queue is at obj + 0x38, results go to the flags u16 at 0x86. */
// 0x8002914C
void RunActorCommandQueue(int unused, u8 *obj, s32 *pos)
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
                    SetupEncounter(obj);
                }
            } else if (cmd >= 0xE8) {
                *(u16 *)(obj + 0x86) &= ~(1 << (low - 8));
            } else if (cmd >= 0xE0) {
                *(u16 *)(obj + 0x86) |= 1 << low;
            } else {
                PlaySoundFromSource(obj, CommandSoundIdsB[low]);
            }
        } else if (cmd >= 0xD0) {
            PlaySoundAtPosition(pos, CommandSoundIds[low]);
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
                id = GetEnemyRecordValue(obj);
            }
            if (id != 0xFF) {
                u32 *q = (u32 *)(state + (QBYTE(state, i) == 0x40 ? 0x1148 : 0x1108));

                if (q[0] != 0 || q[1] != 0 || q[2] != 0) {
                    void *r = SpawnProjectile(pos, NULL, q, id);

                    if (r != NULL) {
                        InsertSlotAtFront((void *)GameSlotList[0], r);
                    }
                }
                obj[0x65] = 0x3C;
            }
        }
        QBYTE(state, i) = 0;
    }
}
