[Index](README.md)

# Localisation text **[code][disc]**

- Sub files named `<LANG><kind>`: the first three characters of the language name (`ENG GER SPA ITA FRE AME JAP`, table `D_800626EC`,
  index = language number) plus one kind character: a digit in the district archives and `CLUE.MCD` (messages of the level), `E` / `F` in
  `FRONTEND.MCD`, `G` in `INGAME.MCD`. No magic number. 119 files on the disc. (The `<LANG>n` and `<LA>nn` sub files of `D?_LOAD.MCD` are
  **pictures**, not text: see [lznp.md](lznp.md).)
- Loader `func_8002C944` (0x8002C944, reached through `Strings_Func`): loads the sub file and walks it: every string ends with `0x00`; the
  address of string `k` goes to entry `first + k` of the caller's text table (`D_8006A084`, e.g. `D_80071DB8`); **an empty string (two
  zero bytes in a row, or the zero padding of the sector) ends the file**. The count is kept in the text slot (+0x10). There is no offset table.
- Content seen **[disc]**: 10 133 strings; `%d` / `%s` style formats in 27 files (some strings are `sprintf` formats); tab `0x09` 103 times;
  bytes from `0x80` 4179 times.

### Characters (text drawer `func_8003D8FC`, `text_8003D458.c`) **[code]**
There is no character encoding table: a byte is a **glyph number**. The font is texture set 7 (letter `f`: the `B?F?` chunks of the
`_GFX` texture forms, [textures.md](textures.md)); its 16-byte sprite records are the glyphs. Both fonts are set up by the front end and the
game overlay (`func_8003D6AC`): font 0 starts at sprite 0, font 1 at sprite 214 (`+0xD60`), both with first character `0x21`.

| Bytes | Meaning |
|-------|---------|
| `0x00` | End of the string |
| `0x0A`, or `\` followed by `n` | New line (line height from the first glyph of the font) |
| `\` followed by anything else | Both bytes are skipped |
| `0x09` | Tab: next multiple of 8 character widths |
| `0x20` | Space: the width of the font's first glyph |
| `|` + `0`..`3` | Switch to font window 0..3 (only while `D_80069F0C` is set) |
| `|` + `D L O R S T U X` | Special glyph: sprite `0xD4 0xD5 0xD0 0xD3 0xCF 0xD1 0xD2 0xCE` (any other letter gives `0xCE`), the last eight sprites before font 1 [guess: the pad buttons down, left, circle, right, square, triangle, up, cross] |
| any other byte `b` | Glyph `b - 0x21` of the current font (bytes below `0x21` draw nothing). So bytes from `0x80` are simply further glyphs of the same font (accented letters); which picture each one shows is in the font texture, not in a table |

## Sound banks (`FORM SFX0`) **[code][disc]**

- `FRONTEND.MCD`, `INGAME.MCD`; 40 forms **[disc]**. Chunks `X<nnn>`: `nnn` (decimal) is the number of the **first sound** of
  the bank; a bank with `count` entries defines sounds `nnn` .. `nnn+count-1` (the sum must stay below 0x100).
  `SFX_Setup` (0x8003FDA4) reads the sub file and walks it with table 0x80062994; `SFX_Handler` (0x8003FC54) passes each
  chunk to `func_8003F7D4` (0x8003F7D4), which uploads the samples to SPU memory (allocated with `SpuMalloc` on the first
  bank of a slot, the handle is kept in `Sfx_Handles`) and fills the sound table `D_80080880`.
- Chunk payload **[code][disc]** (for all 40 banks `8 + count * 0x38 + size` equals the chunk size exactly):

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 4 | count | Number of sounds in the bank |
  | 0x04 | 4 | size | Bytes of sample data (the upload rounds it up to a multiple of 64) |
  | 0x08 | count x 0x38 | entries | One record per sound, below |
  | 0x08 + count x 0x38 | size | samples | SPU ADPCM, uploaded as one block (starts with a 16-byte silent block) |

  Entry (14 x u32, names from `SfxEntry` in `text_8003EC60.c`):

  | Offset | Field | Meaning in the loader |
  |--------|-------|------------------------|
  | 0x00 | prio | Voice priority (u16 in the record). Used when no voice is free: the voice with the lowest priority is stolen. 4967 of 4970 sounds have 0, three have 1 |
  | 0x04 | len | Play time (u16 in the record), see `flags`: ticks of the game clock, or the numerator of a pitch dependent time. Range 0..79 |
  | 0x08 | offset | Start of the sample inside the block; the SPU address is `offset + bank address` |
  | 0x0C | flags | Bit 0 (1): re-trigger on the voice the sound used last if that voice still plays it (never set on this disc). Bit 1 (2): fixed length, the voice lives `len` ticks. Bit 2 (4): endless, the voice is never aged out (`len` unused). Neither bit: the voice lives `(len << 13) / pitch` ticks (a lower pitch plays longer). Seen: 0 (4608 sounds), 2 (108), 4 (253), 6 (1) |
  | 0x10 | vol | Volume (seen: 3608, 2000) |
  | 0x14 | pitch | Pitch (seen: 500, 700, 1024) |
  | 0x18 | ar | ADSR attack rate |
  | 0x1C | aMode | Attack mode; 0 is replaced by 1 |
  | 0x20 | dr | Decay rate |
  | 0x24 | sr | Sustain rate |
  | 0x28 | sMode | Sustain mode; 0 is replaced by 1 |
  | 0x2C | sl | Sustain level (seen: 15) |
  | 0x30 | rr | Release rate |
  | 0x34 | rMode | Release mode; 0 is replaced by 3 |

  (The ADSR fields are the SDK `SpuVoiceAttr` values.) **[code][disc]** `func_8003F0C0` starts a sound: it stores `len`-derived
  `timeLeft` and `prio` in the voice slot, `func_8003EE5C` subtracts the ticks that passed (`D_8008289C`, summed from `D_800D28B1` every
  frame) from every slot and keys off voices that ended by themselves; `func_8003EF38` picks a free voice (idle, else one whose envelope has
  ended, else the lowest `prio`, ties broken by the smallest time left). Checked on all 4970 entries of the 40 banks: every `offset` is
  below the bank's sample `size`.
