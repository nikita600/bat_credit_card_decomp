/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80042710-0x800433B0: hypothetical source file core/cdaudio.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "sound_types.h"
#include "core/cdaudio.h"
#include "core/fileiocd.h"
#include "core/map.h"
#include "core/music.h"
#include "core/music_sm.h"
#include "core/spu.h"
#include "core/strings.h"
#include "core/unpack.h"

GVAR(s16, XaSectorOffset);

GVAR(u16, MusicVolume); GVAR(u16, XaVolumeTarget); GVAR(u16, XaVolumeCurrent);

GVAR(u8, DefaultMusicMidi, []);

GVAR(AssetEntry, XaFileAsset);            /* the XA file */

GVAR(AssetEntry, AssetTable, []);          /* asset table, 0x14 bytes per entry */

GVAR(s32, CdTrackList);                   /* CDDA track list for CdPlay */

GVAR(void *, PrevCdReadyCallback);                 /* previous CdReadyCallback */

GVAR(u16, CdCallbackInstalled);                   /* 1 while our callback is installed */

GVAR(s32, XaSectorCurrent); GVAR(s32, XaSectorEnd); /* current / end sector of the XA stream, -1 = none */

GVAR(u16, PlayingMusicFlags);                   /* what plays: 0x4000 = CDDA, 0x2000 = XA, 0x8000 = streams; low byte = id */

/* ---- music control around the CD layer ---- */
GVAR(u16, LevelMusicId, []);                   /* music id (flags word for StartMusicByFlags) of the current level, 0xFFFF = none */

GVAR(s8, CdCurrentStream);

typedef struct QueueObj { u8 pad0[0xC]; u32 field0C; } QueueObj;

GVAR(QueueObj *, MapUpdateQueue, []);

/* Adds XaSectorOffset to XaSectorCurrent when `a` is 1. */

// 0x80042710
void AdvanceXaPosition(int a)
{
    if (a == 1) {
        XaSectorCurrent += XaSectorOffset;
    }
}

// 0x80042738
void ResetXaState(void)
{
    XaSectorCurrent = -1;
    XaSectorEnd = -1;
    XaVolumeTarget = 0;
    XaVolumeCurrent = 0;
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
    XaSectorOffset = -1;
    for (i = 0; i < 13; i++) {
        if (entry == &AssetTable[XaChannelByAsset[i].index]) {
            XaSectorOffset = XaChannelByAsset[i].value + 1;
        }
    }
    if (XaSectorOffset == -1) {
        return;
    }
    loc[0] = entry->pos[0];
    loc[1] = entry->pos[1];
    loc[2] = entry->pos[2];
    loc[3] = entry->pos[3];
    start = CdPosToInt(loc);
    XaSectorCurrent = start;
    XaSectorEnd = start + (entry->size >> 5) / 73;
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
        XaVolumeTarget = 0;
        XaVolumeCurrent = 0;
        if (XaSectorCurrent != -1) {
            if (CdCallbackInstalled != 0) {
                CdReadyCallback((void (*)(int))PrevCdReadyCallback);
                PrevCdReadyCallback = 0;
                CdCallbackInstalled = 0;
            }
            PauseCdAudio();
        }
    }
    XaSectorCurrent = -1;
    XaSectorEnd = -1;
}

// 0x80042A80
void StopXaStreamIfActive(void)
{
    if ((u16)IsCdAvailable() != 0 && XaSectorCurrent != -1) {
        StopXaStream();
        PlayingMusicFlags = 0;
    }
}

/* Per frame: moves the XA volume towards the wanted one and ends the stream at its end sector. */
// 0x80042AC8
void UpdateXaVolume(void)
{
    if (XaSectorCurrent == -1) {
        return;
    }
    if ((s16)XaVolumeTarget < (s16)XaVolumeCurrent) {
        XaVolumeCurrent = XaVolumeCurrent - 0x80;
        if (!((s16)XaVolumeTarget < (s16)XaVolumeCurrent)) {
            XaVolumeCurrent = XaVolumeTarget;
        }
        SetCdVolume(XaVolumeCurrent);
    }
    if ((s16)XaVolumeCurrent < (s16)XaVolumeTarget) {
        XaVolumeCurrent = XaVolumeCurrent + 0x80;
        if (!((s16)XaVolumeCurrent < (s16)XaVolumeTarget)) {
            XaVolumeCurrent = XaVolumeTarget;
        }
        SetCdVolume(XaVolumeCurrent);
    }
    if (!(XaSectorCurrent < XaSectorEnd)) {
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
        P32_SET(CdStreams[i].data, 0);
    }
    P32_SET(CdStreams[0].data, DefaultMusicMidi);
    CdStreams[0].handle = LoadSong(DefaultMusicMidi, 0xC0);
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

    MusicVolume = volume;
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
    return MusicVolume;
}

/* Resets the CD layer and sets the default volumes. */
// 0x8004303C
void ResetCdAudio(void)
{
    ResetXaState();
    ResetSoundSlots();
    PlayingMusicFlags = 0;
    CdCurrentStream = -1;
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
        if (XaSectorCurrent != -1) {
            XaVolumeTarget = (GetMasterVolumeSetting() * a) / 100;
        }
    }
}

/* Starts a random XA ambience (one of two channels) when the level is idle and nothing plays. */
// 0x80043144
void StartRandomXaAmbience(void)
{
    LevelInfo *level = (LevelInfo *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u32 kind = CurrentLevelNumber[0];
    int idx, r;

    if (kind == 0 || kind == 0x10) {
        if (level->paused == 0 && MapUpdateQueue[0]->field0C == 0 && XaSectorCurrent == -1 &&
            (GetRandomNumber() & 0x3F) == 0) {
            idx = (u8)MapCellTypeToByte(level->cell);
            SetCdVolume(0);
            XaVolumeTarget = 0;
            XaVolumeCurrent = 0;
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
    XaVolumeTarget = GetMasterVolumeSetting();
    XaVolumeCurrent = XaVolumeTarget;
    SetCdVolume(XaVolumeTarget);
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
