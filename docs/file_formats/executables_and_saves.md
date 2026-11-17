[Index](README.md)

# Executables

- `SLUS_003.93`: `PS-X EXE`, load address 0x80010000, text start +0x800, PC 0x80061868, gp 0x80069D58.
- `MISC/OVERLAYn.OVL`: no PS-X EXE header; the file is loaded at the overlay base (OVL1/2: 0x8008CC90, OVL5: 0x80010000,
  OVL6: 0x80017000; OVL4 base unconfirmed). The head of each is rodata (strings, jump tables), then code, then data.
  The EXE holds a table of overlay names/addresses at 0x800622C8 (0x14 bytes per entry).

## Save data (memory card)

- Slot structure: see `docs/raw_offsets_structs.md` (`SaveSlot`, 0x12E0 bytes; three slots in the OVL6 card buffer).
  File-level layout of the card (header, icon, block use): **TODO**, `ovl6_saveload.c`.
