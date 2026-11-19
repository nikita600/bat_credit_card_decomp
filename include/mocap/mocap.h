/* Functions defined in src/reimpl/mocap/mocap.c. */
#ifndef MOCAP_MOCAP_H
#define MOCAP_MOCAP_H

#include "game.h"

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
