/* Functions defined in src/reimpl/core/channels.c. */
#ifndef CORE_CHANNELS_H
#define CORE_CHANNELS_H

#include "game.h"

GVAR(u16, MinChannelVolume);
GVAR(u16, ReverbOption);
GVAR(u16, MasterVolumeSetting, []);

u16 GetReverbOption(void);
void SetReverbOption(int a);
void UpdateMusic(void);
void StartSoundSystem(void);

#endif
