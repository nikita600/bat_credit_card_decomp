[Index](README.md)

# World grid (`CMAP`) and piece colours (`TINT`)

The world is a grid of **128 x 128 pieces**; each piece is one `MAP0` (see [maps_and_levels.md](maps_and_levels.md)) of 64 x 64 cells
of 512 units, i.e. 32768 x 32768 units. The grid says which piece lies where. It is stored in the sub file `CMAP` of the main
district archive of the level and lives in RAM at `0x80010000` (the overlay load area), as an array of 16384 words.
Evidence: **[code]** = read in the ported code, **[disc]** = verified on the 24 district archives of the disc that have a `CMAP`.

## Files **[code][disc]**
| Sub file | Archive | Size | Content |
|----------|---------|------|---------|
| `CMAP` | every district archive `X.MCD` (the file named by `LD+0x2C`, see [level_data.md](level_data.md)) | 65 536 bytes, raw | 128 x 128 `u32` cell words |
| `TINT` | same archives | 2048 bytes (one sector) | Colour table: the **first 0x80 bytes** = 32 entries of 4 bytes `{u8 r, u8 g, u8 b, 0}`; `0x80,0x80,0x80` is neutral. The rest is padding |

`CMAP_func` (0x80030D3C, `core_map.c`) loads `CMAP` straight to `0x80010000` (after filling the array with `0xF` words,
`func_8002EDBC`) and `TINT` into a 0x80 byte table at `0x80072228`. The `CMAP` of the exterior archives `E1`, `E2`, `E3` and of `IU` are byte-identical (checked); each interior has only a few pieces.
The Batcomputer overlay (OVERLAY5, `func_80015370`, the fourth entry of its header table) loads the `CMAP` of `SECT1\E1.MCD` (asset entry 48)
into its work buffer for the city map screen **[code]**.
`INGAME.MCD` has one more `CMAP` (LZNP-packed): unpacked it is **byte-identical to the `CMAP` of `E1`**. No code loads it from `INGAME.MCD`
(the only loaders take the district archive or entry 48); it is a spare copy **[disc][code]**.

## Cell word
Index of a cell: `x_piece + (z_piece << 7)` where `x_piece = world_x >> 15`, `z_piece = world_z >> 15`
(`(x >> 15) + ((z >> 15) << 7)`, as in `func_800337C8`). Neighbours differ by -1 / +1 (west / east) and -128 / +128 (north / south)
(`D_800234CC` = {-1, +1, -128, +128, 0}; entry 4 is the cell itself). Fields, low to high **[code]**:

| Bits | Mask | Meaning |
|------|------|---------|
| 0-3 | `0x0000000F` | **Object number**: which of the (up to 8) map objects currently shows this piece, `0xF` = none. Always `0xF` in the files; set at run time when the piece is loaded |
| 4-15 | `0x0000FFF0` | **Tile id** (12 bits), `0` = no piece here. Low 8 bits = piece number (sub file name `"00" + 2 hex digits` in a `*_CHUNK.MCD`), high 4 bits (`id >> 8`) = **group**: the group selects which of the six chunk files of the level (`LD+0x14`) holds the piece, through the table `D_800234D8` = {0, 1, 0, 0, 2, 3, 4, 5, ...} (group 0 -> file 0, 1 -> 1, 4 -> 2, 5 -> 3, 6 -> 4, 7 -> 5). Level 0: `EA`, `EC`, `EI`, `EP`, `ER`, `ES` |
| 16-19 | `0x000F0000` | **Side mask**: bit 0 = west neighbour, bit 1 = east, bit 2 = north, bit 3 = south. When the player enters the cell, `func_80033454` also loads the neighbours whose bit is set (plus the cell itself); the same bits tell the path graph code (`func_800C5DE4`) which sides have a graph to join with the neighbour, and the vehicle code (`func_800AD8AC`) which directions are open. In the exterior most cells have `3` (east-west street), `12` (north-south street) or `0` |
| 20 | `0x00100000` | Run time flag: the piece of this cell is being loaded (set by `func_8003178C`, cleared when the object is set up). Never set in the files |
| 21 | - | Unused (0 everywhere) |
| 22-27 | `0x0FC00000` | **Minimap symbol**: 6-bit sprite number 0..41 drawn for the cell by the minimap (`func_800328C0`, `text_80031BF0.c`): sprite `n` of texture set 2 at offset `0x920 + n * 16`, numbers 0x27 / 0x28 / 0x29 are drawn as 0x60 / 0x61 / 0x62; tinted with the colour of the cell's group (`D_800627D4`). Frequent: 0 (309 cells), 14, 15, 33, 34 (E1) **[code][disc]** |
| 28-31 | `0xF0000000` | **Colour index**: entry of the `TINT` table (only the first 16 of the 32 entries can be reached) used as the tint of the piece (`obj->f20C = &TINT[word >> 28]`, `Map_Setup`). The lights of the piece blend their colours with it at set-up (light flags bit 6 / 7, [map_records.md](map_records.md)) |

## Last cell
The word of cell 16383 (x = 127, z = 127) is `0x544F4F46`, the ASCII text **`FOOT`**, a footer marker of the file, not a real cell: its object nibble
is `6` instead of `F` in every `CMAP` on the disc **[disc]**. No piece can be placed there.

## Examples
- Interior `IC` (the Batcave, according to the author's notes): four pieces `1`..`4` at (1,1), (8,1), (1,2), (8,2); the pieces at (1,1) / (1,2) are joined
  north-south by side bits 3 and 2 (`0xB008001F`, `0xB004002F`), the colour index is 11 for the first two **[disc]**.
- Exterior `E1`: 1592 cells with a piece (445 distinct tile ids, not counting the footer cell; groups 0, 1, 4, 5, 6, 7); all but 10 distinct (group, piece) pairs find their
  sub file in the chunk file chosen by the table above **[disc]**.

## Open
- Meaning of the 16 colour entries of a level beyond "tint of a piece" (they are plain RGB multipliers; which colour goes with which
  kind of place is level design, not format).
