[Index](README.md)

# Clue / event records (`CLUE.MCD`: `CLU1`, `CLU2`, `CLU3`)

The events of a district (clues, triggers, mission steps) and what the Batcomputer shows for them. Game code: `CluesHandler`
(0x800BE780, `ovl2_clues.c`, loads and copies), `func_800BEB7C` (picks the file), the event logic in `ovl2_text_800BED5C.c`, the
Batcomputer pages in `ovl5_batcomp2.c` (`func_80013F1C`, `func_800137FC`). Evidence: **[code]**, **[disc]** (all three files parsed).

## File
- `GFX0/CLUE.MCD` (asset entry 2), raw sub files `CLU1`, `CLU2`, `CLU3`: name `"CLU%c"` with `district + '1'` (the current
  district `D_800D28C3`, the same number as the `SMLn` / `MODn` forms of the same archive).
- A list of **20-byte records** `{u32 tag; u8 data[16]}`, ended by a tag `0xFFFFFFFF`. The bytes after the end marker are left over and not
  read. Counts **[disc]**: `CLU1` 127 events, 37 groups, 20 positions; `CLU2` 173 / 27 / 11; `CLU3` 194 / 49 / 8.
- `tag`: low halfword = index in the target table; bit 16 (`0x10000`) = group record, bit 17 (`0x20000`) = position record, neither = event
  record. An index beyond the table (200 events, 50 groups, 32 positions) is fatal.
- The loader copies 14 bytes of an event, 12 of a group and 4 of a position; the rest of the 16 is zero in the files. Tables not named in
  the file keep their reset values (event flags 0, group `{0xFF, flags 0x10}`, position 0).
- The event table (200 x 14 bytes) is also saved in the save slot ([save_slot.md](save_slot.md), offset 0x00C4).

## Event record (14 bytes, `D_800D2FE0`)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u16 | flags | Bits 0-2: **left page** of the Batcomputer: 2 = 3D model, 5 = sound, 7 = photo (`GFXC`). Bits 3-5: mode (0, 1, 3, 5 seen). Bits 6-8: **right page**: 0 = none, 2 = 3D model, 6 = map picture (`ZOOM`). Bits 9-11: **kind** 0..7 (the event logic picks events by kind; kind 7 events are re-fired when the file is reloaded). Run time: `0x1000` fired (also set for every record when `Core_Flags & 4`), `0x2000` armed, `0x8000` disabled. For the info line: bit 13 = add the text of a kind 1 record, bit 15 = add the group name |
| 0x02 | u8 | sub | Sub type / selector (matched by the search functions; identifies the kind 7 events across reloads) |
| 0x03 | u8 | sel | Selector, also passed to `func_800A2930` by the Batcomputer page |
| 0x04 | u8 | - | Follows the record number in the files (`0x00, 0x01, 0x02, ...`); no reader found |
| 0x05 | u8 | group | Group index (0xFF = none) |
| 0x06 | u8 | leftArg | Left page: photo number (chunk `Gnnn` of `SMLn`), model number - 0xE0, or sound number |
| 0x07 | u8 | leftTitle | Low 8 bits of the left page's title text (high bits: `0x0D` bits 2-3), 0xFF = none |
| 0x08 | u8 | rightArg | Right page: `ZOOM` form number (sub file `"%4.4x"` of `D?_ZOOM.MCD`) or model number - 0xE0 |
| 0x09 | u8 | rightTitle | Low 8 bits of the right page's title text (high bits: `0x0D` bits 4-5) |
| 0x0A | u8 | b0A | Used by the event logic |
| 0x0B | u8 | b0B | Bit 7 is set when the event fires (and at load for fired records) |
| 0x0C | u8 | cond | Condition, 0xFF = none |
| 0x0D | u8 | hi | Bits 2-3 / 4-5: high bits of the two title texts |

**Photo and map belong together:** in every record of the three files with a photo on the left page (87 + 108 + 105) the right page shows
the `ZOOM` form with the **same number** (`leftArg == rightArg`), and the photo numbers cover `0 .. count-1` of the `GFXC` chunks of the
district (76 / 95 / 104) **[disc]**.

## Group record (12 bytes, `D_800D3AD0`)
| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u16 | f00 | Group data (used by the event logic) |
| 0x02 | 4 x u16 | ent | Member events: low byte = event index, 0xFF = empty |
| 0x0A | u16 | flags | Bits 0-2: number of members that must be fired; `0x10` skip, `0x20` complete, `0x40` done (set for all groups when `Core_Flags & 0x400`) |

## Position record (4 bytes, `D_800D3D30`)
`{u8 x, u8 y, u16 w}`, 32 entries. Meaning of the values not traced **TODO**.
