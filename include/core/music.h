/* Functions defined in src/reimpl/core/music.c. */
#ifndef CORE_MUSIC_H
#define CORE_MUSIC_H

#include "game.h"

GVAR(s32, CurrentSongOwner);
GVAR(s16, PitchTable, []);         /* pitch table, 0x3C entries */
GVAR(u8, SongBasePan);            /* base pan of the song */
GVAR(s16, PitchBendPercent);           /* pitch bend in percent */
GVAR(u16, SoundNumberOffset);           /* sound number offset */
GVAR(u8, SongMasterVolume);            /* master volume of the song */
GVAR(s32, SongTempo);           /* tempo read from a tempo event */
GVAR(const char, TrackChunkId, []);  /* track chunk id */
GVAR(const char, FileHeaderChunkId, []);  /* file header chunk id */

int StopSong(int song);
void StopAllSongs(void);
int SetSongVolumePan(int song, u8 vol, u8 pan);
int LoadSong(const u8 *data, u16 id);
void InitSongSlots(void);

#endif
