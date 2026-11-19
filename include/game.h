#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "pad_types.h"
#include "vars.h"

/* Declarations for code and data that still live in the original assembly.
 * Names come from symbol_addrs.txt; D_<addr> names are data we do not understand yet. */

/* source/core/strings.c */
extern char StringsSourceName[];       /* "source/core/strings.c" */
extern u16 CurrentMessageId;
extern u16 MessageGenSerial;
extern u32 TextStringTable;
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
u32 DebugPutChar(u32 col, u32 ch);
void SetDefaultSlotBlockSizeRounded(u32 size);
/* PsyQ POLY_GT4: gouraud textured quad (0x34 bytes): four vertices of colour, position and texture corner. */
typedef struct GtVert {
    u8 r, g, b, pad;             /* colour (vertex 0: pad = GPU code) */
    s16 x, y;
    u8 u, v;
    u16 extra;                   /* vertex 0: clut, vertex 1: texture page */
} GtVert;
typedef struct PolyGT4 {
    u8 tagPad[3];
    u8 len;
    GtVert v[4];
} PolyGT4;
/* PsyQ POLY_SPRT-like sprite (0x14 bytes): position, texture corner, clut and size. */
typedef struct PolySprt {
    u8 tagPad[3];
    u8 len;
    u8 r, g, b, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 w, h;
} PolySprt;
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
void __main(void);
extern u8 SavedSelection;
void DrawDebugMenuPage(int a);       /* overlay function, TODO: name */
u32 OpenEvent(u32 desc, int spec, int mode, void *func);
int EnableEvent(u32 ev);
int DisableEvent(u32 ev);

/* source/core/strings.c: message state, small data */
extern u16 MessageFramesLeft;           /* frames left to show the current message (0 = none) */
extern u32 CurrentMessageString;           /* the message string (a 32-bit address) */
extern u16 MessageSerial;           /* value of NextMessageSerial() taken by LoadMessageStrings */
extern s16 ActiveMessageId;           /* id of the current message, -1 = none */
/* Outside gp range: array form. */
extern u8 MessageShowCounts[];          /* 8 counters (how often message 0..7 may still be shown, 0xFF = always) */
extern u32 MessageStringTable[];         /* message strings by id (addresses); also the buffer LoadMessageStrings loads */
extern u32 SystemMessageStrings[];         /* [0]: the string of message 0xFF */
void ShowMessageFor(int id, int count);
void ClearMessage(int id);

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

int printf(const char *fmt, ...);
int DrawSync(int mode);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void FlushCache(void);

/* source/core/mcdfile.c, source/core/fileiocd.c */

extern char McdBufferAllocFailFormat[];        /* format printed when a memory card buffer cannot be allocated */
extern char McdFileSourceName[];        /* "source/core/mcdfile.c" */
extern char AssertFormat4[];        /* "%s" nl "%s, %ld" nl nl */
extern char StringLineFormat[];        /* "%s" + newline (own copy of mcdfile.c) */
extern u16 AssetDebugFlags;           /* debug flags, bit 1 = print memory statistics */
extern const char *LoadMessageFormat;   /* format of the load message (gp) */
extern char AssetLoadedFormat[];        /* "%s ... " debug print of a loaded asset */
extern u16 CardNameCharTable[];         /* character value table of the memory card file names */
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

/* Entry of the state stack of a state machine slot. */
typedef struct StateStack {
    u16 value;
    u16 pad;
} StateStack;

/* A slot of the slot pools (src/reimpl/core/slots.c). The same 0x3C bytes are used in two ways: as a file / task slot
 * (callback, size, request) and as the state machine of an actor, an Fsm (pending argument, stack of 9 states, current
 * state at 0x32, the object it runs on at 0x38). The overlapping parts are anonymous unions. */
typedef struct FileSlot {
    struct FileSlot *next;       /* 0x00: queue link */
    struct FileSlot *prev;       /* 0x04 */
    union {
        struct {                 /* file / task slot */
            int (*callback)(struct FileSlot *); /* 0x08: state function, see RunSlotState */
            u32 unkC[8];
            s32 size;            /* 0x2C: size of the data block behind the slot (0 = none) */
        };
        struct {                 /* state machine */
            u32 w08;             /* 0x08: pending argument */
            StateStack stack[9]; /* 0x0C */
        };
    };
    u16 sp;                      /* 0x30: stack pointer of the state machine */
    u16 state;                   /* 0x32 */
    u16 pool;                    /* 0x34: 0x10 | pool index when the slot belongs to a pool (AllocFileSlot) */
    u16 flags;                   /* 0x36: low byte kept, high byte = priority class */
    union {
        u8 *obj;                 /* the object a state machine runs on */
        FileRequest *request;
    };
} FileSlot;
typedef FileSlot Fsm;

typedef void (*FileCb)(void);
typedef int (*FileReqFn)(struct FileSlot *slot);        /* FileRequest.arg1c: called by ModelLoadTask */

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

/* source/core/sfx.c */
extern char SfxSourceName[];        /* "source/core/sfx.c" */
extern s32 SfxHandles[];        /* SPU sound handles by sound number, -1 = not loaded; [2] holds the SPU memory */
extern u16 SfxFlags[];          /* [0]: bit 0 = sound loading enabled (array form: lies outside gp range, must not go to sdata) */
extern IffChunkDef SoundBankChunkHandlers[]; /* chunk handlers of a sound bank (SfxChunkHandler is one of them) */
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
s32 SquareRoot0(s32 v);
extern u32 VoiceTickCounter[];         /* ticks that passed since the last UpdateVoices */
void SetGeomOffset(s32 x, s32 y);
int CdInit(void);
void CdSetDebug(int level);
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
/* source/core/main.c */
extern char MainSourceName[];        /* "source/core/main.c" */
extern s32 GameState;           /* state of the main loop (0..17, 1 = leave the loop) */
extern u32 GameFlags;           /* global game flags (bit 0x80 / 0x8 / 0x2000 are touched by the main loop) */
extern u16 CardStatusScreenDone;
extern u8 OverlayLoadArea[];          /* start of the overlay load area, handed to the overlay init calls */
extern u8 StandardMovieDesc[];
extern u8 MovieDescState7A[];
extern u8 MovieDescState7B[];
extern u8 MovieDescState8[];
/* The next four lie outside gp range: array form keeps the compiler from putting them in sdata; use [0]. */
extern u8 AreaVariant[];
extern u8 EffectModeBits[];
extern u32 GameSlotQueue[];

/* One event record (14 bytes, 200 in EventRecords). flags: bits 3..5 = mode, bits 9..11 = kind, 0x1000 = fired, 0x2000 = armed,
 * 0x8000 = disabled. */
typedef struct EventRecord {
    u16 flags;                   /* 0x00 */
    u8 b02;                      /* 0x02: sub type / selector */
    u8 b03;                      /* 0x03: selector (matched by the search functions) */
    u8 b04;                      /* 0x04: Batcomputer: low byte of the title text number */
    u8 group;                    /* 0x05: index into EventGroups, 0xFF = none */
    u8 b06, b07, b08, b09;       /* 0x06: Batcomputer: model / picture / sound numbers of the views */
    u8 b0A;                      /* 0x0A */
    u8 b0B;                      /* 0x0B: bit 7 set when fired */
    u8 b0C;                      /* 0x0C: 0xFF = no condition */
    u8 b0D;                      /* 0x0D: Batcomputer: high bits of the text numbers */
} EventRecord;
typedef char EventRecord_size_check[sizeof(EventRecord) == 14 ? 1 : -1];
/* A group of up to four events (12 bytes, 50 in EventGroups). The low byte of an entry is the event id (0xFF = empty). */
typedef struct EventGroup {
    u16 first;
    u16 ent[4];                  /* 0x02 */
    u16 flags;                   /* 0x0A: bits 0..2 = number of matches needed, 0x10 = skip, 0x20 = complete, 0x40 = done */
} EventGroup;

/* One command of a map script / event list (4 bytes): the command number and three operands. */
typedef struct ScriptCmd {
    u8 op;                       /* 0x00 */
    u8 a, b, c;                  /* 0x01: operands */
} ScriptCmd;
typedef char ScriptCmd_size_check[sizeof(ScriptCmd) == 4 ? 1 : -1];

/* An actor kind record as it is saved (0x40 bytes, see ActorDef; Load/SaveActorKindRecord). */
typedef struct ActorKindSave {
    u8 b1C, b1D, b1E, b1F, b20, b21;   /* 0x00: the colour bytes and their working copies */
    u8 b26;                      /* 0x06: energy */
    u8 b27;                      /* 0x07: kind */
    u8 b22, b23;                 /* 0x08: spare lives / shield charges */
    u16 boostTimer;                     /* 0x0A */
    u32 flagsA, flagsB, activeMask;           /* 0x0C: flag words */
    u8 cnt38[0x16];              /* 0x18: counters of the status effects */
    u8 cnt4E[0x10];              /* 0x2E: counters of the second set */
    u8 pad3E[2];
} ActorKindSave;
typedef char ActorKindSave_size_check[sizeof(ActorKindSave) == 0x40 ? 1 : -1];

/* A game save slot (0x12E0 bytes): slot of the memory card buffer, and the same layout that the loader hands to the
 * overlay-2 load / store routines. Only the fields known so far are named (see docs/raw_offsets_structs.md). */
typedef struct SaveSlot {
    u16 used;                    /* 0x00: non-zero when the slot holds a game */
    u8 pad02[2];
    ActorKindSave actorDefs[3];  /* 0x04: kind records 0 / 2 / 1 */
    u8 evRecords[0xBB4 - 0x0C4]; /* 0x0C4: event records (0xAF0 bytes) */
    u8 evGroups[0x258];          /* 0xBB4: event groups */
    u16 evCount0;                /* 0xE0C */
    u16 evCount1;                /* 0xE0E */
    u16 evCount2;                /* 0xE10 */
    u8 pad0E12[2];
    u8 evOrder[4];               /* 0xE14 */
    union {
        u8 vars[0x100];          /* 0xE18: the Var table (GlobalByteTable) */
        struct {
            u8 pad0E18[0x23];    /* the clock lies inside the Var table */
            u8 playDay;          /* 0xE3B: shown as day + 1 */
            u8 playHour;         /* 0xE3C: shown as (hour + 19) % 24 */
            u8 playMin;          /* 0xE3D */
            u8 playSec;          /* 0xE3E */
        };
    };
    u8 markedBits[0x20];         /* 0xF18: MarkedBitSet */
    u8 levelVisits[0x21];        /* 0xF38: LevelVisitCounts */
    u8 pad0F59;
    u8 levelStateBits[0x42];     /* 0xF5A: LevelStateBits */
    u8 levelProgress[0xA5];      /* 0xF9C: LevelProgressBytes */
    u8 pad1041[0x11AC - 0x1041];
    u8 missionLevels[0x60];      /* 0x11AC: MissionLevelTableRound0 */
    u8 pad120C[0x12AC - 0x120C];
    u32 stateFlags;              /* 0x12AC: GameStateFlags */
    u32 levelRecordIndex;        /* 0x12B0: index of CurrentLevelRecord in the mission level table */
    u32 nostalgiaScore;          /* 0x12B4: NostalgiaHighScore */
    u8 startPos[0xC];            /* 0x12B8: StartPosX.. (12 bytes) */
    u16 d1BA8;                   /* 0x12C4: RememberedBatcompId */
    u8 pad12C6[2];
    s32 startX, startY, startZ;  /* 0x12C8: saved start position (SavedStartPositionX..Z) */
    u16 startYaw;                /* 0x12D4: SavedStartYaw */
    u8 pad12D6[2];
    u16 optSfx;                  /* 0x12D8 */
    u16 optMusic;                /* 0x12DA */
    u16 opt12DC;                 /* 0x12DC */
    s8 opt12DE;                  /* 0x12DE */
    u8 opt12DF;                  /* 0x12DF */
} SaveSlot;

/* Object that CurrentScene points to: only the fields used by the main loop are known. */
typedef struct MainScene {
    u8 pad0[0x32];
    u16 progress;                /* the loading wait loop runs while this is below 5 */
    u8 pad34[4];
    u32 field38;
} MainScene;
extern MainScene *CurrentScene[];   /* [0]: current scene object (outside gp range, see above) */

int VSync(int mode);
void SetActorKind(u32 a, int b);
void LoadActorKindRecords(void *a);
void LoadGameProgress(void *a);
void LoadStartPositionFromSave(SaveSlot *a);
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
extern u16 LoadScreenFileLow[];
extern u16 LoadScreenFileHigh[];
extern u32 GameStateFlags[];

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
extern char MoviePathFormat[];         /* movie path format */
extern Rect SecondDrawBuffer[];        /* second draw buffer */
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
    u32 primStart;
    u32 primCursor;
    u32 primEnd;
    u32 flags;                   /* 0x14: 4 = has a table, 2 = has a primitive area */
} OtBuf;

/* One of the two display buffers (0xB8 bytes each, at DisplayBuffers). */
typedef struct DrawBuf {
    u8 disp[0x14];               /* DISPENV */
    union {
        struct { s16 clipX, clipY, clipW, clipH; };
        Rect clip;
    };                           /* DRAWENV.clip, the DRAWENV (0x5C bytes) starts here */
    u8 drawPad[0x2A - 0x1C];
    u8 dtd, dfe, isbg, r0, g0, b0;
    u8 drawRest[0x70 - 0x30];
    Rect view;                   /* DrawBufferRects for buffer 0 */
    Rect area;                   /* at 0x800720F0 for buffer 0 */
    u8 pad80[0x94 - 0x80];
    u32 slots[8];                /* [4] = primitive buffer (OtBuf), [7] = second OtBuf, all zeroed at init */
    struct DrawBuf *next;        /* the other buffer */
} DrawBuf;
extern DrawBuf DisplayBuffers[2];
extern DrawBuf *DisplayedBuffer;      /* buffer on screen */
extern DrawBuf *DrawingBuffer;      /* buffer drawn into */
extern u32 CurrentOrderingTable, OtBufferSlot, PrimitiveBufferCursor, PrimitiveBufferEnd, PrimitiveCount, MaxPrimitiveCount;

void ClearOTagR(u32 *ot, int length);
void DrawOTag(u32 *ot);
void ResetRCnt(u32 arg);
extern u16 LastFramePrimCount;           /* primitive count of the last frame */
void DrawMessageBox(int flag);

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
    s16 cell;                     /* 0x28: map cell index */
    u8 pad2A[0x22];
    u32 paused;                     /* non-zero while the level has the game paused or running a cutscene (music stays) */
    u8 pad50[8];
    u32 flags;                     /* bit 1 = the gradient background effect is allowed */
} LevelInfo;

s16 GetCameraYawSpeed(void);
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
/* Texture rectangle of a sprite (16 bytes): the four corners u/v, the clut and the texture page. */
typedef struct TexRect {
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u8 u2, v2;
    u16 tpage2;                  /* 0x0A: texture page variant (used by flag 8 particles / second blend mode) */
    u8 u3, v3;
    u16 tpage3;                  /* 0x0E: texture page variant */
} TexRect;
typedef char TexRect_size_check[sizeof(TexRect) == 0x10 ? 1 : -1];
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);
void InitCARD(int val);
void StartCARD(void);
void _bu_init(void);
struct Actor;
struct MocapObj;
void DrawObjectShadow(struct Actor *who, struct MocapObj *shape);

/* source/core/models.c */
extern char ModelsSourceName[];        /* "source/core/models.c" */
extern IList ModelList[];       /* model list; [0].slots maps a model number to an index into ModelEntryTable (outside gp range, use [0]) */
extern struct ModelEntry **ModelEntryTable[];   /* entries by index, [0] */
extern struct ModelEntry *ModelEntryPool;      /* pool of preallocated entries (0x28 bytes each), NULL = allocate */
extern u16 ModelGeneration;           /* generation counter written to new entries */
extern u8 LevelIffHandlers2[], LevelIffHandlers[];      /* IFF handler tables */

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
    u16 f12;          /* 0x12 */
} ModelHeader;

/* A face of a model record (ModelEntry.data list, 12 bytes): four vertex indices, a phase and flags. */
typedef struct ModelFace {
    u16 idx[4];                  /* 0x00 */
    u16 uv;                     /* 0x08 */
    u8 listFlags;                      /* 0x0A: bit 7 = last face of the list */
    u8 shapeFlags;                      /* 0x0B: bit 0 = triangle */
} ModelFace;

/* source/core/textures.c */
extern char TexturesSourceName[];        /* "source/core/textures.c" */
extern char BadTextureLetterMsg[], BadTextureLetterMsg2[];   /* messages of the bad texture letter assert */

/* A VRAM texture entry (0x24 bytes, the entries of a TexSlot and the picture / palette parts of a MapCtx).
 * The VRAM rectangle (x, y, w, h) comes first, so the entry can be handed to the Rect functions through `rect`. */
typedef struct VramEntry {
    union {
        Rect rect;               /* 0x00: rectangle in VRAM (pixels as the GPU sees them) */
        struct { s16 x, y, w, h; };
    };
    s16 cellX, cellY;            /* 0x08: position as given to the cell map */
    u16 pixW, pixH;              /* 0x0C: size of the picture in pixels */
    s16 pageX, pageY;            /* 0x10: position inside the texture page (x % 64, y % 256) */
    u16 tpage[4];                /* 0x14: texture page words for the four blend modes */
    u16 clut;                    /* 0x1C */
    u16 slot;                    /* 0x1E: index in the slot table TextureSlotTable */
    u32 state;                   /* 0x20: 0..3 allocated in VRAM, 4/5 slot only, 6 = empty */
} VramEntry;
typedef char VramEntry_size_check[sizeof(VramEntry) == 0x24 ? 1 : -1];

/* One texture set (0x4E0 bytes, ten of them at TextureSets). */
typedef struct TexSlot {
    void *data;                  /* 0x000: loaded texture data, NULL = empty */
    void *data2;                 /* 0x004: copy of data */
    VramEntry entriesA[7];       /* 0x008: the pictures */
    VramEntry entriesB[14];      /* 0x104: the palettes */
    VramEntry *curA;             /* 0x2FC: next free entry of entriesA */
    VramEntry *curB;             /* 0x300: next free entry of entriesB */
    u16 clut[14][16];            /* 0x304: CLUT ids, 16 per palette */
    u16 mode;                    /* 0x4C4: 4 or 8 bit */
    u16 count;                   /* 0x4C6 */
    u16 limit;                   /* 0x4C8 */
    s16 tex[10];                 /* 0x4CA: offset (in 16 byte units) of texture n in data, -1 = none */
    u16 pad4DE;
} TexSlot;
extern TexSlot TextureSets[];     /* outside gp range */

int tolower(int c);

/* Texture loading (continued) */
typedef struct TexRecord {       /* 16 bytes: one texture to place, a list ends with type == 0 */
    u32 x;
    u32 y;
    u32 type;                    /* 4 or 8 bit */
    u32 kind;
} TexRecord;
extern char TpgFormat[];        /* "TPG%d" */
extern char DefaultTexturePageName[];        /* 4 chars + a 5th byte at DefaultTexturePageNameLast: default texture page name */
extern u8 DefaultTexturePageNameLast;
extern u16 TextureListKinds[];         /* kinds of texture lists handled by TextureHandler */
extern u16 TextureRecords16[];         /* 16 entries of 4 u16 (x, y, type, kind) */
extern u32 TextureFileId[];         /* file id of the texture file (outside gp range, use [0]) */
extern u16 TexturesPlacedKind1[], TexturesPlacedKind4[], TexturesPlacedKind3[], TexturesPlacedKind9[];   /* number of textures per kind */
extern u8 TextureHandlerTable[];          /* IFF handler table of a texture file */

extern char TextureOverflowFormat[];        /* texture overflow message: name, count, used, limit */

u16 GetClut(int x, int y);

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
    u32 cellWords;
    u8 *models;                  /* 0x234: table of 12 byte model records */
    u8 pad238[4];
    u32 vertices;
    u32 heights;
    u8 pad244[0x660 - 0x244];
    u32 anims;
    u8 pad664[4];
    u32 colQuads;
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
    u32 cellWords;
    RayObj *obj;                 /* 0x18: object of the cell, valid when `present` */
    s16 xLo, xHi, zLo, zHi;      /* 0x1C: visible part of the cell in 1/32ths (0..0x1F) */
    u16 present;                 /* 0x24: the map has an object for this cell */
    u16 visible;                 /* 0x26: a corner of the view lies in this cell */
} RayCell;
extern RayCell MapCells[];     /* [9] */

/* Argument block of RenderPolyCommands (only the words set by the ray cone are known). */
typedef struct RenderReq {
    u32 params[6];               /* 0x00: from RayObj.params */
    u32 unused18;
    u8 *data;                    /* 0x1C: RayObj.data */
    u32 anims;                    /* 0x20 */
    u32 colQuads;                    /* 0x24 */
    u32 vxy;                    /* 0x28 */
    u32 vz;                    /* 0x2C */
    u8 *model;                   /* 0x30: the model record to draw */
    u32 v34;                     /* 0x34: copy of PrimitiveBufferCursor */
    u32 v38;                     /* 0x38: PrimitiveBufferEnd - 0xA00 */
    s16 s3C;
    s16 s3E;                     /* copy of PrimitiveCount */
    union { u32 f40; s16 s40; };
    s16 s44;                     /* 0 or 0x40 */
    s16 pad46;
    u32 mode;                     /* 0xFFFF0480 */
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
extern u8 DefaultCameraMatrix[], CameraTranslation[], CameraScaleVector[];     /* MATRIX, VECTOR (translation result), scale VECTOR */
/* Frame profiler: one (last, total) pair of root counter 2 samples per section. */
typedef struct ProfTimer {
    u32 last;                    /* start time, then the elapsed time of the last run */
    u32 total;                   /* sum of the elapsed times */
} ProfTimer;

typedef enum ProfSection {
    PROF_LOAD = 0, PROF_MAP_VIEW, PROF_EFFECTS_DRAW, PROF_MAP_UPDATE, PROF_MAIN_LOOP, PROF_UPDATE, PROF_WORLD, PROF_LIGHTS, PROF_SCRIPTS, PROF_VISIBLE, PROF_OBJECTS, PROF_RENDER,
} ProfSection;

extern ProfTimer RootCounterSamples[];
extern u8 *CameraObjects[];         /* [0]: object with a u16 at 0x88 */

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
void MulMatrix2(void *m0, void *m1);
void ScaleMatrix(void *m, void *scale);
void SetRotMatrix(void *m);
void SetTransMatrix(void *m);
void TransMatrix(void *m, void *t);
void ApplyMatrixLV(void *m, Vec3 *in, void *out);
/* source/mocap/mocap.c */
extern char MocapSourceName[];        /* "source/mocap/mocap.c" */

typedef struct Matrix { s16 m[3][3]; s16 pad; s32 t[3]; } Matrix;     /* PsyQ MATRIX */

/* One key of an animation: the time (in frames) and three packed event bytes. */
typedef struct AnimKey {
    u8 time;
    u8 cmd[3];                   /* event bytes of the key (a letter 'C' marks the end of a combo step) */
} AnimKey;
typedef char AnimKey_size_check[sizeof(AnimKey) == 4 ? 1 : -1];

/* The key frame table of an animation (the body of an "N" chunk, MocapObj.anim). The tracks BuildBoneMatrices reads follow it. */
typedef struct AnimBody {
    u16 length;                  /* 0x00: number of frames */
    u16 numKeys;                 /* 0x02 */
    u16 stepLen;                 /* 0x04: step length of the animation (/ 20 * scale) */
    u8 pad06[2];
    AnimKey keys[1];             /* 0x08: numKeys keys */
} AnimBody;

/* A registered "N" chunk (NChunkTable): ground speed angles, the step values and the body at +8. */
typedef struct AnimChunk {
    s16 speedA, speedB;                /* 0x00: angles of the two ground speeds */
    u16 value;                     /* 0x04: GetNChunkValue */
    u8 pad06[2];
    AnimBody body;               /* 0x08 */
} AnimChunk;

/* One step of an animation list: animation number and speed (a list ends with id 0xFFFF). */
typedef struct AnimStep {
    u16 id;
    u16 speed;
} AnimStep;

struct MocapHeader;

/* A character that is drawn with motion capture data (0x11CC bytes, six of them at ActorTable); only the fields used here are known. */
typedef struct MocapObj {
    u16 flags;          /* 0x00 */
    u16 animId;          /* 0x02 */
    u16 speedScale;          /* 0x04 */
    u16 speed;          /* 0x06 */
    u16 listPos;          /* 0x08 */
    u8 scaleIdx;                 /* 0x00A: index into the table of scale vectors ScaleVectors */
    u8 pad0B[1];
    u32 lastX;          /* 0x0C */
    u32 lastY;          /* 0x10 */
    const AnimStep *list;        /* 0x14: the running animation list */
    const struct MocapHeader *skeleton;   /* 0x018: from SkeletonTable by the first selector */
    u32 skin;                     /* 0x01C: from WeiTable by the second selector */
    s16 vxy[(0x5E8 - 0x20) / 2]; /* 0x20: model vertex x / y pairs (4 bytes per vertex) */
    s16 vz[(0x8CC - 0x5E8) / 2]; /* 0x5E8: vertex z values */
    const AnimBody *anim;        /* 0x8CC: the running animation, no drawing while NULL */
    Matrix pose[2][32];          /* 0x8D0: the two cached poses (bone matrices) */
    union {
        struct { u16 f10D0, f10D2; };   /* 0x10D0 */
        u16 held[2];             /* the key numbers the cached poses were built for */
    };
    u32 animPos;                   /* 0x10D4: 0xFFFF = not set up (fatal) */
    s32 stepX;        /* 0x10D8 */
    s32 stepRot;        /* 0x10DC */
    s32 stepZ;        /* 0x10E0 */
    u8 pad10E4[4];
    s32 accX;        /* 0x10E8 */
    s32 accRot;        /* 0x10EC */
    s32 accZ;        /* 0x10F0 */
    u8 pad10F4[4];
    Vec3 pt[12];                 /* 0x10F8: 16 byte points (1: aim, 2 / 3: hands?, 8: target) */
    u16 eventBits;        /* 0x11B8 */
    u16 lastKey;        /* 0x11BA */
    u8 queue[3];                 /* 0x11BC: queued event / command bytes */
    s8 heldIdx;         /* 0x11BF */
    s16 blendLeft;        /* 0x11C0 */
    s16 blendLen;        /* 0x11C2 */
    s16 eventDelay;        /* 0x11C4 */
    u8 pad11C6[2];
    s32 travelZ;        /* 0x11C8 */
} MocapObj;
typedef char MocapObj_size_check[sizeof(MocapObj) == 0x11CC ? 1 : -1];

extern u32 SkeletonTable[], WeiTable[];     /* values by selector byte */
extern s32 ScaleVectors[];         /* scale vectors, 3 words each */
extern u16 TimeCounterB, TimeCounterA;         /* time counters */

void PushMatrix(void);
void PopMatrix(void);
void ScaleMatrixL(Matrix *m, void *scale);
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

extern s16 FollowGlobalMotion;
extern u32 LastGlobalPosX, LastGlobalPosY;
/* source/core/RayCone.c (continued): walking rays over the tiles of the cells */
extern u16 MiddleCellColumn, MiddleCellRow;     /* column / row of the middle cell in the map */
/* text_80028E08: small math and state helpers */
extern u8 MocapComboState;
extern MocapObj ActorTable[];          /* six objects */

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
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);
void SetMusicVolume(u16 volume);
void StopXaStreamNow(void);
void PlayXaChannel(int n);
int SetupSong(int song, int mode, int flag, u8 vol);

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

/* Hooks the primitive into the ordering table entry `ot` (same as PsyQ addPrim). */
#define PRIM_LINK_AT(p, ot)      do {         u32 *ot_ = (u32 *)(ot);         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)

/* Copies the four corners' u/v + clut + tpage of a texture rectangle into a textured quad (the pad halfwords are 0). */
#define FT4_TEX(p, t)      do {         (p)->u0 = (t)->u0; (p)->v0 = (t)->v0; (p)->clut = (t)->clut;         (p)->u1 = (t)->u1; (p)->v1 = (t)->v1; (p)->tpage = (t)->tpage;         (p)->u2 = (t)->u2; (p)->v2 = (t)->v2; (p)->pad1E = 0;         (p)->u3 = (t)->u3; (p)->v3 = (t)->v3; (p)->pad26 = 0;     } while (0)

typedef void (*TextDrawFn)(int x, int y, const u8 *glyph, const u8 *colour);   /* GlyphDrawCallback: draws one glyph */
typedef void (*MenuInputFn)(void *item, void *menu);

/* ---- menus (core/menus.c): a Menu holds MenuItems of 0x1C bytes, each with a table of input handlers ---- */
struct Menu;

struct MenuItem;

typedef void (*MenuFn)(struct Menu *menu);

typedef void (*MenuItemFn)(struct MenuItem *item, struct Menu *menu);

typedef void (*MenuItemDrawFn)(s16 *x, s16 *y, struct MenuItem *item, struct Menu *menu);

/* One entry of the input table of a menu item (8 bytes, the table ends with a NULL handler). */
typedef struct MenuInput {
    u16 code;                    /* 0x00: kind in the high byte (0 always, 1 pressed, 3 / 4 held ..), pad button index in the low 5 bits */
    u16 pad02;
    MenuInputFn fn;              /* 0x04: handler (item, menu) */
} MenuInput;

typedef struct MenuItem {
    u16 flags;                   /* 0x00: 1 = enabled, 4 = selected (only while drawing) */
    u16 text2, text, unused06;           /* 0x02: item values (the Batcomputer buttons keep text numbers here) */
    MenuInput *input;            /* 0x08: input table */
    MenuItemFn onEnter;          /* 0x0C */
    MenuItemDrawFn onDraw;       /* 0x10 */
    s16 arg;                     /* 0x14: argument of the item (the record number in the Batcomputer lists) */
    u8 pad16[6];
} MenuItem;

typedef struct Menu {
    u16 flags;                   /* 0x00: bit 0 = list wraps the other way, bit 5 = the cursor wraps around */
    u8 pad02[2];
    MenuItem *items;             /* 0x04 */
    u16 count;                   /* 0x08 */
    u16 cursor;                  /* 0x0A: selected item in the high byte */
    MenuFn onUpdate;             /* 0x0C */
    MenuFn onSelect;             /* 0x10 */
    s16 cursorPos;                     /* 0x14: cursor position (counts the frames in CurrentMenu) */
    s16 min;                     /* 0x16 */
    s16 max;                     /* 0x18 */
    u16 defX;                    /* 0x1A */
    u16 defY;                    /* 0x1C */
    u16 fired;                   /* 0x1E: number of handlers that fired in the last RunMenuInput */
    s16 pageMode;                     /* 0x20: page mode of the Batcomputer viewer screens */
    u16 action;                     /* 0x22 */
} Menu;

void RunCurrentMenuInput(void);
void InsertSlotAtFront(void *list, void *node);
extern void *EffectSlotList[];       /* [0]: list the file slots are appended to */
typedef int (*SoundCtlFn)(int a);
extern SoundCtlFn SoundControlFunctions[4];
extern void (*IdleHook)(void);
extern char InControllerPort1Text[];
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

/* Destination of a palette block in video memory: the palette entries of a MapCtx are VRAM entries
 * (cellX / cellY give the place, `clut` is only meaningful for record 0, MBXChunkHandler reads it as ctx->f44). */
typedef VramEntry MapClutDst;

/* Map loading context, six of them at MapContexts (0x1248 bytes each). */
typedef struct MapCtx {
    u16 priority;                     /* 0x00: priority, PickFreeMapContext picks the highest */
    u8 pad02[2];
    VramEntry pic;               /* 0x04: the picture of the context (pic.tpage[0] is the value MBX/MCL entries get as `b`) */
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

/* Header of a map block (MapUnit.base); only the fields used so far. The counts belong to the tables that
 * ParseMapHeader copies into the MapObj: 0x5A -> MapObj.pickups (20 byte entries), 0x5C -> MapObj.actors (28 byte
 * records), 0x60 -> MapObj.plats (20 byte entries). */
typedef struct MapHeader {
    u32 dataOffset;              /* 0x00: the tables below are relative to header + dataOffset */
    u32 offVertices;             /* 0x04: -> MapObj.vertices (relative to the block base) */
    u32 offHeights;              /* 0x08: -> MapObj.heights */
    u32 offModels;               /* 0x0C: -> MapObj.models */
    u32 offTable;                /* 0x10: -> MapObj.table */
    u32 offCellWords;            /* 0x14: -> MapObj.cellWords */
    u32 offNodes;                /* 0x18: -> MapObj.nodes */
    u32 chunkSize;                     /* 0x1C */
    u32 offViews;                /* 0x20: -> MapObj.views */
    u32 offEnemies;              /* 0x24: the next offsets are relative to the copied data part (MapObj.buffer) */
    u32 offPickups;              /* 0x28: pickup table */
    u32 offActors;               /* 0x2C: actor record table */
    u32 offPlats;                /* 0x30 */
    u32 offTriggers;             /* 0x34 */
    u32 offRecs;                 /* 0x38: the chain of counted record lists (MapObj.recs) */
    u32 offLights;               /* 0x3C */
    u32 off660;                  /* 0x40 */
    u32 off668;                  /* 0x44 */
    u32 dataSize;                /* 0x48: size of the data part that is copied to MapObj.buffer */
    u8 pad4C[4];
    u16 width;                     /* 0x50: -> MapObj.width */
    u16 height;                     /* 0x52: -> MapObj.height */
    u16 nodeCount;               /* 0x54 */
    u16 lightCount;              /* 0x56 */
    u16 enemyCount;                     /* 0x58: -> MapObj.enemyCount */
    u16 numPickups;              /* 0x5A */
    u16 numActors;               /* 0x5C */
    u16 unused5E;                     /* 0x5E */
    u16 numPlats;                /* 0x60 */
    u16 animCount;                     /* 0x62: -> MapObj.f220 */
    u16 classCount;                     /* 0x64: -> MapObj.f214 */
    u16 recCount;                /* 0x66: -> MapObj.listCount (number of lists in MapObj.recs) */
    u16 colQuadCount;                     /* 0x68: -> MapObj.f222 */
    u8 pad6A[2];
    struct { u16 key, size; } ctx[6];   /* 0x6C: key of each context (0xFFFF = none) and the size of its part (PackModelHalfwords) */
} MapHeader;

/* One loaded map block ("unit", 0x4C bytes, five of them at MapUnits). RayObj.params of an object points to
 * the unit the object shows. */
typedef struct MapUnit {
    u8 *data;                    /* 0x00: buffer the block was loaded into (AllocMemory'ed), NULL = none */
    const u8 *base;              /* 0x04: header of the block, set by the chunk handlers; keys of the six contexts
                                  *       are halfwords at base + 0x6C + 4 * n (0xFFFF = none) */
    s16 id;                      /* 0x08: tile id the block holds, 0 = none */
    u16 priority;                     /* 0x0A: 0x800 when free, else a priority */
    u8 users;                    /* 0x0C: number of objects that show it */
    u8 pad0D[3];
    MapCtx *ctx[6];              /* 0x10: contexts of the block, NULL = none */
    MapCtx *ctx2[6];             /* 0x28: second table (handed to the renderer with the object's params) */
    u8 objs[8];                  /* 0x40: indices of the objects that use it, 0xF = free entry */
    u8 flags;                    /* 0x48: 1 = free, 2 = loading, 4 = in use */
    u8 pad49[3];
} MapUnit;
extern MapUnit MapUnits[];     /* [5] */

/* Head, tail and walker cursor of a list of slots (FileSlot.next links). */
typedef struct SlotList {
    FileSlot *head;              /* 0x00 */
    FileSlot *last;              /* 0x04 */
    FileSlot *cur;               /* 0x08: cursor of the walkers (rewound to the previous node when its node is removed) */
    s32 count;                   /* 0x0C: number of slots */
} SlotList;
/* A world object of the map (the RayObj of RayCone, 0x6A8 bytes, eight of them at WorldObjects); only the fields
 * this file uses. Index it through MAP_OBJ so the stride does not depend on the RayObj declaration. */
typedef struct MapObj {
    s16 priority;                     /* 0x00: 0x800 when idle, else 0 or 2 */
    s16 cell;                     /* 0x02: index of the map cell it stands on (0xFFF = none) */
    u16 free;                     /* 0x04 */
    u16 loading;                     /* 0x06: 1 = being set up */
    s16 visible;
    u8 pad0A[2];
    u8 lightCol[(0x20C - 0x0C) / 4][4];   /* 0x0C: current colour (rgb + pad) of every light record */
    u32 colourEntry;                    /* 0x20C: -> MapColourTable colour table entry */
    u16 nodeCount;               /* 0x210: number of path nodes (MapObj.nodes) */
    u16 enemyCount;         /* 0x212 */
    u16 classCount, listCount;              /* 0x214: f216 = number of lists in recs */
    u16 width;                    /* 0x218: row length of the table */
    u16 height;                    /* 0x21A */
    u16 width256, height256;              /* 0x21C: f218 << 8, f21A << 8 */
    u16 animCount, colQuadCount;              /* 0x220 */
    u16 lightCount;              /* 0x224: number of light records */
    u8 pad226[2];
    MapUnit *unit;               /* 0x228 (RayObj.params) */
    struct TileRec *table;       /* 0x22C: 8 byte block records, f218 per row */
    u32 *cellWords;              /* 0x230: table of words indexed by cell position (bits 4.. = index of the cell's model records) */
    u8 *models;                  /* 0x234: table of 12 byte records */
    struct EnemyRec *enemies;    /* 0x238: 36 byte enemy spawn records (count: f212) */
    s16 *vertices;               /* 0x23C: (x, y) pairs */
    s16 *heights;                /* 0x240: z values */
    struct PathNode *nodes;      /* 0x244: block pointer (header word 0x18): 16 byte path nodes */
    struct PickupEnt *pickups;   /* 0x248: 20 byte pickup entries (count: MapHeader.numPickups) */
    struct FsmParams *actors;    /* 0x24C: 28 byte actor records (count: MapHeader.numActors) */
    struct PlatEnt *plats;       /* 0x250: 20 byte platform entries (count: MapHeader.numPlats) */
    struct MapTrigger *triggers; /* 0x254: 6 byte trigger entries, indexed by byte 7 of a map tile record */
    struct CameraViewTable *views;   /* 0x258: camera views of the map object */
    const u16 *recs[(0x660 - 0x25C) / 4];   /* 0x25C: counted record lists (u16 count, then 4 byte entries) */
    u8 *anims;                    /* 0x660 */
    struct MapLight *lights;     /* 0x664: 20 byte light records (count: lightCount) */
    u8 *colQuads;                    /* 0x668 */
    u8 *buffer;                  /* 0x66C: AllocMemory'ed work buffer */
    union {
        SlotList slots;          /* 0x670: the slots that run on this map object */
        u8 req670[0x10];         /* the same memory handed to RunSlotList */
    };
    u8 tableBytes[8];                  /* 0x680 */
    u8 kindOverride[0x20];       /* 0x688: replacement block kinds for the kinds 0x64..0x83 (MAP_KIND_BYTE: base 0x624 + kind) */
} MapObj;
#define MAP_OBJ(i) (((MapObj *)WorldObjects) + (i))
/* One trigger entry of a map object (6 bytes, MapObj.triggers). */
typedef struct MapTrigger {
    u16 flags;                   /* 0x00: event mask bits (0x2AA / 0x555), group 0x7000 */
    u8 script;                   /* 0x02: script started by the second record of a pair */
    u8 level;                    /* 0x03 */
    u8 repeat;                   /* 0x04: how many times it may still fire, 0xFF = forever */
    u8 script2;                  /* 0x05: script of the single record test */
} MapTrigger;
/* One light record of a map object / of GlobalLightRecords (20 bytes). */
typedef struct MapLight {
    u8 colA[4];                  /* 0x00: colour A (rgb + pad) */
    u8 colB[4];                  /* 0x04: colour B */
    s16 timer, repeats, phase, period;      /* 0x08: timers / counters of the mode */
    u8 mode;                     /* 0x10: bit 7 + mode number */
    u8 state;                    /* 0x11: 1 = colour A shown */
    u16 power;                   /* 0x12: on at 0x80 or more */
} MapLight;
/* Model record walked by StartCellLightFlashes (0x18 bytes per step, the last one has bit 7 of byte 0x16). */
typedef struct CellModelRec {
    u16 v0;                      /* 0x00: first vertex */
    u8 pad02[2];
    u16 v1;                      /* 0x04: second vertex */
    u16 flags;                   /* 0x06: bit 15 = flashing */
    u16 hits;                    /* 0x08: hit counter of an edge record (CheckEdgeModelRecords) */
    u8 light;                    /* 0x0A: light flash slot / light index (bit 7 kept) */
    u8 kind;                     /* 0x0B: 0x38 / 0x3A = edge that counts hits, 0x30 / 0x32 = used */
    u8 pad0C[0x16 - 0x0C];
    u8 last;                     /* 0x16: bit 7 = last record of the cell */
    u8 pad17;
} CellModelRec;
/* The model records of the cell of the map object `o` at the world position (x, z) (the cell word holds the record index in bits 4..16, records are 12 byte units). */
#define MAP_CELL_MODELS(o, x, z) \
    ((CellModelRec *)((o)->models + (((o)->cellWords[(((z) >> 5) & 0x3E0) + (((x) >> 10) & 0x1F)] >> 4) & 0x1FFF) * 12))
/* 8 byte block record of the map (MapObj.table, Actor.tile). */
typedef struct TileRec {
    u8 b0, b1;
    u8 b2;                       /* 0x02: flags (1 = object on the block, 4 / 8 = floor / ceiling from the overlay) */
    u8 b3;                       /* 0x03: block kind (low 5 bits) and slope direction */
    u8 b4;                       /* 0x04: floor height / 32 */
    u8 b5;                       /* 0x05: ceiling height / 32, 0 = none */
    u8 b6;
    u8 trigger;                  /* 0x07: index into MapObj.triggers, 0 = none */
} TileRec;
typedef char TileRec_size_check[sizeof(TileRec) == 8 ? 1 : -1];

/* The header of the block a map object shows (MapObj -> unit -> base). */
#define MAP_HEADER(m) ((const MapHeader *)(m)->unit->base)

struct Particle;
/* Record of the table ProjectileKinds / ShotDamageRecords (40 bytes); only the fields used so far. */
typedef struct ProjKind {
    union {
        u16 f00;                 /* 0x00 (ShotDamageRecords: index) */
        u32 w00;                 /* ProjectileKinds: state function of the projectile */
    };
    u32 f04;          /* 0x04 */
    u32 (*fn)(struct Particle *); /* 0x08: particle function of the projectile's particle list */
    u16 flags;                   /* 0x0C: 0x20/0x40/0x100 = hit effects, bit 9 = no sound stop */
    u16 dmg;                     /* 0x0E: damage (players) */
    u16 id;                     /* 0x10: id / icon */
    u8 b12;                      /* 0x12 */
    u8 dmgEnemy;                 /* 0x13: damage against enemies */
    s16 velX;                     /* 0x14: velocity / speed values (SpawnProjectile) */
    s16 velY;                     /* 0x16 */
    s16 velZ;                     /* 0x18 */
    u8 pad1A[2];
    u16 areaRadius;                     /* 0x1C */
    u16 effect;                  /* 0x1E: hit effect emitter */
    u16 sound;                   /* 0x20: hit sound */
    u16 launchSound;                     /* 0x22: launch sound */
    u8 pad24[4];
} ProjKind;

struct Particle;
typedef struct ActorDef {
    u16 kind;                     /* 0x00: copied to Actor.kind */
    u16 pad02;
    u16 baseFlags;                     /* 0x04: flag bits OR-ed into Actor.baseFlags */
    u8 pad06[6];
    struct ScriptRec *script;    /* 0x0C: the combo script of the kind */
    const void *padScript;             /* 0x10: handed to InitPadPorts */
    const struct ComboRec *combos;   /* 0x14: the combo records of the kind (12 bytes each) */
    u8 pad18[4];
    u8 b1C, b1D, b1E;            /* 0x1C: three values (colour?) restored into 0x1F.. at set-up */
    u8 b1F, b20, b21;            /* 0x1F */
    u8 b22, b23;                 /* 0x22: kept over the player set-up */
    s16 boostTimer;                     /* 0x24 */
    u8 b26;                      /* 0x26: at most 100 */
    u8 b27;                      /* 0x27: kind of the character (0xE = ...) */
    u32 flagsA;                     /* 0x28: flag word (bit 0x80000 = GlobalByteTable[VAR_SCANNER_USES]) */
    u32 flagsB, activeMask, storedMask;           /* 0x2C: flag word of the kind (bit 0x100 ...), 0x30 / 0x34: pair moved by ApplyPlayerDamageOrHeal */
    u8 cnt38[0x16];              /* 0x38: counters of the status effects 0x00..0x15 (AddStatusEffect, flags f28) */
    u8 cnt4E[0x12];              /* 0x4E: counters of the second set (flags f2C) */
} ActorDef;
extern ActorDef ActorKindTable[] FAR_DATA;

/* The object of an effect / projectile state function (Fsm.obj of the functions in overlay2/actorfx.c, weaponfx.c ...).
 * Only the fields used so far. */
typedef struct FxObj {
    u32 x;          /* 0x00 */
    s32 y;          /* 0x04 */
    u32 z;          /* 0x08 */
    u8 pad0C[4];
    union { struct { u16 rotX, rotY, rotZ; }; s16 rot[3]; };   /* 0x10 */
    u8 pad16[2];
    union { struct { s16 velX; u16 velY; s16 velZ; }; s16 vel[3]; };   /* 0x18 */
    u8 pad1E[2];
    union { struct { u16 accX, accY, accZ; }; s16 acc[3]; };   u8 pad26[2];
    s16 cell;          /* 0x28 */
    s16 prevCell;          /* 0x2A */
    u32 map;          /* 0x2C */
    u32 tile;          /* 0x30 */
    u32 rec;          /* 0x34 */
    u32 model;          /* 0x38 */
    union { struct { u16 kind; s16 timer; }; u32 w3C; };   /* 0x3C */
    union { struct { u16 f40; u16 unused42; }; u32 w40; };   /* 0x40 */
    union {
        struct Actor *target;    /* 0x44: the actor it homes in on / belongs to */
        struct ProjKind *proj;   /* projectile objects: the kind record (ProjectileKinds entry) */
        u32 w44;                 /* other effect objects keep a table pointer here */
    };
    u32 particles;          /* 0x48 */
    union { u8 b4C[4]; u32 w4C; };   /* 0x4C: colour bytes / slot kind list */
    u16 spin;          /* 0x50 */
    u8 pad52[6];
    u32 flags;          /* 0x58 */
    u8 cool0;           /* 0x5C */
    u8 cool1;           /* 0x5D */
    u8 cool2;           /* 0x5E */
    u8 pad5F[5];
    u32 def;          /* 0x64 */
    u8 pad68[0x18];
} FxObj;

/* An object that moves on the map (the player, enemies, ...). Only the fields used so far. */
typedef struct Actor {
    s32 x, y, z;                 /* 0x00: position (bits 15.. = map cell, bits 9..14 = block inside it) */
    u8 pad0C[4];
    s16 rotX, rotY, rotZ;       /* 0x10: angles (0..0xFFF) */
    u16 pad16;
    s16 velX, velY, velZ;       /* 0x18: velocity, rotated by rot into the move */
    u16 pad1E;
    s16 pushX, pushY, pushZ;    /* 0x20: extra offset added to the rotated velocity (probably) */
    u16 pad26;
    s16 cell;                    /* 0x28: map cell index of `map`, -1 = none */
    u16 pad2A;
    MapObj *map;                 /* 0x2C: world object of the cell the actor stands in, NULL = none */
    TileRec *tile;               /* 0x30: record of the map block under the actor */
    s16 lookX, lookY, lookZ;       /* 0x34: camera look offsets (0x800 = centre), clamped by CameraClamp*; lookY is also read as the move request mode */
    s16 unused3A;
    s16 turnRate;                     /* 0x3C */
    u16 baseFlags;                /* 0x3E: flags (ActorDef.baseFlags OR-ed in at set-up) */
    u16 slotIdx;          /* 0x40 */
    union { u16 kind; u8 b42; };  /* 0x42: kind of the actor (ActorDef.kind) */
    u16 floor;          /* 0x44 */
    u16 sinceHit;                     /* 0x46 */
    u16 pushDelay;          /* 0x48 */
    u16 turnSpeed;          /* 0x4A */
    u32 attacker;                     /* 0x4C */
    u32 helper;                   /* 0x50: Fsm of the helper object (CreateHelperObject) */
    u16 stickX;                   /* 0x54: normalised stick input, -100..100 (probably) */
    u16 stickY;                   /* 0x56 */
    union {
        u32 stateFlags;            /* 0x58: state flag bits */
        struct { u16 stateFlagsLo, stateFlagsHi; };
    };
    u8 b5C, b5D, b5E, b5F;       /* 0x5C */
    u32 target;                   /* 0x60: Fsm of the target actor, 0 = none */
    struct ActorDef *def;        /* 0x64 */
    union {
        u16 *f68;                /* 0x68: halfword of flags, bit 4 is cleared at reset */
        struct MocapObj *mocap;  /* the actor's mocap block (the same pointer) */
    };
    u32 particle;          /* 0x6C */
    u16 knockX;          /* 0x70 */
    u16 knockY;          /* 0x72 */
    u16 knockZ;          /* 0x74 */
    u8 pad76[2];
    u32 lastX;          /* 0x78 */
    u32 lastY;          /* 0x7C */
    u32 lastZ;          /* 0x80 */
    u8 pad84[2];
    u16 f86;          /* 0x86 */
    u8 b88, b89;                 /* 0x88: cleared / 0xFF at reset */
    u8 hitTimer;           /* 0x8A */
    u8 b8B;                      /* 0x8B */
    s16 energy;                     /* 0x8C */
    s16 fallVel;                     /* 0x8E: 0x7530 at reset */
    s16 timer;                     /* 0x90 */
    s16 cooldown;                     /* 0x92 */
    s16 spareTimer;                     /* 0x94 */
    u8 pad96[2];
    Vec3 pt98[6];                /* 0x98: the weapon points of the last frame (player: copy of MocapObj.pt) */
} Actor;

typedef struct CapeNode { s16 x, y, z, w; } CapeNode;         /* one vertex of the cloth grid (8 bytes) */
typedef struct CapeQuad {
    u16 v[4];                    /* 0x00: vertex indices */
    u16 colour;                  /* 0x08 */
    u8 b0A;                      /* 0x0A */
    u8 b0B;                      /* 0x0B: 4 */
} CapeQuad;                      /* 12 bytes */
/* Vertex indices into the player model tables (the start of the table GetPlayerModelTables returns). */
typedef struct PlayerVertIdx {
    u16 w00, w02;                /* 0x00 / 0x02: used instead of 0x34 / 0x3E when the player flag bit 20 is set */
    u8 pad04[0x34 - 0x04];
    u16 w34, w36, w38, w3A, w3C, w3E;   /* 0x34 */
} PlayerVertIdx;
/* The cloth object: an 8 x 7 grid of nodes (row 0 = anchor row) hanging from the parent actor. */
typedef struct CapeObj {
    s32 x, y, z;                 /* 0x00 */
    u8 pad0C[4];
    u16 rotX, rotY, rotZ;           /* 0x10: angles */
    u8 pad16[2];
    s16 velX, velY, velZ;           /* 0x18: cleared at creation */
    u8 pad1E[2];
    s16 pushX, pushY, pushZ;           /* 0x20: cleared at creation */
    u8 pad26[2];
    s16 cell, prevCell;                /* 0x28: copied from the parent */
    MapObj *map;                 /* 0x2C */
    const u8 *tile;               /* 0x30 */
    Actor *parent;               /* 0x34 */
    CapeNode node[56];           /* 0x38 */
    CapeQuad quad[42];           /* 0x1F8 */
    u8 pad3F0[0x498 - 0x3F0];
    s16 weight[56];              /* 0x498: per node downward pull */
    s16 vxy[56 * 2];             /* 0x508: packed (x, y) of the nodes for the renderer (DrawShapePolygons) */
    s16 vz[56];                  /* 0x5E8: packed z */
    u16 attached;                /* 0x658: non-zero while the cape is simulated */
    u8 base;                     /* 0x65A: rest distance of the rows */
} CapeObj;

/* ---- ovl2_vehicle: the vehicle (Batmobile / bike) state block; only the fields used so far ---- */
typedef struct VehicleSub {          /* the block behind Vehicle.sub (dimensions of the vehicle?) */
    u16 unused00;                     /* 0x00 */
    u16 flags;                   /* 0x02: bit 8 cleared / bit 9 set by PlacePlayerForLevel */
    u8 pad04[8];
    u32 w0C;                     /* 0x0C */
    u8 pad10[0xC];
    s16 width;                     /* 0x1C */
    u16 pad1E;
    s16 length;                     /* 0x20 */
} VehicleSub;
typedef struct Vehicle {
    s32 x, y, z;                 /* 0x00: position */
    u8 pad0C[4];
    u16 rotX;          /* 0x10 */
    s16 rotY;                     /* 0x12 */
    u16 rotZ;          /* 0x14 */
    u8 pad16[2];
    u16 velX;          /* 0x18 */
    u16 velY;          /* 0x1A */
    u16 velZ;          /* 0x1C */
    u8 pad1E[2];
    s16 pushX;                     /* 0x20 */
    s16 pushY;                     /* 0x22: vertical speed */
    s16 pushZ;                     /* 0x24 */
    u8 pad26[0x28 - 0x26];
    s16 cell;                     /* 0x28: map cell index */
    u16 pad2A;
    void *map;                   /* 0x2C: world object of the cell */
    const TileRec *tile;          /* 0x30: map block record under the vehicle */
    VehicleSub *sub;                 /* 0x34 */
    s16 pitch;                     /* 0x38: pitch */
    u16 yaw;                     /* 0x3A */
    s16 roll;                     /* 0x3C: roll */
    s16 idleStep;                     /* 0x3E */
    u16 bumpX, bumpY, bumpZ;           /* 0x40 */
    s16 unused46;                     /* 0x46 */
    union {
        Vec3 pt[9];              /* 0x48: nine side points of the vehicle, 16 bytes each (ComputeVehicleSidePoints) */
        struct {
            u8 pad48[0x4C - 0x48];
            u32 f4C;             /* 0x4C */
            u8 pad50[0x54 - 0x50];
            union { struct { s16 stickX, stickY; }; s32 w54; };   /* 0x54 */
        };
    };
    u32 bumped;                     /* 0xD8: the other object last bumped into */
    s8 bDC;                      /* 0xDC: frame counter 0..5 */
    u8 bDD;                      /* 0xDD: kind (GetObjectVisibility, speed tables) */
    s16 bumpTimer;                     /* 0xDE */
    s32 sideLimit;                     /* 0xE0: lateral speed limit */
    u16 model;                     /* 0xE4 */
    s16 speedLimit;                     /* 0xE6 */
    s32 targetSpeed;                     /* 0xE8 */
    u16 unusedEC;          /* 0xEC */
    s16 fwdLimit;                     /* 0xEE */
    s16 backLimit;                     /* 0xF0 */
    s16 weight;                     /* 0xF2 */
    s16 maxSteer;                     /* 0xF4 */
    s16 hp;                     /* 0xF6: hit points? */
    s32 sideLimitA, sideLimitB;                /* 0xF8: the two values for fE0 */
    s16 frictionA, frictionB;              /* 0x100: friction factors */
    u8 b104;                     /* 0x104: state */
    u8 b105;                     /* 0x105 */
    s16 dirYaw;                    /* 0x106 */
    u8 b108;                     /* 0x108 */
    u8 b109, b10A;               /* 0x109 */
    u8 b10B;                     /* 0x10B: counter */
    s32 w10C, w110;              /* 0x10C: block coordinates of a target */
    u16 lastCell;                  /* 0x114: also read as a word (f114lo + f116) */
    u16 flags;                    /* 0x116: flag bits */
    u16 bodyYaw;                    /* 0x118 */
    s16 steer;                    /* 0x11A: steering */
    u16 moveYaw;                    /* 0x11C */
    s16 steer2;                    /* 0x11E */
    u16 timer;                    /* 0x120 */
    u16 idleFrames;                    /* 0x122 */
    s32 speed;                    /* 0x124: speed (ONE = 1.0) */
} Vehicle;
#define VEH_F114(v) (*(u32 *)&(v)->lastCell)

/* ---- text_8009B620 part 4: map script interpreter (see docs/file_formats/map_scripts.md) ---- */
/* Texture animation record of a map piece (12 bytes, table at piece + 0x660, count at piece + 0x220). */
typedef struct AnimRec {
    u16 script;                  /* 0x00: script number of its loop (>= 0x100 = none) */
    u16 power;                   /* 0x02: >= 0x80 = running */
    u16 uvBase;                  /* 0x04: base uv reference */
    u16 uv;                      /* 0x06: current uv reference */
    Fsm *slot;                   /* 0x08: slot running the loop script, NULL = none */
} AnimRec;
/* Running script, the parameter block (Fsm.obj) of a script slot. */
typedef struct EvScript {
    u16 *base;                   /* 0x00: script: u16 count, u16 reserved, count x 4 byte commands */
    u8 *pc;                      /* 0x04: current command */
    s16 line;                    /* 0x08: index of the current command */
    s16 cell;                    /* 0x0A: map cell of the piece when started */
    s16 num;                     /* 0x0C: script number */
    u16 pad0E;
    u8 *piece;                   /* 0x10: map piece (MapObj) that owns the script */
    s32 pos[3];                  /* 0x14: position handed to the start call */
    u32 debug;                   /* 0x20: "Turn on full debugging" */
    struct AnimRec *anim;              /* 0x24: animation record of a loop script */
} EvScript;

#define MAP_UNIT_OF_OBJ(i) (MAP_OBJ(i)->unit)

/* ---- source/core/map.c continued: text_80031BF0 ---- */
typedef struct StartPos { s32 x, z; u16 rot; } StartPos;      /* start position of a level */
void AppendSlot(u32 queue, void *slot);

typedef SlotList SlotQueue;
void DrawMessageBox(int a);
void ChangeSpawnKindWithFade(int type);

void PlaySoundAtPosition(const s32 *pos, int sound);

typedef struct FsmParams {
    union {
        u32 w0;                  /* 0x00 */
        FileSlot *slot;          /* the state machine of the record's actor, NULL = none */
    };
    u16 x, z;                    /* 0x04: position inside the map block (low bits) */
    u8 b8;                       /* 0x08: effect id */
    u8 b9;                       /* bit 4/5/7 select the behaviour */
    u8 bA, bB;
    u8 bC, bD, bE, bF;
    u8 b10;                      /* 0x10: angle / model variant */
    u8 b11;                      /* 0x11: model number / height in 32ths */
    u8 b12;                      /* 0x12: angle in steps of 1/32 turn */
    u8 b13;                      /* 0x13: energy (>= 0x80 = dead) */
    u8 b14;
    u8 pad15;
    u16 h16;                     /* 0x16: energy */
    u16 h18;
    s16 h1A;
} FsmParams;

/* The object of a map actor state machine (Fsm.obj of the reaction / motion states in core/obj*.c): the first 0x30 bytes are
 * laid out like Actor; then come the actor record, the model and the state the reaction saved. */
typedef struct MapActor {
    s32 x, y, z;                 /* 0x00 */
    u8 pad0C[4];
    u16 rotX, rotY, rotZ;           /* 0x10: angles (0x12 = yaw) */
    u16 pad16;
    u16 velX, velY, velZ;           /* 0x18: move vector (StartObjectMove) */
    u16 pad1E;
    u16 accX, accY, accZ;           /* 0x20: 0x22 = vertical speed of FallingObjectState */
    u16 pad26;
    s16 cell;                     /* 0x28 */
    s16 prevCell;                     /* 0x2A: index of the cell word in OverlayLoadArea */
    struct MapObj *map;          /* 0x2C */
    const TileRec *tile;         /* 0x30: block record under the object */
    FsmParams *params;           /* 0x34 */
    union {
        struct ModelEntry *model;   /* 0x38 */
        struct MocapObj *mocap;     /* the special move object keeps the mocap block here */
    };
    u16 flags;                     /* 0x3C: flag bits (PlayerRollState) */
    u16 timer;                     /* 0x3E: timer / target angle / sound slot */
    u16 f40;                     /* 0x40: wait time / turn step / angle */
    u8 pad42[10];
    u32 w4C;                     /* 0x4C: pending argument saved by the reaction */
    u16 savedState;                     /* 0x50: state saved by the reaction */
} MapActor;
/* Tail of a vehicle block that the core reads: halfword 0xF6 (hit points?). */
typedef struct HpObj { u8 pad00[0xF6]; u16 hp; } HpObj;

int CountdownState(Fsm *f, MapActor *obj, FsmParams *p, MapActor *obj2, u32 timer, u32 flag);

void ResetActorRecordState(void *a);

void ClearPlayerStartPoint(void);

/* One entry of the table of running effects (0x2C bytes, RunningEffects, at most 0x28 of them). */
/* Object whose halfwords at 0xAE.. are the extra angles of a moving shape effect (an EnemyObj). */
typedef struct AngledObj { u8 pad00[0xAE]; s16 rot[3]; } AngledObj;
typedef struct SpawnRec {
    struct Actor *who;           /* 0x00: the object that spawned it */
    struct ModelEntry *model;    /* 0x04 */
    u32 w08;
    u32 wC;
    u32 w10;
    union {
        u32 w14;
        struct MocapObj *shape;  /* moving shape effects: the mocap block that is drawn */
    };
    u16 sub[3];                  /* 0x18 */
    u16 pad1E;
    union {
        u32 w20;                 /* 0x20: the object the effect draws (see the Draw*Effect functions) */
        struct AngledObj *angled;    /* moving shape: object with the extra angles */
        struct Vehicle *vehicle;     /* rotating part: the vehicle */
        struct CapeObj *cape;        /* shape polygons: the cloth */
    };
    u16 h24;
    u16 h26;
    u32 fn;                      /* 0x28: state function of the effect */
} SpawnRec;
struct SpawnRec *StartEffect(void *who, int kind);
/* source/core/models.c neighbours: model records, spawn helpers (text_8003B1C0.c) */
struct SpawnRec *StartModelEffect(u8 *who, u32 kind, u32 arg);
struct SpawnRec *StartModelEffectThunk(u32 unused, u8 *who, u32 kind, u32 arg);
void StartObjectModelEffect(Fsm *f, void *obj, void *obj2, s16 *offset);
void MarkModelCells(int model, TileRec *cell, void *obj, int a);
void SetupModelPlacement(int model, void *obj);

struct MapRect;

#endif
