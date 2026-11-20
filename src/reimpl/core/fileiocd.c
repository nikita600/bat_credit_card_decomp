/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004FC18-0x800502D8: hypothetical source file core/fileiocd.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/fileiocd.h"
#include "core/debug.h"
#include "core/memory.h"
#include "core/unpack.h"

GVAR(u16, ConsoleLastLine); GVAR(u16, ConsoleWriteLine); GVAR(u16, AssetDebugFlags); GVAR(u16, AssetTraceFlags2); GVAR(u16, MemoryDebugFlags); GVAR(u16, MemorySerial);

GVAR(u32, MemoryMinSize); GVAR(u32, MemoryMaxSize); GVAR(u32, MemoryExcludedSize);

GVAR(u16, MemorySerial);

GVAR(char, SearchFailFormat, []); GVAR(char, SearchOkFormat, []);

GVAR(u32, CdLoadSector); GVAR(u32, MemoryMinSize); GVAR(u32, MemoryMaxSize); GVAR(u32, MemoryExcludedSize);

GVAR(u16, MemoryDebugFlags);

GVAR(AssetEntry *, CdLoadEntry);

GVAR(char, CdSeekStartRetryFormat, []); GVAR(char, CdSeekErrorFormat, []); GVAR(char, CdLoadStartRetryFormat, []); GVAR(char, CdLoadedOkText, []); GVAR(char, CdReadErrorFormat, []); GVAR(char, CdSeriousErrorText, []);

GVAR(u8, CdRetryCounter);            /* retry counter of the CD loader (gp) */

GVAR(u8, CdSyncResult, []);          /* result byte of CdSync / CdReadSync */

GVAR(u16, AssetTraceFlags2);

#define CD_RETRY_LIMIT 8

// 0x8004FC18
void InitCdLoader(void)
{
    CdLoadState = 4;
    CdInit();
    CdSetDebug(0);
}

// 0x8004FC48
int IsCdAvailable(void)
{
    return 1;
}

/* Looks up the entry's file on the disc (up to 3 tries) and stores its position and size. Returns 1 when the
 * position is known. */
// 0x8004FC50
int SearchAssetOnCd(AssetEntry *entry)
{
    u8 name[0x40];
    struct {
        u8 pos[4];
        u32 size;
        char name[0x18];
    } file;                    /* CdlFILE: position (4), size (4), name */
    int found = 0;
    int tries;

    if (entry->flags & 2) {
        return 1;
    }
    sprintf((char *)name, P32_GET(LoadMessageFormat), entry->id);
    for (tries = 0; tries < 3; tries++) {
        if (CdSearchFile(&file, (char *)name) != 0) {
            entry->pos[0] = file.pos[0];
            entry->pos[1] = file.pos[1];
            entry->pos[2] = file.pos[2];
            entry->pos[3] = file.pos[3];
            found = 1;
            entry->flags |= 2;
            entry->size = file.size;
            break;
        }
    }
    if (AssetDebugFlags & 1) {
        DebugPrintf((u32)(uptr)(found ? SearchOkFormat : SearchFailFormat), (u32)(uptr)name);
    }
    return found;
}

/* CD loader state machine, one step per call: 0 = start seeking to CdLoadPos, 1 = wait for the seek, 2 = start
 * reading, 3 = wait for the read, 4 = idle/finished. Returns 1 while the loader is busy and 0 once the transfer is
 * done (or the loader was idle). Failing steps are retried; too many retries restart the CD library. Does nothing
 * (returns 1) while the checksum byte of GetRandomNumber does not exceed AssetTraceFlags2. */
// 0x8004FD58
u16 LoadAssetFromCd(void)
{
    int busy = 1;
    int status;

    if (!(AssetTraceFlags2 < (GetRandomNumber() & 0xFF))) {
        return 1;
    }
    switch (CdLoadState) {
    case 0:
        if (CdControl(0x15, CdLoadPos, 0) != 0) {
            CdLoadState = 1;
            CdRetryCounter = 0;
        } else {
            CdRetryCounter = CdRetryCounter + 1;
            printf(CdSeekStartRetryFormat, CdRetryCounter);
        }
        break;
    case 1:
        CdSync(1, CdSyncResult);
        status = CdSyncResult[0];
        if (status == 5) {
            CdLoadState = 0;
            CdRetryCounter = CdRetryCounter + 1;
            printf(CdSeekErrorFormat, CdRetryCounter);
        } else if (status == 2) {
            if (CdRead(CdLoadSectors, CdLoadDest, 0x80) > 0) {
                CdLoadState = 3;
            } else {
                CdLoadState = status;
            }
        }
        break;
    case 2:
        if (CdRead(CdLoadSectors, CdLoadDest, 0x80) > 0) {
            CdRetryCounter = 0;
            CdLoadState = 3;
        } else {
            CdRetryCounter = CdRetryCounter + 1;
            if (CdRetryCounter >= 6) {
                CdLoadState = 0;
                printf(CdLoadStartRetryFormat, CdRetryCounter);
            }
        }
        break;
    case 3:
        status = CdReadSync(1, CdSyncResult);
        if (status == 0) {
            CdSync(1, CdSyncResult);
            if (CdSyncResult[0] == 5) {
                status = -1;
            } else if (CdSyncResult[0] == 2) {
                CdLoadState = 4;
                CdRetryCounter = 0;
                busy = 0;
                if (AssetDebugFlags & 1) {
                    DebugPrintf((u32)(uptr)CdLoadedOkText);
                }
            }
        }
        if (status == -1) {
            CdLoadState = 0;
            CdRetryCounter = CdRetryCounter + 1;
            printf(CdReadErrorFormat, CdRetryCounter);
        }
        break;
    case 4:
        busy = 0;
        break;
    default:
        break;
    }
    if (CdLoadState != 4 && CdRetryCounter >= CD_RETRY_LIMIT) {
        CdFlush();
        CdLoadState = 0;
        CdRetryCounter = 0;
        printf(CdSeriousErrorText, 0);
    }
    return busy;
}

/* Starts reading `sectors` sectors of the entry's file from sector `start` into `dest`. Returns 3 when the CD loader
 * is busy, 1 when the file is not on the disc, 0 when the transfer was started. */
// 0x8004FFD8
int StartAssetRead(u32 key, u32 dest, int start, int sectors)
{
    AssetEntry *entry = (AssetEntry *)(uptr)(u32)key;

    if (CdLoadState != 4) {
        return 3;
    }
    if ((u16)SearchAssetOnCd(entry) == 0) {
        return 1;
    }
    CdLoadSector = start;
    CdLoadEntry = entry;
    CdIntToPos(CdPosToInt(entry->pos) + start, CdLoadPos);
    CdLoadSectors = sectors;
    CdLoadDest = dest;
    CdLoadState = 0;
    CdLoadSector = CdLoadSector + sectors;
    LoadAssetFromCd();
    return 0;
}

// 0x80050094
int AssetNoOp(void)
{
    return 0;
}

// 0x800500A8
int ReadAssetHeader(AssetEntry *entry, u32 buffer, int a, int b)
{
    int result = StartAssetRead((u32)(uptr)entry, buffer, a, b);

    if (result == 0) {
        while ((u16)LoadAssetFromCd() != 0) {
            VSync(0);
        }
    }
    return result;
}

/* Starts loading an asset from the CD. Returns 0 when the load was started or the asset is already loaded,
 * 1 when the asset cannot be found. The buffer is allocated (rounded up to whole 2048 byte sectors) if the
 * entry has none; running out of memory is fatal. */
// 0x800500FC
int BeginLoadAsset(AssetEntry *entry)
{
    u32 sectors;

    if (entry->flags & 1) {
        return 0;
    }
    if ((u16)SearchAssetOnCd(entry) == 0) {
        return 1;
    }

    if (entry->buffer == 0) {
        (entry->buffer = (u32)(uptr)AllocMemory(((entry->size + 0x7FF) >> 11) << 11));
        if (entry->buffer == 0) {
            CORE_ASSERT_FAIL(AssertFormatNl2, AssertFormat5, FileioCdSourceName, 0x19D);
        }
    }

    CdLoadPos[0] = entry->pos[0];
    CdLoadPos[1] = entry->pos[1];
    CdLoadPos[2] = entry->pos[2];
    CdLoadPos[3] = entry->pos[3];
    CdLoadState = 0;
    sectors = (entry->size + 0x7FF) >> 11;
    CdLoadSectors = sectors;
    CdLoadDest = entry->buffer;
    LoadAssetFromCd();
    return 0;
}

/* Loads `entry` with BeginLoadAsset; on success waits until the CD loader is idle, marks the entry loaded and
 * (debug flag 1) prints its name and id. Returns the loader's error (0 = ok). */
// 0x80050244
int LoadAsset(AssetEntry *entry)
{
    char buf[0x40];
    int result = BeginLoadAsset(entry);

    if (result == 0) {
        while (LoadAssetFromCd() != 0) {
        }
        entry->flags |= 1;
        if (AssetDebugFlags & 1) {
            sprintf(buf, P32_GET(LoadMessageFormat), entry->id);
            DebugPrintf((u32)(uptr)AssetLoadedFormat, buf, entry->size);
        }
    }
    return result;
}
