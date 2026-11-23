# Native code base: no PS1 memory image, no PS1 byte compatibility

Decision (user, 2026-11-20): the goal is a portable, relocatable C code base. The PS1 build (`make reimpl*`, byte-identical output, difftest) is
NOT a constraint any more. It was the way to PROVE that each function is a correct decompilation; it is also what forced the PS1 memory
image (`DataLayout_*`, offsets = PS1 addresses, `P32` handles, `(u32)(uptr)` casts). From now on the same sources do not have to build for the PS1.

This supersedes the rule "every step keeps `make check` and difftest unchanged" of docs/pc_port/pc_port_plan.md (steps 1-3 of that plan are done and
stay as the working base: typed data objects, host arena, `P32`).

## What replaces the PS1 build as the reference

A deterministic replay of the last build that still used the PS1 memory image (`build/ref/batman_ref.exe`, local, not in git):
`BATMAN_VIRTUALTIME=1` (time advances only through VSync), `BATMAN_PRESS` (scripted pad), `BATMAN_FRAMEHASH` (FNV-1a of every presented frame).
`python tools/replay_compare.py compare EXE build/ref/frames.txt` runs a build and reports the first frame that differs from the recorded 3000 frames
(2993 distinct hashes: gameplay, not a still picture). Every native step must keep it identical (or the difference must be explained and the
reference re-recorded). The reference run is deterministic (two runs of the same exe: 0 different frames in 1500). Longer / more scenes: extend the press script.
Later: ASan / UBSan builds, per-function checks from the frozen difftest setups where useful.

## Target architecture

1. **Game logic**: plain C, no addresses, no memory-map assumptions, no `P32` / `uptr` / raw offsets, real pointers, structs with natural layout.
2. **Platform interface** (`platform/`): neutral calls (draw lists / sprites / polygons, audio, input, files, time), not the PsyQ API. The PsyQ-shaped
   boundary (ordering tables with 24 bit links, VRAM packets, GTE register file) is replaced by a renderer interface.
3. **Data loaders**: the game's own data (strings, tables, constants: from the user's EXE / overlays, never in the repository) are imported into ordinary C
   objects with typed, native layouts.

## Measured starting point (2026-11-20)

Of the 1203 game variables: **602 are state** (165 bss + 437 that are all zero in the file) and become plain zero-initialised C globals;
**601 carry file data** (strings, handler / state tables, constants: about 76 KB in total, 42.7 KB main, 22.7 KB ovl2, 8.8 KB ovl1) and need a typed import.
Remaining PS1 shapes: ~317 `padXX` / `unkXX` fields, 16 `FLD*` raw offsets, 766 `(uptr)` casts, 2044 `P32_GET` sites, the arena / overlay load areas,
the overlay machinery, 24 bit ordering table links, blocking `VSync` loops.

## Steps (each ends with the replay comparison identical)

- [x] N0 Reference + replay harness (HEAD of 2026-11-20, `build/ref/batman_ref.exe` = the last build with the PS1 memory image, copied before N1) (this file, `tools/replay_compare.py`, `BATMAN_VIRTUALTIME` / `BATMAN_FRAMEHASH`).
- [~] N1 **State as plain C globals** (2026-11-20: 452 of 585 state variables, replay identical for 3000 frames). `tools/codegen/gen_layout.py` defines every state variable
      (zero in the game file, typed, no other variable inside, not const, not an alias) as an ordinary C global in `src/state/state_<module>.c`; it is no longer a field
      of the image (the field becomes padding), `StateObjs_<module>` maps PS1 addresses of address words to the globals, loading an overlay zeroes its state globals
      (`Data_ResetState`, as overwriting its data area did). Facts the symbol files hide live in `src/data/known_objects.txt`: `SIZE` (true length of an array declared
      without one), `ALIAS` (a name that is only a view into another object), `HOLD` (a block of several names that the code treats as one memory: it and the variables adjacent
      behind it stay together in the image). They were found with two tools: `powershell -File tools\guard_check.ps1` (guard flavour: every state object ends at an unreadable
      page, a touched page is logged with the source line; found 10 blocks and a latent overflow, `SlotLabels` was 1 byte and written 96) and a bisect of the replay
      (`gen_layout.py --limit=N`; found `BackdropPrimA`, reached as `BackdropPrimPair - 8`, an underrun the guard pages do not see).
      2026-11-23: moved 10 more backing objects (434 -> 444 in the current tree). `STATE` in `src/data/known_objects.txt` moves an entire zero-initialized object
      with its declared aliases. The generator verifies their original offsets and emits linker aliases relative to the new global. The first objects are
      `TextStrings`, `MenuCursors`, `GlobalByteTable`, and `VehicleKindRecords`, plus six standalone `P32` fields in main.
      The guard build can place the arena's 24-bit tags below the image when guard pages leave too little space above it. The x86 guard run matched
      the 3,000-frame replay with no guard-page accesses.
      Open: audit the remaining `HOLD` blocks and types visible only in one source file. Extend the guard and replay runs beyond the front end and the start of level 1.
- [~] N2 **Typed import of the 601 data variables** (one table per module generated from the symbol files and types, filled from the user's files per variable,
      address words resolved by name). Then the image copy (`Data_LoadImage`, `Data_TranslateWords`, `DataLayout_*`) goes away.
      2026-11-23: OVERLAY4 and OVERLAY6 use generated importers for 17 named data objects and the 22 strings their message tables reference.
      File bounds, string termination and reference words are checked before copying any data. The loader still patches the overlay entry tables used by game callers.
      The Windows x86/x64 replays matched the previous build for 3,000 frames without movies and 2,200 frames with movies. Both modules were also loaded and
      reloaded through `LoadEntryToBuffer` in a separate check. Main, OVERLAY1, OVERLAY2 and OVERLAY5 remain on the image layout.
- [ ] N3 **Real pointers**: replace `P32` / `uptr` / `(u32)` pointer casts by real pointers (structs get native layout; padding fields and raw offsets become named fields
      or disappear), module by module, the tools of step 3 (`p32_convert.py`, `ptr_audit.py`) run in reverse and tell what is left. 64 bit works as a consequence.
- [ ] N4 **Memory**: game heap / slot pools use ordinary allocation where the game does not depend on the 2 MB limit; no arena, no overlay load areas, no overlay loading
      (everything is linked; "load OVERLAY n" becomes a no-op or a data import).
- [ ] N5 **Renderer interface** instead of ordering tables and GPU packets: the game submits primitives to a draw list API; software and GL back ends; resolution / aspect free.
- [ ] N6 **Frame loop**: blocking `VSync` waits (hints, pause, loading) become state steps of one frame loop; time from the platform.
- [ ] N7 **Systems**: sound (SPU emulation replaced by a mixer API + CD audio / XA), movies, save files, gamepad, window.
- [ ] N8 **Checks**: ASan / UBSan builds, struct size / layout tests are gone with the layouts, golden replays for more scenes.

## Rules while doing it

- No PS1 accommodations in new code (no offsets, no 24 bit tags, no `P32`); old ones are removed as their module is converted.
- The user's game files stay outside the repository; the importer reads them at start-up.
- Commit only on request; suggest a title after each batch.
