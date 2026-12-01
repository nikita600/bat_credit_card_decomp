/* Sound system types: channels, envelopes, songs, notes, pad input and CD audio state. */
#ifndef SOUND_TYPES_H
#define SOUND_TYPES_H

#include "game.h"

/* A runtime sound channel. */
typedef struct SoundChan {
    u32 active;                  /* the command that started it (SndCmd.op), 0 = free */
    const s32 *pos;              /* Position of a 3D sound. */
    s32 handle;                  /* voice handle, see text_8003EC60.c; -1 = none */
    u16 vol;
    s16 pan;
    s16 pitch;
    u16 sound;
    u16 time;
    u16 flags;                   /* 1 = reverb, 2, 4 = 3D, 8 = left alone by SetChannelVolumeScale */
} SoundChan;

/* A sound command (what the game code hands to PlaySoundCommand / ReleaseSoundChannels). */
typedef struct SndCmd {
    u32 op;                      /* 1..10, see PlaySoundCommand */
    const s32 *pos;              /* World position for positioned commands. */
    u16 sound;
    s16 vol;                     /* -1 = the default of the sound */
    s16 pan;
    s16 pitch;
    u16 prio;
    u16 time;                    /* bit 0 = reverb, bit 1 = reverb if the option is on */
    s16 chan;                    /* out: the channel it got, -1 = none */
    s16 slot16;
    s16 slot18;
} SndCmd;

/* State of the music player (CurrentMusicState points to it). The first 0x14 bytes are an EnvState. */
typedef struct MusicState {
    u32 flags;                   /* 0x00: envelope phase bits, 2 = started, 8 and 0x20 = special rise/fall */
    u32 index;                   /* 0x04: row of MusicEnvelopeParams */
    s32 state;                   /* 0x08: 0 = stopped, see RunMusicStateMachine */
    u16 shift;                   /* 0x0C */
    u16 resume;                  /* 0x0E: set when the volumes have to be redone (pause ended) */
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
    s16 chan14;                  /* 0x14: SoundChan indices of its sounds, -1 = none */
    s16 chan16;
    s16 chan18;
} MusicState;

/* Envelope emulation state: the level is the high half of a 16.16 value. */
typedef struct EnvState {
    u32 flags;                   /* 0x00: phase bits (1, 2, 4, 8, 0x40) */
    u8 unk04[8];
    u16 shift;                   /* 0x0C: step shift or phase counter */
    u8 unk0E[2];
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
} EnvState;

/* Envelope parameters and the callback that maps level to pitch. */
typedef int (*MusicPitchFn)(int level);      /* maps the envelope level to a channel pitch */

typedef struct EnvParams {
    u16 unk00;                   /* 0 = a plain rise/fall by StepEnvelopeLevel */
    u16 f2;
    u16 f4;
    u16 f6;
    u16 f8;
    u16 fA;
    u16 fC;
    u16 unk0E;
    MusicPitchFn pitchFn;
} EnvParams;

/* Plays a positioned sound for an object: sound 0x80 + a nibble from the object's info byte * 16 + offset. */
typedef struct SoundSource {
    u8 unk00[0x3C];
    const u8 *info;              /* 0x3C */
} SoundSource;

typedef struct SoundTrigger {
    u8 unk00[0x14];
    s32 pos[3];                  /* 0x14: position of the sound */
} SoundTrigger;

/* The parts of game objects that the sound code reads. */
typedef struct SoundObjType {
    u8 unk00[8];
    u8 kind;                     /* 0x08: 0x5A..0x63 = has object sounds */
} SoundObjType;

#pragma pack(push, 4)
typedef struct SoundThing {      /* what PlayObjectSoundByKind is given */
    u8 unk00[0x34];
    OBJ_WIDE(2);
    const struct SoundObjType *type;    /* 0x34 */
    const u8 *info;              /* 0x38: bits 2..5 = sound set (0 = none) */
} SoundThing;
#pragma pack(pop)

#pragma pack(push, 4)
typedef struct SoundObj {        /* what StartObjectLoopSound / UpdateObjectLoopSound are given */
    s32 pos[3];                  /* 0x00 */
    u8 unk0C[0x28];
    OBJ_WIDE(2);
    const u8 *info;              /* 0x34: bits 2..5 = sound set */
    u8 unk38[0x0E];
    OBJ_WIDE(2);
    s16 slot;                    /* 0x46: SoundChan index of its looping sound, -1 = none */
    OBJ_WIDE(1);
    u8 unk48[0xCE];
    OBJ_WIDE(2);
    OBJ_WIDE(11);
    u16 flags;                   /* 0x116: bit 6 = special sound set */
    u8 unk118[0x0C];
    s32 pitchOffset;                    /* 0x124: pitch offset in 1/4096 */
} SoundObj;
#pragma pack(pop)

#pragma pack(push, 4)
typedef struct SceneInfo {
    u8 unk00[0x4C];
    OBJ_WIDE(7);
    void *paused;
} SceneInfo;
#pragma pack(pop)

/* ---- CD audio layer (XA / CDDA music and the streaming state around it) ---- */
/* Two CD audio streams: a handle (-1 = none) and the data it was created from. */
typedef struct CdStream {
    s32 handle;
    const void *data;
} CdStream;

typedef struct XaPair {
    u16 index;
    u16 value;
} XaPair;   /* asset index + channel pair */

/* ---- active notes (voices started by the music scripts) ---- */
/* One of 24 notes at 0x80082EA8 (0x10 bytes). */
typedef struct NoteSlot {
    u8 note;                     /* 0x00: note number */
    u8 chan;                     /* 0x01: script channel, 0xFF = free */
    u8 pad[2];
    s32 handle;                  /* 0x04: voice handle, -1 = none */
    s32 owner;                   /* 0x08: owner id (CurrentSongOwner of the song), -1 = none */
    s32 timer;                   /* 0x0C: remaining ticks, -1 = until released */
} NoteSlot;

/* ---- starting notes, reverb presets ---- */
/* Per channel setup of a song (8 bytes; ChannelConfigs points to the channels of the current song). */
typedef struct NoteChan {
    u8 sound;                    /* 0x00: sound offset */
    u8 volume;                   /* 0x01 */
    u8 pan;                      /* 0x02: 0x40 = middle */
    u8 reverb;                   /* 0x03 */
    u8 bank;                     /* 0x04: sound bank (times 0x80) */
    u8 pad[3];
} NoteChan;

/* A reverb preset (12 bytes, 14 of them at ReverbPresets). */
typedef struct ReverbPreset {
    s32 mode;
    u16 left;
    u16 right;
    s16 delay;
    s16 feedback;
} ReverbPreset;

/* ---- the music script interpreter (MIDI-like tracks) ---- */
/* Runtime track state. Track 0 holds the tempo events. */
typedef struct SongTrack {
    const u8 *start;             /* the track data */
    const u8 *cursor;            /* next event, NULL = finished */
    u32 len;                     /* size of the track data */
    s32 timer;                   /* ticks until the next event */
    u8 status;                   /* status byte of the current event */
    u8 last;                     /* last status byte of a channel event (running status) */
    u16 flags;                   /* 1 = end of track, 2 = muted, 4 = notes have a length */
} SongTrack;

/* Runtime state of a loaded song. */
typedef struct Song {
    const u8 *data;              /* the song file, NULL = slot free */
    const u8 *pos;               /* read position while the header is parsed */
    s32 scale;                   /* ticks per delta unit */
    s32 step;                    /* ticks per update */
    s16 division;
    s16 hdrLen;                  /* length of the file header */
    u16 bend;                    /* pitch bend in percent */
    u16 soundBase;
    u8 pan;
    u8 volume;
    u8 flags;                    /* 1 = stopped, 2 = looping, 4 = all tracks finished */
    u8 numTracks;
    u16 format;                  /* file format, 0x512 = music with timed notes */
    u8 pad1E[2];
    SongTrack tracks[20];
    NoteChan chans[16];
} Song;

GVAR(SoundChan, SoundChannels, []);   /* 24 */
/* ---- the music player ---- */
GVAR(EnvParams, MusicEnvelopeParams, [3]);  /* Indexed by MusicState.index. */
GVAR(CdStream, CdStreams, [2]);
GVAR(XaPair, XaChannelByAsset, [13]);    /* asset index -> XA channel + 1 */

GVAR(XaPair, XaLevelTable, []);    /* per level kind: XA asset + first channel */
GVAR(NoteSlot, NoteSlots, [24]);
GVAR(struct NoteChan *, ChannelConfigs);

GVAR(ReverbPreset, ReverbPresets, []);

GVAR(const struct ReverbPreset *, CurrentReverbPreset);   /* preset in use */
/* ---- song slots: loading, playing, stopping ---- */
GVAR(Song, SongSlots, [1]);       /* the song slots (only one is used) */

void ReleaseSoundChannels(SndCmd *cmd);
u16 GetEnvelopeLowerBound(EnvState *e, EnvParams *p);

u16 GetEnvelopeUpperBound(EnvState *e, EnvParams *p);

void StepEnvelopeAttack(EnvState *e, EnvParams *p, int limit);

void StepEnvelopeDecay(EnvState *e, EnvParams *p, int limit);

void StepEnvelopeRelease(EnvState *e, EnvParams *p, int limit, u32 step);

void StepEnvelopeReleaseFull(EnvState *e, EnvParams *p, int limit);

void StepEnvelopeReleaseSoft(EnvState *e, EnvParams *p, int limit);

int UpdateSongs(int step);   /* per frame update of the music scripts */

void PlaySoundFlat(int sound);

void PlaySoundAtPosition(const s32 *pos, int sound);
void SetDefaultNoteRecord(NoteChan *p);
void ReleaseSongNotes(u8 chan, u8 note);

void FreeSongNotes(int owner);

void StartSongNote(u8 chan, u8 note, u8 vel, int len);

void SetReverbPreset(NoteChan *p, u8 preset);

void SetReverbDepth(u8 vol, int right);
void CountDownSongNotes(int owner);

void ResetSongChannels(int song);

s16 ReadBigEndianS16(const u8 **cursor);

int SetupSong(int song, int mode, int flag, u8 vol);

#endif
