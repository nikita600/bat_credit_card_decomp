# PC port plan: a real hosted port, no PS1 memory emulation

Decision (user, 2026-11-20): the PC port is NOT an emulation of the PS1 address space inside a Windows process. It is a real port of
the C code, and the same sources must keep building for the PS1 (`make reimpl*`, difftest) at every step.

## Why the current approach is dropped

The first hosted milestones (docs/claude/status_pc.md) put every game variable at its PS1 address (`src/data/syms.ld`, 1299 absolute
symbols), mapped the 2 MB PS1 RAM at `0x80010000` with `VirtualAlloc`, copied the EXE into it and patched function words in the data.
That runs, but every PS1 assumption turns into a crash on the host, one at a time (all seen on 2026-11-20):

- reads / writes through NULL (+ small offset): the PS1 reads low RAM, Windows has no page 0 (`DrawVisibleCells`, `CreateNewVehicle`, `EnemyAiHub`);
- function addresses in data that nobody patched (`PlayerJumpStart` name clash, `UpdateStripScreen`, `OpenCursorMenu`, `SetPlayerH56Plus100`);
- buffers sized for the PS1 stack frame (`u16 out[2]` given to a function that fills a 0x18 byte `MoveOut`: smashed return address);
- clobbered ordering table tags (primitives overlapping each other), corrupt tables after a level exit.

Mitigations that exist now and stay only as a safety net until the steps below remove their causes: `platform/pc/lowmem.c` (serves accesses
below 0x10000 from a mirror), the `#ifdef PLATFORM_PC` NULL guards, the crash window (`host.c`, `build/crash.txt`), the hang watchdog,
`DrawOTag` link / length checks.

Measured size of the problem (2026-11-20): 1424 `GVAR` declarations, ~600 `(u32)` <-> pointer casts, ~1900 literals `0x80xxxxxx` in `src/reimpl`.

## Target

- Game data are ordinary C objects in host memory; pointers are real host pointers. No fixed addresses, no `VirtualAlloc(0x80010000)`.
- The PS1 build is unchanged: the same C files, `GVAR` still expands to an `extern` that the linker script places at the PS1 address
  (`PLATFORM_PC` selects the hosted definition instead).
- Game files stay the user's own (never in the repository): the starting values of the data are read from the user's EXE / overlays at start-up.
- Later: 64 bit build (needs the pointer-in-`u32` fields gone). Not a goal of the first steps: the 32 bit mingw build keeps the struct layouts of the PS1.

## Steps

1. **Data layer.** Replace `syms.ld` + the mapped RAM by one C object per module data region (a generated struct with the original field order
   and explicit padding, so tables that the symbol files split into several names stay contiguous and arrays indexed past their estimated
   size keep working). `GVAR(T, Name)` hosted = a macro for the field. Start-up copies the starting bytes from the user's EXE / overlay image
   into the struct. Address words inside the data (strings, tables, function pointers) are translated to real pointers while copying
   (`gen_reloc.py` tables, but applied to the new objects; function words resolved from the registries of ALL modules, not "own + EXE").
   First sub-step: an inventory of `syms.ld` (types, sizes, overlaps, symbols that are only a view into another) to design the structs.
2. **Heap and overlays.** The game heap arena, the overlay load areas and the loading buffers become host buffers (`LoadEntryToBuffer(.., 0x80017000)`
   and friends take an arena offset or a host pointer). Replace every `0x80xxxxxx` literal in `src/reimpl` by a named symbol or an offset.
3. **Pointers.** Mark the pointer-in-`u32` fields with a type (`Ptr32` style) that is a plain `u32` on the PS1 and a real pointer / handle on the host;
   removes the `(u32)` <-> pointer casts step by step and makes the 64 bit build possible.
4. **Automatic checks** (so the next bug of this class is found by a tool, not by a crash): `sizeof` of every struct vs. the offsets the asm uses;
   a scanner for output buffers that are smaller than the callee writes (`MoveOut`-like); function-pointer tables generated from the symbol files;
   ASan / UBSan build of the hosted port; the 8 s hang watchdog stays.
5. **Then the missing systems:** sound (the SPU emulation `platform/pc/spu.c` is written, music via CDDA / XA is not), CD audio and XA, movies (MDEC + STR),
   memory card as a file, gamepad and window scaling (see the next steps in docs/claude/status_pc.md).

## Rules while doing it

- Every step must leave `make check` (all 7 modules byte-identical) and the difftest results unchanged: the PS1 build is the reference.
- No new host-only guards for PS1 accidents (NULL reads, short buffers): fix the cause in the C (or the data layer) instead.
- Commit only on request; suggest a title after each batch.

## State

- [x] Decision recorded (this file), 2026-11-20.
- [x] Done before the decision and kept: software GPU / GTE, CD file layer, SDL pad / timing, SPU mixer (`platform/pc/spu.c`), crash window + watchdog + `run.bat`.
- [ ] Step 1 (data layer), starting with the `syms.ld` inventory.
