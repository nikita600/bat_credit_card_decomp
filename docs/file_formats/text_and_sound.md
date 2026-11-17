[Index](README.md)

# Localisation text **[notes][disc]**

- Sub files named `<LANG><n>`: `ENG AME GER FRE ITA SPA JAP` plus a digit, and the short forms `EN GE FR IT SP JA AM`
  followed by two characters (one per level / screen). No magic number.
- Content: ASCII strings terminated by `0x00`; a literal backslash + `n` (two characters) is a line break.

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
