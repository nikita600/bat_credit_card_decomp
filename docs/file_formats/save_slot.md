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
| 0x0004 | 0x40 | `D_800CF4E8[0]` | **Character record** of kind 0 (see below) **[code]** |
| 0x0044 | 0x40 | `D_800CF4E8[2]` | Character record of kind 2 **[code]** |
| 0x0084 | 0x40 | `D_800CF4E8[1]` | Character record of kind 1 **[code]** |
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
| 0x11AC | 0x60 | `D_800D0AEC` | **Level order table**: 24 entries of 4 bytes, see below **[asm][disc]** |
| 0x120C | 0xA0 | - | Not written (zero) |
| 0x12AC | u32 | `D_800D2A94` | Game status flag word (bit 3: play the level intro movie, bit 10 (`0x400`), bit 14 (`0x4000`) ... see `core_loadscr.c`, `ovl2_gamep1.c`) **[asm]** |
| 0x12B0 | u32 | `D_800D2768` | Current entry of the level order table, saved as an **index** `(pointer - table) / 4` **[asm]** |
| 0x12B4 | u32 | `D_800D1D5C` | **High score of the retro mini game** (OVERLAY4, "HI %ld") **[code]** |
| 0x12B8 | 12 | `D_8007C878`, `+4`, `+8` | Three words kept with the level start; the first two are a position in fixed point (`<< 6`, `+ 0x20`) computed in `ovl2_text_800A6388.c` from an x/z position **[code, partly]** |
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
| 0x12DF | u8 | `D_80069EC0` (`func_8003D4D8` / `func_8003D4F0`) | A display option stored as `((D_80069EC0 - 0x60) << 1) & 0xFE` [unknown purpose] **[code]** |

On load each option part is skipped when its bit of `D_80069D82` is set (music volume 4, sound effect volume 8, controller layout 1, display option 2,
language 0x10; used when a setting is forced from outside); the language part also frees the front end file so that the texts are loaded again **[code]**.
The save slot labels shown in the menu are built from the play time (below).

## Script variables (`Var`, slot 0x0E18)
`Var(n)` of the script commands is the byte `D_800D28A0[n]` (`Var(n) = v`, `if Var(n) = v, goto ...`, `Var(n) += v` ...) **[asm]**. The array also holds
engine state at fixed indices that the game code reads directly, so scripts can see them **[code]**:

| Index | Slot offset | Global | Content |
|-------|-------------|--------|---------|
| 0x0D | 0x0E25 | `D_800D28AD` | Scroll value of the scrolling textures (`text_a1.c`) |
| 0x22 | 0x0E3A | `D_800D28C2` | Set to 1 when a new level starts through the level order table; used by `func_800A23E4` |
| 0x23 | 0x0E3B | `D_800D28C3` | **Day** (0..2); the slot label shows `day + 1`. Selects the district archive family (`E1/E2/E3`) |
| 0x24 | 0x0E3C | `D_800D28C4` | Play time: hour; shown as `(hour + 19) % 24` |
| 0x25 | 0x0E3D | `D_800D28C5` | Play time: minute |
| 0x26 | 0x0E3E | `D_800D28C6` | Play time: second |
| 0x27 | 0x0E3F | `D_800D28C7` | **Current level** (0..32), `0xFF` = none |
| 0x28 | 0x0E40 | `D_800D28C8` | Level type bits (`& 3` is passed to `func_800926A0`); `0x41` / `0` at start |
| 0x50..0x54 | 0x0E68.. | `D_800D28F0..F4` | **Per-level variables**: copied from / to the level's 5 bytes of the table at slot 0x0F9C when a level is entered / left |
| 0x55 | 0x0E6D | `D_800D28F5` | Visit counter of the level, copied from the table at 0x0F38 on entry |

New game state (`func_800A33D4`) **[asm]**: all 256 `Var` bytes and the 8 flag words, the three per-level tables, `Var(0x23..0x26)` and `D_800D2A94` are zero; level
`D_800D28C7 = 2`; `D_800D28C8 = 0`; `D_800D28F7 = 0x14`; `D_800D28F6 = random % 20 + 0x28`; the level order pointer is set to the first entry.

## Per-level state (33 levels)
Kept when the player leaves a level and put back when he enters it again (`func_800A3804` on leaving, `func_800A35E4` on entering) **[asm]**:
- `D_800D27C8[level * 5 ..]` <-> `Var(0x50..0x54)`.
- `D_800D2778[level]`: bit `i` (0..15) <-> `Flag(0x50 + i)`.
- `D_800D2878[level]`: incremented every time the level is left (stops at 255); copied to `Var(0x55)` on entry.
- On entering a level, `Var(0x3C..0x4F)` and `Flag(0x3C..0x4F)` are cleared; for the exterior levels 0, 16 and 17 `Var(0xA7..0xBA)` is cleared too.

## Level order table (slot 0x11AC)
24 entries of 4 bytes, the story order of the levels, part of the game data (`D_800D0AEC` in the OVL2 data, copied into the slot so that the
progress is saved) **[asm][disc]**. Entry: `u16 value, u8 0xFF, u8 0xFF`; the low byte of `value` is the **level number**, `0xFF` = end of the day
(`--End of day--`, script opcode 0x57); the high byte holds flags: `0x10` = done (set by `func_800A2714` when the level was finished), `0x20`,
`0x40`, `0x80` select the day group (and combinations at the boundaries). Initial content (24 entries):

| Day | Entries (level numbers, `FF` = end of day) |
|-----|---------------------------------------------|
| 1 | 7, 0xC, 0x13, 0x14, 3, 4, 0x12, FF |
| 2 | 0xB, 0xA, 0xD, 0x19, 5, 1, FF |
| 3 | 0xF, 0x16, 0xE, 0x17, 0x1C, 0x1B, 6, 8, FF |

(the order of the raw words is `2007 000C 0013 0014 0003 2004 2012 20FF 600B 400A 400D 4019 4005 6001 60FF A00F 8016 800E 8017 801C 801B A006 A008 A0FF`;
the assignment of the high-byte flags to the days is read from the pattern, not verified.) The function `func_800A23E4(level)` looks the level up
in the table and builds the load flags for it. **TODO**

## Character record (0x40 bytes, 3 per slot)
Copy of an actor kind record (`ActorDef`, 0x60 bytes in RAM at `D_800CF4E8`; the three kinds are the playable characters according to the author's notes: `Change player to character 0/1/2`) **[code]** (`func_8009AD7C`
packs, `func_8009AC88` unpacks):

| Offset | Size | `ActorDef` field | Meaning |
|--------|------|------------------|---------|
| 0x00..0x05 | 6 x u8 | `b1C, b1D, b1E, b1F, b20, b21` | Six small values (three pairs; "colour?" in the porter's notes) |
| 0x06 | u8 | `b26` | At most 100 (probably energy / health [guess]) |
| 0x07 | u8 | `b27` | Character kind (0xE = ...) |
| 0x08 | u8 | `b22` | Kept over the player set-up |
| 0x09 | u8 | `b23` | Kept over the player set-up |
| 0x0A | u16 | `f24` | |
| 0x0C | u32 | `f28` | Flag word (bit `0x80000`: `D_800D291B`) |
| 0x10 | u32 | `f2C` | Flag word of the kind (bit `0x100`...) |
| 0x14 | u32 | `f30` | One of a pair moved by `func_8009321C` |
| 0x18 | 0x16 | `ActorDef + 0x38..0x4D` | Byte array (22 bytes) |
| 0x2E | 0x10 | `ActorDef + 0x4E..0x5D` | Byte array (16 bytes) |
| 0x3E | 2 | - | Not used |

## Play time label
The slot labels (`func_8001734C`) show `"Day %d, %2.2d:%2.2d:%2.2d"` with `day + 1`, `(hour + 19) % 24`, minute and second from `Var(0x23..0x26)`
at slot offsets `0x0E3B..0x0E3E`; an unused slot shows the "Empty" text **[code]**.

## Open
- Meaning of the six small values and the two byte arrays of the character record, of `Var(0x28)` and most other `Var` indices (the game's
  scripts use the whole array; names would have to come from the script commands).
- High byte flags of the level order table; the third word at 0x12B8.
