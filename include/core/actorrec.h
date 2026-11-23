/* Functions defined in src/reimpl/core/actorrec.c. */
#ifndef CORE_ACTORREC_H
#define CORE_ACTORREC_H

#include "game.h"

GVAR(char, AddPowerName, []);
GVAR(char, SubPowerName, []);
GVAR(char, IsPoweredName, []);
GVAR(char, GiveWorldPosName, []);
GVAR(char, DamageName, []);
GVAR(char, SetPowerName, []);
GVAR(char, WaitTillName, []);
GVAR(char, CameraName, []);
GVAR(FileSlotFn, RecordStateFunctions, [13]);
GVAR(char, CreateObjFromChunkCameraName, []);
GVAR(char, CreateObjFromChunkSmokeName, []);
GVAR(char, CreateObjFromChunkDefaultName, []);

FileSlot *CreateActorFromRecord(SlotList *queue, MapObj *host, u32 index);
int HandleAddEnergyMessage(const ScriptCmd *msg, Fsm *holder);
int HandleSubEnergyMessage(const ScriptCmd *msg, Fsm *holder);
int HandleSetEnergyMessage(const ScriptCmd *msg, Fsm *holder);
int HandleQueryRecordMessage(const ScriptCmd *msg, Fsm *holder);
int HandleCopyPositionMessage(const ScriptCmd *msg, Fsm *holder);
int HandleRecordConditionMessage(const ScriptCmd *msg, Fsm *holder);
int HandleHitActorMessage(const ScriptCmd *msg, Fsm *holder);
int HandleRollActorMessage(const ScriptCmd *msg, Fsm *holder);

#endif
