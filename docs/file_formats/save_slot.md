[Index](README.md)

# Save slot (0x12E0 bytes)

The save file ([memory_card.md](memory_card.md)) holds three slots of 0x12E0 bytes. A slot is **a plain dump of the game's global state**:
saving copies the globals into the slot with `Core_CopyTo`, loading copies them back; there is no field-by-field format. Because of that
the layout below is given as "slot offset <-> RAM global". Evidence: **[code]** = read in the ported code, **[asm]** = read in the
assembly of functions that are not ported yet (`func_800A3CB0`, `func_800A33D4`, `func_800A35E4`, `func_800A3804`, `func_800A23E4`),
**[disc]** = initial values from the overlay image.

## Pack / unpack
| Direction | Calls (OVL2) | Notes |
|-----------|--------------|-------|
| Save (`func_800174A4`, OVL6) | `func_8009AEC8`, `func_800A3E30`, `func_800BFF28`, `func_800AB150`, `func_800A6474`, then the used flag is set | `func_800A3E30` = `func_800A3CB0(slot, 1)` |
| Load at game start (`func_8002BC98`, `core_main.c`) | `func_8009AE70`, `func_800A3E10`, `func_800AB118`, `func_800A6388`, `func_800BFFAC` | The slot is first copied to `0x80010000` (`func_8001769C`); `func_800A3E10` = `func_800A3CB0(slot, 0)`. The area is the same RAM that later holds the world grid ([world_grid.md](world_grid.md)) and is overwritten by it |

`func_8002DD58(global, slot_part, size, mode)` is the copy helper: mode 0 slot -> global (load), mode 1 global -> slot (save) **[code]**.

## Layout
| Slot offset | Size | RAM global | Content |
|-------------|------|------------|---------|
| 0x0000 | u16 | - | **Used flag**: non-zero when the slot holds a game (`func_80017228` clears a slot, `func_800174A4` sets 1) **[code]** |
| 0x0002 | 2 | - | Padding |
| 0x0004 | 0x40 | `D_800CF4E8[0]` | **Character record** of character 0, Batman (see below) **[code]** |
| 0x0044 | 0x40 | `D_800CF4E8[2]` | Character record of character 2, Robin **[code]** |
| 0x0084 | 0x40 | `D_800CF4E8[1]` | Character record of character 1, Batgirl **[code]** |
| 0x00C4 | 0xAF0 | `D_800D2FE0` | **Event records**: 200 `EvRec` of 14 bytes (`func_800BFF28`) **[code]** |
| 0x0BB4 | 0x258 | `D_800D3AD0` | **Event groups**: 50 `EvGroup` of 12 bytes **[code]** |
| 0x0E0C | u16 | `D_800D1B98` | Event counter **[code]** |
| 0x0E0E | u16 | `D_800D1B99` | Event counter **[code]** |
| 0x0E10 | u16 | `D_800D1B97` | Event counter **[code]** |
| 0x0E12 | 2 | - | Padding |
| 0x0E14 | 4 | `D_800D1B9C` | Event order bytes **[code]** |
| 0x0E18 | 0x100 | `D_800D28A0` | **Script variables** `Var(0..255)` (bytes), see below **[asm]** |
| 0x0F18 | 0x20 | `D_800D29A8` | **Script flags** `Flag(0..255)`: 256 bits, bit `n` is word `n >> 5`, bit `n & 31` **[asm]** |
| 0x0F38 | 0x21 | `D_800D2878` | **Visit counter per level** (33 bytes, saturates at 255) **[asm]** |
| 0x0F59 | 1 | - | Padding |
| 0x0F5A | 0x42 | `D_800D2778` | **Flag mask per level**: 33 `u16` **[asm]** |
| 0x0F9C | 0xA5 | `D_800D27C8` | **Variables per level**: 33 x 5 bytes **[asm]** |
| 0x1041 | 0x16B | - | Not written (zero) |
| 0x11AC | 0x60 | `D_800D0AEC` | **Level order table** (mission list): 24 entries of 4 bytes, see below **[asm][disc]** |
| 0x120C | 0xA0 | - | Not written (zero) |
| 0x12AC | u32 | `D_800D2A94` | Game status flag word (bit 3: play the level intro movie, bit 10 (`0x400`), bit 14 (`0x4000`) ... see `core_loadscr.c`, `ovl2_gamep1.c`) **[asm]** |
| 0x12B0 | u32 | `D_800D2768` | Current entry of the level order table, saved as an **index** `(pointer - table) / 4` **[asm]** |
| 0x12B4 | u32 | `D_800D1D5C` | **High score of the retro mini game** (OVERLAY4, "HI %ld") **[code]** |
| 0x12B8 | 12 | `D_8007C878`, `D_8007C87C`, `D_8007C880` | **Remembered start of the exterior** (levels 0, 16, 17): x and z in fixed point (`<< 6`, `+ 0x20`, computed in `ovl2_text_800A6388.c`), then the start yaw as a `u16` (`D_8007C880`) and 2 bytes of padding. Set by `func_80032014`, cleared by `Level_ClearStartPos`, read by `func_80031F40` **[code]** |
| 0x12C4 | u16 | `D_800D1BA8` | Id remembered by the Batcomputer screen (`0xFF` = none) **[code]** |
| 0x12C6 | 2 | - | Padding |
| 0x12C8 | u32 | `D_800D12F0` | Saved position x **[code]** |
| 0x12CC | u32 | `D_800D12F4` | Saved position y **[code]** |
| 0x12D0 | u32 | `D_800D12F8` | Saved position z **[code]** |
| 0x12D4 | u16 | `D_800D12FC` | Saved angle **[code]** |
| 0x12D6 | 2 | - | Padding |
| 0x12D8 | u16 | `func_80043030` getter / `func_80042F70` setter | **Music volume** (the setter is documented "music volume (also for the streams)") **[code]** |
| 0x12DA | u16 | `func_80040160` / `func_800401C4` | **Sound effect volume** (channel volume scale) **[code]** |
| 0x12DC | u16 | `func_8002CD74` / `func_8002CD80` | **Language**: index into the language table at 0x800626EC: 0 `ENG`, 1 `GER`, 2 `SPA`, 3 `ITA`, 4 `FRE`, 5 `AME`, 6 `JAP`. It decides which `<lang>?` text files are loaded and therefore the name of the save file **[code][data]** |
| 0x12DE | s8 | `D_8006A078` / `func_80044484` | **Controller button layout** of port 0 **[code]** |
| 0x12DF | u8 | `D_80069EC0` (`func_8003D4D8` / `func_8003D4F0`) | **Brightness**: the option value `v` (even, `((factor - 0x60) << 1) & 0xFE`); the game keeps `factor = (v >> 1) + 0x60` in `D_80069EC0` and scales every 5-bit colour component by `factor / 0x80` when colours are prepared (`func_8003D514`, a non-zero component stays in 1..31). `v = 0x40` is neutral **[code]** |

On load each option part is skipped when its bit of `D_80069D82` is set (music volume 4, sound effect volume 8, controller layout 1, display option 2,
language 0x10; used when a setting is forced from outside); the language part also frees the front end file so that the texts are loaded again **[code]**.
The save slot labels shown in the menu are built from the play time (below).

## Script variables (`Var`, slot 0x0E18)
`Var(n)` of the script commands is the byte `D_800D28A0[n]` (`Var(n) = v`, `if Var(n) = v, goto ...`, `Var(n) += v` ...) **[asm]**. The array also holds
engine state at fixed indices that the game code reads directly, so scripts can see them **[code]**:

| Index | Slot offset | Global | Content |
|-------|-------------|--------|---------|
| 0x0D | 0x0E25 | `D_800D28AD` | Scroll value of the scrolling textures (`text_a1.c`) |
| 0x00..0x06 | 0x0E18.. | `D_800D28A0..A6` | **Random numbers**, new every frame (`func_800A2D10`, OVL2): `Var(0) = random & 3`, `Var(1) & 7`, `Var(2) & 0xF`, `Var(3) & 0x1F`, `Var(4) & 0x3F`, `Var(5) & 0x7F`, `Var(6)` a full byte. The light effects use `Var(0)` / `Var(1)` as flicker times **[asm]** |
| 0x07 | 0x0E1F | `D_800D28A7` | Random byte, renewed only when `Var(0x0D)` is 0 (every 32 frames) **[asm]** |
| 0x0A..0x0F | 0x0E22.. | `D_800D28AA..AF` | The frame counter `Var(0x10)` masked with 3, 7, 0xF, 0x1F, 0x3F, 0x7F (`Var(0x0D)` is the scroll value of the scrolling textures in `text_a1.c`) **[asm]** |
| 0x10 | 0x0E28 | `D_800D28B0` | Frame counter (8 bits, +1 per update) **[asm]** |
| 0x11 | 0x0E29 | `D_800D28B1` | Frames since the last update, 1..5 (`VSync` difference) **[asm]** |
| 0x14..0x17 | 0x0E2C.. | `D_800D28B4..B7` | Sine waves of the frame counter in four phases (0, 90, 180, 270 degrees): `sin / 34 + 0x80`, i.e. 8..248 **[asm]** |
| 0x18..0x1B | 0x0E30.. | `D_800D28B8..BB` | Four more waves of the same kind; the render core moves vertices by `Var(0x18 + i) - 0x80` (`func_80020D7C`, water) **[asm][code]** |
| 0x1E, 0x1F | 0x0E36.. | `D_800D28BE..BF` | Script timers: counted down by 1 every clock minute (stop at 0) **[asm]** |
| 0x20, 0x21 | 0x0E38.. | `D_800D28C0..C1` | Script timers: counted down every half minute **[asm]** |
| 0x22 | 0x0E3A | `D_800D28C2` | **Mission time**: 0 = no mission running; set to 1 when the next entry of the level order table starts (`func_800A2778`) and counted up every half minute of the clock (stops at 0xFE). It is the `v` of the progress window of the map records ([map_records.md](map_records.md)); at 7 or more the compass of the HUD turns red **[asm][code]** |
| 0x23 | 0x0E3B | `D_800D28C3` | **Day** (0..2); the slot label shows `day + 1`. Selects the district archive family (`E1/E2/E3`) |
| 0x24 | 0x0E3C | `D_800D28C4` | Clock: hour; shown as `(hour + 19) % 24` (the night starts at 7 pm). When it reaches 12 the status word `D_800D2A94` gets the bits `0x22` (the night is over) **[asm]** |
| 0x25 | 0x0E3D | `D_800D28C5` | Clock: minute |
| 0x26 | 0x0E3E | `D_800D28C6` | Clock: second, +1 every 60 frames (`func_800A2A68`); passing 30 and 60 are the half-minute ticks |
| 0x27 | 0x0E3F | `D_800D28C7` | **Current level** (0..32), `0xFF` = none |
| 0x28 | 0x0E40 | `D_800D28C8` | Bits 0-1: **current character**, 0 = Batman (`MAN`), 1 = Batgirl (`GRL`), 2 = Robin (`ROB`) (names of the `ActorDef` records at `D_800CF4E8 + 0x18`); written by the script command `Change player to character n` (`func_80093FF4`), passed to `Player_Setup` / `func_800926A0`. `0x41` / `0` at start **[code]** |
| 0x50..0x54 | 0x0E68.. | `D_800D28F0..F4` | **Per-level variables**: copied from / to the level's 5 bytes of the table at slot 0x0F9C when a level is entered / left |
| 0x55 | 0x0E6D | `D_800D28F5` | Visit counter of the level, copied from the table at 0x0F38 on entry |
| 0x56 | 0x0E6E | `D_800D28F6` | **Half minutes until the next mission**: counted down while no mission runs; at 0 the next entry of the level order table starts. Set to `random % 30 + 40` when a mission starts (for level 6: `Var(0x8F) * 5 + 30`), `random % 20 + 40` at a new game **[asm]** |
| 0x57 | 0x0E6F | `D_800D28F7` | **Mission time limit**: when `Var(0x22)` exceeds it the mission is late (flag `0x10` / `8` of `func_800A23E4`); if the player is not in the mission's level then, the entry is marked missed (`0x800`) and the next one comes. 20 at a new game **[asm]** |
| 0x6E | 0x0E86 | `D_800D290E` | Number of missions finished (or missed); `func_800B7448` uses it to replace some pickups **[asm]** |
| 0x7B | 0x0E93 | `D_800D291B` | Counted down by every use of the clue scanner (`func_800BFD78`) **[code]** |

New game state (`func_800A33D4`) **[asm]**: all 256 `Var` bytes and the 8 flag words, the three per-level tables, `Var(0x23..0x26)` and `D_800D2A94` are zero; level
`D_800D28C7 = 2`; `D_800D28C8 = 0`; `D_800D28F7 = 0x14`; `D_800D28F6 = random % 20 + 0x28`; the level order pointer is set to the first entry; the entries of
each day are shuffled by swapping random pairs, except entries with the flag `0x2000`.
At the start of a day the pointer is set to the day's part of the table (`D_800D0AEC`, `D_800D0B0C`, `D_800D0B28`), `Var(0x6E)` is cleared and the ranges
`Var(0x58..0x6D)`, `Var(0x6F..0x78)`, `Var(0x7C..0xFE)` and several flag ranges are cleared (`func_800A2508` / `func_800A2548`).

## Per-level state (33 levels)
Kept when the player leaves a level and put back when he enters it again (`func_800A3804` on leaving, `func_800A35E4` on entering) **[asm]**:
- `D_800D27C8[level * 5 ..]` <-> `Var(0x50..0x54)`.
- `D_800D2778[level]`: bit `i` (0..15) <-> `Flag(0x50 + i)`.
- `D_800D2878[level]`: incremented every time the level is left (stops at 255); copied to `Var(0x55)` on entry.
- On entering a level, `Var(0x3C..0x4F)` and `Flag(0x3C..0x4F)` are cleared; for the exterior levels 0, 16 and 17 `Var(0xA7..0xBA)` is cleared too.

## Level order table (slot 0x11AC)
24 entries of 4 bytes, the **missions** of the three nights in order, part of the game data (`D_800D0AEC` in the OVL2 data, copied into the slot so that the
progress is saved) **[asm][disc]**. Entry: `u16 value, u8 hour, u8 minute`:
- low byte of `value`: the **level number** of the mission, `0xFF` = end of the day (`--End of day--`, script opcode 0x57);
- `0x1000`: done (set by `func_800A2714` when the mission was finished; the pointer then moves to the next entry and `Var(0x22)` is cleared);
- `0x0800`: missed (the time limit ran out while the player was elsewhere, `func_800A2A68`);
- `0x2000`: fixed place, not shuffled at a new game (the first and last entries of each day);
- `0x4000` / `0x8000`: set on the entries of day 2 / day 3 (read from the pattern; no reader was checked);
- bytes 2 and 3: **start time** of the mission, hour (counted from 7 pm) and minute, written into the next entry by `func_800A29E4` when a mission
  ends (`now + Var(0x56) / 2` minutes); `0xFF 0xFF` in the initial table.

`func_800A23E4(level)` takes the last entry with that level number and returns the **mission flags** (kept in `D_800D2A90`): `1` = the level's mission is
not done, `2` = it is done, `4` = it is the running mission (then `1` and `2` are cleared), `8` = the running mission is late and the player is elsewhere,
`0x10` = late while the player is in the mission's level, `0x20` = no mission is running, `0x40` = the level is the running mission; `0x54` in the attract-mode demo. Script command `0x4C` waits for
`0x41` ([map_scripts.md](map_scripts.md)). Initial content (24 entries):

| Day | Entries (level numbers, `FF` = end of day) |
|-----|---------------------------------------------|
| 1 | 7, 0xC, 0x13, 0x14, 3, 4, 0x12, FF |
| 2 | 0xB, 0xA, 0xD, 0x19, 5, 1, FF |
| 3 | 0xF, 0x16, 0xE, 0x17, 0x1C, 0x1B, 6, 8, FF |

(the order of the raw words is `2007 000C 0013 0014 0003 2004 2012 20FF 600B 400A 400D 4019 4005 6001 60FF A00F 8016 800E 8017 801C 801B A006 A008 A0FF`.)

## Character record (0x40 bytes, 3 per slot)
Copy of an actor kind record (`ActorDef`, 0x60 bytes in RAM at `D_800CF4E8`, one per playable character: 0 Batman, 1 Batgirl, 2 Robin) **[code]** (`func_8009AD7C`
packs, `func_8009AC88` unpacks). The meanings come from the pickup collection code `func_800B67AC` (OVL2, see the pickup kinds in
[map_records.md](map_records.md)) **[asm]**:

| Offset | Size | `ActorDef` field | Meaning |
|--------|------|------------------|---------|
| 0x00..0x02 | 3 x u8 | `b1C, b1D, b1E` | **Three ability levels**, 0..100, raised by the pickup kinds 1, 2, 3 |
| 0x03..0x05 | 3 x u8 | `b1F, b20, b21` | **Current values of the three abilities**, up to 150: a boost pickup (kinds 4..6) adds `level * amount / 100` for a while (timer in the player object), afterwards they fall back to the levels |
| 0x06 | u8 | `b26` | **Health**, 0..100 (150 after a full restore pickup) |
| 0x07 | u8 | `b27` | Character kind (0xE = ...) |
| 0x08 | u8 | `b22` | Counter 0..6 raised by pickup kind 8; kept when the character changes |
| 0x09 | u8 | `b23` | Counter 0..6 raised by pickup kind 0xB; kept when the character changes |
| 0x0A | u16 | `f24` | Value 0..360 raised by 60 per unit of pickup kind 7 (the "power cell" message); kept when the character changes |
| 0x0C | u32 | `f28` | **Gadgets owned**: bit `i` = item `i` of the first set (pickup kinds 0x10..0x25); bits 8..13 (`0x3F00`) are the character's own items and are not carried over to another character. Bit `0x80000`: `D_800D291B` |
| 0x10 | u32 | `f2C` | **Items owned of the second set** (pickup kinds 0x30..0x39); bits 5..7 (`0xE0`) are character specific |
| 0x14 | u32 | `f30` | One of a pair moved by `func_8009321C`; set from `f34` when `f24` was 0 and a kind 7 pickup is taken |
| 0x18 | 0x16 | `ActorDef + 0x38..0x4D` | **Count per gadget** of the first set (22 bytes, at most 10, some at most 1) |
| 0x2E | 0x10 | `ActorDef + 0x4E..0x5D` | **Count per item** of the second set (16 bytes) |
| 0x3E | 2 | - | Not used |

## Play time label
The slot labels (`func_8001734C`) show `"Day %d, %2.2d:%2.2d:%2.2d"` with `day + 1`, `(hour + 19) % 24`, minute and second from `Var(0x23..0x26)`
at slot offsets `0x0E3B..0x0E3E`; an unused slot shows the "Empty" text **[code]**.

## Open
- Names of the three abilities and of the individual gadgets (the gadget table `D_800D15B8` of OVL2, 40-byte records, has the model and
  message numbers; the names would come from the text files).
- The `Var` indices used only by the map scripts (everything not listed above) have no fixed meaning in the engine.
