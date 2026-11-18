/* Functions defined in src/reimpl/core/spu.c. */
#ifndef CORE_SPU_H
#define CORE_SPU_H

#include "game.h"

void UpdateVoices(void);
int PlayVoiceSound(VoiceCtx *ctx, int prio);
void SetSpuMasterVolume(s16 volume);
void SetSpuCdVolume(s16 volume);
int SetVoiceVolumePan(int handle, int vol, int pan);
int SetVoicePitch(int handle, int pitch);
int StopVoice(int handle);
void StopAllVoices(void);
s32 LoadSoundBank(int number, const u8 *data, s32 current);
s32 FreeSpuMemory(u32 addr);
void FreeAllVoices(void);
void StartSpu(void);

#endif
