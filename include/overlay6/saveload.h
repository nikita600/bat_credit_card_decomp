/* Functions defined in src/reimpl/overlay6/saveload.c. */
#ifndef OVERLAY6_SAVELOAD_H
#define OVERLAY6_SAVELOAD_H

#include "game.h"

struct CardEntry;

void ClearSaveSlot(u8 *slot);
void ClearAllSaveSlots(void);
void AllocSaveSlotBuffer(void);
void FreeSaveSlotBuffer(void);
void BuildSlotLabels(void);
char *GetSlotLabel(u16 idx);
int SaveSlotToCard(u16 idx, u8 *hdr);
int CopySlotTo(u16 idx, u8 *dst);
int LoadSaveFile(int card, u8 *hdr);
int FormatCardCritical(int card);
u16 CheckCard(int card);
u16 ReadCardCritical(int card);
u16 GetSlotUsedWord(u16 idx);
int FormatSaveResultMessage(int code, char *out);
s16 GetCurrentCard(void);
int BuildCardPath(u16 card, const char *name, char *out);
int WaitCardHardwareEvent(void);
int WaitCardSoftwareEvent(void);
int StartCardStatusRequest(int port);
int ReadCardOfPort(int port);
char *GetSaveMessageText(int idx);
int ListCardFiles(struct CardEntry *out, const char *name, u16 card, u16 *blocks);
int CountCardFiles(struct CardEntry *out, const char *name, u16 card);
int DeleteCardFile(const char *name, u16 card);
u16 GetCardFreeBlocks(u16 card, const char *name);
int FormatCardPort(int card);
u8 ComputeChecksumByte(const u8 *p, int n);
int WriteBlockChecksums(const u8 *data, int n, u8 *out);
char *SelectCardPort(int sel);
int IsCardPortUsable(int sel);
int GetUsableCardMask(void);
int WriteSaveFile(const char *name, const u8 *data, int size, int card, u8 *hdr);
int ReadSaveFile(const char *name, u8 *buf, int card, u8 *hdr);

#endif
