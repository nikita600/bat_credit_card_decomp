/* Functions defined in src/reimpl/core/cdaudio.c. */
#ifndef CORE_CDAUDIO_H
#define CORE_CDAUDIO_H

#include "game.h"

void AdvanceXaPosition(int a);
void ResetXaState(void);
void PlayCddaTrack(u16 track);
void PauseCdAudio(void);
void StartCdPlay(void);
void StartXaFile(AssetEntry *entry, int a1);
void StopXaStream(void);
void StopXaStreamIfActive(void);
void UpdateXaVolume(void);
void StopMusicByFlags(u32 flags);
void StartMusicByFlags(u32 flags);
void UpdateCdAudioChannels(void);
int StartXaMusicCommand(const u8 *p);
void ResetSoundSlots(void);
void SetCdVolume(u16 volume);
u16 GetMusicVolume(void);
void ResetCdAudio(void);
void StartLevelMusic(u16 a);
void SetXaVolumePercent(int a);
void StartRandomXaAmbience(void);
void StopXaForLevelKind(void);

#endif
