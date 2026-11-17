#ifndef GAME_H
#define GAME_H

#include "types.h"

/* Declarations for code and data that still live in the original assembly.
 * Names come from symbol_addrs.txt; D_<addr> names are data we do not understand yet. */

/* source/core/strings.c */
extern char D_800234A0[];       /* "source/core/strings.c" */
extern u16 D_8006A080;
extern u16 D_8006A082;
extern u32 D_8006A084;
extern u32 Strings_SlotTable[]; /* 4 entries of 5 words; first word 0 = free */

/* A text slot of Strings_SlotTable (20 bytes). */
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
void func_8004D958(void);
void func_8002DC98(void);
void func_8004F2E8(int a, int b, int c);
void func_8004CFC8(void);
void Asset_SetLoadFunc(u32 fn);
void func_8004D040(u32 a);
void func_8004D04C(u32 a);
void func_8004D058(u32 a);
void func_8003E5BC(void);
void func_800434F4(void);
void func_8004FC18(void);
u16 func_8004E7B4(int a);
int Debug_Load_Config(void);
u32 Asset_Loading_Func(u32 col, u32 ch);
void func_80050A8C(void);
void func_80050300(u32 size);
void func_8005031C(u32 size);
void func_800419F0(void);
void func_8003C150(void);
void func_8003D638(void);
void func_8004F8FC(void);
void Core_MainLoop(void);
void func_800442FC(void);
void func_8004187C(void);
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
extern u8 D_8006A078;
void func_800A662C(int a);       /* overlay function, TODO: name */
void func_80027000(void);
void func_8002BB18(void);        /* code behind the three overlay address pairs func_8002BB00 */
u32 OpenEvent(u32 desc, int spec, int mode, void *func);
int EnableEvent(u32 ev);
int DisableEvent(u32 ev);
void func_8002BFC0(void);
void func_8002C000(void);
void func_8002C0CC(int x, int line, const void *str);
void func_8002C2D0(void);
int func_8002C3C4(void);
void func_8002C408(void);
void func_8002C490(void);
void func_8002C504(void);
void func_8002C5B4(u32 gen);
void func_8002C6C0(u32 gen);
void func_8002C6E0(u32 gen);
void func_8002C700(u32 which);
void func_8002C730(void);
int GetMcdAssetPtr(int id, int kind);
int Strings_Func(int a, int id, int kind_raw, u32 value);   /* `id` is really an AssetEntry address in some callers */
int func_8002C944(u32 *slot, void *buf, int id, int kind, u16 a, u16 b, u16 c);
u16 func_8002C59C(void);

/* source/core/strings.c: message state, small data */
extern u16 D_80069D9C;           /* frames left to show the current message (0 = none) */
extern u32 D_80069DA0;           /* the message string (a 32-bit address) */
extern u16 D_80069DA4;           /* value of func_8002C59C() taken by func_8002CC40 */
extern s16 D_80069DA6;           /* id of the current message, -1 = none */
/* Outside gp range: array form. */
extern u8 D_80069D94[];          /* 8 counters (how often message 0..7 may still be shown, 0xFF = always) */
extern u32 D_80071CB8[];         /* message strings by id (addresses); also the buffer func_8002CC40 loads */
extern u32 D_80071DF0[];         /* [0]: the string of message 0xFF */
int func_8002CC0C(int id, int kind, u32 value);
int func_8002CC40(int which);
int func_8002CCCC(int arg);
u16 func_8002CD74(void);
void func_8002CDB8(int id, int count);
void func_8002CE7C(int id);
void *Memory_Alloc(u32 size);
void Asset_Clean_Data(void *ptr);
void Debug_Exception(u32 ctx);
void Debug_Exception_2(u32 ctx, int a, const char *file, int line, int b);
void Core_HaltProgram(void);


/* source/core/ilist.c */
extern char D_800249D8[];       /* "source/core/ilist.c" */

/* Index list: `slots` is indexed by an entry number, `cursor` remembers the last id handed out. */
typedef struct IList {
    u16 size;                   /* bytes in `slots` */
    u8 count;                   /* ids go from 1 to count */
    u8 cursor;
    u8 *slots;
    void **entries;             /* 0x08: entry pointers by index; only the model list (D_8007D488) has it */
} IList;

/* Returns non-zero (low 16 bits) when `id` is acceptable. */
typedef u32 (*ModelsTestFn)(IList *list, int id, int arg);
/* Called by func_80046190 with the list and the id that is being released; the result is ignored. */
typedef void (*ModelsFreeFn)(IList *list, int id);
/* Called by func_800460DC once for every index 0..count-1. */
typedef void (*IListInitFn)(IList *list, u32 index);

/* Debug text: these words hold pointers to constant strings. */
extern char Debug_FmtLine[];     /* "%s" + newline */
extern u32 Debug_TitleAssert;    /* -> "-Assert failed-" */
extern u32 Debug_TitleFatal;     /* -> "-Fatal Error-" */
extern u32 Debug_FmtMessage;     /* -> "Fail: %s" */
extern u32 Debug_FmtFileLine;    /* -> "%s, line: %d" */

/* Report a fatal error the way the original asserts do, then halt. */
#define CORE_FAIL(file, line) \
    do { \
        Debug_Exception(Debug_TitleFatal); \
        Debug_Exception_2(Debug_FmtFileLine, 1, (file), (line), 0); \
        Core_HaltProgram(); \
    } while (0)

/* Same with a message line first (used by the menus assert). */
#define CORE_FAIL_MSG(msg, file, line) \
    do { \
        Debug_Exception_2(Debug_FmtMessage, 0, (msg), 0, 0); \
        Debug_Exception_2(Debug_FmtFileLine, 1, (file), (line), 0); \
        Core_HaltProgram(); \
    } while (0)

/* source/core/menus.c */
extern char D_80024674[];        /* "Menus nested too deeply" */
extern char D_8002468C[];        /* "source/core/menus.c" */
extern char D_800246A0[];        /* "Menu stack empty" */
extern s16 Menus_Depth;
extern u32 Menus_Current;
extern u32 Menus_Stack[];        /* 6 entries */

/* source/core/overlay.c */
extern char D_80024A88[];        /* "source/core/overlay.c" */
extern char D_80024AA0[];        /* "%s" nl "%s, %ld" nl nl */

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
extern OverlayDesc *Overlay_Current;

int Asset_Load(AssetEntry *entry);
int printf(const char *fmt, ...);
int DrawSync(int mode);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void FlushCache(void);

/* source/core/mcdfile.c, source/core/fileiocd.c */
void Debug_Info(u32 fmt, ...);
void Debug_Pause(void);
void Debug_PrintMemoryStats(void);
int Asset_ReadHeader(AssetEntry *entry, u32 buffer, int a, int b);
int Asset_Search(AssetEntry *entry);
u16 Asset_LoadFromCD(void);       /* low 16 bits non-zero = still busy */

extern char D_80024C1C[];        /* format printed when a memory card buffer cannot be allocated */
extern char D_80024C3C[];        /* "source/core/mcdfile.c" */
extern char D_80024C54[];        /* "%s" nl "%s, %ld" nl nl */
extern char D_80069FC4[];        /* "%s" + newline (own copy of mcdfile.c) */
extern u16 D_80069FAA;           /* debug flags, bit 1 = print memory statistics */
int Asset_Load_Blocking(AssetEntry *entry);
extern const char *D_80069FFC;   /* format of the load message (gp) */
extern char D_80024E68[];        /* "%s ... " debug print of a loaded asset */
extern u16 D_80062BF8[];         /* character value table of the memory card file names */
int Mcd_NameToIdx(const u8 *name);
void Core_Render_2(void);
extern char D_80024E40[];        /* "source/core/fileiocd.c" */
extern char D_80024E58[];        /* "%s" nl "%s, %ld" nl nl */
extern char D_8006A008[];        /* "%s" + newline (own copy of fileiocd.c) */
extern u32 CdLoad_State;
extern u32 CdLoad_Dest;
extern u32 CdLoad_Sectors;
extern u8 CdLoad_Pos[4];

/* Assert that was compiled with Debug_Info: title, file and line, printed, then a trap and a pause.
 * `fmt1` and `fmt2` are the file's own "%s" + newline and "%s" nl "%s, %ld" nl nl strings. */
#define CORE_ASSERT_FAIL(fmt1, fmt2, file, line) \
    do { \
        Debug_Info(Debug_TitleAssert); \
        Debug_Info(Debug_FmtFileLine, (u32)(file), (line)); \
        printf((fmt1), Debug_TitleAssert); \
        printf((fmt2), Debug_FmtFileLine, (file), (line)); \
        __asm__ volatile("break 1, 7"); \
        Debug_Pause(); \
    } while (0)

/* Same with a message (used by ifffile.c). */
#define CORE_ASSERT_MSG_FAIL(fmt1, fmt2, msg, file, line) \
    do { \
        Debug_Info(Debug_FmtMessage, (u32)(msg)); \
        Debug_Info(Debug_FmtFileLine, (u32)(file), (line)); \
        printf((fmt1), Debug_TitleAssert, (msg)); \
        printf((fmt2), Debug_FmtFileLine, (file), (line)); \
        __asm__ volatile("break 1, 7"); \
        Debug_Pause(); \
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
u32 Core_SwapUint(const u8 *p);                   /* reads a big-endian 32-bit value */
void Core_CopyUint(const u8 *src, char *dst);     /* copies 4 bytes and appends a NUL */
int Mcd_GetSubFileSize(u32 key, const u8 *sub);

/* source/core/fileio.c */
extern char D_800242C8[];        /* "source/core/fileio.c" */
extern AssetEntry D_80061CB0[];  /* table indexed by file id (20 byte entries; element type assumed) */

typedef struct FileRequest {
    u16 id;
    u16 unk2;
    AssetEntry *entry;           /* &D_80061CB0[id] */
    u8 sub[4];                   /* sub-file selector, copied from the caller */
    u8 unkC[4];
    s32 size;                    /* from Mcd_GetSubFileSize */
    u32 arg14;
    u32 buffer;
    u32 arg1c;
} FileRequest;

typedef struct FileSlot {
    struct FileSlot *next;       /* 0x00: queue link */
    struct FileSlot *prev;       /* 0x04 */
    int (*callback)(struct FileSlot *); /* 0x08: state function, see func_80050908 */
    u8 unkC[0x20];
    s32 size;                    /* 0x2C: size of the data block behind the slot (0 = none) */
    u16 unk30;
    u16 state;                   /* 0x32 */
    u16 pool;                    /* 0x34: 0x10 | pool index when the slot belongs to a pool (func_80050364) */
    u16 flags;                   /* 0x36: low byte kept, high byte = priority class */
    FileRequest *request;
} FileSlot;

typedef void (*FileCb)(void);
int func_8003BEC4(FileSlot *slot);
typedef int (*FileReqFn)(struct FileSlot *slot);        /* FileRequest.arg1c: called by func_8003BEC4 */
FileSlot *func_80050364(FileCb cb, int arg);
void func_80050494(FileSlot *slot);

/* source/core/ifffile.c */
extern char D_80069FB0[];        /* "FORM" */
extern char D_80069FB8[];        /* "%s" nl "%s" nl */
extern char D_80024BE4[];        /* "Not an iff form" */
extern char D_80024BF4[];        /* "source/core/ifffile.c" */
extern char D_80024C0C[];        /* "%s" nl "%s, %ld" nl nl */

/* Returns non-zero (low 16 bits) to stop the walk. */
typedef int (*IffHandler)(const u8 *data, const char *id, u32 size, u32 arg);
typedef struct IffChunkDef {
    const char *name;            /* 4 characters, '?' matches any character */
    IffHandler handler;
} IffChunkDef;


int IFF_Setup(const u8 *data, const IffChunkDef *table, u32 arg);

/* source/core/sfx.c */
extern char D_80024708[];        /* "source/core/sfx.c" */
extern s32 Sfx_Handles[];        /* SPU sound handles by sound number, -1 = not loaded; [2] holds the SPU memory */
extern u16 Sfx_Flags[];          /* [0]: bit 0 = sound loading enabled (array form: lies outside gp range, must not go to sdata) */
extern IffChunkDef D_80062994[]; /* chunk handlers of a sound bank (SFX_Handler is one of them) */
int Core_NumStrToInt(const char *s);
s32 func_8003F7D4(int number, const u8 *data, s32 current);
int Asset_Setup_2(AssetEntry *entry, void *buffer, const u8 *sub);
int func_8004EF78(AssetEntry *entry, u8 *buffer, const u8 *sub);
int Mcd_SetupEntry(AssetEntry *entry);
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
int func_8003F33C(VoiceCtx *ctx, int prio);
int func_8003F55C(int handle);
void func_8003F660(void);
s16 func_8003FC1C(int i);
u16 func_80041178(void);
s32 SquareRoot0(s32 v);
void SFX_Setup(int file, const u8 *sub, int slot);
u16 func_80043030(void);
void func_8003EE5C(void);
int Debug_Load_SoundCfg(void);
void func_8003FA64(void);
void func_8003FA18(void);
extern u32 D_8008289C[];         /* ticks that passed since the last func_8003EE5C */
u16 func_8003FBE4(int a);
s32 func_8003F9F8(u32 addr);
void func_8003F3F0(s16 volume);
int func_8003F450(int handle, int vol, int pan);
int func_8003F4F8(int handle, int pitch);
void func_80041188(int a);
void SetGeomOffset(s32 x, s32 y);
int CdInit(void);
void CdSetDebug(int level);
u32 Level_GetDataWord(int id);   /* first word of the data of level `id`, 0 when no level is loaded; see text_80031BF0.c */
u32 Level_GetCurrentDataWord(void);   /* the same for the level number in D_8006A0C0 */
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

/* One sound of the loaded sound banks, 32 bytes each, 256 of them at D_80080880 (filled by func_8003F7D4). */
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
extern SoundRec D_80080880[];
int Core_Load_Config(const char *name, char *buf);
/* source/core/main.c */
extern char D_80022B14[];        /* "source/core/main.c" */
extern s32 Core_State;           /* state of the main loop (0..17, 1 = leave the loop) */
extern u32 Core_Flags;           /* global game flags (bit 0x80 / 0x8 / 0x2000 are touched by the main loop) */
extern u16 D_80069D86;
extern u8 D_80010000[];          /* start of the overlay load area, handed to the overlay init calls */
extern u8 D_800968B0[];
extern u8 D_800D0FD0[];
extern u8 D_800D0FF4[];
extern u8 D_800D1018[];
/* The next four lie outside gp range: array form keeps the compiler from putting them in sdata; use [0]. */
extern u8 D_800D28C3[];
extern u8 D_800D28C8[];
extern u32 D_800D2AA8[];

/* Object that D_800D26F8 points to: only the fields used by the main loop are known. */
typedef struct MainScene {
    u8 pad0[0x32];
    u16 progress;                /* the loading wait loop runs while this is below 5 */
    u8 pad34[4];
    u32 field38;
} MainScene;
extern MainScene *D_800D26F8[];   /* [0]: current scene object (outside gp range, see above) */

int VSync(int mode);
int Asset_Frontend_Load(int a, AssetEntry *entry, int b);
void Overlay_LoadByIdx(int idx);
int func_8004FC48(void);
void func_8002CD80(int a);
void func_80040130(int a);
void func_80043C18(void);
void func_800509EC(u32 a);
/* One save slot / saved game state (0x12E0 bytes). Three of them lie in the card buffer of OVERLAY6 (D_80018AE8);
 * the same layout is what the loader hands to func_800A6388 / func_800BFFAC / func_8009AE70 (D_80010000).
 * Sections are written by different overlays (OVL2 player, events, camera, options); the gaps are not mapped yet. */
typedef struct SaveSlot {
    u16 used;                    /* 0x00: non-zero when the slot holds a game */
    u8 pad02[2];
    u8 actorDefs[3][0x40];       /* 0x04: kind records 0 / 2 / 1 (func_8009AD7C / func_8009AC88) */
    u8 evRecords[0xBB4 - 0x0C4]; /* 0x0C4: event records (0xAF0 bytes, D_800D2FE0, func_800BFF28); rest not mapped */
    u8 evGroups[0x258];          /* 0xBB4: event groups (D_800D3AD0) */
    u16 evCount0;                /* 0xE0C: D_800D1B98 */
    u16 evCount1;                /* 0xE0E: D_800D1B99 */
    u16 evCount2;                /* 0xE10: D_800D1B97 */
    u8 pad0E12[2];
    u8 evOrder[4];               /* 0xE14: D_800D1B9C */
    u8 pad0E18[0xE3B - 0xE18];
    u8 playDay;                  /* 0xE3B: shown as day + 1 */
    u8 playHour;                 /* 0xE3C: shown as (hour + 19) % 24 */
    u8 playMin;                  /* 0xE3D */
    u8 playSec;                  /* 0xE3E */
    u8 pad0E3F[0x12C8 - 0xE3F];
    u32 pos12C8, pos12CC, pos12D0;   /* 0x12C8: three words kept in D_800D12F0..F8 (func_800AB118/150) */
    u16 pos12D4;                 /* 0x12D4: D_800D12FC */
    u8 pad12D6[2];
    u16 optSfx;                  /* 0x12D8: func_80043030 (volume?) */
    u16 optMusic;                /* 0x12DA: func_80040160 (volume?) */
    u16 opt12DC;                 /* 0x12DC: func_8002CD74 */
    s8 opt12DE;                  /* 0x12DE: D_8006A078 */
    u8 opt12DF;                  /* 0x12DF: func_8003D4F0 */
} SaveSlot;                      /* 0x12E0 */

void func_8002EDBC(void);
void func_8002BC98(void);
void func_800926A0(u32 a, int b);
void func_8009AE70(void *a);
void func_800A3E10(void *a);
void func_800AB118(void *a);
void func_800A6388(void *a);
void func_800BFFAC(void *a);
void func_8008E6CC(void);
void func_8008E988(void);
void func_8008EBF0(void);
void func_80094E28(void);
void func_80094CA8(void *a, int b);
void func_800A5204(void);
void func_800A524C(void);
void func_800A5B0C(void);
void func_800A4404(void *a);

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
extern char D_80024A70[];        /* "source/core/loadscr.c" */
extern Rect D_800720E8[];        /* [2] draw buffers, 0xB8 bytes apart; only the display rectangle is known */
extern u16 D_80069F58[];         /* file id of the loading screen, by D_800D28C3 / by the id's high nibble */
extern char D_80069F60[];        /* "LE%c%d" */
extern char D_80069F68[];        /* "LOD0" */
extern char D_80069F70[];        /* "PAP%d" */
extern u16 D_80062B74[];         /* loading screen description by id: low byte = number, bits 8..11 = file */
extern u16 D_80061C86[];         /* both lie outside gp range: array form, use [0] */
extern u16 D_80061C88[];
extern u16 D_8007C76C[];
extern u16 D_8007C76E[];
extern u32 D_800D2A94[];
extern u8 D_800D28DB[];
char *func_8002C56C(void);
int func_8004F924(void);
int func_8004FA00(void *a);
void func_8004F99C(void *src, void *dst);
void func_8004FA94(const u8 *src, u8 *dst);
u32 func_8004FB64(const u8 *src);
void func_8004F558(void);
void Asset_Setup(AssetEntry *entry);
void func_8004C6E8(Rect *rect, const u8 *rgb);
int func_8004C5B0(void);
void LoadScreenHandler(u32 flags, u16 id);

/* source/core/movie.c */
extern char D_80024A5C[];        /* "source/core/movie.c" */
extern void *D_80069F4C;         /* work buffer of the movie player (0x11000 bytes), NULL when idle */
extern u16 D_80083038[];         /* [0]: stop code to report when the abort callback fires (outside gp range, use [0]) */

typedef struct MovieDesc {
    u16 fileId;                  /* index into D_80061CB0 (func_8004C4C8 builds the path from it) */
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
extern MovieState D_80083058;

/* Movie parameters copied from the MovieDesc (0x30 bytes in front of D_80083058). */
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
extern MovieCtx D_80083028;

typedef s16 (*MovieCb)(void);    /* returns non-zero to stop playback */

int DecDCTvlcBuild(void *buf);
int CdSearchFile(void *file, const char *name);
void DecDCTin(void *data, int mode);
void DecDCTout(void *data, int size);
void func_8004BC24(MovieDesc *movie, Rect *a, Rect *b);
s16 func_8004C114(void *file);
u32 *func_8004C1C8(void);
void func_8004C2B0(u32 *stream);
int func_8004C484(void);
u32 func_8004C3DC(void);
void func_8004C320(void);
int func_8004C3D4(s16 *flag);
void func_8004BFF8(Rect *a, Rect *b);
s16 func_8004B7B4(MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout);
void func_8004BAE4(void);
void *func_8004C4A8(u32 size);
void func_8004C064(Rect *a, Rect *b);
u32 func_8004C44C(u32 w);
void func_8004C4C8(MovieCb abortCb, MovieDesc *movie, Rect *a, Rect *b, int timeout);
extern char D_80069F50[];         /* movie path format */
extern Rect D_800721A0[];        /* second draw buffer */
u16 func_8004F854(void);
void func_8004F86C(u32 a);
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
extern char D_800234B8[];        /* "source/core/psx.c" */

/* Ordering table + primitive buffer descriptor handed out by func_8002D6A0. */
typedef struct OtBuf {
    u32 *ot;
    u32 length;
    u32 f08;
    u32 f0C;
    u32 f10;
    u32 flags;                   /* 0x14: 4 = has a table, 2 = has a primitive area */
} OtBuf;

/* One of the two display buffers (0xB8 bytes each, at D_80072078). */
typedef struct DrawBuf {
    u8 disp[0x14];               /* DISPENV */
    s16 clipX, clipY, clipW, clipH;   /* DRAWENV.clip, the DRAWENV (0x5C bytes) starts here */
    u8 drawPad[0x2A - 0x1C];
    u8 dtd, dfe, isbg, r0, g0, b0;
    u8 drawRest[0x70 - 0x30];
    Rect view;                   /* D_800720E8 for buffer 0 */
    Rect area;                   /* D_800720F0 for buffer 0 */
    u8 pad80[0x94 - 0x80];
    u32 slots[8];                /* [4] = primitive buffer (OtBuf), [7] = second OtBuf, all zeroed at init */
    struct DrawBuf *next;        /* the other buffer */
} DrawBuf;
extern DrawBuf D_80072078[2];
extern DrawBuf *D_8006A090;      /* buffer on screen */
extern DrawBuf *D_8006A0A0;      /* buffer drawn into */
extern u32 D_8006A08C, D_8006A094, D_8006A098, D_8006A09C, D_80069FC8, D_80069FCC;

void ClearOTagR(u32 *ot, int length);
void DrawOTag(u32 *ot);
void ResetRCnt(u32 arg);
extern u16 D_8006A034;           /* primitive count of the last frame */
void func_8002CEAC(int flag);
int func_8002D1A8(const u8 *p);
void func_8002D3E8(void);
void Overlay_Setup(void);
void func_8002D590(void);
void func_8002D760(const u8 *rgb);
OtBuf *func_8002D6A0(int a, int size);
void func_8004DB24(Rect *rect);
int func_8004E4EC(Rect *rect, int w, int h);
void func_8002D7B0(void);

/* source/core/screenfx.c */
extern char D_800249EC[];        /* "source/core/screenfx.c" */
extern char D_80024A04[];        /* "%s" nl "%s, %ld" nl nl */
extern char D_80069F44[];        /* "%s" nl */
extern s16 D_80062C50[];         /* 4096 entries, a wave (sine-like) table */
extern u16 D_80062B58[];         /* limit by level */
extern u16 D_80069F40;           /* flags, bit 1 is cleared when the effect hits its lower end */
extern u8 D_800D28C7[];          /* outside gp range, use [0] */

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

int func_80032CCC(int a);
s16 func_800AA348(void);
void func_8002B8A8(Rect *rect, const u8 *colors, int z);
int func_8004AA24(ScreenFx *fx);
int func_800B1D18(void);                         /* overlay function */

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
void func_8002AE54(void **out, Rect *rect, void *tex, const u8 *rgb, u32 flags);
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
void *func_8002A160(void **out, const s32 *pos, const u8 *rgb, const u8 *tex, int w, int h, const u8 *mat, const s16 *ang);
void *func_8002A81C(void **out, const s16 *ang, const u8 *rgb, const u8 *tex, int scale, int z);
void func_8002A4A8(u8 *who, u32 *shape);
void func_8002A704(u8 *o, const s32 *pos, u32 size, const u8 *rgb);
int func_8002AB0C(int x, int y, const TexRect *t, const u8 *rgb, u16 now);
s16 func_8002AC6C(int x, int y, const TexRect *t, const u8 *rgb);
s16 func_8002ACA4(int x, int y, const TexRect *t, const u8 *rgb);
s16 func_8002ACD8(int x, int y, const TexRect *t);
void **func_8002AD14(void **out, int x, int y, const TexRect *t, const u8 *rgb);
void **func_8002B0A0(void **out, int x, int y, const TexRect *t, const u8 *rgb);
void **func_8002B258(void **out, const Rect *r, const u8 *rgb, u32 flags);
void **func_8002B3A4(void **out, int x, int y, const TexRect *t, const u8 *rgb, u32 flags);
void func_8002B598(int x, int y, const TexRect *t, u32 shade, int scale);
void func_8002B6FC(const Rect *r, const u8 *rgb);
void func_8002BB18(void);
void func_80040170(int percent);
void func_8004A0C8(int x0, int y0, int x1, int y1);
int func_8004A178(void);
int func_8004A66C(void);
void func_8004A740(void);
int func_8004A784(ScreenFx *fx);

/* source/core/models.c */
extern char D_80024290[];        /* "source/core/models.c" */
extern IList D_8007D488[];       /* model list; [0].slots maps a model number to an index into D_8007D490 (outside gp range, use [0]) */
extern struct ModelEntry **D_8007D490[];   /* entries by index, [0] */
extern struct ModelEntry *D_80069E9C;      /* pool of preallocated entries (0x28 bytes each), NULL = allocate */
extern u16 D_8006A0C8;           /* generation counter written to new entries */
extern u8 D_80062920[], D_80061BDC[];      /* IFF handler tables */
u32 Model_AddEntryFunc(IList *list, int id, int arg);

/* One loaded model (0x28 bytes). */
typedef struct ModelEntry {
    u8 flags;                    /* bit 1 = allocated from the heap, 0x1C copied from the header, 0x40 small model */
    u8 level;                    /* generation, see D_8006A0C8 */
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
    u8 pad12[2];                 /* 0x12 as u16: flag, see Model_Handler */
} ModelHeader;

int Textures_GetTexPage(int index);
void *Texture_GetUnkOffset(int page);
void func_80027278(ModelEntry *entry);
void func_800460DC(IList *list, u32 size, u32 count, u8 *slots, void **entries, IListInitFn init);
void func_80046190(IList *list, u32 index, ModelsFreeFn fn);
void func_80039750(IList *list, int id);
u16 func_8004F1F8(int a);
void func_8004F620(void);
void Actors_Empty(void);
int func_8003ABC4(void);
void func_8003AB28(u32 num);
void func_8003ABDC(u32 level);
void func_8003AC80(void);
void func_8003ADEC(void);
void Model_Setup(u32 num, u32 flag, void *data, s16 *verts, s16 *arrB, void *arr6, void *unk, ModelHeader *hdr);
ModelEntry *Model_Handler(ModelHeader *hdr, const char *id, u32 size, u32 arg);
int Model_Handler_2(ModelHeader *hdr, const char *id, u32 size, u32 arg);
int func_8003AFF4(ModelHeader *hdr, const char *id, u32 size, u32 arg);
void *Models_Setup(int file, const u8 *sub);

/* source/core/textures.c */
extern char D_80024300[];        /* "source/core/textures.c" */
extern char D_80024318[], D_80024330[];   /* messages of the bad texture letter assert */

/* One texture set (0x4E0 bytes, ten of them at D_8007D498). */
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
extern TexSlot D_8007D498[];     /* outside gp range */

int tolower(int c);
int func_8003C134(int a);
void func_8004E60C(void *entry);
void func_8004E59C(void *entry);
int Textures_GetTexPage(int c);
int func_8003CB78(const u8 *p);
int func_8003CB9C(const u8 *p);
void func_8003C7EC(int id);
void func_8003C87C(int a, int mode);
void *func_8003C940(int a);
void *func_8003C994(int a);

/* Texture loading (continued) */
typedef struct TexRecord {       /* 16 bytes: one texture to place, a list ends with type == 0 */
    u32 x;
    u32 y;
    u32 type;                    /* 4 or 8 bit */
    u32 kind;
} TexRecord;
extern char D_80069EFC[];        /* "TPG%d" */
extern char D_80069F04[];        /* 4 chars + a 5th byte at D_80069F08: default texture page name */
extern u8 D_80069F08;
extern u16 D_80024370[];         /* kinds of texture lists handled by TextureHandler */
extern u16 D_8007C770[];         /* 16 entries of 4 u16 (x, y, type, kind) */
extern u32 D_8007C750[];         /* file id of the texture file (outside gp range, use [0]) */
extern u16 D_8007C762[], D_8007C764[], D_8007C766[], D_8007C768[];   /* number of textures per kind */
extern u8 D_80062954[];          /* IFF handler table of a texture file */

void func_8003C23C(int kind, int count, TexRecord *recs);
void func_8003C654(int id);
int Texture_Image_Handler(void *data, const u8 *name);
void TextureHandler(void);

extern char D_80024344[];        /* texture overflow message: name, count, used, limit */
int Texture_Bounds_Handler(const u8 *list, const u8 *name);
int Texture_CLUT_Handler(u8 *data, const u8 *name);
int func_8004E864(void *data);
void func_8003D514(void *colour);

u16 GetClut(int x, int y);
int func_8004E494(void *entry, int x, int y);
int func_8004E43C(void *entry, int x, int y);
int func_8004E678(void *entry);

/* source/core/RayCone.c */
extern char D_80022A70[];        /* "source/core/RayCone.c" */

typedef struct Vec3 { s32 x, y, z, pad; } Vec3;     /* PsyQ VECTOR */

/* A world object (0x6A8 bytes, eight of them at D_800791D8); only the fields used here are known. */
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
extern RayObj D_800791D8[];      /* [8] */

/* One of the 3x3 map cells around the camera (0x28 bytes, table D_800619F8, index 4 is the middle one). */
typedef struct RayCell {
    u16 mapOffset;               /* 0x00: index into the map at D_80010000, added to D_8006A01E */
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
extern RayCell D_800619F8[];     /* [9] */

/* Argument block of Core_Render (only the words set by the ray cone are known). */
typedef struct RenderReq {
    u32 params[6];               /* 0x00: from RayObj.params */
    u32 f18;
    u8 *data;                    /* 0x1C: RayObj.data */
    u32 f660;                    /* 0x20 */
    u32 f668;                    /* 0x24 */
    u32 f23C;                    /* 0x28 */
    u32 f240;                    /* 0x2C */
    u8 *model;                   /* 0x30: the model record to draw */
    u32 v34;                     /* 0x34: copy of D_8006A098 */
    u32 v38;                     /* 0x38: D_8006A09C - 0xA00 */
    s16 s3C;
    s16 s3E;                     /* copy of D_80069FC8 */
    u32 f40;
    s16 s44;                     /* 0 or 0x40 */
    s16 pad46;
    u32 f48;                     /* 0xFFFF0480 */
} RenderReq;

extern s16 D_8006A0A8[];         /* camera rotation (SVECTOR), [1] = yaw */
extern s16 D_8006A0B0[];         /* camera position x, y, z (s16 each) */
extern s16 D_8006A0B8[];         /* second rotation */
extern u16 *D_8006A018;          /* angle table: pairs (angle, scale), a pair with angle <= 0 ends it, one more scale follows */
extern u16 D_8006A01C;           /* ray length scale */
extern u16 D_8006A01E;           /* base index into the map */
extern s16 D_8006A028;           /* half of the view angle */
extern s32 D_8006A02C;           /* view distance */
extern u8 *D_80069D5C;           /* 9 * 0x800 bytes of model index lists */
extern s32 D_8006A1D0[4];        /* x of the 4 corners of the bounding box of the view */
extern s32 D_8006A1E0[4];        /* z of the corners */
extern u8 D_800721F8[], D_80072218[], D_80061B60[];     /* MATRIX, VECTOR (translation result), scale VECTOR */
extern u32 D_80083FC8[];         /* [0x16] = time of the last render call, [0x17] = their sum */
extern u32 D_80084020[], D_80084024[];
extern u8 *D_800D2AD4[];         /* [0]: object with a u16 at 0x88 */

void func_80025CCC(int angle, Vec3 *pos, int scale);     /* walks one ray over the map, adds model indices to the cells' lists */
void func_8002E494(const void *rot, void *matrix);
void Core_Render(RenderReq *req);
int GetRCnt(u32 spec);
int SetRCnt(u32 spec, u16 target, int mode);
int StartRCnt(u32 spec);
void *DrawSyncCallback(void (*cb)(void));

/* source/core/memory: heap block header. The blocks form a circular list that starts at the sentinel D_80084880. */
typedef struct MemBlk {
    u32 flags;                   /* size in bytes (multiple of 4) | 1 = free */
    u16 age;                     /* cleared when the block is taken, see func_8004F86C */
    u16 pad06;
    struct MemBlk *next;         /* 0x08 */
    u8 unk0C;                    /* read by func_8004F29C */
} MemBlk;
extern MemBlk D_80084880;
void Memory_GetStats(int *freeMax, int *usedMax, int *freeCount, int *usedCount);
void Debug_ShowDebugInfo(void);
int LoadMdtFile(u32 key, u32 buffer, int a, int b);
s16 *Mcd_GetSubFileEntry(u32 key, const u8 *sub);
int func_80050094(void);
void MulMatrix2(void *m0, void *m1);
void ScaleMatrix(void *m, void *scale);
void SetRotMatrix(void *m);
void SetTransMatrix(void *m);
void TransMatrix(void *m, void *t);
void ApplyMatrixLV(void *m, Vec3 *in, void *out);
void func_8002634C(void);
/* source/mocap/mocap.c */
extern char D_80022AB8[];        /* "source/mocap/mocap.c" */

typedef struct Matrix { s16 m[3][3]; s16 pad; s32 t[3]; } Matrix;     /* PsyQ MATRIX */

/* A character that is drawn with motion capture data (0x10D8+ bytes); only the fields used here are known. */
typedef struct MocapObj {
    u8 pad0[0xA];
    u8 scaleIdx;                 /* 0x00A: index into the table of scale vectors D_80061B70 */
    u8 pad0B[0x18 - 0x0B];
    u32 f18;                     /* 0x018: from D_80070CF0 by the first selector */
    u32 f1C;                     /* 0x01C: from D_80070CC0 by the second selector */
    u8 pad20[0x8CC - 0x20];
    u32 f8CC;                    /* 0x8CC: no drawing while 0 */
    u8 pad8D0[0x10D4 - 0x8D0];
    u32 f10D4;                   /* 0x10D4: 0xFFFF = not set up (fatal) */
} MocapObj;

extern u32 D_80070CF0[], D_80070CC0[];     /* values by selector byte */
extern s32 D_80061B70[];         /* scale vectors, 3 words each */
extern u16 D_8006A03C, D_8006A03A;         /* time counters */

void PushMatrix(void);
void PopMatrix(void);
void ScaleMatrixL(Matrix *m, void *scale);
void func_8002940C(Matrix *m);
void *func_8002880C(MocapObj *obj, Matrix *m);
void func_80022500(void *a, MocapObj *obj, const u8 *desc);
void func_80028B88(MocapObj *obj, const u8 *desc, int unused, const u16 *pose);
/* source/mocap/bsf_bmc.c */
extern char D_80022AD0[];        /* "source/mocap/bsf_bmc.c" */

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
void func_80029830(const Matrix *a, const Matrix *b, Matrix *out);     /* out = a * b */
void func_80029448(int angle, Matrix *m);
void func_800294C0(int angle, Matrix *m);
void func_80029538(int angle, Matrix *m);
void func_800295B0(int a, int b, int c, Matrix *m);
void func_80029750(int value, void *extra, Matrix *m);
void func_80029ABC(MocapHeader *hdr, const u8 *track, int chan, Matrix *out, Matrix *bones);
/* source/core/RayCone.c (continued): walking rays over the tiles of the cells */
extern u16 D_8006A020, D_8006A022;     /* column / row of the middle cell in the map */
u32 *func_80025AD4(u32 *p);
void func_80025AE0(void);
u32 func_80025AE8(Vec3 *p);
u16 func_80025BC8(Vec3 *p);
void func_80025BE8(void);
/* text_80028E08: small math and state helpers */
extern u8 D_8006A038;
extern u8 D_8006A1F0[];          /* six objects 0x11CC bytes apart, a u16 flag word at the start of each */
u8 func_80028E08(void);
int func_800293C0(void);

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
void func_80042710(int a);
int func_800433CC(int a);
void func_8003F420(s16 volume);
void func_80042754(u16 track);
void func_800427CC(void);
void func_80042818(void);
void func_8004286C(AssetEntry *entry, int a1);
void func_800429FC(void);
void func_80042A80(void);
void func_80042AC8(void);
void func_80042BA4(u32 flags);
void func_80042C10(u32 flags);
void func_80042D34(void);
void func_80042DB0(void);
void func_80042E54(void);
int func_80042EAC(const u8 *p);
void func_80042ED0(void);
void func_80042F38(u16 volume);
void func_80042F70(u16 volume);
void func_80043080(u16 a);
void func_8004303C(void);
void func_80043390(void);
void func_80042738(void);
void func_800430C0(int a);
void func_8004328C(int n);
u16 func_80040160(void);
void func_80043144(void);
void func_80043240(void);
int func_800456D4(int song);
void func_8004574C(void);
int func_80045560(int song, int mode, int flag, u8 vol);
int func_8004578C(int song, u8 vol, u8 pan);
int func_80045CC4(const u8 *data, u16 id);
void func_80045EF4(void);


/* ---- state of the transition ---- */
typedef void (*FxCallbackFn)(u32 a, u32 b);
extern FxCallbackFn D_80069F38;  /* run once when the transition is started, then cleared */
extern u32 D_80062B40, D_80062B44;   /* the arguments for it */
extern s32 D_80062B48;           /* zoom: 512 = picture at full size */
extern s32 D_80062B4C;           /* zoom direction: <0 shrinking, >0 growing */
extern s32 D_80062B50;           /* frames to wait before the transition starts to move */
extern u16 D_80069F3C;           /* non-zero while the transition runs */
extern u16 D_80069F3E;           /* 1 = started */

/* Takes the next primitive of the given type from the primitive buffer. */
#define PRIM_TAKE(p, type)     do {         (p) = (type *)D_8006A098;         D_8006A098 += sizeof(type);         D_80069FC8++;     } while (0)

/* Hooks the primitive into the first slot of the ordering table at D_8006A08C (same as PsyQ addPrim). */
#define PRIM_LINK(p)     do {         u32 *ot_ = (u32 *)D_8006A08C;         u32 *tag_ = (u32 *)(p);         *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF);         *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF);     } while (0)

int func_8003DD44(int font, const void *str, Rect *out);
int Text_Draw(int font, int x, int y, const void *str);
typedef void (*TextDrawFn)(int x, int y, const u8 *glyph, const u8 *colour);   /* D_8006A0D0: draws one glyph */
u16 func_8003D8FC(int font, int x, int y, const void *str, Rect *out);   /* text drawer; `out` (or NULL) gets the extent */
u16 func_8003DE98(int font, int x, int y, Rect *out, const char *fmt, ...);   /* formatted variant of func_8003D8FC */
void func_8003DD84(char *dst, int value, u32 flags);
int func_8003E4CC(int font, const Rect *box, const char *src, char *dst);
typedef void (*MenuInputFn)(void *item, void *menu);
void func_8003E5C4(u32 menu);
void func_8003E814(void);
void func_80050780(void *list, void *node);
extern void *D_800D2AC4[];       /* [0]: list the file slots are appended to */
typedef int (*SoundCtlFn)(int a);
extern SoundCtlFn D_80062B64[4];
extern void (*D_80069F48)(void);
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
    u16 f1C;                     /* 0x1C: only meaningful for record 0, MBX_Handler reads it as ctx->f44 */
    u8 pad1E[6];
} MapClutDst;

/* Map loading context, six of them at D_80072428 (0x1248 bytes each). */
typedef struct MapCtx {
    u16 f00;                     /* 0x00: priority, func_8002F86C picks the highest */
    u8 pad02[0x16];
    u16 f18;                     /* 0x18 */
    u8 pad1A[0x0E];
    MapClutDst clut[4];          /* 0x28: ends at 0xB8; clut[0].f1C is the word at 0x44 */
    u16 busy;                    /* 0xB8: non-zero = in use */
    u16 key;                     /* 0xBA: Map_FindMbxCtx looks the context up by this */
    u16 index;                   /* 0xBC: own index in D_80072428 (set by func_80030AA4) */
    u16 count;                   /* 0xBE: number of entries */
    u16 kind;                    /* 0xC0: 4 or 8 */
    u16 padC2;
    u16 *table;                  /* 0xC4: remap table for chunk type '4' */
    MapEntry entries[0x118];     /* 0xC8 */
} MapCtx;
extern MapCtx D_80072428[];      /* [6] */

/* One loaded map block ("unit", 0x4C bytes, five of them at D_800722A8). RayObj.params of an object points to
 * the unit the object shows. */
typedef struct MapUnit {
    u8 *data;                    /* 0x00: buffer the block was loaded into (Memory_Alloc'ed), NULL = none */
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
extern MapUnit D_800722A8[];     /* [5] */

/* A world object of the map (the RayObj of RayCone, 0x6A8 bytes, eight of them at D_800791D8); only the fields
 * this file uses. Index it through MAP_OBJ so the stride does not depend on the RayObj declaration. */
typedef struct MapObj {
    s16 f00;                     /* 0x00: 0x800 when idle, else 0 or 2 */
    s16 f02;                     /* 0x02: index of the map cell it stands on (0xFFF = none) */
    u16 f04;                     /* 0x04 */
    u16 f06;                     /* 0x06: 1 = being set up */
    s16 f08;
    u8 pad0A[0x20C - 0x0A];
    u32 f20C;                    /* 0x20C: -> D_80072228 colour table entry */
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
    u8 *buffer;                  /* 0x66C: Memory_Alloc'ed work buffer */
    u8 req670[0xC];             /* 0x670: handed to func_800509EC */
    u32 f67C;                    /* 0x67C */
    u8 f680[8];                  /* 0x680 */
    u8 pad688[0x6A8 - 0x688];
} MapObj;
#define MAP_OBJ(i) (((MapObj *)D_800791D8) + (i))
#define MAP_UNIT_OF_OBJ(i) (MAP_OBJ(i)->unit)

/* ---- source/core/map.c continued: text_80031BF0 ---- */
typedef struct StartPos { s32 x, z; u16 rot; } StartPos;      /* start position of a level */
FileSlot *func_8003178C(int cellArg);
void func_800507C8(u32 queue, void *slot);
void func_80031BF0(void);
void func_80031D1C(void);
void func_80031D64(int x, u32 queue, int y, int z);
void func_80031E7C(void);
void func_80031F40(int type, StartPos *out);
void func_80032034(int type, void *obj);
u32 func_800320F4(void);
void func_80032238(int id, Vec3 *out);
void func_80032288(Vec3 *out);

typedef struct SlotQueue {
    FileSlot *head;              /* 0x00 */
    u32 pad4;
    FileSlot *cur;               /* 0x08: cursor of the walkers */
    u32 count;                   /* 0x0C */
} SlotQueue;
void func_80050814(u32 queue, void *slot);
FileSlot *func_8002F0A8(u32 arg);
void func_8003027C(u32 id, u32 flag);
void func_8002CEAC(int a);
u16 func_8004A734(void);
void func_8004B328(u32 mode, FxCallbackFn cb, u32 arg0, u32 arg1);
u16 func_80032CFC(int type);
void func_80032DB4(int type);
void func_80032DDC(int type);
int func_80032E28(const u8 *msg, FileSlot *slot);
int func_80032E68(const u8 *msg);
int func_80032EE0(void);
void func_80032F4C(LevelInfo *level);
void func_800330EC(LevelInfo *level);
void func_800331D0(void);
FileSlot *func_80033224(int key, int cls, int *out);
void func_80033300(FileSlot **keep);
void func_80033454(int cell, u32 queue);
MapObj *func_80033758(int x, int z);
u8 *func_800337C8(int x, int z);
int func_80033864(const u8 *msg, int x, int z);

int func_800338DC(const u8 *msg, int x, int z);
int func_80033ACC(const u8 *msg, int x, int z);
int func_80033B94(const u8 *msg);

int func_80033BEC(const u8 *rec, int x, int z);

int func_80034050(const u8 *rec, int a, int b);
int func_800344E4(u8 *obj, int flags, int speed, int a3);

void func_80034B74(const u8 *rec, const s32 *pos, s16 *out);
int func_80034F74(const void *obj);
int func_80034F94(const void *obj);
int func_80034FB4(const void *obj, int flag);
void func_80034D9C(const s32 *obj, int range);
int func_8003513C(const s32 *pos, int a);
void func_80035184(const s32 *pos, const void *obj);
void func_800420E4(const s32 *pos, int sound);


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
int func_800351C4(Fsm *f, void *pos, u32 *obj, FsmParams *p);
void func_80035430(Fsm *f, u32 amount, u32 flags);
int func_80035534(Fsm *f, int y1, int id1, int y2, int id2);
int func_80035654(Fsm *f);
s32 Fsm_EffectDone(Fsm *f);
int func_80035844(Fsm *f);
int func_800358F8(Fsm *f);
int func_80035940(Fsm *f);

int func_80035974(Fsm *f);
int func_800359E4(Fsm *f);
int func_80035A54(Fsm *f);
int func_80035A9C(Fsm *f);
int func_80035B1C(Fsm *f);
int func_80035C04(Fsm *f);

int func_80035C8C(Fsm *f);
int func_80035D80(Fsm *f);
int func_80035E74(Fsm *f);
int func_80035F6C(Fsm *f);

int func_80036010(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);
int func_8003612C(Fsm *f);
int func_80036164(Fsm *f);
int func_800361D4(Fsm *f);
int func_80036208(Fsm *f);
int func_8003623C(Fsm *f);
int func_80036270(Fsm *f);
void func_80036578(Fsm *f, FsmParams *p);
int func_80036A68(Fsm *f);
int func_80036F70(Fsm *f, const u16 *v, int timer);
int func_80037068(Fsm *f);

int func_80036C64(Fsm *f);
int func_80036FCC(Fsm *f, int turn, int wait);
void func_800371A8(void);
int func_80037210(Fsm *f, u32 next);
int func_800372D0(Fsm *f);

int func_80036D68(Fsm *f);
int func_80036AB4(Fsm *f);

int func_800374C0(Fsm *f);
int func_800374F8(Fsm *f);
int func_80037530(Fsm *f);
int func_80037568(Fsm *f);
int func_800375A0(Fsm *f);
int func_800375D8(Fsm *f);
int func_80037610(Fsm *f);
int func_80037648(Fsm *f);
int func_80037090(Fsm *f);
int func_800370B8(Fsm *f);
int func_800370E0(Fsm *f);
int func_80037108(Fsm *f);
int func_80037130(Fsm *f);
int func_80037158(Fsm *f);
int func_80037180(Fsm *f);
int func_800372FC(Fsm *f);
int func_800373D4(Fsm *f);
int func_80037680(void);

int func_800376DC(Fsm *f, u32 flagA, u32 flagB, u32 next);
int func_80037AE4(Fsm *f);
int func_80037B14(Fsm *f);

int func_80037B64(Fsm *f);
int func_80037D74(Fsm *f, u32 ground, u32 unused);
int func_80037EEC(Fsm *f);
int func_80037F14(Fsm *f);
int func_80037F3C(Fsm *f);

int func_800384BC(Fsm *f);
void func_800387B8(SlotQueue *q);
void func_80038888(void);
void func_80038930(int a0, int a1, int a2, int a3, int a4);
void func_80038974(u8 *obj, int a1);
void func_800389C4(u8 *who, int a1);

void func_80038F44(void *a);
int func_80038FE4(const u8 *msg, void *holder);
int func_800390B8(const u8 *msg, void *holder);
int func_80039270(const u8 *msg, void *holder);

int func_800392F8(const u8 *msg, void *holder);
void func_80039768(void);
int func_800394E0(const u8 *msg, void *holder);

void Level_ClearStartPos(void);

int func_8003917C(const u8 *msg, void *holder);
int func_800393B4(const u8 *msg, void *holder);
void func_8003998C(const s32 *pos, u8 *obj, u8 *rec);

int func_8003853C(Fsm *f);

/* One entry of the table of running effects (0x2C bytes, D_8007C888, at most 0x28 of them). */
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
struct SpawnRec *func_800397CC(u8 *who, int kind);
/* source/core/models.c neighbours: model records, spawn helpers (text_8003B1C0.c) */
void LoadMcdModels(u32 mode);
void func_8003B2AC(u32 mode);
void *func_8003B36C(u32 id);
u16 func_8003B3B4(u32 id, u32 clear, u32 set);
struct SpawnRec *func_8003B404(u8 *who, u32 kind, u32 arg);
void func_8003B424(struct SpawnRec *rec, u8 *obj);
void func_8003B4AC(u8 *who, u8 *obj, u32 kind, u32 unused, u32 arg5);
struct SpawnRec *func_8003B598(u32 unused, u8 *who, u32 kind, u32 arg);
void func_8003B5C0(int x, int y, u32 id, void *matrix, u8 *buf, int flag);
void func_8003B7B4(u8 *who, u32 arg);
void func_8003B818(struct MocapObj *mo, s32 *pos, u32 kind, u32 a3, u32 a4, u32 a5);
void func_8003B9F0(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);
void func_8003BAFC(const u8 *a, const u8 *obj, s16 *out16, s32 *out32);
void func_8003BC64(int model, u8 *cell, u8 *obj, int a);
void func_8003BD80(struct ModelEntry *entry, u8 *obj);
void func_8003BE30(int model, u8 *obj);


void func_80039D64(RenderReq *req, struct SpawnRec *rec);
void func_80039ED4(RenderReq *req, struct SpawnRec *rec);

void func_8003A088(RenderReq *req, struct SpawnRec *rec);

void func_8003A2E8(RenderReq *req, struct SpawnRec *rec);
void func_8003A4F4(RenderReq *req, struct SpawnRec *rec);

void func_80039AB4(void);

int func_80037F64(Fsm *f);

int func_800395A0(const u8 *msg, void *holder);

FileSlot *func_80038A30(u32 queue, u8 *host, u32 index);

int func_8003662C(Fsm *f);

int func_800362A4(Fsm *f);

struct MapRect;
u16 func_800322B0(struct MapRect *r, int px, int pz);
u16 func_800328C0(int x, int z, struct MapRect *r, u32 *cells);

#endif
