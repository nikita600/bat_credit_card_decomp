#ifndef OVL6_H
#define OVL6_H
/* Data and SDK prototypes of OVERLAY6 (memory card save / load, loaded at 0x80017000); all data lies outside the gp window. */
#include "game.h"

/* PsyQ libcard / libapi (file level card access). */
struct DIRENTRY {
    char name[20];
    s32 attr;
    s32 size;
    struct DIRENTRY *next;
    s16 head;
    char system[6];
};

int open(const char *name, int flags);
int close(int fd);
int read(int fd, void *buf, int n);
int write(int fd, const void *buf, int n);
int format(const char *dev);
int erase(const char *name);
struct DIRENTRY *firstfile(const char *pattern, struct DIRENTRY *dir);
struct DIRENTRY *nextfile(struct DIRENTRY *dir);
int TestEvent(u32 event);
int _card_info(int chan);
int _card_load(int chan);
int _card_clear(int chan);

/* The two card slots: "bu00:" / "bu10:" and their parameters (CardSlotParams and the bytes after it). */
typedef struct CardPort {
    char name[8];                /* 0x00: device name for the file names */
    s16 chan;                    /* 0x08: channel number for _card_info / _card_load / _card_clear (0x00, 0x10) */
    s16 unk0A;                   /* 0x0A */
    s16 card;                    /* 0x0C: card index 0 / 1 (index into this table) */
    s16 unk0E;                   /* 0x0E */
} CardPort;

/* One directory entry as ListCardFiles stores it (0x28 bytes): the name and the file size at 0x18. */
typedef struct CardEntry {
    char name[0x18];
    s32 size;
    u8 pad[0xC];
} CardEntry;

extern u8 *SaveSlots FAR_DATA;          /* three save slots of 0x12E0 bytes (AllocMemory'ed, 0x3900 bytes) */
extern s16 CurrentCardIndex FAR_DATA;          /* current card index, -1 = none */
extern CardPort CardSlotParams[2] FAR_DATA;
extern u8 SaveTitleSjis[] FAR_DATA;         /* 32 bytes: Shift-JIS title of the save file */
extern u8 SaveIconImage[] FAR_DATA;         /* 128 bytes: save icon, first frame */
extern u8 SaveIconFrame2[] FAR_DATA;         /* 128 bytes: save icon, second frame */
extern u8 SaveIconPalette[] FAR_DATA;         /* 32 bytes: icon palette */
extern char *SaveMessageTexts[19] FAR_DATA;    /* message texts of the save / load errors */
extern char SlotLabels[] FAR_DATA;       /* three slot labels of 32 bytes (bss) */
extern char SaveloadSourceName[] FAR_DATA;       /* "source/overlay6/saveload.c" */
extern char SaveLabelFormat[] FAR_DATA;       /* "Day %d, %2.2d:%2.2d:%2.2d" */
extern char CardNameNumberFormat[] FAR_DATA;       /* "%s%s %d" */
extern char CardNameFormat[] FAR_DATA;       /* "%s%s" */
extern char CardPathFormat[] FAR_DATA;       /* "%s%s" */
extern char WildcardPattern[] FAR_DATA;       /* "*" */

extern char *TextStrings[] FAR_DATA;      /* texts: [0] is the save file name, the others are labels */
extern char *EmptySlotText FAR_DATA;        /* text of an empty slot */
extern char *CardLabelText FAR_DATA;
extern u32 CardHwEvent0 FAR_DATA, CardHwEvent1 FAR_DATA, CardHwEvent2 FAR_DATA, CardHwEvent3 FAR_DATA;   /* card hardware events */
extern u32 CardSwEvent0 FAR_DATA, CardSwEvent1 FAR_DATA, CardSwEvent2 FAR_DATA, CardSwEvent3 FAR_DATA;   /* card software events */

/* Functions of other overlays that pack / reset the game state of a save slot. */
void SaveActorKindRecords(u8 *slot);
void SaveGameProgress(u8 *slot);
void SaveEventState(u8 *slot);
void StoreStartPositionToSave(SaveSlot *slot);
void SaveSoundVideoSettings(u8 *slot);

/* This overlay. */
#endif
