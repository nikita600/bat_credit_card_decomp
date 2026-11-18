/* source/mocap/mocap.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Draws one character: picks its two values by the selector bytes of `desc`, sets up the matrix (from the
 * 3x3 pose with a translation behind it, or a plain scale when there is none) and hands it on to the
 * drawing code, adding the elapsed time to two counters. */
// 0x80028B88
void DrawMocapCharacter(MocapObj *obj, const u8 *desc, int unused, const u16 *pose)
{
    Matrix m;
    void *prims;
    int i, j;

    RootCounterSamples[0] = GetRCnt(0xF2000001);
    RootCounterSamples[1] = 0;
    if (desc == 0 || desc[6] == 0xFF || desc[7] == 0xFF || obj->f8CC == 0) {
        return;
    }
    obj->f18 = SkeletonTable[desc[6]];
    obj->f1C = WeiTable[desc[7]];
    PushMatrix();
    if (pose == 0) {
        SetIdentityMatrix(&m);
        m.m[0][0] = 0x100;
        m.m[1][1] = 0x100;
        m.m[2][2] = 0x100;
        ScaleMatrixL(&m, &ScaleVectors[obj->scaleIdx * 3]);
    } else {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                m.m[i][j] = pose[i * 3 + j];
            }
        }
        m.t[0] = ((s32 *)pose)[5];
        m.t[1] = ((s32 *)pose)[6];
        m.t[2] = ((s32 *)pose)[7];
    }
    if (obj->f10D4 == 0xFFFF) {
        CORE_FAIL(MocapSourceName, 2954);
    }
    prims = BuildActorPose(obj, &m);
    if (prims != 0) {
        TimeCounterB += GetRCnt(0xF2000001) - RootCounterSamples[0];
        RootCounterSamples[0] = GetRCnt(0xF2000001);
        RootCounterSamples[1] = 0;
        SkinMocapVertices(prims, obj, desc);
        TimeCounterA += GetRCnt(0xF2000001) - RootCounterSamples[0];
    }
    PopMatrix();
}
