/* Functions defined in src/reimpl/core/actorrec.c. */
#ifndef CORE_ACTORREC_H
#define CORE_ACTORREC_H

#include "game.h"

FileSlot *CreateActorFromRecord(u32 queue, MapObj *host, u32 index);
int HandleAddEnergyMessage(const u8 *msg, void *holder);
int HandleSubEnergyMessage(const u8 *msg, void *holder);
int HandleSetEnergyMessage(const u8 *msg, void *holder);
int HandleQueryRecordMessage(const u8 *msg, void *holder);
int HandleCopyPositionMessage(const u8 *msg, void *holder);
int HandleRecordConditionMessage(const u8 *msg, void *holder);
int HandleHitActorMessage(const u8 *msg, void *holder);
int HandleRollActorMessage(const u8 *msg, void *holder);

#endif
