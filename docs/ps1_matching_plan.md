# PS1 build with the original compiler: plan (parked)

Written 2026-12-01. Status: **agreed to write it down and return later; no step below is started.**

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

Pipeline that works: modern `gcc -E` (the old cpp has no variadic macros) → `CC1PSX -quiet -O2 -G0` → `ASPSX` → PsyQ object, read
with `parse_obj` from `tools/psyq_objs.py`.

Pitfalls: ASPSX fails on long paths (work in a short folder); `-G8` needs `TMPDIR` / `TMP`; GCC 2.7 has no anonymous structs or unions
inside structures and silently drops them; size check typedefs have to be removed for now.

### First measurement

C of `ef20385`, no source changes. 25 of 81 files compiled, 329 of 1912 functions; best flags almost always `-O2 -G0`.

| Class | Functions | Share |
|---|---:|---:|
| match (same instructions) | 78 | 24% |
| differ in registers only | 2 | 1% |
| close (85% or more of the instruction kinds in order) | 113 | 34% |
| different | 136 | 41% |

"Match" masks the addresses the linker fills in, so **an access to the wrong global is not detected yet**.
Most of the other 56 files fail on the anonymous structs and unions.

The experiment script is `build/ps1_check/matchsdk.py` (local, not in git; `build/` gets cleaned, so move it to `tools/analysis/`
when the work resumes). It has hard coded paths to the SDK and to the test tree of `ef20385`.

## The plan

1. **Compile everything.** Remove what GCC 2.7 does not accept (mainly the anonymous members) for the PS1 build only, without
   changing what the PC build compiles. Result: the share of matching functions over the whole game.
2. **Price one function.** Take about ten "close" functions and edit the C until they match. Without this number the matching
   route cannot be estimated.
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
