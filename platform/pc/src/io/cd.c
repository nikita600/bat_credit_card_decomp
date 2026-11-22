/* PC backend: CD-ROM layer. Files come from the user's extracted disc in disc/file_system instead of a drive.
 *
 * The game addresses data by sector position (minutes/seconds/frames, BCD). CdSearchFile hands out a virtual position
 * for every file it finds (files get consecutive sector ranges in the order they are first looked up); CdControl(setloc /
 * seek) remembers the position and CdRead copies the sectors of the file behind it into the PS1 RAM. Transfers are
 * synchronous: the "wait for" calls report completion at once. Streaming (XA, movies) is not handled here yet. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "types.h"
#include "plat_host.h"

#define CD_ROOT      "disc/file_system/"
#define CD_SECTOR    2048
#define CD_FIRST_LBA 300          /* first virtual sector handed out (the PS1 counts positions from 2 s = 150 sectors) */
#define CD_MAX_FILES 512

#define CdlComplete  2
#define CdlDiskError 5

typedef struct {
    u8 pos[4];
    u32 size;
    char name[16];
} CdFileRec;   /* CdlFILE of PsyQ */

static struct {
    char path[96];
    u32 lba;
    u32 size;
    int raw;
    u32 sectors;
} Files[CD_MAX_FILES];   /* raw: RIFF/CDXA container of 2352 byte sectors (XA, STR) */
static int FileCount;
static u32 NextLba = CD_FIRST_LBA;
static u32 SeekLba;
static void (*ReadyCb)(int);
static int FilterFile;
static int FilterChan;

void Cdstream_StartXa(const char *path, u32 first, int file, int chan);   /* cdstream.c */
void Cdstream_StartCdda(const char *path);
void Cdstream_StartMovieAudio(const char *path, u32 first);
void Cdstream_Stop(void);
void Strmovie_Start(const char *path, unsigned first);   /* strmovie.c */
void Cdstream_Tick(void (*ready)(int));

static int ToBcd(int v) { return ((v / 10) << 4) | (v % 10); }
static int FromBcd(int v) { return (v >> 4) * 10 + (v & 15); }

u8 *CdIntToPos(int i, u8 *loc)
{
    i += 150;
    loc[0] = (u8)ToBcd(i / (75 * 60));
    loc[1] = (u8)ToBcd(i / 75 % 60);
    loc[2] = (u8)ToBcd(i % 75);
    loc[3] = 0;
    return loc;
}

int CdPosToInt(const u8 *loc)
{
    return (FromBcd(loc[0]) * 60 + FromBcd(loc[1])) * 75 + FromBcd(loc[2]) - 150;
}

/* "\MISC\OVERLAY1.OVL;1" -> "disc/file_system/MISC/OVERLAY1.OVL" */
static void HostPath(const char *name, char *out, size_t cap)
{
    size_t n = strlen(CD_ROOT);
    size_t i;

    strcpy(out, CD_ROOT);
    while (*name == '\\' || *name == '/') {
        name++;
    }
    for (i = 0; name[i] != 0 && name[i] != ';' && n + 1 < cap; i++) {
        out[n++] = name[i] == '\\' ? '/' : name[i];
    }
    out[n] = 0;
}

int CdSearchFile(void *file, const char *name)
{
    CdFileRec *r = (CdFileRec *)file;
    char path[96];
    FILE *f;
    long size;
    int i;
    const char *base;

    HostPath(name, path, sizeof(path));
    for (i = 0; i < FileCount; i++) {
        if (strcmp(Files[i].path, path) == 0) {
            break;
        }
    }
    if (i == FileCount) {
        if (FileCount == CD_MAX_FILES || (f = fopen(path, "rb")) == NULL) {
            fprintf(stderr, "[cd] file not found: %s\n", path);
            return 0;
        }
        {
            u8 head[12] = { 0 };

            if (fread(head, 1, 12, f) != 12) {
                memset(head, 0, sizeof(head));
            }
            Files[i].raw = memcmp(head, "RIFF", 4) == 0 && memcmp(head + 8, "CDXA", 4) == 0;
        }
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fclose(f);
        strcpy(Files[i].path, path);
        Files[i].lba = NextLba;
        if (Files[i].raw) {
            /* the disc reports 2336 bytes per sector for XA / STR files (the game plays size / 2336 sectors) */
            Files[i].sectors = (u32)(size - 44) / 2352;
            Files[i].size = Files[i].sectors * 2336;
            NextLba += Files[i].sectors + 16;
        } else {
            Files[i].sectors = ((u32)size + CD_SECTOR - 1) / CD_SECTOR;
            Files[i].size = (u32)size;
            NextLba += Files[i].sectors + 16;
        }
        FileCount++;
    }
    CdIntToPos((int)Files[i].lba, r->pos);
    r->size = Files[i].size;
    base = strrchr(name, '\\');
    base = base != NULL ? base + 1 : name;
    memset(r->name, 0, sizeof(r->name));
    strncpy(r->name, base, sizeof(r->name) - 1);
    return 1;
}

int CdInit(void)
{
    SeekLba = 0;
    return 1;
}

void CdSetDebug(int level)
{
    (void)level;
}

int CdMode(void)
{
    return 0x80;
}

int CdFlush(void)
{
    return 1;
}

void *CdReadyCallback(void (*cb)(int))
{
    void *old = (void *)ReadyCb;

    ReadyCb = cb;
    return old;
}

/* Commands: 0x02 setloc and 0x15 seekL remember the position; 0x0E setmode and 0x0D setfilter are remembered; 0x1B ReadS /
 * 0x06 ReadN with XA mode on start an XA stream, 0x09 pause / 0x08 stop end it; everything else is accepted and ignored. */
static u8 CurMode;

int CdControl(u8 com, const u8 *param, u8 *result)
{
    if ((com == 0x02 || com == 0x15 || com == 0x16) && param != NULL) {
        SeekLba = (u32)CdPosToInt(param);
    }
    if (com == 0x0E && param != NULL) {
        CurMode = param[0];
    } else if (com == 0x0D && param != NULL) {
        FilterFile = param[0];
        FilterChan = param[1];
    } else if ((com == 0x1B || com == 0x06) && (CurMode & 0x40) && param != NULL) {
        int i;

        SeekLba = (u32)CdPosToInt(param);

        for (i = 0; i < FileCount; i++) {
            if (Files[i].raw && SeekLba >= Files[i].lba && SeekLba < Files[i].lba + Files[i].sectors) {
                Cdstream_StartXa(Files[i].path, SeekLba - Files[i].lba, FilterFile, FilterChan);
                break;
            }
        }
        if (i == FileCount) {
            fprintf(stderr, "[cd] XA read at sector %u: no XA file there\n", SeekLba);
        }
    } else if (com == 0x09 || com == 0x08) {
        Cdstream_Stop();
    }
    if (result != NULL) {
        result[0] = 0x02;   /* status: motor on */
    }
    return 1;
}

/* Main thread, once per frame (VSync): feeds the running CD audio stream. */
void Plat_CdTick(void)
{
    Cdstream_Tick(ReadyCb);
}

int CdControlB(u8 com, const u8 *param, u8 *result)
{
    return CdControl(com, param, result);
}

int CdSync(int mode, u8 *result)
{
    (void)mode;
    if (result != NULL) {
        result[0] = CdlComplete;
    }
    return CdlComplete;
}

int CdReadSync(int mode, u8 *result)
{
    (void)mode;
    if (result != NULL) {
        result[0] = CdlComplete;
    }
    return 0;   /* 0 = no sectors left to read */
}

int CdRead(int sectors, u32 dest, int mode)
{
    int i;
    FILE *f;
    u32 want = (u32)sectors * CD_SECTOR;
    u32 got;

    (void)mode;
    for (i = 0; i < FileCount; i++) {
        u32 span = Files[i].sectors;

        if (SeekLba >= Files[i].lba && SeekLba < Files[i].lba + span) {
            u32 off = (SeekLba - Files[i].lba) * CD_SECTOR;

            f = fopen(Files[i].path, "rb");
            if (f == NULL) {
                return 0;
            }
            fseek(f, (long)off, SEEK_SET);
            memset((void *)dest, 0, want);
            got = (u32)fread((void *)dest, 1, want, f);
            fclose(f);
            (void)got;
            SeekLba += (u32)sectors;
            return 1;
        }
    }
    fprintf(stderr, "[cd] read of sector %u: no file there\n", SeekLba);
    return 0;
}

/* Streaming read from the remembered position (movies): the video is demuxed by strmovie.c (StGetNext), the XA audio of the
 * same file is played by cdstream.c. */
int CdRead2(int mode)
{
    int i;

    (void)mode;
    for (i = 0; i < FileCount; i++) {
        if (Files[i].raw && SeekLba >= Files[i].lba && SeekLba < Files[i].lba + Files[i].sectors) {
            Strmovie_Start(Files[i].path, SeekLba - Files[i].lba);
            Cdstream_StartMovieAudio(Files[i].path, SeekLba - Files[i].lba);
            return 1;
        }
    }
    fprintf(stderr, "[cd] CdRead2 at sector %u: no stream file there\n", SeekLba);
    return 0;
}

/* mode 0 = stop, 2 = play the track list (first entry) from the disc image "Track N". */
int CdPlay(int mode, const int *tracks, int offset)
{
    (void)offset;
    if (mode == 0) {
        Cdstream_Stop();
    } else if (tracks != NULL && tracks[0] >= 2) {
        char path[128];

        snprintf(path, sizeof(path), "disc/Batman & Robin (USA) (Track %d).bin", tracks[0]);
        Cdstream_StartCdda(path);
    }
    return 1;
}

void StCdInterrupt(void)
{
}
