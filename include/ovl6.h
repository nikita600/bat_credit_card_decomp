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

/* The two card slots: "bu00:" / "bu10:" and their parameters (D_80018AF0 .. D_80018B0F). */
typedef struct CardPort {
    char name[8];                /* 0x00: device name for the file names */
    s16 chan;                    /* 0x08: channel number for _card_info / _card_load / _card_clear (0x00, 0x10) */
    s16 unk0A;                   /* 0x0A */
    s16 card;                    /* 0x0C: card index 0 / 1 (index into this table) */
    s16 unk0E;                   /* 0x0E */
} CardPort;

/* One directory entry as func_80017EB8 stores it (0x28 bytes): the name and the file size at 0x18. */
typedef struct CardEntry {
    char name[0x18];
    s32 size;
    u8 pad[0xC];
} CardEntry;

extern u8 *D_80018AE8 FAR_DATA;          /* three save slots of 0x12E0 bytes (Memory_Alloc'ed, 0x3900 bytes) */
extern s16 D_80018AEC FAR_DATA;          /* current card index, -1 = none */
extern CardPort D_80018AF0[2] FAR_DATA;
extern u8 D_80018B10[] FAR_DATA;         /* 32 bytes: Shift-JIS title of the save file */
extern u8 D_80018B30[] FAR_DATA;         /* 128 bytes: save icon, first frame */
extern u8 D_80018BB0[] FAR_DATA;         /* 128 bytes: save icon, second frame */
extern u8 D_80018C30[] FAR_DATA;         /* 32 bytes: icon palette */
extern char *D_80018C50[19] FAR_DATA;    /* message texts of the save / load errors */
extern char D_80018C9C[] FAR_DATA;       /* three slot labels of 32 bytes (bss) */
extern char D_80017038[] FAR_DATA;       /* "source/overlay6/saveload.c" */
extern char D_80017054[] FAR_DATA;       /* "Day %d, %2.2d:%2.2d:%2.2d" */
extern char D_80017070[] FAR_DATA;       /* "%s%s %d" */
extern char D_80017078[] FAR_DATA;       /* "%s%s" */
extern char D_800171D8[] FAR_DATA;       /* "%s%s" */
extern char D_800171E0[] FAR_DATA;       /* "*" */

extern char *D_80071DB8[] FAR_DATA;      /* texts: [0] is the save file name, the others are labels */
extern char *D_80071DE0 FAR_DATA;        /* text of an empty slot */
extern char *D_80071E20 FAR_DATA;
extern u32 D_8006A050 FAR_DATA, D_8006A054 FAR_DATA, D_8006A058 FAR_DATA, D_8006A05C FAR_DATA;   /* card hardware events */
extern u32 D_8006A060 FAR_DATA, D_8006A064 FAR_DATA, D_8006A068 FAR_DATA, D_8006A06C FAR_DATA;   /* card software events */

/* Functions of other overlays that pack / reset the game state of a save slot. */
void func_8009AEC8(u8 *slot);
void func_800A3E30(u8 *slot);
void func_800BFF28(SaveSlot *slot);
void func_800AB150(u8 *slot);
void func_800A6474(SaveSlot *slot);

/* This overlay. */
void func_80017228(u8 *slot);
void func_8001724C(void);
void func_800172C4(void);
void func_8001734C(void);
char *func_80017430(u16 idx);
int func_800174A4(u16 idx, u8 *hdr);
int func_8001769C(u16 idx, u8 *dst);
int func_800177EC(int card, u8 *hdr);
int func_800178CC(int card);
u16 func_8001790C(int card);
u16 func_80017978(int card);
u16 func_800179B8(u16 idx);
int func_80017A64(int code, char *out);
s16 func_80017B74(void);
int func_80017B84(u16 card, const char *name, char *out);
int func_80017BC4(void);
int func_80017C48(void);
int func_80017D7C(int port);
int func_80017DB0(int port);
char *func_80017E44(int idx);
int func_80017EB8(CardEntry *out, const char *name, u16 card, u16 *blocks);
int func_80017F88(CardEntry *out, const char *name, u16 card);
int func_80017FB0(const char *name, u16 card);
u16 func_80017FE4(u16 card, const char *name);
int func_8001808C(int card);
u8 func_800180BC(const u8 *p, int n);
int func_800180E4(const u8 *data, int n, u8 *out);
char *func_8001818C(int sel);
int func_8001827C(int sel);
int func_800182A0(void);
int func_800182F0(const char *name, const u8 *data, int size, int card, u8 *hdr);
int func_800188B8(const char *name, u8 *buf, int card, u8 *hdr);
#endif
