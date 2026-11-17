# File formats

Structure only (headers, offsets, fields), never the game data itself.

Sources, in order of trust:
1. **[code]** read from the ported C in `src/reimpl` (function addresses are given);
2. **[disc]** checked by scanning the author's own disc image (`tools/scan_formats.py`; counts below are from the
   NTSC-U disc, `SLUS_003.93`);
3. **[notes]** taken from the author's older notes/C# toolkit (`BatmanAndRobin_PSX`), not re-derived from code;
4. **[guess]** inferred, mark as such until checked.

All multi-byte fields are little endian unless marked **BE**. Chunk sizes in IFF are BE.

## Overview

```
CD file system (ISO9660)            what it holds
  SLUS_003.93                       PS-X EXE (main program, see "Executables")
  MISC/OVERLAY1..6.OVL              code overlays, loaded at runtime
  MISC/DEMOn.BIN                    attract-mode recordings (1 KB each)
  GFX0/*.MCD  SECT0/*.MCD ...       MCD archives: named sub files (the main container)
  SECT0/LEVDATA.BND                 one IFF form with per-level records
  STR/*.STR  XA/*.XA                streams (movies / audio), standard PS1 formats
```

Inside an MCD archive every sub file is one of:
`FORM` (IFF container) | `LZNP` (compressed blob, usually raw pixels) | plain text (localisation) | raw data.
The type is detected from the first four bytes (and for text from the sub-file name).

## MCD archive (`*.MCD`)

- Extension / where it appears: `GFX0/`, `SECT0/`, `SECT1/`, `SECT2/` on the disc. Game code: `Mcd_GetSubFileEntry`
  (0x8004ED40), `Mcd_NameToIdx` (0x8004EB68), `Asset_Setup_2` (0x8004EE94), `LoadMdtFile` (0x8004FFD8).
- Layout **[code][disc]**: sector size 0x800. Sector 0 is a **directory of 0x100 slots x 8 bytes**; sub-file data
  follows in whole sectors. An empty slot is all zero.

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 2 | sectors | Length of the sub file in sectors (size = sectors << 11) |
  | 0x02 | 2 | start | First sector of the sub file, counted from the start of the MCD file |
  | 0x04 | 4 | name | 4 ASCII characters, no terminator |

- The directory is a **hash table**, not a list: slot index = `Mcd_NameToIdx(name)`
  (each of the 4 characters selects a 16-bit value from the table at 0x80062BF8 with index `(c - '0') & 0x1F`;
  `idx = (a<<4) + b + (c<<4) + d`, low 8 bits). Lookup probes up to 0x21 slots from that index, wrapping at 0x100,
  and compares the 4 name bytes. A reader that only walks all 256 slots and keeps non-empty ones (as the C#
  toolkit does) gets the same set.
- Sizes are whole sectors; the real size of the content is inside the sub file (IFF/LZNP header), the tail is padding.
- The directory is read first (0x800 bytes, `Mcd_SetupEntry` 0x8004EC00), then a sub file is read from its start sector.
- Sub-file names seen **[disc]** (digits = `9`, hex digit = `x`): `9999` (710, numbered forms: maps, zoom frames,
  tile pages), `GER9 JAP9 AME9 ITA9 SPA9 FRE9 ENG9` (localisation text), `MODL`/`MOD9` (models), `TPGE`/`TITG`
  (texture pages), `CMAP`, `TINT`, `MNME`, `SFX9`, `NME9`, `PAP9`, `LEV9 LE99 LOD0 FR99` (loading screens), `WARN`,
  `SML9` (small GFX sets).

### Which archive holds what **[disc]**
| File pattern | Content |
|---|---|
| `SECT0/I?.MCD` (IB, IC, ID, IG, IJ, IM, IP, IS, IT) | Per-district resources: models (`MODL`), texture pages (`TPGE`), text (`GER0`, `JAP0`, ...), sound (`GR3X`...) |
| `SECT0/I?_CHUNK.MCD` | Map chunks: sub files `0001`, `0002`, ...: each is a `FORM 0000` with one `MAP0` chunk |
| `SECT0/I?_TPAGE.MCD` | Map tile pages: sub files `0000`...: each is a `FORM 0000` with `MTP8`/`MCL8`/`MBX8` (or the 4-bit `MTP4`/`MCL4`/`MBX4`) |
| `GFX0/FRONTEND.MCD`, `INGAME.MCD` | Menu / in-game graphics (`_GFX` forms), sound banks (`SFX0`), `WARN`, `CMAP` |
| `GFX0/D?_LOAD.MCD`, `D?_ZOOM.MCD`, `D1.MCD` | Loading screens (`LZNP`), zoom-transition frames (`FORM ZOOM`) |
| `GFX0/CLUE.MCD` | Clue models (`MODL`), clue pictures (`FORM GFXC`), clue texts in 7 languages |

## IFF container (`FORM`)

- Where: most sub files of the MCDs, and `LEVDATA.BND`. Game code: `IFF_Setup` (0x8004E930).
- **[code][disc]** Layout:

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 4 | magic | `FORM` (otherwise the game asserts "Not an iff form") |
  | 0x04 | 4 | size (**BE**) | Bytes after this field, includes the 4-byte subtype |
  | 0x08 | 4 | subtype | `0000` `MODL` `_GFX` `GFXC` `ZOOM` `SFX0` `LEVL` |
  | 0x0C | ... | chunks | Repeated until `size` is used up |

  Chunk: `char id[4]; u32 size (BE); u8 data[size]; pad to even`. `size` does not include the 8-byte chunk header.
- The reader is table driven: `IFF_Setup(form, table, arg)` walks the chunks and calls
  `handler(data, id, size, arg)` for the first table entry whose 4-char pattern matches (`?` matches any
  character). A non-zero 16-bit handler result stops the walk. Chunks with no matching entry are skipped. The same
  form is often walked several times with different tables (e.g. models: once for `M/O`, once for `S/W/N`).
- Chunk handler tables (found in the EXE data, names from `symbol_addrs.txt`) **[code]**:

  | Table | Used for | Pattern -> handler |
  |-------|----------|--------------------|
  | 0x8006276C | level data (`LEVL`) | `LD??` LevelData_Setup; `????` ignored |
  | 0x80062794 | map tile page | `MTP4/8` MTP_Handler; `MCL4/8` MCL_Handler; `MBX4/8` MBX_Handler |
  | 0x80062784 | map chunk | `MAP?` Map_Handler |
  | 0x80062920 | models | `M???` Model_Handler_2; `O???` func_8003AFF4 (bounds x14) |
  | 0x80061BDC | model extras | `S???` Actor_SkeletonHandler; `W???` Actor_WEI_Handler; `N???` Actor_N_Handler |
  | 0x80062954 | textures | `B4??/B8??` Texture_Bounds_Handler; `T4??/T8??` Texture_Image_Handler; `C4??/C8??` Texture_CLUT_Handler |
  | 0x80062994 | sound bank | `X???` SFX_Handler |
  | 0x800242E0 | front end / game overlay textures | `B4??/B8??` bounds only (sprite tables) |

## LZNP (compressed blob)

- Where: loading screens (`LEV9`, `LOD0`, `FR10`, `WARN`), `CMAP`, a few pictures. 386 sub files **[disc]**.
- Header **[code][notes]**: `"LZNP"`, then **u32 BE** unpacked size, then the packed stream. The game's unpacker
  accepts a stream with or without this header (`func_8004F99C` 0x8004F99C skips 8 bytes if the magic is there;
  `func_8004FA00` returns the size). 384 of the 386 sub files unpack to exactly the header size; the other two (`ITA2`, `ITA5`) have header size 0 (empty stubs).
- Algorithm (`func_8004FA94`, 0x8004FA94): LZSS variant with 8-flag control bytes (LSB first, refilled when the
  upper byte of the running mask is empty).
  - flag 0: copy one literal byte.
  - flag 1: back reference, first byte `b`:
    - `b >= 0x60`: length 2, distance `0x100 - b`;
    - else `len = b >> 4`, `dist = ((b & 0xF) << 8) | next`; **`dist == 0` ends the stream**; `len == 5` means
      `len = next + 8`, otherwise `len + 3`.
- Unpacked content seen **[disc]**: raw 16-bit pixels (loading screens: 307200 bytes = 320x480x2 or 640x240x2 [guess],
  `FR10` 128000), `CMAP` 65536 bytes, `WARN` 327700 bytes (0x50014, probably a picture plus a 20-byte tail [guess]).

## Texture pages (`FORM _GFX`)

- Where: `FRONTEND.MCD` (`TPGE`, `TITG`), `INGAME.MCD`, per-district `TPGE`. 36 forms **[disc]**. Game code:
  `TextureHandler` (0x8003D198), handlers at 0x8003CBA8 / 0x8003CE64 / 0x8003CF08.
- Chunk ids are `<kind><depth><set><index>`: kind `B` bounds, `T` texture image, `C` CLUT; depth `4` or `8` (bits per
  pixel); `set` is a letter naming the texture set (`o p e v l g f r c` fixed sets, `0`-`9` shared sets, `w` = none;
  `Textures_GetTexPage` 0x8003C9E8); `index` is a digit that selects the VRAM rectangle entry of that set.
  Example: `B8R1`, `T8R1`, `C8R1` belong together (that is how the C# toolkit pairs them: same last two characters).
- `T` chunk **[code][disc]**: raw pixels, uploaded with `LoadImage` into the VRAM rectangle of the set entry. A page is
  256 pixels wide: `T8` = 65536 bytes (256x256, 8 bpp), `T4` = 32768 bytes (256x256, 4 bpp, two pixels per byte).
- `C` chunk **[code][disc]**: `u32 count` (number of palettes), then `count` blocks of colours:
  8 bpp = 256 x u16 (0x200 bytes, chunk size 516 for one palette), 4 bpp = 16 x u16 (0x20 bytes, `C4G0` 164 = 4 + 5x32).
  Colours are PS1 15-bit (`BGR555`). On load the handler fixes the transparency bit: colour 0 stays 0, other colours get
  bit 15 set, a black colour becomes 0x0421.
- `B` chunk **[code][disc]**: `s16 count`, then `count` records of 6 bytes `{u8 x, u8 y, u8 w, u8 h, u8 palette, u8 unused}`
  (chunk size = 2 + 6n, e.g. 392 = 2 + 65x6). The game turns each into a 16-byte sprite record (4 UV corner pairs,
  CLUT id, tpage) appended to the set's table; entries are bounds-checked against the set limit. (The C# toolkit
  reads `palette` as an s16 and ignores the last byte.)

## Models (`FORM MODL`)

- Where: `MODL`/`MOD1`/`MOD2` sub files of the district archives and `CLUE.MCD`. 74 forms **[disc]**.
  Game code: `Models_Setup` (0x8003B090), `Model_Handler` (0x8003AEC8), `Model_Setup` (0x8003A734).
- Chunks: `M<nnn>` model number nnn (decimal, via `Core_NumStrToInt`); `O<nnn>` same layout, bounds scaled by 14 on
  load (big models); `S<nnn>` skeleton, `W<nnn>` ("WEI", per-vertex weights [guess]) and `N<nnn>` (animation data
  [guess]) for the same model number. Counts in the scan: M 987, O 148, S 148, W 148, N 1769.
- `M`/`O` chunk **[code]** (equals the C# notes by the author):

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 2 | count | Low 12 bits: vertex count. High 4 bits: flags (`(count >> 10) & 0x1C` goes to the entry flags) |
  | 0x02 | 2 | size | Number of 12-byte primitive records; `size < 0x18` also sets entry flag 0x40 |
  | 0x04 | 1 | texture | Texture set letter (same codes as above); selects the page of the model |
  | 0x06 | 12 | bounds | 6 x s16 bounding values; the game keeps the first three as they are and the last three negated [guess: max/min corners] |
  | 0x12 | 2 | flag | Non-zero: an extra 6-byte-per-vertex array exists (`arr6`) |
  | 0x14 | size x 12 | primitives | 12-byte records (polygons) |
  | next | count x 4 | vertices XY | pairs of s16 |
  | next | count x 2 | vertices Z | s16 |
  | next | count x 6 | extra array | present only if `flag != 0`; the formula in the code is `verts + count*6` |

  When the global flag 0x40 is set and the model is a "small" one (model number 0, texture set 4, or numbers 0x20-0x2F), all
  vertices and bounds are divided by 4 in place.
- Skeleton `S` chunk **[code]** (`func_80029ABC` 0x80029ABC): header describes bone 0: `u16 count` at +4 (index of the
  last bone, below 0x20), `u8 ncmd` at +8, command bytes from +9; bones 1..count follow at `0x50` bytes each:
  `s16 parent`, `u8 ncmd` at +3, `u8 cmds[4]` at +4, two 4x3 matrices (`local` at +8, `after` at +0x28), 8 extra bytes at +0x48.
  Bone commands 0-10 pick how the animation track values (translation along an axis, rotation about X/Y/Z, three
  rotations, a 3-translation, ...) are turned into a matrix. Track format: see below.
- Animation track **[code, partly]**: per frame a list of tracks `s16 stride; u16 base; u16 scale; ...; u8 channel[...]`;
  a value is `base + (channel_byte * scale >> 8)`; angles are `>> 4`, translations `<< 6`. The container (probably the
  `N` chunk) is not documented here yet.

## Maps (`FORM 0000` / `MAP0`) **[notes][disc]**

- `*_CHUNK.MCD` sub files `0001`..: `FORM 0000` -> single chunk `MAP0` (683 maps in the whole game).
- `MAP0` data begins with a header `H` (u32 offsets into the block; values are relative to H unless said otherwise):

  | H+ | Meaning |
  |----|---------|
  | 0x00 | offset of the "body", copied into the level buffer; later offsets are relative to that buffer |
  | 0x2C | 3D object table, 28-byte records (count: u16 at H+0x5C) |
  | 0x30 | ? (0x64 bytes) |
  | 0x34 | interaction class table: 256 x 6 bytes |
  | 0x38 | **script section** (see below) |
  | 0x3C | ? (~0x410 bytes) |
  | 0x40 | object animation script table, 12-byte records (count: u16 at H+0x62) |
  | 0x44 | tile/chunk map (60 x 4 bytes) |
  | 0x66 | u16 number of scripts |

  Checked by the author on all 683 maps: script section length = `H[0x3C] - H[0x38]`.
- Script section: `u16 n; u16 ?; n x command`, command = `{u8 opcode, u8 a, u8 b, u8 c}`. Opcodes 0x00-0x81 (table at
  0x800D0D78 in OVL2, names in `docs`-external file `script_commands.md` of the author's notes); scripts 0-127 are events,
  128+ object animation loops. Of note: opcode 0x60 `Cheat bit = value`, 0x7B `Change level`.
- Tile pages `*_TPAGE.MCD`, `FORM 0000`: `MTP8` = 65536 bytes, a 256x256 8-bpp tile page (`MTP4` for 4 bpp);
  `MCL8`/`MCL4` = palettes (`u32 count` + colour blocks, converted like texture CLUTs; for `MCL4` up to 4 blocks of
  16 palettes); `MBX8`/`MBX4` = array of 16-byte tile/box records, at most 0x1180 bytes (0x118 records), two fields
  of each record are filled in at load time.
- **TODO**: field-by-field layout of `H`, the 28-byte object record and the 6-byte class record is only known from the
  notes; confirm in `core_map.c` / `ovl2_*` before relying on it.

## Level data (`SECT0/LEVDATA.BND`)

- `FORM` subtype `LEVL`, chunks `LD00`..`LD32` of **0x154 bytes** each **[code][disc]**. `LevelData_Setup` (0x80030C20)
  compares the last two chunk characters (decimal) with the current level number, copies the 0x154 bytes of the matching
  chunk to the level data block (offset +0xC) and stops the walk. Field layout: **TODO**.

## Localisation text **[notes][disc]**

- Sub files named `<LANG><n>`: `ENG AME GER FRE ITA SPA JAP` plus a digit, and the short forms `EN GE FR IT SP JA AM`
  followed by two characters (one per level / screen). No magic number.
- Content: ASCII strings terminated by `0x00`; a literal backslash + `n` (two characters) is a line break.

## Sound banks (`FORM SFX0`) **[code][disc]**

- `FRONTEND.MCD`, `INGAME.MCD`. Chunks `X<nnn>` (sound number nnn, decimal). `SFX_Setup` (0x8003FDA4) reads the sub file,
  `IFF_Setup`s it with table 0x80062994, `SFX_Handler` (0x8003FC54) passes each chunk to `func_8003F7D4`, which
  uploads it into SPU memory and returns the handle stored in `Sfx_Handles`. The chunk payload starts with a small
  header (e.g. `0c 00 00 00 00 ea 02 00 ...`) followed by SPU ADPCM data. **TODO**: header fields.

## Other forms in the archives

- `FORM GFXC` (clue pictures, chunks `G000`..) **[disc]**: pictures with their own compression (chunk starts `04 01 00 ...`).
  Not decoded yet. **TODO**.
- `FORM ZOOM` (`D?_ZOOM.MCD`, sub files `0000`..): 300 chunks named `0000`.. each a few hundred bytes to ~1.4 KB
  (frames of the zoom transition, `text_8004A0C8`). Not decoded yet. **TODO**.

## Raw files on the disc

- `MISC/DEMOn.BIN` (1024 bytes each, 12 files; `n` with `E` suffix names exist for the other region in the EXE strings):
  stream of `u16 pad_state, u16 repeat_count` pairs (first pair `ff ff 1c 00` = no buttons for 0x1C frames) **[guess]**;
  played by the attract mode (`Core_State` 0xC/0xD, 0x12C1 frames at most, see `ovl2_gamep1.c`).
- `STR/*.STR`: standard PS1 MDEC movie streams, played by `core_movie.c`. `XA/*.XA`: CD-XA ADPCM audio.
  Standard formats, nothing game specific documented here.

## Executables

- `SLUS_003.93`: `PS-X EXE`, load address 0x80010000, text start +0x800, PC 0x80061868, gp 0x80069D58.
- `MISC/OVERLAYn.OVL`: no PS-X EXE header; the file is loaded at the overlay base (OVL1/2: 0x8008CC90, OVL5: 0x80010000,
  OVL6: 0x80017000; OVL4 base unconfirmed). The head of each is rodata (strings, jump tables), then code, then data.
  The EXE holds a table of overlay names/addresses at 0x800622C8 (0x14 bytes per entry).

## Save data (memory card)

- Slot structure: see `docs/raw_offsets_structs.md` (`SaveSlot`, 0x12E0 bytes; three slots in the OVL6 card buffer).
  File-level layout of the card (header, icon, block use): **TODO**, `ovl6_saveload.c`.

## Open items
- [ ] `GFXC` and `ZOOM` chunk formats; `SFX0` chunk header; `N` animation chunk; `LD` record fields.
- [ ] Confirm the `MAP0` header and the 28/12/6-byte tables against `core_map.c` and the OVL2 code.
- [ ] Verify the DEMO format in the demo playback code of OVL2.
- [ ] Memory card file layout.
