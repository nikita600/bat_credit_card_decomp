[Index](README.md)

# Records in the body of a map (`MAP0`)

The tables of the body (header offsets `H+0x24` .. `H+0x44`, see [maps_and_levels.md](maps_and_levels.md)). Only the
tables that are understood are listed here.
Evidence: **[code]** = read in the ported code, **[asm]** = read in the OVL2 assembly (the function is not ported yet),
**[disc]** = statistics over the 683 maps of the disc.

## Enemy record (36 bytes, `H+0x24`, count `u16[0x58]`)

2015 records in 320 of the 683 maps **[disc]**. The record index is the enemy number used by the script commands
`Enemy(n).Power += x`, `Enemy(n).Power = x`, `Give world position to enemy (n)`, `Wait until enemy n has property p`, ...
(handlers `func_800C626C`, `func_800C63F0`, `func_800C64CC` ... **[asm]**).

Spawning: `func_800C53B4` (0x800C53B4, `ovl2_enemies.c`) creates the enemy `idx` of a map piece. The record must be active
(flag 4 of the flags, or power >= 0x80) and `func_800A31C0(b0B, h1C)` must allow it. The new object keeps a pointer to the record
(`obj+0x34`), the record keeps a pointer to the object (the first word, 0 in the files).

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | slot | Run time: pointer to the file slot of the running enemy (0 in all files) **[code]** |
| 0x04 | s16 | x | Position inside the piece, 0..32767 (214..32600 seen); added to the piece origin `(cell % 128) << 15`, then snapped to the middle of a 512 unit cell (`& ~0x1FF`, `+ 0x100`) **[code]** |
| 0x06 | s16 | z | Same for z (the origin is `(cell / 128) << 15`) **[code]** |
| 0x08 | u8 | b08 | 2..27 (25 values); not read by the spawn code. [unknown] |
| 0x09 | u8 | power | **Power**, set and changed by the scripts. `>= 0x80` = the enemy is present: `Power +=` / `Power =` taking an absent enemy up to `0x80` or more spawns it (or, if its object still exists, sets state 0x1A); `Power =` below `0x80` on a present enemy puts it into state 0x19 (killed). Initial values: `0x7F` in 1957 records (absent until a script raises it), `0x80` in 33 (present from the start), `0x7E` in 24 **[asm][disc]** |
| 0x0A | u8 | facing | Facing in 32 steps: yaw = `((0x30 - b) & 0x1F) << 7` (12-bit angle, 0x80 per step), 0..31 **[code]** |
| 0x0B | u8 | cond | First argument of the spawn filter `func_800A31C0`; 0 (95 %), 1, 0xFF, 0x0E **[code]** (meaning of the filter: [unknown]) |
| 0x0C | u8 | event | Script / event number started by the state function `func_800C46B0` at its first call when `0 < b < 0x80` (`func_800A2130`); 0x3C, 0x7D, 0x3D, 0x3E, ... seen **[code]** |
| 0x0D | u8 | init | Argument of `func_80090448_2` at spawn; 5 in all records **[code][disc]** |
| 0x0E | u8 | b0E | 0x1C in 95 %, 0 / 0xAA / ...  [unknown] |
| 0x0F | u8 | b0F | 6..10, 7 in 95 % [unknown] |
| 0x10 | u8 | b10 | 0 in 67 %, 110 distinct values [unknown] |
| 0x11 | u8 | b11 | 2..49 [unknown] |
| 0x12 | u8 | b12 | 0 in 96 % [unknown] |
| 0x13 | u8 | b13 | 1..18, 4 in 91 % [unknown] |
| 0x14 | u16 | model | **Model number** (32..55, 19 distinct values) looked up with `Models_GetEntry`. The state functions also switch on it (0x31, 0x32, 0x33 are the three variants of one family in `func_800C512C`) **[code]** |
| 0x16 | u16 | flags | Bit 1 (`0x02`): the enemy gets an extra object (`func_8002747C`). Bit 2 (`0x04`): active whatever the power. Seen: 0x03 (1019), 0x02 (709), 0x82 (217), 0xC2 (41), 0x8A, 0x0B, 0x83, 0x42. Bits 0, 3, 6, 7 are not read by the spawn code [unknown] **[code]** |
| 0x18 | u16 | health | Hit points (20..1000, 28 distinct values). A comparison with the current power decides when the enemy is down; the debug message prints it as "health" **[code]** |
| 0x1A | u16 | type | **Enemy type** 1..46 in the file. At level load `Asset_Load_Enemies` (0x800C5728) collects the distinct types of the level, copies their 210-byte type records from the sub file `NMES` of `INGAME.MCD` into a table (`D_800D2114`) and **replaces this field by the index in that table**. The state functions index the table with it (`func_800C1D9C(anim, type)`) **[code]** |
| 0x1C | u16 | h1C | Second argument of `func_800A31C0`; 0xFF in 86 %, also 0xFE, 0x3C, 0x37, ... [unknown] |
| 0x1E | u16 | h1E | 0xFF or 0x18..0x1F [unknown] |
| 0x20 | u16 | h20 | 0..300 (0x78, 0x8C, 0x6E, 0x3C ... most common) [unknown] |
| 0x22 | u16 | - | 0 in all records |

(Names are mine. "[unknown]" fields are never read by the spawn code or the state functions that are already ported; the
unported part of OVERLAY2 may use them.)

### Enemy type file `NMES`
- `INGAME.MCD` sub file `NMES`, 10240 bytes (the loader refuses a file larger than 0x2800), raw data, no IFF.
- Records of **210 bytes** (0xD2); `Asset_Load_Enemies` copies `list[i] * 210` for every used type. The records 26..35 (offset
  0x1554, 10 x 210 = 0x834 bytes) are the fixed set for the levels 0 and 0x10 / 0x11 (screens / bonus levels).
- The layout inside a type record is not documented yet. **TODO** (`func_800C1D9C`, `func_800C67BC`, `func_800C5644` read it).
