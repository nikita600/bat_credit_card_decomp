# Porting plan (asm -> C)

Goal: a working reimplementation in C. Behaviour must match the original; bytes do not.
The plan is deliberately cut into small parts ("batches"): we never take a large file at once.

## Where we are

`python tools/port_status.py` prints the live numbers. At the start of the porting work
(game code only, the PsyQ SDK is linked from its own objects and is not ported):

| Module | Functions | Bytes | Notes |
|---|---:|---:|---|
| main (EXE) | 765 | 168 KB | 25 functions over 1 KB (34 KB); 571 functions up to 256 bytes |
| ovl1 (frontend/menus) | 90 | 33 KB | |
| ovl2 (gameplay) | ~940 | ~265 KB | 117 player, 109 enemies, 58 vehicle, the rest unattributed |
| ovl4 (Galaxian clone) | 14 | 5 KB | self-contained |
| ovl5 / ovl6 | 73 / 36 | 21 KB / 6 KB | self-contained |

Whole code base: 1918 functions, ~494 KB. 38 functions are 8-byte stubs (`jr ra; nop`), 91 contain a
`switch` (jump table), 10 use the GTE.

## Decisions

* **Order: the EXE first, overlays after.** The EXE holds the shared engine (memory, assets, files, models,
  map, input); once it is understood the overlays (game modes that sit on top of it) are much easier to read.
  The small overlays (phase 3) can move earlier only if a visible milestone is wanted, and only after T2.
* **A port to another platform may be needed later.** This changes how the C is written, see
  "Keeping the code portable" below. It is a standing requirement from the first batch, not a late cleanup.

## What a batch is

* up to **8 functions or ~1.5 KB of asm**, whichever comes first, taken from the **same original file / the same
  address neighbourhood** (so they share types and data);
* a function larger than ~1 KB is a batch of its own;
* trivial 8-byte stubs are done together, all in one batch, once.

Order inside a batch: callees first, so that the types of what a function calls are already known.
`python tools/port_status.py --next 8 [--module main] [--file core_map]` suggests the next functions
(fewest not yet understood callees first, then small ones).

### Steps of one batch

1. Pick the batch (`port_status.py --next`), read the asm, write the C (first draft by hand; m2c can be
   added later). Original address in a `// 0xADDR` comment line right above the function.
2. Give names: functions and data in `config/symbols/symbol_addrs.txt` once the purpose is clear, types in `include/`.
3. `make reimpl` — a function that does not fit into the original slot goes to the overflow area (the slot gets a jump);
   a small overshoot can still be tuned away with the per-file `cflags` comment.
4. `python3 tools/difftest.py -n 3000 <functions>` — zero mismatches, and the interesting paths
   (errors, wrap-around, empty input) must show up in the run. If the tester cannot reach a path, extend the
   tester (pointee generators, stub behaviour), do not skip it.
5. Things the emulator cannot judge (hardware registers, DMA, GTE, timing) are listed in the commit/notes as
   "needs a check in DuckStation".
6. `make check` still passes (asm build untouched), update `CLAUDE.md` status if a milestone is reached.
7. Commit with a short message (about 10 words).

A function is done when it has a name, an address comment, a prototype in `include/`, and passes step 4.

## Tooling that has to exist first (each is its own small commit, done when the first batch needs it)

| # | Gap | Needed by |
|---|---|---|
| T1 | `-fno-jump-tables` (a `switch` must not create new rodata for now) | 91 functions with switches |
| T2 | **done (2026-11-15)**: overlay support, see `tools/modules.py`; `make reimpl-ovlN`, `difftest.py -m ovlN`, `symeq.py -m ovlN` | everything in ovl1-ovl6 |
| T3 | own static data in C (tables, strings): for now only existing data symbols can be used | functions with local tables |
| T4 | stub modes in `difftest.py`: "fail N times then succeed", configurable return values, struct generators taken from headers | loops, retry logic, parsers |
| T5 | GTE access from C (inline asm macros) | the 10 GTE functions, last |
| T6 | optional: m2c for first drafts | big functions |

## Phases

**Phase 1. EXE foundation** (~60 KB)
1. All 8-byte stubs of the EXE (19).
2. The files known from their assert strings, one file per batch: `core_fileio`, `core_fileiocd`,
   `core_ifffile`, `core_mcdfile`, `core_overlay`, `core_menus`, `core_sfx`, `core_main`, `core_loadscr`,
   `core_movie`, `core_models` (10), `core_textures` (14), `core_screenfx`, `core_psx`, `core_RayCone`,
   `mocap_*`, and `core_map` (35 functions, split in 5-6 batches).
3. Leaf functions up to 128 bytes in the unattributed EXE code (192 functions, 9 KB): memory, strings,
   lists, math. Batches of 8, in address order.

**Phase 2. EXE mid level** (~100 KB): the remaining `text_<addr>` regions of the EXE, one region after
another in address order (the Ghidra order follows the original file order, so each region becomes one
`src/reimpl/<guess>.c`). Big functions (25 over 1 KB) are single-function batches inside their region.

**Phase 3. Small overlays**, each is a milestone: `ovl4` (Galaxian clone, 14 functions), `ovl6` (save/load,
36), `ovl5` (Bat Cave, 73). Needs T2.

**Phase 4. OVL1** (frontend, logos, plasma): 49 functions in `frontend` first, then the unattributed code.

**Phase 5. OVL2** (gameplay, ~265 KB): `cameras`, `batcomp`, `clues`, `gamep1` (14, 8 KB), then `vehicle` (58),
`enemies` (109), `player` (117), then the unattributed `text_<addr>` regions in address order.

**Phase 6. Stragglers**: GTE functions (T5), functions that do not fit their slot even with compiler tuning,
anything left that was parked with a note.

**Phase 7. Leave the slots**: when whole regions are ported, build the C code with its own layout
(no asm, no slot limit), link the SDK objects, run it in the emulator end to end. This is the first point
where "working reimplementation on PS1" is judged.

**Phase 8. Platform layer and port** (decided later, prepared from the start): replace the PsyQ SDK calls and
hardware access with a platform layer (`include/platform.h`) and build the game logic for a PC-class target.
The ported code must already be written so that this is a matter of implementing the layer, not rewriting
the game.

## Keeping the code portable (applies to every batch)

* **Platform boundary = SDK calls.** The game talks to the machine only through PsyQ functions (Gs*/Gpu*,
  Cd*, Spu*/Ss*, Pad*, Card*, VSync, DMA, events). Keep a list of the ones the ported code uses in
  `include/platform.h` (prototypes only, same names). Game code never touches hardware registers or
  scratchpad/GTE directly; where the original does, wrap it in a small named function.
* **No pointer-size assumptions in data.** Structures that are read from or written to disk, memory cards, or
  shared with the SDK keep exact-width fields (`u32`, not `void *`). Where the original stores a 32-bit
  address in a structure we keep `u32` (and convert in one helper) once the structure is understood; until
  then `include/` comments mark such fields. (`IList.slots` is one of them.)
* **Fixed-width types and explicit endianness** for anything parsed from game files; no struct overlays
  that depend on padding without a size check (`_Static_assert(sizeof(...))`).
* **No dependence on the memory map.** Hard-coded RAM addresses are allowed only as the `D_<addr>` names of
  the existing data for now; every such name is a future allocation in the port. Do not compute addresses
  from magic numbers in C.
* **Timing and frame logic stay separate from rendering**: keep the per-frame update functions free of GPU
  calls where the original allows it.
* **Fixed point is written the PsyQ way, not in hex.** 1.0 is `ONE` (4096, as in `libgte.h`), halves and
  fractions are `ONE / 2`, `ONE >> 2`, and so on; angles use `ANGLE_FULL` (360 degrees) and `ANGLE_QUARTER`
  (see `include/types.h`). Do not write `0x1000` for "1.0" or `0x400` for "90 degrees". The types stay plain
  integers (`s16`/`s32`, `SVECTOR`/`VECTOR`/`MATRIX` layouts), no wrapper structs and no `float` (the ABI and
  the GTE layout must not change). Hex stays for bit masks and offsets. If a constant is ambiguous (could be a
  scale or a plain number), keep the hex and add a comment. A port to another platform then only has to
  redefine these macros.
* **Undefined behaviour stays out**: signedness and shifts exactly as the asm does, with casts written
  explicitly (as in `Strings_Func`'s `s8` argument), so the C means the same on any compiler.

## Platform abstraction layer (idea, 2026-11-16; target: PC first, Sega Saturn later)

Decision (user, 2026-11-18): all ports (PC, later Saturn) are developed in this repository as backends under
`platform/`; no forks and no separate port repositories (the game logic must exist once).

Goal: a later port to PC (or Saturn) replaces only a thin platform layer; the game logic in `src/reimpl` stays.
Defines alone are not enough: types and constants can be macros, but rendering, GTE and memory need a real
interface. This is a plan, not started. It must not break `make check` or difftest on the PS1 backend.

Findings (2026-11-16): SDK calls (GTE/GPU/CD/SPU/MDEC/pad/card) appear in 19 of 71 C files; GTE inline asm or
global register variables in 6 (text_a1, text_a2, func_8002A160, render code); PS1 types (POLY_*, SVECTOR,
MATRIX, DISPENV, DRAWENV, CdlFILE) ~40 uses. `include/platform.h`, required by the portability rules above,
does not exist yet.

Layout:
* `include/platform.h`: the one interface (`Gfx_*`, `Gte_*`, `Cd_*`, `Snd_*`, `Pad_*`, `Mem_*`).
* `platform/ps1/`: thin wrapper over PsyQ; must build to the same bytes as now.
* `platform/pc/`: own implementations (SDL2 + a GPU API of choice).
* Backend chosen by `PLATFORM_PS1` / `PLATFORM_PC` only when selecting files to build, never inside game logic.

Hard parts (not solvable by defines):
1. **Rendering**: the game builds GPU packets (POLY_*) in an ordering table. Keep the OT, add a `Prim_*` layer;
   PS1 writes real packets, PC collects vertices and walks the OT at frame end.
2. **GTE**: now `.word` inline asm. Needs named `Gte_*` functions in C (fixed-point-exact, SIMD later); keep
   MATRIX/SVECTOR layouts. These blocks are UNVERIFIED by difftest today.
3. **Addresses and pointers**: absolute `D_<addr>` data and 32-bit pointers stored as `u32` (e.g. `IList.slots`)
   break on a 64-bit host. Needs helpers (`PTR(x)` / `ADDR(p)`) and, later, real variables instead of `D_<addr>`.
4. **Saturn** is a separate project (2 SH-2, VDP1/VDP2 quads, no GTE, less RAM, SCSP, asset conversion): do it
   only after `platform.h` is stable on PC.

Order of work:
1. Generate `platform.h` from the SDK calls/types actually used in `src/reimpl` (script in `tools/`).
2. Move direct GTE inline asm out of game code into named `Gte_*` functions.
3. Wrap `u32` addresses in helpers.
4. Replace `D_<addr>` by real variables where the code is understood.
5. Empty PC backend that links with stubs; fill it subsystem by subsystem.
Step 1 done (2026-11-18): `python tools/platform_inventory.py [--header]` writes `docs/reports/platform_inventory.md`
(SDK calls by subsystem with files and prototypes, prototype conflicts, inline asm, hardware addresses) and
`include/platform.h` (prototypes only, nothing includes it yet). Result: 147 distinct SDK functions in 51 of 70
C files (Gfx 31, Gte 34, Snd 20, Sys 23, Cd 20, Libc 10, Mdec 7, Card 2); 9 functions are declared differently in
different headers (must be unified before the switch to platform.h); inline asm in 11 files, the global register
variables only in text_a1.c, scratchpad address 0x1F8003F8 in 3 files and 0x1F800000 in render_sub.h.

Step 1b done (2026-11-19): all SDK / libc prototypes live in `include/platform.h` only (181 duplicates removed from the headers and C files, the file is hand-edited now, `platform_inventory.py --header` writes nothing); it is included at the end of `game.h`.
Step 2 done (2026-11-19): every GTE access goes through the macros of `include/gte.h` (`GTE_LWC2/SWC2/MTC2/MFC2/CTC2`, `GTE_SET_ROT`, `GTE_RTPS/RTPT/NCLIP/DPCS/DPCT/MVMVA/GPF/GPF_PAD/GPL`); the four files render.c, prims.c, mocap.c, skin.c no longer define their own. PS1 branch = the old inline asm (all 7 modules byte-identical), `PLATFORM_PC` branch = prototypes of a software GTE `Gte_*` (platform/pc/src/graphics/gte.c, not written). Still PS1-only in game code: the render state in global register variables (`R_cmd` .. `R_prim`, render.c), the scratchpad addresses 0x1F800000 (render_sub.h `SUB_GRID`) and 0x1F8003F8 (`SetSp`, 3 files), `break` traps in game.h / slots.c.

Step 2b done (2026-11-19): the remaining machine features sit behind `include/platform_hw.h` (included from platform.h): `PLAT_GLOBAL_REG` (render core state in s0..s7), `PLAT_SCRATCH` / `PLAT_STACK_ENTER` / `PLAT_STACK_LEAVE` (scratchpad and the stack switch), `PLAT_TRAP` / `PLAT_TRAP_V0_ZERO` (BREAK 1, 7); `FAR_DATA` is empty under `PLATFORM_PC`. No inline asm, register binding or hardware address is left in game code outside gte.h and platform_hw.h; PS1 output byte-identical. The PC branches of these headers are NOT compiled or tested yet. Left for the port (not done): ~540 `(u32)` casts of pointers and u32 pointer fields in structs (need `PTR()/ADDR()` helpers and exact-width file layouts), the absolute data symbols (`config/symbols/symbol_addrs*.txt` / `extern` at fixed addresses -> real definitions), fixed load addresses (LoadEntryToBuffer 0x80017000 / 0x8001E000 and the overlay bases), the `slot->callback` image-range check in slots.c, and the backends themselves (GPU / SPU / CD / MDEC / pad / card, software GTE).

Step 3a done (2026-11-19, real definitions of game data): `tools/data_inventory.py` (docs/reports/data_inventory.md) counts 803 game variables reached by a fixed address: 686 in the initialised image (strings / tables / constants, starting value from the game: never committed, a PC build loads it from the user's own EXE), 117 bss (state, zeros); 217 may hold addresses and need relocation. Every file-scope `extern` variable is now declared with `GVAR(type, name[, [dims]])` / `GVAR_FAR` (types.h): an `extern` in every normal build (PS1 output byte-identical), a real definition in a file that defines `GVAR_DEFINE` first (planned `src/data/defs.c`, one per module because overlay headers give the same name different types, e.g. TextStrings). Not converted: function-pointer variables and `GameStateU __asm__(...)`. Next: sizes for `[]` arrays (460 estimated from the next symbol), `src/data/defs.c`, the loader of starting values from the EXE, relocation of address words.

Step 3b pilot done (2026-11-19, ovl6): `GVAR_DEFINE` mode dropped again (a header cannot know who OWNS a variable: ovl6.h also declares EXE-owned data such as TextStrings); `tools/gen_defs.py <module>` writes `src/data/defs_<module>.c` with `type name[dims];` for the variables whose symbol is in that module's symbol file, after including the declaring headers (a type mismatch is a compile error). Array lengths for `[]` come from `src/data/sizes.txt` (elements, reviewed; only lengths). ovl6: 15 definitions, compiles with `gcc -m32 -fno-builtin -DPLATFORM_PC -Iinclude` and the sizes equal the PS1 ones; with a 64-bit gcc `game.h` already fails its own `sizeof(MocapObj) == 0x11CC` check (pointers in structs) and platform.h libc prototypes clash with the builtins: that is the pointer-width step. The generated files are not in the PS1 build. Next: the same for the other modules (sizes.txt grows; main data is declared in .c files too), then the loader of starting values.

Step 3b done for every module (2026-11-19): `python tools/gen_defs.py <ovl1..ovl6|main>` writes `src/data/defs_<module>.c` (only declarations from the module's own and the shared files are used, because overlay headers give one name different types). All six files compile with `gcc -m32 -fno-builtin -DPLATFORM_PC -Iinclude` and no symbol is defined twice across them. Sizes of `[]` arrays: reviewed ones in `src/data/sizes.txt`, exact string lengths from the image, otherwise ESTIMATED from the next symbol (`GAP_ELEMS`, marked in the file, review them). Open: variables listed as `NOT DEFINED` (their type or a size macro is defined in a .c file: move it to a header), 6 `MISSING SIZE` (OverlayLoadArea, ActorTable, MapContexts, EffectModeBits, PlasmaMap, MapCellFlagsWords), then the loader of starting values and the address relocation.

Step 3b follow-up (2026-11-19): the types that were defined inside single .c files moved to headers (`include/data_types.h`: console hook types, CON_LINES, SubdivFn, FontWin, VoiceSlot, SlotPool; `include/ovl4.h`: the Nostalgia game types), all 7 PS1 modules stay byte-identical. A regex bug had hidden every GVAR after the first on a line: the real count is 1203 game variables (1039 initialised, 164 bss, 311 may hold addresses; `tools/data_inventory.py`), 1191 of them have a definition in `src/data/defs_*.c` now (compile with `gcc -m32`, no symbol twice). Open: 4 `NOT DEFINED` (RememberedBatcompId, NostalgiaHighScore, SetPlayerH56Plus100, PlayerJumpStart: the name is a function or another type in the module's own headers), 7 `MISSING SIZE`, 408 ESTIMATED sizes to review; then the loader of starting values and the relocation of address words.

Step 3c done as a pilot (2026-11-19, starting values): `python tools/gen_init.py <module>` writes `src/data/init_<module>.inc` (included at the end of `defs_<module>.c`): per initialised variable `{ &var, offset in the user's file, sizeof(var), name }` (layout only, no game content); bss variables need no entry. `DataInit_Apply` (the former data_init.c, no libc) copies the values out of a buffer holding the user's own EXE / OVERLAYn.OVL, `DataInit_Load` (data_init_file.c) reads the file first. Pointer-typed variables are left out (listed in a comment): 2 / 2 / 4 / 32 / 25 for ovl4 / ovl6 / ovl1 / ovl2 / main (ovl5: 2), they need the relocation step; u32 variables are copied as they are. Checked on the real OVERLAY6.OVL with `tools/test_data_init.sh` (gcc -m32, freestanding): 12 of 12 variables loaded, the strings read back whole and `CurrentCardIndex` is -1 as documented. Table sizes: ovl4 3, ovl5 45, ovl6 12, ovl1 151, ovl2 430, main 323 entries. Only ovl6 was run; the other tables are compiled, not run. Next: relocation of the address-holding variables (this is where the u32-pointer step starts), the 4 NOT DEFINED names, 7 MISSING SIZE and the ESTIMATED sizes.

Step 4a done (2026-11-19, relocation of address words, data only): measured with `tools/analysis/reloc_scan.py` (build/reloc/report.txt): ~950 address-like words in the initialised data, resolvable to a game variable or into the module image; ~280 point to functions. `tools/codegen/gen_reloc.py <module>` writes `src/data/reloc_<module>.inc` (the words to patch + the registry `AddrReg` of the module's objects), `Reloc_Apply` (include/reloc.h, platform/pc/src/runtime/reloc.c, no libc) replaces each word: into a variable that has a host definition -> that object, into the rest of the module's image (strings and tables without a symbol) -> the same offset in a host copy of the image. Pointer-typed variables are now copied raw on 32-bit hosts (`__SIZEOF_POINTER__ == 4`) and then relocated. Pilot on the real OVERLAY6.OVL (`tools/test_data_init.sh`): 14 of 14 variables loaded, 19 of 19 words relocated, `SaveMessageTexts[0]` reads back through its host pointer. Words listed: ovl4 3, ovl5 9, ovl6 19, ovl1 118, ovl2 388, main 116 (not run on real files yet except ovl6). Open: 192 (ovl2) + 87 (main) words that point to functions (need a function registry addr -> host function), 14 words in main with no known target (the overlay load area addresses of `OverlayAddressTable`), a loader that keeps the module images alive and builds the `RelocSpace` list for every module. `tools/gen_data.sh` regenerates all of src/data in order (defs, sizes, init, reloc).

Step 4b done (2026-11-19, function addresses in data): `tools/codegen/gen_reloc.py` also lists the words that point to the start of a function (`<Module>RelocFunc`), `tools/codegen/gen_funcs.py` writes `src/data/funcs_<module>.c` (registry PS1 address -> host function for the functions that data points at; no game header is included, every function is declared `void Name(void)` only to take its address), `Reloc_ApplyFuncs` patches the words. Const objects (`const char X[5]`) would land in read-only memory and crash the loader: the generated definitions carry `GAME_RW` (section `.data.gamevar`, writable). Checked on the real SLUS_003.93 with `tools/test_reloc_main.sh` (gcc -m32, freestanding, the registry functions replaced by empty stubs): 348 of 348 variables loaded, 116 data words relocated, 87 of 87 function words now hold a registry function. Not run on real files: the ovl1 / ovl2 / ovl4 / ovl5 tables (ovl2 has 192 function words); funcs_*.c need the real functions at link time (an unresolved symbol there is a function the PC backend still has to provide). Open: 14 words in main that point into the overlay load area, a loader that keeps the module images and builds the RelocSpace / FuncSpace lists for every module, then the PC build itself. `tools/gen_data.sh` regenerates everything under src/data.

Steps 1-3 are safe for the matching build (the PS1 backend gives the same bytes; difftest confirms).

## Rules that keep it safe

* One batch = one commit; `make check` (byte-identical asm) must keep passing at every commit.
* No game data in the repository (see `CLAUDE.md`): tests use random inputs, not extracted assets.
* Do not guess meaning: unclear data stays `D_<addr>`, unclear functions stay `func_<addr>`; rename only
  when the behaviour is understood.
* Do not skip a failing difftest case by weakening the tester without understanding the cause: the
  mismatch is either a bug in the C or a missing model of the environment (gp, stub arity, struct layout).
