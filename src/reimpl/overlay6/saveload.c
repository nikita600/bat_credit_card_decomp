/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* OVL6 0x800171E4-0x80018AE8: hypothetical source file overlay6/saveload.c (likely; extent and name are ours) - name is a guess */

#include "ovl6.h"
#include "overlay6/saveload.h"
#include "main.h"
#include "core/memory.h"
#include "core/debug.h"
#ifdef PLATFORM_PC
#include "plat_host.h"
#endif

#define SLOT_SIZE 0x12E0
#define SAVE_DATA_SIZE 0x3900

// 0x800171E4
/* Frees the save slot buffer (if there is one) and clears the pointer. */
void FreeSaveSlotBuffer(void)
{
    if (P32_GET(SaveSlots) != 0) {
        FreeMemory(P32_GET(SaveSlots));
        P32_SET(SaveSlots, 0);
    }
}

// 0x80017228
/* Clears one save slot of 0x12E0 bytes. */
void ClearSaveSlot(u8 *slot)
{
    u32 i;

    for (i = 0; i < SLOT_SIZE; i++) {
        slot[i] = 0;
    }
    *(u16 *)slot = 0;
}

// 0x8001724C
/* Clears the three save slots and sets their labels to the "empty slot" text. */
void ClearAllSaveSlots(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        ClearSaveSlot(P32_GET(SaveSlots) + i * SLOT_SIZE);
        strcpy(SlotLabels + i * 0x20, P32_GET(EmptySlotText));
    }
#ifdef PLATFORM_PC
    for (i = 3 * SLOT_SIZE; i < SAVE_DATA_SIZE; i++) {
        P32_GET(SaveSlots)[i] = 0;
    }
#endif
}

// 0x800172C4
/* Allocates the 0x3900 byte slot buffer on the first call (fatal error when the allocation fails) and clears the slots. */
void AllocSaveSlotBuffer(void)
{
    if (P32_GET(SaveSlots) == 0) {
        P32_SET(SaveSlots, AllocMemory(SAVE_DATA_SIZE));
        if (P32_GET(SaveSlots) == 0) {
            CORE_FAIL(SaveloadSourceName, 0xDA);
        }
        ClearAllSaveSlots();
    }
}

// 0x8001734C
/* Rebuilds the labels of the three slots: "Day d, hh:mm:ss" from the play time stored in a used slot (bytes 0xE3B..0xE3E,
 * the hour counts from 19:00), the "empty slot" text for an unused one. */
void BuildSlotLabels(void)
{
    int i;
    char *label = SlotLabels;

    for (i = 0; i < 3; i++) {
        SaveSlot *slot = (SaveSlot *)(P32_GET(SaveSlots) + i * SLOT_SIZE);

        if (slot->used != 0) {
            int t = slot->playHour + 0x13;

            sprintf(label, SaveLabelFormat, slot->playDay + 1, t % 24, slot->playMin, slot->playSec);
        } else {
            strcpy(label, P32_GET(EmptySlotText));
        }
        label += 0x20;
    }
}

// 0x80017430
/* Returns the 32 byte label of slot idx (fatal error when idx >= 3). */
char *GetSlotLabel(u16 idx)
{
    if (idx >= 3) {
        CORE_FAIL(SaveloadSourceName, 0x107);
    }
    return SlotLabels + idx * 0x20;
}

// 0x800174A4
/* Saves slot idx to the current card: checks that the card has room (0x11 = no space for a new file), packs the state of
 * the game into the slot with five functions of other overlays, marks the slot used and writes the whole buffer
 * (up to five attempts, the labels are rebuilt on success). Returns 0 or the error code of WriteSaveFile. */
int SaveSlotToCard(u16 idx, u8 *hdr)
{
    int r;
    int tries;
    u32 off;
#ifdef PLATFORM_PC
    SaveSlot previous;
#endif

    AllocSaveSlotBuffer();
    if (idx >= 3) {
        CORE_FAIL(SaveloadSourceName, 0x120);
    }
    if (CurrentCardIndex == -1) {
        CORE_FAIL(SaveloadSourceName, 0x121);
    }
    DisableFrameTimerEvent();
    r = GetCardFreeBlocks(CurrentCardIndex, P32_GET(TextStrings[0]));
    EnableFrameTimerEvent();
    if ((u16)r < 2 && !(r & 0x8000)) {
        return 0x11;
    }
    off = idx * SLOT_SIZE;
#ifdef PLATFORM_PC
    previous = *(SaveSlot *)(P32_GET(SaveSlots) + off);
#endif
    SaveActorKindRecords(P32_GET(SaveSlots) + off);
    SaveGameProgress(P32_GET(SaveSlots) + off);
    SaveEventState(P32_GET(SaveSlots) + off);
    StoreStartPositionToSave((SaveSlot *)(P32_GET(SaveSlots) + off));
    SaveSoundVideoSettings(P32_GET(SaveSlots) + off);
    *(u16 *)(P32_GET(SaveSlots) + off) = 1;
    DisableFrameTimerEvent();
    tries = 0;
    do {
        r = WriteSaveFile(P32_GET(TextStrings[0]), P32_GET(SaveSlots), SAVE_DATA_SIZE, CurrentCardIndex, hdr);
        if (r == 0) {
            BuildSlotLabels();
            break;
        }
        tries++;
    } while ((u16)tries < 5);
#ifdef PLATFORM_PC
    if (r != 0) {
        *(SaveSlot *)(P32_GET(SaveSlots) + off) = previous;
    }
#endif
    EnableFrameTimerEvent();
    return r;
}

// 0x8001769C
/* Copies slot idx (0x12E0 bytes) to dst; returns 0xD when the slot is empty (fatal error when idx >= 3). */
int CopySlotTo(u16 idx, u8 *dst)
{
    const u8 *src;
    int i;

    if (idx >= 3) {
        CORE_FAIL(SaveloadSourceName, 0x165);
    }
    AllocSaveSlotBuffer();
    if ((u16)GetSlotUsedWord(idx) == 0) {
        return 0xD;
    }
    src = P32_GET(SaveSlots) + idx * SLOT_SIZE;
    for (i = 0; i < SLOT_SIZE; i++) {
        dst[i] = src[i];
    }
    return 0;
}

// 0x800177EC
/* Loads the save file of card `card` into the slot buffer (up to four attempts, the labels are rebuilt on success) and makes
 * `card` the current card. When the file does not exist (code 5) the slots are cleared. Returns 0 or the error code of ReadSaveFile. */
int LoadSaveFile(int card, u8 *hdr)
{
    int r;
    int tries = 0;

    DisableFrameTimerEvent();
    AllocSaveSlotBuffer();
    CurrentCardIndex = card;
    for (;;) {
        r = ReadSaveFile(P32_GET(TextStrings[0]), P32_GET(SaveSlots), (s16)card, hdr);
        if (r == 0) {
            BuildSlotLabels();
            CurrentCardIndex = card;
            break;
        }
        tries++;
        if ((u16)tries >= 4) {
            break;
        }
    }
#ifdef PLATFORM_PC
    if (r != 0) {
#else
    if (r == 5) {
#endif
        CurrentCardIndex = card;
        ClearAllSaveSlots();
    }
    EnableFrameTimerEvent();
    return r;
}

// 0x800178CC
/* Formats the card `card` inside a critical section; always returns 0. */
int FormatCardCritical(int card)
{
    DisableFrameTimerEvent();
    FormatCardPort((s16)card);
    EnableFrameTimerEvent();
    return 0;
}

// 0x8001790C
/* Checks the card (-1 = the current one; 0 when none is selected) inside a critical section; returns the flag of IsCardPortUsable. */
u16 CheckCard(int card)
{
    int r;

    if ((s16)card == -1) {
        card = CurrentCardIndex;
        if (card == -1) {
            return 0;
        }
    }
    DisableFrameTimerEvent();
    r = IsCardPortUsable((u16)card);
    EnableFrameTimerEvent();
    return r;
}

// 0x80017978
/* Reads card `card` inside a critical section (ReadCardOfPort); returns its success flag. */
u16 ReadCardCritical(int card)
{
    int r;

    DisableFrameTimerEvent();
    r = ReadCardOfPort((s16)card);
    EnableFrameTimerEvent();
    return r;
}

// 0x800179B8
/* Returns the first halfword of slot idx (non-zero = used), 0 when no card is selected (fatal error when idx >= 3). */
u16 GetSlotUsedWord(u16 idx)
{
    u16 r = 0;

    if (idx >= 3) {
        CORE_FAIL(SaveloadSourceName, 0x21D);
    }
    if (CurrentCardIndex != -1) {
        r = *(u16 *)(P32_GET(SaveSlots) + idx * SLOT_SIZE);
    }
    return r;
}

// 0x80017A64
/* Formats the message for a save / load result code (0..0x12) into out: "<text><text2> <card number>" with the current card, or
 * without the number when none is selected. Returns 1, or 0 (empty string) for a code that has no message. */
int FormatSaveResultMessage(int code, char *out)
{
    int idx = -1;

    if ((u32)code < 0x13) {
        switch (code) {
        case 1:
            idx = 0x12;
            break;
        case 3: case 6: case 7: case 8:
            idx = 0x13;
            break;
        case 2: case 4: case 9: case 10: case 11:
            idx = 0x14;
            break;
        case 12:
            idx = 0x15;
            break;
        case 13: case 14: case 15:
            idx = 0x16;
            break;
        case 16:
            idx = 0x17;
            break;
        case 17:
            idx = 0x18;
            break;
        case 5: case 18:
            idx = 0x19;
            break;
        }
    }
    if (idx == -1) {
        out[0] = 0;
        return 0;
    }
    if (CurrentCardIndex != -1) {
        sprintf(out, CardNameNumberFormat, P32_GET(TextStrings[idx]), P32_GET(CardLabelText), CurrentCardIndex + 1);
        return 1;
    }
    sprintf(out, CardNameFormat, P32_GET(TextStrings[idx]), P32_GET(CardLabelText));
    return 1;
}

// 0x80017B74
/* Returns the current card index (-1 = none). */
s16 GetCurrentCard(void)
{
    return CurrentCardIndex;
}

// 0x80017B84
/* Builds the file path "<device><name>" (e.g. "bu00:" + name) of card `card` into out. */
int BuildCardPath(u16 card, const char *name, char *out)
{
    return sprintf(out, CardPathFormat, CardSlotParams[card].name, name);
}

// 0x80017BC4
/* Waits until one of the four card hardware events fires and returns which one (0..3). */
int WaitCardHardwareEvent(void)
{
    for (;;) {
        if (TestEvent(CardHwEvent0) == 1) {
            return 0;
        }
        if (TestEvent(CardHwEvent1) == 1) {
            return 1;
        }
        if (TestEvent(CardHwEvent2) == 1) {
            return 2;
        }
        if (TestEvent(CardHwEvent3) == 1) {
            return 3;
        }
    }
}

// 0x80017C48
/* Waits until one of the four card software events fires and returns which one (0..3). */
int WaitCardSoftwareEvent(void)
{
    for (;;) {
        if (TestEvent(CardSwEvent0) == 1) {
            return 0;
        }
        if (TestEvent(CardSwEvent1) == 1) {
            return 1;
        }
        if (TestEvent(CardSwEvent2) == 1) {
            return 2;
        }
        if (TestEvent(CardSwEvent3) == 1) {
            return 3;
        }
    }
}

// 0x80017CCC
/* Clears the four card hardware events by polling them. */
void ClearCardHardwareEvents(void)
{
    TestEvent(CardHwEvent0);
    TestEvent(CardHwEvent1);
    TestEvent(CardHwEvent2);
    TestEvent(CardHwEvent3);
}

// 0x80017D24
/* Clears the four card software events by polling them. */
void ClearCardSoftwareEvents(void)
{
    TestEvent(CardSwEvent0);
    TestEvent(CardSwEvent1);
    TestEvent(CardSwEvent2);
    TestEvent(CardSwEvent3);
}

// 0x80017D7C
/* Starts a card status request for the channel and returns 2 when none is needed, otherwise the event number of WaitCardHardwareEvent. */
int StartCardStatusRequest(int chan)
{
    if (_card_info((s16)chan) == 0) {
        return 2;
    }
    return WaitCardHardwareEvent();
}

// 0x80017DB0
/* Reads the card of the port: requests its status, clears a changed card (event 3) and loads it; returns 1 when the load
 * finished with hardware event 0, otherwise 0. */
int ReadCardOfPort(int port)
{
    s16 chan = CardSlotParams[(s16)port].chan;
    int r;

    _card_info(chan);
    if (WaitCardHardwareEvent() == 3) {
        ClearCardSoftwareEvents();
        _card_clear(chan);
        WaitCardSoftwareEvent();
    }
    ClearCardHardwareEvents();
    if (_card_load(chan) != 0) {
        r = WaitCardHardwareEvent();
        return r == 0;
    }
    return 0;
}

// 0x80017E44
/* Returns message text number idx of the table SaveMessageTexts. */
char *GetSaveMessageText(int idx)
{
    return P32_GET(SaveMessageTexts[idx]);
}

// 0x80017E5C
/* Walks the directory of card `card` for `name` without using the entries (a refresh of the card file system). */
int RefreshCardDirectory(const char *name, u16 card)
{
    char path[0x80];
    struct DIRENTRY dir;
    struct DIRENTRY *e;

    BuildCardPath(card, name, path);
    e = firstfile(path, &dir);
    while (e != 0) {
        e = nextfile(&dir);
    }
    return 0;
}

// 0x80017EB8
/* Lists the files that match `name` on card `card` into out (0x28 bytes each: name and the size at 0x18), stores the number of
 * 8 KB blocks they occupy in *blocks and returns the number of files. */
int ListCardFiles(CardEntry *out, const char *name, u16 card, u16 *blocks)
{
    char path[0x80];
    struct DIRENTRY dir;
    struct DIRENTRY *e;
    int n = 0;

    *blocks = 0;
    BuildCardPath(card, name, path);
    e = firstfile(path, &dir);
    while (e != 0) {
        out->size = dir.size;
        strcpy(out->name, dir.name);
        n++;
        out++;
        if ((dir.size & 0x1FFF) != 0) {
            *blocks = *blocks + 1 + dir.size / 8192;
        } else {
            *blocks = *blocks + dir.size / 8192;
        }
        e = nextfile(&dir);
    }
    return (s16)n;
}

// 0x80017F88
/* Lists the files like ListCardFiles and returns only their number. */
int CountCardFiles(CardEntry *out, const char *name, u16 card)
{
    u16 blocks;

    return (s16)ListCardFiles(out, name, card, &blocks);
}

// 0x80017FB0
/* Deletes the file `name` on card `card`. */
int DeleteCardFile(const char *name, u16 card)
{
    char path[0x80];

    BuildCardPath(card, name, path);
    return erase(path);
}

// 0x80017FE4
/* Returns the free blocks of the card (15 - used) in the low bits and 0x8000 when a file called `name` exists. */
u16 GetCardFreeBlocks(u16 card, const char *name)
{
    CardEntry list[15];
    u16 blocks;
    int n;
    int i;
    u32 r;

    n = (s16)ListCardFiles(list, WildcardPattern, card, &blocks);
    r = 0xF - blocks;
    for (i = 0; i < n; i++) {
        if (strcmp(list[i].name, name) == 0) {
            r |= 0x8000;
        }
    }
    return r;
}

// 0x8001808C
/* Formats the memory card of the given port. */
int FormatCardPort(int card)
{
    return format(CardSlotParams[(s16)card].name);
}

// 0x800180BC
/* Checksum byte of n bytes: starts at 5 and adds every byte plus one. */
u8 ComputeChecksumByte(const u8 *p, int n)
{
    u32 sum = 5;

    while (n > 0) {
        sum = sum + *p++ + 1;
        n--;
    }
    return sum;
}

// 0x800180E4
/* Writes one checksum byte per 0x400 bytes of data (the last block may be shorter) to out and returns how many were written. */
int WriteBlockChecksums(const u8 *data, int n, u8 *out)
{
    int count = 0;
    u8 *o = out;

    while (n > 0x400) {
        *o++ = ComputeChecksumByte(data, 0x400);
        count++;
        n -= 0x400;
        data += 0x400;
    }
    if (n > 0) {
        out[count] = ComputeChecksumByte(data, n);
        count++;
    }
    return (s16)count;
}

// 0x8001818C
/* Picks the card port to use: sel 0 / 1 asks that card, any other value the first usable one (card 0 first). A port is usable
 * when its status (StartCardStatusRequest) is 0 or 3. Returns its CardPort or 0. */
char *SelectCardPort(int sel)
{
    int st[2];

    st[0] = StartCardStatusRequest(CardSlotParams[0].chan);
    st[1] = StartCardStatusRequest(CardSlotParams[1].chan);
    sel = (s16)sel;
    if (sel < 2 && sel >= 0) {
        if (st[sel] == 0 || st[sel] == 3) {
            return CardSlotParams[sel].name;
        }
        return 0;
    }
    if (st[0] == 0 || st[0] == 3) {
        return CardSlotParams[0].name;
    }
    if (st[1] == 0 || st[1] == 3) {
        return CardSlotParams[1].name;
    }
    return 0;
}

// 0x8001827C
/* Returns 1 when SelectCardPort finds a usable card port for sel. */
int IsCardPortUsable(int sel)
{
    return SelectCardPort((s16)sel) != 0;
}

// 0x800182A0
/* Returns a bit mask of the usable cards: bit 0 = card 0, bit 1 = card 1. */
int GetUsableCardMask(void)
{
    int r = SelectCardPort(0) != 0;

    if (SelectCardPort(1) != 0) {
        r = r | 2;
    }
    return r;
}

// 0x800182F0
/* Writes `data` (size bytes) to the save file `name` of card `card`: builds the 0x200 byte icon header in hdr (or a temporary
 * block), replaces an existing file, creates one with the right number of 8 KB blocks and writes header, info block (size and
 * checksums) and data. Returns 0, 1 = no usable card, 0xF = no memory, 2 / 3 = create / open failed, 9 / 0xA / 0xB = write
 * failed (the file is deleted again). */
int WriteSaveFile(const char *name, const u8 *data, int size, int card, u8 *hdr)
{
    struct {
        s32 size;
        u8 sums[0xFC];
    } info;
    char path[0x80];
    CardPort *port;
    u8 *buf;
    int i;
    int pad;
    int total;
#ifndef PLATFORM_PC
    int fd;
    int len;
#endif

    port = (CardPort *)SelectCardPort((s16)card);
    if (port == 0) {
        return 1;
    }
    buf = hdr;
    if (hdr == 0) {
        buf = AllocMemory(0x200);
    }
    if (buf == 0) {
        return 0xF;
    }
    BuildCardPath((u16)card, name, path);
    buf[0] = 0x53;
    buf[1] = 0x43;
    buf[2] = 0x12;
    for (i = 0; i < 0x40; i++) {
        buf[4 + i] = 0;
    }
    for (i = 0; i < 0x20; i++) {
        buf[4 + i] = SaveTitleSjis[i];
    }
    for (i = 0; i < 0x1C; i++) {
        buf[0x44 + i] = 0;
    }
    for (i = 0; i < 0x20; i++) {
        buf[0x60 + i] = SaveIconPalette[i];
    }
    for (i = 0; i < 0x80; i++) {
        buf[0x80 + i] = SaveIconImage[i];
    }
    for (i = 0; i < 0x80; i++) {
        buf[0x100 + i] = SaveIconFrame2[i];
    }
    for (i = 0; i < 0x80; i++) {
        buf[0x180 + i] = SaveIconFrame2[i];
    }
    pad = size % 0x80;
    if (pad != 0) {
        pad = 0x80 - pad;
    } else {
        pad = 0;
    }
    total = size + (pad + 0x300);
    buf[3] = (total >> 13) + ((total & 0x1FFF) != 0);
#ifdef PLATFORM_PC
    for (i = 0; i < sizeof(info.sums); i++) {
        info.sums[i] = 0;
    }
#endif
    info.size = size;
    WriteBlockChecksums(data, size, info.sums);
#ifdef PLATFORM_PC
    i = Plat_WriteCardSave(path, buf, &info, data, size);
    if (hdr == 0) {
        FreeMemory(buf);
    }
    return i;
#else
    fd = open(path, 2);
    if (fd >= 0) {
        close(fd);
        DeleteCardFile(name, port->card);
    }
    fd = open(path, ((s8)buf[3] << 16) | 0x200);
    if (fd == -1) {
        if (hdr == 0) {
            FreeMemory(buf);
        }
        return 2;
    }
    close(fd);
    fd = open(path, 2);
    if (fd == -1) {
        if (hdr == 0) {
            FreeMemory(buf);
        }
        return 3;
    }
    if (write(fd, buf, 0x200) != 0x200) {
        close(fd);
        DeleteCardFile(name, port->card);
        if (hdr == 0) {
            FreeMemory(buf);
        }
        return 9;
    }
    if (hdr == 0) {
        FreeMemory(buf);
    }
    if (write(fd, &info, 0x100) != 0x100) {
        close(fd);
        DeleteCardFile(name, port->card);
        return 0xB;
    }
    len = total + pad;
    if (write(fd, data, len) != len) {
        close(fd);
        close(fd);
        DeleteCardFile(name, port->card);
        return 0xA;
    }
    close(fd);
    return 0;
#endif
}

// 0x800188B8
/* Reads the save file `name` of card `card` into buf: reads the 0x200 byte header (into hdr or a temporary block), the info
 * block and the data, and compares the checksums. Returns 0, 1 = no usable card, 0xF = no memory, 3 = file exists but cannot
 * be opened, 5 = no such file, 6 / 8 / 7 = header / info / data read failed, 0xC = checksum mismatch. */
int ReadSaveFile(const char *name, u8 *buf, int card, u8 *hdr)
{
    struct {
        s32 size;
        u8 sums[0xFC];
    } info;
    u8 sums[0x20];
    char path[0x80];
    CardEntry list[16];
    u8 *tmp;
    int fd;
    int n;
    int got;
    int i;
    int cnt;

    if (SelectCardPort((s16)card) == 0) {
        return 1;
    }
    tmp = hdr;
    if (hdr == 0) {
        tmp = AllocMemory(0x200);
    }
    if (tmp == 0) {
        return 0xF;
    }
    BuildCardPath(card, name, path);
    fd = open(path, 1);
    if (fd < 0) {
        close(fd);
        if (hdr == 0) {
            FreeMemory(tmp);
        }
        if ((s16)CountCardFiles(list, name, (s16)card) != 0) {
            return 3;
        }
        return 5;
    }
    if (read(fd, tmp, 0x200) != 0x200
#ifdef PLATFORM_PC
        || tmp[0] != 'S' || tmp[1] != 'C'
#endif
    ) {
        close(fd);
        if (hdr == 0) {
            FreeMemory(tmp);
        }
        return 6;
    }
    if (read(fd, &info, 0x100) != 0x100) {
        close(fd);
        if (hdr == 0) {
            FreeMemory(tmp);
        }
        return 8;
    }
    n = info.size;
#ifdef PLATFORM_PC
    if (n != SAVE_DATA_SIZE) {
        close(fd);
        if (hdr == 0) {
            FreeMemory(tmp);
        }
        return 7;
    }
#endif
    got = read(fd, buf, n);
    if (got != n) {
        close(fd);
        if (hdr == 0) {
            FreeMemory(tmp);
        }
        return 7;
    }
    close(fd);
    if (hdr == 0) {
        FreeMemory(tmp);
    }
    cnt = (s16)WriteBlockChecksums(buf, got, sums);
    for (i = 0; (s16)i < cnt; i++) {
        if (sums[(s16)i] != info.sums[(s16)i]) {
            return 0xC;
        }
    }
    return 0;
}
