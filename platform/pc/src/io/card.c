/* PC backend: memory card layer. Replaces the PS1 BIOS card calls (libcard events + file level access "bu00:" / "bu10:").
 *
 * Each card is a standard 128 KB raw image (the .mcr format of DuckStation / PCSX-Redux, so saves can be moved between
 * the emulators and this port). Both images, saves/card0.mcr and saves/card1.mcr, are created formatted if missing at startup.
 * The images are kept in memory and written back after every change. Status requests detect insertion and removal.
 *
 * Transfers are synchronous: a request (_card_info / _card_clear / _card_load) posts its result event at once, the
 * game's wait loops (TestEvent) see it on their first poll. Event numbers of the BIOS: hardware card events
 * 0xF4000001 and software card events 0xF0000011 with the specs IOE 0x04 (ok), ERROR 0x8000, TIMEOUT 0x100 (no card),
 * NEW 0x2000 (card changed / first access). */
#include <errno.h>
#include <stdio.h>
#include "game.h"
#include "ovl6.h"
#include "plat_host.h"

#define CARD_COUNT   2
#define CARD_SIZE    0x20000
#define BLOCK_SIZE   0x2000
#define FRAME_SIZE   0x80
#define NO_BLOCK     0xFFFF
#define MAX_FDS      4

#define EV_HW        0xF4000001u
#define EV_SW        0xF0000011u
#define SPEC_OK      0x0004
#define SPEC_ERROR   0x8000
#define SPEC_NOCARD  0x0100
#define SPEC_NEW     0x2000

#define FREAD        1
#define FWRITE       2
#define FCREAT       0x200

enum { ST_FIRST = 0x51, ST_MIDDLE = 0x52, ST_LAST = 0x53, ST_FREE = 0xA0, ST_FREED_FIRST = 0xA1, ST_FREED_MIDDLE = 0xA2, ST_FREED_LAST = 0xA3 };

typedef struct {
    u8 data[CARD_SIZE];
    int present;       /* a card is inserted */
    int formatted;
    int isNew;         /* "card changed": reported by _card_info until _card_clear */
} Card;

typedef struct {
    int used;
    int card;
    int block;         /* first directory block (1..15) */
    int mode;
    u32 pos;
} Fd;

static Card Cards[CARD_COUNT];
static Fd Fds[MAX_FDS];
static int Inited;

void *memcpy(void *dst, const void *src, unsigned n);   /* platform.h has no mem*; <string.h> clashes with its strncmp */
void *memset(void *dst, int c, unsigned n);
int _mkdir(const char *path);   /* msvcrt; <direct.h> is not included because it drags in the declarations of read / write / open */
static int SearchCard = -1;

/* ---- image helpers ---- */

static void ImagePath(int card, char *out)
{
    sprintf(out, "saves/card%d.mcr", card);
}

static void FixChecksum(u8 *frame)
{
    u8 x = 0;
    int i;

    for (i = 0; i < FRAME_SIZE - 1; i++) {
        x ^= frame[i];
    }
    frame[FRAME_SIZE - 1] = x;
}

static u8 *DirFrame(Card *c, int block)
{
    return c->data + block * FRAME_SIZE;
}

static void FormatImage(Card *c)
{
    int i;

    memset(c->data, 0, CARD_SIZE);
    c->data[0] = 'M';
    c->data[1] = 'C';
    FixChecksum(c->data);
    for (i = 1; i < 16; i++) {
        u8 *f = DirFrame(c, i);

        f[0] = ST_FREE;
        f[8] = f[9] = 0xFF;
        FixChecksum(f);
    }
    for (i = 16; i < 36; i++) {
        u8 *f = c->data + i * FRAME_SIZE;

        memset(f, 0xFF, 4);
        FixChecksum(f);
    }
    for (i = 36; i < 63; i++) {
        memset(c->data + i * FRAME_SIZE, 0xFF, FRAME_SIZE);
    }
    memcpy(c->data + 63 * FRAME_SIZE, c->data, FRAME_SIZE);
    c->formatted = 1;
}

static int Flush(int card)
{
    char path[32];
    FILE *f;

    ImagePath(card, path);
    f = fopen(path, "wb");
    if (f != NULL) {
        size_t n = fwrite(Cards[card].data, 1, CARD_SIZE, f);
        int result = fclose(f);

        if (n == CARD_SIZE && result == 0) {
            return 1;
        }
    }
    fprintf(stderr, "[card] could not write %s\n", path);
    return 0;
}

static void RefreshImage(int card, int create)
{
    Card *c = &Cards[card];
    char path[32];
    FILE *f;

    ImagePath(card, path);
    f = fopen(path, "rb");
    if (f != NULL) {
        if (!c->present) {
            size_t n;

            memset(c, 0, sizeof(*c));
            n = fread(c->data, 1, CARD_SIZE, f);
            c->present = !ferror(f);
            c->isNew = c->present;
            c->formatted = c->present && n >= BLOCK_SIZE && c->data[0] == 'M' && c->data[1] == 'C';
        }
        fclose(f);
    } else if (errno == ENOENT) {
        if (c->present) {
            int i;

            c->present = 0;
            for (i = 0; i < MAX_FDS; i++) {
                if (Fds[i].card == card) {
                    Fds[i].used = 0;
                }
            }
            if (SearchCard == card) {
                SearchCard = -1;
            }
        }
        if (create) {
            _mkdir("saves");
            FormatImage(c);
            c->present = Flush(card);
            c->isNew = c->present;
        }
    }
}

static void CardsInit(void)
{
    if (!Inited) {
        int card;

        Inited = 1;
        for (card = 0; card < CARD_COUNT; card++) {
            RefreshImage(card, 1);
        }
    }
}

/* "bu00:" / "bu10:" prefix -> card index (-1 = not a card path); *rest = the part behind the colon */
static int ParseDevice(const char *s, const char **rest)
{
    int card;

    if (s[0] != 'b' || s[1] != 'u' || s[4] != ':' || (s[2] != '0' && s[2] != '1')) {
        return -1;
    }
    card = s[2] - '0';
    *rest = s + 5;
    return card;
}

static int ChannelToCard(int chan)
{
    int card = (chan >> 4) & 0xF;

    return card < CARD_COUNT ? card : -1;
}

/* ---- events ---- */

static void PostHw(int spec) { Plat_PostEvent(EV_HW, spec); }
static void PostSw(int spec) { Plat_PostEvent(EV_SW, spec); }

void InitCARD(int val)
{
    (void)val;
    CardsInit();
}

void StartCARD(void)
{
    CardsInit();
}

void _bu_init(void)
{
    CardsInit();
}

int _card_info(int chan)
{
    int card = ChannelToCard(chan);

    CardsInit();
    if (card < 0) {
        return 0;
    }
    RefreshImage(card, 0);
    if (!Cards[card].present) {
        PostHw(SPEC_NOCARD);
    } else if (Cards[card].isNew) {
        PostHw(SPEC_NEW);
    } else {
        PostHw(SPEC_OK);
    }
    return 1;
}

int _card_clear(int chan)
{
    int card = ChannelToCard(chan);

    CardsInit();
    if (card < 0) {
        return 0;
    }
    Cards[card].isNew = 0;
    PostSw(SPEC_OK);
    return 1;
}

int _card_load(int chan)
{
    int card = ChannelToCard(chan);

    CardsInit();
    if (card < 0) {
        return 0;
    }
    if (!Cards[card].present) {
        PostHw(SPEC_NOCARD);
    } else if (!Cards[card].formatted) {
        PostHw(SPEC_ERROR);
    } else {
        PostHw(SPEC_OK);
    }
    return 1;
}

/* ---- directory ---- */

static int NameMatch(const char *pat, const char *name)
{
    for (;;) {
        if (*pat == '*') {
            return 1;
        }
        if (*pat == 0 || *name == 0) {
            return *pat == *name;
        }
        if (*pat != '?' && *pat != *name) {
            return 0;
        }
        pat++;
        name++;
    }
}

static int FindFirstBlock(Card *c, const char *name)
{
    int b;

    for (b = 1; b < 16; b++) {
        u8 *f = DirFrame(c, b);

        if (f[0] == ST_FIRST && strncmp((const char *)f + 10, name, 20) == 0) {
            return b;
        }
    }
    return 0;
}

static struct DIRENTRY *FillEntry(Card *c, int from, const char *pat, struct DIRENTRY *dir)
{
    int b;

    for (b = from; b < 16; b++) {
        u8 *f = DirFrame(c, b);
        char name[21];

        if (f[0] != ST_FIRST) {
            continue;
        }
        memcpy(name, f + 10, 20);
        name[20] = 0;
        if (!NameMatch(pat, name)) {
            continue;
        }
        memset(dir->name, 0, sizeof(dir->name));
        strncpy(dir->name, name, sizeof(dir->name) - 1);
        dir->attr = 0;
        dir->size = (s32)(f[4] | (f[5] << 8) | (f[6] << 16) | ((u32)f[7] << 24));
        dir->head = (s16)b;
        return dir;
    }
    return NULL;
}

static char SearchPattern[32];   /* the BIOS keeps this state inside its own tables; one search at a time is enough */

struct DIRENTRY *firstfile(const char *pattern, struct DIRENTRY *dir)
{
    const char *pat;
    int card = ParseDevice(pattern, &pat);

    CardsInit();
    if (card < 0 || !Cards[card].present || !Cards[card].formatted) {
        SearchCard = -1;
        return NULL;
    }
    SearchCard = card;
    strncpy(SearchPattern, pat, sizeof(SearchPattern) - 1);
    SearchPattern[sizeof(SearchPattern) - 1] = 0;
    return FillEntry(&Cards[card], 1, SearchPattern, dir);
}

struct DIRENTRY *nextfile(struct DIRENTRY *dir)
{
    if (SearchCard < 0) {
        return NULL;
    }
    return FillEntry(&Cards[SearchCard], dir->head + 1, SearchPattern, dir);
}

/* ---- file level access ---- */

static int ChainBlocks(Card *c, int first, int *chain, int max)
{
    int n = 0;
    int b = first;

    while (b >= 1 && b < 16 && n < max) {
        u8 *f = DirFrame(c, b);
        u32 next = f[8] | (f[9] << 8);

        chain[n++] = b;
        if (next == NO_BLOCK) {
            break;
        }
        b = (int)next + 1;
    }
    return n;
}

static u32 FileSize(Card *c, int first)
{
    u8 *f = DirFrame(c, first);

    return f[4] | (f[5] << 8) | (f[6] << 16) | ((u32)f[7] << 24);
}

static int CreateFile(Card *c, const char *name, int blocks)
{
    int freeBlocks[15];
    int nfree = 0;
    int b;
    int i;
    u8 *f;

    if (blocks < 1 || strlen(name) > 20 || FindFirstBlock(c, name) != 0) {
        return 0;
    }
    for (b = 1; b < 16; b++) {
        u8 st = DirFrame(c, b)[0];

        if (st == ST_FREE || st == ST_FREED_FIRST || st == ST_FREED_MIDDLE || st == ST_FREED_LAST) {
            freeBlocks[nfree++] = b;
        }
    }
    if (nfree < blocks) {
        return 0;
    }
    for (i = 0; i < blocks; i++) {
        f = DirFrame(c, freeBlocks[i]);
        memset(f, 0, FRAME_SIZE);
        f[0] = i == 0 ? ST_FIRST : (i == blocks - 1 ? ST_LAST : ST_MIDDLE);
        if (i == 0) {
            u32 size = (u32)blocks * BLOCK_SIZE;

            f[4] = (u8)size;
            f[5] = (u8)(size >> 8);
            f[6] = (u8)(size >> 16);
            f[7] = (u8)(size >> 24);
            strncpy((char *)f + 10, name, 20);
        }
        if (i == blocks - 1) {
            f[8] = f[9] = 0xFF;
        } else {
            f[8] = (u8)(freeBlocks[i + 1] - 1);
            f[9] = 0;
        }
        FixChecksum(f);
        memset(c->data + freeBlocks[i] * BLOCK_SIZE, 0, BLOCK_SIZE);
    }
    return freeBlocks[0];
}

int open(const char *name, int flags)
{
    const char *rest;
    int card = ParseDevice(name, &rest);
    int i;
    int b;

    CardsInit();
    if (card < 0 || !Cards[card].present || !Cards[card].formatted) {
        return -1;
    }
    for (i = 0; i < MAX_FDS && Fds[i].used; i++) {
    }
    if (i == MAX_FDS) {
        return -1;
    }
    if (flags & FCREAT) {
        b = CreateFile(&Cards[card], rest, flags >> 16);
        if (b == 0) {
            return -1;
        }
        Flush(card);
    } else {
        b = FindFirstBlock(&Cards[card], rest);
        if (b == 0) {
            return -1;
        }
    }
    Fds[i].used = 1;
    Fds[i].card = card;
    Fds[i].block = b;
    Fds[i].mode = flags & (FREAD | FWRITE);
    Fds[i].pos = 0;
    return i;
}

int close(int fd)
{
    if (fd >= 0 && fd < MAX_FDS && Fds[fd].used) {
        Fds[fd].used = 0;
        return fd;
    }
    return -1;
}

/* copies between the buffer and the file at the current position; returns the byte count that fitted into the file */
static int Transfer(Card *c, Fd *fd, void *buf, int n, int writing)
{
    int chain[15];
    int blocks = ChainBlocks(c, fd->block, chain, 15);
    u32 limit = (u32)blocks * BLOCK_SIZE;
    int done = 0;
    u8 *p = (u8 *)buf;

    while (done < n && fd->pos < limit) {
        u32 off = fd->pos % BLOCK_SIZE;
        u32 chunk = BLOCK_SIZE - off;
        u8 *img = c->data + chain[fd->pos / BLOCK_SIZE] * BLOCK_SIZE + off;

        if (chunk > (u32)(n - done)) {
            chunk = (u32)(n - done);
        }
        if (writing) {
            memcpy(img, p + done, chunk);
        } else {
            memcpy(p + done, img, chunk);
        }
        done += (int)chunk;
        fd->pos += chunk;
    }
    return done;
}

int read(int fd, void *buf, int n)
{
    if (fd < 0 || fd >= MAX_FDS || !Fds[fd].used || !(Fds[fd].mode & FREAD) || n < 0) {
        return -1;
    }
    return Transfer(&Cards[Fds[fd].card], &Fds[fd], buf, n, 0);
}

int write(int fd, const void *buf, int n)
{
    int done;

    if (fd < 0 || fd >= MAX_FDS || !Fds[fd].used || !(Fds[fd].mode & FWRITE) || n < 0) {
        return -1;
    }
    done = Transfer(&Cards[Fds[fd].card], &Fds[fd], (void *)buf, n, 1);
    Flush(Fds[fd].card);
    return done;
}

static int EraseFile(Card *c, const char *name)
{
    int chain[15];
    int n;
    int i;
    int first = FindFirstBlock(c, name);

    if (first == 0) {
        return 0;
    }
    n = ChainBlocks(c, first, chain, 15);
    for (i = 0; i < n; i++) {
        u8 *f = DirFrame(c, chain[i]);

        f[0] = i == 0 ? ST_FREED_FIRST : (i == n - 1 ? ST_FREED_LAST : ST_FREED_MIDDLE);
        FixChecksum(f);
    }
    return 1;
}

/* Publish all three save sections together, keeping the old card available until the replacement succeeds. */
int Plat_WriteCardSave(const char *name, const void *header, const void *info, const void *data, int size)
{
    static Card staged;
    const char *rest;
    int card = ParseDevice(name, &rest);
    char path[32];
    char temp[40];
    FILE *f;
    Fd fd = {0};
    int written;
    int closed;

    CardsInit();
    if (card < 0 || !Cards[card].present || !Cards[card].formatted) {
        return 2;
    }
    staged = Cards[card];
    EraseFile(&staged, rest);
    fd.block = CreateFile(&staged, rest, ((const u8 *)header)[3]);
    if (fd.block == 0) {
        return 2;
    }
    if (Transfer(&staged, &fd, (void *)header, 0x200, 1) != 0x200 ||
        Transfer(&staged, &fd, (void *)info, 0x100, 1) != 0x100 ||
        Transfer(&staged, &fd, (void *)data, size, 1) != size) {
        return 0xA;
    }
    ImagePath(card, path);
    sprintf(temp, "%s.tmp", path);
    f = fopen(temp, "wb");
    if (f == NULL) {
        return 0xA;
    }
    written = fwrite(staged.data, 1, CARD_SIZE, f) == CARD_SIZE;
    closed = fclose(f) == 0;
    if (!written || !closed || !Plat_ReplaceFile(temp, path)) {
        remove(temp);
        return 0xA;
    }
    Cards[card] = staged;
    return 0;
}

int erase(const char *name)
{
    const char *rest;
    int card = ParseDevice(name, &rest);

    CardsInit();
    if (card < 0 || !Cards[card].present || !Cards[card].formatted || !EraseFile(&Cards[card], rest)) {
        return 0;
    }
    return Flush(card);
}

int format(const char *dev)
{
    const char *rest;
    int card = ParseDevice(dev, &rest);

    CardsInit();
    if (card < 0 || !Cards[card].present) {
        return 0;
    }
    FormatImage(&Cards[card]);
    Flush(card);
    return 1;
}
