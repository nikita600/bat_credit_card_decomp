#ifndef GAME_H
#define GAME_H

#include "types.h"

/* Declarations for code and data that still live in the original assembly.
 * Names come from symbol_addrs.txt; D_<addr> names are data we do not understand yet. */

/* source/core/strings.c */
extern char StringsSourceName[];       /* "source/core/strings.c" */
extern u16 CurrentMessageId;
extern u16 D_8006A082;
extern u32 D_8006A084;
extern u32 MessageSlotTable[]; /* 4 entries of 5 words; first word 0 = free */

/* A text slot of MessageSlotTable (20 bytes). */
typedef struct StringSlot {
    u32 buffer;                   /* 0 = free */
    u32 unk4;
    u32 id;
    u16 c;
    u16 a;
    u16 unk10;
    s8 kind;
    u8 pad13;
} StringSlot;
void ResetVramMap(void);
void InitGraphicsSystem(void);
void SetMemoryLimits(int a, int b, int c);
void ResetDebugConsole(void);
void SetDebugOutputFunc(u32 fn);
void SetDebugFlagWord(u32 a);
void SetHaltFunc(u32 a);
void SetPauseFunc(u32 a);
void EmptyMenuFunc(void);
void PollPadPorts(void);
void InitCdLoader(void);
u16 SetAssetTraceFlag(int a);
int LoadDebugConfig(void);
u32 DebugPutChar(u32 col, u32 ch);
void InitSlotPools(void);
void SetDefaultSlotBlockSizeRounded(u32 size);
void ReserveSlotPool(u32 size);
void StartSoundSystem(void);
void ResetAllTextureSets(void);
void ResetFontWindows(void);
void SetDefaultHeapParams(void);
void MainLoop(void);
void ReadPadsAndRunScripts(void);
void UpdateMusic(void);
typedef struct PolyG4 {
    u8 tagPad[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
    u8 r3, g3, b3, pad3;
    s16 x3, y3;
} PolyG4;
void main(void);
void __main(void);
extern u8 SavedSelection;
void DrawDebugMenuPage(int a);       /* overlay function, TODO: name */
void ResetAllActors(void);
void OpenMemoryCardEvents(void);        /* code behind the three overlay address pairs OverlayAddressTable */
u32 OpenEvent(u32 desc, int spec, int mode, void *func);
int EnableEvent(u32 ev);
int DisableEvent(u32 ev);
void FrameLoopForever(void);
void WaitForButtons(void);
void DrawTextLine(int x, int line, const void *str);
void UpdateLoadingBar(void);
int FrameTimerEvent(void);
void StartFrameTimerEvent(void);
void EnableFrameTimerEvent(void);
void DisableFrameTimerEvent(void);
void FreeMessageSlots(u32 gen);
void FreeMessageSlotsFromGeneration(u32 gen);
void FreeMessageSlotsFromGeneration2(u32 gen);
void FreeMessageSlotsIfLoaded(u32 which);
void ResetMessageSlots(void);
int GetMessageFileSize(int id, int kind);
int LoadMessages(int a, int id, int kind_raw, u32 value);   /* `id` is really an AssetEntry address in some callers */
int LoadMessageSlot(u32 *slot, void *buf, int id, int kind, u16 a, u16 b, u16 c);
u16 NextMessageSerial(void);

/* source/core/strings.c: message state, small data */
extern u16 MessageFramesLeft;           /* frames left to show the current message (0 = none) */
extern u32 CurrentMessageString;           /* the message string (a 32-bit address) */
extern u16 MessageSerial;           /* value of NextMessageSerial() taken by LoadMessageStrings */
extern s16 ActiveMessageId;           /* id of the current message, -1 = none */
/* Outside gp range: array form. */
extern u8 MessageShowCounts[];          /* 8 counters (how often message 0..7 may still be shown, 0xFF = always) */
extern u32 MessageStringTable[];         /* message strings by id (addresses); also the buffer LoadMessageStrings loads */
extern u32 D_80071DF0[];         /* [0]: the string of message 0xFF */
int LoadMessagesByIdKind(int id, int kind, u32 value);
int LoadMessageStrings(int which);
int LoadMessageIntoFreeSlot(int arg);
u16 GetCurrentMessageId(void);
void ShowMessageFor(int id, int count);
void ClearMessage(int id);
void *AllocMemory(u32 size);
void FreeMemory(void *ptr);
void AddDebugMessage(u32 ctx);
void AddDebugMessageByKind(u32 ctx, int a, const char *file, int line, int b);
void HaltProgram(void);


/* source/core/ilist.c */
extern char IlistSourceName[];       /* "source/core/ilist.c" */

/* Index list: `slots` is indexed by an entry number, `cursor` remembers the last id handed out. */
typedef struct IList {
    u16 size;                   /* bytes in `slots` */
    u8 count;                   /* ids go from 1 to count */
    u8 cursor;
    u8 *slots;
    void **entries;             /* 0x08: entry pointers by index; only the model list (ModelList) has it */
} IList;

/* Returns non-zero (low 16 bits) when `id` is acceptable. */
typedef u32 (*ModelsTestFn)(IList *list, int id, int arg);
/* Called by ReleaseIdListEntry with the list and the id that is being released; the result is ignored. */
typedef void (*ModelsFreeFn)(IList *list, int id);
/* Called by InitIdList once for every index 0..count-1. */
typedef void (*IListInitFn)(IList *list, u32 index);

/* Debug text: these words hold pointers to constant strings. */
extern char DebugLineFormat[];     /* "%s" + newline */
extern u32 DebugAssertTitle;    /* -> "-Assert failed-" */
extern u32 DebugFatalTitle;     /* -> "-Fatal Error-" */
extern u32 DebugMessageFormat;     /* -> "Fail: %s" */
extern u32 DebugFileLineFormat;    /* -> "%s, line: %d" */

/* Report a fatal error the way the original asserts do, then halt. */
#define CORE_FAIL(file, line) \
    do { \
        AddDebugMessage(DebugFatalTitle); \
        AddDebugMessageByKind(DebugFileLineFormat, 1, (file), (line), 0); \
        HaltProgram(); \
    } while (0)

/* Same with a message line first (used by the menus assert). */
#define CORE_FAIL_MSG(msg, file, line) \
    do { \
        AddDebugMessageByKind(DebugMessageFormat, 0, (msg), 0, 0); \
        AddDebugMessageByKind(DebugFileLineFormat, 1, (file), (line), 0); \
        HaltProgram(); \
    } while (0)

/* source/core/menus.c */
extern char MenusNestedMsg[];        /* "Menus nested too deeply" */
extern char MenusSourceName[];        /* "source/core/menus.c" */
extern char MenuStackEmptyMsg[];        /* "Menu stack empty" */
extern s16 MenuDepth;
extern u32 CurrentMenu;
extern u32 MenuStack[];        /* 6 entries */

/* source/core/overlay.c */
extern char OverlaySourceName[];        /* "source/core/overlay.c" */
extern char AssertFormat2[];        /* "%s" nl "%s, %ld" nl nl */

typedef void (*OverlayFn)(void);

/* A file on the disc as the asset loaders see it. */
typedef struct AssetEntry {
    u32 id;
    u32 size;                    /* bytes */
    u32 buffer;                  /* address the data is loaded to (0 = not allocated yet) */
    u8 pos[4];                   /* CD position bytes, handed to the CD loader as they are */
    u16 flags;                   /* bit 0 = loaded */
} AssetEntry;

typedef struct OverlayDesc {
    u32 address;                 /* load address, copied to request->buffer */
    AssetEntry *request;
    OverlayFn init;              /* called after loading */
    OverlayFn exit;              /* called when another overlay replaces this one */
    s16 id;
} OverlayDesc;
extern OverlayDesc *CurrentOverlay;

int LoadAsset(AssetEntry *entry);
int printf(const char *fmt, ...);
int DrawSync(int mode);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void FlushCache(void);

/* source/core/mcdfile.c, source/core/fileiocd.c */
void DebugPrintf(u32 fmt, ...);
void DebugPause(void);
void PrintMemoryStats(void);
int ReadAssetHeader(AssetEntry *entry, u32 buffer, int a, int b);
int SearchAssetOnCd(AssetEntry *entry);
u16 LoadAssetFromCd(void);       /* low 16 bits non-zero = still busy */

extern char D_80024C1C[];        /* format printed when a memory card buffer cannot be allocated */
extern char McdFileSourceName[];        /* "source/core/mcdfile.c" */
extern char AssertFormat4[];        /* "%s" nl "%s, %ld" nl nl */
extern char StringLineFormat[];        /* "%s" + newline (own copy of mcdfile.c) */
extern u16 AssetDebugFlags;           /* debug flags, bit 1 = print memory statistics */
int BeginLoadAsset(AssetEntry *entry);
extern const char *LoadMessageFormat;   /* format of the load message (gp) */
extern char D_80024E68[];        /* "%s ... " debug print of a loaded asset */
extern u16 CardNameCharTable[];         /* character value table of the memory card file names */
int HashSubFileName(const u8 *name);
void EndFrame(void);
extern char FileioCdSourceName[];        /* "source/core/fileiocd.c" */
extern char AssertFormat5[];        /* "%s" nl "%s, %ld" nl nl */
extern char AssertFormatNl2[];        /* "%s" + newline (own copy of fileiocd.c) */
extern u32 CdLoadState;
extern u32 CdLoadDest;
extern u32 CdLoadSectors;
extern u8 CdLoadPos[4];

/* Assert that was compiled with DebugPrintf: title, file and line, printed, then a trap and a pause.
 * `fmt1` and `fmt2` are the file's own "%s" + newline and "%s" nl "%s, %ld" nl nl strings. */
#define CORE_ASSERT_FAIL(fmt1, fmt2, file, line) \
    do { \
        DebugPrintf(DebugAssertTitle); \
        DebugPrintf(DebugFileLineFormat, (u32)(file), (line)); \
        printf((fmt1), DebugAssertTitle); \
        printf((fmt2), DebugFileLineFormat, (file), (line)); \
        __asm__ volatile("break 1, 7"); \
        DebugPause(); \
    } while (0)

/* Same with a message (used by ifffile.c). */
#define CORE_ASSERT_MSG_FAIL(fmt1, fmt2, msg, file, line) \
    do { \
        DebugPrintf(DebugMessageFormat, (u32)(msg)); \
        DebugPrintf(DebugFileLineFormat, (u32)(file), (line)); \
        printf((fmt1), DebugAssertTitle, (msg)); \
        printf((fmt2), DebugFileLineFormat, (file), (line)); \
        __asm__ volatile("break 1, 7"); \
        DebugPause(); \
    } while (0)

/* libc and small helpers */
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, int n);
char *strcpy(char *dst, const char *src);
u32 strlen(const char *s);
char *strncpy(char *dst, const char *src, u32 n);
int putchar(int c);
int FntLoad(int x, int y);
int FntOpen(int x, int y, int w, int h, int isbg, int n);
void SetDumpFnt(int id);
u32 ReadBigEndianU32(const u8 *p);                   /* reads a big-endian 32-bit value */
void CopyFourBytes(const u8 *src, char *dst);     /* copies 4 bytes and appends a NUL */
int GetSubFileSize(u32 key, const u8 *sub);

/* source/core/fileio.c */
extern char FileioSourceName[];        /* "source/core/fileio.c" */
extern AssetEntry AssetTable[];  /* table indexed by file id (20 byte entries; element type assumed) */

typedef struct FileRequest {
    u16 id;
    u16 unk2;
    AssetEntry *entry;           /* &AssetTable[id] */
    u8 sub[4];                   /* sub-file selector, copied from the caller */
    u8 unkC[4];
    s32 size;                    /* from GetSubFileSize */
    u32 arg14;
    u32 buffer;
    u32 arg1c;
} FileRequest;

typedef struct FileSlot {
    struct FileSlot *next;       /* 0x00: queue link */
    struct FileSlot *prev;       /* 0x04 */
    int (*callback)(struct FileSlot *); /* 0x08: state function, see RunSlotState */
    u8 unkC[0x20];
    s32 size;                    /* 0x2C: size of the data block behind the slot (0 = none) */
    u16 unk30;
    u16 state;                   /* 0x32 */
    u16 pool;                    /* 0x34: 0x10 | pool index when the slot belongs to a pool (AllocFileSlot) */
    u16 flags;                   /* 0x36: low byte kept, high byte = priority class */
    FileRequest *request;
} FileSlot;

typedef void (*FileCb)(void);
int ModelLoadTask(FileSlot *slot);
typedef int (*FileReqFn)(struct FileSlot *slot);        /* FileRequest.arg1c: called by ModelLoadTask */
FileSlot *AllocFileSlot(FileCb cb, int arg);
void ReleaseFileSlot(FileSlot *slot);

/* source/core/ifffile.c */
extern char FormId[];        /* "FORM" */
extern char AssertFormatMsg[];        /* "%s" nl "%s" nl */
extern char NotIffFormMsg[];        /* "Not an iff form" */
extern char IffFileSourceName[];        /* "source/core/ifffile.c" */
extern char AssertFormat3[];        /* "%s" nl "%s, %ld" nl nl */

/* Returns non-zero (low 16 bits) to stop the walk. */
typedef int (*IffHandler)(const u8 *data, const char *id, u32 size, u32 arg);
typedef struct IffChunkDef {
    const char *name;            /* 4 characters, '?' matches any character */
    IffHandler handler;
} IffChunkDef;


int ParseIffFile(const u8 *data, const IffChunkDef *table, u32 arg);

/* source/core/sfx.c */
extern char SfxSourceName[];        /* "source/core/sfx.c" */
extern s32 SfxHandles[];        /* SPU sound handles by sound number, -1 = not loaded; [2] holds the SPU memory */
extern u16 SfxFlags[];          /* [0]: bit 0 = sound loading enabled (array form: lies outside gp range, must not go to sdata) */
extern IffChunkDef SoundBankChunkHandlers[]; /* chunk handlers of a sound bank (SfxChunkHandler is one of them) */
int ParseDecimal(const char *s);
s32 LoadSoundBank(int number, const u8 *data, s32 current);
int LoadSubFile(AssetEntry *entry, void *buffer, const u8 *sub);
int LoadWholeSubFile(AssetEntry *entry, u8 *buffer, const u8 *sub);
int OpenMcdEntry(AssetEntry *entry);
s32 SpuMalloc(s32 size);
s32 SpuFree(u32 addr);
/* sound system (text_8003EC60.c / text_8003FF00.c / exe_small.c) */
/* What the play functions are given: a sound and how to play it (-1 = use the default of the sound). */
typedef struct VoiceCtx {
    u32 sound;                   /* 0x00 */
    s32 vol;                     /* 0x04 */
    s32 pan;                     /* 0x08: > 0 quieter on the left, < 0 quieter on the right (1/16384 per unit) */
    s32 pitch;                   /* 0x0C */
    s32 reverb;                  /* 0x10: non-zero = send the voice to the reverb */
} VoiceCtx;
int PlayVoiceSound(VoiceCtx *ctx, int prio);
int StopVoice(int handle);
void StopAllVoices(void);
s16 GetSoundEntryVolume(int i);
u16 GetReverbOption(void);
s32 SquareRoot0(s32 v);
void SetupSfx(int file, const u8 *sub, int slot);
u16 GetMusicVolume(void);
void UpdateVoices(void);
int LoadSoundConfig(void);
void StartSpu(void);
void FreeAllVoices(void);
extern u32 VoiceTickCounter[];         /* ticks that passed since the last UpdateVoices */
u16 ExchangeSoundOption(int a);
s32 FreeSpuMemory(u32 addr);
void SetSpuMasterVolume(s16 volume);
int SetVoiceVolumePan(int handle, int vol, int pan);
int SetVoicePitch(int handle, int pitch);
void SetReverbOption(int a);
void SetGeomOffset(s32 x, s32 y);
int CdInit(void);
void CdSetDebug(int level);
u32 GetLevelDataWord(int id);   /* first word of the data of level `id`, 0 when no level is loaded; see text_80031BF0.c */
u32 GetCurrentLevelDataWord(void);   /* the same for the level number in CurrentLevelId */
/* PsyQ SpuCommonAttr (0x28 bytes); `mask` says which of the other fields the call applies. */
typedef struct SpuVolume { s16 left, right; } SpuVolume;
typedef struct SpuCommonAttr {
    u32 mask;
    SpuVolume mvol;              /* 0x04: master volume */
    s32 mvolmode;
    SpuVolume mvolx;
    struct { SpuVolume volume; s32 reverb; s32 mix; } cd;     /* 0x10 */
    struct { SpuVolume volume; s32 reverb; s32 mix; } ext;    /* 0x1C */
} SpuCommonAttr;
void SpuSetCommonAttr(SpuCommonAttr *attr);
/* PsyQ SpuVoiceAttr (0x3A bytes); `mask` says which fields the call applies. */
typedef struct SpuVoiceAttr {
    u32 voice;                   /* 0x00: bit mask of voices */
    u32 mask;                    /* 0x04 */
    SpuVolume volume;            /* 0x08 */
    SpuVolume volmode;           /* 0x0C */
    SpuVolume volumex;           /* 0x10 */
    u16 pitch;                   /* 0x14 */
    u16 note;                    /* 0x16 */
    u16 sampleNote;              /* 0x18 */
    s16 envx;                    /* 0x1A */
    u32 addr;                    /* 0x1C: SPU memory address of the sample */
    u32 loopAddr;                /* 0x20 */
    s32 aMode;                   /* 0x24 */
    s32 sMode;                   /* 0x28 */
    s32 rMode;                   /* 0x2C */
    u16 ar, dr, sr, rr, sl;      /* 0x30 */
} SpuVoiceAttr;
/* PsyQ SpuReverbAttr (0x14 bytes). */
typedef struct SpuReverbAttr {
    u32 mask;
    s32 mode;
    SpuVolume depth;
    s32 delay;
    s32 feedback;
} SpuReverbAttr;
void SpuInit(void);
void SpuStart(void);
void SpuInitMalloc(s32 num, char *top);
void SpuSetTransferMode(s32 mode);
s32 SpuSetReverb(s32 on);
s32 SpuReserveReverbWorkArea(s32 on);
void SpuSetReverbModeParam(SpuReverbAttr *attr);
void SpuClearReverbWorkArea(s32 mode);
void SpuSetVoiceAttr(SpuVoiceAttr *attr);
void SpuSetKey(s32 onOff, u32 mask);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
s32 SpuGetKeyStatus(u32 mask);
void SpuSetReverbVoice(s32 onOff, u32 mask);
void SpuSetVoiceVolume(int voice, s16 left, s16 right);
u32 SpuSetTransferStartAddr(u32 addr);
u32 SpuWrite(u8 *data, u32 size);
s32 SpuIsTransferCompleted(s32 mode);

/* One sound of the loaded sound banks, 32 bytes each, 256 of them at SoundBankEntries (filled by LoadSoundBank). */
typedef struct SoundRec {
    u32 addr;                    /* 0x00: SPU address of the sample */
    u16 prio;                    /* 0x04 */
    u16 len;                     /* 0x06: length in ticks (or the numerator for a pitch dependent length) */
    s16 vol;                     /* 0x08: default volume */
    s16 pitch;                   /* 0x0A: default pitch */
    u16 flags;                   /* 0x0C: 1 = keep the voice, 2 = fixed length, 4 = endless */
    u16 voice;                   /* 0x0E: voice used last */
    u16 aMode, sMode, rMode;     /* 0x10 */
    u16 ar, dr, sr, rr, sl;      /* 0x16 */
} SoundRec;
extern SoundRec SoundBankEntries[];
int LoadConfigFile(const char *name, char *buf);
/* source/core/main.c */
extern char MainSourceName[];        /* "source/core/main.c" */
extern s32 GameState;           /* state of the main loop (0..17, 1 = leave the loop) */
extern u32 GameFlags;           /* global game flags (bit 0x80 / 0x8 / 0x2000 are touched by the main loop) */
extern u16 D_80069D86;
extern u8 OverlayLoadArea[];          /* start of the overlay load area, handed to the overlay init calls */
extern u8 D_800968B0[];
extern u8 D_800D0FD0[];
extern u8 D_800D0FF4[];
extern u8 D_800D1018[];
/* The next four lie outside gp range: array form keeps the compiler from putting them in sdata; use [0]. */
extern u8 AreaVariant[];
extern u8 EffectModeBits[];
extern u32 GameSlotQueue[];

/* Object that CurrentScene points to: only the fields used by the main loop are known. */
typedef struct MainScene {
    u8 pad0[0x32];
    u16 progress;                /* the loading wait loop runs while this is below 5 */
    u8 pad34[4];
    u32 field38;
} MainScene;
extern MainScene *CurrentScene[];   /* [0]: current scene object (outside gp range, see above) */

int VSync(int mode);
int LoadScreenMessages(int a, AssetEntry *entry, int b);
void LoadOverlayByIndex(int idx);
int IsCdAvailable(void);
void SetCurrentMessageId(int a);
void SetSoundVolume(int a);
void UpdatePadPorts(void);
void RunSlotList(u32 a);
void FillOverlayArea(void);
void FinishSceneSetup(void);
void SetActorKind(u32 a, int b);
void LoadActorKindRecords(void *a);
void LoadGameProgress(void *a);
void LoadStartPositionFromSave(void *a);
void RestoreSoundVideoSettings(void *a);
void LoadEventState(void *a);
void InitFrontEnd(void);
void ShutdownFrontEnd(void);
void RunFrontEnd(void);
void DrawCredits(void);
void PlayStandardMovie(void *a, int b);
void GameFrameStep(void);
void ShutdownLevel(void);
void GameMainLoop(void);
void PlayMovieFullScreen(void *a);

/* PsyQ calls used by the loading screen (the SDK itself is not part of this repository). */
typedef struct Rect { s16 x, y, w, h; } Rect;      /* PsyQ RECT */
int sprintf(char *dst, const char *fmt, ...);
void DrawPrim(void *prim);
void SetDispMask(int mask);
void LoadImage(Rect *rect, void *data);
void SetDefDispEnv(void *env, int x, int y, int w, int h);
void SetDefDrawEnv(void *env, int x, int y, int w, int h);
void PutDispEnv(void *env);
void PutDrawEnv(void *env);

/* PsyQ POLY_F4: flat shaded quad; `len` is the number of words after the tag. */
typedef struct PolyF4 {
    u8 tagPad[3];
    u8 len;
    u8 r, g, b, code;
    s16 x0, y0, x1, y1, x2, y2, x3, y3;
} PolyF4;

/* source/core/loadscr.c */
extern char LoadscrSourceName[];        /* "source/core/loadscr.c" */
extern Rect DrawBufferRects[];        /* [2] draw buffers, 0xB8 bytes apart; only the display rectangle is known */
extern u16 LoadingScreenFileIds[];         /* file id of the loading screen, by AreaVariant / by the id's high nibble */
extern char LoadingScreenNameFormat[];        /* "LE%c%d" */
extern char Lod0Name[];        /* "LOD0" */
extern char PapFormat[];        /* "PAP%d" */
extern u16 LoadingScreenInfo[];         /* loading screen description by id: low byte = number, bits 8..11 = file */
extern u16 LoadingTarget[];         /* both lie outside gp range: array form, use [0] */
extern u16 LoadingBarCounter[];
extern u16 D_8007C76C[];
extern u16 D_8007C76E[];
extern u32 GameStateFlags[];
extern u8 D_800D28DB[];
char *GetCurrentMessageName(void);
int GetRandomNumber(void);
int GetUnpackedSize(void *a);
void UnpackData(void *src, void *dst);
void DecompressData(const u8 *src, u8 *dst);
u32 GetDecompressedSize(const u8 *src);
void MergeFreeBlocks(void);
void UnloadAsset(AssetEntry *entry);
void FillRectWithColour(Rect *rect, const u8 *rgb);
int GetDrawBufferIndex(void);
void LoadScreenHandler(u32 flags, u16 id);

/* source/core/movie.c */
extern char MovieSourceName[];        /* "source/core/movie.c" */
extern void *MovieWorkBuffer;         /* work buffer of the movie player (0x11000 bytes), NULL when idle */
extern u16 MovieStopCode[];         /* [0]: stop code to report when the abort callback fires (outside gp range, use [0]) */

typedef struct MovieDesc {
    u16 fileId;                  /* index into AssetTable (PlayMovieFile builds the path from it) */
    u16 pad02;
    const char *path;            /* name of the movie file on the disc */
    s16 depth;                   /* 0x08: 1 = 24 bit pictures */
    s16 clearBars;               /* 0x0A: non-zero = clear the unused screen area */
    u16 width;                   /* 0x0C: width of the frame in pixels */
    u16 areaW;                   /* 0x0E: width of the picture area */
    u16 offsetY;                 /* 0x10 */
    u16 frameW;                  /* 0x12: frame size the stream headers must report */
    u16 frameH;                  /* 0x14 */
    u16 pad16;
    u32 lastFrame;               /* 0x18: highest frame number allowed in the stream */
    u32 inSize;                  /* 0x1C: size of the decoder input buffers (0 = 0x20400) */
    u16 stopCode;                /* 0x20 */
} MovieDesc;

/* State shared with the decoder interrupts. */
typedef struct MovieState {
    u16 abort;                   /* set from outside to stop playback */
    u16 ready;                   /* set by the decoder callback when a slice is decoded */
    s16 shown;                   /* index of the display environment on screen */
    s16 inIdx;                   /* which of inBuf is fed to the decoder */
    s16 outIdx;
    u16 pad0A;
    u32 inBuf[2];
    u32 outBuf[2];
    u8 disp[2][20];              /* DISPENV x 2 */
} MovieState;
extern MovieState CurrentMovieState;

/* Movie parameters copied from the MovieDesc (0x30 bytes in front of CurrentMovieState). */
typedef struct MovieCtx {
    u16 depth;                   /* 0x00: 1 = 24 bit */
    u16 width;                   /* 0x02 */
    u16 areaW;                   /* 0x04 */
    u16 offsetY;                 /* 0x06 */
    u16 frameW;                  /* 0x08 */
    u16 frameH;                  /* 0x0A */
    u32 lastFrame;               /* 0x0C */
    u16 stopCode;                /* 0x10 */
    u16 pad12;
    u32 frame;                   /* 0x14: stream frame counter */
    Rect dest[2];                /* 0x18: where the decoded slices go, by buffer */
    Rect cur;                    /* 0x28: slice being uploaded */
} MovieCtx;
extern MovieCtx MovieContext;

typedef s16 (*MovieCb)(void);    /* returns non-zero to stop playback */

int DecDCTvlcBuild(void *buf);
int CdSearchFile(void *file, const char *name);
void DecDCTin(void *data, int mode);
void DecDCTout(void *data, int size);
void SetupMoviePlayback(MovieDesc *movie, Rect *a, Rect *b);
s16 StartMovieRead(void *file);
u32 *GetNextMovieFrame(void);
void DecodeMovieFrame(u32 *stream);
int GetDisplayDepthMode(void);
u32 GetMdecSliceSize(void);
void WaitForMdecPicture(void);
int ReturnTwoCallback(s16 *flag);
void StopMoviePlayback(Rect *a, Rect *b);
s16 PlayMovie(MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout);
void MdecOutputCallback(void);
void *AllocMemory2(u32 size);
void ClearMovieBuffers(Rect *a, Rect *b);
u32 PixelsToVramUnits(u32 w);
void PlayMovieFile(MovieCb abortCb, MovieDesc *movie, Rect *a, Rect *b, int timeout);
extern char MoviePathFormat[];         /* movie path format */
extern Rect D_800721A0[];        /* second draw buffer */
u16 NextMemorySerial(void);
void FreeAgedBlocks(u32 a);
void StUnSetRing(void);
typedef void (*DecoderCb)(void);
void DecDCToutCallback(DecoderCb cb);
int ClearImage(Rect *rect, u8 r, u8 g, u8 b);
int CdRead2(int mode);
int StGetNext(u32 **addr, u32 **header);
void DecDCTvlc2(u32 *bs, u32 *out, void *table);
void StFreeRing(u32 *addr);
void DecDCTReset(int mode);
void DecDCTvlcSize2(int size);
void StSetRing(void *ring, int size);
void StSetStream(int is24, u32 start, u32 end, void *f1, void *f2);
void StCdInterrupt(void);
extern u32 StCdIntrFlag[];       /* outside gp range, use [0] */

/* source/core/psx.c */
extern char PsxSourceName[];        /* "source/core/psx.c" */

/* Ordering table + primitive buffer descriptor handed out by AllocOrderingTable. */
typedef struct OtBuf {
    u32 *ot;
    u32 length;
    u32 f08;
    u32 f0C;
    u32 f10;
    u32 flags;                   /* 0x14: 4 = has a table, 2 = has a primitive area */
} OtBuf;

/* One of the two display buffers (0xB8 bytes each, at DisplayBuffers). */
typedef struct DrawBuf {
    u8 disp[0x14];               /* DISPENV */
    s16 clipX, clipY, clipW, clipH;   /* DRAWENV.clip, the DRAWENV (0x5C bytes) starts here */
    u8 drawPad[0x2A - 0x1C];
    u8 dtd, dfe, isbg, r0, g0, b0;
    u8 drawRest[0x70 - 0x30];
    Rect view;                   /* DrawBufferRects for buffer 0 */
    Rect area;                   /* D_800720F0 for buffer 0 */
    u8 pad80[0x94 - 0x80];
    u32 slots[8];                /* [4] = primitive buffer (OtBuf), [7] = second OtBuf, all zeroed at init */
    struct DrawBuf *next;        /* the other buffer */
} DrawBuf;
extern DrawBuf DisplayBuffers[2];
extern DrawBuf *DisplayedBuffer;      /* buffer on screen */
extern DrawBuf *DrawingBuffer;      /* buffer drawn into */
extern u32 CurrentOrderingTable, D_8006A094, PrimitiveBufferCursor, PrimitiveBufferEnd, PrimitiveCount, MaxPrimitiveCount;

void ClearOTagR(u32 *ot, int length);
void DrawOTag(u32 *ot);
void ResetRCnt(u32 arg);
extern u16 LastFramePrimCount;           /* primitive count of the last frame */
void DrawMessageBox(int flag);
int HandleMessageRequest(const u8 *p);
void ClearOrderingTables(void);
void SetupOverlays(void);
void SizeOverlayAreas(void);
void SetBackgroundColour(const u8 *rgb);
OtBuf *AllocOrderingTable(int a, int size);
void MarkVramRecord(Rect *rect);
int AllocVramRegionMode2(Rect *rect, int w, int h);
void InitDoubleBuffer(void);

/* source/core/screenfx.c */
extern char ScreenfxSourceName[];        /* "source/core/screenfx.c" */
extern char AssertFormat[];        /* "%s" nl "%s, %ld" nl nl */
extern char AssertFormatNl[];        /* "%s" nl */
extern s16 SineTable[];         /* 4096 entries, a wave (sine-like) table */
extern u16 LevelValueLimits[];         /* limit by level */
extern u16 GradientEffectFlags;           /* flags, bit 1 is cleared when the effect hits its lower end */
extern u8 CurrentLevelNumber[];          /* outside gp range, use [0] */

/* Effect object: a tiny stack machine (stack of 8 values at +0x0C, depth in sp) plus its state. */
typedef struct ScreenFx {
    u8 pad0[0x0C];
    s32 stack[8];
    u32 pad2C;
    u16 sp;                      /* depth of the stack */
    u16 state;                   /* 3 = start, 0x1B..0x1D = running */
    u8 pad34[4];
    u32 *noise;                  /* 4 words of per-effect random phase */
} ScreenFx;
typedef struct LevelInfo {
    s32 x;                       /* 0x00 */
    u32 pad4;
    s32 z;                       /* 0x08 */
    u8 padC[0x1C];
    s16 f28;                     /* 0x28: map cell index */
    u8 pad2A[0x22];
    u32 f4C;                     /* non-zero while the level has the game paused or running a cutscene (music stays) */
    u8 pad50[8];
    u32 f58;                     /* bit 1 = the gradient background effect is allowed */
} LevelInfo;

int MapCellTypeToByte(int a);
s16 GetCameraYawSpeed(void);
void QueueGouraudQuad(Rect *rect, const u8 *colors, int z);
int UpdateScreenEffect(ScreenFx *fx);
int GetVehicleMode(void);                         /* overlay function */

/* PsyQ POLY_FT4: textured quad. */
typedef struct PolyFT4 {
    u8 tagPad[3];
    u8 len;
    u8 r, g, b, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1E;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad26;
} PolyFT4;
void SetPolyFT4(void *prim);
void SetSemiTrans(void *prim, int on);
void AddPrim(void *ot, void *prim);
void QueueTexturedQuad(void **out, Rect *rect, void *tex, const u8 *rgb, u32 flags);
/* Texture rectangle of a sprite (16 bytes): the four corners u/v, the clut and the texture page. */
typedef struct TexRect {
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u8 u2, v2;
    u16 pad2;
    u8 u3, v3;
    u16 pad3;
} TexRect;
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);
void InitCARD(int val);
void StartCARD(void);
void _bu_init(void);
void *DrawPerspectiveSprite(void **out, const s32 *pos, const u8 *rgb, const u8 *tex, int w, int h, const u8 *mat, const s16 *ang);
void *DrawRotatedTexturedQuad(void **out, const s16 *ang, const u8 *rgb, const u8 *tex, int scale, int z);
void DrawObjectShadow(u8 *who, u32 *shape);
void DrawShadowQuad(u8 *o, const s32 *pos, u32 size, const u8 *rgb);
int DrawTexturedSprite(int x, int y, const TexRect *t, const u8 *rgb, u16 now);
s16 DrawTexturedSpriteFlagged(int x, int y, const TexRect *t, const u8 *rgb);
s16 DrawTexturedSpritePlain(int x, int y, const TexRect *t, const u8 *rgb);
s16 DrawTexturedSpriteDefaultColour(int x, int y, const TexRect *t);
void **QueueSpriteQuad(void **out, int x, int y, const TexRect *t, const u8 *rgb);
void **QueueSpriteWithPageChange(void **out, int x, int y, const TexRect *t, const u8 *rgb);
void **QueueFlatQuad(void **out, const Rect *r, const u8 *rgb, u32 flags);
void **QueueTexturedQuadAt(void **out, int x, int y, const TexRect *t, const u8 *rgb, u32 flags);
void QueueScaledTexturedQuad(int x, int y, const TexRect *t, u32 shade, int scale);
void QueueGouraudQuadColours(const Rect *r, const u8 *rgb);
void OpenMemoryCardEvents(void);
void SetMasterVolumePercent(int percent);
void DrawBlackRect(int x0, int y0, int x1, int y1);
int StepZoomTransition(void);
int DrawZoomTransition(void);
void StartTransitionCallback(void);
int UpdateGradientEffect(ScreenFx *fx);

/* source/core/models.c */
extern char ModelsSourceName[];        /* "source/core/models.c" */
extern IList ModelList[];       /* model list; [0].slots maps a model number to an index into ModelEntryTable (outside gp range, use [0]) */
extern struct ModelEntry **ModelEntryTable[];   /* entries by index, [0] */
extern struct ModelEntry *ModelEntryPool;      /* pool of preallocated entries (0x28 bytes each), NULL = allocate */
extern u16 ModelGeneration;           /* generation counter written to new entries */
extern u8 LevelIffHandlers2[], LevelIffHandlers[];      /* IFF handler tables */
u32 AddModelListEntry(IList *list, int id, int arg);

/* One loaded model (0x28 bytes). */
typedef struct ModelEntry {
    u8 flags;                    /* bit 1 = allocated from the heap, 0x1C copied from the header, 0x40 small model */
    u8 level;                    /* generation, see ModelGeneration */
    u16 link;                    /* 0xFFFF = none */
    u8 pad4;
    u8 tag;
    u8 f6, f7;                   /* 0xFF */
    void *data;                  /* 8: header data of the model, 0 = not in use */
    void *unk;                   /* 0xC */
    void *verts;                 /* 0x10: vertex data, 0 = not in use */
    void *arr5;                  /* 0x14 */
    void *arr6;                  /* 0x18 */
    s16 bound[6];                /* 0x1C: header values, the last three negated */
} ModelEntry;

/* Header of a model chunk (0x14 bytes, the data follows). */
typedef struct ModelHeader {
    u16 count;                   /* low 12 bits: number of vertices, high 4 bits: flags */
    s16 size;
    u8 texture;                  /* texture page index */
    u8 pad5;
    u16 b[6];                    /* 6: bounds */
    u8 pad12[2];                 /* 0x12 as u16: flag, see ModelChunkHandler */
} ModelHeader;

int GetTexturePageIndex(int index);
void *GetTextureOffset(int page);
void ReleaseModelSelectorSlots(ModelEntry *entry);
void InitIdList(IList *list, u32 size, u32 count, u8 *slots, void **entries, IListInitFn init);
void ReleaseIdListEntry(IList *list, u32 index, ModelsFreeFn fn);
void ClearModelListEntry(IList *list, int id);
u16 SetMemoryFlags(int a);
void DumpHeap(void);
void EmptyActorsFunc(void);
int NextModelGeneration(void);
void ReleaseModel(u32 num);
void ReleaseModelsFromGeneration(u32 level);
void CreateEmptyModelEntries(void);
void DetachModelEntries(void);
void SetupModel(u32 num, u32 flag, void *data, s16 *verts, s16 *arrB, void *arr6, void *unk, ModelHeader *hdr);
ModelEntry *ModelChunkHandler(ModelHeader *hdr, const char *id, u32 size, u32 arg);
int ModelChunkHandler2(ModelHeader *hdr, const char *id, u32 size, u32 arg);
int ModelChunkHandlerLarge(ModelHeader *hdr, const char *id, u32 size, u32 arg);
void *LoadModelsSubFile(int file, const u8 *sub);

/* source/core/textures.c */
extern char TexturesSourceName[];        /* "source/core/textures.c" */
extern char BadTextureLetterMsg[], BadTextureLetterMsg2[];   /* messages of the bad texture letter assert */

/* One texture set (0x4E0 bytes, ten of them at TextureSets). */
typedef struct TexSlot {
    void *data;                  /* 0x000: loaded texture data, NULL = empty */
    void *data2;                 /* 0x004: copy of data */
    u8 entriesA[7][0x24];        /* 0x008 */
    u8 entriesB[14][0x24];       /* 0x104 */
    u8 *curA;                    /* 0x2FC: next free entry of entriesA */
    u8 *curB;                    /* 0x300: next free entry of entriesB */
    u16 clut[14][16];            /* 0x304: CLUT ids, 16 per palette */
    u16 mode;                    /* 0x4C4: 4 or 8 bit */
    u16 count;                   /* 0x4C6 */
    u16 limit;                   /* 0x4C8 */
    s16 tex[10];                 /* 0x4CA: offset (in 16 byte units) of texture n in data, -1 = none */
    u16 pad4DE;
} TexSlot;
extern TexSlot TextureSets[];     /* outside gp range */

int tolower(int c);
int MapTextureSlot(int a);
void ReleaseVramEntry(void *entry);
void FreeVramEntry(void *entry);
int GetTexturePageIndex(int c);
int GetTextureSetFromName(const u8 *p);
int GetTextureNumberFromName(const u8 *p);
void ResetTextureSet(int id);
void SetTextureSetDepth(int a, int mode);
void *GetTextureListA(int a);
void *GetTextureListB(int a);

/* Texture loading (continued) */
typedef struct TexRecord {       /* 16 bytes: one texture to place, a list ends with type == 0 */
    u32 x;
    u32 y;
    u32 type;                    /* 4 or 8 bit */
    u32 kind;
} TexRecord;
extern char TpgFormat[];        /* "TPG%d" */
extern char DefaultTexturePageName[];        /* 4 chars + a 5th byte at D_80069F08: default texture page name */
extern u8 D_80069F08;
extern u16 TextureListKinds[];         /* kinds of texture lists handled by TextureHandler */
extern u16 TextureRecords16[];         /* 16 entries of 4 u16 (x, y, type, kind) */
extern u32 TextureFileId[];         /* file id of the texture file (outside gp range, use [0]) */
extern u16 D_8007C762[], D_8007C764[], D_8007C766[], D_8007C768[];   /* number of textures per kind */
extern u8 TextureHandlerTable[];          /* IFF handler table of a texture file */

void SetupTextureSet(int kind, int count, TexRecord *recs);
void FreeTextureSet(int id);
int TextureImageHandler(void *data, const u8 *name);
void TextureHandler(void);

extern char TextureOverflowFormat[];        /* texture overflow message: name, count, used, limit */
int TextureBoundsHandler(const u8 *list, const u8 *name);
int TextureClutHandler(u8 *data, const u8 *name);
int ReadLittleEndianU32(void *data);
void ScaleColour(void *colour);

u16 GetClut(int x, int y);
int AllocVramPictureAligned(void *entry, int x, int y);
int AllocVramPicture(void *entry, int x, int y);
int AllocVramSlot(void *entry);

/* source/core/RayCone.c */
extern char RayConeSourceName[];        /* "source/core/RayCone.c" */

typedef struct Vec3 { s32 x, y, z, pad; } Vec3;     /* PsyQ VECTOR */

/* A world object (0x6A8 bytes, eight of them at WorldObjects); only the fields used here are known. */
typedef struct RayObj {
    u8 pad0[8];
    s16 visible;                 /* 0x008: cleared at the start of every pass, set for objects with a visible cell */
    u8 pad0A[2];
    u8 data[0x210];              /* 0x00C: handed to the renderer */
    u16 posX;                    /* 0x21C */
    u16 posZ;                    /* 0x21E */
    u8 pad220[8];
    u32 *params;                 /* 0x228: table, words 10..15 go to the renderer, must not be NULL */
    u8 pad22C[4];
    u32 f230;
    u8 *models;                  /* 0x234: table of 12 byte model records */
    u8 pad238[4];
    u32 f23C;
    u32 f240;
    u8 pad244[0x660 - 0x244];
    u32 f660;
    u8 pad664[4];
    u32 f668;
    u8 pad66C[0x6A8 - 0x66C];
} RayObj;
extern RayObj WorldObjects[];      /* [8] */

/* One of the 3x3 map cells around the camera (0x28 bytes, table MapCells, index 4 is the middle one). */
typedef struct RayCell {
    u16 mapOffset;               /* 0x00: index into the map at OverlayLoadArea, added to MapBaseIndex */
    u16 pad2;
    s32 x;                       /* 0x04: offset of the cell */
    s32 z;                       /* 0x08 */
    u16 *listStart;              /* 0x0C: model indices to draw, filled by the ray walker */
    u16 *listEnd;                /* 0x10 */
    u32 f14;
    RayObj *obj;                 /* 0x18: object of the cell, valid when `present` */
    s16 xLo, xHi, zLo, zHi;      /* 0x1C: visible part of the cell in 1/32ths (0..0x1F) */
    u16 present;                 /* 0x24: the map has an object for this cell */
    u16 visible;                 /* 0x26: a corner of the view lies in this cell */
} RayCell;
extern RayCell MapCells[];     /* [9] */

/* Argument block of RenderPolyCommands (only the words set by the ray cone are known). */
typedef struct RenderReq {
    u32 params[6];               /* 0x00: from RayObj.params */
    u32 f18;
    u8 *data;                    /* 0x1C: RayObj.data */
    u32 f660;                    /* 0x20 */
    u32 f668;                    /* 0x24 */
    u32 f23C;                    /* 0x28 */
    u32 f240;                    /* 0x2C */
    u8 *model;                   /* 0x30: the model record to draw */
    u32 v34;                     /* 0x34: copy of PrimitiveBufferCursor */
    u32 v38;                     /* 0x38: PrimitiveBufferEnd - 0xA00 */
    s16 s3C;
    s16 s3E;                     /* copy of PrimitiveCount */
    u32 f40;
    s16 s44;                     /* 0 or 0x40 */
    s16 pad46;
    u32 f48;                     /* 0xFFFF0480 */
} RenderReq;

extern s16 CameraRotation[];         /* camera rotation (SVECTOR), [1] = yaw */
extern s16 CameraPosition[];         /* camera position x, y, z (s16 each) */
extern s16 CameraRotation2[];         /* second rotation */
extern u16 *ViewAngleTable;          /* angle table: pairs (angle, scale), a pair with angle <= 0 ends it, one more scale follows */
extern u16 RayLengthScale;           /* ray length scale */
extern u16 MapBaseIndex;           /* base index into the map */
extern s16 HalfViewAngle;           /* half of the view angle */
extern s32 ViewDistance;           /* view distance */
extern u8 *ModelIndexLists;           /* 9 * 0x800 bytes of model index lists */
extern s32 ViewBoundsX[4];        /* x of the 4 corners of the bounding box of the view */
extern s32 ViewBoundsZ[4];        /* z of the corners */
extern u8 DefaultCameraMatrix[], D_80072218[], D_80061B60[];     /* MATRIX, VECTOR (translation result), scale VECTOR */
extern u32 RootCounterSamples[];         /* [0x16] = time of the last render call, [0x17] = their sum */
extern u32 D_80084020[], D_80084024[];
extern u8 *CameraObjects[];         /* [0]: object with a u16 at 0x88 */

void WalkRay(int angle, Vec3 *pos, int scale);     /* walks one ray over the map, adds model indices to the cells' lists */
void BuildRotationMatrix(const void *rot, void *matrix);
void RenderPolyCommands(RenderReq *req);
int GetRCnt(u32 spec);
int SetRCnt(u32 spec, u16 target, int mode);
int StartRCnt(u32 spec);
void *DrawSyncCallback(void (*cb)(void));

/* source/core/memory: heap block header. The blocks form a circular list that starts at the sentinel HeapSentinel. */
typedef struct MemBlk {
    u32 flags;                   /* size in bytes (multiple of 4) | 1 = free */
    u16 age;                     /* cleared when the block is taken, see FreeAgedBlocks */
    u16 pad06;
    struct MemBlk *next;         /* 0x08 */
    u8 unk0C;                    /* read by GetBlockSize */
} MemBlk;
extern MemBlk HeapSentinel;
void GetMemoryStats(int *freeMax, int *usedMax, int *freeCount, int *usedCount);
void ShowMemoryInfo(void);
int StartAssetRead(u32 key, u32 buffer, int a, int b);
s16 *FindSubFileEntry(u32 key, const u8 *sub);
int AssetNoOp(void);
void MulMatrix2(void *m0, void *m1);
void ScaleMatrix(void *m, void *scale);
void SetRotMatrix(void *m);
void SetTransMatrix(void *m);
void TransMatrix(void *m, void *t);
void ApplyMatrixLV(void *m, Vec3 *in, void *out);
void DrawVisibleCells(void);
/* source/mocap/mocap.c */
extern char MocapSourceName[];        /* "source/mocap/mocap.c" */

typedef struct Matrix { s16 m[3][3]; s16 pad; s32 t[3]; } Matrix;     /* PsyQ MATRIX */

/* A character that is drawn with motion capture data (0x10D8+ bytes); only the fields used here are known. */
typedef struct MocapObj {
    u8 pad0[0xA];
    u8 scaleIdx;                 /* 0x00A: index into the table of scale vectors ScaleVectors */
    u8 pad0B[0x18 - 0x0B];
    u32 f18;                     /* 0x018: from SkeletonTable by the first selector */
    u32 f1C;                     /* 0x01C: from WeiTable by the second selector */
    u8 pad20[0x8CC - 0x20];
    u32 f8CC;                    /* 0x8CC: no drawing while 0 */
    u8 pad8D0[0x10D4 - 0x8D0];
    u32 f10D4;                   /* 0x10D4: 0xFFFF = not set up (fatal) */
} MocapObj;

extern u32 SkeletonTable[], WeiTable[];     /* values by selector byte */
extern s32 ScaleVectors[];         /* scale vectors, 3 words each */
extern u16 TimeCounterB, TimeCounterA;         /* time counters */

void PushMatrix(void);
void PopMatrix(void);
void ScaleMatrixL(Matrix *m, void *scale);
void SetIdentityMatrix(Matrix *m);
void *BuildActorPose(MocapObj *obj, Matrix *m);
void SkinMocapVertices(void *a, MocapObj *obj, const u8 *desc);
void DrawMocapCharacter(MocapObj *obj, const u8 *desc, int unused, const u16 *pose);
/* source/mocap/bsf_bmc.c */
extern char BsfBmcSourceName[];        /* "source/mocap/bsf_bmc.c" */

/* Skeleton data: the header describes bone 0, bones 1..count follow, 0x50 bytes each. */
typedef struct MocapHeader {
    u8 pad0[4];
    u16 count;                   /* index of the last bone, below 0x20 */
    u8 pad6[2];
    u8 ncmd;                     /* number of commands of bone 0 */
    u8 cmds[0x47];
} MocapHeader;

typedef struct MocapBone {
    s16 parent;                  /* index of the parent's matrix minus one */
    u8 pad2;
    u8 ncmd;                     /* number of commands, 0 = the bone is a copy of its parent */
    u8 cmds[4];
    Matrix local;                /* 0x08 */
    Matrix after;                /* 0x28: multiplied after the animated matrix */
    u8 extra[8];                 /* 0x48 */
} MocapBone;

extern s16 D_80069D76;
extern u32 D_8006A040, D_8006A044;
void MultiplyMatricesGte(const Matrix *a, const Matrix *b, Matrix *out);     /* out = a * b */
void BuildRotationMatrixX(int angle, Matrix *m);
void BuildRotationMatrixY(int angle, Matrix *m);
void BuildRotationMatrixZ(int angle, Matrix *m);
void BuildRotationMatrixXYZ(int a, int b, int c, Matrix *m);
void BuildSymmetricMatrix(int value, void *extra, Matrix *m);
void BuildBoneMatrices(MocapHeader *hdr, const u8 *track, int chan, Matrix *out, Matrix *bones);
/* source/core/RayCone.c (continued): walking rays over the tiles of the cells */
extern u16 MiddleCellColumn, MiddleCellRow;     /* column / row of the middle cell in the map */
u32 *ZeroWord(u32 *p);
void EmptyRayConeFunc(void);
u32 WasTileSeen(Vec3 *p);
u16 WasTileSeenThunk(Vec3 *p);
void ClearSeenTiles(void);
/* text_80028E08: small math and state helpers */
extern u8 D_8006A038;
extern u8 ActorTable[];          /* six objects 0x11CC bytes apart, a u16 flag word at the start of each */
u8 ConsumeScriptFlag(void);
int GetActorsActiveMode(void);

/* CD audio (XA / CDDA) layer, text_8003FF00.c; PsyQ CD calls */
int CdControl(u8 com, const u8 *param, u8 *result);
int CdControlB(u8 com, const u8 *param, u8 *result);
int CdMode(void);
int CdPlay(int mode, const int *tracks, int offset);
int CdSync(int mode, u8 *result);
int CdReadSync(int mode, u8 *result);
int CdFlush(void);
int CdRead(int sectors, u32 dest, int mode);   /* dest is a memory address */
int CdPosToInt(const u8 *loc);
u8 *CdIntToPos(int i, u8 *loc);
void *CdReadyCallback(void (*cb)(int));
void AdvanceXaPosition(int a);
int IsKnownPadType(int a);
void SetSpuCdVolume(s16 volume);
void PlayCddaTrack(u16 track);
void PauseCdAudio(void);
void StartCdPlay(void);
void StartXaFile(AssetEntry *entry, int a1);
void StopXaStream(void);
void StopXaStreamIfActive(void);
void UpdateXaVolume(void);
void StopMusicByFlags(u32 flags);
void StartMusicByFlags(u32 flags);
void UpdateCdAudioChannels(void);
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);
int StartXaMusicCommand(const u8 *p);
void ResetSoundSlots(void);
void SetCdVolume(u16 volume);
void SetMusicVolume(u16 volume);
void StartLevelMusic(u16 a);
void ResetCdAudio(void);
void StopXaStreamNow(void);
void ResetXaState(void);
void SetXaVolumePercent(int a);
void PlayXaChannel(int n);
u16 GetMasterVolumeSetting(void);
void StartRandomXaAmbience(void);
void StopXaForLevelKind(void);
int StopSong(int song);
void StopAllSongs(void);
int SetupSong(int song, int mode, int flag, u8 vol);
int SetSongVolumePan(int song, u8 vol, u8 pan);
int LoadSong(const u8 *data, u16 id);
void InitSongSlots(void);


/* ---- state of the transition ---- */
typedef void (*FxCallbackFn)(u32 a, u32 b);
extern FxCallbackFn TransitionStartCallback;  /* run once when the transition is started, then cleared */
extern u32 TransitionArg0, TransitionArg1;   /* the arguments for it */
extern s32 ScreenZoom;           /* zoom: 512 = picture at full size */
extern s32 ZoomDirection;           /* zoom direction: <0 shrinking, >0 growing */
extern s32 TransitionDelay;           /* frames to wait before the transition starts to move */
extern u16 TransitionRunning;           /* non-zero while the transition runs */
extern u16 TransitionStarted;           /* 1 = started */

/* Takes the next primitive of the given type from the primitive buffer. */
#define PRIM_TAKE(p, type)     do {         (p) = (type *)PrimitiveBufferCursor;         PrimitiveBufferCursor += sizeof(type);         PrimitiveCount++;     } while (0)

/* Hooks the primitive into the first slot of the ordering table at CurrentOrderingTable (same as PsyQ addPrim). */
#define PRIM_LINK(p)     do {         u32 *ot_ = (u32 *)CurrentOrderingTable;         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)

int MeasureText(int font, const void *str, Rect *out);
int DrawText(int font, int x, int y, const void *str);
typedef void (*TextDrawFn)(int x, int y, const u8 *glyph, const u8 *colour);   /* GlyphDrawCallback: draws one glyph */
u16 DrawTextInFont(int font, int x, int y, const void *str, Rect *out);   /* text drawer; `out` (or NULL) gets the extent */
u16 DrawFormattedText(int font, int x, int y, Rect *out, const char *fmt, ...);   /* formatted variant of DrawTextInFont */
void FormatNumber(char *dst, int value, u32 flags);
int WrapText(int font, const Rect *box, const char *src, char *dst);
typedef void (*MenuInputFn)(void *item, void *menu);
void RunMenuInput(u32 menu);
void RunCurrentMenuInput(void);
void InsertSlotAtFront(void *list, void *node);
extern void *EffectSlotList[];       /* [0]: list the file slots are appended to */
typedef int (*SoundCtlFn)(int a);
extern SoundCtlFn SoundControlFunctions[4];
extern void (*IdleHook)(void);
extern char D_80024A14[];
void SetPolyG4(void *prim);


/* ---- map objects and units (source/core/map.c and the world code after it) ---- */
/* One 16 byte record of a map context (only the two halfwords that are written are known). */
typedef struct MapEntry {
    u16 pad0;
    u16 a;                       /* 0x02 */
    u16 pad4;
    u16 b;                       /* 0x06 */
    u8 pad8[8];
} MapEntry;

/* Destination of a palette block in video memory: 0x24 byte records, x/y at +8/+0xA (a Rect-like prefix). */
typedef struct MapClutDst {
    u8 pad0[8];
    u16 x;                       /* 0x08 */
    u16 y;                       /* 0x0A */
    u8 pad0C[0x10];
    u16 f1C;                     /* 0x1C: only meaningful for record 0, MBXChunkHandler reads it as ctx->f44 */
    u8 pad1E[6];
} MapClutDst;

/* Map loading context, six of them at MapContexts (0x1248 bytes each). */
typedef struct MapCtx {
    u16 f00;                     /* 0x00: priority, PickFreeMapContext picks the highest */
    u8 pad02[0x16];
    u16 f18;                     /* 0x18 */
    u8 pad1A[0x0E];
    MapClutDst clut[4];          /* 0x28: ends at 0xB8; clut[0].f1C is the word at 0x44 */
    u16 busy;                    /* 0xB8: non-zero = in use */
    u16 key;                     /* 0xBA: FindMbxContext looks the context up by this */
    u16 index;                   /* 0xBC: own index in MapContexts (set by ClearMapBuffers) */
    u16 count;                   /* 0xBE: number of entries */
    u16 kind;                    /* 0xC0: 4 or 8 */
    u16 padC2;
    u16 *table;                  /* 0xC4: remap table for chunk type '4' */
    MapEntry entries[0x118];     /* 0xC8 */
} MapCtx;
extern MapCtx MapContexts[];      /* [6] */

/* One loaded map block ("unit", 0x4C bytes, five of them at MapUnits). RayObj.params of an object points to
 * the unit the object shows. */
typedef struct MapUnit {
    u8 *data;                    /* 0x00: buffer the block was loaded into (AllocMemory'ed), NULL = none */
    const u8 *base;              /* 0x04: header of the block, set by the chunk handlers; keys of the six contexts
                                  *       are halfwords at base + 0x6C + 4 * n (0xFFFF = none) */
    s16 id;                      /* 0x08: tile id the block holds, 0 = none */
    u16 f0A;                     /* 0x0A: 0x800 when free, else a priority */
    u8 users;                    /* 0x0C: number of objects that show it */
    u8 pad0D[3];
    MapCtx *ctx[6];              /* 0x10: contexts of the block, NULL = none */
    MapCtx *ctx2[6];             /* 0x28: second table (handed to the renderer with the object's params) */
    u8 objs[8];                  /* 0x40: indices of the objects that use it, 0xF = free entry */
    u8 flags;                    /* 0x48: 1 = free, 2 = loading, 4 = in use */
    u8 pad49[3];
} MapUnit;
extern MapUnit MapUnits[];     /* [5] */

/* A world object of the map (the RayObj of RayCone, 0x6A8 bytes, eight of them at WorldObjects); only the fields
 * this file uses. Index it through MAP_OBJ so the stride does not depend on the RayObj declaration. */
typedef struct MapObj {
    s16 f00;                     /* 0x00: 0x800 when idle, else 0 or 2 */
    s16 f02;                     /* 0x02: index of the map cell it stands on (0xFFF = none) */
    u16 f04;                     /* 0x04 */
    u16 f06;                     /* 0x06: 1 = being set up */
    s16 f08;
    u8 pad0A[0x20C - 0x0A];
    u32 f20C;                    /* 0x20C: -> MapColourTable colour table entry */
    u8 pad210[8];
    u16 f218;                    /* 0x218: row length of the table */
    u8 pad21A[0x228 - 0x21A];
    MapUnit *unit;               /* 0x228 (RayObj.params) */
    u8 *table;                   /* 0x22C: 8 byte records */
    u8 *f230;                    /* 0x230: table of words indexed by cell position */
    u8 *models;                  /* 0x234: table of 12 byte records */
    u8 pad238[4];
    s16 *vertices;               /* 0x23C: (x, y) pairs */
    s16 *heights;                /* 0x240: z values */
    u8 pad244[0x66C - 0x244];
    u8 *buffer;                  /* 0x66C: AllocMemory'ed work buffer */
    u8 req670[0xC];             /* 0x670: handed to RunSlotList */
    u32 f67C;                    /* 0x67C */
    u8 f680[8];                  /* 0x680 */
    u8 pad688[0x6A8 - 0x688];
} MapObj;
#define MAP_OBJ(i) (((MapObj *)WorldObjects) + (i))
#define MAP_UNIT_OF_OBJ(i) (MAP_OBJ(i)->unit)

/* ---- source/core/map.c continued: text_80031BF0 ---- */
typedef struct StartPos { s32 x, z; u16 rot; } StartPos;      /* start position of a level */
FileSlot *StartCellLoad(int cellArg);
void AppendSlot(u32 queue, void *slot);
void AgeMapObjects(void);
void QueueOverlayCallbackSlot(void);
void QueueMapBlockSlots(int x, u32 queue, int y, int z);
void LinkUnitContexts(void);
void GetLevelStartPos(int type, StartPos *out);
void RememberLevelStartPos(int type, void *obj);
u32 SumVisibleObjectBufferSizes(void);
void GetLevelStartWorldPos(int id, Vec3 *out);
void GetCurrentLevelStartWorldPos(Vec3 *out);

typedef struct SlotQueue {
    FileSlot *head;              /* 0x00 */
    u32 pad4;
    FileSlot *cur;               /* 0x08: cursor of the walkers */
    u32 count;                   /* 0x0C */
} SlotQueue;
void UnlinkSlot(u32 queue, void *slot);
FileSlot *StartMapLoad(u32 arg);
void ReleaseMapObject(u32 id, u32 flag);
void DrawMessageBox(int a);
u16 GetScreenFxState(void);
void StartScreenTransition(u32 mode, FxCallbackFn cb, u32 arg0, u32 arg1);
u16 GetAreaSpawnKind(int type);
void SetSceneSpawnKind(int type);
void ChangeSpawnKindWithFade(int type);
int HandleSetTableByteMessage(const u8 *msg, FileSlot *slot);
int HandleRequestMapSlotMessage(const u8 *msg);
int CountQueuedLoadSlots(void);
void DrawLoaderDebugInfo(LevelInfo *level);
void DrawCellWordDebug(LevelInfo *level);
void DrawLevelDebugInfo(void);
FileSlot *FindQueuedSlotForUnit(int key, int cls, int *out);
void UnloadUnusedSlots(FileSlot **keep);
void StartLoadingAroundCell(int cell, u32 queue);
MapObj *GetMapObjectAtPos(int x, int z);
u8 *GetObjectRecordAtPos(int x, int z);
int GetObjectTableByteForMessage(const u8 *msg, int x, int z);

int GetMessageVerticalOffset(const u8 *msg, int x, int z);
int GetMessageTargetHeight(const u8 *msg, int x, int z);
int GetMessageOffset(const u8 *msg);

int GetCellSlopeByZ(const u8 *rec, int x, int z);

int GetCellSlopeByX(const u8 *rec, int a, int b);
int UpdateActorGroundInteraction(u8 *obj, int flags, int speed, int a3);

void GetSlopeStepVector(const u8 *rec, const s32 *pos, s16 *out);
int IsOnSlopeCellKindA(const void *obj);
int IsOnSlopeCellKindB(const void *obj);
int IsOnSlopeCellKind(const void *obj, int flag);
void CheckEdgeModelRecords(const s32 *obj, int range);
int PlayEffectAtPosition(const s32 *pos, int a);
void PlayObjectRecordSound(const s32 *pos, const void *obj);
void PlaySoundAtPosition(const s32 *pos, int sound);


/* State machine of an actor (stack of states, current state at 0x32, parameter block of the object). */
typedef struct StateStack {
    u16 value;
    u16 pad;
} StateStack;
typedef struct Fsm {
    u8 pad0[8];
    u32 w08;                     /* 0x08: pending argument */
    StateStack stack[9];         /* 0x0C */
    u16 sp;                      /* 0x30 */
    u16 state;                   /* 0x32 */
    u8 pad34[4];
    u8 *obj;                     /* 0x38 */
} Fsm;
typedef struct FsmParams {
    u32 w0;                      /* 0x00 */
    u8 pad4[4];
    u8 b8;                       /* 0x08: effect id */
    u8 b9;                       /* bit 4/5/7 select the behaviour */
    u8 bA, bB;
    u8 bC, bD, bE, bF;
    u8 pad10[3];
    u8 b13;
    u8 b14;
    u8 pad15;
    u16 h16;                     /* 0x16: energy */
    u16 h18;
    s16 h1A;
} FsmParams;
int HitReactionState(Fsm *f, void *pos, u32 *obj, FsmParams *p);
void ReactToHit(Fsm *f, u32 amount, u32 flags);
int ApplyHeightOffsetEffects(Fsm *f, int y1, int id1, int y2, int id2);
int MovingObjectProximityState(Fsm *f);
s32 EffectDoneState(Fsm *f);
int PlayStoredEffectState(Fsm *f);
int ReleaseObjectEffectDoneState(Fsm *f);
int ClearEffectByteState(Fsm *f);

int ReactionEffectState(Fsm *f);
int PlayEffect17State(Fsm *f);
int ReleaseObjectState(Fsm *f);
int PlayEffects40And42State(Fsm *f);
int ReactionLevelDurationState(Fsm *f);
int PlayEffect41State(Fsm *f);

int NearFocusEffectState(Fsm *f);
int EffectBurstState(Fsm *f);
int RandomDelayState(Fsm *f);
int LongTimerState(Fsm *f);

int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);
int ShortCountdownState(Fsm *f);
int PlayEffect12State(Fsm *f);
int PlayEffect13State(Fsm *f);
int PlayEffect11State(Fsm *f);
int PlayEffect5State(Fsm *f);
int PlayEffect4CState(Fsm *f);
void SetRandomWaitTime(Fsm *f, FsmParams *p);
int PlayEffect1BState(Fsm *f);
int StartObjectMove(Fsm *f, const u16 *v, int timer);
int StartRollQuarterBackSlow(Fsm *f);

int TwoPhaseState(Fsm *f);
int StartRolling(Fsm *f, int turn, int wait);
void PlayRollingSound(void);
int RollingFollowState(Fsm *f, u32 next);
int RollingFollowStateEntry(Fsm *f);

int RollingObjectState(Fsm *f);
int FallingObjectState(Fsm *f);

int StartMoveBy(Fsm *f);
int StartMovePlusZ(Fsm *f);
int StartMovePlusX(Fsm *f);
int StartMoveMinusX(Fsm *f);
int StartMoveMinusZ(Fsm *f);
int StartMovePlusZSecond(Fsm *f);
int StartMovePlusXSecond(Fsm *f);
int StartMoveMinusXSecond(Fsm *f);
int StartTurnOverTime(Fsm *f);
int StartRollQuarterBackFast(Fsm *f);
int StartRollQuarterFast(Fsm *f);
int StartRollHalfFast(Fsm *f);
int StartRollHalfSlow(Fsm *f);
int StartRollHalfBackFast(Fsm *f);
int StartRollHalfBackSlow(Fsm *f);
int SinkAndRiseState(Fsm *f);
int RiseAndSinkState(Fsm *f);
int IsEffectEnabledByMode(void);

int SpecialMoveState(Fsm *f, u32 flagA, u32 flagB, u32 next);
int SpecialMoveStateA(Fsm *f);
int SpecialMoveStateB(Fsm *f);

int WanderingState(Fsm *f);
int StandingReactionState(Fsm *f, u32 ground, u32 unused);
int StandingReactionStateA(Fsm *f);
int StandingReactionStateB(Fsm *f);
int StandingReactionStateC(Fsm *f);

int HitReactionEntryState(Fsm *f);
void SetDeadSlotsToHitState(SlotQueue *q);
void SetAllObjectsDeadHitState(void);
void EmptyDebugFunc(int a0, int a1, int a2, int a3, int a4);
void CallEmptyDebugFunc(u8 *obj, int a1);
void SetDebugObject(u8 *who, int a1);

void ResetActorRecordState(void *a);
int HandleAddEnergyMessage(const u8 *msg, void *holder);
int HandleSubEnergyMessage(const u8 *msg, void *holder);
int HandleQueryRecordMessage(const u8 *msg, void *holder);

int HandleCopyPositionMessage(const u8 *msg, void *holder);
void InitEffectTable(void);
int HandleHitActorMessage(const u8 *msg, void *holder);

void ClearPlayerStartPoint(void);

int HandleSetEnergyMessage(const u8 *msg, void *holder);
int HandleRecordConditionMessage(const u8 *msg, void *holder);
void PlaceShapePoints(const s32 *pos, u8 *obj, u8 *rec);

int HitByPlayerAttackState(Fsm *f);

/* One entry of the table of running effects (0x2C bytes, RunningEffects, at most 0x28 of them). */
typedef struct SpawnRec {
    u8 *who;                     /* 0x00: the object that spawned it */
    u32 *model;                  /* 0x04 */
    u32 w08;
    u32 wC;
    u32 w10;
    u32 w14;
    u16 sub[3];                  /* 0x18 */
    u16 pad1E;
    u32 w20;                     /* 0x20: extra angles (offset 0xAE) of the effect */
    u16 h24;
    u16 h26;
    u32 fn;                      /* 0x28: state function of the effect */
} SpawnRec;
struct SpawnRec *StartEffect(u8 *who, int kind);
/* source/core/models.c neighbours: model records, spawn helpers (text_8003B1C0.c) */
void LoadMcdModels(u32 mode);
void ReleaseSceneModels(u32 mode);
void *GetModelData(u32 id);
u16 ModifyModelFlags(u32 id, u32 clear, u32 set);
struct SpawnRec *StartModelEffect(u8 *who, u32 kind, u32 arg);
void SetEffectOffset(struct SpawnRec *rec, u8 *obj);
void StartRotatingPartEffect(u8 *who, u8 *obj, u32 kind, u32 unused, u32 arg5);
struct SpawnRec *StartModelEffectThunk(u32 unused, u8 *who, u32 kind, u32 arg);
void DrawModelAtScreenPos(int x, int y, u32 id, void *matrix, u8 *buf, int flag);
void StartShapeEffect(u8 *who, u32 arg);
void SpawnMovingShapeEffect(struct MocapObj *mo, s32 *pos, u32 kind, u32 a3, u32 a4, u32 a5);
void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);
void RotateModelRect(const u8 *a, const u8 *obj, s16 *out16, s32 *out32);
void MarkModelCells(int model, u8 *cell, u8 *obj, int a);
void PackModelHalfwords(struct ModelEntry *entry, u8 *obj);
void SetupModelPlacement(int model, u8 *obj);


void DrawEffectModel(RenderReq *req, struct SpawnRec *rec);
void DrawEffectModelNoOffset(RenderReq *req, struct SpawnRec *rec);

void DrawMovingShapeEffect(RenderReq *req, struct SpawnRec *rec);

void DrawRotatingPartEffect(RenderReq *req, struct SpawnRec *rec);
void DrawShapePolygons(RenderReq *req, struct SpawnRec *rec);

void DrawEffects(void);

int PlayerRollState(Fsm *f);

int HandleRollActorMessage(const u8 *msg, void *holder);

FileSlot *CreateActorFromRecord(u32 queue, u8 *host, u32 index);

int BigEnemyState(Fsm *f);

int SwingingObjectState(Fsm *f);

struct MapRect;
u16 DrawMapMarkers(struct MapRect *r, int px, int pz);
u16 DrawOverviewMap(int x, int z, struct MapRect *r, u32 *cells);

#endif
