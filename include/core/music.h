/* Functions defined in src/reimpl/core/music.c. */
#ifndef CORE_MUSIC_H
#define CORE_MUSIC_H

#include "game.h"

int StopSong(int song);
void StopAllSongs(void);
int SetSongVolumePan(int song, u8 vol, u8 pan);
int LoadSong(const u8 *data, u16 id);
void InitSongSlots(void);

#endif
