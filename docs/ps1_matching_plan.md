# PS1 build with the original compiler: plan (parked)

Written 2026-12-01. Status: **steps 1 and 2 are done (2026-12-01); steps 3-5 are not started.**

## Goal

Play the rewritten game on PS1. The point of the project is a much simpler control scheme that anyone can play, so the code base
must first do what the original does and then allow the control code to be rewritten freely. PC keeps working; Saturn and N64 stay
possible ([portability](portability.md)).

## What we learned

### The PS1 build from C does not play yet

Tested in DuckStation with images made by `tools/build_ps1_disc.py` from commit `ef20385` (digital pad).

| Image | Content | Result |
|---|---|---|
| repacked original | original code | works, also with the heap as small as in the built version |
| C everywhere, as the tools build it (`-G8`) | | boots to the menu, takes no input, no attract demo |
| C everywhere, built with `-G0` | | input works; hangs after a level loads |
| C main EXE only, `-G0` | original overlays | hangs after a level loads |
| C overlays only, `-G0` | original EXE | hangs after the Batmobile section |

* **Dead input, cause found.** Modern GCC with `-G8` addresses globals through `$gp`, also in code that runs in an interrupt
  callback. The original pad code never does. In Unicorn, a foreign `$gp` in the handler gives exactly the symptom (the pad
  reads as all buttons held); `-G0` fixes it there and in DuckStation. **`tools/reimpl_build.py` still says `-G8`.**
* **difftest cannot see this class of bug**: it always sets `$gp` correctly.
* **The two hangs are open.** An image with the `UNVERIFIED` render / GTE functions put back to the original was built
  (`build/ps1-bisect/14-unverified-original`) and has not been tested. Reading `pc` and `ra` in the DuckStation CPU debugger at the
  hang would name the function directly.
* On `main`, difftest still has failures against the original (see the memory notes and commit `7bd5d63`); 53 functions already
  differ at `ef20385`.

### The original toolchain is available and works

The game's libraries are byte-identical to **PsyQ 4.0**, and the user has that SDK (outside the repository; never copy anything from
it into the repository):

| Tool | Path inside the SDK | Version |
|---|---|---|
| compiler | `COMPILER\CC1PSX.EXE` | GCC **2.7.2** (`SN32.3.7`) |
| assembler | `PSYQ\ASPSX.EXE` | 2.56 |

Both are 32-bit Windows programs and run on 64-bit Windows 10. (The notes that say GCC 2.8.x are wrong.)

Pipeline: modern `gcc -E` (the old cpp has no variadic macros) -> `CC1PSX -quiet -O2 -G0` -> `ASPSX` -> PsyQ object, read
with `parse_obj` from `tools/psyq_objs.py`. It is `tools/analysis/match_sdk.py`:

```
pip install --target build/pylib libclang
set PSYQ_SDK=<folder with COMPILER and PSYQ>      (PowerShell: $env:PSYQ_SDK = '...')
python tools/analysis/match_sdk.py [--errors] [--list close] [source substring ...]
python tools/analysis/match_sdk.py --diff <function>      (mine and the original side by side)
```

What GCC 2.7 / ASPSX do not accept, and how it is handled:

| Problem | Handling |
|---|---|
| anonymous struct / union members (silently dropped) | `tools/analysis/anon_members.py` names them in the preprocessed `.i`; the sources keep them |
| no `__builtin_va_*`, `__builtin_offsetof`, `_Static_assert` | defined on the preprocessor command line of the tool |
| no `always_inline` | `BAT_ALWAYS_INLINE` (`include/types.h`) |
| no declarations after statements, no `"+r"` asm constraint | write C89 and `"=r"(x) : "0"(x)` in `src/reimpl` |
| ASPSX cannot parse `break 1, 7` | `.word 0x000101CD` in `PLAT_TRAP` |
| ASPSX fails on long paths | work folder `build/ms` |

The structure size checks (`*_size_check`) pass with GCC 2.7.

### Measurement over the whole game (step 1)

80 of 81 files compile, 1889 functions. Best flags: `-O2 -G0` (one file each prefers `-O3` and `-O1`).

| Class | Functions | Share |
|---|---:|---:|
| match (same instructions) | 588 | 31% |
| differ in registers only | 20 | 1% |
| close (85% or more of the instruction kinds in order) | 688 | 36% |
| different | 593 | 31% |

| Module | main | ovl1 | ovl2 | ovl3 | ovl4 | ovl5 | ovl6 |
|---|---:|---:|---:|---:|---:|---:|---:|
| functions | 736 | 90 | 938 | 2 | 14 | 73 | 36 |
| match | 27% | 24% | 35% | 50% | 0% | 25% | 42% |

Of the "close" ones, 20 are at 99% or more, 142 at 95-99%, 289 at 90-95%, 237 at 85-90%.

The file that does not compile is `core/render.c` (global register variables after an inline function of `types.h`). It is the
C version of the hand written render core, which cannot match anyway: the PS1 build should keep the original code there.

"Match" masks the addresses the linker fills in, so **an access to the wrong global is not detected yet** (step 3).

### Price of one function (step 2)

A random sample (seed 1998) of 11 "close" functions from all similarity bands, 56-444 bytes. **7 now match, 4 do not** after
4-10 attempts each. All 11 passed difftest (`-n 1500 --no-sym`) after the edits.

| Function | Result | What it took |
|---|---|---|
| ParticleFadingSpark | match, 1st try | order of two statements |
| StartMoveBy | match, 1st try | `s16` instead of `u16` for a local array |
| GetMessageFileSize | match, 1st try | sign extended table index |
| FreeAllPooledSlots | match, 2nd try | `u32` loop counter |
| ResumeSound | match, 3rd try | element pointer declared inside the loop |
| ParticleTumblingDebris | match, 2nd try | no temporary for a value stored later |
| FireRandomKind0Event | match, 4th try | two counters; `FireEvent` returns `int`, not `u16` |
| CollectEvents | 98%, one hoisted `andi` | |
| StartNextDifficultyRound | 98%, instruction order | `switch`; also wants `AreaVariant` declared as a scalar |
| DrawSelectionMarker | 94%, instruction order | order of the locals fixed the frame |
| LoadSong | unchanged (reverted) | strength reduction picks other induction variables |

Causes that repeat: signedness and width of locals, loop shape (counter type, pointer or index), statement and declaration
order, and **declarations in headers** (array `x[]` where the original had a scalar, return types). The last kind is a
global pass that can fix many functions at once and has not been tried.

Extrapolation (rough, from 11 samples): about two thirds of the 688 "close" functions are cheap, which would take the match
share from 31% to about 55%. Nothing was measured for the 593 "different" ones; expect them to be much more expensive.

## Acceptance by behaviour (user decision, 2026-12-01)

A byte or instruction match is not required. C code is correct when it behaves like the original assembly. The game is then
checked by replacing verified functions in the original program in batches and playing (anything unverified stays original).
`CC1PSX` is optional for this route.

difftest (`-n 60`) over all modules: **117 failures at the start, 51 now. Every failure that appeared after `ef20385` is
fixed**; the 51 left also failed there (12 in the main EXE, 39 in OVERLAY2). The functions touched in the last batch pass
`-n 1500`; no mutation checks were done.

Because original and C functions are mixed, a C function must keep the original interface and the original structure
layouts. Where a port needs something else, the header selects it under `BAT_ORIGINAL_LAYOUT`.

What the port had changed for the PS1 build:

* interfaces: `TurnObjectTowards`, `FireTrigger`, `PushMenu`, `AddModelEntry`, `PlaySoundFromSource`, `FileIoHandler`,
  `PlayMovie` (`PLAY_SOUND_FROM`, `REQUEST_FILE` select the form);
* calls through the overlay tables (`include/overlay_tables.h`);
* layouts: `RenderReq` was 4 bytes short from 0x42 on (`minDepth`, `mode` moved); the map loader requests had no original
  form, including the word swap at the end of `LoadMapObjectTask`;
* level data block: the model pool is at +0x9000 inside it; `SizeOverlayAreas` records the new area ends;
* return types declared differently in two places, which dropped a truncation (`GetPlayerWord`, `GetObjectFacingAngle`).

Bugs of the C code found on the way, on PC too: `RunActorCommandQueue` played sounds at the wrong object;
`ConfirmItemChosen` asked the wrong card function.

The build uses `-G0` (same 51 failures). First DuckStation run (2026-12-01): everything up to the level load works, then an
unhandled exception. **Cause found:** `SetupMapView` read `ra` back from the scratchpad stack (a sibling call restored the
stack after the epilogue loads). Fixed with `-fno-optimize-sibling-calls`; `tools/reimpl_build.py` now checks every
function that switches stacks. difftest cannot see this class (`SetSp` is a stub).

**Second run (2026-12-01): both images work** (user, DuckStation), including the one with everything from C. How much of the
game was played is not recorded here; a longer playthrough and the 51 older difftest failures are open. The next goal is the
new control scheme (step 5).
The 51 failures are listed in [ps1_difftest_failures.md](ps1_difftest_failures.md).

## The plan

1. **Compile everything.** Done, see the measurement above.
2. **Price one function.** Done, see above.
3. **Compare addresses too.** Link at the original addresses (or check every relocation), so that a match really means identical.
4. **Decide.** If the price is acceptable, build the PS1 version with `CC1PSX`: no surprises from a modern compiler such as the
   `$gp` one, and matched functions need no emulator test.
5. **Controls.** Start from matched (identical) control functions (pad, combo scripts, player actions), then rewrite them.

## Fallback

If matching is too expensive: the **original game is the base** and only the functions that have to change are written over it in C,
module by module, each checked by playing. This works with the current tools (`-G0` needed) and does not need the two hangs solved.

Either way the build still needs: new functions and new data for the rewritten control code, and original structure layouts for
what runs on PS1 (`BAT_ORIGINAL_LAYOUT`).

## Open questions

* How a function that differs on purpose (the new controls) is tested: input scripts with the expected player actions.
* Whether the PS1 build tracks `main` or starts again from `ef20385`, which has fewer differences but none of the later fixes.
