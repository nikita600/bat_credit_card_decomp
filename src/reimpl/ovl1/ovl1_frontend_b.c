/* source/overlay1/frontend.c, second part (0x8008EBF0-): menu screens. */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns -fno-jump-tables -fno-tree-switch-conversion */
#include "ovl1.h"

// 0x8008E988
/* Front end shutdown: stop sound and music, close the device table, free the asset files and release the heap back to the saved mark. */
void func_8008E988(void)
{
    func_80044460();
    func_800433EC(0);
    func_8003B2AC(0xFE);
    func_8003ABDC(D_800974C2);
    func_80040100();
    if (D_800965E4 != 0) {
        D_800965E4->close();
        D_80062348 = 0;
        Asset_Setup((AssetEntry *)D_80062340);
    }
    func_8003D49C();
    func_8002DBF0();
    func_80041A7C();
    Asset_Setup(&D_80061CB0[0]);
    Asset_Setup(&D_80061CB0[1]);
    func_8002C6C0(D_80096EE8);
    func_8008E610();
    func_80050558();
    func_8004F86C(D_800974B0);
    func_8004F558();
}

// 0x8008EA78
/* Load the two sub files (a, b) of a front end asset file: allocate a buffer for each, read it, parse its IFF chunks and free the temporary data. */
void func_8008EA78(AssetEntry *entry, const u8 *subA, const u8 *subB)
{
    u32 size;
    void *buf;

    func_8003C87C(8, 0x100);
    size = Mcd_GetSubFileSize((u32)entry, subA);
    if (size != 0) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2(entry, buf, subA) != 0) {
            CORE_FAIL(D_8008CE88, 0x7CB);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_800242E0, 0);
        Asset_Clean_Data(buf);
    }
    size = Mcd_GetSubFileSize((u32)entry, subB);
    if (size != 0) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2(entry, buf, subB) != 0) {
            CORE_FAIL(D_8008CE88, 0x7DD);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_80062954, 0);
        Asset_Clean_Data(buf);
        Asset_Setup(entry);
    }
}

// 0x8008EBF0
/* Front end main loop: update the screen dispatcher and the current screen until a screen sets the exit state (D_80096574 == 0xE); waits 30 vblanks when func_8008EBE8 asks for it. */
void func_8008EBF0(void)
{
    D_80096574 = 0;
    D_80096456 = 0;
    do {
        func_8008EC80();
        if ((u16)func_8008EBE8() != 0) {
            VSync(0x1E);
        }
        D_80096EEC = 0x78;
        func_8008F244();
        func_8004F924();
    } while (D_80096574 != 0xE);
}

// 0x8008EC80
/* Front end screen dispatcher: counts idle frames (after ~900 idle frames it switches to the attract mode screens) and calls the update function of the current screen D_80096574 (0..15), or sets the next game state in D_8006A070. */
void func_8008EC80(void)
{
    func_80043C18();
    D_80096578++;
    if (D_80082B46[0] == 0xFFFF) {
        if ((s16)D_80096578 >= 0x385) {
            D_80096578 = 0;
            D_80069D80++;
            D_80096574 = ((D_80069D80 & 7) == 3 || (D_80069D80 & 7) == 7) ? 1 : 7;
        }
    } else {
        D_80096578 = 0;
    }
    if (D_80096456 == 2) {
        return;
    }
    switch (D_80096574) {
    case 0:
        func_80042C10(0x4000);
        break;
    case 1:
        D_8006A070 = 2;
        break;
    case 2:
        func_8008F7A8();
        break;
    case 3:
        func_8008FE0C();
        break;
    case 4:
        func_80090838();
        break;
    case 5:
        D_8006A070 = 6;
        break;
    case 6:
        D_8006A070 = 0x11;
        break;
    case 7:
        D_8006A070 = 0xC;
        D_80096EE4 = 0;
        D_80069D84 = D_8006A078;
        func_80044484(0);
        break;
    case 8:
        func_8008F87C();
        break;
    case 9:
        func_8008FB54();
        break;
    case 10:
        D_800963E4 = 0;
        func_8008F98C();
        break;
    case 11:
        func_80091810();
        break;
    case 12:
        func_80091794();
        break;
    case 13:
        func_80094734();
        break;
    case 14:
        func_80042D34();
        break;
    case 15:
        D_8006A070 = 0xD;
        break;
    default:
        CORE_FAIL(D_8008CE88, 0x926);
    }
}

// 0x800907A0
/* Reset the menu cursor state (D_80096EE0 = 1, D_80096EE6 = 0) and remember the saved selection D_8006A078. */
void func_800907A0(void)
{
    D_80096EE6 = 0;
    D_80096EE0 = 1;
    D_80096EE4 = D_8006A078;
}

// 0x800907CC
/* Decode the controller d-pad into a direction: 1 = up, 2 = left, 3 = right, 4 = down, 0 = none. */
int func_800907CC(void)
{
    switch (~D_80082B46[0] & 0xF00) {
    case 0x200:
        return 4;
    case 0x100:
        return 2;
    case 0x400:
        return 1;
    case 0x800:
        return 3;
    default:
        return 0;
    }
}

// 0x80092710
/* Advance the rotation angle of menu entry i by 1/16 turn; returns non-zero while it is in the upper half-turn window (0xB01..0xCFF). */
int func_80092710(int i)
{
    D_80096EF0[i].angle += ONE / 16;
    return (u32)((D_80096EF0[i].angle & 0xFFF) - 0xB01) < 0x1FF;
}

// 0x80092748
/* Step the rotation of menu entry i: when it reaches the 0x701..0x8FF window snap it to 0x800, play sound 0x58 and return 1; otherwise advance by 1/16 turn and return 0. */
int func_80092748(int i)
{
    u16 a = D_80096EF0[i].angle;
    if ((u32)((a & 0xFFF) - 0x701) < 0x1FF) {
        D_80096EF0[i].angle = 0x800;
        func_8004209C(0x58);
        return 1;
    }
    D_80096EF0[i].angle = a + ONE / 16;
    return 0;
}

// 0x800927C4
/* Advance the frame tick counter by 2, flush the sound queue and update the screen timer. */
void func_800927C4(void)
{
    D_8008289C[0] += 2;
    func_8003EE5C();
    func_80041630();
}

// 0x80093020
/* Mark the screen as entered (D_80096ECC = 1), run func_8009196C and advance the tick counter (func_800927C4). */
void func_80093020(void)
{
    D_80096ECC = 1;
    func_8009196C();
    func_800927C4();
}

// 0x80093054
/* Open a sub menu: store the selection a, play sound 0x59 and switch the screen state D_80096456 to 2. */
void func_80093054(int a)
{
    D_800974B8 = a;
    func_8004209C(0x59);
    D_80096456 = 2;
}
