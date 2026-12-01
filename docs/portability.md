# One game code base, several targets

Decision (2026-12-01): the PS1 build from C comes back, the PC port keeps working, and other consoles (Sega Saturn, Nintendo 64) stay possible.
This replaces the part of `pc_port/native_plan.md` that dropped the PS1 build.

## Two kinds of build

| | Reference build (PS1) | Ports (PC today; Saturn, N64 later) |
|---|---|---|
| Purpose | prove that the C behaves like the original | run the game on the target |
| Game data | the original image, used in place | imported from the user's disc into native objects |
| Structure layout | original offsets (`BAT_ORIGINAL_LAYOUT`) | whatever is natural for the target |
| Check | difftest against the original code | frame replay comparison |

The reference build is a patch of the original program (`tools/reimpl_build.py`), not a port. Its constraints stop at `BAT_ORIGINAL_LAYOUT`.

## Layers

1. **Game** (`src/reimpl`): behaviour only. No target names, no hardware.
2. **Platform interface**: drawing, geometry math, sound, input, files, time. Today this is the PsyQ API (`include/platform.h`).
3. **Back ends** (`platform/<target>/`): one per target. The PS1 back end is the SDK itself.
4. **Data import**: one importer per target family. It owns byte order, alignment and layout of the imported data.

## Rules for game code

* A difference between targets goes into a header or a back end. Game code does not test `PLATFORM_*`.
* Ask for a property (`BAT_ORIGINAL_LAYOUT`), not for a platform. `PLATFORM_PS1` selects the PS1 toolchain and hardware only.
* A structure that must differ in the reference build gets `#ifdef BAT_ORIGINAL_LAYOUT` in its header and an `ORIG_OFFSET` / `ORIG_SIZE`
  assertion, so it cannot drift silently.
* A new game variable has an address in `config/symbols/` (reference build). Variables outside the gp window use `GVAR_FAR`.
* New code does not add its own `.data` / `.bss`, and does not assume byte order, pointer width or unaligned access.
* After a change in `include/` or `src/reimpl/`, both builds are run: `make reimpl-files` and the PC build.

## What Saturn and N64 still need

Both are 32-bit and **big-endian**; the original data is little-endian.

| Gap | Where it shows | Needed |
|---|---|---|
| `#ifndef PLATFORM_PC` means "PS1" | `types.h`, `gte.h`, `platform_hw.h`, `platform.h`, `game.h` | change to `PLATFORM_PS1`, so a third target does not get COP2 asm |
| Byte order | importers, file records read in place, byte views of wider words | importers swap; audit of the byte views |
| Unaligned and mixed-width access | casts of `u8 *` to wider types | audit; both CPUs fault on unaligned loads |
| Ordering tables and GPU packets | game code builds PS1 packets | the draw list interface (step N5 of the native plan) |
| GTE | geometry macros | a back end per target; PC already has a C one |
| Memory | arena and overlay areas sized for the PC and PS1 | per-target budget (Saturn has 2 MB of work RAM in two banks, N64 has 4 MB) |
| Sound, movies, saves | PsyQ shaped calls | back ends |

Suggested order: finish the reference build, then rename the platform tests, then the renderer interface, and only then start a second console.
A big-endian PC test build (for example under an emulator of a big-endian CPU) would find most byte order faults before any console work.
