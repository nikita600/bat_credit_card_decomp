/* Functions defined in src/reimpl/core/strings.c. */
#ifndef CORE_STRINGS_H
#define CORE_STRINGS_H

#include "game.h"

GVAR(P32(u8), MessageFileNames, []);         /* [7]: sub-file selectors (3 bytes each) of the message text files */
GVAR(u8, MessageBoxColour, []);          /* [0..2]: colour of the message box */
GVAR(u32, SecondMessageLine, []);         /* [0]: the second message line */

char *GetCurrentMessageName(void);
u16 NextMessageSerial(void);
void FreeMessageSlots(u32 gen);
void FreeMessageSlotsFromGeneration(u32 gen);
void FreeMessageSlotsFromGeneration2(u32 gen);
void FreeMessageSlotsIfLoaded(u32 which);
void ResetMessageSlots(void);
int GetMessageFileSize(int id, int kind);
int LoadMessageSlot(u32 *slot, void *buf, int id, int kind, u16 a, u16 b, u16 c);
int LoadMessages(int a, int id, int kind_raw, u32 value);   /* `id` is really an AssetEntry address in some callers */
int LoadScreenMessages(int a, AssetEntry *entry, int b);
int LoadMessagesByIdKind(int id, int kind, u32 value);
int LoadMessageStrings(int which);
int LoadMessageIntoFreeSlot(int arg);
u16 GetCurrentMessageId(void);
void SetCurrentMessageId(int a);
int HandleMessageRequest(const u8 *p);

#endif
