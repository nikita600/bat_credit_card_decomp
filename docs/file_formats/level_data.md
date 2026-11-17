[Index](README.md)

# Level descriptors (`SECT0/LEVDATA.BND`)

One file with the settings of every level. Game code: `MAP_LevelDataBND_Setup` (0x80030C9C, loads the file and walks it with the
table at 0x8006276C) and `LevelData_Setup` (0x80030C20, `core_map.c`). Evidence: **[code]** = read in the ported code, **[disc]** =
read from the disc image.

## File
- `FORM` with subtype `LEVL` (11 496 bytes), 33 chunks `LD00` .. `LD32`, each exactly **340 bytes (0x154)** **[disc]**.
- The level number is the number in the chunk name: the handler compares the two last characters (decimal) with the requested level,
  copies the 0x154 bytes of the matching chunk **to the global block that starts at 0x8007C724** (`D_8007C718 + 0xC`), clears the three
  words in front of it (0x8007C718 / 0x8007C71C / 0x8007C720: level number of the models and two model files, set elsewhere) and stops
  the walk. The record is therefore not a separate structure in memory: its fields are plain globals of the engine and
  some of them are changed while the level runs **[code]**.
- Levels 0, 16, 17 (the three exterior city parts `E1`, `E2`, `E3`) share the same six chunk files. Levels 26, 29 and 30 are
  empty "levels" without a map (file ids `0xFFFF`, counts 0): level 26 is the retro mini game (`Change level to 26` in the map
  script of the cheat room) **[disc]**.

## Record (0x154 bytes)
Offsets are in the chunk; the global in the third column is where the byte lands in RAM (`0x8007C724 + offset`).

| Offset | Size | Global | Field | Description |
|--------|------|--------|-------|-------------|
| 0x00 | u32 | D_8007C724 | flags | Level option bits. Bit 0: use the full-load path for the start (`func_80031D64`) instead of loading the neighbours of the start cell (`func_80033454`); bit 1: passes `8` to that function. Bit 2: map objects are set up by the per-frame map update. Bit 7 (`0x80`): sound state option: the bit itself is passed to `func_80041188` when the sound engine starts, and the player code calls `func_80041188(drop)` per frame only while it is set. Bits 3-6 select the **background layers** drawn every frame by `func_800A4334` (OVL2, called from the game loop `func_800A5B0C`) **[asm]**, all positioned from the camera yaw (`GsGetWorkBase+0x10`): bit 3 (`0x08`) `func_800A3E50`: a ring of 7 sprites around the horizon (texture set 6); bit 4 (`0x10`) `func_800A40AC`: a 4 x 3 grid of sky tiles scrolled by yaw and pitch (texture set 9, so these levels also have `textures kind 9` = 32); bit 5 (`0x20`) `func_800A4270`: one backdrop sprite pair (offset `0x3C` minus a camera-dependent value); bit 6 (`0x40`, only checked when bit 5 is clear) `func_800A42B8`: a backdrop sprite whose vertical offset follows the yaw (clamped to 0..0xF0). The exteriors (levels 0, 16, 17) have `0x38` (bits 3, 4, 5); level 18 has `0x48` (bits 3, 6) although it also has kind 9 textures; the interiors with `0x4D` / `0xCD` (levels 8, 10, 11, 13) have bits 3 and 6. Values seen: `0x00`, `0x05`, `0x38`, `0x48`, `0x4D`, `0x80`, `0x85`, `0x87`, `0xCD` **[code][disc]** |
| 0x04 | u32 | D_8007C728 | startX | Default start position, in **cells of 512 units** of the whole world: `x = (value << 9) + 0x100` **[code]** |
| 0x08 | u32 | D_8007C72C | startZ | Same for z **[code]** |
| 0x0C | u16 | D_8007C730 | startYaw | Start direction, 12-bit angle (0..4095; e.g. 0, 1024, 2048) **[code][disc]** |
| 0x0E | u16 | - | - | Padding, 0 |
| 0x10 | u32 | D_8007C734 | tpage file | File id (index of the table at 0x80061CB0) of the tile page archive `*_TPAGE.MCD` of the level, `0xFFFF` = none. Example: level 1 -> 14 = `SECT0\IB_TPAGE.MCD` **[disc]** |
| 0x14 | 6 x u32 | D_8007C738 | chunk files | File ids of up to six `*_CHUNK.MCD` archives that hold the map pieces; the group of a tile id of the [world grid](world_grid.md) selects one (table at 0x800234D8). Level 0: `EA, EC, EI, EP, ER, ES`; all other levels use one file, the remaining five are `0xFFFF` **[code][disc]** |
| 0x2C | u32 | D_8007C750 | main file | File id of the district archive `X.MCD` that holds the models (`MODL`), the texture page (`TPGE`) and the message text of the level (level 1 -> 15 = `IB.MCD`; levels 0/16/17 -> `E1/E2/E3.MCD`) **[code][disc]** |
| 0x30 | u32 | D_8007C754 | max chunk | Largest allowed `MAP0` chunk (plus 8) in bytes: 0x16800 .. 0x24800; `Map_Handler` stops with an error if a chunk is bigger **[code]** |
| 0x34 | u32 | D_8007C758 | max body | Largest allowed body (header `H[0x48]`) of a map piece: 0x1644 .. 0x61A8 **[code]** |
| 0x38 | u16 | D_8007C75C | objects | Number of map objects (pieces kept ready at once): 8 in the exterior, 1-4 in the interiors **[code]** |
| 0x3A | u16 | D_8007C75E | units | Number of map units (load buffers): 5, 4, 3, 2 or 1 **[code]** |
| 0x3C | u16 | D_8007C760 | tpage contexts | Number of tile page contexts of the level: equal to the number of texture records with kind `0xFF` below in every level that has maps (6 in the exterior, 5 in the interiors), i.e. the most texture keys a piece may use (header `H+0x6A`); 4 in the empty levels, which have none. Not read by the code **[disc]** |
| 0x3E | u16 | D_8007C762 | textures kind 1 | Number of sprite records for texture set 1 (`TextureHandler`): 200 or 0 (360 in the empty levels) **[code]** |
| 0x40 | u16 | D_8007C764 | textures kind 4 | Same for set 4: 200 (exterior) or 0 **[code]** |
| 0x42 | u16 | D_8007C766 | textures kind 3 | Same for set 3: 200 .. 650 **[code]** |
| 0x44 | u16 | D_8007C768 | textures kind 9 | Same for set 9: 32 or 0 (300-450 in the empty levels) **[code]** |
| 0x46 | u16 | D_8007C76A | music | Music id of the level: `0x2000 + n` (n = 0..6) or `0x8000` (exterior), 0 = none; passed as the flags word to `func_80042C10` **[code][disc]** |
| 0x48 | u16 | D_8007C76C | loading A | Number of the loading picture shown when `D_800D28DB < 0x81` (and the level is not entered from a demo), `0xFFFF` = use the default picture of the level. Pairs such as 12/11, 4/3, 10/9 **[code]** |
| 0x4A | u16 | D_8007C76E | loading B | Same for `D_800D28DB >= 0x81` **[code]** |
| 0x4C | 16 x 8 | D_8007C770 | texture records | 16 records `{u16 x, u16 y, u16 type, u16 kind}`: `type` 4 or 8 = bits per pixel (0 = unused record), `x`/`y` the VRAM position in the texture page area (e.g. 256, 128), `kind` the texture set the record belongs to (1, 3, 4, 9) or `0xFF` = a tile page context (`core_map.c`, `TextureHandler`). 7-12 records are used per level **[code][disc]** |
| 0xCC | u16 | D_8007C7F0 | fog near | Distance where the fog starts: 17944 (exterior), 13504, 11392, 9984 **[code][disc]** |
| 0xCE | u16 | D_8007C7F2 | fog far | Distance where the fog is complete: 30128, 19424, 14880, 20896 **[code][disc]** |
| 0xD0 | u16 | D_8007C7F4 | view | Small number: 10, 12 (a view/scale parameter kept in `D_8006A01C`) **[code]** |
| 0xD2 | u16 | - | - | 0 |
| 0xD4 | up to 32 x 4 | D_8007C7F8 | view table | Pairs `{s16 angle, s16 scale}` read by `func_80026E80`: angles increase (29, 88, 145, 200, 253, 302, 347 ...) with one constant scale (11, 16, 20 or 22); the **last pair has a negative angle** (e.g. -390) and ends the table; the view distance is derived from the largest scale and the cosine of that last angle. The rest of the record up to 0x154 is zero **[code][disc]** |

(The comments in `core_map.c` that call `D_8007C734` the "map data file" and `D_8007C738` the "map texture files" are the other way round:
the ids at 0x10 name `*_TPAGE.MCD` files, those at 0x14 name `*_CHUNK.MCD` files **[disc]**. The code uses the first for the texture loader
`Map_Textures_Setup` and the second for the map pieces.)

## Notes
- The world grid (the 128 x 128 table of cell words at 0x80010000) is not in this file: it is the sub file `CMAP` of the main district
  archive, see [world_grid.md](world_grid.md).
