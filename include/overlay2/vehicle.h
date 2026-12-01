/* Functions defined in src/reimpl/overlay2/vehicle.c. */
#ifndef OVERLAY2_VEHICLE_H
#define OVERLAY2_VEHICLE_H

#include "ovl2.h"

int PlatformState(FileSlot *slot);
void LiftPlatformUnderActor(Actor *p, Actor *a);
FileSlot *CreateLift(MapObj *L, int idx);
int HandleAddPlatformCounterEvent(const ScriptCmd *rec, void *obj);
int HandleSubPlatformCounterEvent(const ScriptCmd *rec, void *obj);
int HandleSetPlatformCounterEvent(const ScriptCmd *rec, void *obj);
int CheckPlatformCounterEvent(const ScriptCmd *rec, void *obj);
int CheckPlatformAtRestEvent(const ScriptCmd *rec, void *obj);
int StartPlatformMove(int kind, const PlatEnt *ent, FileSlot *plat, PlatObj *def);
int HandleMovePlatformEvent(const ScriptCmd *rec, void *obj);
int HandleMovePlatformFractionEvent(const ScriptCmd *rec, void *obj);
int HandleSetPlatformModelEvent(const ScriptCmd *rec, void *obj);
int MoveValueTowards(int a, int b, int step);
int MoveValueDownTowards(int a, int b, int step);
void UpdatePlayerRelativeInfo(Actor *a);
int PickRandomResultByRow(int row);
s16 GetObjectRecordHalfword(Vehicle *obj);
void ClearSavedStartPosition(void);
void PlacePlayerForLevel(u32 level);
int PlayerObjectSlotState(Fsm *slot);
int GetApproxDistanceXZ(const s32 *a, const s32 *b);
void ForwardRotatingPartEffect(u8 *who, u8 *obj, int kind, int unused, int arg5);
int GetTableRowAddress(int i, int base);
s16 GetDirectionBaseAngle(int idx);
int GetTurnStep(int d);
u32 TurnObjectYaw(int kind, Vehicle *obj);
void StoreGridCellCodes(int a, int b, Vehicle *obj, int t1, int t2, int unused);
u8 GetLevelVariantByte(void);
void ComputeCellNumbers(int a, int b, Vehicle *obj, Vehicle *pos, int w);
void SetObjectDirectionState(int kind, int unused, Vehicle *obj, Vehicle *src, int w);
void DetachCarriedObject(Fsm *s);
int TestObjectCollisions(Fsm *slot, int stop);
int FindFarVisibleObject(void);
FileSlot *CreateNewVehicle(int kind, Actor *P, int mode, int x, int z, int yaw);
u32 TestHalvedDistance(const Vec3 *p, const Vec3 *pos, const Vec3 **o1, const Vec3 **o2, int *lim);
void VehicleCollisionResponse(FileSlot *slot, FileSlot *b);
int TestCellDirectionBit(int cell, int dir);
u8 FindOpenDirectionCode(int cell, int row);
void GetVehicleSidePoint(int mode, s32 *out, Vehicle *v, const s32 *base, int yaw);
void ComputeVehicleSidePoints(void *a, void *b);
int StepSideProbe(u16 *flag, u8 *code, s32 *pos, s16 *vec, s16 *o1, s16 *o2);
int ProbeVehicleSide(void *a, void *b, void *c, s16 *d, u16 e);
void PickRandomVehicleTarget(Vehicle *o, Vehicle *v);
void SpawnVehicleDust(Vehicle *v, int a);
void SwitchVehicleStateIfIdle(Vehicle *v);
void VehicleFall(Vehicle *v);
void PlaceActorRelativeTo(Actor *out, Actor *src);
int IsObjectVisibleInMode2(void *obj);
int VehicleSlotState(FileSlot *slot);
void VehicleHandler(void);
FileSlot *CreateVehicleSpawner(void *p);
int PickVehicleSpawnPoint(s32 *pos, s16 *aux, int mode);
int VehicleSpawnerState(FileSlot *slot);
u8 GetSpawnerByte(u8 idx);

#endif
