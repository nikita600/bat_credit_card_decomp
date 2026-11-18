/* source/core/menus.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define MENUS_MAX_DEPTH 6

/* Pushes a menu onto the menu stack. The first argument is not used by the original. */
// 0x8003EB34
void PushMenu(int unused, u32 menu)
{
    if (MenuDepth >= MENUS_MAX_DEPTH) {
        CORE_FAIL_MSG(D_80024674, D_8002468C, 0x227);
    }
    MenuStack[MenuDepth] = menu;
    MenuDepth = MenuDepth + 1;
}

/* Pops the menu stack and makes the entry below the removed one current. */
// 0x8003EBCC
void PopMenu(void)
{
    s16 depth = MenuDepth - 1;

    MenuDepth = depth;
    if (depth < 0) {
        CORE_FAIL_MSG(D_800246A0, D_8002468C, 0x23D);
    }
    CurrentMenu = MenuStack[MenuDepth];
}
