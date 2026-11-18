/* cflags: -fno-jump-tables -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x80029ABC-0x8002A160: hypothetical source file mocap/bsf_bmc.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "mocap/bsf_bmc.h"
#include "core/maths.h"
#include "mocap/mocap.h"
#include "core/debug.h"

/* One animated value of a track: a 16-bit base plus a fraction (the byte of the channel times a scale). */
#define TRACK_SUM(t, chan) ((int)*(const u16 *)((t) + 2) + (((t)[(chan) + 6] * *(const u16 *)((t) + 4)) >> 8))

#define TRACK_ANGLE(t, chan) ((TRACK_SUM(t, chan) & 0xFFFF) >> 4)

#define TRACK_MOVE(t, chan) ((int)*(const s16 *)((t) + 2 * (chan) + 2) << 6)

#define NEXT_TRACK(t) ((t) += *(const s16 *)(t))

static void copy_matrix(void *dst, const void *src)
{
    u32 *d = (u32 *)dst;
    const u32 *s = (const u32 *)src;
    int k;

    for (k = 0; k < 8; k++) {
        d[k] = s[k];
    }
}

/* Works out the matrices of all bones of a skeleton for one frame. Every bone runs a few commands on the
 * current frame's tracks (translation, rotation about an axis, all three rotations, ...); each command
 * builds a matrix that is multiplied into the bone's matrix (the very first translation of bone 0 is kept
 * on its own instead). A bone with no commands is a copy of its parent's matrix. The result of bone i is
 * written to bones[i]; bone 0 is combined with `out`. */
// 0x80029ABC
void BuildBoneMatrices(MocapHeader *hdr, const u8 *track, int chan, Matrix *out, Matrix *bones)
{
    Matrix a, b, c;
    s16 rot[3];
    int count = hdr->count;
    int i;

    if (count >= 0x20) {
        CORE_FAIL(BsfBmcSourceName, 567);
    }
    if (((const u16 *)track)[0] == ((const u16 *)track)[1]) {
        track += 8;
    } else {
        track += 8 + (((const u16 *)track)[1] << 2);
    }

    for (i = 0; i <= count; i++) {
        MocapBone *bone = (MocapBone *)((u8 *)hdr + 0x50 * i);
        Matrix *dst = &bones[i];
        const u8 *cmd;
        int ncmd;

        if (i == 0) {
            SetIdentityMatrix(&a);
            SetIdentityMatrix(&c);
            cmd = (u8 *)hdr + 9;
            ncmd = hdr->ncmd;
        } else {
            ncmd = bone->ncmd;
            if (ncmd == 0) {
                copy_matrix(dst, (u8 *)bones + (bone->parent << 5) + 0x20);
                continue;
            }
            MultiplyMatricesGte((Matrix *)((u8 *)bones + (bone->parent << 5) + 0x20), &bone->local, &a);
            cmd = bone->cmds;
        }

        while (ncmd != 0) {
            int combine = 1;

            switch (*cmd) {
            case 0:
                SetIdentityMatrix(&b);
                b.t[0] = TRACK_MOVE(track, chan);
                combine = i;
                break;
            case 1:
                SetIdentityMatrix(&b);
                b.t[1] = TRACK_MOVE(track, chan);
                combine = i;
                break;
            case 2:
                SetIdentityMatrix(&b);
                b.t[2] = TRACK_MOVE(track, chan);
                combine = i;
                break;
            case 3:
                BuildRotationMatrixX(TRACK_ANGLE(track, chan), &b);
                break;
            case 4:
                BuildRotationMatrixY(TRACK_ANGLE(track, chan), &b);
                break;
            case 5:
                BuildRotationMatrixZ(TRACK_ANGLE(track, chan), &b);
                break;
            case 6:
                BuildSymmetricMatrix(TRACK_MOVE(track, chan), (u8 *)hdr + 0x50 * i + 0x48, &b);
                break;
            case 7:
                SetIdentityMatrix(&b);
                b.t[0] = TRACK_MOVE(track, chan);
                NEXT_TRACK(track);
                b.t[1] = TRACK_MOVE(track, chan);
                NEXT_TRACK(track);
                b.t[2] = TRACK_MOVE(track, chan);
                combine = i;
                break;
            case 8:
                SetIdentityMatrix(&b);
                b.t[2] = TRACK_MOVE(track, chan);
                NEXT_TRACK(track);
                b.t[1] = TRACK_MOVE(track, chan);
                NEXT_TRACK(track);
                b.t[0] = TRACK_MOVE(track, chan);
                combine = i;
                break;
            case 9:
                rot[0] = (s16)TRACK_SUM(track, chan) >> 4;
                NEXT_TRACK(track);
                rot[1] = (s16)TRACK_SUM(track, chan) >> 4;
                NEXT_TRACK(track);
                rot[2] = (s16)TRACK_SUM(track, chan) >> 4;
                BuildRotationMatrix(rot, &b);
                b.t[0] = 0;
                b.t[1] = 0;
                b.t[2] = 0;
                break;
            case 10: {
                int r0, r1, r2;

                r0 = TRACK_ANGLE(track, chan);
                NEXT_TRACK(track);
                r1 = TRACK_ANGLE(track, chan);
                NEXT_TRACK(track);
                r2 = TRACK_ANGLE(track, chan);
                BuildRotationMatrixXYZ(r2, r1, r0, &b);
                break;
            }
            default:
                break;
            }

            if (combine) {
                MultiplyMatricesGte(&a, &b, &a);
            } else {
                copy_matrix(&c, &b);
            }
            ncmd--;
            cmd++;
            NEXT_TRACK(track);
        }

        if (i != 0) {
            MultiplyMatricesGte(&a, &bone->after, dst);
        } else {
            if (D_80069D76 == 1) {
                u32 t0 = c.t[0];
                u32 t2 = c.t[2];

                c.t[0] = 0;
                c.t[2] = 0;
                D_8006A040 = t0;
                D_8006A044 = t2;
            }
            MultiplyMatricesGte(out, &c, &b);
            MultiplyMatricesGte(&b, &a, dst);
        }
    }
}
