/* Functions defined in src/reimpl/core/sfx.c. */
#ifndef CORE_SFX_H
#define CORE_SFX_H

#include "game.h"

GVAR(char, SoundConfigFileName, []);        /* config file name */

int LoadSoundConfig(void);
u16 ExchangeSoundOption(int a);
s16 GetSoundEntryVolume(int i);
void SetupSfx(int file, const u8 *sub, int slot);

#endif
