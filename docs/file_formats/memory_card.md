[Index](README.md)

# Memory card save file

The game keeps all its saved games in **one file** on a PS1 memory card (15 blocks of 8 KB, managed by the BIOS file system; the
game uses `open`, `read`, `write`, `firstfile`, `erase`, `format` and the `_card_*` calls of the PsyQ library). The code is
OVERLAY6 (`src/reimpl/ovl6/ovl6_saveload.c`, loaded at `0x80017000`). Evidence: **[code]** = read in the ported code, **[data]** = read
from the data of the disc image (OVL6 and the text files).

## File name and size
- Device `bu00:` (slot 1) or `bu10:` (slot 2); path = device + name (`func_80017B84`, format `"%s%s"`).
- **Name = string 0 of the localised text file `<lang>F` of `FRONTEND.MCD`**, which the front end loads into the text table at start
  (`core_main.c`, `Asset_Frontend_Load(0, &FRONTEND, 'F')`). The US language file (`AMEF`) holds **`BASLUS-00393USA`**; the other
  language files still hold the European code **`BESLES-00102English`** (so the file name depends on the selected language) **[data]**.
- The file has **2 blocks** (16384 bytes): the block count is stored in the header (byte 3) and passed to `open` when the file is
  created (`blocks << 16 | O_CREAT`) **[code]**.
- A new save needs 2 free blocks unless the file already exists (it is replaced: erased and created again). The free blocks are
  counted by listing all files of the card (`firstfile("bu00:*")`, each file counts `ceil(size / 8192)` blocks, 15 - used = free)
  **[code]**.

## Layout **[code]**
| Offset | Size | Content |
|--------|------|---------|
| 0x000 | 0x200 | **Icon header** (the standard PS1 save header, below) |
| 0x200 | 0x100 | **Info block**: `s32 size` of the saved data, then one checksum byte per 0x400 bytes of data (up to 0xFC bytes); the rest is not initialised |
| 0x300 | size | **Data**: the three save slots one after the other, `size` = **0x3900** bytes |

- The writer pads the data length to a multiple of 0x80 (`pad = (0x80 - size % 0x80) % 0x80`, 0 for 0x3900) and then writes
  `size + pad + 0x300 + pad` = **0x3C00** bytes from the data buffer, i.e. **0x300 bytes more than the data**: the extra bytes are whatever
  follows the slot buffer in RAM (probably a quirk of the original: the length variable already contains the 0x300 bytes of header and info block). The reader only reads `info.size`
  bytes, so these bytes are ignored. The file ends up 0x3F00 bytes long (header 0x200 + info 0x100 + 0x3C00), which fits the 2 blocks.
- **Checksum** (`func_800180BC`): `sum = 5; for each byte: sum += byte + 1;` result truncated to 8 bits. One byte for every 0x400 bytes of
  data, the last chunk may be shorter (`func_800180E4`); 0x3900 bytes give 15 checksums. A mismatch when loading gives error `0xC`.

### Icon header (0x200 bytes)
Standard PS1 memory card save header; the game builds it from constants of OVL6 (`D_80018B10` .. `D_80018C30`) **[code][data]**:

| Offset | Size | Content |
|--------|------|---------|
| 0x00 | 2 | `"SC"` (0x53 0x43) |
| 0x02 | 1 | `0x12` = animated icon with 2 frames (0x11 = 1 frame, 0x13 = 3 frames in the standard) |
| 0x03 | 1 | Number of blocks of the file (2) |
| 0x04 | 0x40 | Title in **Shift-JIS**: the first 32 bytes are `D_80018B10` = "Ｂａｔｍａｎ　＆　Ｒｏｂｉｎ" (full width characters, 28 bytes + 4 zero bytes), the rest zero |
| 0x44 | 0x1C | Zero (reserved) |
| 0x60 | 0x20 | Icon palette: 16 colours of 15 bit (`D_80018C30`) |
| 0x80 | 0x80 | Icon frame 1: 16 x 16 pixels, 4 bits each (`D_80018B30`) |
| 0x100 | 0x80 | Icon frame 2 (`D_80018BB0`) |
| 0x180 | 0x80 | Icon frame 3: a second copy of `D_80018BB0` (not shown with flag `0x12`) |

## Save slots (the data)
The data is `0x3900` bytes: three slots of **0x12E0** bytes (`0x38C0`) and 0x40 unused bytes at the end. The slot buffer is one heap block
(`Memory_Alloc(0x3900)`, `D_80018AE8`). A slot is used when its first halfword is non-zero. Slot fields known from the code (see also
`docs/raw_offsets_structs.md`, the `SaveSlot` draft) **[code]**:

| Offset | Size | Content |
|--------|------|---------|
| 0x0000 | u16 | Used flag (1 after a save) |
| 0x0004 | 3 x 0x40 | Actor definition records (per the `SaveSlot` draft; `func_8009AEC8` packs the actors) |
| 0x00C4 | 0xAF0 | Event / trigger records (`func_800BFF28`) |
| 0x0BB4 | 0x258 | Event groups |
| 0x0E0C | 3 x u16 | Event counters |
| 0x0E14 | 4 | Event order |
| 0x0E3B..0x0E3E | 4 x u8 | Play time: day (shown as `day + 1`), hour (shown as `(hour + 19) % 24`, the game starts at 19:00), minute, second |
| 0x12C8 | 3 x u32 + u16 | Saved position (x, y, z, angle) (`func_800AB150` / `func_800AB118`) |
| 0x12D8 | u16 | Sound effect option (volume? [guess], `func_80043030`) |
| 0x12DA | u16 | Music option (volume? [guess], `func_80040160`) |
| 0x12DC | u16 | Option (`func_8002CD74`) |
| 0x12DE | s8 | Option (`D_8006A078`) |
| 0x12DF | u8 | Option |

The unlisted ranges (`0xC4`..`0xBB4` inner layout, `0xE18`..`0xE3B`, `0xE3F`..`0x12C8`) are written by `func_800A3E30` and `func_8009AEC8` and are
not mapped yet. **TODO**
Saving packs the game state into the slot with five functions of the game overlay (`func_8009AEC8`, `func_800A3E30`, `func_800BFF28`,
`func_800AB150`, `func_800A6474`) and then writes the whole 0x3900 byte buffer, so every save rewrites all three slots. The slot labels in the
menu are "Day %d, %2.2d:%2.2d:%2.2d" built from the play time (empty slots show the text "Empty").

## Operations **[code]**
- **Load** (`func_800177EC`): up to 4 attempts to read the file; success rebuilds the labels. Error 5 (no file) clears the three slots.
- **Save** (`func_800174A4`): checks the free space (error `0x11` when the file is new and fewer than 2 blocks are free), packs the slot, sets its
  used flag and writes, up to 5 attempts.
- **Format** (`func_800178CC`): `format("bu00:")` / `format("bu10:")`.
- A card is usable when the BIOS card status is 0 or 3 (`func_8001818C`); it is chosen by index 0 / 1, or the first usable one.

## Result codes
The OVL6 read and write functions return codes 0, 1, 2, 3, 5, 6, 7, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xF and 0x11; the others only have a message; the names are the strings of the table `D_80018C50` in OVL6 **[data]**:

| Code | Name | Meaning |
|------|------|---------|
| 0 | NoError | Success |
| 1 | NoCardPresent | No usable card |
| 2 | NotCreate | Creating the file failed |
| 3 | NotOpen | The file exists but cannot be opened (read), or opening after creation failed (write) |
| 4 | FileExists | Message only (not returned by the OVL6 functions) |
| 5 | FileNotExists | No such file (also a "no saved game" case) |
| 6 | NotReadHeader | Reading the icon header failed |
| 7 | NotReadData | Reading the data failed |
| 8 | NotReadDataHeader | Reading the info block failed |
| 9 | NotWriteHeader | Writing the icon header failed (the file is erased again) |
| 10 (0xA) | NotWriteData | Writing the data failed (the file is erased) |
| 11 (0xB) | NotWriteDataHeader | Writing the info block failed (the file is erased) |
| 12 (0xC) | ChecksumError | A checksum byte does not match |
| 13 (0xD) | SlotFree | The slot asked for is empty |
| 14 | SlotUsed | Message only (not returned by the OVL6 functions) |
| 15 (0xF) | NoMemory | Could not allocate the 0x200 byte header buffer |
| 16 (0x10) | NotFormatted | The card is not formatted; message only (not returned by the OVL6 functions, probably produced by the menu code) |
| 17 (0x11) | NoSpaceOnCard | Fewer than 2 free blocks for a new file |
| 18 (0x12) | NoSaveGame | No saved game found; message only (the OVL6 functions return 5 for this) |

The message shown to the player is `"<text n><text 26> <card number>"` (`func_80017A64`); the text is chosen by the code: 1 -> text 18 ("No memory card in"), 3/6/7/8 -> 19
("Memory card cannot be read from"), 2/4/9/10/11 -> 20 ("... cannot be written to in"), 12 -> 21 ("Error while reading memory card in"), 13/14/15 -> 22
("Error while accessing memory card in"), 16 -> 23 ("Memory card is not formatted in"), 17 -> 24 ("Not enough blocks free on memory card in"), 5/18 -> 25 ("No saved
games on memory card in"). The texts are in the `<lang>F` files of `FRONTEND.MCD` (indices of the text table).
