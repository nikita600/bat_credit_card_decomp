#ifndef OVL6_H
#define OVL6_H
/* Data and SDK prototypes of OVERLAY6 (memory card save / load, loaded at 0x80017000); all data lies outside the gp window. */
#include "game.h"

/* PsyQ libcard / libapi (file level card access). */
struct DIRENTRY {
    char name[20];
    s32 attr;
    s32 size;
    P32(struct_DIRENTRY) next;
    s16 head;
    char system[6];
};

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

GVAR_FAR(P32(u8), SaveSlots);          /* three save slots of 0x12E0 bytes (AllocMemory'ed, 0x3900 bytes) */
GVAR_FAR(s16, CurrentCardIndex);          /* current card index, -1 = none */
GVAR_FAR(CardPort, CardSlotParams, [2]);
GVAR_FAR(u8, SaveTitleSjis, []);         /* 32 bytes: Shift-JIS title of the save file */
GVAR_FAR(u8, SaveIconImage, []);         /* 128 bytes: save icon, first frame */
GVAR_FAR(u8, SaveIconFrame2, []);         /* 128 bytes: save icon, second frame */
GVAR_FAR(u8, SaveIconPalette, []);         /* 32 bytes: icon palette */
GVAR_FAR(P32(char), SaveMessageTexts, [19]);    /* message texts of the save / load errors */
GVAR_FAR(char, SlotLabels, []);       /* three slot labels of 32 bytes (bss) */
GVAR_FAR(char, SaveloadSourceName, []);       /* "source/overlay6/saveload.c" */
GVAR_FAR(char, SaveLabelFormat, []);       /* "Day %d, %2.2d:%2.2d:%2.2d" */
GVAR_FAR(char, CardNameNumberFormat, []);       /* "%s%s %d" */
GVAR_FAR(char, CardNameFormat, []);       /* "%s%s" */
GVAR_FAR(char, CardPathFormat, []);       /* "%s%s" */
GVAR_FAR(char, WildcardPattern, []);       /* "*" */

GVAR_FAR(P32(char), TextStrings, []);      /* texts: [0] is the save file name, the others are labels */
GVAR_FAR(P32(char), EmptySlotText);        /* text of an empty slot */
GVAR_FAR(P32(char), CardLabelText);
GVAR_FAR(u32, CardHwEvent0);
GVAR_FAR(u32, CardHwEvent1);
GVAR_FAR(u32, CardHwEvent2);
GVAR_FAR(u32, CardHwEvent3); /* card hardware events */
GVAR_FAR(u32, CardSwEvent0);
GVAR_FAR(u32, CardSwEvent1);
GVAR_FAR(u32, CardSwEvent2);
GVAR_FAR(u32, CardSwEvent3); /* card software events */

int close(int fd);
int format(const char *dev);
int erase(const char *name);
int _card_info(int chan);
int _card_load(int chan);
int _card_clear(int chan);
/* Functions of other overlays that pack / reset the game state of a save slot. */
void SaveActorKindRecords(u8 *slot);
void SaveGameProgress(u8 *slot);
void SaveEventState(u8 *slot);
void StoreStartPositionToSave(SaveSlot *slot);
void SaveSoundVideoSettings(u8 *slot);

/* This overlay. */
#endif
