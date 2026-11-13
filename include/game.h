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

int GetMcdAssetPtr(int id, int kind);
void *Memory_Alloc(u32 size);
void Asset_Clean_Data(void *ptr);
void Debug_Exception(u32 ctx);
void Debug_Exception_2(u32 ctx, int a, const char *file, int line, int b);
void Core_HaltProgram(void);


/* source/core/ilist.c */
extern char D_800249D8[];       /* "source/core/ilist.c" */

/* Index list: `slots` is indexed by an entry number, `cursor` remembers the last id handed out. */
typedef struct IList {
    u8 b0;
    u8 b1;
    u8 count;                   /* ids go from 1 to count */
    u8 cursor;
    u8 *slots;
} IList;

/* Returns non-zero (low 16 bits) when `id` is acceptable. */
typedef u32 (*ModelsTestFn)(IList *list, int id, int arg);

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
void Asset_LoadFromCD(void);

extern char D_80024C1C[];        /* format printed when a memory card buffer cannot be allocated */
extern char D_80024C3C[];        /* "source/core/mcdfile.c" */
extern char D_80024C54[];        /* "%s" nl "%s, %ld" nl nl */
extern char D_80069FC4[];        /* "%s" + newline (own copy of mcdfile.c) */
extern u16 D_80069FAA;           /* debug flags, bit 1 = print memory statistics */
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
    u8 unk0[0x38];
    FileRequest *request;
} FileSlot;

typedef void (*FileCb)(void);
void func_8003BEC4(void);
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
s32 SpuMalloc(s32 size);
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


#endif
