/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x8003EC60-... (segment text_8003EC60): menu helpers and the SPU voice layer of the sound system.
 * Reimplementation (behaviour-equivalent, not byte-matching).
 *
 * Voice layer: the SPU has 24 voices. VoiceSlot (D_800828A8) is the game bookkeeping per voice; the "handle" that
 * the play function returns is (generation << 8) | voice, so a stale handle (the voice was taken over meanwhile) is
 * detected by comparing the generation. Sounds come from SoundRec (D_80080880), filled by func_8003F7D4. */
#include "game.h"

#define VOICES 24

/* Bookkeeping of one SPU voice (12 bytes). */
typedef struct VoiceSlot {
    u16 timeLeft;                /* 0x00: ticks left, 0 = free, 0xFFFF = endless */
    u16 prio;                    /* 0x02 */
    u16 sound;                   /* 0x04: index into D_80080880 */
    u16 gen;                     /* 0x06: generation of the handle */
    u16 vol;                     /* 0x08 */
    u16 pitch;                   /* 0x0A */
} VoiceSlot;
extern VoiceSlot D_800828A8[];   /* VOICES entries */
extern SpuReverbAttr D_80082888[];            /* the reverb settings last applied (outside gp range: use [0]) */
extern u32 D_8008289C[];         /* ticks that passed since the last func_8003EE5C */
extern u16 D_800828A0[];         /* next generation number */
extern char D_800829C8[];        /* SPU memory management table */
extern char D_800246FC[];        /* config file name */

/* What the play functions are given: a sound and how to play it (-1 = use the default of the sound). */
typedef struct VoiceCtx {
    u32 sound;                   /* 0x00 */
    s32 vol;                     /* 0x04 */
    s32 pan;                     /* 0x08: > 0 quieter on the left, < 0 quieter on the right (1/16384 per unit) */
    s32 pitch;                   /* 0x0C */
    s32 reverb;                  /* 0x10: non-zero = send the voice to the reverb */
} VoiceCtx;

/* A sound bank file: 0x38 byte entries and then the sample data. */
typedef struct SfxEntry {
    u32 prio;                    /* 0x00 */
    u32 len;                     /* 0x04 */
    u32 offset;                  /* 0x08: of the sample in the SPU memory of the bank */
    u32 flags;                   /* 0x0C */
    u32 vol;                     /* 0x10 */
    u32 pitch;                   /* 0x14 */
    u32 ar;                      /* 0x18 */
    u32 aMode;                   /* 0x1C: 0 = 1 */
    u32 dr;                      /* 0x20 */
    u32 sr;                      /* 0x24 */
    u32 sMode;                   /* 0x28: 0 = 1 */
    u32 sl;                      /* 0x2C */
    u32 rr;                      /* 0x30 */
    u32 rMode;                   /* 0x34: 0 = 3 */
} SfxEntry;
typedef struct SfxBank {
    u32 count;
    u32 size;                    /* bytes of sample data */
    SfxEntry entries[1];
} SfxBank;

/* Menu with items of 0x1C bytes. */
struct Menu;
struct MenuItem;
typedef void (*MenuFn)(struct Menu *menu);
typedef void (*MenuItemFn)(struct MenuItem *item, struct Menu *menu);
typedef void (*MenuItemDrawFn)(s16 *x, s16 *y, struct MenuItem *item, struct Menu *menu);
typedef struct MenuItem {
    u16 flags;                   /* 0x00: 1 = enabled, 4 = selected (only while drawing) */
    u8 pad02[0x0A];
    MenuItemFn onEnter;          /* 0x0C */
    MenuItemDrawFn onDraw;       /* 0x10 */
    u8 pad14[8];
} MenuItem;
typedef struct Menu {
    u8 pad00[4];
    MenuItem *items;             /* 0x04 */
    u16 count;                   /* 0x08 */
    u16 cursor;                  /* 0x0A: selected item in the high byte */
    MenuFn onUpdate;             /* 0x0C */
    MenuFn onSelect;             /* 0x10 */
    u16 f14;
    u8 pad16[4];
    u16 defX;                    /* 0x1A */
    u16 defY;                    /* 0x1C */
} Menu;

/* Makes `menu` the current menu (calls its onSelect) and returns the previous one. */
// 0x8003ECA8
u32 func_8003ECA8(Menu *menu)
{
    u32 old = Menus_Current;

    Menus_Current = (u32)menu;
    if (menu == NULL) {
        return old;
    }
    menu->f14 = 0;
    if (menu->onSelect != NULL) {
        menu->onSelect(menu);
    }
    return old;
}

/* Draws a menu (the current one if `menu` is NULL) at x/y (-1 = the default of the menu). */
// 0x8003ECF4
void func_8003ECF4(Menu *menu, int x, int y)
{
    s16 pos[2];
    MenuItem *item;
    int i;

    pos[0] = x;
    pos[1] = y;
    if (menu == NULL) {
        menu = (Menu *)Menus_Current;
        if (menu == NULL) {
            return;
        }
    }
    if ((s16)x == -1) {
        pos[0] = menu->defX;
    }
    if ((s16)y == -1) {
        pos[1] = menu->defY;
    }
    if (menu->onUpdate != NULL) {
        menu->onUpdate(menu);
    }

    item = menu->items;
    if (menu->count == 0) {
        return;
    }
    i = 0;
    do {
        if ((menu->cursor >> 8) == (s16)i) {
            item->flags |= 4;
        }
        if (item->flags & 1) {
            if (item->onEnter != NULL) {
                item->onEnter(item, menu);
            }
            if (item->onDraw != NULL) {
                item->onDraw(&pos[0], &pos[1], item, menu);
            }
        }
        item->flags &= 0xFFFB;
        i++;
        item++;
    } while ((s16)i < (s16)menu->count);
}

/* Per frame: ages the voices by the ticks that passed and keys off voices that ended by themselves. */
// 0x8003EE5C
void func_8003EE5C(void)
{
    int i;

    for (i = 0; i < VOICES; i++) {
        u32 left = D_800828A8[i].timeLeft;

        if (left != 0xFFFF && left != 0) {
            if ((s32)left < (s32)D_8008289C[0]) {
                D_800828A8[i].timeLeft = 0;
            } else {
                D_800828A8[i].timeLeft = left - D_8008289C[0];
            }
        }
    }
    D_8008289C[0] = 0;

    for (i = 0; i < VOICES; i++) {
        if (SpuGetKeyStatus(1 << i) == 2) {
            SpuSetKey(0, 1 << i);
        }
    }
}

/* Picks a voice in [from, to): an idle one, else one that has ended its envelope, else the one with the lowest
 * priority (and of those the one that ends first). Returns -1 if none. */
// 0x8003EF38
int func_8003EF38(int from, int to, int prio)
{
    s32 status[VOICES];
    int v;
    int lowest = -1;             /* a free slot, or one with a lower priority than asked */
    int soonest = -1;
    u32 soonestLeft = 0xFFFF;
    VoiceSlot *slot;

    for (v = from; v < to; v++) {
        status[v] = SpuGetKeyStatus(1 << v);
        if (status[v] == 0) {
            return v;
        }
    }
    for (v = from; v < to; v++) {
        if (status[v] == 2) {
            return v;
        }
    }

    slot = &D_800828A8[from];
    for (v = from; v < to; v++, slot++) {
        u32 left = slot->timeLeft;
        u32 p;

        if (left == 0) {
            lowest = v;
            break;
        }
        p = slot->prio;
        if (p < (u16)prio) {
            prio = p;
            lowest = v;
        }
        if (p == (u16)prio) {
            if (left != 0xFFFF && (s32)left < (s32)soonestLeft) {
                soonestLeft = left;
                soonest = v;
            }
        }
    }
    return lowest != -1 ? lowest : soonest;
}

/* Starts sound ctx->sound on `voice`. Returns the handle, or -1. */
// 0x8003F0C0
int func_8003F0C0(VoiceCtx *ctx, int voice)
{
    SoundRec *rec = &D_80080880[ctx->sound];
    VoiceSlot *slot;
    SpuVoiceAttr attr;
    s32 vol, pan, pitch;
    u32 gen;

    if (voice == -1) {
        return -1;
    }
    slot = &D_800828A8[voice];
    rec->voice = voice;
    vol = ctx->vol;
    pan = ctx->pan;
    pitch = ctx->pitch;
    if (vol == -1) {
        vol = rec->vol;
    }
    if (pitch == -1) {
        pitch = rec->pitch;
    }

    if (rec->flags & 4) {
        slot->timeLeft = 0xFFFF;
    } else if (rec->flags & 2) {
        slot->timeLeft = rec->len;
    } else {
        if (pitch <= 0) {
            return -1;
        }
        slot->timeLeft = (rec->len << 13) / pitch;
    }
    slot->prio = rec->prio;
    slot->sound = ctx->sound;
    gen = D_800828A0[0];
    slot->vol = vol;
    slot->pitch = pitch;
    slot->gen = gen;
    D_800828A0[0] = gen + 1;
    if ((u16)(gen + 1) == 0) {
        D_800828A0[0] = 1;
    }

    SpuSetKey(0, 1 << voice);

    attr.mask = 0xFF93;
    if (pan == 0) {
        attr.volume.left = vol;
        attr.volume.right = vol;
    } else if (pan > 0) {
        attr.volume.right = vol;
        attr.volume.left = vol - ((vol * pan) >> 14);
    } else {
        attr.volume.left = vol;
        attr.volume.right = vol + ((vol * pan) >> 14);
    }
    attr.voice = 1 << voice;
    attr.pitch = pitch;
    attr.addr = rec->addr;
    attr.aMode = rec->aMode;
    attr.sMode = rec->sMode;
    attr.rMode = rec->rMode;
    attr.ar = rec->ar;
    attr.dr = rec->dr;
    attr.sr = rec->sr;
    attr.rr = rec->rr;
    attr.sl = rec->sl;
    SpuSetKeyOnWithAttr(&attr);

    SpuSetReverbVoice(ctx->reverb != 0, 1 << voice);
    return (slot->gen << 8) | voice;
}

/* Plays a sound: on the voice it used last if that one still has it and bit 0 is set in its flags, else on a
 * free one (priority `prio`, 0xFFFF = the one of the sound). */
// 0x8003F33C
int func_8003F33C(VoiceCtx *ctx, int prio)
{
    SoundRec *rec = &D_80080880[ctx->sound];
    int voice;

    if ((rec->flags & 1) && D_800828A8[rec->voice].sound == ctx->sound) {
        voice = rec->voice;
    } else {
        if ((u16)prio == 0xFFFF) {
            prio = rec->prio;
        }
        voice = func_8003EF38(0, VOICES, (u16)prio);
    }
    return func_8003F0C0(ctx, voice);
}

/* Sets volume and pan of a playing voice. Returns 0, or -1 if the handle is stale. */
// 0x8003F450
int func_8003F450(int handle, int vol, int pan)
{
    int voice = handle & 0xFF;
    SpuVoiceAttr attr;

    if (D_800828A8[voice].gen != (handle >> 8)) {
        return -1;
    }
    attr.mask = 3;
    if (pan == 0) {
        attr.volume.left = vol;
        attr.volume.right = vol;
    } else if (pan > 0) {
        attr.volume.right = vol;
        attr.volume.left = vol - ((vol * pan) >> 14);
    } else {
        attr.volume.left = vol;
        attr.volume.right = vol + ((vol * pan) >> 14);
    }
    attr.voice = 1 << voice;
    SpuSetVoiceAttr(&attr);
    return 0;
}

/* Sets the pitch of a playing voice. Returns 0, or -1 if the handle is stale. */
// 0x8003F4F8
int func_8003F4F8(int handle, int pitch)
{
    int voice = handle & 0xFF;
    SpuVoiceAttr attr;

    if (D_800828A8[voice].gen != (handle >> 8)) {
        return -1;
    }
    attr.mask = 0x10;
    attr.voice = 1 << voice;
    attr.pitch = pitch;
    SpuSetVoiceAttr(&attr);
    return 0;
}

/* Stops a voice. Returns 0, or -1 if the handle is stale. */
// 0x8003F55C
int func_8003F55C(int handle)
{
    int voice = handle & 0xFF;
    VoiceSlot *slot = &D_800828A8[voice];

    if (slot->gen != (handle >> 8)) {
        return -1;
    }
    SpuSetKey(0, 1 << voice);
    slot->timeLeft = 0;
    return 0;
}

/* Is the voice still playing? (Fixed length sounds count as playing while they are keyed on, the others until
 * their time is up.) */
// 0x8003F5C0
int func_8003F5C0(int handle)
{
    int voice = handle & 0xFF;
    VoiceSlot *slot = &D_800828A8[voice];

    if (slot->gen != (handle >> 8)) {
        return 0;
    }
    if (SpuGetKeyStatus(1 << voice) == 0) {
        return 0;
    }
    if (D_80080880[slot->sound].flags & 2) {
        return 1;
    }
    return (s32)D_8008289C[0] < (s32)slot->timeLeft;
}

/* Stops every voice and silences them. */
// 0x8003F660
void func_8003F660(void)
{
    int i;

    SpuSetKey(0, 0xFFFFFF);
    for (i = 0; i < VOICES; i++) {
        SpuSetVoiceVolume(i, 0, 0);
        D_800828A8[i].timeLeft = 0;
    }
}

/* Sends a voice to the reverb (flag 1) or not. Returns 0, or -1 if the handle is stale. */
// 0x8003F6C8
int func_8003F6C8(int handle, int flag)
{
    int voice = handle & 0xFF;

    if (D_800828A8[voice].gen != (handle >> 8)) {
        return -1;
    }
    SpuSetReverbVoice((u16)flag == 1, 1 << voice);
    return 0;
}

/* Applies reverb settings: a changed mode first resets the reverb work area, then depth, delay and feedback. */
// 0x8003F728
void func_8003F728(const SpuReverbAttr *cfg)
{
    SpuReverbAttr *attr = &D_80082888[0];

    if (cfg->mode != attr->mode) {
        attr->mode = cfg->mode;
        attr->mask = 1;
        SpuSetReverbModeParam(attr);
        SpuClearReverbWorkArea(attr->mode);
        SpuSetReverb(1);
    }
    attr->depth = cfg->depth;
    attr->delay = cfg->delay;
    attr->mask = 0x1E;
    attr->feedback = cfg->feedback;
    SpuSetReverbModeParam(attr);
}

/* Loads a sound bank: its samples to SPU memory (allocated here when `spuAddr` is -1) and its entries to
 * D_80080880[number...]. Returns the SPU address, or -1 (too many sounds, or no SPU memory). */
// 0x8003F7D4
s32 func_8003F7D4(int number, const u8 *data, s32 spuAddr)
{
    const SfxBank *bank = (const SfxBank *)data;
    int count = bank->count;
    u8 *samples = (u8 *)&bank->entries[count];     /* the SPU write takes a non-const pointer */
    u32 size;
    SoundRec *rec;
    const SfxEntry *e;
    int i;
    u32 probe;
    int block;

    if (number + count > 0x100) {
        return -1;
    }
    size = ((bank->size + 0x3F) >> 6) << 6;
    if (size == 0) {
        size = 1;
    }
    if (spuAddr == -1) {
        spuAddr = SpuMalloc(size);
        if (spuAddr == -1) {
            goto probe_free;
        }
    }

    SpuSetTransferStartAddr(spuAddr);
    SpuWrite(samples, size);
    rec = &D_80080880[number];
    e = &bank->entries[0];
    for (i = 0; i < count; i++, rec++, e++) {
        rec->addr = e->offset + spuAddr;
        rec->prio = e->prio;
        rec->len = e->len;
        rec->vol = e->vol;
        rec->pitch = e->pitch;
        rec->voice = 0;
        rec->flags = e->flags;
        rec->ar = e->ar;
        rec->dr = e->dr;
        rec->sr = e->sr;
        rec->sl = e->sl;
        rec->rr = e->rr;
        rec->aMode = e->aMode != 0 ? e->aMode : 1;
        rec->sMode = e->sMode != 0 ? e->sMode : 1;
        rec->rMode = e->rMode != 0 ? e->rMode : 3;
    }
    SpuIsTransferCompleted(1);

probe_free:
    /* Looks for the biggest free block and frees it again: nothing changes but the state of the SPU memory. */
    probe = 0x7FF80;
    do {
        block = SpuMalloc(probe);
        probe -= 0x80;
    } while (block == -1);
    SpuFree(block);
    return spuAddr;
}

/* Frees all voices and resets the generation counter. */
// 0x8003FA18
void func_8003FA18(void)
{
    int i;

    for (i = 0; i < VOICES; i++) {
        D_800828A8[i].timeLeft = 0;
        D_800828A8[i].prio = 0;
        D_800828A8[i].gen = 0;
    }
    D_800828A0[0] = 1;
    D_8008289C[0] = 0;
}

/* Starts the SPU: reverb, CD audio mixing, silent voices. */
// 0x8003FA64
void func_8003FA64(void)
{
    SpuCommonAttr common;
    SpuReverbAttr reverb;
    SpuVoiceAttr voices;

    func_8003FA18();
    SpuInit();
    SpuStart();
    SpuInitMalloc(0x10, D_800829C8);
    SpuSetTransferMode(0);

    common.mask = 0x3C3;
    common.mvol.left = 0;
    common.mvol.right = 0;
    common.cd.volume.left = 0;
    common.cd.volume.right = 0;
    common.cd.reverb = 0;
    common.cd.mix = 1;
    SpuSetCommonAttr(&common);

    if (SpuSetReverb(1) == 1) {
        SpuReserveReverbWorkArea(1);
        reverb.mask = 1;
        reverb.mode = 5;
        SpuSetReverbModeParam(&reverb);
        SpuClearReverbWorkArea(5);
        SpuSetReverb(1);
        reverb.depth.left = 0x4000;
        reverb.depth.right = 0x4000;
        reverb.delay = 0x40;
        reverb.feedback = 0x40;
        reverb.mask = 0x1E;
        SpuSetReverbModeParam(&reverb);
    }

    voices.voice = 0xFFFFFF;
    voices.mask = 0xFF93;
    voices.volume.left = 0;
    voices.volume.right = 0;
    voices.pitch = 0x1000;
    voices.aMode = 1;
    voices.sMode = 1;
    voices.rMode = 3;
    voices.ar = 0;
    voices.dr = 0;
    voices.sr = 0;
    voices.rr = 0;
    voices.sl = 0xF;
    SpuSetVoiceAttr(&voices);
}

/* Reads the sound config file; returns 1 when it gave nothing (the buffer stayed empty). */
// 0x8003FB9C
int Debug_Load_SoundCfg(void)
{
    char buf[0x800];
    char *p = buf;

    do {
        *p++ = 0;
    } while (p < buf + 0x800);
    Core_Load_Config(D_800246FC, buf);
    return (u8)buf[0] == 0;
}
