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

// 0x8008EEDC
/* Per frame drawing of the front end backdrop (while D_80096ECC is set): optionally rotate the two palettes (D_800965BC / D0 by 1 and 2
 * colours) when D_80096ECE is set, link the two full screen backdrop quads D_80096988 / D_800969B8 into the last two ordering table
 * slots, and, when the screen is shown (D_80096ED0) and not hidden (D_80096ED2 == 0), draw the two orbiting sprites (positions from
 * the sine table, moving by 0x28 / 0x32 and 0x37 / -0x23 per frame) in semi transparent mode, then the title text and the scroll
 * marker. */
void func_8008EEDC(void)
{
    u8 *tex = (u8 *)Texture_GetUnkOffset(8);
    s16 posA[3], posB[3];
    PolyFT4 *out;
    int a, b;

    if (D_80096ECC == 0) {
        return;
    }
    if (D_80096ECE != 0) {
        func_80095F2C(D_800965BC, 1);
        func_80095F2C(D_800965D0, 2);
    }
    OVL1_PRIM_LINK_AT((u32 *)D_800969B8, 0x3FE);
    OVL1_PRIM_LINK_AT((u32 *)D_80096988, 0x3FF);
    D_80096ECC = 0;
    if (D_80096ED0 == 0) {
        return;
    }
    if (D_80096ED2 == 0) {
        if (D_80096ECE != 0) {
            D_800966B4[0] = D_800966B4[0] + 0x28;
            D_800966B4[1] = D_800966B4[1] + 0x32;
            a = D_800966B4[0] & 0xFFF;
            b = ((s16)D_800966B4[1] + ANGLE_QUARTER) & 0xFFF;
            posA[0] = D_80062C50[a] >> 3;
            posA[1] = (D_80062C50[b] >> 3) + 0xC8;
            posA[2] = D_80096454 + (D_80062C50[b] >> 3) + 0x400;
        }
        func_800934D0(&out, posA, D_80096468, tex + 0x100, D_800966BC, 0x3000, 0);
        ((u8 *)out)[7] |= 2;
        if (D_80096ECE != 0) {
            D_800966B8[0] = D_800966B8[0] + 0x37;
            D_800966B8[1] = D_800966B8[1] - 0x23;
            a = ((s16)D_800966B8[0] + ANGLE_QUARTER) & 0xFFF;
            b = D_800966B8[1] & 0xFFF;
            posB[0] = D_80062C50[a] >> 3;
            posB[1] = (D_80062C50[b] >> 3) + 0xC8;
            posB[2] = D_80096454 + (D_80062C50[b] >> 3) + 0x400;
        }
        func_800934D0(&out, posB, D_80096468, tex + 0xF0, D_800966BC, 0x3000, 0);
        ((u8 *)out)[7] |= 2;
    }
    Text_Draw(0xFF, 0x40, 0xDA, D_8008CF0C);
    func_800932D8(&out, 0x62, 0x1E, tex + 0x110, D_80069DEC, (s16)D_80096454);
}

// 0x8008F244
/* Per frame update of the front end: advance the two wobble phases (D_800966C4 += 0x30, D_800966C0 += 0x40) and derive the light point
 * D_80096ED8 / DA / DC from the sine table, then run the screen selected by D_80096574: 0 = start screen (enters the language / card
 * list, depending on D_80096458 and D_80069D88), 2 / 3 / 9 / 10 / 12 = menu lists (func_80092E14 with their tables), 4 = scroll
 * animation, 11 = carousel, 13 = card status, 8 = backdrop only, 14 = nothing, others = leave (func_8008E098, state 0xE).
 * Fatal error for a state >= 0x10. */
void func_8008F244(void)
{
    D_800966C4 += 0x30;
    D_80096EDA = ((s16)D_80062C50[D_800966C4 & 0xFFF] >> 5) + 0x80;
    D_800966C0 += 0x40;
    D_80096EDC = D_80096454 - 0x8C;
    D_80096ED8 = (s16)D_80062C50[D_800966C0 & 0xFFF] >> 4;
    switch (D_80096574) {
    case 0:
        D_80096ECE = 1;
        if (D_80096458 < 2) {
            D_8009641C = 6;
            D_80096418 = (u32)D_800963D4;
            D_80096574 = 0xD;
            D_80069D88 = 1;
        } else {
            D_8009641C = 7;
            D_80096418 = (u32)D_800963C4;
            func_80093088(D_80069D88 != 0 ? 2 : 0xB);
            D_8009645C = 0;
            D_80069D88 = 1;
        }
        break;
    case 2:
        D_80096ECE = 1;
        func_80092E14((u32)D_800963BC, 3, 1);
        break;
    case 3:
        D_80096ECE = 1;
        func_80092E14(D_80096418, D_8009641C, 1);
        break;
    case 4:
        D_80096ECE = 1;
        func_800914B4();
        func_80093020();
        break;
    case 8:
        D_80096ECC = 1;
        func_80093020();
        break;
    case 9:
        func_80092E14((u32)D_800963E8, 4, 1);
        break;
    case 10:
        D_80096ECC = 1;
        func_80092E14((u32)D_800963F0, 3, 1);
        break;
    case 11:
        D_80096ECE = 1;
        D_80096ECC = 1;
        func_800944DC();
        func_80093020();
        break;
    case 12:
        func_80092E14((u32)D_800963F8, 6, 1);
        break;
    case 13:
        func_80094854();
        func_80093020();
        break;
    case 14:
        break;
    case 1:
    case 5:
    case 6:
    case 7:
    case 15:
        func_8008E098();
        D_80096574 = 0xE;
        break;
    default:
        CORE_FAIL(D_8008CE88, 0xA57);
    }
}

// 0x8008F520
/* Fetch a text from the device (D_800965E4->info(a, buf)) and word-wrap it into the six 128 character lines of D_80096FB0: a space
 * starts a new line when the current one is already 14 or more characters long, a literal "\n" (backslash + n) or a newline
 * character ends the line. Returns 2 when the device gave nothing, otherwise 0xC. */
int func_8008F520(int a)
{
    char buf[0x88];
    char *src;
    char *line;
    int col, row, i;

    for (row = 0; row < 6; row++) {
        for (i = 0x7F; i >= 0; i--) {
            D_80096FB0[row * 0x80 + i] = 0;
        }
    }
    if ((u16)D_800965E4->info(a, buf) == 0) {
        return 2;
    }
    src = buf;
    col = 0;
    row = 0;
    if (*src != 0) {
        line = D_80096FB0;
        do {
            if (*src == ' ') {
                if (strlen(line) >= 0xE) {
                    line += 0x80;
                    row++;
                    col = 0;
                }
            }
            if (*src == '\\' && src[1] == 'n') {
                line += 0x80;
                row++;
                col = 0;
                src++;
            } else if (*src == '\n') {
                line += 0x80;
                row++;
                col = 0;
            } else {
                line[col] = *src;
                col++;
            }
            if (row >= 6) {
                break;
            }
            src++;
        } while (*src != 0);
    }
    return 0xC;
}

// 0x8008F688
/* Move the menu selection D_80096EEA with the two direction buttons (masks D_80082B84 = previous, D_80082B86 = next) while the screen
 * is in state 0..2: plays sound 0x56 and wraps between `lo` and `hi`. */
void func_8008F688(int lo, int hi)
{
    if (D_80096456 < 2 || (s16)D_80096456 == 2) {
        if ((D_80082B84 & D_80082B48[0]) == 0) {
            func_8004209C(0x56);
            D_80096EEA--;
            if ((s16)D_80096EEA < (s16)lo) {
                D_80096EEA = hi;
            }
        }
        if ((D_80082B86 & D_80082B48[0]) == 0) {
            func_8004209C(0x56);
            D_80096EEA++;
            if ((s16)hi < (s16)D_80096EEA) {
                D_80096EEA = lo;
            }
        }
    }
}

// 0x8008F7A8
/* Screen 2 (main menu): move the selection between 0 and 2 (func_8008F688) and, when a select button is pressed in the idle state,
 * open the screen belonging to the selected entry: 0 -> 5, 1 -> 8, 2 -> 3 (anything else -> 2). */
void func_8008F7A8(void)
{
    int sel, next;

    func_8008F688(0, 2);
    if (D_80096456 != 0) {
        return;
    }
    if ((D_80082B7E & D_80082B48[0]) != 0 && (D_80082B8E & D_80082B48[0]) != 0) {
        return;
    }
    sel = D_80096EEA;
    if (sel == 1) {
        next = 8;
    } else if (sel < 2) {
        next = (sel == 0) ? 5 : 2;
    } else {
        next = (sel == 2) ? 3 : 2;
    }
    func_80093054(next);
}

// 0x8008F87C
/* Enter the memory card screen: ask the device (D_800965E4) which of the two ports hold a card and pick the next screen: no card ->
 * func_8008F520(1) result, two cards -> 0xA, exactly one card -> the result of the device's port lookup run through func_8008F520
 * (or 9 when the lookup fails); then build that screen (func_80093088). */
void func_8008F87C(void)
{
    u16 st[2];
    int cnt, next, r;

    D_80096ECE = 0;
    D_80096ED2 = 1;
    func_80093020();
    D_80096ED2 = 0;
    st[0] = D_800965E4->status(0);
    st[1] = D_800965E4->status(1);
    cnt = (st[0] != 0);
    if (st[1] != 0) {
        cnt++;
    }
    if (D_80096456 != 0) {
        return;
    }
    if ((u16)cnt == 0) {
        next = func_8008F520(1);
    } else if ((u16)cnt >= 2) {
        next = 0xA;
    } else {
        r = D_800965E4->find(st[0] == 0, 0);   /* the original leaves the second argument unset */
        next = (r != 0) ? func_8008F520(r) : 9;
    }
    func_80093088(next);
}

// 0x8008F98C
/* Screen 10 (load from a memory card): move the selection (0..2), refresh the card present flags D_80096F06 / D_80096F1E from
 * D_800963E0 (set when the port has NO card), go back to the main menu when no card is present at all or the back button is
 * pressed (selection 2); on a select button read the card of the selected port (0 or 1) through the device, run the result through
 * func_8008F520 and open the next screen (9 when the card gave nothing). */
void func_8008F98C(void)
{
    int sel, next, r;

    func_8008F688(0, 2);
    if (D_80096456 != 0) {
        return;
    }
    func_8008E0F8(0);
    if (D_800963E0 == 0) {
        func_80093054(2);
    }
    D_80096F06 = (D_800963E0 ^ 1) & 1;
    D_80096F1E = ((D_800963E0 >> 1) ^ 1) & 1;
    if ((D_80082B7C & D_80082B48[0]) == 0) {
        D_80096EEA = 2;
        func_80093054(2);
        return;
    }
    if ((D_80082B7E & D_80082B48[0]) != 0 && (D_80082B8E & D_80082B48[0]) != 0) {
        return;
    }
    sel = D_80096EEA;
    next = 2;
    if (sel == 0 || sel == 1) {
        if ((u16)D_800965E4->status(sel) != 0) {
            r = D_800965E4->find(sel, 0);
            next = func_8008F520(r);
            if (r == 0) {
                next = 9;
            }
        }
    }
    func_80093054(next);
}

// 0x8008FB54
/* Screen 12 (save to a memory card): like func_8008F98C but with three entries (0..3); the back button selects entry 3 and leaves,
 * a select button on entry 0..2 checks the card of that port (D_800965E4->check) and, when it is usable, writes to it
 * (D_800965E4->io) and opens screen 6. */
void func_8008FB54(void)
{
    int sel;

    D_80096ECE = 1;
    D_80096ED2 = 0;
    func_8008F688(0, 3);
    if (D_80096456 != 0) {
        return;
    }
    if ((D_80082B7C & D_80082B48[0]) == 0) {
        D_80096EEA = 3;
        func_80093054(2);
        return;
    }
    if ((D_80082B7E & D_80082B48[0]) != 0 && (D_80082B8E & D_80082B48[0]) != 0) {
        return;
    }
    sel = D_80096EEA;
    if (sel == 0 || sel == 1 || sel == 2) {
        if ((u16)D_800965E4->check(sel) == 0) {
            return;
        }
        D_800965E4->io(sel, D_80010000);
        func_80093054(6);
        return;
    }
    func_80093054(2);
}

// 0x8008FD48
/* Change the value *value with the two direction buttons (D_80082B88 = down by `step` but not below 0, D_80082B8A = up by `step`
 * but not above `max`), mirror it into D_800974B6 and play sound 0x56 when it changed. Returns 1 when a button was pressed. */
int func_8008FD48(u16 *value, int step, int max)
{
    int cur = *value;
    int v;

    if ((D_80082B88 & D_80082B48[0]) == 0) {
        v = cur - (u16)step >= 0 ? cur - step : 0;
        *value = v;
        D_800974B6 = v;
    } else if ((D_80082B8A & D_80082B48[0]) == 0) {
        v = cur + (u16)step;
        if (v >= (u16)max) {
            v = (u16)max;
        }
        *value = v;
        D_800974B6 = v;
    } else {
        return 0;
    }
    if (cur != *value) {
        func_8004209C(0x56);
    }
    return 1;
}

// 0x8008FE0C
/* Settings screen (options list D_8009641C entries): move the selection (func_8008F688), in the adjust state 5 change the value of
 * the selected entry with the direction buttons (0 = music volume, 1 = sound volume, 3 = a 0..0xFF value; each step plays / stores
 * through the sound functions and sets a changed bit in D_80069D82); a select button then acts on the entry: 0 / 1 / 3 open or
 * confirm the value (state 4 / 7 with the text of the entry and the start value for the slider D_800974B4 / B6), 2 = back to
 * the main options (func_80093054(4)), 4 = run the movie (credits) with the screen rebuilt afterwards, 5 = leave, others = back;
 * the back button always leaves to the previous screen. */
void func_8008FE0C(void)
{
    int is7 = (D_8009641C == 7);
    int state, sel;
    u16 v;
    int next;

    func_8008F688(0, (s16)(D_8009641C - 1));
    state = D_80096456;
    if (state == 0 || state == 5) {
        if (state == 5) {
            sel = D_80096EEA;
            if (sel == 1) {
                v = func_80040160();
                if ((u16)func_8008FD48(&v, 0x100, 0x1000) != 0) {
                    func_800401C4(v);
                    D_80069D82 |= 8;
                    func_8004209C(0x56);
                }
            } else if (sel == 0) {
                v = func_80043030();
                if ((u16)func_8008FD48(&v, 0x100, 0x1000) != 0) {
                    func_80042F70(v);
                    D_80069D82 |= 4;
                }
            } else if (sel == 3) {
                v = func_8003D4F0();
                if ((u16)func_8008FD48(&v, 0xF, 0xFF) != 0) {
                    func_8003D4D8((u8)v);
                    D_80069D82 |= 2;
                    func_80093A04(7);
                    func_80093A04(8);
                }
            }
        }
        if ((D_80082B7E & D_80082B48[0]) == 0 || (D_80082B8E & D_80082B48[0]) == 0) {
            sel = D_80096EEA;
            switch (sel) {
            case 0:
            case 1:
            case 3:
                if (D_80096456 == 5) {
                    D_80096456 = 4;
                    if (D_80096EEA == 1) {
                        D_800974BC = D_80071E8C;
                    } else if (D_80096EEA == 0) {
                        D_800974BC = D_80071E88;
                    } else if (D_80096EEA == 3) {
                        D_800974BC = D_80071E94;
                    } else {
                        break;
                    }
                    func_8004209C(0x56);
                } else {
                    D_80096456 = 7;
                    D_800974BC = D_80096570;
                    if (D_80096EEA == 1) {
                        D_800974B6 = func_80040160();
                        D_800974B4 = 0x1000;
                    } else if (D_80096EEA == 0) {
                        D_800974B6 = func_80043030();
                        D_800974B4 = 0x1000;
                    } else if (D_80096EEA == 3) {
                        D_800974B6 = func_8003D4F0();
                        D_800974B4 = 0xFF;
                    } else {
                        break;
                    }
                    func_8004209C(0x56);
                }
                break;
            case 2:
                func_800907A0();
                func_80093054(4);
                func_8004209C(0x56);
                break;
            case 4:
                func_8008E610();
                func_8004F558();
                Debug_ShowDebugInfo();
                func_80094D08(D_800968D4, 0);
                SetDispMask(0);
                DrawSync(0);
                func_8002D3E8();
                VSync(0);
                func_8009196C();
                func_8009196C();
                func_8004F558();
                func_8008E560();
                Debug_ShowDebugInfo();
                SetDispMask(1);
                func_80042C10(0x4000);
                break;
            case 5:
                next = 0xB;
                if (!is7) {
                    D_80096EEA = D_8009641C - 1;
                    next = 2;
                }
                func_80093054(next);
                break;
            default:
                func_80093054(2);
                break;
            }
        }
        if ((D_80082B7C & D_80082B48[0]) == 0) {
            func_80093054(2);
            D_80096EEA = D_8009641C - 1;
        }
    }
    if (D_80096456 == 0 && (D_80082B7C & D_80082B48[0]) == 0) {
        func_80093054(2);
        D_80096EEA = 6;
        D_80096EEA = D_8009641C - 1;
    }
}

// 0x80090318
/* Debug cursor: a button toggles the cursor on / off (D_800966CC); while on, the d-pad moves it over the 320 x 240 screen
 * (D_800966C8 = x, D_800966CA = y, wrapping at the edges; step 0x10 / 8 / 1 depending on the held modifier buttons) and two more
 * buttons change the value D_800966CE by an accelerating step (D_800966D0 doubles every 16th repeat, reset to 1 on release). */
void func_80090318(void)
{
    int step;

    if ((D_80082C60 & D_80082C2C) == 0) {
        D_800966CC = (D_800966CC == 0);
    }
    if (D_800966CC == 0) {
        return;
    }
    if ((D_80082C64 & D_80082C2A) == 0) {
        step = 0x10;
    } else if ((D_80082C66 & D_80082C2A) != 0) {
        step = 1;
    } else {
        step = 8;
    }
    if ((D_80082C6C & D_80082C2A) == 0) {
        D_800966C8 -= step;
        if ((s16)D_800966C8 < 0) {
            D_800966C8 = 0x13F;
        }
    } else if ((D_80082C6E & D_80082C2A) == 0) {
        D_800966C8 += step;
        if ((s16)D_800966C8 >= 0x140) {
            D_800966C8 = 0;
        }
    }
    if ((D_80082C68 & D_80082C2A) == 0) {
        D_800966CA -= step;
        if ((s16)D_800966CA < 0) {
            D_800966CA = 0xEF;
        }
    } else if ((D_80082C6A & D_80082C2A) == 0) {
        D_800966CA += step;
        if ((s16)D_800966CA >= 0xF0) {
            D_800966CA = 1;
        }
    }
    if ((D_80082C5A & D_80082C2A) == 0) {
        u16 old = D_800966D0;
        D_800966CE += old;
        D_800966D2++;
        if ((D_800966D2 & 0xF) == 0xF) {
            D_800966D0 = old * 2;
        }
    } else if ((D_80082C5E & D_80082C2A) == 0) {
        u16 old = D_800966D0;
        D_800966CE -= old;
        D_800966D2++;
        if ((D_800966D2 & 0xF) == 0xF) {
            D_800966D0 = old * 2;
        }
    } else {
        D_800966D0 = 1;
        D_800966D2 = 0;
    }
}

// 0x800905BC
/* Draw the debug cursor (see func_80090318) while it is enabled: a red / grey gouraud crosshair of two 8 pixel lines at (D_800966C8,
 * D_800966CA) linked into the first ordering table slot, plus the text with x, y and the value D_800966CE at (16, 16). */
void func_800905BC(void)
{
    char buf[0x40];
    LineG3 *p;
    u16 x, y;

    if (D_800966CC == 0) {
        return;
    }
    y = D_800966CA;
    PRIM_TAKE(p, LineG3);
    x = D_800966C8;
    *(u32 *)&p->r0 = 0xAAAAAA;
    *(u32 *)&p->r1 = 0xFF0000;
    *(u32 *)&p->r2 = 0xAAAAAA;
    p->y0 = y - 4;
    p->y1 = y;
    p->y2 = y + 4;
    p->x0 = x;
    p->x1 = x;
    p->x2 = x;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 0);
    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xAAAAAA;
    *(u32 *)&p->r1 = 0xFF0000;
    *(u32 *)&p->r2 = 0xAAAAAA;
    p->x0 = x - 4;
    p->y0 = y;
    p->x1 = x;
    p->y1 = y;
    p->x2 = x + 4;
    SetLineG3(p);
    p->y2 = y;
    OVL1_PRIM_LINK_AT(p, 0);
    sprintf(buf, D_8008CF90, (s16)x, (s16)y, (s16)D_800966CE);
    Text_Draw(1, 0x10, 0x10, buf);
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

// 0x80090838
/* Screen 4 (options): in the idle state (D_80096EE0 == 0) read the d-pad direction (D_80096EE6) and step the selected entry
 * D_80096EE4 through the six entries 0..5 with the two shoulder buttons (wrapping, click sound 0x56, state 3 = moving); run the debug
 * cursor; a confirm button (D_80082B8E, optionally saved through func_80044484 with the entry number and flag bit 0 of D_80069D82)
 * or the other confirm / back buttons leave with state 6. State 7 returns to the main menu list (func_80093088(3)). */
void func_80090838(void)
{
    int st;

    D_80096578 = 0;
    if (D_80096456 != 0) {
        return;
    }
    st = D_80096EE0;
    if (st != 0) {
        if (st == 7) {
            func_80093088(3);
            D_80096EEA = 0;
            D_80096ED0 = 1;
        }
        return;
    }
    D_80096EE6 = func_800907CC();
    if ((D_80082B88 & D_80082B48[0]) == 0) {
        D_80096EE5 = D_80096EE4 - 1;
        if ((s8)D_80096EE5 < 0) {
            D_80096EE5 = 5;
        }
        func_8004209C(0x56);
        D_80096EE0 = 3;
    } else if ((D_80082B8A & D_80082B48[0]) == 0) {
        D_80096EE5 = D_80096EE4 + 1;
        if ((s8)D_80096EE5 == 6) {
            D_80096EE5 = 0;
        }
        func_8004209C(0x56);
        D_80096EE0 = 3;
    }
    func_80090318();
    if ((D_80082B8E & D_80082B48[0]) == 0 || (D_80082B8C & D_80082B48[0]) == 0 || (D_80082B7C & D_80082B48[0]) == 0) {
        func_8004209C(0x56);
        if ((D_80082B8E & D_80082B48[0]) == 0) {
            func_80044484((u16)(s8)D_80096EE4);
            D_80069D82 |= 1;
        }
        D_80096EE0 = 6;
    }
}

// 0x80090A3C
/* Draw the selection marker model (id 0x136, 64 units) at screen position (x, y) with depth z: rotation of -0x400 around x and
 * angle / 2 around z, colour taken from the table D_800965F0 by the saved selection D_80096EE4. */
void func_80090A3C(int x, int y, int z, int angle)
{
    s16 rot[3];
    Matrix mat;

    rot[0] = -ANGLE_QUARTER;
    rot[1] = 0;
    rot[2] = (s16)angle / 2;
    func_8002E494(rot, &mat);
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = z;
    func_8003B5C0((s16)x, (s16)y, 0x136, &mat, (u8 *)&D_800965F0[(s8)D_80096EE4], 0x40);
}

// 0x80090AF4
/* Draw a semi-transparent shade over the rectangle `box` (the highlight / drop shadow of a menu entry): a TILE linked into ordering
 * table slot 3 followed by a draw mode change. With `shadow` == 0 the rectangle is grown by 1 / 2 pixels horizontally and drawn
 * dark (colour 0x111111, blend mode 2), otherwise it is grown by 3 / 2 pixels and drawn with colour 0x800000 (blend mode 0).
 * The first two arguments are not used. */
void func_80090AF4(int unused0, int unused1, const Rect *box, int shadow)
{
    Rect r;
    Ovl1Tile *tile;
    u32 *mode;
    u32 colour;
    u16 tpage;

    r.x = box->x;
    r.y = box->y;
    r.w = box->w;
    r.h = box->h;
    if ((u16)shadow == 0) {
        colour = 0x111111;
        tpage = GetTPage(1, 2, 0, 0) & 0xFFFF;
        r.x = r.x - 1;
        r.w = r.w + 2;
    } else {
        colour = 0x800000;
        tpage = GetTPage(1, 0, 0, 0) & 0xFFFF;
        r.x = r.x - 3;
        r.y = r.y - 2;
        r.w = r.w + 6;
        r.h = r.h + 4;
    }
    PRIM_TAKE(tile, Ovl1Tile);
    *(u32 *)&tile->r = colour;
    tile->x = r.x;
    tile->y = r.y;
    tile->w = r.w;
    tile->h = r.h;
    SetTile(tile);
    tile->code |= 2;
    OVL1_PRIM_LINK_AT(tile, 3);
    mode = (u32 *)D_8006A098;
    D_8006A098 += 0xC;
    D_80069FC8++;
    SetDrawMode(mode, 0, 1, tpage, 0);
    OVL1_PRIM_LINK_AT(mode, 3);
}

// 0x80090CFC
/* Draw the leader line from a menu entry's box (x, y, w, h in `e`) to the point (x1, y2): two one pixel apart LINE_G3 strips, white
 * to light red to red, starting at the left edge (mode 1 and others), the right edge (mode 2) or the nearer edge (mode 0), running
 * horizontally to the middle between the start and x1 and then to (x1, y2); linked into ordering table slot 2. */
void func_80090CFC(const u16 *e, int x1, int y2, int mode)
{
    int start, half, ymid;
    u16 ex1 = x1;
    u16 ey2 = y2;
    LineG3 *p;

    if (mode == 1 || (mode != 0 && mode != 2)) {
        start = e[0];
    } else if (mode == 2) {
        start = e[0] + e[2];
    } else {
        int w = (s16)e[2];
        start = e[0] - 2;
        if ((s16)start + w < (s16)x1) {
            start = w + e[0];
        }
    }
    half = ((s16)ex1 - (s16)start) / 2;
    ymid = e[1] + (s16)e[3] / 2;

    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xFFFFFF;
    *(u32 *)&p->r1 = 0xFFAAAA;
    p->x0 = start;
    p->y0 = ymid - 1;
    p->x1 = start + half;
    p->y1 = ymid - 1;
    *(u32 *)&p->r2 = 0xFF4040;
    p->x2 = ex1;
    p->y2 = ey2;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 2);

    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xFFFFFF;
    *(u32 *)&p->r1 = 0xFFAAAA;
    *(u32 *)&p->r2 = 0xFF4040;
    p->x0 = start;
    p->y0 = ymid;
    p->x1 = start + half;
    p->y1 = ymid;
    p->x2 = ex1;
    p->y2 = ey2 + 1;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 2);
}

// 0x80090F70
/* Draw the options screen: the page title "<n>" (D_8008CF9C with the page D_80096EE4 + 1) with its frame at the top, then the 12 option
 * boxes (records D_8008CD88): the text of every option (picked by the d-pad direction D_80096EE6 and the page from the tables
 * D_8008CCA8 / D_80024880) is placed between the start and end point of its record, scaled by `progress` (ONE = at the end), aligned
 * by the record's mode, framed (func_80090AF4, highlighted for the current option) and printed; with `draw` set the leader line to
 * the option's vertex of the model 0x136 is drawn too (func_80090CFC). Finally the footer text and the restored screen offset. */
void func_80090F70(int draw, int progress)
{
    const u32 *model = (const u32 *)Models_GetEntry(0x136);
    const s16 *vtxIdx = (const s16 *)model[6];
    const u8 *xy = (const u8 *)model[4];
    const u8 *zt = (const u8 *)model[5];
    s16 rot[3];
    u8 mat[0x20];
    char buf[0x20];
    Rect rect;
    Ovl1SVec sv;
    s32 sxy, pp;
    const char *text;
    int i, k, x, y, flag;
    const Ovl1Slot16 *rec;

    rot[0] = -ANGLE_QUARTER;
    rot[1] = 0;
    rot[2] = 0;
    func_8002E494(rot, mat);
    ((s32 *)(mat + 0x14))[0] = 0;
    ((s32 *)(mat + 0x14))[1] = 0;
    ((s32 *)(mat + 0x14))[2] = (s16)D_800966CE;
    PushMatrix();
    SetGeomOffset(0xA0, 0x8C);
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    sprintf(buf, D_8008CF9C, D_80071F60, (s8)D_80096EE4 + 1);
    func_8003DD44(0xFF, buf, &rect);
    rect.x = rect.x + 0x88;
    rect.y = rect.y + 0x1E - (((s16)progress * 15 * 2 + 0xA) >> 12);
    func_80090AF4((int)buf, 0xFF, &rect, 0);
    Text_Draw(0xFF, rect.x, rect.y, buf);
    text = D_80071F18;
    for (i = 0; (s16)i < 12; i++) {
        switch (D_80096EE6) {
        case 1:
        case 2:
            text = (const char *)D_80071DB8[D_8008CCA8[D_80096EE6 * 16 + i]];
            break;
        default:
            for (k = 0; (s16)k < 16; k++) {
                if ((s16)i == D_80024880[(s8)D_80096EE4 * 16 + k]) {
                    text = (const char *)D_80071DB8[D_8008CCA8[D_80096EE6 * 16 + k]];
                    break;
                }
            }
            break;
        }
        func_8003DD44(1, text, &rect);
        rec = &D_8008CD88[(s16)i];
        x = rec->x0 + (((s16)progress * (s16)(rec->x1 - rec->x0)) >> 12);
        y = rec->y0 + (((s16)progress * (s16)(rec->y1 - rec->y0)) >> 12);
        flag = 0;
        if (rec->mode == 1) {
            flag = 0;
        } else if (rec->mode == 0) {
            x = x - (s16)rect.w / 2;
            y = y - (s16)rect.h / 2;
        } else if (rec->mode == 2) {
            x = x - (u16)rect.w;
        }
        rect.x = x;
        rect.y = y;
        if ((s16)i < 5) {
            flag = (D_80096EE6 == D_800965E8[(s16)i]);
        }
        func_80090AF4((int)text, 1, &rect, flag);
        Text_Draw(1, (s16)x, (s16)y, text);
        if ((u16)draw != 0) {
            rec = &D_8008CD88[(s16)i];
            k = vtxIdx[rec->vtx];
            sv.x = *(const u16 *)(xy + k * 4);
            sv.y = *(const u16 *)(xy + k * 4 + 2);
            sv.z = *(const u16 *)(zt + k * 2);
            RotTransPers(&sv, &sxy, &pp, &pp);
            func_80090CFC((const u16 *)&rect, (s16)sxy, (s16)(sxy >> 16), rec->mode);
        }
    }
    Text_Draw(1, 0x24, 0xD4, D_80071F5C);
    SetGeomOffset(0xA0, 0x78);
    PopMatrix();
}

// 0x800913F4
/* Draw the scroll bar marker: map the position `pos` between D_800966CE and 0xCE4 onto the bar (ONE based fraction) and draw the
 * marker sprite of texture page 8 at x = 0x62 (func_800932D8). */
void func_800913F4(int pos)
{
    int base = (s16)D_800966CE;
    int frac = (s16)((((s16)pos - base) << 12) / (0xCE4 - base));
    int y = ((frac * 39) >> 11) - 0x30;
    PolyFT4 *prim;
    u8 *tex = Texture_GetUnkOffset(8);

    func_800932D8(&prim, 0x62, y, tex + 0x110, D_80069DEC, D_80096454);
}

// 0x800914B4
/* Per frame update of the options / credits scroll animation (state D_80096EE0): the marker model (func_80090A3C) and the scroll bar
 * (func_800913F4) move between the positions D_800966CE and 0xCE4 in steps of 0xE6 (D_80096958 = current position):
 * 0 = idle (draws the page with func_80090F70(1, 0)), 1 = start moving down, 2 = moving down (back to idle at the top),
 * 3 = start moving up (state 5 follows), 5 = moving up with a rotating marker, 4 = moving back, 6 = moving to the end,
 * 7 = finished. Always ends with the debug cursor drawing (func_800905BC). */
void func_800914B4(void)
{
    int base, q;

    switch (D_80096EE0) {
    case 1:
        D_80096EE0 = 2;
        D_80096ED0 = 0;
        D_80096958 = 0xCE4;
        func_800913F4(0xCE4);
        break;
    case 2:
        D_80096958 -= 0xE6;
        base = (s16)D_800966CE;
        if (!(base < (s16)D_80096958)) {
            D_80096EE0 = 0;
            D_80096958 = base;
        }
        func_80090A3C(0xA0, 0x8C, (s16)D_80096958, 0);
        func_800913F4((s16)D_80096958);
        break;
    case 6:
        D_80096958 += 0xE6;
        if ((s16)D_80096958 >= 0xCE4) {
            D_80096EE0 = 7;
            D_80096958 = 0xCE4;
        }
        func_80090A3C(0xA0, 0x8C, (s16)D_80096958, 0);
        func_800913F4((s16)D_80096958);
        break;
    case 0:
        func_80090A3C(0xA0, 0x8C, (s16)D_800966CE, 0);
        func_80090F70(1, 0);
        break;
    case 3:
        D_80096EE0 = 5;
        D_80096958 = D_800966CE;
        /* fall through */
    case 5:
        D_80096958 += 0xE6;
        if ((s16)D_80096958 >= 0xCE4) {
            D_80096958 = 0xCE4;
            D_80096EE0 = 4;
            D_80096EE4 = D_80096EE5;
        }
        base = (s16)D_800966CE;
        q = (s16)((((s16)D_80096958 - base) << 12) / (0xCE4 - base));
        func_80090A3C(0xA0, 0x8C, (s16)D_80096958, q);
        func_80090F70(0, q);
        break;
    case 4:
        D_80096958 -= 0xE6;
        base = (s16)D_800966CE;
        if (!(base < (s16)D_80096958)) {
            D_80096EE0 = 0;
            D_80096958 = base;
        }
        base = (s16)D_800966CE;
        q = (((s16)D_80096958 - base) << 12) / (0xCE4 - base);
        func_80090A3C(0xA0, 0x8C, (s16)D_80096958, (s16)(0x2000 - q));
        func_80090F70(0, (s16)q);
        break;
    default:
        break;
    }
    func_800905BC();
}

// 0x80091794
/* Leave the current screen (func_80093054 with state 2) as soon as any of the three 'back' buttons (masks D_80082B8E, D_80082B7C,
 * D_80082B7E) is pressed. */
void func_80091794(void)
{
    u16 pad = D_80082B48[0];
    if ((D_80082B8E & pad) == 0 || (D_80082B7C & D_80082B48[0]) == 0 || (D_80082B7E & D_80082B48[0]) == 0) {
        func_80093054(2);
    }
}

// 0x80091810
/* Input handling of the carousel screen: in states 1..3 the two shoulder-type buttons (masks D_80082B88 / D_80082B8A) start turning
 * the carousel (state 1 / 2, click sound 0x56); in state 3 (idle) the 'back' button (D_80082B7C) leaves with state 5, and the
 * 'select' buttons (D_80082B7E / D_80082B8E) confirm the front item: sound 0x56, state 5, func_8002CD80 with the item number and
 * func_80042C10(0x4000). */
void func_80091810(void)
{
    int state = D_80096460;

    D_80096578 = 0;
    if (state < 4 && state != 0) {
        if ((D_80082B88 & D_80082B48[0]) == 0) {
            D_80096460 = 1;
            func_8004209C(0x56);
        }
        if ((D_80082B8A & D_80082B48[0]) == 0) {
            D_80096460 = 2;
            func_8004209C(0x56);
        }
    }
    if (D_80096460 != 3) {
        return;
    }
    if ((D_80082B7C & D_80082B48[0]) == 0) {
        D_80096460 = 5;
        return;
    }
    if ((D_80082B7E & D_80082B48[0]) != 0 && (D_80082B8E & D_80082B48[0]) != 0) {
        return;
    }
    func_8004209C(0x56);
    D_80096460 = 5;
    func_8002CD80((u16)D_80096968[(s16)D_8009645C]);
    func_80042C10(0x4000);
}

// 0x8009196C
/* Frame end of the front end: draw the sprite layer (func_8008EEDC), wait for the GPU and the vblank, show the finished buffer
 * (PutDispEnv / PutDrawEnv), swap the two display buffers, send the ordering tables of the buffer that was just finished to the GPU
 * and clear the tables of the new drawing buffer, then point the primitive allocator (D_8006A08C / 98 / 9C) at its main table. */
void func_8009196C(void)
{
    int i;
    OtBuf *ob;

    func_8008EEDC();
    DrawSync(0);
    VSync(0);
    ResetRCnt(0xF2000001);
    PutDispEnv(D_8006A090);
    PutDrawEnv(&D_8006A090->clipX);
    D_8006A090 = D_8006A090->next;
    D_8006A0A0 = D_8006A0A0->next;
    for (i = 0; i < 8; i++) {
        ob = (OtBuf *)D_8006A090->slots[i];
        if (ob != 0) {
            DrawOTag(ob->ot + ob->length - 1);
        }
        ob = (OtBuf *)D_8006A0A0->slots[i];
        if (ob != 0) {
            ClearOTagR(ob->ot, ob->length);
            ob->f0C = ob->f08;
        }
    }
    ob = (OtBuf *)D_8006A0A0->slots[4];
    D_8006A098 = ob->f0C;
    D_8006A08C = (u32)ob->ot;
    D_8006A094 = 4;
    D_8006A09C = ob->f10;
}

// 0x80091AE0
/* Draw the 3D object `obj` (position VECTOR at +0, rotation at +0x10, model header pointer at +0x34) when it is far enough in front
 * (z > 0x100): build the draw request from the model header (texture rectangles, vertex tables, faces) and the flags
 * (bit 0 = `bright` != 0, bit 1 = `dark` != 0), set the rotation / translation matrices and render it with func_80091BA8. */
void func_80091AE0(u8 *obj, u16 bright, u16 dark, const u8 *colour)
{
    Ovl1Model req;
    u8 mat[0x20];
    const u32 *hdr = *(const u32 **)(obj + 0x34);
    u32 flags = (bright != 0);

    if (dark != 0) {
        flags |= 2;
    }
    req.tex = (const u8 *)hdr[3];
    req.colour = colour;
    req.xy = (const u16 *)hdr[4];
    req.z = (const u16 *)hdr[5];
    req.faces = (const Ovl1Face *)hdr[2];
    req.flags = flags;
    PushMatrix();
    if (*(s32 *)(obj + 8) > 0x100) {
        func_8002E494(obj + 0x10, mat);
        TransMatrix(mat, obj);
        SetRotMatrix(mat);
        SetTransMatrix(mat);
        func_80091BA8(&req);
    }
    PopMatrix();
}

// 0x80091BA8
/* Draw a model: for every face of the list (12 byte records, until one with bit 7 of flagA) transform its three or four vertices
 * (RotTransSV into camera space for the shading, RotNclip3 / 4 for the screen coordinates and the back face test); visible
 * faces get a flat shaded POLY_FT3 / FT4 (code 0x24 / 0x2C) whose colour comes from the angle between the face normal and the
 * direction to the light point D_80096ED8..DC: with a base colour (r->colour[0] != 0) the colour is lightened by the squared
 * and fourth power of the lighting factor, without one it is taken from the colour table D_8009638C.., optionally brightened /
 * darkened by r->flags. The primitive is linked into the ordering table at depth / 8. */
void func_80091BA8(Ovl1Model *r)
{
    const Ovl1Face *face = r->faces;
    Ovl1SVec in[4];
    Ovl1SVec out[4];
    Vec3 e1, e2, cross, nrm, lnrm;
    s32 nclipP, otz, flag;
    long nclip;
    u8 col[4];
    int n, i, t, sq, sq2, sq4, dot, R, G, B;
    const u8 *tex;
    u32 *prim;

    do {
        n = (face->flagB & 1) ? 3 : 4;
        for (i = 0; i < n; i++) {
            in[i].x = *(const u16 *)((const u8 *)r->xy + face->idx[i] * 4);
            in[i].y = *(const u16 *)((const u8 *)r->xy + face->idx[i] * 4 + 2) - 0x18;
            in[i].z = *(const u16 *)((const u8 *)r->z + face->idx[i] * 2);
            RotTransSV(&in[i], &out[i], &flag);
        }
        if (n == 4) {
            PolyFT4 *p;
            PRIM_TAKE(p, PolyFT4);
            prim = (u32 *)p;
            nclip = RotNclip4(&in[1], &in[0], &in[2], &in[3], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2, (s32 *)&p->x3, &nclipP,
                              &otz, &flag);
        } else {
            Ovl1PolyFT3 *p;
            PRIM_TAKE(p, Ovl1PolyFT3);
            prim = (u32 *)p;
            nclip = RotNclip3(&in[1], &in[0], &in[2], (s32 *)&p->x0, (s32 *)&p->x1, (s32 *)&p->x2, &nclipP, &otz, &flag);
        }
        if (nclip > 0) {
            e1.x = out[0].x - out[1].x;
            e1.y = out[0].y - out[1].y;
            e1.z = out[0].z - out[1].z;
            e2.x = out[2].x - out[1].x;
            e2.y = out[2].y - out[1].y;
            e2.z = out[2].z - out[1].z;
            OuterProduct0(&e2, &e1, &cross);
            VectorNormal(&cross, &nrm);
            e1.x = D_80096ED8 - out[0].x;
            e1.y = D_80096EDA - out[0].y;
            e1.z = D_80096EDC - out[0].z;
            VectorNormal(&e1, &lnrm);
            dot = ((nrm.x * lnrm.x) >> 12) + ((nrm.y * lnrm.y) >> 12) + ((nrm.z * lnrm.z) >> 12);
            t = (dot + ONE) >> 1;
            if (t > ONE) {
                t = ONE;
            } else if (t < 0) {
                t = 0;
            }
            sq = (t * t) >> 12;
            if (r->colour[0] != 0) {
                int c0 = r->colour[0], c1 = r->colour[1], c2 = r->colour[2];

                col[0] = c0 + ((c0 * sq) >> 12);
                col[1] = c1 + ((c1 * sq) >> 12);
                col[2] = c2 + ((c2 * sq) >> 12);
                sq2 = (sq * sq) >> 12;
                sq4 = (sq2 * sq2) >> 12;
                R = col[0] + ((c0 * sq4) >> 12);
                if (R >= 0x100) {
                    R = 0xFF;
                }
                col[0] = R;
                G = col[1] + ((c1 * sq4) >> 12);
                if (G >= 0x100) {
                    G = 0xFF;
                }
                col[1] = G;
                B = col[2] + ((c2 * sq4) >> 12);
                if (B >= 0x100) {
                    B = 0xFF;
                }
                col[2] = B;
            } else {
                sq2 = (sq * sq) >> 12;
                sq4 = (sq2 * sq2) >> 12;
                col[0] = D_8009638C + ((u32)(D_80096398 * sq) >> 12);
                col[1] = D_80096390 + ((u32)(D_8009639C * sq) >> 12);
                col[2] = D_80096394 + ((u32)(D_800963A0 * sq) >> 12);
                col[0] = col[0] + ((u32)(D_800963A4 * sq4) >> 12);
                col[1] = col[1] + ((u32)(D_800963A8 * sq4) >> 12);
                col[2] = col[2] + ((u32)(D_800963AC * sq4) >> 12);
                if (r->flags & 1) {
                    R = col[0] + D_800963B0;
                    if (R >= 0x100) {
                        R = 0xFF;
                    }
                    col[0] = R;
                    G = col[1] + D_800963B4;
                    if (G >= 0x100) {
                        G = 0xFF;
                    }
                    col[1] = G;
                    B = col[1] + D_800963B8;
                    if (B >= 0x100) {
                        B = 0xFF;
                    }
                    col[2] = B;
                }
                if (r->flags & 2) {
                    R = col[0] - D_800963B0;
                    if (R < 0x50) {
                        R = 0x50;
                    }
                    col[0] = R;
                    G = col[1] - D_800963B4;
                    if (G < 0x50) {
                        G = 0x50;
                    }
                    col[1] = G;
                    B = col[1] - D_800963B8;
                    if (B < 0x50) {
                        B = 0x50;
                    }
                    col[2] = B;
                }
            }
            tex = r->tex + (face->tex & 0x1FFF) * 16;
            prim[1] = *(u32 *)col;
            prim[3] = *(const u32 *)tex;
            prim[5] = *(const u32 *)(tex + 4);
            prim[7] = *(const u16 *)(tex + 8);
            if (n == 4) {
                prim[9] = *(const u16 *)(tex + 0xC);
                ((u8 *)prim)[3] = 9;
                ((u8 *)prim)[7] = 0x2C;
            } else {
                ((u8 *)prim)[3] = 7;
                ((u8 *)prim)[7] = 0x24;
            }
            OVL1_PRIM_LINK_AT(prim, otz / 8);
        }
    } while (!((face++)->flagA & 0x80));
}

// 0x8009235C
/* Move menu entry i one step towards its resting place: slide f06 to 0 in steps of 10, grow f0A by a quarter of the spacing until it
 * reaches the spacing, then spin f10 away (+-0x100 depending on the entry parity, with a click sound when it wraps). Returns 1 when
 * the entry is at rest, 0 while it still moves. */
int func_8009235C(int i)
{
    Ovl1Cursor *cur = &D_80096EF0[i];
    int rest = 1;

    if (cur->f06 > 0) {
        cur->f06 = cur->f06 - 10;
        rest = 0;
    } else if (cur->f06 < 0) {
        cur->f06 = cur->f06 + 10;
        rest = 0;
    }
    cur = &D_80096EF0[i];
    if (cur->f0A < D_80096454) {
        cur->f0A = cur->f0A + D_80096454 / 4;
        return 0;
    }
    if ((u16)(cur->f10 - 1) < 0xFF || (s16)cur->f10 >= 0xF01) {
        cur->f10 = 0;
        func_8004209C(0x58);
    }
    cur = &D_80096EF0[i];
    if (cur->f10 != 0) {
        cur->f10 = (i & 1) ? cur->f10 + 0x100 : cur->f10 - 0x100;
        rest = 0;
    }
    return rest;
}

// 0x8009248C
/* Animate entry i of a menu list while it flies out (screen state 2): spin its angle by 0x100 per frame until it reaches 0xC00 and
 * draw its sprite (func_800934D0) shrinking while it turns (the scale follows the angle); once the angle is 0xC00 let it drift
 * down by a twelfth of the list spacing per frame, scaling its horizontal offset, and finally draw it one last time in the
 * highlighted colour (D_8008CFDC). Returns 1 when the entry has finished, 0 while it moves. Fatal error in any other state. */
int func_8009248C(int i)
{
    int rest = 1;
    u8 *tex;
    Ovl1Cursor *cur;
    PolyFT4 *out;
    int a, step, d, q;
    u8 colour[4];

    if (D_80096456 != 2) {
        CORE_FAIL(D_8008CE88, 0x1154);
    }
    tex = (u8 *)Texture_GetUnkOffset(8);
    cur = &D_80096EF0[i];
    if ((u32)((cur->angle & 0xFFF) - 0xB01) < 0x1FF) {
        cur->angle = 0xC00;
    }
    if ((s16)cur->angle != 0xC00) {
        cur->angle = cur->angle + 0x100;
        a = (s16)cur->angle;
        rest = 0;
        step = a - 0x800;
        if (step < 0) {
            step = a - 0x701;
        }
        func_800934D0(&out, &cur->f06, D_800966D4, tex + 0x120, D_80069DEC, (int)((u32)(step >> 8) << 26) >> 16, 0);
        return rest;
    }
    d = (s16)D_80096454 / 12;
    cur->f0A = cur->f0A - d;
    if ((s16)d < (s16)cur->f0A) {
        q = (s16)cur->f0A / (s16)d;
        if (q != 0) {
            cur->f08 = (s16)cur->f08 - (s16)cur->f08 / q;
        }
        func_800934D0(&out, &cur->f06, D_800966D4, tex + 0x120, D_80069DEC, ONE, 0);
        return 0;
    }
    colour[0] = D_8008CFDC[0];
    colour[1] = D_8008CFDC[1];
    colour[2] = D_8008CFDC[2];
    colour[3] = D_8008CFDC[3];
    cur->f0A = 0;
    cur->f08 = 0;
    func_800934D0(&out, &cur->f06, D_800966D4, tex + 0x120, colour, ONE / 2, 1);
    return rest;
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

// 0x80092800
/* Draw the text of the current menu entry D_800974C0 as 3D letters: the width of the text (sum of the letter widths D_80096470, a
 * space is 0x1E, plus 4 per letter) centres it on the entry's position; every letter model (Models_GetEntry) is rotated with the
 * entry's rotation and drawn with func_80091AE0 (the selected entry is drawn bright, in the select states 5 / 6 with the blinking
 * colour tables). For the selected entry in state 0xA with some device results (func_8002CD74 == 2 / 3) the flat text is
 * printed instead (func_8004B3E4) and the cursor advances by 0xE. */
void func_80092800(void)
{
    Ovl1Cursor *cur = &D_80096EF0[D_800974C0];
    int selected = (D_800974C0 == D_80096EEA);
    int blink = 0;
    int width = 0;
    int i, len;
    Ovl1SVec vec, outv;
    u8 mat[0x20];
    Ovl1Obj obj;
    u8 c;
    const u8 *colour;

    if (D_800974B4 != 0) {
        blink = ((s8)cur->len * (s16)D_800974B6) / D_800974B4;
    }
    len = (s8)cur->len;
    for (i = 0; i < len; i++) {
        c = func_8008E070(D_80096EF0[D_800974C0].text[i]);
        if (c == ' ') {
            width += 0x1E;
        } else {
            width = D_80096470[c] + width + 4;
        }
        len = (s8)D_80096EF0[D_800974C0].len;
    }
    cur = &D_80096EF0[D_800974C0];
    obj.rot[0] = cur->angle;
    obj.rot[1] = cur->f10;
    obj.rot[2] = cur->f12;
    func_8002E494(&cur->angle, mat);
    vec.x = -((u16)width >> 1);
    vec.y = 0;
    vec.z = 0;
    if ((func_8002CD74() == 2 || func_8002CD74() == 3) && D_80096574 == 0xA) {
        if (selected) {
            func_8003D748(0xFF, D_800966EC, D_800966ED, D_800966EE);
        } else {
            func_8003D748(0xFF, D_800966E8, D_800966E9, D_800966EA);
        }
        D_80069F0C = 0;
        func_8004B3E4((s16)D_80096EEC, D_80096EF0[D_800974C0].text);
        D_80069F0C = 1;
        func_8003D748(0xFF, 0x80, 0x80, 0x80);
        D_80096EEC += 0xE;
        return;
    }
    len = (s8)D_80096EF0[D_800974C0].len;
    for (i = 0; i < len; i++) {
        c = func_8008E070(D_80096EF0[D_800974C0].text[i]);
        if (c == ' ') {
            vec.x += 0x1E;
        } else {
            ApplyMatrixSV(mat, &vec, &outv);
            cur = &D_80096EF0[D_800974C0];
            obj.pos[0] = cur->f06 + outv.x;
            obj.pos[1] = cur->f08 + outv.y;
            obj.pos[2] = cur->f0A + outv.z;
            vec.x = vec.x + D_80096470[c] + 4;
            obj.model = Models_GetEntry(c);
            if (selected && (u16)(D_80096456 - 5) < 2) {
                colour = (blink > 0) ? D_800966DC : D_800966E0;
                blink--;
            } else {
                colour = D_800966E4;
            }
            if (obj.model != 0) {
                func_80091AE0((u8 *)&obj, selected, D_80096EF0[D_800974C0].f16, colour);
            }
        }
        len = (s8)D_80096EF0[D_800974C0].len;
    }
}

// 0x80092CF0
/* Attach the pending text D_800974BC to the current menu entry (D_80096EEA): store the pointer and its length, set the entry angle
 * to 0x400, clear the pending text and play sound 0x58. Fatal error when no text is pending. */
void func_80092CF0(void)
{
    char *text;
    int len = 0;

    D_80096EF0[D_80096EEA].angle = 0x400;
    if (D_800974BC == 0) {
        CORE_FAIL(D_8008CE88, 0x1272);
    }
    text = D_800974BC;
    D_80096EF0[D_80096EEA].text = text;
    if (*text != 0) {
        while (*++text != 0) {
            len++;
        }
        len++;
    }
    D_80096EF0[D_80096EEA].len = len;
    D_800974BC = 0;
    func_8004209C(0x58);
}

// 0x80092E14
/* Per frame update of the menu list screens: for the `count` entries run the update of the current screen state D_80096456
 * (1 = slide in func_8009235C, 2 = func_8009248C, 3 / 6 = func_80092748, 4 / 7 = func_80092710, the last three only for the
 * selected entry D_80096EEA), drawing each entry (func_80092800) on the scratchpad stack. When an entry update reports completion
 * the screen advances: state 3 builds the next list (func_80093088), 5 -> 3 / 7 -> 6 after func_80092CF0, 6 -> 5, anything
 * else back to 0. Finishes with the frame end (func_8009196C) and the tick update (func_800927C4). */
void func_80092E14(int unused, int count, int flag)
{
    int i;
    int done = 0;

    D_80096ECC = flag;
    for (i = 0; i < (u16)count; i++) {
        switch ((s16)(D_80096456 - 1)) {
        case 0:
            done = func_8009235C(i);
            break;
        case 1:
            if (i == D_80096EEA) {
                done = func_8009248C(i);
            }
            break;
        case 2:
        case 5:
            if (i == D_80096EEA) {
                done = func_80092748(i);
            }
            break;
        case 3:
        case 6:
            if (i == D_80096EEA) {
                done = func_80092710(i);
            }
            break;
        default:
            break;
        }
        D_800974C0 = i;
        D_8006A088 = SetSp(0x1F8003F8);
        func_80092800();
        SetSp(D_8006A088);
    }
    if ((u16)done != 0) {
        switch (D_80096456) {
        case 2:
            func_80093088(D_800974B8);
            break;
        case 4:
            func_80092CF0();
            D_80096456 = 3;
            break;
        case 6:
            D_80096456 = 5;
            break;
        case 7:
            func_80092CF0();
            D_80096456 = 6;
            break;
        default:
            D_80096456 = 0;
            break;
        }
    }
    func_8009196C();
    func_800927C4();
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

// 0x80093088
/* Build the menu of screen `screen`: find its entry in the screen table D_80096404 (an unknown id just clears D_80096456 and returns), then
 * for every item create the cursor record D_80096EF0[i] (text pointer, text length, start position and angle), the text coming from the
 * language table D_80071DB8, from D_80096BB0 or, for ids 0..6 with bit 15 set, from the device (D_800965E4->getText). */
void func_80093088(int screen)
{
    int idx, i;
    Ovl1Screen *e;
    Ovl1Cursor *cur;

    for (idx = 0; idx < 5; idx++) {
        if (D_80096404[idx].id == screen) {
            break;
        }
    }
    D_80096574 = screen;
    if (idx >= 5) {
        D_80096456 = 0;
        return;
    }
    e = &D_80096404[idx];
    D_80096456 = 1;
    D_80096EEA = 0;
    D_80096454 = e->spacing;
    for (i = 0; i < (s16)e->count; i++) {
        u16 id = D_80096404[idx].items[i];
        char *text;
        int len = 0;

        cur = &D_80096EF0[i];
        if (id & 0x8000) {
            id &= 0x7FFF;
            if (id < 7) {
                cur->text = D_800965E4->getText(id);
            } else {
                cur->text = (char *)D_80096BB0 + id * 0x80;
            }
        } else {
            cur->text = (char *)D_80071DB8[id];
        }
        text = cur->text;
        if (*text != 0) {
            while (*++text != 0) {
                len++;
            }
            len++;
        }
        cur->len = len;
        cur->f16 = 0;
        cur->f06 = 0x50 + 0x28 * i;
        if ((i & 1) == 0) {
            cur->f06 = -(0x50 + 0x28 * i);
        }
        cur->angle = 0x800;
        cur->f08 = D_80096404[idx].xbase + 0x3C * i;
        cur->f0A = -(D_80096454 * (i + 1));
        cur->f10 = (i & 1) ? 0xC20 : 0x3E0;
        cur->f12 = 0;
    }
}

// 0x800932D8
/* Draw a flat textured sprite (POLY_FT4, code 0x2C): take a primitive from the buffer, fill the quad at (x, y) with the size of the texture
 * rectangle `tex` (u0, v0 at 0/1, u1 at 4, v1 at 9, clut at 2, tpage at 6), tint `rgb`, link it into the ordering table at depth / 32
 * (no bounds check on the low side) and store the primitive pointer in *out. Returns `out`. */
PolyFT4 **func_800932D8(PolyFT4 **out, int x, int y, const u8 *tex, const u8 *rgb, int depth)
{
    PolyFT4 *p;
    int w = (u8)(tex[4] - tex[0] + 1);
    int h = (u8)(tex[9] - tex[1] + 1);
    int slot;

    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex[0];
    p->v0 = tex[1];
    p->u1 = tex[0] + (tex[4] - tex[0] + 1);
    p->v1 = tex[1];
    p->u2 = tex[0];
    p->v2 = tex[1] + (tex[9] - tex[1] + 1);
    p->u3 = tex[0] + (tex[4] - tex[0] + 1);
    p->v3 = tex[1] + (tex[9] - tex[1] + 1);
    p->clut = *(u16 *)(tex + 2);
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->tpage = *(u16 *)(tex + 6);
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->r = rgb[0];
    p->g = rgb[1];
    p->b = rgb[2];
    p->len = 9;
    p->code = 0x2C;
    slot = (s16)depth / 32;
    if (slot >= 0x400) {
        slot = 0x3FF;
    }
    OVL1_PRIM_LINK_AT(p, slot);
    *out = p;
    return out;
}

// 0x800934D0
/* Draw a textured quad of the texture rectangle `tex` as a 3D sprite: its size (in texture pixels, scaled by `scale` / ONE, or
 * divided by it when `mode` is non-zero) gives the corners of a rectangle around the origin (D_80071C40), which is rotated by
 * `rot` and moved to `pos` with the GTE (func_8002E494 + RotTransPers4); the quad is a semi-transparent POLY_FT4 (code 0x2E) with the
 * colour word of `rgb`, linked into the ordering table at depth / 8 + 1. In mode != 0 the texture rectangle is shrunk to the
 * scaled size around its centre, otherwise the whole rectangle is used. The primitive pointer is returned in *out. */
void func_800934D0(PolyFT4 **out, const s16 *pos, const void *rot, const u8 *tex, const u8 *rgb, int scale, u16 mode)
{
    s32 vec[3];
    u8 mat[0x20];
    s32 sink0, sink1;
    PolyFT4 *p;
    int w = tex[4] - tex[0];
    int h = tex[9] - tex[1];
    int sw, sh;
    long otz;

    vec[0] = pos[0];
    vec[1] = pos[1];
    vec[2] = pos[2];
    if (mode != 0) {
        sw = (int)((u16)w << 12) / (s16)scale;
        sh = (int)((u16)h << 12) / (s16)scale;
    } else {
        sw = (u32)((u16)w * (s16)scale) >> 12;
        sh = (u32)((u16)h * (s16)scale) >> 12;
    }
    D_80071C40[0] = -sw;
    D_80071C40[4] = sw;
    D_80071C40[8] = -sw;
    D_80071C40[12] = sw;
    D_80071C40[1] = -sh;
    D_80071C40[5] = -sh;
    D_80071C40[9] = sh;
    D_80071C40[13] = sh;
    PushMatrix();
    TransMatrix(mat, vec);
    SetTransMatrix(mat);
    func_8002E494(rot, mat);
    SetRotMatrix(mat);
    PRIM_TAKE(p, PolyFT4);
    otz = RotTransPers4(&D_80071C40[4], &D_80071C40[0], &D_80071C40[8], &D_80071C40[12], (s32 *)&p->x1, (s32 *)&p->x0,
                        (s32 *)&p->x2, (s32 *)&p->x3, &sink0, &sink1);
    *(u32 *)&p->r = *(const u32 *)rgb;
    if (mode != 0) {
        int dw = ((u16)w - (u16)sw) >> 1;
        int dh = ((u16)h - (u16)sh) >> 1;

        p->u0 = tex[0] + dw;
        p->v0 = tex[1] + dh;
        p->u1 = tex[4] - dw;
        p->v1 = tex[5] + dh;
        p->u2 = tex[8] + dw;
        p->v2 = tex[9] - dh;
        p->u3 = tex[12] - dw;
        p->v3 = tex[13] - dh;
        p->clut = *(const u16 *)(tex + 2);
        p->tpage = *(const u16 *)(tex + 6);
    } else {
        *(u32 *)&p->u0 = *(const u32 *)tex;
        *(u32 *)&p->u1 = *(const u32 *)(tex + 4);
        *(u32 *)&p->u2 = *(const u16 *)(tex + 8);
        *(u32 *)&p->u3 = *(const u16 *)(tex + 12);
    }
    p->len = 9;
    p->code = 0x2E;
    OVL1_PRIM_LINK_AT(p, (otz / 8) + 1);
    PopMatrix();
    *out = p;
}
