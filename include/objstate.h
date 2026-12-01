/* Declarations used by the object state / effect files (core/obj*, effects*, actorrec ...): overlay entry points and small record types. */
#ifndef OBJSTATE_H
#define OBJSTATE_H

#include "game.h"

/* Level table at LevelTable: start of the level in 1/512ths and a pointer to its data. */
typedef struct LevelRec {
    u16 x;
    u16 z;
    const char *const *name;      /* the level name in TextStrings */
} LevelRec;

/* Position and yaw read from the scene's actor payload. */
typedef struct PosRec {
    s32 x;
    u32 pad4;
    s32 z;
    u8 padC[6];
    u16 rot;                     /* 0x12 */
} PosRec;

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} MapRect;

GVAR(LevelRec, LevelTable, [55]);

FileSlot *FindObjectInBox(void *pos, void *list, int a, int b);

u32 IsEnemyDeadOrMissing(struct FileSlot *s);        /* overlay function, TODO: name */

int CreateEffectEmitter(void *pos, int a);                  /* overlay function, TODO: name */

int ApproxDistance3D(const void *obj, void *pos);

int StartObjectScript(void *obj, void *queue, u32 script);

void StartObjectModelEffect(Fsm *f, void *obj, void *obj2, s16 *offset);

int CountdownState(Fsm *f, MapActor *obj, FsmParams *p, MapActor *obj2, u32 timer, u32 flag);

void PlaySoundAtSource(const void *obj, int a, s16 *slot, int flag);

void StopSourceSoundInSlot(const void *obj, int a, s16 *slot);

void BreakModelIntoDebris(void *obj, void *model);                 /* overlay function, TODO: name */

void ApplyAreaDamage(Fsm *f, void *obj, int a, int b, int c);      /* overlay functions, TODO: names */

void ApplyHit(void *who, Fsm *f, int a, int b);

u32 GetGroundDistanceShifted(const void *obj, const void *level);                   /* overlay function, TODO: name */

void StopSourceSound(const void *pos, int sound);

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, void *obj, void *obj2, MoveOut *out);           /* overlay function, TODO: name */

struct FileSlot *FindObjectNearPoint(void *obj, void *list, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, void *obj, void *obj2, MoveOut *out);

void SetEffectMode(int a);

void ReplaceHelperObject(void *obj);                              /* overlay functions, TODO: names */

void CreateMuzzleFlash(void *obj, int a);

void EndMuzzleFlash(void *obj);

void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);

s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);

void DrawObjectShadow(struct Actor *who, struct MocapObj *shape);

u32 GetObjectFacingAngle(struct CapeObj *shape);                                /* overlay function, TODO: name */

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);

void LookupActorCell(Fsm *f, void *obj, const void *table);       /* overlay functions, TODO: names */

void RegisterActorInCell(void *obj, int a);

void SetupCameraFromActorAndJump(struct CameraBlock *camera, Actor *obj, const u16 *rot, const void *pos);

void SetCurrentCameraBlock(void *camera);

void SetVehicleMode(void *a);                                  /* overlay functions, TODO: names */

void ResetCameraModes(struct CameraBlock *camera);

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */

u16 IsInMissionProgressWindow(u8 a, u8 b);

void SetupModelPlacement(int model, void *obj);

void MarkModelCells(int model, TileRec *cell, void *obj, int a);


u32 GetGroundDistance(const void *obj, const void *level, s32 *out);

FileSlot *SpawnProjectile(void *obj, struct Actor *a, s32 *pos, int kind);

int AngleToDirectionNumber(int angle);


#endif
