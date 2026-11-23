# PC port plan: a real hosted port, no PS1 memory emulation

> **2026-11-20, later: superseded in direction by `docs/pc_port/native_plan.md`** (native code base: PS1 byte compatibility is no longer a constraint; steps 1-3 below are done and are the working base).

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

Mitigations that exist now and stay only as a safety net until the steps below remove their causes: `platform/pc/src/runtime/lowmem.c` (serves accesses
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
5. **Then the missing systems:** sound (the SPU emulation `platform/pc/src/media/spu.c` is written, music via CDDA / XA is not), CD audio and XA, movies (MDEC + STR),
   memory card as a file, gamepad and window scaling (see the next steps in docs/claude/status_pc.md).

## Rules while doing it

- Every step must leave `make check` (all 7 modules byte-identical) and the difftest results unchanged: the PS1 build is the reference.
- No new host-only guards for PS1 accidents (NULL reads, short buffers): fix the cause in the C (or the data layer) instead.
- Commit only on request; suggest a title after each batch.

## State

- [x] Decision recorded (this file), 2026-11-20.
- [x] Done before the decision and kept: software GPU / GTE, CD file layer, SDL pad / timing, SPU mixer (`platform/pc/src/media/spu.c`), crash window + watchdog + `run.bat`.
- [x] Step 1a, inventory (2026-11-20): `tools/data_inventory.py` (1203 variables, no declared overlaps) and `tools/analysis/data_regions.py` (`docs/reports/data_regions.md`:
  main data is 4 islands + bss above 0x8006A800 + ~160 variables inside code areas, so the object is one struct per module over [first, last] variable).
- [x] Step 1b, typed layout (2026-11-20): `tools/codegen/gen_layout.py` writes `src/data/layout_<mod>.c` (one struct `DataLayout_<mod>`, explicit `pad_<addr>`, `_Static_assert`
  of offset and size of every field; sizes come from the compiler: the tool compiles a probe file with `sizeof` of every type) and `layout_<mod>.ld`
  (`_Name = _Data<mod> + off;`). Types of variables whose header cannot be included together with the others (main: 68 variables declared in ovl*.h or in a .c file)
  are `u8` blobs of the right size. Variables that the symbol file puts inside a bigger table (declared length longer than the distance to the next symbol:
  MapCells, PadPorts, ScreenTable, ActorKindTable ... 11 cases) become linker aliases into the table, reported by the tool.
  Deviation from the text of step 1: GVAR stays an `extern` (the field is reached through a linker symbol relative to the object, not through a macro:
  the struct needs the types of the headers that contain GVAR, and a macro would clash with locals / fields of the same name).
  Trap: `gcc` from MSYS2 needs `C:\msys64\mingw32in` in PATH even for a syntax check, otherwise it exits 1 WITHOUT any message (looks like success when the output is grepped).
- [x] Step 1c (2026-11-20): `platform/pc/src/runtime/data_layer.c` copies the user's image into `Data<mod>` (EXE at start-up, overlays after the game's loader has read them into the RAM window),
  `Reloc_Data` turns the PS1 address words into host pointers (`<Mod>RelocData` tables from `gen_reloc.py`), `Reloc_Funcs` patches function words inside the objects.
  `platform/pc/Makefile` links `layout_*.ld`; the EXE is no longer copied into the mapped RAM. Result: front end renders as before, the level start behaves like before
  (same pause-menu hang with `BATMAN_PRESS`). The main object starts at 0x80020000: below it (0x80010000..) is the overlay load area, still a RAM window
  (`OverlayLoadArea`, `MapCellFlagsWords`, `View3dSpinX/Y` are absolute symbols there). `EXE=build/pc/x.exe` builds to another file while the game runs.
- [x] Step 2 (2026-11-20): no mapped PS1 RAM any more. `platform/pc/src/runtime/ram.c`: `OverlayLoadArea` is a host array (map cells; OVERLAY4/5/6 and the device ops load into it at +0xE000 / +0x7000:
  `OVERLAY_AREA_4/6` in game.h replace the literals 0x8001E000 / 0x80017000), the rest of the RAM (overlay areas, heap) is one arena (VirtualAlloc anywhere whose low 24 bits are 0xC00000..:
  ordering table tags have 24 bits, `Plat_ResolveTag` turns them into pointers; this is a property of the PS1 packet format, not an address assumption). The words of `OverlayAddressTable`
  become arena pointers at start-up; the heap top is `HEAP_TOP_ADDRESS` (game.h: the PS1 expression, `Plat_HeapTop()` on the host). Views of the load area (`MapCellFlagsWords`, `View3dSpinX/Y`) are
  linker aliases into `OverlayLoadArea` / `Dataovl5`. `Data_TranslateWords` also scans all data regions for PS1 address words (tables without a symbol, found by a crash in the pad script table of ovl1),
  after the function words, with main's space clipped at 0x8008CC90 (main's object overlaps the overlay areas). PS1 build: `make reimpl`, `reimpl-ovl1`, `reimpl-ovl5` build; difftest of
  `SizeOverlayAreas` (proved) and `StartMinigame` OK. Hosted result = Step 1c (front end renders; the old pause-menu hang with `BATMAN_PRESS` is unchanged).
  Left from the old approach: `platform/pc/src/runtime/lowmem.c` (needs `--large-address-aware`), `VirtualAlloc` of the arena only.
- [x] Cleanup (2026-11-20): removed `syms.ld`, `gen_syms.py`, `gen_defs.py`, `gen_init.py`, `defs_*.c`, `init_*.inc`, `reloc_*.inc`, `sizes.txt`, `aliases.txt`, `data_init*`, the two freestanding host tests.
  `tools/gen_data.sh` is now: inventory -> `gen_layout.py` (also writes `build/reloc/objects_<mod>.tsv`, the size source of `gen_reloc.py`) -> `gen_reloc.py` -> `gen_funcs.py` -> `gen_ovltab.py`.
- Note (2026-11-20): the "pause-menu hang" seen with `BATMAN_PRESS` is NOT a bug: the level start shows tutorial hints that wait for several presses of X (no frame is drawn meanwhile). The watchdog (`host.c`) now also counts VSync waits (`HostVSyncs`), so a game that waits in VSync is alive. Repro that reaches gameplay: `start@100-105` + `cross@N-N+4` every 40 pad updates from 300 (`BATMAN_DUMP=900`): Batman at the Batmobile with HUD renders on the new data layer.
- [x] Step 3a (2026-11-20): every pointer <-> 32 bit integer cast is explicit about the pointer width: `tools/ptr_audit.py` (mingw64, `-Wpointer-to-int-cast`) found 779 distinct casts in 68 files,
  `tools/fix_ptr_casts2.py` rewrote them from the compiler's positions: `(u32)p` -> `(u32)(uptr)p`, `(T *)x` -> `(T *)(uptr)(u32)x` (`uptr` = `__UINTPTR_TYPE__`, include/types.h). Audit now: 0 warnings.
  PS1 build unchanged: all 7 modules rebuilt, `build/*_reimpl.{bin,ovf,ovf.json}` md5-identical to the build from the unchanged sources; the hosted 32 bit build runs as before.
  Premise for a 64 bit host: all game memory (data objects, arena, load area) lies below 4 GB (image base below 4 GB, `VirtualAlloc` with a low hint), so `(u32)(uptr)p` loses nothing.
- [x] Step 3b (2026-11-20): pointers stored in game data are `P32(T)` (include/types.h). On the PS1 and the 32 bit host `P32(T)` is a plain macro `T *` (generated include/p32_types.h; a typedef changed how GCC folds
  address arithmetic in 7 functions, so it must be a macro) and `P32_GET(x)` / `P32_SET(x, p)` / `P32_POSTINC` ... expand to the plain expression: all 7 PS1 modules stay byte-identical (md5 of build/*_reimpl.*).
  With `-DPTR32_HANDLES` (64 bit host) `P32(T)` is a 4 byte struct handle (`u32 h` + a zero-length `T *tp[0]` that carries the type, packed + aligned(4), so structs keep the PS1 offsets and sizes), and every use without
  `P32_GET` / `P32_SET` is a compile error. Converted by `tools/p32_convert.py` from compiler positions and error messages: 101 member names + 8 more, 46 pointer GVARs, 52 function pointer typedefs (`P32F(T)`, functions are
  handles too), ~1830 `P32_GET` sites. Result: every `src/reimpl` file compiles clean with mingw64 + `-DPTR32_HANDLES`, and all six `layout_*.c` pass their offset / size asserts on 64 bit (`python tools/p32_convert.py --check`).
  Handle value = the address as a 32 bit number (`platform/pc/src/runtime/ptr32.c`): game memory must lie below 4 GB on a 64 bit host, which makes handles and the remaining raw `(u32)(uptr)p` values the same numbers.
  `P32_SET_U32(x, raw)` stores a raw address word (used where the original wrote `*(u32 *)&x->p = ...`). New pointer members in game data must be written as `P32(T)` (a raw `T *` shows up as a layout assert on 64 bit).
  Regenerate / extend: `python tools/p32_convert.py member|vars|fns NAME...`, then `defines` (rewrites p32_types.h and the handle typedefs) and `fix` (removes wraps the compiler rejects).
- [x] Step 3c (2026-11-23): the Windows x64 hosted build is available with `BATMAN_ARCH=x64` and x64 SDL2. See [PC build instructions](README.md).
  Generated relocation tables identify words by their original PS1 addresses. The runtime writes checked four-byte host addresses into game data and overlay entry tables.
  The executable loads at `0x400000`, and the arena is reserved below 4 GB with its 24-bit ordering table range clear of the executable image.
  The low-memory mirror and crash report use the host register width. The x64 movie decoder uses x87 to match the x86 decoder's rounding.
  Verified with clean x86 and x64 builds, identical frame hashes for 3,000 frames through the front end and level start with movies omitted,
  identical hashes for a 2,200-frame run with movies, and low-memory mirror reads and writes on both builds.
- [ ] Step 4 (automatic checks), step 5 (systems): not started.
