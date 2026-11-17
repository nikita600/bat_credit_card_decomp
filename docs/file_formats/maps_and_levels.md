[Index](README.md)

# Maps (`FORM 0000` / `MAP0`)

A **map** is one square piece of the world: 32768 x 32768 world units, divided into 64 x 64 cells of 512 units. The
world is a grid of such pieces (the cell word of the world grid keeps a 12-bit tile id, the sub file is found by the low
8 bits of it). A piece is loaded on demand from the district's `*_CHUNK.MCD` (which piece lies where: [world_grid.md](world_grid.md)); its textures come from `*_TPAGE.MCD`.
Game code: `Map_Setup_2` (0x80030718, loads the sub file), `Map_Handler` (0x8002ED50), `Map_MapAssetSetup` (0x8002F27C,
the only place that reads the header), `Map_Textures_Setup` (0x8002F5D4).
Evidence: **[code]** = read in the code, **[disc]** = verified on all 683 maps of the disc.

## Where the files are
- `SECT0/I?_CHUNK.MCD` and the other district chunk archives: sub files named by the tile id as 4 hex digits
  (`"00" + 2 hex digits`, upper case, e.g. `0001`, `00A3`). Each sub file is `FORM 0000` holding one chunk `MAP0`.
  683 maps in total **[disc]**.
- `I?_TPAGE.MCD`: sub files `0000`... named by the texture key stored in the map header; `FORM 0000` with
  `MTP8`/`MCL8`/`MBX8` (or `MTP4`/`MCL4`/`MBX4`), see the end of this file.

## `MAP0` chunk layout
`H` is the start of the chunk payload. The header is **0x84 bytes** (`H[0] == 0x84` in all maps **[disc]**).
Offsets in the first group are **relative to `H`** (absolute inside the chunk). Offsets in the second group are
**relative to the "body"**, the block `H + 0x84 .. H + 0x84 + H[0x48]` which the loader copies to a work buffer
(`Core_CopyTo`, checked against the buffer size, `Map_MapAssetSetup`). `H[0x48]` is therefore the body length and the
first absolute table (vertices) starts exactly behind the body **[disc]**. All numbers little endian.

### Header
| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | body | Offset of the body = 0x84 (**[code][disc]**) |
| 0x04 | u32 | verts | Vertex X/Y pairs: `s16 x, s16 y`, count `u16[0x4C]` -> `obj+0x23C` |
| 0x08 | u32 | heights | `s16` heights, one per vertex (`u16[0x4C]` entries) -> `obj+0x240` |
| 0x0C | u32 | prims | 12-byte primitive records, count `u16[0x4E]` -> `obj+0x234`. Same record as in a model (render commands, layout in [models.md](models.md#primitive-records-render-commands)); grouped into lists that end with bit 7 of byte 0x0A, the coarse grid points to the start of each list |
| 0x10 | u32 | cells | **Cell table**: 64 x 64 records of 8 bytes (always 0x8000 bytes) -> `obj+0x22C`. Index: `row * 64 + column` with `column = (x >> 9) & 63`, `row = (z & 0x7FFF) >> 9` |
| 0x14 | u32 | coarse | **Coarse mesh grid**: 32 x 32 `u32` (always 0x1000 bytes) -> `obj+0x230`. Index `((z >> 3) & 0xF80) + ((x >> 8) & 0x7C)` bytes; one word per 1024 x 1024 unit tile, see "Coarse grid word" below |
| 0x18 | u32 | nodes | **Path nodes**: 16-byte records, count `u16[0x54]` -> `obj+0x244`. `s32 x, s32 z` (relative to the piece), up to 4 neighbour node indices at +0x0A..+0x0D (0xFF = none). Only the camera mode 0x54 uses it: the cell's byte 1 (when not 0xFF) is the node number (`ovl2_text_800A73C8.c`). In the data byte 1 is often larger than the node count, so it is a general zone number first, see the cell record |
| 0x1C | u32 | end | Size of the chunk (equal to the chunk size in all maps **[disc]**) |
| 0x20 | u32 | views | **Camera view block** -> `obj+0x258`, the last block of the chunk (`0x80 + 6 * N` bytes, padded to 4). See "Camera views" below **[code][disc]** |
| 0x24 | u32 | enemies | (body) 36-byte **enemy records** (layout in [map_records.md](map_records.md)), count `u16[0x58]` -> `obj+0x238` (`ovl2_enemies.c`, creates enemy `idx` from record `idx`) |
| 0x28 | u32 | pickups | (body) 20-byte **pickup records** (items lying in the level), count `u16[0x5A]` -> `obj+0x248` (layout in [map_records.md](map_records.md)) |
| 0x2C | u32 | objects | (body) 28-byte **3D object records**, count `u16[0x5C]` -> `obj+0x24C` (layout in [map_records.md](map_records.md)) |
| 0x30 | u32 | lifts | (body) 20-byte **lift / moving platform records**, count `u16[0x60]` -> `obj+0x250` (layout in [map_records.md](map_records.md)) |
| 0x34 | u32 | classes | (body) **interaction class table**, 256 records of 6 bytes (`u16[0x64]` is 256, or 0 in a few maps) -> `obj+0x254` |
| 0x38 | u32 | scripts | (body) **script section**, `u16[0x66]` scripts -> pointer table at `obj+0x25C`, see below |
| 0x3C | u32 | lights | (body) 20-byte **light records**, count `u16[0x56]` -> `obj+0x664` ([map_records.md](map_records.md)) |
| 0x40 | u32 | anims | (body) 12-byte **texture animation records**, count `u16[0x62]` -> `obj+0x660`; the renderer takes the uv reference of a polygon from here when its flag `0x1000` is set ([map_records.md](map_records.md)) |
| 0x44 | u32 | colquads | (body) 4-byte **colour index records** of the Gouraud quads, count `u16[0x68]` (0..128) -> `obj+0x668` ([map_records.md](map_records.md)) |
| 0x48 | u32 | bodylen | Length of the body (copied by the loader) |
| 0x4C | u16 | nverts | Number of vertices (`verts`, `heights`) |
| 0x4E | u16 | nprims | Number of primitive records |
| 0x50 | u16 | gridW | 64 in all maps; row length of the cell table (`obj+0x218`) |
| 0x52 | u16 | gridH | 64 in all maps (`obj+0x21A`) |
| 0x54 | u16 | nnodes | Number of path nodes (`obj+0x210`) |
| 0x56 | u16 | nlights | Light records (`obj+0x224`) |
| 0x58 | u16 | nenemies | Enemy records (`obj+0x212`) |
| 0x5A | u16 | npickups | Pickup records |
| 0x5C | u16 | nobjects | 3D object records |
| 0x5E | u16 | - | 0 in all maps |
| 0x60 | u16 | nlifts | Lift records |
| 0x62 | u16 | nanims | Animation records (`obj+0x220`) |
| 0x64 | u16 | nclasses | 256 or 0 (`obj+0x214`) |
| 0x66 | u16 | nscripts | Number of scripts (`obj+0x216`) |
| 0x68 | u16 | ncolquads | Colour index records (`obj+0x222`) |
| 0x6A | u16 | nkeys | Number of used texture keys below (4..6; equal to the count of keys `!= 0xFFFF` in all 683 maps). Not read by the code **[disc]** |
| 0x6C | 6 x 4 | texture keys | Six entries `{u16 key, u16 extra}`; key `0xFFFF` = unused. See below |

(The table sizes follow from the offsets: `next offset - this offset == record size * count` holds in all 683 maps for every
row marked with a count **[disc]**. Names of the fields are mine; the `obj+...` columns are offsets in the runtime
world object filled by `Map_MapAssetSetup`.)

Differences to the author's earlier notes: the offsets agree, but the notes assigned some tables to the wrong runtime fields; the
table at `H+0x28` (pickups, 20 bytes, `u16[0x5A]`) and `H+0x3C` (lights, 20 bytes, `u16[0x56]`) were not recognised as separate tables, and the
"tile/chunk map (60 x 4)" at `H+0x44` is a 4-byte table whose count is `u16[0x68]` (0..128), not a fixed 60.

The world object of a piece also has a **colour table** of 132 words at `obj+0x0C` (`RayObj.data`, handed to the renderer as
`RenderReq.data`): entry `n` (0..127) is the colour of light `n` (see the light record), the polygons' colour index points into it, and the
word at `obj+0x20C` (entry 0x80) is a pointer to the piece's `TINT` colour ([world_grid.md](world_grid.md)) **[code][asm]**.

### Coarse grid word (table `H+0x14`) **[code][disc]**
Read only by the ray walker of the renderer (`core_RayCone.c`: `func_80025CCC` walks rays across the view cone (angles from the level's view table) over the tiles of the 3 x 3
pieces around the camera, `ray_visit` collects the lists to draw; `func_80025AE8` asks whether a tile was seen in this frame, used by the
clue scanner). Checked on all 683 maps (346 090 used words, 353 302 empty ones):

| Bits | Meaning |
|------|---------|
| 0-3 | **Visibility walls** of the tile: 1 = side towards -z, 2 = +x, 4 = +z, 8 = -x. A ray that leaves the tile through a side with its bit set stops there (the tile itself is still drawn). Usually paired with the opposite bit of the neighbour (231 496 of 245 303 `+x` walls and 231 819 of 246 333 `+z` walls that have a neighbour inside the piece); the rest are one-sided |
| 4-16 | Index of the first primitive record of the tile's list (`0x1FFF` = nothing to draw); all point to the start of a list |
| 17-28 | Copy of bits 4-15 (equal in every used word; `0xFFF` in empty words). Not read |
| 29-30 | 0 |
| 31 | Run time: tile already visited in this frame (set by the walker, cleared by `func_80025BE8`); 0 in the files |

An empty word is `0x1FFFFFF0` plus possible wall bits.

### Cell record (8 bytes, table `H+0x10`)
One record per 512 x 512 unit cell of the piece: `record = cells + ((z & 0x7FFF) >> 9) * 64 * 8 + ((x >> 9) & 63) * 8`
(`func_800337C8`, 0x800337C8, returns this pointer for a world position or NULL when no piece is loaded there).
The accessors are `func_80033864` (kind), `func_800338DC` (floor height), `func_80033B94` (ceiling height) and
`func_80033BEC` / `func_80034050` (slope limits), all in `text_80031BF0.c`. Counts below are from all 2 797 568 cells of
the 683 maps **[disc]**.

| Byte | Field | Meaning | Evidence |
|------|-------|---------|----------|
| 0 | camera | **Camera mode of the cell.** `0x40` is the default and is also used when there is no record; `0` = behind the player; `0x41`-`0x58` are the special views of `func_800A8A4C` (lookout, vehicle, scroll, path node 0x54, ...); `0xFF` = the camera may stay anywhere (`func_800A8330`); values `0x64`-`0x83` are replaced by a byte of the map's user-defined camera table (`obj+0x624+k`, the 32-byte table filled by the script command "Set user defined camera attribute", `obj+0x688`, initial value 0x40). **Any other value (1..0x3F) is a group of fixed camera views** of the block `H+0x20` (see "Camera views"). 0 in 75 % of the cells, 0xFF in 14 % | **[code]** `func_800A82CC`, `func_800A886C`, `func_800A8A4C` |
| 1 | zone | Zone / path node number, `0xFF` = none. Camera mode `0x54` uses it as the index of a 16-byte node of the table `H+0x18`; `func_800C26F0` (OVL2 enemies) returns it for an object's position. 0 in 66 % of the cells, 241 distinct values | **[code]** |
| 2 | flags | Bit 0 = an object (model with its own collision) stands in the cell; the loader sets it at run time (`text_8003B1C0.c`: model extent), and it is already set in 755 cells of the files. **Bit 2 (`0x04`) = a lift forms the floor of this cell, bit 3 (`0x08`) = a lift forms the ceiling**; the lift number is then in byte 4 / byte 5 (see below). The lift footprint is marked at run time by `func_800AA3D0` when the lift is created, so bits 2 and 3 never occur in the files. The camera treats a cell with bit 3 as having no ceiling (`0x1FE00`) | **[code][disc]** |
| 3 | kind | **Ground / collision kind.** Low 5 bits = type, top 3 bits = direction or rotation (see below). `0x00` flat (77 % of the cells), `0x20` solid (10 %). Kind `0x15` is indirect: the real kind is taken from the 8-byte table at `obj+0x680`, index `kind >> 5` | **[code]** |
| 4 | floor | Floor height, in units of 32 (`height = byte * 32`); the kind adds a slope on top. With flag bit 2 set this byte is instead the **number of the lift** (record index in the lift table `H+0x30`) and the floor height is the lift's current height (`func_800AA468`). 0 in 51 % of the cells | **[code]** `func_800338DC`, `func_800AA468` |
| 5 | ceiling | Ceiling height in units of 32; `0` = no ceiling (the function returns `0x8000`). With flag bit 3 set this byte is the **number of the lift** whose underside is the ceiling (`func_800AA4FC`) | **[code]** `func_80033B94`, `func_800AA4FC` |
| 6 | ? | Small values (0..63, bits 0-5 only, 0 in 89 % of the cells). No reader found: none of the callers of the cell lookup `func_800337C8` in the EXE and the overlays (ported or not) and none of the users of an actor's cell pointer (`+0x30`) reads it. Probably editor data [guess] | **[disc]**, asm scanned |
| 7 | zone | **Script trigger zone**, 0 = none (98 % of the cells, 205 distinct values). Read by the script command `0x62` (`func_8009A31C`): the script goes on only while the player's current cell has zone `a`, otherwise it is terminated ([map_scripts.md](map_scripts.md)) | **[asm][disc]** |


**Kind byte (3).** Collision tests (`func_8008FF0C` in `ovl2_text_8008FEA4.c`) and the height function treat these values:
- `0x20`: solid, blocks movement (move result type 4). `0x32` and `0x40` also block for some move modes.
- Slopes and ramps come as families of four rotations, the top two bits `0x00 / 0x40 / 0x80 / 0xC0` select the direction in which the
  ground rises (the formulas use `z` for `0x00` / `0x80` and `x` for `0x40` / `0xC0`). The type in the low bits decides the shape:
  `0x04` / `0x08` half-height ramp (rises by `pos/2`), `0x05` / `0x07` full ramp (rises by the whole cell, 0x1FF), `0x0D` two-level step,
  `0x0E` / `0x0F` stairs (offsets from the tables at 0x800627EC / 0x800627FC, one value per quarter of the cell),
  `0x0A` / `0x10` / `0x11` (and rotations, listed in `func_800338DC`) use the level height from `D_800D28B8`.
- Wedge kinds for the horizontal limit (`func_80033BEC` / `func_80034050`): `0x01 / 0x41 / 0x81 / 0xC1` diagonals; `0x02 / 0x03 / 0x22 / 0x23 / 0x42 /
  0x43 / 0x62 / 0x63` and their rotations cut the cell with a line of slope 2 or 1/2.
- The most frequent kinds on the disc: `0x20` solid, `0x76 0x36 0x16 0x56` (type `0x16`, 4 variants), `0x60`, `0x40`, `0xD3 0xF3 0xB3`, `0x06`,
  `0xD6`, `0x84`, `0x04`, `0xC4`, `0x44`. Their meaning (water, ladders, edges, damage, ...) is not documented yet. **TODO**

### Texture keys (`H+0x6C`)
`Map_FindMbxCtx` / `map_bind_unit` (core_map.c) look at the six `u16` keys. Bit 15 selects the 4-bit variant (context kind 4)
instead of 8-bit (kind 8); `key & 0x7FFF` names the sub file of the `*_TPAGE.MCD` as `"00" + 2 hex digits`, loaded by
`Map_Textures_Setup`. 3444 used keys in the disc: 2216 8-bit, 1228 4-bit **[disc]**. The second halfword is the **number of MBX records (uv records)** of that
tile page (`MBX` chunk size / 16); it equals that count for all 3444 keys (the exterior pieces take their pages from `E1/E2/E3_TPAGE.MCD`).
The loader does not read it (it takes the size from the chunk) **[disc]**.

### Camera views (`H+0x20`)
Read by the camera code (`func_800A8A4C`, `ovl2_text_800A73C8.c`) **[code][disc]**:

| Offset | Size | Content |
|--------|------|---------|
| 0x00 | 64 x u8 | `first[g]`: index of the first view record of group `g` |
| 0x40 | 64 x u8 | `count[g]`: number of view records of group `g` (0 = group unused) |
| 0x80 | N x 6 | View records; `N = max(first[g] + count[g])` holds in all 683 maps, the block ends at the end of the chunk (2 bytes of padding when `N` is odd) |

The group is the camera byte of the player's cell (byte 0 of the cell record, values 1..0x3F). The camera looks at the records of the group and takes
the **last one whose direction mask has the bit of the player's facing** (`bit = 1 << (7 - (((yaw + 0x700) & 0xFFF) >> 9))`, one bit per
eighth of a turn), else the first record. View record:

| Byte | Field | Meaning |
|------|-------|---------|
| 0 | x | Camera x inside the piece, in units of 128 |
| 1 | z | Camera z inside the piece, in units of 128 |
| 2 | y | Camera height, in units of 32 |
| 3 | dirs | Direction mask: bit `7 - k` = use this view while the player faces the `k`-th eighth |
| 4 | flags | Bit 7: keep the current camera angles; otherwise the low 5 bits are the yaw in 32 steps (`((0x30 - b) & 0x1F) << 7`). Bit 5 (`0x20`): also a scanner point, see below |
| 5 | pitch | Pitch `((b - 0x80) << 3) & 0xFFF`; for scanner points also the event group |

The clue scanner (`func_800BFD78`, `ovl2_text_800BED5C.c`) reuses the first 64 view records: every record with bit `0x20` in byte 4 is a point;
when the player's scan hits it (`func_80025AE8`), an event of kind 7 with group byte 5 is fired **[code]**.

### Script section (body offset `H[0x38]`)
- Repeated `u16[0x66]` times: `u16 n; u16 reserved (always 0); n x command` where a command is 4 bytes
  `{u8 opcode, u8 a, u8 b, u8 c}`. Walking the scripts one after another reaches `H[0x3C]` exactly in all 683 maps **[disc]**.
- Opcodes 0x00-0x81, dispatcher in OVL2 (table of handlers at 0x800D0D78, debug format strings at 0x800D0B70). Script numbers
  0-127 are events, 128+ are texture animation loops. The command list and the interpreter are in [map_scripts.md](map_scripts.md).

## Tile pages (`*_TPAGE.MCD`)
`FORM 0000`, chunks read through the table at 0x80062794 (`MTP_Handler` 0x8002E980, `MCL_Handler` 0x8002EB00,
`MBX_Handler` 0x8002E9A8):
- `MTP8` / `MTP4`: 65536 bytes (`MTP8` = 256 x 256 pixels at 8 bpp); the pixels of the tile page.
- `MCL8` / `MCL4`: palettes: `u32 count`, then colour blocks of 16-bit colours, converted in place at load (colour index 0 of
  each 256-colour palette stays 0, indices up to 16 get bit 15, a black colour becomes `0x0421`; for `MCL4` up to 4 blocks of
  16 palettes, `0x1F` -> 0 and bit 15 set otherwise).
- `MBX8` / `MBX4`: 16-byte records, at most 0x1180 bytes (0x118 entries); the loader fills two halfwords of each record
  (the 4-bit variant looks one up in a remap table of the context).

## Level data (`SECT0/LEVDATA.BND`)

See [level_data.md](level_data.md).
