/* Functions defined in src/reimpl/core/cdaudio.c. */
#ifndef CORE_CDAUDIO_H
#define CORE_CDAUDIO_H

#include "game.h"

GVAR(s16, XaSectorOffset);
GVAR(u16, MusicVolume);
GVAR(u16, XaVolumeTarget);
GVAR(u16, XaVolumeCurrent);
GVAR(u8, DefaultMusicMidi, []);
GVAR(s32, CdTrackList);                   /* CDDA track list for CdPlay */
GVAR(P32(void), PrevCdReadyCallback);                 /* previous CdReadyCallback */
GVAR(u16, CdCallbackInstalled);                   /* 1 while our callback is installed */
GVAR(s32, XaSectorCurrent);
GVAR(s32, XaSectorEnd); /* current / end sector of the XA stream, -1 = none */
GVAR(u16, PlayingMusicFlags);                   /* what plays: 0x4000 = CDDA, 0x2000 = XA, 0x8000 = streams; low byte = id */
GVAR(u16, LevelMusicId, []);                   /* music id (flags word for StartMusicByFlags) of the current level, 0xFFFF = none */
GVAR(s8, CdCurrentStream);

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
