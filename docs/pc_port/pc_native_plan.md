# Plan: native PC port (no PS1 hardware emulation layer)

Goal: replace the hosted port's emulation of PS1 hardware (software GPU / GTE / SPU, game variables at PS1
addresses, PS1 packets and ordering tables) by a real PC port: the game talks to a renderer, an audio engine,
a file system and an input layer, with no PS1 specifics hard-coded. Status of the current hosted build:
`docs/claude/status_pc.md`.

Measured starting point (2026-11-20): ~56k lines of C in `src/reimpl`, 81 files with literal PS1 addresses,
674 globals fixed at PS1 addresses (`src/data/syms.ld`), 15 files that build GPU primitives, 28 host-only
`#ifdef PLATFORM_PC` guards, emulation layer in `platform/pc` ~3.5k lines (GPU + GTE + SPU ~2.1k).

## Principles
- **Decision (user, 2026-11-20): the PS1 build stays.** C fixes go into the shared code and must work in both
  the PC port and the original PS1 game (the C is built over the original EXE / overlays as today, overflow
  area for functions that grow). So this is a two-backend design, not a fork: shared game code on top, a PS1
  backend (packets, OT, GTE, SPU, CD as now) and a PC backend (GPU renderer, audio engine, files) below.
- Game logic stays as it is (fixed point, deterministic). Float exists only inside the PC backend.
- The platform boundary moves up: not "GPU packet / GTE register / SPU voice register", but "draw mesh",
  "play sound", "load asset". The PS1 backend implements the same calls with the existing hardware code.
- The current hosted build is the reference while migrating; its emulation layer is deleted last.

## Rules for shared code (needed so PS1 keeps working)
- No float / double, no malloc, no 64-bit assumptions, no libc beyond what PsyQ has: shared code is still
  compiled by MIPS GCC for a CPU without FPU and 2 MB of RAM.
- Platform API arguments are PS1-compatible types (integers, fixed point, PS1 structs); the PC backend converts
  to float. No float in the API.
- Data layouts that the original asm / data still use (structs, tables, globals at original addresses) keep
  their PS1 layout in the PS1 build. Differences are hidden behind macros / typedefs (e.g. `PTR(T)` = `u32`
  on PS1, `T *` on PC; `GVAR` already does this for globals), never by changing the PS1 layout.
- Behaviour changes (bug fixes) are allowed (byte-identical output is not a goal), but every change must
  still fit its slot or the overflow area and be checked in a PS1 emulator (DuckStation), not only on PC.
- `make check` / `make reimpl*` stay green after every step; PC-only code lives under `platform/pc/` or
  `#ifdef PLATFORM_PC`.

## Stage 0. Decisions and safety net (S)
Decide before any work:
1. ~~Does the PS1 build stay?~~ **Decided: yes** (see Principles and Rules for shared code). Consequence: a
   PS1 playtest step (DuckStation) joins the checks, because the PC reference hashes cannot see PS1-only
   breakage.
2. Target: 64-bit Windows + Linux (removes 32-bit mingw and `VirtualAlloc` at fixed addresses).
3. Graphics API: SDL2 + OpenGL 3.3 (fewest dependencies), or SDL_GPU / bgfx.
4. Reference check: per-frame hash of game state (actor positions, counters, RNG) from recorded input scripts
   (`BATMAN_PRESS`), plus screenshots of the old software renderer for visual comparison.

## Stage 1. Renderer without PS1 packets (L, biggest win)
1. **Draw-list API:** `R_DrawTri`, `R_DrawQuad`, `R_DrawSprite`, `R_DrawLine`, `R_SetBlend`, `R_SetTexture`;
   integer / fixed-point vertices with depth (no float in the API). Game code calls it instead of `AddPrim`
   and hand-built `POLY_FT4` etc. Two backends: **PS1 backend** = the current code (build `POLY_*` packets,
   `AddPrim` into the OT, GTE), **PC backend** = float vertices into a GPU batch. The shared render core
   therefore keeps using GTE-shaped operations (`RotTransPers` etc. as API calls); the PC backend implements
   them with float math instead of the register file, the PS1 backend with the real GTE. Precision gain on PC
   (PGXP-like) comes from the PC backend keeping unrounded results next to the integer ones.
2. **Port the 15 primitive-building files** (prims, effects, screenfx, font, map, HUD ...) and the render core
   (`Core_Render`, the RenderPolys family, subdivision, mocap skinning). The core is the hardest part
   (hand-written, global register variables, GTE inline asm, unverified): rewrite by meaning, input = model +
   matrix + camera, output = draw list.
3. **GTE -> plain math:** `RotTransPers*`, `ApplyMatrix*`, `NCLIP` become matrix/vector code; projection is done
   by the renderer. Subdivision against affine texture warping can go.
4. **Textures:** VRAM layout (`vram.c`, cell map, `LoadImage` / `StoreImage` / `MoveImage`) replaced by a texture
   manager; texture pages + CLUT decoded to RGBA at load; UVs relative to the texture, not to 1024x512.
   Effects that read VRAM back (transitions, gradients, Batcomputer) move to render-to-texture.
5. **Order and depth:** drop the ordering table; 3D through a z-buffer; transparent and HUD layers sorted
   explicitly. Riskiest step: the game relies on OT order, so transparency and effects need tuning against
   screenshots.
6. **Resolution / aspect:** internal scale, widescreen, HUD scaling, filtering, optional frame interpolation.

Result: on PC `gpu.c`, `gte.c`, `DrawSync` / `DrawOTag` / `ClearOTagR` are no longer needed; on PS1 the
same calls still end up in the packet / OT code behind the API. Features that exist only on PC (widescreen,
z-buffer, high resolution) live in the PC backend; a PS1-visible bug fix in the shared code reaches both.

## Stage 2. Audio, video, input (M), parallel to stage 1
- **SPU -> audio engine:** decode VAG/ADPCM to PCM at bank load; a voice = sample + volume + pitch + ADSR;
  reverb on the host. The game's music sequencer (`music_sm`, `channels`) stays; only the voice layer changes.
  `spu.c` (706 lines) goes away.
- **CD audio / XA:** decode from files / stream.
- **Movies:** own MDEC/STR decoder or pre-converted video; frames go to a texture (currently skipped).
- **Input:** action abstraction, key remap, gamepads.
- **Timing:** `VSync` and the vblank callback replaced by a fixed logic step (30 or 60 Hz) and a separate
  render loop.
- **Memory card:** save slots become files (file calls of OVL6).

## Stage 3. Data and memory model (L, longest)
This is what really holds the PS1 addresses.
All of this is dual-mode: PS1 build keeps addresses and layouts, PC build gets native objects.
1. **Globals:** on PC the 674 variables at `syms.ld` addresses become ordinary C variables (continuation of the
   struct pass, raw offset -> struct), through the existing `GVAR` macro; on PS1 they keep their symbol
   addresses. Then `syms.ld` and `VirtualAlloc` are not needed on PC.
2. **Pointers in data:** `u32` "pointers" in structs use a `PTR(T)` typedef (`u32` on PS1, real pointer on PC);
   the PC loader converts PS1 addresses in loaded files (tables, strings, callbacks) on load, or uses offsets /
   handles. Struct layouts shared with the original data stay PS1-exact in the PS1 build.
3. **Heap:** the PS1 allocator (`memory.c`) stays for PS1; on PC it becomes arenas over malloc, and the 2 MB
   limits are lifted where they do not affect logic.
4. **Overlays:** on PC link everything into one image; the PC overlay loader, `Reloc_Apply*`,
   `overlay_host.c`, `ovltab.c` go away; function tables are plain pointers. The PS1 build keeps real overlays.
5. **NULL hacks:** the 28 `#ifdef PLATFORM_PC` guards (the original read zeros through NULL) get proper fixes
   (checks / correct initialisation).
6. **64-bit build** after 1-4 (drop `--large-address-aware` / `--disable-dynamicbase`).

## Stage 4. Assets and files (M)
- Load straight from the file system, no virtual CD sectors. Formats: `docs/file_formats/` (MCD, IFF, LZNP,
  textures, models, maps, levels).
- Parse into native structs at load time instead of working on PS1 memory images.
- Optional: cache of decoded textures and models.

## Stage 5. Remove the emulation layer (S)
Delete the PC emulation files `gpu.c`, `gte.c`, `spu.c`, `sdk_stubs.c`, `lowmem.c`, `reloc.c`, `platform_hw.h`,
`syms.ld` and the generators `gen_reloc.py`, `gen_syms.py`, `gen_funcs.py`. What stays on PC is a thin
platform layer: window, input, audio output, files. The PS1 build (splat configs, asm, linker scripts,
difftest, `make check`) is untouched. `platform.h` splits into the portable game-facing API and the PS1
backend's SDK calls.

## Stage 6. Polish (M)
Settings (resolution, FOV, keys), render bugs (font glyph, depth, transparency), packaging and CI for Windows
and Linux.

## Order and dependencies
- Renderer before 64-bit: PS1 packets store 24-bit addresses in the ordering table, so a 64-bit build is not
  possible while they exist.
- Audio and input can go in parallel with stage 1 (little overlap).
- Stage 3 is the longest and comes after the renderer; it can be split per file together with the struct pass,
  each step checked with the stage 0 state hashes.
- Stage 0 (reference) comes before everything: without it nobody notices a port that quietly breaks logic.

## Main risks
1. The game depends on OT sort order: transparency and effects need manual tuning.
2. Effects that read VRAM must be rewritten one by one.
3. The render core (`text_a1` / `text_a2`) is verified neither by difftest nor symbolically, and it is the part to
   rewrite.
4. 674 globals and PS1 pointers in data: mistakes there give silent bugs, not crashes.
5. Every change in shared code must pass `make check` / `make reimpl*` and a PS1 playtest; shared code cannot
   use float, malloc or 64-bit types, which limits how "native" the shared side can get.
6. The render API must be expressive enough for PC features (depth, widescreen) while staying integer-only; if
   it is not, PC-only paths behind `PLATFORM_PC` are the fallback.

## Open decisions (stage 0)
- Graphics API? (recommended: SDL2 + OpenGL 3.3)
- 64-bit only for PC? (recommended: yes)
