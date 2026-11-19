/* PC backend: CD-ROM layer. Files come from the user's extracted disc in disc/file_system instead of a drive.
 *
 * The game addresses data by sector position (minutes/seconds/frames, BCD). CdSearchFile hands out a virtual position
 * for every file it finds (files get consecutive sector ranges in the order they are first looked up); CdControl(setloc /
 * seek) remembers the position and CdRead copies the sectors of the file behind it into the PS1 RAM. Transfers are
 * synchronous: the "wait for" calls report completion at once. Streaming (XA, movies) is not handled here yet. */
#include <stdio.h>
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

typedef struct { u8 pos[4]; u32 size; char name[16]; } CdFileRec;   /* CdlFILE of PsyQ */

static struct { char path[96]; u32 lba; u32 size; } Files[CD_MAX_FILES];
static int FileCount;
static u32 NextLba = CD_FIRST_LBA;
static u32 SeekLba;
static void (*ReadyCb)(int);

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
    size_t n = strlen(CD_ROOT), i;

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
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fclose(f);
        strcpy(Files[i].path, path);
        Files[i].lba = NextLba;
        Files[i].size = (u32)size;
        NextLba += ((u32)size + CD_SECTOR - 1) / CD_SECTOR + 16;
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

/* Commands: 0x02 setloc and 0x15 seekL remember the position; everything else is accepted and ignored. */
int CdControl(u8 com, const u8 *param, u8 *result)
{
    if ((com == 0x02 || com == 0x15 || com == 0x16) && param != NULL) {
        SeekLba = (u32)CdPosToInt(param);
    }
    if (result != NULL) {
        result[0] = 0x02;   /* status: motor on */
    }
    return 1;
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
    u32 want = (u32)sectors * CD_SECTOR, got;

    (void)mode;
    for (i = 0; i < FileCount; i++) {
        u32 span = (Files[i].size + CD_SECTOR - 1) / CD_SECTOR;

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

int CdRead2(int mode)
{
    (void)mode;
    Plat_Unimplemented("CdRead2");
    return 0;
}

int CdPlay(int mode, const int *tracks, int offset)
{
    (void)mode;
    (void)tracks;
    (void)offset;
    return 1;
}

void StCdInterrupt(void)
{
}
