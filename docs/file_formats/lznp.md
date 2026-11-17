[Index](README.md)

# LZNP (compressed blob)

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
