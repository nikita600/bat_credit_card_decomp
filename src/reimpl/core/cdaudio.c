/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80042710-0x800433B0: hypothetical source file core/cdaudio.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern s16 D_8006A0FC;

extern u16 D_8006A0E8, D_8006A0EA, D_8006A0EC;

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

/* A sound channel (0x18 bytes, 24 of them at 0x80080630). */
typedef struct SoundChan {
    u32 active;                  /* 0x00: the command that started it (SndCmd.op), 0 = free */
    u32 pos;                     /* 0x04: position of a 3D sound (SndCmd.pos) */
    s32 handle;                  /* 0x08: voice handle, see text_8003EC60.c; -1 = none */
    u16 vol;                     /* 0x0C */
    s16 pan;                     /* 0x0E */
    s16 pitch;                   /* 0x10 */
    u16 sound;                   /* 0x12 */
    u16 time;                    /* 0x14 */
    u16 flags;                   /* 0x16: 1 = reverb, 2, 4 = 3D, 8 = left alone by SetChannelVolumeScale */
} SoundChan;

extern SoundChan SoundChannels[];   /* 24 */

/* A sound command (what the game code hands to PlaySoundCommand / ReleaseSoundChannels). */
typedef struct SndCmd {
    u32 op;                      /* 0x00: 1..10, see PlaySoundCommand */
    u32 pos;                     /* 0x04: address of a world position (3 words) for the positioned ops */
    u16 sound;                   /* 0x08 */
    s16 vol;                     /* 0x0A: -1 = the default of the sound */
    s16 pan;                     /* 0x0C */
    s16 pitch;                   /* 0x0E */
    u16 prio;                    /* 0x10 */
    u16 time;                    /* 0x12: bit 0 = reverb, bit 1 = reverb if the option is on */
    s16 chan;                    /* 0x14: out: the channel it got, -1 = none */
    s16 slot16;                  /* 0x16 */
    s16 slot18;                  /* 0x18 */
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

void ReleaseSoundChannels(SndCmd *cmd);

/* Envelope emulation state: the level is the high half of a 16.16 value. */
typedef struct EnvState {
    u32 flags;                   /* 0x00: phase bits (1, 2, 4, 8, 0x40) */
    u8 unk04[8];
    u16 shift;                   /* 0x0C: step shift or phase counter */
    u8 unk0E[2];
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
} EnvState;

/* Envelope parameters: rows of 0x14 bytes (MusicEnvelopeParams for the music). */
typedef int (*MusicPitchFn)(int level);      /* maps the envelope level to a channel pitch */

typedef struct EnvParams {
    u16 unk00;                   /* 0 = a plain rise/fall by StepEnvelopeLevel */
    u16 f2, f4, f6, f8, fA, fC;
    u16 unk0E;
    MusicPitchFn pitchFn;        /* 0x10 */
} EnvParams;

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

/* Plays a positioned sound for an object: sound 0x80 + a nibble from the object's info byte * 16 + offset. */
typedef struct SoundSource {
    u8 unk00[0x3C];
    const u8 *info;              /* 0x3C */
} SoundSource;

typedef struct SoundTrigger {
    u8 unk00[0x14];
    s32 pos[3];                  /* 0x14: position of the sound */
} SoundTrigger;

typedef struct SoundHolder {
    u8 unk00[0x38];
    SoundTrigger *trigger;       /* 0x38 */
} SoundHolder;

/* The parts of game objects that the sound code reads. */
typedef struct SoundObjType {
    u8 unk00[8];
    u8 kind;                     /* 0x08: 0x5A..0x63 = has object sounds */
} SoundObjType;

typedef struct SoundThing {      /* what PlayObjectSoundByKind is given */
    u8 unk00[0x34];
    const SoundObjType *type;    /* 0x34 */
    const u8 *info;              /* 0x38: bits 2..5 = sound set (0 = none) */
} SoundThing;

typedef struct SoundObj {        /* what StartObjectLoopSound / UpdateObjectLoopSound are given */
    s32 pos[3];                  /* 0x00 */
    u8 unk0C[0x28];
    const u8 *info;              /* 0x34: bits 2..5 = sound set */
    u8 unk38[0x0E];
    s16 slot;                    /* 0x46: SoundChan index of its looping sound, -1 = none */
    u8 unk48[0xCE];
    u16 flags;                   /* 0x116: bit 6 = special sound set */
    u8 unk118[0x0C];
    s32 f124;                    /* 0x124: pitch offset in 1/4096 */
} SoundObj;

typedef struct SceneInfo {
    u8 unk00[0x4C];
    u32 f4C;
} SceneInfo;

/* ---- the music player ---- */
extern EnvParams MusicEnvelopeParams[];   /* rows of 0x14 bytes, indexed by MusicState.index */

/* ---- CD audio layer (XA / CDDA music and the streaming state around it) ---- */
/* Two CD audio streams: a handle (-1 = none) and the data it was created from. */
typedef struct CdStream {
    s32 handle;
    const void *data;
} CdStream;

extern CdStream CdStreams[2];

extern u8 D_800461E4[];

extern AssetEntry XaFileAsset;            /* the XA file */

extern AssetEntry AssetTable[];          /* asset table, 0x14 bytes per entry */

extern struct { u16 index, value; } XaChannelByAsset[13];    /* asset index -> XA channel + 1 */

extern s32 CdTrackList;                   /* CDDA track list for CdPlay */

extern void *PrevCdReadyCallback;                 /* previous CdReadyCallback */

extern u16 CdCallbackInstalled;                   /* 1 while our callback is installed */

extern s32 D_8006A0F4, D_8006A0F8;       /* current / end sector of the XA stream, -1 = none */

extern u16 PlayingMusicFlags;                   /* what plays: 0x4000 = CDDA, 0x2000 = XA, 0x8000 = streams; low byte = id */

/* ---- music control around the CD layer ---- */
extern u16 LevelMusicId[];                   /* music id (flags word for StartMusicByFlags) of the current level, 0xFFFF = none */

extern s8 D_8006A0F0;

extern struct { u16 index, value; } XaLevelTable[];    /* per level kind: XA asset + first channel */

typedef struct QueueObj { u8 pad0[0xC]; u32 field0C; } QueueObj;

extern QueueObj *MapUpdateQueue[];

/* ---- pad input ---- */
/* One controller port (0xE4 bytes, two of them at 0x80082AB0). */
typedef struct PadPort {
    u32 state;                   /* 0x00: 0 = none, 1 = unsupported pad, 2 = after init, 3 = replay, 4 = recording */
    s16 type;                    /* 0x04: pad type (high nibble of the id byte), 0xFF = none */
    u16 f06;                     /* 0x06: 0x40 */
    u16 missing;                 /* 0x08: frames without a pad */
    u16 repeat;                  /* 0x0A: remaining repeats of the current recorded entry */
    u16 recLast;                 /* 0x0C: last recorded buttons, 0xFFFF = none */
    u16 recIndex;                /* 0x0E */
    u32 f10;
    struct { u16 value; u8 state; u8 count; } f14[30];    /* 0x14: script slots: current command, state, repeat counter */
    u16 f8C, f8E;
    u16 buttons;                 /* 0x90: raw buttons (active low) */
    u16 f92, f94;
    u16 prev;                    /* 0x96 */
    u16 pressed;                 /* 0x98 */
    u16 released;                /* 0x9A */
    u16 held;                    /* 0x9C: frames since the last release */
    u8 stick[4];                 /* 0x9E */
    u16 pad0A2;
    u16 maskA[16];               /* 0xA4 */
    u16 maskB[16];               /* 0xC4 */
} PadPort;

typedef char PadPort_size_check[sizeof(PadPort) == 0xE4 ? 1 : -1];

typedef struct PadRec { u16 value; u16 count; } PadRec;

typedef struct PadOut { u16 buttons; u8 stick[4]; } PadOut;

extern PadPort PadPorts[2];

extern PadRec *PadRecordBuffers[];             /* [0]: recorded input */

/* ---- pad scripts (button sequences / combos) ---- */
/* A command of a pad script (6 bytes; the commands overlap on purpose: command +1 is read for look-ahead). */
typedef struct PadCmd {
    u8 kind;                     /* state the slot gets */
    u8 count;                    /* repeat count the slot gets */
    u16 value;                   /* buttons that must match... */
    u16 mask;                    /* ...under this mask */
} PadCmd;

/* An entry of a pad script table (8 bytes; the table ends with cmds == NULL). */
typedef struct PadScript {
    PadCmd *cmds;
    u16 f4;
    u16 f6;
} PadScript;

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

extern NoteSlot NoteSlots[24];

/* ---- starting notes, reverb presets ---- */
/* Per channel setup of a song (8 bytes; D_8006A104 points to the channels of the current song). */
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
    u16 left, right;
    s16 delay, feedback;
} ReverbPreset;

extern NoteChan *D_8006A104;

extern ReverbPreset ReverbPresets[];

extern const ReverbPreset *CurrentReverbPreset;   /* preset in use */

void SetDefaultNoteRecord(u8 *p);

/* ---- the music script interpreter (MIDI-like tracks) ---- */
/* One track of a song (0x14 bytes, 20 per song from offset 0x20; track 0 holds the tempo events). */
typedef struct SongTrack {
    const u8 *start;             /* 0x00: the track data */
    const u8 *cursor;            /* 0x04: next event, NULL = finished */
    u32 len;                     /* 0x08: size of the track data */
    s32 timer;                   /* 0x0C: ticks until the next event */
    u8 status;                   /* 0x10: status byte of the current event */
    u8 last;                     /* 0x11: last status byte of a channel event (running status) */
    u16 flags;                   /* 0x12: 1 = end of track, 2 = muted, 4 = notes have a length */
} SongTrack;

/* Header of a song (560 bytes). */
typedef struct Song {
    const u8 *data;              /* 0x00: the song file, NULL = slot free */
    const u8 *pos;               /* 0x04: read position while the header is parsed */
    s32 scale;                   /* 0x08: ticks per delta unit */
    s32 step;                    /* 0x0C: ticks per update */
    s16 division;                /* 0x10 */
    s16 hdrLen;                  /* 0x12: length of the file header */
    u16 bend;                    /* 0x14: pitch bend in percent */
    u16 soundBase;               /* 0x16 */
    u8 pan;                      /* 0x18 */
    u8 volume;                   /* 0x19 */
    u8 flags;                    /* 0x1A: 1 = stopped, 2 = looping, 4 = all tracks finished */
    u8 numTracks;                /* 0x1B */
    u16 format;                  /* 0x1C: file format, 0x512 = music with timed notes */
    u8 pad1E[2];
    SongTrack tracks[20];        /* 0x20 */
    NoteChan chans[16];          /* 0x1B0 */
} Song;

void ReleaseSongNotes(u8 chan, u8 note);

void FreeSongNotes(int owner);

void StartSongNote(u8 chan, u8 note, u8 vel, int len);

void SetReverbPreset(u8 *p, u8 preset);

void SetReverbDepth(u8 vol, int right);

/* ---- song slots: loading, playing, stopping ---- */
extern Song SongSlots[1];       /* the song slots (only one is used) */

void CountDownSongNotes(int owner);

void ResetSongChannels(int song);

s16 ReadBigEndianS16(const u8 **cursor);

int SetupSong(int song, int mode, int flag, u8 vol);

/* Adds D_8006A0FC to D_8006A0F4 when `a` is 1. */
// 0x80042710
void AdvanceXaPosition(int a)
{
    if (a == 1) {
        D_8006A0F4 += D_8006A0FC;
    }
}

// 0x80042738
void ResetXaState(void)
{
    D_8006A0F4 = -1;
    D_8006A0F8 = -1;
    D_8006A0EA = 0;
    D_8006A0EC = 0;
}

/* Plays CDDA track 0..2 (2 = the first of the game tracks, plus the caller's offset). */
// 0x80042754
void PlayCddaTrack(u16 track)
{
    u8 mode;

    if (track < 3 && (u16)IsCdAvailable() != 0) {
        mode = CdMode() & 0x7F;
        CdControl(0xE, &mode, 0);
        CdTrackList = track;
        CdPlay(2, &CdTrackList, 0);
    }
}

// 0x800427CC
void PauseCdAudio(void)
{
    if ((u16)IsCdAvailable() != 0) {
        if ((u16)LoadAssetFromCd() == 0) {
            CdControl(9, 0, 0);          /* CdlPause */
        }
    }
}

// 0x80042818
void StartCdPlay(void)
{
    if ((u16)IsCdAvailable() != 0) {
        if ((u16)LoadAssetFromCd() == 0) {
            CdPlay(0, 0, 0);
            PauseCdAudio();
        }
    }
}

/* Starts the XA file `entry` on channel `a1`, if it is one of the known XA assets. */
// 0x8004286C
void StartXaFile(AssetEntry *entry, int a1)
{
    u8 loc[4], loc2[4], result[8], param[2], param2[2];
    int i, start;

    if ((u16)SearchAssetOnCd(entry) == 0) {
        return;
    }
    if ((u16)IsCdAvailable() == 0) {
        return;
    }
    D_8006A0FC = -1;
    for (i = 0; i < 13; i++) {
        if (entry == &AssetTable[XaChannelByAsset[i].index]) {
            D_8006A0FC = XaChannelByAsset[i].value + 1;
        }
    }
    if (D_8006A0FC == -1) {
        return;
    }
    loc[0] = entry->pos[0];
    loc[1] = entry->pos[1];
    loc[2] = entry->pos[2];
    loc[3] = entry->pos[3];
    start = CdPosToInt(loc);
    D_8006A0F4 = start;
    D_8006A0F8 = start + (entry->size >> 5) / 73;
    CdIntToPos(start, loc2);
    PrevCdReadyCallback = CdReadyCallback(AdvanceXaPosition);
    CdCallbackInstalled = 1;
    param[0] = 0xC8;
    CdControlB(0xE, param, result);      /* CdlSetmode */
    param2[0] = 1;
    param2[1] = a1;
    CdControlB(0xD, param2, result);     /* CdlSetfilter */
    CdControl(0x1B, loc2, result);       /* CdlReadS */
}

/* Stops the XA stream. */
// 0x800429FC
void StopXaStream(void)
{
    if ((u16)IsCdAvailable() != 0) {
        SetCdVolume(0);
        D_8006A0EA = 0;
        D_8006A0EC = 0;
        if (D_8006A0F4 != -1) {
            if (CdCallbackInstalled != 0) {
                CdReadyCallback((void (*)(int))PrevCdReadyCallback);
                PrevCdReadyCallback = 0;
                CdCallbackInstalled = 0;
            }
            PauseCdAudio();
        }
    }
    D_8006A0F4 = -1;
    D_8006A0F8 = -1;
}

// 0x80042A80
void StopXaStreamIfActive(void)
{
    if ((u16)IsCdAvailable() != 0 && D_8006A0F4 != -1) {
        StopXaStream();
        PlayingMusicFlags = 0;
    }
}

/* Per frame: moves the XA volume towards the wanted one and ends the stream at its end sector. */
// 0x80042AC8
void UpdateXaVolume(void)
{
    if (D_8006A0F4 == -1) {
        return;
    }
    if ((s16)D_8006A0EA < (s16)D_8006A0EC) {
        D_8006A0EC = D_8006A0EC - 0x80;
        if (!((s16)D_8006A0EA < (s16)D_8006A0EC)) {
            D_8006A0EC = D_8006A0EA;
        }
        SetCdVolume(D_8006A0EC);
    }
    if ((s16)D_8006A0EC < (s16)D_8006A0EA) {
        D_8006A0EC = D_8006A0EC + 0x80;
        if (!((s16)D_8006A0EC < (s16)D_8006A0EA)) {
            D_8006A0EC = D_8006A0EA;
        }
        SetCdVolume(D_8006A0EC);
    }
    if (!(D_8006A0F4 < D_8006A0F8)) {
        StopXaStreamIfActive();
        StartLevelMusic(CurrentLevelNumber[0]);
    }
}

/* Stops what `flags` says is playing (CDDA / XA) or the stream with that id. */
// 0x80042BA4
void StopMusicByFlags(u32 flags)
{
    if ((flags & 0x4000) || (flags & 0x2000)) {
        StopXaStreamIfActive();
        StartCdPlay();
    } else {
        StopSong(CdStreams[flags & 0xFF].handle);
        StopAllSongs();
    }
    PlayingMusicFlags = 0;
}

/* Starts music: bit 0x4000 = CDDA track (id + 2), 0x2000 = XA, 0x8000 = stream `id`. */
// 0x80042C10
void StartMusicByFlags(u32 flags)
{
    u32 id = flags & 0xFF;
    int vol;
    CdStream *s;

    if (flags & 0x4000) {
        StopXaStreamIfActive();
        StartCdPlay();
        if (id == 0) {
            SetCdVolume(GetMusicVolume());
            PlayCddaTrack(id + 2);
        }
    } else if (flags & 0x2000) {
        SetCdVolume(GetMusicVolume());
        StartXaFile(&XaFileAsset, id);
    } else if (flags & 0x8000) {
        vol = (GetMusicVolume() * 127) / 4096;
        s = &CdStreams[id];
        if (SetupSong(s->handle, 1, 1, (u8)vol) != -1) {
            SetSongVolumePan(s->handle, (u8)vol, 0x40);
        }
    }
    PlayingMusicFlags = flags;
}

// 0x80042D34
void UpdateCdAudioChannels(void)
{
    int i;

    StartCdPlay();
    StopXaStreamIfActive();
    for (i = 0; i < 2; i++) {
        if (CdStreams[i].handle != -1) {
            StopSong(CdStreams[i].handle);
            StopAllSongs();
        }
    }
    PlayingMusicFlags = 0;
}

// 0x80042DB0
void SuspendLevelAudio(void)
{
    int i;

    SfxFlags[0] |= 4;
    StopXaForLevelKind();
    if (PlayingMusicFlags & 0x6000) {
        StopMusicByFlags(PlayingMusicFlags);
    } else {
        for (i = 0; i < 2; i++) {
            if (CdStreams[i].handle != -1) {
                StopSong(CdStreams[i].handle);
            }
        }
    }
}

// 0x80042E54
void ResumeLevelAudio(void)
{
    if (SfxFlags[0] & 4) {
        StartLevelMusic(CurrentLevelNumber[0]);
        StartRandomXaAmbience();
        SfxFlags[0] &= 0xFFFB;
    }
}

// 0x80042EAC
int StartXaMusicCommand(const u8 *p)
{
    StartMusicByFlags(p[1] | 0x2000);
    return 3;
}

// 0x80042ED0
void ResetSoundSlots(void)
{
    int i;

    InitSongSlots();
    for (i = 0; i < 2; i++) {
        CdStreams[i].handle = -1;
        CdStreams[i].data = 0;
    }
    CdStreams[0].data = D_800461E4;
    CdStreams[0].handle = LoadSong(D_800461E4, 0xC0);
}

// 0x80042F38
void SetCdVolume(u16 volume)
{
    SetSpuCdVolume(volume ? volume * 4 - 1 : 0);
}

/* Sets the music volume (also for the streams). */
// 0x80042F70
void SetMusicVolume(u16 volume)
{
    int i;

    D_8006A0E8 = volume;
    if (PlayingMusicFlags & 0x6000) {
        SetCdVolume(volume);
    }
    for (i = 0; i < 2; i++) {
        if (CdStreams[i].handle != -1) {
            SetSongVolumePan(CdStreams[i].handle, volume ? (u8)((volume - 1) / 32) : 0, 0x40);
        }
    }
}

// 0x80043030
u16 GetMusicVolume(void)
{
    return D_8006A0E8;
}

/* Resets the CD layer and sets the default volumes. */
// 0x8004303C
void ResetCdAudio(void)
{
    ResetXaState();
    ResetSoundSlots();
    PlayingMusicFlags = 0;
    D_8006A0F0 = -1;
    SetCdVolume(0);
    SetMusicVolume(ONE);
}

/* Starts the level's music, unless `a` is 0xFF. */
// 0x80043080
void StartLevelMusic(u16 a)
{
    if (a != 0xFF && LevelMusicId[0] != 0xFFFF) {
        StartMusicByFlags(LevelMusicId[0]);
    }
}

/* Sets the wanted XA volume to a percentage `a` of the music volume, in the levels that use XA. */
// 0x800430C0
void SetXaVolumePercent(int a)
{
    u32 kind = CurrentLevelNumber[0];

    if (kind == 0 || kind - 0x10 < 2) {
        if (D_8006A0F4 != -1) {
            D_8006A0EA = (GetMasterVolumeSetting() * a) / 100;
        }
    }
}

/* Starts a random XA ambience (one of two channels) when the level is idle and nothing plays. */
// 0x80043144
void StartRandomXaAmbience(void)
{
    LevelInfo *level = (LevelInfo *)CurrentScene[0]->field38;
    u32 kind = CurrentLevelNumber[0];
    int idx, r;

    if (kind == 0 || kind == 0x10) {
        if (level->f4C == 0 && MapUpdateQueue[0]->field0C == 0 && D_8006A0F4 == -1 &&
            (GetRandomNumber() & 0x3F) == 0) {
            idx = (u8)MapCellTypeToByte(level->f28);
            SetCdVolume(0);
            D_8006A0EA = 0;
            D_8006A0EC = 0;
            r = GetRandomNumber();
            StartXaFile(&AssetTable[XaLevelTable[idx].index], (u16)(XaLevelTable[idx].value + (r & 1)));
        }
    }
}

// 0x80043240
void StopXaForLevelKind(void)
{
    u32 kind = CurrentLevelNumber[0];

    if (kind == 0 || kind - 0x10 < 2) {
        StopXaStream();
        SetCdVolume(GetMusicVolume());
    }
}

/* Plays XA channel `n` (1-based; 1..15 of the first file, then the second) chosen by the current scene. */
// 0x8004328C
void PlayXaChannel(int n)
{
    u16 first, second, ch;
    int s0 = n - 1;

    u16 scene = GetCurrentMessageId();

    /* if-chain: a switch would make GCC emit lookup tables in .sdata */
    if (scene == 1) {
        first = 0x6F; second = 0x70;
    } else if (scene == 2) {
        first = 0x73; second = 0x74;
    } else if (scene == 3) {
        first = 0x75; second = 0x76;
    } else if (scene == 4) {
        first = 0x71; second = 0x72;
    } else {
        first = 0x6D; second = 0x6E;
    }
    StopXaStreamIfActive();
    D_8006A0EA = GetMasterVolumeSetting();
    D_8006A0EC = D_8006A0EA;
    SetCdVolume(D_8006A0EA);
    ch = (u16)s0;
    if (ch < 0xF) {
        StartXaFile(&AssetTable[first], ch);
    } else {
        StartXaFile(&AssetTable[second], (u16)(s0 - 0xF));
    }
}

// 0x80043390
void StopXaStreamNow(void)
{
    StopXaStream();
}
