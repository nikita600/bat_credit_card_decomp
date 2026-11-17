[Index](README.md)

# Executables

- `SLUS_003.93`: `PS-X EXE`, load address 0x80010000, text start +0x800, PC 0x80061868, gp 0x80069D58.
- `MISC/OVERLAYn.OVL`: no PS-X EXE header; the file is loaded at its base address and entered through a table of function pointers at
  its start. The head of each is rodata (strings, jump tables), then code, then data. Bases and loaders **[code][disc]**:

  | File | Asset entry | Base | Loaded by |
  |------|-------------|------|-----------|
  | `OVERLAY1.OVL` (front end) | 79 | 0x8008CC90 | `Overlay_Load(&D_80062708[0])` (`text_8002CBE0.c`); init 0x8008E010, exit 0x8008E038 |
  | `OVERLAY2.OVL` (game) | 80 | 0x8008CC90 | `D_80062708[1]`; init 0x8008FEA4, exit 0x8008FECC |
  | `OVERLAY5.OVL` (Batcomputer) | 81 | 0x80010000 | not traced here (the same RAM as the world grid `CMAP`) |
  | `OVERLAY3.OVL` | 82 | 0x8008CC90 | `D_80062708[2]`; init 0x8008CC94, exit 0x8008CC9C. The file is 20 bytes: a stub |
  | `OVERLAY4.OVL` (mini game table) | 83 | 0x8001E000 | OVL5 `func_80014A18` through `func_8002DDAC` |
  | `OVERLAY6.OVL` (memory card) | 84 | 0x80017000 | OVL1 front end through `func_8002DDAC` |

  `OverlayDesc` (0x14 bytes, `D_80062708[3]`): `u32 address` (0 in the file), `AssetEntry *request`, `init`, `exit`, `s16 id`.

## Asset table (`D_80061CB0`) **[code][disc]**

The EXE names every file the game opens in a table of **131 entries of 20 bytes** at 0x80061CB0 (the "file id" of
[level_data.md](level_data.md) and of the loaders is the index):

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 | name | Pointer to the path without the leading backslash, e.g. `GFX0\INGAME.MCD` |
| 0x04 | 4 | size | Bytes; **0 in the EXE**, filled by the search |
| 0x08 | 4 | buffer | Load address; 0 = allocate on load (rounded up to whole sectors) |
| 0x0C | 4 | pos | CD position (`CdlLOC`: minute, second, sector, mode); **0 in the EXE** |
| 0x10 | 2 | flags | Bit 0 = loaded, bit 1 = position known; **0 in the EXE** |
| 0x12 | 2 | - | Padding |

- **Positions are not stored in the EXE.** `Asset_Search` (0x8004FC50) builds `"\%s;1"` from the name, calls `CdSearchFile`
  (up to 3 tries) and stores the position and size from the ISO9660 directory, then sets flag bit 1. All 131 entries of the
  NTSC-U EXE have size, position and flags 0. Every CD read of the game goes through such an entry: `Asset_Load_Blocking` and
  `Asset_LoadFromCD` read from `pos`, the MCD sub-file reader adds the sub file's start sector to `pos` (`CdPosToInt` /
  `CdIntToPos`, 0x80050030), the XA player (`text_8003FF00.c`) plays from `pos` to `pos + size / 2336` sectors, and the movie
  player calls `CdSearchFile` itself (`core_movie.c`). The overlays contain no calls to the CD library (all six files scanned for
  `jal` to `CdControl*`, `CdRead*`, `CdSearchFile`, `CdIntToPos`, `CdPosToInt`).
- **Consequence for a rebuilt disc:** files may move and change size; the EXE needs no patch as long as the ISO9660 file system
  (primary volume descriptor, path table, directory records) is valid and the names stay the same. The MCD archives keep their own
  sector numbers relative to the archive start ([mcd_archive.md](mcd_archive.md)). XA and STR files must keep their Mode 2 Form 2
  interleaving. Not checked: limits of the libcd `CdSearchFile` of this build (number of directories, size of a directory) **TODO**.
- Entries: 0-8 `GFX0` archives, 9 `SECT0\LEVDATA.BND`, 10-78 the district archives of `SECT0`/`SECT1`/`SECT2` (`*_CHUNK`, `*_TPAGE`,
  main archive), 79-84 overlays (order 1, 2, 5, 3, 4, 6), 85-96 `MISC\DEMO1..12.BIN`, 97-108 `DEMOnE.BIN`, 109-121 XA files, 122-130
  STR files. Not on the NTSC-U disc: the 12 `DEMOnE.BIN`, the localised XA files `XA0nDE/FR/ES/IT.XA` and `STR\DUMMY.STR`
  (never found, so never loaded in this version).

## Save data (memory card)

See [memory_card.md](memory_card.md).
