[Index](README.md)

# Maps (`FORM 0000` / `MAP0`) **[notes][disc]**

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
