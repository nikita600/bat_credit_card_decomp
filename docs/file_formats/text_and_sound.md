[Index](README.md)

# Localisation text **[notes][disc]**

- Sub files named `<LANG><n>`: `ENG AME GER FRE ITA SPA JAP` plus a digit, and the short forms `EN GE FR IT SP JA AM`
  followed by two characters (one per level / screen). No magic number.
- Content: ASCII strings terminated by `0x00`; a literal backslash + `n` (two characters) is a line break.

## Sound banks (`FORM SFX0`) **[code][disc]**

- `FRONTEND.MCD`, `INGAME.MCD`. Chunks `X<nnn>` (sound number nnn, decimal). `SFX_Setup` (0x8003FDA4) reads the sub file,
  `IFF_Setup`s it with table 0x80062994, `SFX_Handler` (0x8003FC54) passes each chunk to `func_8003F7D4`, which
  uploads it into SPU memory and returns the handle stored in `Sfx_Handles`. The chunk payload starts with a small
  header (e.g. `0c 00 00 00 00 ea 02 00 ...`) followed by SPU ADPCM data. **TODO**: header fields.
