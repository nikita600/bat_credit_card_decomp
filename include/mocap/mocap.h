/* Functions defined in src/reimpl/mocap/mocap.c. */
#ifndef MOCAP_MOCAP_H
#define MOCAP_MOCAP_H

#include "game.h"

GVAR(s16, MaxTimeCounterB);
GVAR(s16, MaxTimeCounterA);
GVAR(u16, AngleTableSize);           /* size of the angle table in bytes */
GVAR(u16, FogFarCurrent);
GVAR(u16, FogNearCurrent);
GVAR(u16, FogNear, []);
GVAR(u16, FogFar, []);
GVAR(u16, DefaultRayLengthScale, []);
GVAR(u16, AngleScaleTable, []); /* fog / view values and the angle table */
GVAR(u16, MocapSlotRecords, []);         /* nine entries of 0x28 bytes, the first two halfwords are cleared */
GVAR(const u16, CommandSoundIds, []);
GVAR(const u16, CommandSoundIdsB, []); /* sound ids by command nibble */

void EmptyActorsFunc(void);
void ResetAllActors(void);
void ReleaseModelSelectorSlots(ModelEntry *entry);
void *BuildActorPose(MocapObj *obj, Matrix *m);
void DrawMocapCharacter(MocapObj *obj, const ModelEntry *desc, int unused, const Matrix *pose);
u8 ConsumeScriptFlag(void);
int GetActorsActiveMode(void);
void SetIdentityMatrix(Matrix *m);
void BuildRotationMatrixX(int angle, Matrix *m);
void BuildRotationMatrixY(int angle, Matrix *m);
void BuildRotationMatrixZ(int angle, Matrix *m);
void BuildRotationMatrixXYZ(int a, int b, int c, Matrix *m);
void BuildSymmetricMatrix(int value, const void *extra, Matrix *m);
void MultiplyMatricesGte(const Matrix *a, const Matrix *b, Matrix *out);     /* out = a * b */

#endif
