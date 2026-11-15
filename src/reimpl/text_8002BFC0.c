/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-reorder-functions */
/* Unattributed code 0x8002BFC0-0x8002CA7C (segment text_8002BFC0): program entry (main), the loading screen
 * hooks, the frame timer event and the message text slots.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u16 D_80082B48[];         /* pad state: [0] = buttons now, [0x3C / 2] / [0x46 / 2] = button masks */
extern u16 D_80061C84[];         /* [0]: how many times the frame timer event is switched off */
extern u32 D_80071C60[];         /* [0]: the frame timer event */
extern u32 D_80071DB8[];         /* [0..0xAF]: message strings (addresses) of the debug texts, cleared by func_8002C730 */
extern u8 *D_800626EC[];         /* [7]: sub-file selectors (3 bytes each) of the message text files */

/* Loading screen progress bar: a gouraud quad in the data, its right edge follows the counter D_80061C88. */
typedef struct PolyG4 {
    u8 tagPad[3];
    u8 len;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
    u8 r3, g3, b3, pad3;
    s16 x3, y3;
} PolyG4;
extern PolyG4 D_80061C8C;

/* Never returns: draws and shows frames forever (the screen hook of func_8004D04C). */
// 0x8002BFC0
void func_8002BFC0(void)
{
    for (;;) {
        func_80043C18();
        func_800A662C(1);
        VSync(0);
        Core_Render_2();
    }
}

/* Waits until the buttons D_80082B48 & [0x3C] are pressed, then (while the buttons & [0x46] are held) keeps
 * drawing frames. */
// 0x8002C000
void func_8002C000(void)
{
    u16 *pad = D_80082B48;

    if ((pad[0] & pad[0x3C / 2]) == 0) {
        do {
            VSync(0);
            func_80043C18();
        } while ((pad[0] & pad[0x3C / 2]) == 0);
    }
    if ((pad[0] & pad[0x46 / 2]) != 0) {
        do {
            func_80043C18();
            func_800A662C(1);
            VSync(0);
            Core_Render_2();
        } while ((pad[0] & pad[0x46 / 2]) != 0);
    }
}

/* Draws the text `str` at x, in the line `line` (8 pixels each, from y 0x18). */
// 0x8002C0CC
void func_8002C0CC(int x, int line, const void *str)
{
    Text_Draw(0xFF, (s16)x, (s16)(((u16)line << 3) + 0x18), str);
}

/* Program entry: initialises the libraries, the memory pools and the game's tables, then runs the main loop. */
// 0x8002C13C
void main(void)
{
    __main();
    SetDispMask(0);
    Overlay_Setup();
    func_8002D590();
    func_8004F1F8(0x48);
    func_8004D958();
    func_8002DC98();
    func_8002C408();
    func_8004F2E8(-1, -1, 0xFAC0);
    func_8004CFC8();
    Asset_SetLoadFunc(0);
    func_8004D040((u32)func_8002C0CC);
    func_8004D04C((u32)func_8002BFC0);
    func_8004D058((u32)func_8002C000);
    func_8003E5BC();
    func_800434F4();
    Debug_ShowDebugInfo();
    func_8004FC18();
    func_8004E7B4(4);
    Debug_Load_Config();
    Asset_SetLoadFunc((u32)Asset_Loading_Func);
    func_80050A8C();
    func_80050300(0x5C);
    func_8005031C(0x28);
    func_8005031C(0x128);
    func_8005031C(0xC0);
    func_8005031C(0x8C);
    func_8005031C(0x38);
    func_8004303C();
    func_800419F0();
    func_80039768();
    func_80025AE0();
    func_8003C150();
    func_8003D638();
    func_8004F8FC();
    func_8002C730();
    func_80027000();
    func_8002BB18();
    D_8006A078 = 0;
    Debug_ShowDebugInfo();
    SetDispMask(1);
    Core_MainLoop();
}

/* Moves the loading bar: draws it (x of the right edge = counter / 4 + 0x78) and advances the counter D_80061C88
 * towards 16 * D_80061C86 by 1..3 per call depending on the distance (4 when the target is 0x64). */
// 0x8002C2D0
void func_8002C2D0(void)
{
    u16 counter;
    u32 target;
    u32 step;
    int dist;

    D_80061C8C.y0 = 0xD8;
    D_80061C8C.y1 = 0xD8;
    D_80061C8C.y2 = 0xDB;
    D_80061C8C.y3 = 0xDB;
    D_80061C8C.x0 = 0x78;
    D_80061C8C.x2 = 0x78;
    D_80061C8C.len = 8;
    D_80061C8C.code = 0x38;
    D_80061C8C.x1 = (D_80061C88[0] >> 2) + 0x78;
    D_80061C8C.x3 = (D_80061C88[0] >> 2) + 0x78;
    DrawPrim(&D_80061C8C);
    counter = D_80061C88[0];
    target = D_80061C86[0];
    if ((u32)(counter >> 4) < target) {
        if (target == 0x64) {
            step = 4;
        } else {
            dist = target - (counter >> 4);
            if (dist < 0xC) {
                step = 1;
            } else if (dist < 0x24) {
                step = 2;
            } else {
                step = 3;
            }
        }
        D_80061C88[0] = counter + step;
    }
}

/* Frame timer event handler (runs every frame while the event is enabled): updates the sound and the controllers
 * and, while a load target is set, the loading bar. */
// 0x8002C3C4
int func_8002C3C4(void)
{
    func_800442FC();
    func_8004187C();
    if (D_80061C86[0] != 0) {
        func_8002C2D0();
    }
    return 0;
}

/* Creates and starts the root counter event that calls func_8002C3C4 and clears its disable counter. */
// 0x8002C408
void func_8002C408(void)
{
    u32 ev;

    EnterCriticalSection();
    D_80061C84[0] = 0;
    ev = OpenEvent(0xF2000003, 2, 0x1000, (void *)func_8002C3C4);
    D_80071C60[0] = ev;
    EnableEvent(ev);
    SetRCnt(0xF2000003, 1, 0x1000);
    StartRCnt(0xF2000003);
    ExitCriticalSection();
}

/* Undoes one func_8002C504: the frame timer event is enabled again when the counter reaches 0. */
// 0x8002C490
void func_8002C490(void)
{
    EnterCriticalSection();
    if (D_80061C84[0] != 0) {
        D_80061C84[0]--;
    }
    if (D_80061C84[0] == 0) {
        EnableEvent(D_80071C60[0]);
    }
    ExitCriticalSection();
}

/* Switches the frame timer event off (counted: the first call disables it). */
// 0x8002C504
void func_8002C504(void)
{
    EnterCriticalSection();
    D_80061C84[0]++;
    if (D_80061C84[0] == 1) {
        DisableEvent(D_80071C60[0]);
    }
    ExitCriticalSection();
}

/* Frees the text slots that were loaded with a generation counter >= `gen`: clears their entries in the string
 * table and releases the file buffer. Remembers `gen` in D_8006A082. */
// 0x8002C5B4
void func_8002C5B4(u32 gen)
{
    StringSlot *slot = (StringSlot *)Strings_SlotTable;
    u32 i;
    u32 *tab;
    u32 idx;

    for (i = 0; i < 4; i++, slot++) {
        if (slot->buffer == 0 || slot->c < (u16)gen) {
            continue;
        }
        idx = slot->a;
        if (slot->unk10 != 0) {
            tab = (u32 *)slot->unk4;
            do {
                tab[(u16)idx] = 0;
                slot->unk10--;
                idx++;
            } while (slot->unk10 != 0);
        }
        Asset_Clean_Data((void *)slot->buffer);
        slot->buffer = 0;
    }
    D_8006A082 = gen;
}

// 0x8002C6C0
void func_8002C6C0(u32 gen)
{
    func_8002C5B4((u16)gen);
}

// 0x8002C6E0
void func_8002C6E0(u32 gen)
{
    func_8002C5B4((u16)gen);
}

// 0x8002C700
void func_8002C700(u32 which)
{
    if ((u16)which != 0xFF) {
        func_8002C5B4(D_80069DA4);
    }
}

/* Empties the four text slots (kind 0x30), the two string tables and the state of the text system. */
// 0x8002C730
void func_8002C730(void)
{
    StringSlot *slot = (StringSlot *)Strings_SlotTable;
    s16 i;

    for (i = 0; i < 4; i++) {
        slot[i].buffer = 0;
        slot[i].unk4 = 0;
        slot[i].a = 0;
        slot[i].unk10 = 0;
        slot[i].c = 0;
        slot[i].id = 0;
        slot[i].kind = 0x30;
    }
    for (i = 0; i < 0xB0; i++) {
        D_80071DB8[i] = 0;
    }
    for (i = 0; i < 0x40; i++) {
        D_80071CB8[i] = 0;
    }
    D_8006A080 = 0xFF;
    D_8006A082 = 0;
    D_8006A084 = (u32)D_80071DB8;
}

/* The largest size of the message file `id` over the seven sub-files in the table D_800626EC (the selector of each
 * is three bytes of the table entry plus `kind`). */
// 0x8002C87C
int GetMcdAssetPtr(int id, int kind)
{
    u8 sub[4];
    u32 biggest = 0;
    u32 size;
    u16 i;

    sub[3] = kind;
    for (i = 0; i < 7; i++) {
        sub[0] = D_800626EC[i][0];
        sub[1] = D_800626EC[i][1];
        sub[2] = D_800626EC[i][2];
        size = Mcd_GetSubFileSize(id, sub);
        if (biggest < size) {
            biggest = size;
        }
    }
    return biggest;
}

/* Loads the message file `id` (sub-file number `index` of the table, with `kind`) into `buf` and makes the slot
 * describe it: the zero-terminated strings in `str` (a list ended by an empty string) are entered into the string
 * table D_8006A084 from entry `a` on, `count` in the slot. Returns the result of the setup (non-zero = failed). */
// 0x8002C944
int func_8002C944(u32 *s, void *str, int id, int kind, u16 a, u16 index, u16 c)
{
    StringSlot *slot = (StringSlot *)s;
    u8 sub[5];
    u32 *tab;
    s8 *p;
    u32 idx;
    u32 count;
    int r;

    sub[0] = D_800626EC[index][0];
    sub[1] = D_800626EC[index][1];
    sub[2] = D_800626EC[index][2];
    sub[3] = kind;
    sub[4] = 0;
    r = Asset_Setup_2((AssetEntry *)id, str, sub);
    if (r != 0) {
        return r;
    }
    slot->kind = kind;
    tab = (u32 *)D_8006A084;
    slot->c = c;
    slot->a = a;
    slot->id = id;
    slot->buffer = (u32)str;
    slot->unk4 = (u32)tab;
    p = (s8 *)str;
    idx = a;
    count = 0;
    if (*p != 0) {
        do {
            tab[(u16)idx] = (u32)p;
            idx++;
            while (*p != 0) {
                p++;
            }
            p++;
            count++;
        } while (*p != 0);
    }
    slot->unk10 = count;
    return 0;
}
