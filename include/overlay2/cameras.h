/* Functions defined in src/reimpl/overlay2/cameras.c. */
#ifndef OVERLAY2_CAMERAS_H
#define OVERLAY2_CAMERAS_H

#include "ovl2.h"

void CreateCameraSlots(void);
void CreateCameraSlots(void);
Actor *GetCameraBlock(void);
void CopyCameraToRender(Actor *a);
void CellPositionToCameraPos(s32 *out, CameraBlock *c, Actor *a, const s32 *pos, u32 yawStep, int pitchStep, u16 set);
void DebugViewActorOnMap(CameraBlock *c, Actor *a);
void SetupCameraFromActor(CameraBlock *c, Actor *src, const u16 *rot, const void *m);
int StepCameraAxis(int a, int b);
int CameraTask(FileSlot *slot);
u16 WalkCameraRay(CameraBlock *c);
s16 GetCameraTransitionFrames(CameraBlock *c);
void CameraFollowStep(CameraBlock *c, CameraBlock *d);
int PlayerCameraTask(FileSlot *slot);       /* camera state functions (not ported yet) */
u8 GetBlockKindAtPosition(const TileRec *rec, const Vec3 *pos);
u16 CanCameraStayAt(const TileRec *rec, const Vec3 *pos);
int MoveCameraBySpeed(s32 *pos, CamStep *v);
int PushCameraOutOfWalls(s32 *pos);
void FitCameraHeight(s32 *pos, int lo, int hi);
u16 GetCameraModeForActor(Actor *a, CameraBlock *c);
void PlaceCameraBehindActor(Actor *a, s32 *pos, int n, const u16 *dir);
void GetWantedCameraPosition(s32 *pos, Actor *a, const s32 *cur, CameraBlock *c, u16 mode);
void GetCameraModeOffset(s32 *pos, u32 len, Actor *a, void *unused, CameraBlock *c, u16 mode);
void SetCameraTargetActor(Actor *a);
int ShouldCameraCut(CameraBlock *c, int from, int to);
void UpdateCameraTowardsTarget(CameraBlock *c);
void SetCameraOverrideMode(CameraBlock *c, int mode);
int HandleSetMapObjectByteEvent(const u8 *rec, void *obj);
void MarkMapCellBlock(int val, TileRec *base, int cnt, int rows, int flag);

#endif
