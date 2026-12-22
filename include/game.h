#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "pad_types.h"
#include "vars.h"

/* ---- object views ------------------------------------------------------------------------------------------
 * The data block of a slot is read through several structures. To keep the shared fields at one offset, every four byte
 * slot where some view holds a pointer is pointer wide in all of them; OBJ_WIDE(n) pads n such slots (nothing where
 * pointers are four bytes). The views are packed to 4 so that no alignment padding moves a field. Check with
 * tools/obj_layout.py. */
#define OBJ_PASTE2(a, b) a##b
#define OBJ_PASTE(a, b) OBJ_PASTE2(a, b)
#define OBJ_WIDE(n) u8 OBJ_PASTE(widePad, __COUNTER__)[(n) * (sizeof(void *) - 4)]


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
        DebugPrintf(DebugFileLineFormat, (file), (line)); \
        printf((fmt1), DebugAssertTitle); \
        printf((fmt2), DebugFileLineFormat, (file), (line)); \
        PLAT_TRAP(); \
        DebugPause(); \
    } while (0)

/* Same with a message (used by ifffile.c). */
#define CORE_ASSERT_MSG_FAIL(fmt1, fmt2, msg, file, line) \
    do { \
        DebugPrintf(DebugMessageFormat, (msg)); \
        DebugPrintf(DebugFileLineFormat, (file), (line)); \
        printf((fmt1), DebugAssertTitle, (msg)); \
        printf((fmt2), DebugFileLineFormat, (file), (line)); \
        PLAT_TRAP(); \
        DebugPause(); \
    } while (0)

/* Named entries in the shared text table. */
#define HintLeftRightTextA (TextStrings[0x8])
#define HintLeftRightTextB (TextStrings[0x9])
#define EmptySlotText (TextStrings[0xA])
#define CardSlot1StatusText (TextStrings[0xB])
#define CardSlot2StatusText (TextStrings[0xC])
#define CardSlotLabelFormat (TextStrings[0xD])
#define SystemMessageStrings (&TextStrings[0xE])
#define CardLabelText (TextStrings[0x1A])
#define NoControllerText (TextStrings[0x1B])
#define DemoText (TextStrings[0x1C])
#define PauseText (TextStrings[0x1D])
#define FooterTitleText (TextStrings[0x31])
#define SecondMessageLine (TextStrings[0x32])
#define OptionEntry0Text (TextStrings[0x34])
#define OptionEntry1Text (TextStrings[0x35])
#define OptionEntry3Text (TextStrings[0x37])
#define HintTriangleLabel (TextStrings[0x3C])
#define HintCircleLabel (TextStrings[0x3D])
#define HintSquareLabel (TextStrings[0x3E])
#define HintCrossLabel (TextStrings[0x3F])
#define HintTriangleText (TextStrings[0x41])
#define HintCrossText (TextStrings[0x46])
#define HintUpText (TextStrings[0x47])
#define HintDownText (TextStrings[0x48])
#define OptionsItemText (TextStrings[0x58])
#define OptionsHintText (TextStrings[0x69])
#define OptionsPageTitleText (TextStrings[0x6A])
#define CardMessageLine1 (TextStrings[0x6B])
#define CardMessageLine2 (TextStrings[0x6C])
#define CardMessageLine3 (TextStrings[0x6D])
#define CardMessageLine4 (TextStrings[0x6E])
#define CardMessageLine5 (TextStrings[0x6F])
#define CardResultOtherFormat (TextStrings[0x70])
#define CardResult1Format (TextStrings[0x71])
#define CardResult0Format (TextStrings[0x72])
#define CardAbsentFormat (TextStrings[0x73])
#define CardPromptText (TextStrings[0x74])
#define CardFlaggedFormat (TextStrings[0x75])
#define ValueLabelText (TextStrings[0x83])
#define OptionalValueText (TextStrings[0x84])
#define PaneTitleTextA (TextStrings[0x88])
#define PaneTitleText1 (TextStrings[0x89])
#define PaneTitleText0 (TextStrings[0x8A])
#define GadgetMsgB (TextStrings[0x90])
#define GadgetMsgA (TextStrings[0x91])
#define GadgetMsgFooter (TextStrings[0x93])
#define GadgetMsgLine1 (TextStrings[0x94])
#define GadgetMsgLine2 (TextStrings[0x95])
#define HintLeftRightText (TextStrings[0x96])

/* The OVERLAY4 and OVERLAY6 load areas within the shared overlay buffer. */
#ifdef PLATFORM_PC
#define OVERLAY_AREA_6 NULL   /* the host reads the file into a temporary buffer (LoadEntryToBuffer) */
#define OVERLAY_AREA_4 NULL
#define OVERLAY_AREA_5 NULL
#else
#define OVERLAY_AREA_6 (OverlayLoadArea + 0x7000)
#define OVERLAY_AREA_4 (OverlayLoadArea + 0xE000)
#define OVERLAY_AREA_5 OverlayLoadArea
#endif

/* A loaded message file and its range in a string table. */
typedef struct StringSlot {
    void *buffer;                 /* NULL when free */
    const char **strings;
    struct AssetEntry *asset;
    u16 generation;
    u16 start;
    u16 count;
    s8 kind;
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
struct ModelEntry;

typedef struct IList {
    u16 size;                   /* bytes in `slots` */
    u8 count;                   /* ids go from 1 to count */
    u8 cursor;
    u8 *slots;
    struct ModelEntry **entries;
} IList;

/* Returns non-zero (low 16 bits) when `id` is acceptable. */
typedef u32 (*ModelsTestFn)(IList *list, int id, struct ModelEntry **entry);

/* Called by ReleaseIdListEntry with the list and the id that is being released; the result is ignored. */
typedef void (*ModelsFreeFn)(IList *list, int id);

/* Called by InitIdList once for every index 0..count-1. */
typedef void (*IListInitFn)(IList *list, int index);

typedef void (*OverlayFn)(void);

/* A file on the disc as the asset loaders see it. */
typedef struct AssetEntry {
    const char *id;
    u32 size;                    /* bytes */
    u8 *buffer;                  /* Loaded file or directory data. */
    u8 pos[4];                   /* CD position bytes, handed to the CD loader as they are */
    u16 flags;                   /* bit 0 = loaded */
} AssetEntry;

typedef struct OverlayDesc {
    u8 *address;
    AssetEntry *request;
    OverlayFn init;
    OverlayFn exit;
    s16 id;
} OverlayDesc;

struct FileSlot;
typedef int (*FileSlotFn)(struct FileSlot *);

/* Entry of the state stack of a state machine slot. */
typedef union StateStack {
    struct {
        u16 value;
        u16 pad;
    };
    u32 word;
    s32 signedWord;
} StateStack;

/* A task or actor state machine and its associated object or request. */
typedef struct FileSlot {
    struct FileSlot *next;
    struct FileSlot *prev;
    FileSlotFn callback;
    StateStack stack[9];
    u16 sp;
    u16 state;
    u16 pool;                    /* 0x10 | pool index for a pooled slot */
    u16 flags;                   /* Low byte kept, high byte is the priority class. */
    union {
        u8 *obj;
        void *request;
    };
#ifndef BAT_ORIGINAL_LAYOUT
    FileSlotFn savedCallback;   /* Callback suspended by an actor reaction. */
#endif
} FileSlot;
ORIG_SIZE(FileSlot, 0x3C);

/* The callback an actor reaction suspended. The original keeps it in the actor object (MapActor, offset 0x4C). */
#ifdef BAT_ORIGINAL_LAYOUT
typedef FileSlotFn __attribute__((may_alias)) SavedCallbackRef;
#define SAVED_CALLBACK(f) (*(SavedCallbackRef *)((u8 *)(f)->obj + 0x4C))
#else
#define SAVED_CALLBACK(f) ((f)->savedCallback)
#endif

typedef FileSlot Fsm;


typedef void (*FileCb)(void);

/* Returns non-zero (low 16 bits) to stop the walk. */
typedef int (*IffHandler)(const u8 *data, const char *id, u32 size, void *arg);

typedef struct IffChunkDef {
    const char *name;           /* Four characters, '?' matches any character. */
    IffHandler handler;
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
GVAR(const char *, TextStrings, [176]);
GVAR(const char **, TextStringTable);
GVAR(StringSlot, MessageSlotTable, [4]);
GVAR(u8, SavedSelection);
/* source/core/strings.c: message state, small data */
GVAR(u16, MessageFramesLeft);           /* frames left to show the current message (0 = none) */
GVAR(const char *, CurrentMessageString);   /* the displayed message, if any */
GVAR(u16, MessageSerial);           /* value of NextMessageSerial() taken by LoadMessageStrings */
GVAR(s16, ActiveMessageId);           /* id of the current message, -1 = none */
/* Outside gp range: array form. */
GVAR(u8, MessageShowCounts, []);          /* 8 counters (how often message 0..7 may still be shown, 0xFF = always) */
GVAR(const char *, MessageStringTable, [64]);         /* message strings by id (addresses); also the buffer LoadMessageStrings loads */
/* source/core/ilist.c */
GVAR(char, IlistSourceName, []);       /* "source/core/ilist.c" */
/* Debug text: these words hold pointers to constant strings. */
GVAR(char, DebugLineFormat, []);     /* "%s" + newline */
GVAR(const char *, DebugAssertTitle);    /* -> "-Assert failed-" */
GVAR(const char *, DebugFatalTitle);     /* -> "-Fatal Error-" */
GVAR(const char *, DebugMessageFormat);     /* -> "Fail: %s" */
GVAR(const char *, DebugFileLineFormat);    /* -> "%s, line: %d" */
/* source/core/menus.c */
GVAR(char, MenusNestedMsg, []);        /* "Menus nested too deeply" */
GVAR(char, MenusSourceName, []);        /* "source/core/menus.c" */
GVAR(char, MenuStackEmptyMsg, []);        /* "Menu stack empty" */
GVAR(s16, MenuDepth);

/* source/core/overlay.c */
GVAR(char, OverlaySourceName, []);        /* "source/core/overlay.c" */
GVAR(char, AssertFormat2, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(struct OverlayDesc *, CurrentOverlay);

/* source/core/mcdfile.c, source/core/fileiocd.c */

GVAR(char, McdBufferAllocFailFormat, []);        /* format printed when a memory card buffer cannot be allocated */
GVAR(char, McdFileSourceName, []);        /* "source/core/mcdfile.c" */
GVAR(char, AssertFormat4, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(char, StringLineFormat, []);        /* "%s" + newline (own copy of mcdfile.c) */
GVAR(u16, AssetDebugFlags);           /* debug flags, bit 1 = print memory statistics */
GVAR(const char *, LoadMessageFormat);   /* format of the load message (gp) */
GVAR(char, AssetLoadedFormat, []);        /* "%s ... " debug print of a loaded asset */
GVAR(u16, CardNameCharTable, []);         /* character value table of the memory card file names */
GVAR(char, FileioCdSourceName, []);        /* "source/core/fileiocd.c" */
GVAR(char, AssertFormat5, []);        /* "%s" nl "%s, %ld" nl nl */
GVAR(char, AssertFormatNl2, []);        /* "%s" + newline (own copy of fileiocd.c) */
GVAR(u32, CdLoadState);
GVAR(void *, CdLoadDest);
GVAR(u32, CdLoadSectors);
GVAR(u8, CdLoadPos, [4]);
/* libc and small helpers */

/* source/core/fileio.c */
GVAR(char, FileioSourceName, []);        /* "source/core/fileio.c" */
GVAR(AssetEntry, AssetTable, [131]); /* Indexed by file id. */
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
#ifndef PLATFORM_PC
#define HEAP_TOP_ADDRESS (((HeapAreaEnd - HeapAreaStart) | 0x80000000))
#endif
/* Takes the next primitive of the given type from the primitive buffer. */
#define PRIM_TAKE(p, type)     do {         (p) = (type *)PrimitiveBufferCursor;         PrimitiveBufferCursor += sizeof(type);         PrimitiveCount++;     } while (0)

/* Hooks the primitive into the first slot of the ordering table at CurrentOrderingTable (same as PsyQ addPrim). */
#define PRIM_LINK(p) \
    do { \
        u32 *ot_ = CurrentOrderingTable; \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | OtAddress(p); \
    } while (0)

/* Hooks the primitive into the ordering table entry `ot` (same as PsyQ addPrim). */
#define PRIM_LINK_AT(p, ot) \
    do { \
        u32 *ot_ = (u32 *)(ot); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | OtAddress(p); \
    } while (0)

/* Copies the four corners' u/v + clut + tpage of a texture rectangle into a textured quad (the pad halfwords are 0). */
#define FT4_TEX(p, t)      do {         (p)->u0 = (t)->u0; (p)->v0 = (t)->v0; (p)->clut = (t)->clut;         (p)->u1 = (t)->u1; (p)->v1 = (t)->v1; (p)->tpage = (t)->tpage;         (p)->u2 = (t)->u2; (p)->v2 = (t)->v2; (p)->pad1E = 0;         (p)->u3 = (t)->u3; (p)->v3 = (t)->v3; (p)->pad26 = 0;     } while (0)
#define MODEL_ENTRY_CAPACITY 176

#define MAP_OBJ(i) (&WorldObjects[i])
/* The model records of the cell of the map object `o` at the world position (x, z) (the cell word holds the record index in bits 4..16, records are 12 byte units). */
#define MAP_CELL_MODELS(o, x, z) \
    ((CellModelRec *)((o)->models + (((o)->cellWords[(((z) >> 5) & 0x3E0) + (((x) >> 10) & 0x1F)] >> 4) & 0x1FFF) * 12))
/* The header of the block a map object shows (MapObj -> unit -> base). */
#define MAP_HEADER(m) ((const MapHeader *)(m)->unit->base)
#define VEH_F114(v) (*(u32 *)&(v)->lastCell)
#define MAP_UNIT_OF_OBJ(i) (MAP_OBJ(i)->unit)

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

/* Fixed-width movie metadata from the overlay files. */
typedef struct MovieDesc {
    u16 fileId;                  /* index into AssetTable (PlayMovieFile builds the path from it) */
    u16 pad02;
#ifdef BAT_ORIGINAL_LAYOUT
    const char *path;            /* 0x04: zero on disc; PlayMovieFile puts the file name here */
#else
    u32 reservedPath;            /* Zero on disc. The runtime path is passed separately. */
#endif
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
    u32 *inBuf[2];
    u32 *outBuf[2];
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
    u32 *ot;
    u32 length;
    u8 *primStart;
    u8 *primCursor;
    u8 *primEnd;
    u32 flags;                   /* 4 = has a table, 2 = has a primitive area */
} OtBuf;

/* One of the two display buffers, with the GPU environments at the start. */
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
    Rect view;
    Rect area;
    u8 pad80[0x94 - 0x80];
    OtBuf *slots[8];             /* Main table at index 4, transition table at index 7. */
    struct DrawBuf *next;
} DrawBuf;

#pragma pack(push, 4)
typedef struct LevelInfo {
    s32 x;                       /* 0x00 */
    u32 pad4;
    s32 z;                       /* 0x08 */
    u8 padC[0x1C];
    s16 cell;                     /* 0x28: map cell index */
    u8 pad2A[0x22];
    OBJ_WIDE(7);
    void *paused;                   /* non-zero while the level has the game paused or running a cutscene (music stays) */
    u8 pad50[8];
    OBJ_WIDE(1);
    u32 flags;                     /* bit 1 = the gradient background effect is allowed */
    OBJ_WIDE(1);
} LevelInfo;
#pragma pack(pop)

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

/* Runtime view of a loaded model and its data arrays. */
typedef struct ModelEntry {
    u8 flags;                    /* bit 1 = allocated from the heap, 0x1C copied from the header, 0x40 small model */
    u8 level;                    /* generation, see ModelGeneration */
    u16 link;                    /* 0xFFFF = none */
    u8 pad4;
    u8 tag;
    /* 0xFF */
    u8 f6;
    u8 f7;
    void *data;
    void *unk;
    void *verts;
    void *arr5;
    void *arr6;
    s16 bound[6];                /* The last three bounds are negated. */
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
    void *data;                  /* 0x000: loaded texture data, NULL = empty */
    void *data2;                 /* 0x004: copy of data */
    VramEntry entriesA[7];       /* 0x008: the pictures */
    VramEntry entriesB[14];      /* 0x104: the palettes */
    struct VramEntry *curA;             /* 0x2FC: next free entry of entriesA */
    struct VramEntry *curB;             /* 0x300: next free entry of entriesB */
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

/* One of the nine cells in the camera's view, with the middle cell at index 4. */
typedef struct RayCell {
    u16 mapOffset;               /* Cell index relative to MapBaseIndex. */
    s32 x;
    s32 z;
    u16 *listStart;              /* Model indices collected by the ray walker. */
    u16 *listEnd;
    u32 *cellWords;
    struct MapObj *obj;
    s16 xLo;
    s16 xHi;
    s16 zLo;
    s16 zHi;
    u16 present;
    u16 visible;
} RayCell;

/* Polygon commands and the data needed for one renderer pass. */
typedef struct RenderReq {
    const void *uvPages[7];
    const void *colors;
    const void *textures;
    const void *colorIndices;
    const void *vertices;
    const void *heights;
    void *commands;
    u8 *primitive;
    const u8 *primitiveEnd;
    s16 zOffset;
    s16 primitiveCount;
    u16 uvOffset;                /* 0x40 */
    u16 pad42;
    u16 minDepth;                /* 0x44 */
    u16 pad46;
    u32 mode;                    /* 0x48 */
} RenderReq;
ORIG_OFFSET(RenderReq, minDepth, 0x44);
ORIG_OFFSET(RenderReq, mode, 0x48);
ORIG_SIZE(RenderReq, 0x4C);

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
    struct MemBlk *next;         /* 0x08 */
    u8 unk0C;                    /* read by GetBlockSize */
#ifdef PLATFORM_PC
    struct MemBlk *prev;         /* host heap: every block is its own allocation, the list is doubly linked */
#endif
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
struct SkinData;

/* Runtime animation and skinning state for a motion-captured character. */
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
    const AnimStep *list;
    const struct MocapHeader *skeleton;
    const struct SkinData *skin;
    s16 vxy[(0x5E8 - 0x20) / 2]; /* 0x20: model vertex x / y pairs (4 bytes per vertex) */
    s16 vz[(0x8CC - 0x5E8) / 2]; /* 0x5E8: vertex z values */
    const AnimBody *anim;        /* The running animation, or NULL when idle. */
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


typedef s16 (*TextDrawFn)(int x, int y, const TexRect *glyph, const u8 *colour);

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
    /* 0x02: item values (the Batcomputer buttons keep text numbers here) */
    u16 text2;
    u16 text;
    u16 unused06;
    struct MenuInput *input;            /* 0x08: input table */
    MenuItemFn onEnter;          /* 0x0C */
    MenuItemDrawFn onDraw;       /* 0x10 */
    s16 arg;                     /* 0x14: argument of the item (the record number in the Batcomputer lists) */
    s16 value;                   /* 0x16: value shown by the HUD lists */
    u16 frame;                   /* 0x18: frame counter of the selected entry */
    u8 pad1A[2];
} MenuItem;

typedef struct Menu {
    u16 flags;                   /* 0x00: bit 0 = list wraps the other way, bit 5 = the cursor wraps around */
    u8 pad02[2];
    struct MenuItem *items;             /* 0x04 */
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

GVAR(Menu *, CurrentMenu);
GVAR(Menu *, MenuStack, []);        /* 6 entries */
Menu *GetCurrentMenu(void);
Menu *SetCurrentMenu(Menu *menu);
void SetOnlyMenu(Menu *menu);
void PushMenu(const void *unused, Menu *menu);
void SelectFirstListEntry(Menu *l);
void DrawMenu(Menu *menu, int x, int y);

typedef int (*SoundCtlFn)(int a);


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

/* Runtime state for a map texture context. */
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
    u16 *table;                  /* Remap table for chunk type '4' */
    MapEntry entries[0x118];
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

/* A loaded map unit and the contexts that supply its textures. */
typedef struct MapUnit {
    u8 *data;
    const u8 *base;             /* Geometry chunk within data. */
    s16 id;
    u16 priority;
    u8 users;
    u8 pad0D[3];
    MapCtx *ctx[6];
    const MapEntry *ctx2[6];   /* Texture pages passed to the renderer. */
    u8 objs[8];                /* Object indices, 0xF marks an empty entry. */
    u8 flags;                  /* 1 = free, 2 = loading, 4 = in use. */
    u8 pad49[3];
} MapUnit;

/* Head, tail and walker cursor of a list of slots (FileSlot.next links). */
typedef struct SlotList {
    FileSlot *head;
    FileSlot *last;
    FileSlot *cur;               /* Rewound to the previous node when its node is removed. */
    s32 count;
} SlotList;

/* A world object shared by the map loader and renderer. */
/* The records of a map file that have a state machine at run time. The file keeps four bytes for it; the pointer itself
 * lives in MapObj.recordSlots, one per record. Use the *_SLOT macros. */
enum { MAP_REC_ENEMY, MAP_REC_PICKUP, MAP_REC_ACTOR, MAP_REC_PLAT, MAP_REC_ANIM, MAP_REC_KINDS };
#define MAP_REC_MAX 256          /* records of one kind in a map (the disc maps have at most 165) */

typedef struct MapObj {
    s16 priority;                     /* 0x00: 0x800 when idle, else 0 or 2 */
    s16 cell;                     /* 0x02: index of the map cell it stands on (0xFFF = none) */
    u16 free;                     /* 0x04 */
    u16 loading;                     /* 0x06: 1 = being set up */
    s16 visible;
    u8 pad0A[2];
    u8 lightCol[(0x20C - 0x0C) / 4][4];   /* 0x0C: current colour (rgb + pad) of every light record */
    u8 *colourEntry; /* Entry in MapColourTable. */
    u16 nodeCount;               /* number of path nodes (MapObj.nodes) */
    u16 enemyCount;
    u16 classCount;
    u16 listCount;
    u16 width;                    /* row length of the table */
    u16 height;
    u16 width256;
    u16 height256;
    u16 animCount;
    u16 colQuadCount;
    u16 lightCount;              /* number of light records */
    u8 pad226[2];
    MapUnit *unit;
    struct TileRec *table; /* 8 byte block records, f218 per row */
    u32 *cellWords; /* table of words indexed by cell position (bits 4.. = index of the cell's model records) */
    u8 *models; /* table of 12 byte records */
    struct EnemyRec *enemies; /* 36 byte enemy spawn records (count: f212) */
    s16 *vertices; /* (x, y) pairs */
    s16 *heights; /* z values */
    struct PathNode *nodes; /* block pointer (header word 0x18): 16 byte path nodes */
    struct PickupEnt *pickups; /* 20 byte pickup entries (count: MapHeader.numPickups) */
    struct FsmParams *actors; /* 28 byte actor records (count: MapHeader.numActors) */
    struct PlatEnt *plats; /* 20 byte platform entries (count: MapHeader.numPlats) */
    struct MapTrigger *triggers; /* 6 byte trigger entries, indexed by byte 7 of a map tile record */
    struct CameraViewTable *views; /* camera views of the map object */
    const u16 *recs[257];       /* Counted lists with four-byte entries. */
    u8 *anims;
    struct MapLight *lights; /* 20 byte light records (count: lightCount) */
    u8 *colQuads;
    u8 *buffer; /* AllocMemory'ed work buffer */
    SlotList slots;              /* Slots that run on this map object. */
    u8 tableBytes[8];
    u8 kindOverride[0x20];       /* Replacement block kinds for kinds 0x64..0x83. */
#ifndef BAT_ORIGINAL_LAYOUT
    struct FileSlot *recordSlots[MAP_REC_KINDS][MAP_REC_MAX];  /* see MAP_REC_*, cleared by ParseMapHeader */
#endif
} MapObj;
ORIG_SIZE(MapObj, 0x6A8);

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

/* Result block of the actor move functions (OVERLAY2); the core object states receive it too. */
#pragma pack(push, 4)
typedef struct MoveOut {
    u16 h0;
    u16 pad2;
    const struct TileRec *tile;          /* 0x04: block record that stopped the move */
    void *obstacle;                   /* 0x08: obstacle (types 5, 6, 7, 10) */
    /* 0x0C: new position */
    s32 x;
    s32 y;
    s32 z;
} MoveOut;
#pragma pack(pop)

struct Particle;

/* Record of the table ProjectileKinds (40 bytes in the file); only the fields used so far. */
struct Particle;

typedef u32 (*ParticleFn)(struct Particle *);   /* particle function */


typedef struct ProjKind {
    FileSlotFn state;            /* 0x00: state function of the projectile */
    FileSlotFn nextState;        /* 0x04: state function it switches to */
    ParticleFn fn; /* 0x08: particle function of the projectile's particle list */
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
    u16 damageIndex;             /* 0x24: GetShotDamageIndex */
    u8 pad26[2];
#ifndef BAT_ORIGINAL_LAYOUT
    u8 fnBits;                   /* low byte of the original address of fn (data import only; nothing reads it) */
#endif
} ProjKind;
ORIG_SIZE(ProjKind, 0x28);
#ifdef BAT_ORIGINAL_LAYOUT
#define PROJ_FN_BITS(kind) ((u32)(uptr)(kind)->fn)
#else
#define PROJ_FN_BITS(kind) ((kind)->fnBits)
#endif
GVAR(ProjKind, ProjectileKinds, [37]);

struct Particle;

typedef struct ActorDef {
    u16 kind;
#ifdef BAT_ORIGINAL_LAYOUT
    u16 pad02;
#endif
    u16 baseFlags;
#ifdef BAT_ORIGINAL_LAYOUT
    u8 pad06[6];
#endif
    struct ScriptRec *script;
    const PadScript *padScript;
    const struct ComboRec *combos;
    char fileName[4];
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
ORIG_OFFSET(ActorDef, script, 0x0C);
ORIG_OFFSET(ActorDef, b1C, 0x1C);
ORIG_SIZE(ActorDef, 0x60);

/* The object of an effect / projectile state function (Fsm.obj of the functions in overlay2/actorfx.c, weaponfx.c ...).
 * Only the fields used so far. */
#pragma pack(push, 4)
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
    struct MapObj *map;          /* 0x2C */
    struct TileRec *tile;          /* 0x30 */
    void *rec;          /* 0x34 */
    union {
        void *model;
        u32 modelColour;
    };          /* 0x38 */
    union {
        struct {
        u16 kind;
        s16 timer;
    };
        u32 w3C;
    };   /* 0x3C */
    OBJ_WIDE(1);
    union {
        struct {
        u16 f40;
        u16 unused42;
    };
        u32 w40;
    };   /* 0x40 */
    union {
        struct Actor *target;    /* 0x44: the actor it homes in on / belongs to */
        struct ProjKind *proj;   /* projectile objects: the kind record (ProjectileKinds entry) */
        void *w44;               /* other effect objects keep a table pointer here */
    };
    struct Particle *particles;          /* 0x48 */
    union {
        u8 b4C[4];
        u32 w4C;
        void *p4C;
    };   /* 0x4C: colour bytes / slot kind list */
    u16 spin;          /* 0x50 */
    u8 pad52[6];
    OBJ_WIDE(1);
    union {
        u32 flags;
        struct Particle *chain;  /* particle list head of the weapon effects */
    };   /* 0x58 */
    u8 cool0;           /* 0x5C */
    u8 cool1;           /* 0x5D */
    u8 cool2;           /* 0x5E */
    u8 pad5F[5];
    OBJ_WIDE(1);
    struct ActorDef *def;          /* 0x64 */
    u8 pad68[0x18];
    OBJ_WIDE(2);
} FxObj;
#pragma pack(pop)

/* An object that moves on the map (the player, enemies, ...). Only the fields used so far. */
#pragma pack(push, 4)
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
    struct MapObj *map;                 /* 0x2C: world object of the cell the actor stands in, NULL = none */
    struct TileRec *tile;               /* 0x30: record of the map block under the actor */
    /* 0x34: camera look offsets (0x800 = centre), clamped by CameraClamp*; lookY is also read as the move request mode */
    s16 lookX;
    s16 lookY;
    OBJ_WIDE(1);
    s16 lookZ;
    s16 unused3A;
    OBJ_WIDE(1);
    s16 turnRate;                     /* 0x3C */
    u16 baseFlags;                /* 0x3E: flags (ActorDef.baseFlags OR-ed in at set-up) */
    OBJ_WIDE(1);
    u16 slotIdx;          /* 0x40 */
    union {
        u16 kind;
        u8 b42;
    };  /* 0x42: kind of the actor (ActorDef.kind) */
    u16 floor;          /* 0x44 */
    u16 sinceHit;                     /* 0x46 */
    OBJ_WIDE(1);
    u16 pushDelay;          /* 0x48 */
    u16 turnSpeed;          /* 0x4A */
    OBJ_WIDE(1);
    struct FileSlot *attacker;                     /* 0x4C */
    struct FileSlot *helper;                   /* 0x50: Fsm of the helper object (CreateHelperObject) */
    u16 stickX;                   /* 0x54: normalised stick input, -100..100 (probably) */
    u16 stickY;                   /* 0x56 */
    union {
        u32 stateFlags;            /* 0x58: state flag bits */
        struct {
            u16 stateFlagsLo;
            u16 stateFlagsHi;
        };
    };
    OBJ_WIDE(1);
    /* 0x5C */
    u8 b5C;
    u8 b5D;
    u8 b5E;
    u8 b5F;
    struct FileSlot *target;                   /* 0x60: Fsm of the target actor, 0 = none */
    struct ActorDef *def;    /* 0x64 */
    union {
        u16 *f68;                /* 0x68: halfword of flags, bit 4 is cleared at reset */
        struct MocapObj *mocap;  /* the actor's mocap block (the same pointer) */
    };
    struct Particle *particle;          /* 0x6C */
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
    OBJ_WIDE(1);
    s16 energy;                     /* 0x8C */
    s16 fallVel;                     /* 0x8E: 0x7530 at reset */
    OBJ_WIDE(1);
    s16 timer;                     /* 0x90 */
    s16 cooldown;                     /* 0x92 */
    s16 spareTimer;                     /* 0x94 */
    u8 pad96[2];
    OBJ_WIDE(1);
    Vec3 pt98[6];                /* 0x98: the weapon points of the last frame (player: copy of MocapObj.pt) */
    OBJ_WIDE(2);
} Actor;
#pragma pack(pop)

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
#pragma pack(push, 4)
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
    struct MapObj *map;                 /* 0x2C */
    const u8 *tile;               /* 0x30 */
    struct Actor *parent;               /* 0x34 */
    CapeNode node[56];           /* 0x38 */
    OBJ_WIDE(2);
    OBJ_WIDE(14);
    CapeQuad quad[42];           /* 0x1F8 */
    u8 pad3F0[0x498 - 0x3F0];
    s16 weight[56];              /* 0x498: per node downward pull */
    s16 vxy[56 * 2];             /* 0x508: packed (x, y) of the nodes for the renderer (DrawShapePolygons) */
    s16 vz[56];                  /* 0x5E8: packed z */
    u16 attached;                /* 0x658: non-zero while the cape is simulated */
    u8 base;                     /* 0x65A: rest distance of the rows */
} CapeObj;
#pragma pack(pop)

/* ---- ovl2_vehicle: the vehicle (Batmobile / bike) state block; only the fields used so far ---- */
#pragma pack(push, 4)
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
    void *map;                   /* 0x2C: world object of the cell */
    const struct TileRec *tile;          /* 0x30: map block record under the vehicle */
    struct ModelEntry *sub;                 /* 0x34 */
    s16 pitch;                     /* 0x38: pitch */
    u16 yaw;                     /* 0x3A */
    OBJ_WIDE(1);
    s16 roll;                     /* 0x3C: roll */
    s16 idleStep;                     /* 0x3E */
    OBJ_WIDE(1);
    /* 0x40 */
    u16 bumpX;
    u16 bumpY;
    u16 bumpZ;
    s16 unused46;                     /* 0x46 */
    OBJ_WIDE(1);
    union {
        Vec3 pt[9];              /* 0x48: nine side points of the vehicle, 16 bytes each (ComputeVehicleSidePoints) */
        struct {
            u8 pad48[0x4C - 0x48];
            OBJ_WIDE(1);
            u32 f4C;             /* 0x4C */
            OBJ_WIDE(1);
            u8 pad50[0x54 - 0x50];
            OBJ_WIDE(1);
            union {
                struct {
                s16 stickX;
                s16 stickY;
            };
                s32 w54;
            };   /* 0x54 */
        };
    };
    OBJ_WIDE(2);
    OBJ_WIDE(10);
    struct FileSlot *bumped;                   /* 0xD8: the other object last bumped into */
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
#pragma pack(pop)

/* ---- text_8009B620 part 4: map script interpreter (see docs/file_formats/map_scripts.md) ---- */
/* Texture animation record of a map piece (12 bytes, table at piece + 0x660, count at piece + 0x220). */
typedef struct AnimRec {
    u16 script;                  /* 0x00: script number of its loop (>= 0x100 = none) */
    u16 power;                   /* 0x02: >= 0x80 = running */
    u16 uvBase;                  /* 0x04: base uv reference */
    u16 uv;                      /* 0x06: current uv reference */
    u32 fileSlot;                /* 0x08: space of the run time slot pointer in the file; the pointer is ANIM_SLOT: the slot running the loop script */
} AnimRec;
_Static_assert(sizeof(AnimRec) == 12, "AnimRec is a file record");

/* Running script, the parameter block (Fsm.obj) of a script slot. */
typedef struct EvScript {
    u16 *base;                   /* Count and reserved halfwords, then four-byte commands. */
    u8 *pc;
#ifdef BAT_ORIGINAL_LAYOUT
    s16 line;
    s16 cell;
    s16 num;
    u16 pad0E;
    MapObj *piece;
    s32 pos[3];
    u32 debug;
    struct AnimRec *anim;
#else
    MapObj *piece;
    struct AnimRec *anim;
    s16 line;
    s16 cell;
    s16 num;
    s32 pos[3];
    u32 debug;
#endif
} EvScript;
ORIG_OFFSET(EvScript, piece, 0x10);
ORIG_OFFSET(EvScript, anim, 0x24);

/* ---- source/core/map.c continued: text_80031BF0 ---- */
typedef struct StartPos {
    s32 x;
    s32 z;
    u16 rot;
} StartPos;      /* start position of a level */

typedef SlotList SlotQueue;

typedef struct FsmParams {
    u32 fileSlot;                /* 0x00: space of the run time slot pointer in the file; the pointer is ACTOR_SLOT: the state machine of the record's actor */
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
_Static_assert(sizeof(FsmParams) == 28, "FsmParams is a file record");
#ifdef BAT_ORIGINAL_LAYOUT
#define ACTOR_SLOT(rec) RECORD_SLOT(rec)
#define ANIM_SLOT(rec) RECORD_SLOT(rec)
#else
#define ACTOR_SLOT(rec) (*MapRecordSlot(MAP_REC_ACTOR, (rec)))
#define ANIM_SLOT(rec) (*MapRecordSlot(MAP_REC_ANIM, (rec)))
struct FileSlot **MapRecordSlot(int kind, const void *rec);
#endif

/* The object of a map actor state machine (Fsm.obj of the reaction / motion states in core/obj*.c): the first 0x30 bytes are
 * laid out like Actor; then come the actor record, the model and the state the reaction saved. */
#pragma pack(push, 4)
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
    struct MapObj *map;          /* 0x2C */
    const struct TileRec *tile;         /* 0x30: block record under the object */
    struct FsmParams *params;           /* 0x34 */
    union {
        struct ModelEntry *model;   /* 0x38 */
        struct MocapObj *mocap;     /* the special move object keeps the mocap block here */
    };
    u16 flags;                     /* 0x3C: flag bits (PlayerRollState) */
    u16 timer;                     /* 0x3E: timer / target angle / sound slot */
    OBJ_WIDE(1);
    u16 f40;                     /* 0x40: wait time / turn step / angle */
    u8 pad42[10];
    OBJ_WIDE(2);
    u8 pad4C[4];
    OBJ_WIDE(1);
    u16 savedState;                     /* 0x50: state saved by the reaction */
    OBJ_WIDE(1);
} MapActor;
#pragma pack(pop)

/* Tail of a vehicle block that the core reads: halfword 0xF6 (hit points?). */
#pragma pack(push, 4)
typedef struct HpObj {
    u8 pad00[0xF6];
    OBJ_WIDE(2);
    OBJ_WIDE(17);
    u16 hp;
} HpObj;
#pragma pack(pop)

/* Object whose halfwords at 0xAE.. are the extra angles of a moving shape effect (an EnemyObj). */
#pragma pack(push, 4)
typedef struct AngledObj {
    u8 pad00[0xAE];
    OBJ_WIDE(2);
    OBJ_WIDE(16);
    s16 rot[3];
} AngledObj;
#pragma pack(pop)

/* One entry in the table of running effects. */
typedef struct SpawnRec {
    struct Actor *who;
    ModelEntry *model;
    const void *texture;
    const void *vertices;
    const void *heights;
    MocapObj *shape;
    u16 sub[3];
    union {
        const AngledObj *angled;
        const Vehicle *vehicle;
        CapeObj *cape;
    };
    u16 h24;
    u16 h26;
    void (*draw)(RenderReq *req, struct SpawnRec *rec);
} SpawnRec;

struct MapRect;

typedef struct Ovl1SVec {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} Ovl1SVec;   /* PsyQ SVECTOR (used by the GTE prototypes) */

GVAR_FAR(const MovieDesc, StandardMovieDesc);
GVAR_FAR(const MovieDesc, MovieDescB, [4]);
/* The next four lie outside gp range: array form keeps the compiler from putting them in sdata; use [0]. */
GVAR(u8, AreaVariant, []);
GVAR(u8, EffectModeBits, []);
GVAR(const u8, DirectionByteTable, []);   /* 8 byte direction lookup table */
GVAR(FileSlot *, CurrentScene, []);   /* [0]: current scene object (outside gp range, see above) */
/* source/core/loadscr.c */
GVAR(char, LoadscrSourceName, []);        /* "source/core/loadscr.c" */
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
GVAR(void *, MovieWorkBuffer);         /* work buffer of the movie player (0x11000 bytes), NULL when idle */
GVAR(u16, MovieStopCode, []);         /* [0]: stop code to report when the abort callback fires (outside gp range, use [0]) */
GVAR(MovieState, CurrentMovieState);
GVAR(MovieCtx, MovieContext);
GVAR(char, MoviePathFormat, []);         /* movie path format */
GVAR(u32, StCdIntrFlag, []);       /* outside gp range, use [0] */

/* source/core/psx.c */
GVAR(char, PsxSourceName, []);        /* "source/core/psx.c" */
GVAR(DrawBuf, DisplayBuffers, [2]);
GVAR(struct DrawBuf *, DisplayedBuffer);      /* buffer on screen */
GVAR(struct DrawBuf *, DrawingBuffer);      /* buffer drawn into */
GVAR(u32 *, CurrentOrderingTable);
GVAR(u32, OtBufferSlot);
GVAR(u8 *, PrimitiveBufferCursor);
GVAR(u8 *, PrimitiveBufferEnd);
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
GVAR(IList, ModelList, [1]);      /* Maps each model number to an entry index. */
GVAR(struct ModelEntry *, ModelEntryPool);      /* pool of preallocated entries, NULL = allocate */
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
GVAR(MapObj, WorldObjects, [8]);
GVAR(RayCell, MapCells, [9]);
GVAR(s16, CameraRotation, []);         /* camera rotation (SVECTOR), [1] = yaw */
GVAR(s16, CameraPosition, []);         /* camera position x, y, z (s16 each) */
GVAR(s16, CameraRotation2, []);         /* second rotation */
GVAR(u16 *, ViewAngleTable);          /* angle table: pairs (angle, scale), a pair with angle <= 0 ends it, one more scale follows */
GVAR(u16, RayLengthScale);           /* ray length scale */
GVAR(u16, MapBaseIndex);           /* base index into the map */
GVAR(s16, HalfViewAngle);           /* half of the view angle */
GVAR(s32, ViewDistance);           /* view distance */
GVAR(u8 *, ModelIndexLists);           /* 9 * 0x800 bytes of model index lists */
GVAR(s32, ViewBoundsX, [4]);        /* x of the 4 corners of the bounding box of the view */
GVAR(s32, ViewBoundsZ, [4]);        /* z of the corners */
GVAR(u8, DefaultCameraMatrix, []);
GVAR(u8, CameraTranslation, []);
GVAR(u8, CameraScaleVector, []); /* MATRIX, VECTOR (translation result), scale VECTOR */
GVAR(ProfTimer, RootCounterSamples, []);
GVAR_FAR(struct CameraBlock *, SecondCameraObject); /* request of the second camera slot */
GVAR(u8 *, CameraObjects, []);         /* [0]: object with a u16 at 0x88 */
GVAR(MemBlk, HeapSentinel);
/* source/mocap/mocap.c */
GVAR(char, MocapSourceName, []);        /* "source/mocap/mocap.c" */
GVAR(const struct MocapHeader *, SkeletonTable, [12]);
GVAR(const struct SkinData *, WeiTable, [12]);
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
GVAR(FxCallbackFn, TransitionStartCallback);  /* run once when the transition is started, then cleared */
GVAR(u32, TransitionArg0);
GVAR(u32, TransitionArg1); /* the arguments for it */
GVAR(s32, ScreenZoom);           /* zoom: 512 = picture at full size */
GVAR(s32, ZoomDirection);           /* zoom direction: <0 shrinking, >0 growing */
GVAR(s32, TransitionDelay);           /* frames to wait before the transition starts to move */
GVAR(u16, TransitionRunning);           /* non-zero while the transition runs */
GVAR(u16, TransitionStarted);           /* 1 = started */
GVAR(SoundCtlFn, SoundControlFunctions, [4]);
extern void (*IdleHook)(void);
GVAR(char, InControllerPort1Text, []);
GVAR(MapCtx, MapContexts, []);      /* [6] */
GVAR(MapUnit, MapUnits, []);     /* [5] */
GVAR_FAR(ActorDef, ActorKindTable, [3]);

void SetActorKind(Actor *actor, int kind);
void LoadActorKindRecords(void *a);
void LoadGameProgress(void *a);
void LoadStartPositionFromSave(SaveSlot *a);
void RestoreSoundVideoSettings(void *a);
void LoadEventState(void *a);
void InitFrontEnd(void);
void ShutdownFrontEnd(void);
void RunFrontEnd(void);
void DrawCredits(void);
void GameFrameStep(void);
void ShutdownLevel(void);
void GameMainLoop(void);
void DrawMessageBox(int flag);
s16 GetCameraYawSpeed(void);
void *GetVehicleMode(void);                         /* overlay function */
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
void DrawMessageBox(int a);
void ChangeSpawnKindWithFade(int type);

void PlaySoundAtPosition(const s32 *pos, int sound);
int CountdownState(Fsm *f, MapActor *obj, FsmParams *p, MapActor *obj2, u32 timer, u32 flag);

void ResetActorRecordState(void *a);

void ClearPlayerStartPoint(void);
struct SpawnRec *StartEffect(void *who, int kind);
/* source/core/models.c neighbours: model records, spawn helpers (text_8003B1C0.c) */
struct SpawnRec *StartModelEffect(u8 *who, u32 kind, u32 arg);
struct SpawnRec *StartModelEffectThunk(const void *unused, u8 *who, u32 kind, u32 arg);
void StartObjectModelEffect(Fsm *f, void *obj, void *obj2, s16 *offset);
void MarkModelCells(int model, TileRec *cell, void *obj, int a);
void SetupModelPlacement(int model, void *obj);

#include "data_types.h"

/* SDK / libc prototypes (the platform boundary); needs the types above. */
#include "platform.h"

#endif
