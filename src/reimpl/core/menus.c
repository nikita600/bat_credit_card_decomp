/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8003E5BC-0x8003EE5C: hypothetical source file core/menus.c (likely; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/menus.h"
#include "core/debug.h"

#define MENUS_MAX_DEPTH 6

/* Bookkeeping of one SPU voice (12 bytes). */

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

GVAR(u16, PadButtons, []);         /* pad state: [-1] / [0] / [1] = button words, [6..] = button masks */

extern int IsListEntrySelectable(const u16 *flags);     /* non-zero = the list entry is selectable */
void PlayEffectSound14(void);

// 0x8003E5BC
void EmptyMenuFunc(void)
{
}

// 0x8003E5C4
/* Runs the input table of the current item of menu `menu` (0 = the current menu): each 8 byte entry (button
 * index, kind) has a handler that is called with (item, menu) when its condition on the pad state holds. */
void RunMenuInput(u32 menu)
{
    Menu *m = (Menu *)(uptr)(u32)menu;
    MenuItem *item;
    MenuInput *in;
    u16 code;
    u16 mask;
    int fire;

    if (m == NULL) {
        m = (Menu *)(uptr)(u32)CurrentMenu;
        if (m == NULL) {
            return;
        }
    }
    ((Menu *)(uptr)(u32)CurrentMenu)->cursorPos++;
    item = P32_GET(m->items) + (m->cursor >> 8);
    item->flags |= 4;
    m->fired = 0;
    in = P32_GET(item->input);
    if (P32_GET(in->fn) == NULL) {
        return;
    }
    do {
        code = in->code;
        mask = PadButtons[6 + ButtonMaskSlotTable[code & 0x1F]];
        fire = 0;
        switch (code & 0xFF00) {
        case 0x0000:
            fire = 1;
            break;
        case 0x0100:
            if (!(mask & PadButtons[0])) {
                PlayEffectSound14();
                fire = 1;
            }
            break;
        case 0x0300:
            fire = !(mask & PadButtons[-1]);
            break;
        case 0x0400:
            fire = !(mask & PadButtons[1]);
            break;
        case 0x0A00:
            fire = (mask & PadButtons[-1]) != 0;
            break;
        }
        if (fire) {
            P32_GET(in->fn)(item, m);
            m->fired++;
        }
        item->flags &= 0xFFFB;
        in++;
    } while (P32_GET(in->fn) != NULL);
}

// 0x8003E814
/* Runs the input table of the current menu. */
void RunCurrentMenuInput(void)
{
    RunMenuInput(CurrentMenu);
}

// 0x8003E838
/* Moves the cursor (+0x14) one back; below the minimum (+0x16) it wraps to the maximum (+0x18) when bit 5 of the
 * flags is set, otherwise it stays at the minimum. */
void MoveCursorBack(Menu *c)
{
    s16 min = c->min;

    c->cursorPos--;
    if (c->cursorPos < min) {
        if (c->flags & 0x20) {
            c->cursorPos = c->max;
        } else {
            c->cursorPos = min;
        }
    }
}

// 0x8003E890
/* Moves the cursor one forward, see MoveCursorBack. */
void MoveCursorForward(Menu *c)
{
    s16 max = c->max;

    c->cursorPos++;
    if (max < c->cursorPos) {
        if (c->flags & 0x20) {
            c->cursorPos = c->min;
        } else {
            c->cursorPos = max;
        }
    }
}

// 0x8003E8E8
/* Bit 0 set, bits 3 and 4 clear. */
int IsListEntrySelectable(const u16 *flags)
{
    u32 v = *flags;

    if ((v & 1) == 0 || (v & 8) != 0) {
        return 0;
    }
    return (v & 0x10) == 0;
}

// 0x8003E918
/* Keeps the selection (high byte of +0xA) inside the list of +8 entries; 0xFF means "before the first" and wraps
 * to the last entry, an overrun wraps to the first (bit 0 of the flags switches the directions). */
void ClampListSelection(Menu *l)
{
    u32 sel = l->cursor >> 8;
    u32 count = l->count;

    if (sel == 0xFF) {
        sel = 0;
        if (l->flags & 1) {
            sel = count - 1;
        }
    }
    if ((s32)(count - 1) < (s32)(sel & 0xFFFF)) {
        sel = (l->flags & 1) ? 0 : count - 1;
        sel &= 0xFFFF;
    } else {
        sel &= 0xFFFF;
    }
    (l->cursor = sel << 8);
}

// 0x8003E994
/* Steps the selection of the list `l` back (wrapping, ClampListSelection) until a selectable entry (28 bytes each, table
 * at +4) is found or one full round has been made. The first argument is unused. */
void SelectPreviousListEntry(int unused, Menu *l)
{
    int left = l->count;
    int more;

    do {
        (l->cursor = (l->cursor & 0xFF00) - 0x100);
        ClampListSelection(l);
        more = left - 1;
        left = more;
        if ((u16)IsListEntrySelectable(&P32_GET(l->items)[l->cursor >> 8].flags) != 0) {
            break;
        }
    } while ((s16)more > 0);
}

// 0x8003EA20
/* Like SelectPreviousListEntry, forwards. */
void SelectNextListEntry(int unused, Menu *l)
{
    int left = l->count;
    int more;

    do {
        (l->cursor = (l->cursor & 0xFF00) + 0x100);
        ClampListSelection(l);
        more = left - 1;
        left = more;
        if ((u16)IsListEntrySelectable(&P32_GET(l->items)[l->cursor >> 8].flags) != 0) {
            break;
        }
    } while ((s16)more > 0);
}

// 0x8003EAAC
/* Moves the selection forwards to the first selectable entry (starting with the current one). */
void SelectFirstListEntry(Menu *l)
{
    int left = l->count;

    while ((u16)IsListEntrySelectable(&P32_GET(l->items)[l->cursor >> 8].flags) == 0) {
        if ((s16)left <= 0) {
            break;
        }
        left--;
        (l->cursor = (l->cursor & 0xFF00) + 0x100);
        ClampListSelection(l);
    }
}

// 0x8003EB34
/* Pushes a menu onto the menu stack. The first argument is not used by the original. */
void PushMenu(int unused, u32 menu)
{
    if (MenuDepth >= MENUS_MAX_DEPTH) {
        CORE_FAIL_MSG(MenusNestedMsg, MenusSourceName, 0x227);
    }
    MenuStack[MenuDepth] = menu;
    MenuDepth = MenuDepth + 1;
}

// 0x8003EBCC
/* Pops the menu stack and makes the entry below the removed one current. */
void PopMenu(void)
{
    s16 depth = MenuDepth - 1;

    MenuDepth = depth;
    if (depth < 0) {
        CORE_FAIL_MSG(MenuStackEmptyMsg, MenusSourceName, 0x23D);
    }
    CurrentMenu = MenuStack[MenuDepth];
}

// 0x8003EC60
void ClearMenuStack(void)
{
    MenuDepth = 0;
}

// 0x8003EC6C
/* Toggles bit 1. */
void ToggleMenuFlag(u16 *p)
{
    *p ^= 2;
}

// 0x8003EC80
/* Makes `menu` the only entry of the menu stack. */
void SetOnlyMenu(u32 menu)
{
    CurrentMenu = menu;
    MenuStack[0] = menu;
    MenuDepth = 1;
}

// 0x8003EC9C
u32 GetCurrentMenu(void)
{
    return CurrentMenu;
}

// 0x8003ECA8
/* Makes `menu` the current menu (calls its onSelect) and returns the previous one. */
u32 SetCurrentMenu(Menu *menu)
{
    u32 old = CurrentMenu;

    CurrentMenu = (u32)(uptr)menu;
    if (menu == NULL) {
        return old;
    }
    menu->cursorPos = 0;
    if (P32_GET(menu->onSelect) != NULL) {
        P32_GET(menu->onSelect)(menu);
    }
    return old;
}

// 0x8003ECF4
/* Draws a menu (the current one if `menu` is NULL) at x/y (-1 = the default of the menu). */
void DrawMenu(Menu *menu, int x, int y)
{
    s16 pos[2];
    MenuItem *item;
    int i;

    pos[0] = x;
    pos[1] = y;
    if (menu == NULL) {
        menu = (Menu *)(uptr)(u32)CurrentMenu;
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
    if (P32_GET(menu->onUpdate) != NULL) {
        P32_GET(menu->onUpdate)(menu);
    }

    item = P32_GET(menu->items);
    if (menu->count == 0) {
        return;
    }
    i = 0;
    do {
        if ((menu->cursor >> 8) == (s16)i) {
            item->flags |= 4;
        }
        if (item->flags & 1) {
            if (P32_GET(item->onEnter) != NULL) {
                P32_GET(item->onEnter)(item, menu);
            }
            if (P32_GET(item->onDraw) != NULL) {
                P32_GET(item->onDraw)(&pos[0], &pos[1], item, menu);
            }
        }
        item->flags &= 0xFFFB;
        i++;
        item++;
    } while ((s16)i < (s16)menu->count);
}
