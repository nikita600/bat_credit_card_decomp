/* Functions defined in src/reimpl/core/music_sm.c. */
#ifndef CORE_MUSIC_SM_H
#define CORE_MUSIC_SM_H

#include "game.h"

GVAR(u16, SoundVolumeSetting, []);
GVAR(u32, CurrentMusicState, []);         /* NOTE: cleared by LoadLevelSoundConfig (state of the music, see RunMusicStateMachine) */
GVAR(char, SoundNameFormatMA, []);
GVAR(char, SoundNameFormatRO, []);
GVAR(char, SoundNameFormatGR, []); /* "%c..." formats of the sound config names */
GVAR(char, DefaultSoundName, []);        /* default config name (4 characters + NUL) */
GVAR(u16, MusicStopping, []);         /* 1 while the music is being stopped */

void SetSoundVolume(int a);
u16 GetMasterVolumeSetting(void);
void SetMasterVolumePercent(int percent);

#endif
