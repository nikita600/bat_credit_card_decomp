/* source/overlay1/frontend.c (OVERLAY1.OVL): the front end (menus), reimplementation.
 * Functions are in ascending address order; the block text_8008E010 (0x8008E010-0x8008E610) is the head of the file. */
/* cflags: -fno-inline -fno-ipa-pure-const */
#include "ovl1.h"

// 0x8008E010
void func_8008E010(void)
{
    D_80096950 = func_8004F854();
}

// 0x8008E038
void func_8008E038(void)
{
    func_80050558();
    func_8004F86C(D_80096950);
    func_8004F558();
}

// 0x8008E070
s8 func_8008E070(int c)
{
    if ((u8)(c - 'a') < 26) {
        return c - ' ';
    }
    return c;
}

// 0x8008E610
void func_8008E610(void)
{
    func_8004E60C(D_80096E18);
    func_8004E60C(D_80096E48);
    func_8004E59C(D_80096E78);
    func_8004E59C(D_80096EA8);
}

// 0x8008E668
void func_8008E668(void)
{
    u16 v = func_8004F924();
    func_8004209C(D_80096608[(u16)(v % 6)]);
}

// 0x8008EBE8
int func_8008EBE8(void)
{
    return 0;
}
