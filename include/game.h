#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "pad_types.h"
#include "vars.h"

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
/* Assert that was compiled with DebugPrintf: title, file and line, printed, then a trap and a pause.
 * `fmt1` and `fmt2` are the file's own "%s" + newline and "%s" nl "%s, %ld" nl nl strings. */
#define CORE_ASSERT_FAIL(fmt1, fmt2, file, line) \
    do { \
        DebugPrintf(DebugAssertTitle); \
        DebugPrintf(DebugFileLineFormat, (u32)(uptr)(file), (line)); \
        printf((fmt1), DebugAssertTitle); \
        printf((fmt2), DebugFileLineFormat, (file), (line)); \
        PLAT_TRAP(); \
        DebugPause(); \
    } while (0)

/* Same with a message (used by ifffile.c). */
#define CORE_ASSERT_MSG_FAIL(fmt1, fmt2, msg, file, line) \
    do { \
        DebugPrintf(DebugMessageFormat, (u32)(uptr)(msg)); \
        DebugPrintf(DebugFileLineFormat, (u32)(uptr)(file), (line)); \
        printf((fmt1), DebugAssertTitle, (msg)); \
        printf((fmt2), DebugFileLineFormat, (file), (line)); \
        PLAT_TRAP(); \
        DebugPause(); \
    } while (0)
/* The load areas of OVERLAY4 / OVERLAY6 (and the buffer of the device ops) lie inside the load area: offsets 0xE000 / 0x7000 (PS1 0x8001E000 / 0x80017000). */
#define OVERLAY_AREA_6 ((u32)(uptr)OverlayLoadArea + 0x7000)
#define OVERLAY_AREA_4 ((u32)(uptr)OverlayLoadArea + 0xE000)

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

/* PsyQ POLY_GT4: gouraud textured quad (0x34 bytes): four vertices of colour, position and texture corner. */
typedef struct GtVert {
    /* colour (vertex 0: pad = GPU code) */
    u8 r;
    u8 g;
    u8 b;
    u8 pad;
    s16 x;
    s16 y;
    u8 u;
    u8 v;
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
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    s16 x0;
    s16 y0;
    u8 u0;
    u8 v0;
    u16 clut;
    s16 w;
    s16 h;
} PolySprt;

typedef struct PolyG4 {
    u8 tagPad[3];
    u8 len;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    u8 r1;
    u8 g1;
    u8 b1;
    u8 pad1;
    s16 x1;
    s16 y1;
    u8 r2;
    u8 g2;
    u8 b2;
    u8 pad2;
    s16 x2;
    s16 y2;
    u8 r3;
    u8 g3;
    u8 b3;
    u8 pad3;
    s16 x3;
    s16 y3;
} PolyG4;

/* Index list: `slots` is indexed by an entry number, `cursor` remembers the last id handed out. */
typedef void *VoidPtr;   /* entry of IList.entries */

P32_DEFINE(VoidPtr);

typedef struct IList {
    u16 size;                   /* bytes in `slots` */
    u8 count;                   /* ids go from 1 to count */
    u8 cursor;
    P32(u8) slots;
    P32(VoidPtr) entries;             /* 0x08: entry pointers by index; only the model list (ModelList) has it */
} IList;

/* Returns non-zero (low 16 bits) when `id` is acceptable. */
typedef u32 (*ModelsTestFn)(IList *list, int id, int arg);

/* Called by ReleaseIdListEntry with the list and the id that is being released; the result is ignored. */
typedef void (*ModelsFreeFn)(IList *list, int id);

/* Called by InitIdList once for every index 0..count-1. */
typedef void (*IListInitFn)(IList *list, u32 index);

typedef void (*OverlayFn)(void);

P32_DEFINE_F(OverlayFn);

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
    P32(struct_AssetEntry) request;
    P32F(OverlayFn) init;              /* called after loading */
    P32F(OverlayFn) exit;              /* called when another overlay replaces this one */
    s16 id;
} OverlayDesc;

typedef struct FileRequest {
    u16 id;
    u16 unk2;
    P32(struct_AssetEntry) entry;           /* &AssetTable[id] */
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
struct FileSlot;

typedef int (*FileSlotFn)(struct FileSlot *);   /* FileSlot.callback: the state function */

P32_DEFINE_F(FileSlotFn);

typedef struct FileSlot {
    P32(struct_FileSlot) next;       /* 0x00: queue link */
    P32(struct_FileSlot) prev;       /* 0x04 */
    union {
        struct {                 /* file / task slot */
            P32F(FileSlotFn) callback; /* 0x08: state function, see RunSlotState */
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
        P32(u8) obj;                 /* the object a state machine runs on */
        P32(struct_FileRequest) request;
    };
} FileSlot;

typedef FileSlot Fsm;

P32_DEFINE(Fsm);

typedef void (*FileCb)(void);

typedef int (*FileReqFn)(struct FileSlot *slot);        /* FileRequest.arg1c: called by ModelLoadTask */

/* Returns non-zero (low 16 bits) to stop the walk. */
typedef int (*IffHandler)(const u8 *data, const char *id, u32 size, u32 arg);

P32_DEFINE_F(IffHandler);

typedef struct IffChunkDef {
    P32(cchar) name;            /* 4 characters, '?' matches any character */
    P32F(IffHandler) handler;
} IffChunkDef;

/* sound system (text_8003EC60.c / text_8003FF00.c / exe_small.c) */
/* What the play functions are given: a sound and how to play it (-1 = use the default of the sound). */
typedef struct VoiceCtx {
    u32 sound;                   /* 0x00 */
    s32 vol;                     /* 0x04 */
    s32 pan;                     /* 0x08: > 0 quieter on the left, < 0 quieter on the right (1/16384 per unit) */
    s32 pitch;                   /* 0x0C */
    s32 reverb;                  /* 0x10: non-zero = send the voice to the reverb */
} VoiceCtx;

/* PsyQ SpuCommonAttr (0x28 bytes); `mask` says which of the other fields the call applies. */
typedef struct SpuVolume {
    s16 left;
    s16 right;
} SpuVolume;

typedef struct SpuCommonAttr {
    u32 mask;
    SpuVolume mvol;              /* 0x04: master volume */
    s32 mvolmode;
    SpuVolume mvolx;
    struct {
        SpuVolume volume;
        s32 reverb;
        s32 mix;
    } cd;     /* 0x10 */
    struct {
        SpuVolume volume;
        s32 reverb;
        s32 mix;
    } ext;    /* 0x1C */
} SpuCommonAttr;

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
    /* 0x30 */
    u16 ar;
    u16 dr;
    u16 sr;
    u16 rr;
    u16 sl;
} SpuVoiceAttr;

/* PsyQ SpuReverbAttr (0x14 bytes). */
typedef struct SpuReverbAttr {
    u32 mask;
    s32 mode;
    SpuVolume depth;
    s32 delay;
    s32 feedback;
} SpuReverbAttr;

/* One sound of the loaded sound banks, 32 bytes each, 256 of them at SoundBankEntries (filled by LoadSoundBank). */
typedef struct SoundRec {
    u32 addr;                    /* 0x00: SPU address of the sample */
    u16 prio;                    /* 0x04 */
    u16 len;                     /* 0x06: length in ticks (or the numerator for a pitch dependent length) */
    s16 vol;                     /* 0x08: default volume */
    s16 pitch;                   /* 0x0A: default pitch */
    u16 flags;                   /* 0x0C: 1 = keep the voice, 2 = fixed length, 4 = endless */
    u16 voice;                   /* 0x0E: voice used last */
    /* 0x10 */
    u16 aMode;
    u16 sMode;
    u16 rMode;
    /* 0x16 */
    u16 ar;
    u16 dr;
    u16 sr;
    u16 rr;
    u16 sl;
} SoundRec;

/* Declarations for code and data that still live in the original assembly.
 * Names come from config/symbols/symbol_addrs.txt; D_<addr> names are data we do not understand yet. */

/* source/core/strings.c */
GVAR(char, StringsSourceName, []);       /* "source/core/strings.c" */
GVAR(u16, CurrentMessageId);
GVAR(u16, MessageGenSerial);
GVAR(u32, TextStringTable);
GVAR(u32, MessageSlotTable, []); /* 4 entries of 5 words; first word 0 = free */
GVAR(u8, SavedSelection);
/* source/core/strings.c: message state, small data */
GVAR(u16, MessageFramesLeft);           /* frames left to show the current message (0 = none) */
GVAR(u32, CurrentMessageString);           /* the message string (a 32-bit address) */
GVAR(u16, MessageSerial);           /* value of NextMessageSerial() taken by LoadMessageStrings */
GVAR(s16, ActiveMessageId);           /* id of the current message, -1 = none */
/* Outside gp range: array form. */
GVAR(u8, MessageShowCounts, []);          /* 8 counters (how often message 0..7 may still be shown, 0xFF = always) */
GVAR(u32, MessageStringTable, []);         /* message strings by id (addresses); also the buffer LoadMessageStrings loads */
GVAR(u32, SystemMessageStrings, []);         /* [0]: the string of message 0xFF */
/* source/core/ilist.c */
GVAR(char, IlistSourceName, []);       /* "source/core/ilist.c" */
/* Debug text: these words hold pointers to constant strings. */
GVAR(char, DebugLineFormat, []);     /* "%s" + newline */
GVAR(u32, DebugAssertTitle);    /* -> "-Assert failed-" */
GVAR(u32, DebugFatalTitle);     /* -> "-Fatal Error-" */
GVAR(u32, DebugMessageFormat);     /* -> "Fail: %s" */
GVAR(u32, DebugFileLineFormat);    /* -> "%s, line: %d" */
/* source/core/menus.c */
GVAR(char, MenusNestedMsg, []);        /* "Menus nested too deeply" */
GVAR(char, MenusSourceName, []);        /* "source/core/menus.c" */
GVAR(char, MenuStackEmptyMsg, []);        /* "Menu stack empty" */
GVAR(s16, MenuDepth);
GVAR(u32, CurrentMenu);
GVAR(u32, MenuStack, []);        /* 6 entries */

/* source/core/overlay.c */
GVAR(char, OverlaySourceName, []);        /* "source/core/overlay.c" */
GVAR(char, AssertFormat2, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(P32(struct_OverlayDesc), CurrentOverlay);

/* source/core/mcdfile.c, source/core/fileiocd.c */

GVAR(char, McdBufferAllocFailFormat, []);        /* format printed when a memory card buffer cannot be allocated */
GVAR(char, McdFileSourceName, []);        /* "source/core/mcdfile.c" */
GVAR(char, AssertFormat4, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(char, StringLineFormat, []);        /* "%s" + newline (own copy of mcdfile.c) */
GVAR(u16, AssetDebugFlags);           /* debug flags, bit 1 = print memory statistics */
GVAR(P32(cchar), LoadMessageFormat);   /* format of the load message (gp) */
GVAR(char, AssetLoadedFormat, []);        /* "%s ... " debug print of a loaded asset */
GVAR(u16, CardNameCharTable, []);         /* character value table of the memory card file names */
GVAR(char, FileioCdSourceName, []);        /* "source/core/fileiocd.c" */
GVAR(char, AssertFormat5, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(char, AssertFormatNl2, []);        /* "%s" + newline (own copy of fileiocd.c) */
GVAR(u32, CdLoadState);
GVAR(u32, CdLoadDest);
GVAR(u32, CdLoadSectors);
GVAR(u8, CdLoadPos, [4]);
/* libc and small helpers */

/* source/core/fileio.c */
GVAR(char, FileioSourceName, []);        /* "source/core/fileio.c" */
GVAR(AssetEntry, AssetTable, []);  /* table indexed by file id (20 byte entries; element type assumed) */
/* source/core/ifffile.c */
GVAR(char, FormId, []);        /* "FORM" */
GVAR(char, AssertFormatMsg, []);        /* "%s" nl "%s" nl */
GVAR(char, NotIffFormMsg, []);        /* "Not an iff form" */
GVAR(char, IffFileSourceName, []);        /* "source/core/ifffile.c" */
GVAR(char, AssertFormat3, []);        /* "%s" nl "%s, %ld" nl nl */
/* source/core/sfx.c */
GVAR(char, SfxSourceName, []);        /* "source/core/sfx.c" */
GVAR(s32, SfxHandles, []);        /* SPU sound handles by sound number, -1 = not loaded; [2] holds the SPU memory */
GVAR(u16, SfxFlags, []);          /* [0]: bit 0 = sound loading enabled (array form: lies outside gp range, must not go to sdata) */
GVAR(IffChunkDef, SoundBankChunkHandlers, []); /* chunk handlers of a sound bank (SfxChunkHandler is one of them) */
GVAR(u32, VoiceTickCounter, []);         /* ticks that passed since the last UpdateVoices */
GVAR(SoundRec, SoundBankEntries, []);
/* source/core/main.c */
GVAR(char, MainSourceName, []);        /* "source/core/main.c" */
GVAR(s32, GameState);           /* state of the main loop (0..17, 1 = leave the loop) */
GVAR(u32, GameFlags);           /* global game flags (bit 0x80 / 0x8 / 0x2000 are touched by the main loop) */
GVAR(u16, CardStatusScreenDone);
GVAR(u8, OverlayLoadArea, []);          /* start of the overlay load area, handed to the overlay init calls */

u32 DebugPutChar(u32 col, u32 ch);
void SetDefaultSlotBlockSizeRounded(u32 size);
void __main(void);
void DrawDebugMenuPage(int a);       /* overlay function, TODO: name */
void ShowMessageFor(int id, int count);
void ClearMessage(int id);
/* Top of the memory the heap may use (the PS1: end of the 2 MB RAM minus the HeapAreaStart reserve; a hosted platform: the end of its arena). */
#ifdef PLATFORM_PC
#define HEAP_TOP_ADDRESS Plat_HeapTop()

u32 Plat_HeapTop(void);
#else
#define HEAP_TOP_ADDRESS (((HeapAreaEnd - HeapAreaStart) | 0x80000000))
#endif
/* Takes the next primitive of the given type from the primitive buffer. */
#define PRIM_TAKE(p, type)     do {         (p) = (type *)(uptr)(u32)PrimitiveBufferCursor;         PrimitiveBufferCursor += sizeof(type);         PrimitiveCount++;     } while (0)

/* Hooks the primitive into the first slot of the ordering table at CurrentOrderingTable (same as PsyQ addPrim). */
#define PRIM_LINK(p) \
    do { \
        u32 *ot_ = (u32 *)(uptr)(u32)CurrentOrderingTable; \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(uptr)(p) & 0xFFFFFF); \
    } while (0)

/* Hooks the primitive into the ordering table entry `ot` (same as PsyQ addPrim). */
#define PRIM_LINK_AT(p, ot) \
    do { \
        u32 *ot_ = (u32 *)(ot); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(uptr)(p) & 0xFFFFFF); \
    } while (0)

/* Copies the four corners' u/v + clut + tpage of a texture rectangle into a textured quad (the pad halfwords are 0). */
#define FT4_TEX(p, t)      do {         (p)->u0 = (t)->u0; (p)->v0 = (t)->v0; (p)->clut = (t)->clut;         (p)->u1 = (t)->u1; (p)->v1 = (t)->v1; (p)->tpage = (t)->tpage;         (p)->u2 = (t)->u2; (p)->v2 = (t)->v2; (p)->pad1E = 0;         (p)->u3 = (t)->u3; (p)->v3 = (t)->v3; (p)->pad26 = 0;     } while (0)
#define MAP_OBJ(i) (((MapObj *)WorldObjects) + (i))
/* The model records of the cell of the map object `o` at the world position (x, z) (the cell word holds the record index in bits 4..16, records are 12 byte units). */
#define MAP_CELL_MODELS(o, x, z) \
    ((CellModelRec *)(P32_GET((o)->models) + ((P32_GET((o)->cellWords)[(((z) >> 5) & 0x3E0) + (((x) >> 10) & 0x1F)] >> 4) & 0x1FFF) * 12))
/* The header of the block a map object shows (MapObj -> unit -> base). */
#define MAP_HEADER(m) ((const MapHeader *)P32_GET(P32_GET((m)->unit)->base))
#define VEH_F114(v) (*(u32 *)&(v)->lastCell)
#define MAP_UNIT_OF_OBJ(i) (P32_GET(MAP_OBJ(i)->unit))

/* One event record (14 bytes, 200 in EventRecords). flags: bits 3..5 = mode, bits 9..11 = kind, 0x1000 = fired, 0x2000 = armed,
 * 0x8000 = disabled. */
typedef struct EventRecord {
    u16 flags;                   /* 0x00 */
    u8 b02;                      /* 0x02: sub type / selector */
    u8 b03;                      /* 0x03: selector (matched by the search functions) */
    u8 b04;                      /* 0x04: Batcomputer: low byte of the title text number */
    u8 group;                    /* 0x05: index into EventGroups, 0xFF = none */
    /* 0x06: Batcomputer: model / picture / sound numbers of the views */
    u8 b06;
    u8 b07;
    u8 b08;
    u8 b09;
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
    /* 0x01: operands */
    u8 a;
    u8 b;
    u8 c;
} ScriptCmd;

typedef char ScriptCmd_size_check[sizeof(ScriptCmd) == 4 ? 1 : -1];

/* An actor kind record as it is saved (0x40 bytes, see ActorDef; Load/SaveActorKindRecord). */
typedef struct ActorKindSave {
    /* 0x00: the colour bytes and their working copies */
    u8 b1C;
    u8 b1D;
    u8 b1E;
    u8 b1F;
    u8 b20;
    u8 b21;
    u8 b26;                      /* 0x06: energy */
    u8 b27;                      /* 0x07: kind */
    /* 0x08: spare lives / shield charges */
    u8 b22;
    u8 b23;
    u16 boostTimer;                     /* 0x0A */
    /* 0x0C: flag words */
    u32 flagsA;
    u32 flagsB;
    u32 activeMask;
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
    /* 0x12C8: saved start position (SavedStartPositionX..Z) */
    s32 startX;
    s32 startY;
    s32 startZ;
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

/* PsyQ calls used by the loading screen (the SDK itself is not part of this repository). */
typedef struct Rect {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rect;      /* PsyQ RECT */

/* PsyQ POLY_F4: flat shaded quad; `len` is the number of words after the tag. */
typedef struct PolyF4 {
    u8 tagPad[3];
    u8 len;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    s16 x3;
    s16 y3;
} PolyF4;

typedef struct MovieDesc {
    u16 fileId;                  /* index into AssetTable (PlayMovieFile builds the path from it) */
    u16 pad02;
    P32(cchar) path;            /* name of the movie file on the disc */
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

typedef s16 (*MovieCb)(void);    /* returns non-zero to stop playback */

typedef void (*DecoderCb)(void);

/* Ordering table + primitive buffer descriptor handed out by AllocOrderingTable. */
typedef struct OtBuf {
    P32(u32) ot;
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
        struct {
            s16 clipX;
            s16 clipY;
            s16 clipW;
            s16 clipH;
        };
        Rect clip;
    };                           /* DRAWENV.clip, the DRAWENV (0x5C bytes) starts here */
    u8 drawPad[0x2A - 0x1C];
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 drawRest[0x70 - 0x30];
    Rect view;                   /* DrawBufferRects for buffer 0 */
    Rect area;                   /* at 0x800720F0 for buffer 0 */
    u8 pad80[0x94 - 0x80];
    u32 slots[8];                /* [4] = primitive buffer (OtBuf), [7] = second OtBuf, all zeroed at init */
    P32(struct_DrawBuf) next;        /* the other buffer */
} DrawBuf;

/* Effect object: a tiny stack machine (stack of 8 values at +0x0C, depth in sp) plus its state. */
typedef struct ScreenFx {
    u8 pad0[0x0C];
    s32 stack[8];
    u32 pad2C;
    u16 sp;                      /* depth of the stack */
    u16 state;                   /* 3 = start, 0x1B..0x1D = running */
    u8 pad34[4];
    P32(u32) noise;                  /* 4 words of per-effect random phase */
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

/* PsyQ POLY_FT4: textured quad. */
typedef struct PolyFT4 {
    u8 tagPad[3];
    u8 len;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    s16 x0;
    s16 y0;
    u8 u0;
    u8 v0;
    u16 clut;
    s16 x1;
    s16 y1;
    u8 u1;
    u8 v1;
    u16 tpage;
    s16 x2;
    s16 y2;
    u8 u2;
    u8 v2;
    u16 pad1E;
    s16 x3;
    s16 y3;
    u8 u3;
    u8 v3;
    u16 pad26;
} PolyFT4;

/* Texture rectangle of a sprite (16 bytes): the four corners u/v, the clut and the texture page. */
typedef struct TexRect {
    u8 u0;
    u8 v0;
    u16 clut;
    u8 u1;
    u8 v1;
    u16 tpage;
    u8 u2;
    u8 v2;
    u16 tpage2;                  /* 0x0A: texture page variant (used by flag 8 particles / second blend mode) */
    u8 u3;
    u8 v3;
    u16 tpage3;                  /* 0x0E: texture page variant */
} TexRect;

typedef char TexRect_size_check[sizeof(TexRect) == 0x10 ? 1 : -1];

struct Actor;

struct MocapObj;

/* One loaded model (0x28 bytes). */
typedef struct ModelEntry {
    u8 flags;                    /* bit 1 = allocated from the heap, 0x1C copied from the header, 0x40 small model */
    u8 level;                    /* generation, see ModelGeneration */
    u16 link;                    /* 0xFFFF = none */
    u8 pad4;
    u8 tag;
    /* 0xFF */
    u8 f6;
    u8 f7;
    P32(void) data;                  /* 8: header data of the model, 0 = not in use */
    P32(void) unk;                   /* 0xC */
    P32(void) verts;                 /* 0x10: vertex data, 0 = not in use */
    P32(void) arr5;                  /* 0x14 */
    P32(void) arr6;                  /* 0x18 */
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

/* A VRAM texture entry (0x24 bytes, the entries of a TexSlot and the picture / palette parts of a MapCtx).
 * The VRAM rectangle (x, y, w, h) comes first, so the entry can be handed to the Rect functions through `rect`. */
typedef struct VramEntry {
    union {
        Rect rect;               /* 0x00: rectangle in VRAM (pixels as the GPU sees them) */
        struct {
            s16 x;
            s16 y;
            s16 w;
            s16 h;
        };
    };
    /* 0x08: position as given to the cell map */
    s16 cellX;
    s16 cellY;
    /* 0x0C: size of the picture in pixels */
    u16 pixW;
    u16 pixH;
    /* 0x10: position inside the texture page (x % 64, y % 256) */
    s16 pageX;
    s16 pageY;
    u16 tpage[4];                /* 0x14: texture page words for the four blend modes */
    u16 clut;                    /* 0x1C */
    u16 slot;                    /* 0x1E: index in the slot table TextureSlotTable */
    u32 state;                   /* 0x20: 0..3 allocated in VRAM, 4/5 slot only, 6 = empty */
} VramEntry;

typedef char VramEntry_size_check[sizeof(VramEntry) == 0x24 ? 1 : -1];

/* One texture set (0x4E0 bytes, ten of them at TextureSets). */
typedef struct TexSlot {
    P32(void) data;                  /* 0x000: loaded texture data, NULL = empty */
    P32(void) data2;                 /* 0x004: copy of data */
    VramEntry entriesA[7];       /* 0x008: the pictures */
    VramEntry entriesB[14];      /* 0x104: the palettes */
    P32(struct_VramEntry) curA;             /* 0x2FC: next free entry of entriesA */
    P32(struct_VramEntry) curB;             /* 0x300: next free entry of entriesB */
    u16 clut[14][16];            /* 0x304: CLUT ids, 16 per palette */
    u16 mode;                    /* 0x4C4: 4 or 8 bit */
    u16 count;                   /* 0x4C6 */
    u16 limit;                   /* 0x4C8 */
    s16 tex[10];                 /* 0x4CA: offset (in 16 byte units) of texture n in data, -1 = none */
    u16 pad4DE;
} TexSlot;

/* Texture loading (continued) */
typedef struct TexRecord {       /* 16 bytes: one texture to place, a list ends with type == 0 */
    u32 x;
    u32 y;
    u32 type;                    /* 4 or 8 bit */
    u32 kind;
} TexRecord;

typedef struct Vec3 {
    s32 x;
    s32 y;
    s32 z;
    s32 pad;
} Vec3;     /* PsyQ VECTOR */

/* A world object (0x6A8 bytes, eight of them at WorldObjects); only the fields used here are known. */
typedef struct RayObj {
    u8 pad0[8];
    s16 visible;                 /* 0x008: cleared at the start of every pass, set for objects with a visible cell */
    u8 pad0A[2];
    u8 data[0x210];              /* 0x00C: handed to the renderer */
    u16 posX;                    /* 0x21C */
    u16 posZ;                    /* 0x21E */
    u8 pad220[8];
    P32(u32) params;                 /* 0x228: table, words 10..15 go to the renderer, must not be NULL */
    u8 pad22C[4];
    u32 cellWords;
    P32(u8) models;                  /* 0x234: table of 12 byte model records */
    u8 pad238[4];
    u32 vertices;
    u32 heights;
    u8 pad244[0x660 - 0x244];
    u32 anims;
    u8 pad664[4];
    u32 colQuads;
    u8 pad66C[0x6A8 - 0x66C];
} RayObj;

/* One of the 3x3 map cells around the camera (0x28 bytes, table MapCells, index 4 is the middle one). */
typedef struct RayCell {
    u16 mapOffset;               /* 0x00: index into the map at OverlayLoadArea, added to MapBaseIndex */
    u16 pad2;
    s32 x;                       /* 0x04: offset of the cell */
    s32 z;                       /* 0x08 */
    P32(u16) listStart;              /* 0x0C: model indices to draw, filled by the ray walker */
    P32(u16) listEnd;                /* 0x10 */
    u32 cellWords;
    P32(struct_RayObj) obj;                 /* 0x18: object of the cell, valid when `present` */
    /* 0x1C: visible part of the cell in 1/32ths (0..0x1F) */
    s16 xLo;
    s16 xHi;
    s16 zLo;
    s16 zHi;
    u16 present;                 /* 0x24: the map has an object for this cell */
    u16 visible;                 /* 0x26: a corner of the view lies in this cell */
} RayCell;

/* Argument block of RenderPolyCommands (only the words set by the ray cone are known). */
typedef struct RenderReq {
    u32 params[6];               /* 0x00: from RayObj.params */
    u32 unused18;
    P32(u8) data;                    /* 0x1C: RayObj.data */
    u32 anims;                    /* 0x20 */
    u32 colQuads;                    /* 0x24 */
    u32 vxy;                    /* 0x28 */
    u32 vz;                    /* 0x2C */
    P32(u8) model;                   /* 0x30: the model record to draw */
    u32 v34;                     /* 0x34: copy of PrimitiveBufferCursor */
    u32 v38;                     /* 0x38: PrimitiveBufferEnd - 0xA00 */
    s16 s3C;
    s16 s3E;                     /* copy of PrimitiveCount */
    union {
        u32 f40;
        s16 s40;
    };
    s16 s44;                     /* 0 or 0x40 */
    s16 pad46;
    u32 mode;                     /* 0xFFFF0480 */
} RenderReq;

/* Frame profiler: one (last, total) pair of root counter 2 samples per section. */
typedef struct ProfTimer {
    u32 last;                    /* start time, then the elapsed time of the last run */
    u32 total;                   /* sum of the elapsed times */
} ProfTimer;

typedef enum ProfSection {
    PROF_LOAD = 0, PROF_MAP_VIEW, PROF_EFFECTS_DRAW, PROF_MAP_UPDATE, PROF_MAIN_LOOP, PROF_UPDATE, PROF_WORLD, PROF_LIGHTS, PROF_SCRIPTS, PROF_VISIBLE, PROF_OBJECTS, PROF_RENDER,
} ProfSection;

/* source/core/memory: heap block header. The blocks form a circular list that starts at the sentinel HeapSentinel. */
typedef struct MemBlk {
    u32 flags;                   /* size in bytes (multiple of 4) | 1 = free */
    u16 age;                     /* cleared when the block is taken, see FreeAgedBlocks */
    u16 pad06;
    P32(struct_MemBlk) next;         /* 0x08 */
    u8 unk0C;                    /* read by GetBlockSize */
} MemBlk;

typedef struct Matrix {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} Matrix;     /* PsyQ MATRIX */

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
    /* 0x00: angles of the two ground speeds */
    s16 speedA;
    s16 speedB;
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
    P32(cstruct_AnimStep) list;        /* 0x14: the running animation list */
    P32(cstruct_MocapHeader) skeleton;   /* 0x018: from SkeletonTable by the first selector */
    u32 skin;                     /* 0x01C: from WeiTable by the second selector */
    s16 vxy[(0x5E8 - 0x20) / 2]; /* 0x20: model vertex x / y pairs (4 bytes per vertex) */
    s16 vz[(0x8CC - 0x5E8) / 2]; /* 0x5E8: vertex z values */
    P32(cstruct_AnimBody) anim;        /* 0x8CC: the running animation, no drawing while NULL */
    Matrix pose[2][32];          /* 0x8D0: the two cached poses (bone matrices) */
    union {
        struct {
            u16 f10D0;
            u16 f10D2;
        };   /* 0x10D0 */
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

/* ---- state of the transition ---- */
typedef void (*FxCallbackFn)(u32 a, u32 b);

P32_DEFINE_F(FxCallbackFn);

typedef void (*TextDrawFn)(int x, int y, const u8 *glyph, const u8 *colour);   /* GlyphDrawCallback: draws one glyph */

typedef void (*MenuInputFn)(void *item, void *menu);

P32_DEFINE_F(MenuInputFn);

/* ---- menus (core/menus.c): a Menu holds MenuItems of 0x1C bytes, each with a table of input handlers ---- */
struct Menu;

struct MenuItem;

typedef void (*MenuFn)(struct Menu *menu);

P32_DEFINE_F(MenuFn);

typedef void (*MenuItemFn)(struct MenuItem *item, struct Menu *menu);

P32_DEFINE_F(MenuItemFn);

typedef void (*MenuItemDrawFn)(s16 *x, s16 *y, struct MenuItem *item, struct Menu *menu);

P32_DEFINE_F(MenuItemDrawFn);

/* One entry of the input table of a menu item (8 bytes, the table ends with a NULL handler). */
typedef struct MenuInput {
    u16 code;                    /* 0x00: kind in the high byte (0 always, 1 pressed, 3 / 4 held ..), pad button index in the low 5 bits */
    u16 pad02;
    P32F(MenuInputFn) fn;              /* 0x04: handler (item, menu) */
} MenuInput;

typedef struct MenuItem {
    u16 flags;                   /* 0x00: 1 = enabled, 4 = selected (only while drawing) */
    /* 0x02: item values (the Batcomputer buttons keep text numbers here) */
    u16 text2;
    u16 text;
    u16 unused06;
    P32(struct_MenuInput) input;            /* 0x08: input table */
    P32F(MenuItemFn) onEnter;          /* 0x0C */
    P32F(MenuItemDrawFn) onDraw;       /* 0x10 */
    s16 arg;                     /* 0x14: argument of the item (the record number in the Batcomputer lists) */
    u8 pad16[6];
} MenuItem;

typedef struct Menu {
    u16 flags;                   /* 0x00: bit 0 = list wraps the other way, bit 5 = the cursor wraps around */
    u8 pad02[2];
    P32(struct_MenuItem) items;             /* 0x04 */
    u16 count;                   /* 0x08 */
    u16 cursor;                  /* 0x0A: selected item in the high byte */
    P32F(MenuFn) onUpdate;             /* 0x0C */
    P32F(MenuFn) onSelect;             /* 0x10 */
    s16 cursorPos;                     /* 0x14: cursor position (counts the frames in CurrentMenu) */
    s16 min;                     /* 0x16 */
    s16 max;                     /* 0x18 */
    u16 defX;                    /* 0x1A */
    u16 defY;                    /* 0x1C */
    u16 fired;                   /* 0x1E: number of handlers that fired in the last RunMenuInput */
    s16 pageMode;                     /* 0x20: page mode of the Batcomputer viewer screens */
    u16 action;                     /* 0x22 */
} Menu;

typedef int (*SoundCtlFn)(int a);

P32_DEFINE_F(SoundCtlFn);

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
    P32(u16) table;                  /* 0xC4: remap table for chunk type '4' */
    MapEntry entries[0x118];     /* 0xC8 */
} MapCtx;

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
    struct {
        u16 key;
        u16 size;
    } ctx[6];   /* 0x6C: key of each context (0xFFFF = none) and the size of its part (PackModelHalfwords) */
} MapHeader;

/* One loaded map block ("unit", 0x4C bytes, five of them at MapUnits). RayObj.params of an object points to
 * the unit the object shows. */
typedef struct MapUnit {
    P32(u8) data;                    /* 0x00: buffer the block was loaded into (AllocMemory'ed), NULL = none */
    P32(cu8) base;              /* 0x04: header of the block, set by the chunk handlers; keys of the six contexts
                                  *       are halfwords at base + 0x6C + 4 * n (0xFFFF = none) */
    s16 id;                      /* 0x08: tile id the block holds, 0 = none */
    u16 priority;                     /* 0x0A: 0x800 when free, else a priority */
    u8 users;                    /* 0x0C: number of objects that show it */
    u8 pad0D[3];
    P32(struct_MapCtx) ctx[6];              /* 0x10: contexts of the block, NULL = none */
    P32(struct_MapCtx) ctx2[6];             /* 0x28: second table (handed to the renderer with the object's params) */
    u8 objs[8];                  /* 0x40: indices of the objects that use it, 0xF = free entry */
    u8 flags;                    /* 0x48: 1 = free, 2 = loading, 4 = in use */
    u8 pad49[3];
} MapUnit;

/* Head, tail and walker cursor of a list of slots (FileSlot.next links). */
typedef struct SlotList {
    P32(struct_FileSlot) head;              /* 0x00 */
    P32(struct_FileSlot) last;              /* 0x04 */
    P32(struct_FileSlot) cur;               /* 0x08: cursor of the walkers (rewound to the previous node when its node is removed) */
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
    /* 0x214: f216 = number of lists in recs */
    u16 classCount;
    u16 listCount;
    u16 width;                    /* 0x218: row length of the table */
    u16 height;                    /* 0x21A */
    /* 0x21C: f218 << 8, f21A << 8 */
    u16 width256;
    u16 height256;
    /* 0x220 */
    u16 animCount;
    u16 colQuadCount;
    u16 lightCount;              /* 0x224: number of light records */
    u8 pad226[2];
    P32(struct_MapUnit) unit;               /* 0x228 (RayObj.params) */
    P32(struct_TileRec) table;       /* 0x22C: 8 byte block records, f218 per row */
    P32(u32) cellWords;              /* 0x230: table of words indexed by cell position (bits 4.. = index of the cell's model records) */
    P32(u8) models;                  /* 0x234: table of 12 byte records */
    P32(struct_EnemyRec) enemies;    /* 0x238: 36 byte enemy spawn records (count: f212) */
    P32(s16) vertices;               /* 0x23C: (x, y) pairs */
    P32(s16) heights;                /* 0x240: z values */
    P32(struct_PathNode) nodes;      /* 0x244: block pointer (header word 0x18): 16 byte path nodes */
    P32(struct_PickupEnt) pickups;   /* 0x248: 20 byte pickup entries (count: MapHeader.numPickups) */
    P32(struct_FsmParams) actors;    /* 0x24C: 28 byte actor records (count: MapHeader.numActors) */
    P32(struct_PlatEnt) plats;       /* 0x250: 20 byte platform entries (count: MapHeader.numPlats) */
    P32(struct_MapTrigger) triggers; /* 0x254: 6 byte trigger entries, indexed by byte 7 of a map tile record */
    P32(struct_CameraViewTable) views;   /* 0x258: camera views of the map object */
    P32(cu16) recs[(0x660 - 0x25C) / 4];   /* 0x25C: counted record lists (u16 count, then 4 byte entries) */
    P32(u8) anims;                    /* 0x660 */
    P32(struct_MapLight) lights;     /* 0x664: 20 byte light records (count: lightCount) */
    P32(u8) colQuads;                    /* 0x668 */
    P32(u8) buffer;                  /* 0x66C: AllocMemory'ed work buffer */
    union {
        SlotList slots;          /* 0x670: the slots that run on this map object */
        u8 req670[0x10];         /* the same memory handed to RunSlotList */
    };
    u8 tableBytes[8];                  /* 0x680 */
    u8 kindOverride[0x20];       /* 0x688: replacement block kinds for the kinds 0x64..0x83 (MAP_KIND_BYTE: base 0x624 + kind) */
} MapObj;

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
    /* 0x08: timers / counters of the mode */
    s16 timer;
    s16 repeats;
    s16 phase;
    s16 period;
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

/* 8 byte block record of the map (MapObj.table, Actor.tile). */
typedef struct TileRec {
    u8 b0;
    u8 b1;
    u8 b2;                       /* 0x02: flags (1 = object on the block, 4 / 8 = floor / ceiling from the overlay) */
    u8 b3;                       /* 0x03: block kind (low 5 bits) and slope direction */
    u8 b4;                       /* 0x04: floor height / 32 */
    u8 b5;                       /* 0x05: ceiling height / 32, 0 = none */
    u8 b6;
    u8 trigger;                  /* 0x07: index into MapObj.triggers, 0 = none */
} TileRec;

typedef char TileRec_size_check[sizeof(TileRec) == 8 ? 1 : -1];

struct Particle;

/* Record of the table ProjectileKinds / ShotDamageRecords (40 bytes); only the fields used so far. */
struct Particle;

typedef u32 (*ParticleFn)(struct Particle *);   /* particle function */

P32_DEFINE_F(ParticleFn);

typedef struct ProjKind {
    union {
        u16 f00;                 /* 0x00 (ShotDamageRecords: index) */
        u32 w00;                 /* ProjectileKinds: state function of the projectile */
    };
    u32 f04;          /* 0x04 */
    P32F(ParticleFn) fn; /* 0x08: particle function of the projectile's particle list */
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
    P32(struct_ScriptRec) script;    /* 0x0C: the combo script of the kind */
    P32(cvoid) padScript;             /* 0x10: handed to InitPadPorts */
    P32(cstruct_ComboRec) combos;   /* 0x14: the combo records of the kind (12 bytes each) */
    u8 pad18[4];
    /* 0x1C: three values (colour?) restored into 0x1F.. at set-up */
    u8 b1C;
    u8 b1D;
    u8 b1E;
    /* 0x1F */
    u8 b1F;
    u8 b20;
    u8 b21;
    /* 0x22: kept over the player set-up */
    u8 b22;
    u8 b23;
    s16 boostTimer;                     /* 0x24 */
    u8 b26;                      /* 0x26: at most 100 */
    u8 b27;                      /* 0x27: kind of the character (0xE = ...) */
    u32 flagsA;                     /* 0x28: flag word (bit 0x80000 = GlobalByteTable[VAR_SCANNER_USES]) */
    /* 0x2C: flag word of the kind (bit 0x100 ...), 0x30 / 0x34: pair moved by ApplyPlayerDamageOrHeal */
    u32 flagsB;
    u32 activeMask;
    u32 storedMask;
    u8 cnt38[0x16];              /* 0x38: counters of the status effects 0x00..0x15 (AddStatusEffect, flags f28) */
    u8 cnt4E[0x12];              /* 0x4E: counters of the second set (flags f2C) */
} ActorDef;

/* The object of an effect / projectile state function (Fsm.obj of the functions in overlay2/actorfx.c, weaponfx.c ...).
 * Only the fields used so far. */
typedef struct FxObj {
    u32 x;          /* 0x00 */
    s32 y;          /* 0x04 */
    u32 z;          /* 0x08 */
    u8 pad0C[4];
    union {
        struct {
        u16 rotX;
        u16 rotY;
        u16 rotZ;
    };
        s16 rot[3];
    };   /* 0x10 */
    u8 pad16[2];
    union {
        struct {
        s16 velX;
        u16 velY;
        s16 velZ;
    };
        s16 vel[3];
    };   /* 0x18 */
    u8 pad1E[2];
    union {
        struct {
        u16 accX;
        u16 accY;
        u16 accZ;
    };
        s16 acc[3];
    };
    u8 pad26[2];
    s16 cell;          /* 0x28 */
    s16 prevCell;          /* 0x2A */
    u32 map;          /* 0x2C */
    u32 tile;          /* 0x30 */
    u32 rec;          /* 0x34 */
    u32 model;          /* 0x38 */
    union {
        struct {
        u16 kind;
        s16 timer;
    };
        u32 w3C;
    };   /* 0x3C */
    union {
        struct {
        u16 f40;
        u16 unused42;
    };
        u32 w40;
    };   /* 0x40 */
    union {
        P32(struct_Actor) target;    /* 0x44: the actor it homes in on / belongs to */
        P32(struct_ProjKind) proj;   /* projectile objects: the kind record (ProjectileKinds entry) */
        u32 w44;                 /* other effect objects keep a table pointer here */
    };
    u32 particles;          /* 0x48 */
    union {
        u8 b4C[4];
        u32 w4C;
    };   /* 0x4C: colour bytes / slot kind list */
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
    /* 0x00: position (bits 15.. = map cell, bits 9..14 = block inside it) */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    /* 0x10: angles (0..0xFFF) */
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    u16 pad16;
    /* 0x18: velocity, rotated by rot into the move */
    s16 velX;
    s16 velY;
    s16 velZ;
    u16 pad1E;
    /* 0x20: extra offset added to the rotated velocity (probably) */
    s16 pushX;
    s16 pushY;
    s16 pushZ;
    u16 pad26;
    s16 cell;                    /* 0x28: map cell index of `map`, -1 = none */
    u16 pad2A;
    P32(struct_MapObj) map;                 /* 0x2C: world object of the cell the actor stands in, NULL = none */
    P32(struct_TileRec) tile;               /* 0x30: record of the map block under the actor */
    /* 0x34: camera look offsets (0x800 = centre), clamped by CameraClamp*; lookY is also read as the move request mode */
    s16 lookX;
    s16 lookY;
    s16 lookZ;
    s16 unused3A;
    s16 turnRate;                     /* 0x3C */
    u16 baseFlags;                /* 0x3E: flags (ActorDef.baseFlags OR-ed in at set-up) */
    u16 slotIdx;          /* 0x40 */
    union {
        u16 kind;
        u8 b42;
    };  /* 0x42: kind of the actor (ActorDef.kind) */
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
        struct {
            u16 stateFlagsLo;
            u16 stateFlagsHi;
        };
    };
    /* 0x5C */
    u8 b5C;
    u8 b5D;
    u8 b5E;
    u8 b5F;
    u32 target;                   /* 0x60: Fsm of the target actor, 0 = none */
    struct ActorDef *def;        /* 0x64 */
    union {
        P32(u16) f68;                /* 0x68: halfword of flags, bit 4 is cleared at reset */
        P32(struct_MocapObj) mocap;  /* the actor's mocap block (the same pointer) */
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
    /* 0x88: cleared / 0xFF at reset */
    u8 b88;
    u8 b89;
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

typedef struct CapeNode {
    s16 x;
    s16 y;
    s16 z;
    s16 w;
} CapeNode;         /* one vertex of the cloth grid (8 bytes) */

typedef struct CapeQuad {
    u16 v[4];                    /* 0x00: vertex indices */
    u16 colour;                  /* 0x08 */
    u8 b0A;                      /* 0x0A */
    u8 b0B;                      /* 0x0B: 4 */
} CapeQuad;                      /* 12 bytes */

/* Vertex indices into the player model tables (the start of the table GetPlayerModelTables returns). */
typedef struct PlayerVertIdx {
    /* 0x00 / 0x02: used instead of 0x34 / 0x3E when the player flag bit 20 is set */
    u16 w00;
    u16 w02;
    u8 pad04[0x34 - 0x04];
    /* 0x34 */
    u16 w34;
    u16 w36;
    u16 w38;
    u16 w3A;
    u16 w3C;
    u16 w3E;
} PlayerVertIdx;

/* The cloth object: an 8 x 7 grid of nodes (row 0 = anchor row) hanging from the parent actor. */
typedef struct CapeObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    /* 0x10: angles */
    u16 rotX;
    u16 rotY;
    u16 rotZ;
    u8 pad16[2];
    /* 0x18: cleared at creation */
    s16 velX;
    s16 velY;
    s16 velZ;
    u8 pad1E[2];
    /* 0x20: cleared at creation */
    s16 pushX;
    s16 pushY;
    s16 pushZ;
    u8 pad26[2];
    /* 0x28: copied from the parent */
    s16 cell;
    s16 prevCell;
    P32(struct_MapObj) map;                 /* 0x2C */
    P32(cu8) tile;               /* 0x30 */
    P32(struct_Actor) parent;               /* 0x34 */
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
    /* 0x00: position */
    s32 x;
    s32 y;
    s32 z;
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
    P32(void) map;                   /* 0x2C: world object of the cell */
    P32(cstruct_TileRec) tile;          /* 0x30: map block record under the vehicle */
    P32(struct_VehicleSub) sub;                 /* 0x34 */
    s16 pitch;                     /* 0x38: pitch */
    u16 yaw;                     /* 0x3A */
    s16 roll;                     /* 0x3C: roll */
    s16 idleStep;                     /* 0x3E */
    /* 0x40 */
    u16 bumpX;
    u16 bumpY;
    u16 bumpZ;
    s16 unused46;                     /* 0x46 */
    union {
        Vec3 pt[9];              /* 0x48: nine side points of the vehicle, 16 bytes each (ComputeVehicleSidePoints) */
        struct {
            u8 pad48[0x4C - 0x48];
            u32 f4C;             /* 0x4C */
            u8 pad50[0x54 - 0x50];
            union {
                struct {
                s16 stickX;
                s16 stickY;
            };
                s32 w54;
            };   /* 0x54 */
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
    /* 0xF8: the two values for fE0 */
    s32 sideLimitA;
    s32 sideLimitB;
    /* 0x100: friction factors */
    s16 frictionA;
    s16 frictionB;
    u8 b104;                     /* 0x104: state */
    u8 b105;                     /* 0x105 */
    s16 dirYaw;                    /* 0x106 */
    u8 b108;                     /* 0x108 */
    /* 0x109 */
    u8 b109;
    u8 b10A;
    u8 b10B;                     /* 0x10B: counter */
    /* 0x10C: block coordinates of a target */
    s32 w10C;
    s32 w110;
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

/* ---- text_8009B620 part 4: map script interpreter (see docs/file_formats/map_scripts.md) ---- */
/* Texture animation record of a map piece (12 bytes, table at piece + 0x660, count at piece + 0x220). */
typedef struct AnimRec {
    u16 script;                  /* 0x00: script number of its loop (>= 0x100 = none) */
    u16 power;                   /* 0x02: >= 0x80 = running */
    u16 uvBase;                  /* 0x04: base uv reference */
    u16 uv;                      /* 0x06: current uv reference */
    P32(Fsm) slot;                   /* 0x08: slot running the loop script, NULL = none */
} AnimRec;

/* Running script, the parameter block (Fsm.obj) of a script slot. */
typedef struct EvScript {
    P32(u16) base;                   /* 0x00: script: u16 count, u16 reserved, count x 4 byte commands */
    P32(u8) pc;                      /* 0x04: current command */
    s16 line;                    /* 0x08: index of the current command */
    s16 cell;                    /* 0x0A: map cell of the piece when started */
    s16 num;                     /* 0x0C: script number */
    u16 pad0E;
    P32(u8) piece;                   /* 0x10: map piece (MapObj) that owns the script */
    s32 pos[3];                  /* 0x14: position handed to the start call */
    u32 debug;                   /* 0x20: "Turn on full debugging" */
    P32(struct_AnimRec) anim;              /* 0x24: animation record of a loop script */
} EvScript;

/* ---- source/core/map.c continued: text_80031BF0 ---- */
typedef struct StartPos {
    s32 x;
    s32 z;
    u16 rot;
} StartPos;      /* start position of a level */

typedef SlotList SlotQueue;

typedef struct FsmParams {
    union {
        u32 w0;                  /* 0x00 */
        P32(struct_FileSlot) slot;          /* the state machine of the record's actor, NULL = none */
    };
    /* 0x04: position inside the map block (low bits) */
    u16 x;
    u16 z;
    u8 b8;                       /* 0x08: effect id */
    u8 b9;                       /* bit 4/5/7 select the behaviour */
    u8 bA;
    u8 bB;
    u8 bC;
    u8 bD;
    u8 bE;
    u8 bF;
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
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    /* 0x10: angles (0x12 = yaw) */
    u16 rotX;
    u16 rotY;
    u16 rotZ;
    u16 pad16;
    /* 0x18: move vector (StartObjectMove) */
    u16 velX;
    u16 velY;
    u16 velZ;
    u16 pad1E;
    /* 0x20: 0x22 = vertical speed of FallingObjectState */
    u16 accX;
    u16 accY;
    u16 accZ;
    u16 pad26;
    s16 cell;                     /* 0x28 */
    s16 prevCell;                     /* 0x2A: index of the cell word in OverlayLoadArea */
    P32(struct_MapObj) map;          /* 0x2C */
    P32(cstruct_TileRec) tile;         /* 0x30: block record under the object */
    P32(struct_FsmParams) params;           /* 0x34 */
    union {
        P32(struct_ModelEntry) model;   /* 0x38 */
        P32(struct_MocapObj) mocap;     /* the special move object keeps the mocap block here */
    };
    u16 flags;                     /* 0x3C: flag bits (PlayerRollState) */
    u16 timer;                     /* 0x3E: timer / target angle / sound slot */
    u16 f40;                     /* 0x40: wait time / turn step / angle */
    u8 pad42[10];
    u32 w4C;                     /* 0x4C: pending argument saved by the reaction */
    u16 savedState;                     /* 0x50: state saved by the reaction */
} MapActor;

/* Tail of a vehicle block that the core reads: halfword 0xF6 (hit points?). */
typedef struct HpObj {
    u8 pad00[0xF6];
    u16 hp;
} HpObj;

/* One entry of the table of running effects (0x2C bytes, RunningEffects, at most 0x28 of them). */
/* Object whose halfwords at 0xAE.. are the extra angles of a moving shape effect (an EnemyObj). */
typedef struct AngledObj {
    u8 pad00[0xAE];
    s16 rot[3];
} AngledObj;

typedef struct SpawnRec {
    P32(struct_Actor) who;           /* 0x00: the object that spawned it */
    P32(struct_ModelEntry) model;    /* 0x04 */
    u32 w08;
    u32 wC;
    u32 w10;
    union {
        u32 w14;
        P32(struct_MocapObj) shape;  /* moving shape effects: the mocap block that is drawn */
    };
    u16 sub[3];                  /* 0x18 */
    u16 pad1E;
    union {
        u32 w20;                 /* 0x20: the object the effect draws (see the Draw*Effect functions) */
        P32(struct_AngledObj) angled;    /* moving shape: object with the extra angles */
        P32(struct_Vehicle) vehicle;     /* rotating part: the vehicle */
        P32(struct_CapeObj) cape;        /* shape polygons: the cloth */
    };
    u16 h24;
    u16 h26;
    u32 fn;                      /* 0x28: state function of the effect */
} SpawnRec;

struct MapRect;

typedef struct Ovl1SVec {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} Ovl1SVec;   /* PsyQ SVECTOR (used by the GTE prototypes) */

GVAR(u8, StandardMovieDesc, []);
GVAR(u8, MovieDescState7A, []);
GVAR(u8, MovieDescState7B, []);
GVAR(u8, MovieDescState8, []);
/* The next four lie outside gp range: array form keeps the compiler from putting them in sdata; use [0]. */
GVAR(u8, AreaVariant, []);
GVAR(u8, EffectModeBits, []);
GVAR(const u8, DirectionByteTable, []);   /* 8 byte direction lookup table */
GVAR(u32, GameSlotQueue, []);
GVAR(P32(struct_MainScene), CurrentScene, []);   /* [0]: current scene object (outside gp range, see above) */
/* source/core/loadscr.c */
GVAR(char, LoadscrSourceName, []);        /* "source/core/loadscr.c" */
GVAR(Rect, DrawBufferRects, []);        /* [2] draw buffers, 0xB8 bytes apart; only the display rectangle is known */
GVAR(u16, LoadingScreenFileIds, []);         /* file id of the loading screen, by AreaVariant / by the id's high nibble */
GVAR(char, LoadingScreenNameFormat, []);        /* "LE%c%d" */
GVAR(char, Lod0Name, []);        /* "LOD0" */
GVAR(char, PapFormat, []);        /* "PAP%d" */
GVAR(u16, LoadingScreenInfo, []);         /* loading screen description by id: low byte = number, bits 8..11 = file */
GVAR(u16, LoadingTarget, []);         /* both lie outside gp range: array form, use [0] */
GVAR(u16, LoadingBarCounter, []);
GVAR(u16, LoadScreenFileLow, []);
GVAR(u16, LoadScreenFileHigh, []);
GVAR(u32, GameStateFlags, []);

/* source/core/movie.c */
GVAR(char, MovieSourceName, []);        /* "source/core/movie.c" */
GVAR(P32(void), MovieWorkBuffer);         /* work buffer of the movie player (0x11000 bytes), NULL when idle */
GVAR(u16, MovieStopCode, []);         /* [0]: stop code to report when the abort callback fires (outside gp range, use [0]) */
GVAR(MovieState, CurrentMovieState);
GVAR(MovieCtx, MovieContext);
GVAR(char, MoviePathFormat, []);         /* movie path format */
GVAR(Rect, SecondDrawBuffer, []);        /* second draw buffer */
GVAR(u32, StCdIntrFlag, []);       /* outside gp range, use [0] */

/* source/core/psx.c */
GVAR(char, PsxSourceName, []);        /* "source/core/psx.c" */
GVAR(DrawBuf, DisplayBuffers, [2]);
GVAR(P32(struct_DrawBuf), DisplayedBuffer);      /* buffer on screen */
GVAR(P32(struct_DrawBuf), DrawingBuffer);      /* buffer drawn into */
GVAR(u32, CurrentOrderingTable);
GVAR(u32, OtBufferSlot);
GVAR(u32, PrimitiveBufferCursor);
GVAR(u32, PrimitiveBufferEnd);
GVAR(u32, PrimitiveCount);
GVAR(u32, MaxPrimitiveCount);

GVAR(u16, LastFramePrimCount);           /* primitive count of the last frame */
/* source/core/screenfx.c */
GVAR(char, ScreenfxSourceName, []);        /* "source/core/screenfx.c" */
GVAR(char, AssertFormat, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(char, AssertFormatNl, []);        /* "%s" nl */
GVAR(s16, SineTable, []);         /* 4096 entries, a wave (sine-like) table */
GVAR(u16, LevelValueLimits, []);         /* limit by level */
GVAR(u16, GradientEffectFlags);           /* flags, bit 1 is cleared when the effect hits its lower end */
GVAR(u8, CurrentLevelNumber, []);          /* outside gp range, use [0] */
/* source/core/models.c */
GVAR(char, ModelsSourceName, []);        /* "source/core/models.c" */
GVAR(IList, ModelList, []);       /* model list; [0].slots maps a model number to an index into ModelEntryTable (outside gp range, use [0]) */
GVAR(struct ModelEntry **, ModelEntryTable, []);   /* entries by index, [0] */
GVAR(P32(struct_ModelEntry), ModelEntryPool);      /* pool of preallocated entries (0x28 bytes each), NULL = allocate */
GVAR(u16, ModelGeneration);           /* generation counter written to new entries */
GVAR(IffChunkDef, LevelIffHandlers2, []);
GVAR(IffChunkDef, LevelIffHandlers, []); /* IFF handler tables */
/* source/core/textures.c */
GVAR(char, TexturesSourceName, []);        /* "source/core/textures.c" */
GVAR(char, BadTextureLetterMsg, []);
GVAR(char, BadTextureLetterMsg2, []); /* messages of the bad texture letter assert */
GVAR(TexSlot, TextureSets, []);     /* outside gp range */
GVAR(char, TpgFormat, []);        /* "TPG%d" */
GVAR(char, DefaultTexturePageName, []);        /* 4 chars + a 5th byte at DefaultTexturePageNameLast: default texture page name */
GVAR(u8, DefaultTexturePageNameLast);
GVAR(u16, TextureListKinds, []);         /* kinds of texture lists handled by TextureHandler */
GVAR(u16, TextureRecords16, []);         /* 16 entries of 4 u16 (x, y, type, kind) */
GVAR(u32, TextureFileId, []);         /* file id of the texture file (outside gp range, use [0]) */
GVAR(u16, TexturesPlacedKind1, []);
GVAR(u16, TexturesPlacedKind4, []);
GVAR(u16, TexturesPlacedKind3, []);
GVAR(u16, TexturesPlacedKind9, []); /* number of textures per kind */
GVAR(IffChunkDef, TextureHandlerTable, []);          /* IFF handler table of a texture file */

GVAR(char, TextureOverflowFormat, []);        /* texture overflow message: name, count, used, limit */

/* source/core/RayCone.c */
GVAR(char, RayConeSourceName, []);        /* "source/core/RayCone.c" */
GVAR(RayObj, WorldObjects, []);      /* [8] */
GVAR(RayCell, MapCells, []);     /* [9] */
GVAR(s16, CameraRotation, []);         /* camera rotation (SVECTOR), [1] = yaw */
GVAR(s16, CameraPosition, []);         /* camera position x, y, z (s16 each) */
GVAR(s16, CameraRotation2, []);         /* second rotation */
GVAR(P32(u16), ViewAngleTable);          /* angle table: pairs (angle, scale), a pair with angle <= 0 ends it, one more scale follows */
GVAR(u16, RayLengthScale);           /* ray length scale */
GVAR(u16, MapBaseIndex);           /* base index into the map */
GVAR(s16, HalfViewAngle);           /* half of the view angle */
GVAR(s32, ViewDistance);           /* view distance */
GVAR(P32(u8), ModelIndexLists);           /* 9 * 0x800 bytes of model index lists */
GVAR(s32, ViewBoundsX, [4]);        /* x of the 4 corners of the bounding box of the view */
GVAR(s32, ViewBoundsZ, [4]);        /* z of the corners */
GVAR(u8, DefaultCameraMatrix, []);
GVAR(u8, CameraTranslation, []);
GVAR(u8, CameraScaleVector, []); /* MATRIX, VECTOR (translation result), scale VECTOR */
GVAR(ProfTimer, RootCounterSamples, []);
GVAR(P32(u8), CameraObjects, []);         /* [0]: object with a u16 at 0x88 */
GVAR(MemBlk, HeapSentinel);
/* source/mocap/mocap.c */
GVAR(char, MocapSourceName, []);        /* "source/mocap/mocap.c" */
GVAR(u32, SkeletonTable, []);
GVAR(u32, WeiTable, []); /* values by selector byte */
GVAR(s32, ScaleVectors, []);         /* scale vectors, 3 words each */
GVAR(u16, TimeCounterB);
GVAR(u16, TimeCounterA); /* time counters */

/* source/mocap/bsf_bmc.c */
GVAR(char, BsfBmcSourceName, []);        /* "source/mocap/bsf_bmc.c" */
GVAR(s16, FollowGlobalMotion);
GVAR(u32, LastGlobalPosX);
GVAR(u32, LastGlobalPosY);
/* source/core/RayCone.c (continued): walking rays over the tiles of the cells */
GVAR(u16, MiddleCellColumn);
GVAR(u16, MiddleCellRow); /* column / row of the middle cell in the map */
/* text_80028E08: small math and state helpers */
GVAR(u8, MocapComboState);
GVAR(MocapObj, ActorTable, []);          /* six objects */
GVAR(P32F(FxCallbackFn), TransitionStartCallback);  /* run once when the transition is started, then cleared */
GVAR(u32, TransitionArg0);
GVAR(u32, TransitionArg1); /* the arguments for it */
GVAR(s32, ScreenZoom);           /* zoom: 512 = picture at full size */
GVAR(s32, ZoomDirection);           /* zoom direction: <0 shrinking, >0 growing */
GVAR(s32, TransitionDelay);           /* frames to wait before the transition starts to move */
GVAR(u16, TransitionRunning);           /* non-zero while the transition runs */
GVAR(u16, TransitionStarted);           /* 1 = started */
GVAR(P32(void), EffectSlotList, []);       /* [0]: list the file slots are appended to */
GVAR(P32F(SoundCtlFn), SoundControlFunctions, [4]);
extern void (*IdleHook)(void);
GVAR(char, InControllerPort1Text, []);
GVAR(MapCtx, MapContexts, []);      /* [6] */
GVAR(MapUnit, MapUnits, []);     /* [5] */
GVAR_FAR(ActorDef, ActorKindTable, []);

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
void DrawMessageBox(int flag);
s16 GetCameraYawSpeed(void);
int GetVehicleMode(void);                         /* overlay function */
void _bu_init(void);
void DrawObjectShadow(struct Actor *who, struct MocapObj *shape);
/* CD audio (XA / CDDA) layer, text_8003FF00.c; PsyQ CD calls */
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);
void SetMusicVolume(u16 volume);
void StopXaStreamNow(void);
void PlayXaChannel(int n);
int SetupSong(int song, int mode, int flag, u8 vol);
void RunCurrentMenuInput(void);
void InsertSlotAtFront(void *list, void *node);
void AppendSlot(u32 queue, void *slot);
void DrawMessageBox(int a);
void ChangeSpawnKindWithFade(int type);

void PlaySoundAtPosition(const s32 *pos, int sound);
int CountdownState(Fsm *f, MapActor *obj, FsmParams *p, MapActor *obj2, u32 timer, u32 flag);

void ResetActorRecordState(void *a);

void ClearPlayerStartPoint(void);
struct SpawnRec *StartEffect(void *who, int kind);
/* source/core/models.c neighbours: model records, spawn helpers (text_8003B1C0.c) */
struct SpawnRec *StartModelEffect(u8 *who, u32 kind, u32 arg);
struct SpawnRec *StartModelEffectThunk(u32 unused, u8 *who, u32 kind, u32 arg);
void StartObjectModelEffect(Fsm *f, void *obj, void *obj2, s16 *offset);
void MarkModelCells(int model, TileRec *cell, void *obj, int a);
void SetupModelPlacement(int model, void *obj);

#include "data_types.h"

/* SDK / libc prototypes (the platform boundary); needs the types above. */
#include "platform.h"

#endif
