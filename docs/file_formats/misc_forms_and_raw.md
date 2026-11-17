[Index](README.md)

# Other forms in the archives

- `FORM GFXC` and `FORM ZOOM`: Batcomputer pictures, see [batcomputer_pictures.md](batcomputer_pictures.md).

## Raw files on the disc

- `MISC/DEMOn.BIN` (1024 bytes each, 12 files; `n` with `E` suffix names exist for the other region in the EXE strings):
  stream of `u16 pad_state, u16 repeat_count` pairs (first pair `ff ff 1c 00` = no buttons for 0x1C frames) **[guess]**;
  played by the attract mode (`Core_State` 0xC/0xD, 0x12C1 frames at most, see `ovl2_gamep1.c`).
- `STR/*.STR`: standard PS1 MDEC movie streams, played by `core_movie.c`. `XA/*.XA`: CD-XA ADPCM audio.
  Standard formats, nothing game specific documented here.
