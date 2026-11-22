---
name: port-block
description: Port a whole block of the game's asm to C in src/reimpl, function by function, verifying each with difftest and mutation checks, without stopping between batches. Use when the user says "port <block>", "port next", "давай портируем ...". Never commits.
---

# port-block: autonomous porting of one asm block to C

Argument: a block name (`text_8004B170`, a `text_*` / overlay file name), `next` (take the first block
from `python tools/port_status.py --next 10`), or `next N` (N blocks in a row). If empty, treat as `next`.
**`next` takes the first unported block of any module: the main EXE is 100% ported (2026-11-15), so it moves on to the overlays (ovl1..6; check `python tools/port_status.py --next 10` for the order).**

Run to the END of the block without asking the user between functions or batches. Re-read the
project rules first: `CLAUDE.md` imports (legal rules, naming, portability in `docs/porting_plan.md`
section "Keeping the code portable", notes_for_claude). They all apply here.

## Hard constraints

- **Never `git commit` / `git push`.** The user reviews the code first. Only when the whole block is finished
  (no code left to port in it) suggest a commit title (English, 8-10 words, imperative, capital letter, full stop).
- `git add` (stage, never commit) only the files that belong to a finished iteration (a batch of functions that
  passed difftest + mutation checks, with its setups, headers, tracker/doc files): staged = ready, unstaged = still
  in progress. Never stage disc data, asm/, PsyQ files or binaries; check `git status` before staging.
- Do not invent addresses, names or values. Unknown stays `func_<addr>` / `D_<addr>`; rename only when the
  behaviour is understood, and then in `config/symbols/symbol_addrs.txt`, not in asm.
- Comments in code in English; talk to the user in Russian.
- Do not weaken difftest to make a case pass. A mismatch is a C bug or a missing environment model
  (gp, stub arity, struct layout); find out which.

## Environment

- Edit and run Python from Windows tools; `make`, `make reimpl`, `tools/difftest.py` run in WSL:
  `wsl -e bash -c "cd /mnt/d/Repositories/bat_credit_card_decomp && make reimpl"`.
- After renaming symbols or adding data symbols to `config/symbols/symbol_addrs.txt`, re-run splat from Windows
  (`.venv\Scripts\python.exe -m splat split config/main.yaml`) before `make reimpl`.
- Overlays (ovl1..6): the module is the first argument everywhere: `make reimpl-ovl4` (= `python3 tools/reimpl_build.py ovl4`,
  C in `src/reimpl/ovl4/*.c`, output `build/ovl4_reimpl.bin`), `python3 tools/difftest.py -m ovl4 ...`, `python3 tools/symeq.py -m ovl4 ...`,
  `python tools/port_status.py --next 10 --module ovl4`. Variables outside the gp window (all overlay data, far EXE data) are declared
  `extern T x FAR_DATA;` (include/types.h), otherwise GCC addresses them through gp and the link fails. No own data in C (strings included):
  use the existing `D_<addr>` symbols of the overlay.
- Mutation helper (local, not in git, may be missing): `build/mutate.sh file function 'sed-expr'`.
  If it is missing, do the same by hand: change one constant in the C, `make reimpl`, difftest must FAIL,
  then revert.

## Loop (per block)

1. **Pick and read.** `python tools/port_status.py --next 10` (or `--module M --file F`) to locate the
   block and its functions. For each function: `python tools/dump_func.py <name>` for the asm. Look at the
   neighbouring already ported files in `src/reimpl/` for style, `include/game.h` for existing types
   and prototypes, and `docs/ghidra_exports/*.csv` for hints.
2. **Write C** into `src/reimpl/<block>.c`, one function after another, bottom-up (callees first when
   possible). Per function:
   - `// 0xADDRESS` comment right above it.
   - Right under it a `/* ... */` description of what the function does (mandatory for every function, say "probably" when inferred).
   - Real names from `config/symbols/symbol_addrs.txt`; keep `func_<addr>` where purpose is unknown.
   - PsyQ-style fixed point (`ONE`, `ANGLE_FULL`, ...) never hex for 1.0 / angles; plain integer types;
     explicit casts for signedness/shifts as the asm does.
   - No `static` helper functions (every function must be a symbol of build/main.elf): use macros.
   - Many small helpers in one file: add `/* cflags: -fno-inline -fno-ipa-pure-const */`.
   - A struct copy becomes a memcpy call: write the fields out.
   - A function larger than its slot goes to the overflow area automatically; a `switch` without a jump table
     may not fit the slot, use the structure that fits (see Core_MainLoop).
   - New prototypes/types go into `include/game.h`; overlay functions known only by address are declared there too.
3. **Build.** `make reimpl` in WSL. Fix compile errors. Size too big and no overflow possible -> restructure.
   Also make sure `make check` still passes at the end (byte-identical asm build).
4. **Setups.** Add difftest setups for the functions in the matching `tools/difftest_cases/*.py` (create
   a new file and merge it in `tools/difftest_cases/registry.py` if the topic is new). Copy the pattern from the
   neighbouring setups: randomise the globals/structs the function reads, point callbacks via `ctx.cb(...)`,
   `STACK_ARGS` for stack pointers compared by content, `NATIVE` / `REAL_FUNCS` in difftest.py only when the
   stub must write results or the callers need the real result.
5. **Difftest.** `python3 tools/difftest.py -n 1500 <function ...>`. All must pass (SKIP (identical)
   on a function that matches only in the first bytes is not OK: the whole slot is checked). If it fails:
   diagnose C vs. environment, fix, repeat. A function faulting in ~10-15% of runs at the same pc in both
   original and C is known (BIOS call); anything else is not acceptable.
6. **Mutation check** for every new function: change a constant/condition in the C, difftest must fail,
   revert. If it still passes, the setup is too weak: strengthen it.
7. **Bookkeeping** once the function(s) pass both: add `@<cfile>` (or function names) to
   `config/verification/port_verified.txt`, run `python tools/port_status.py --tracker`.
8. **Stage the finished iteration** (`git add` the files of the batch that passed, see Hard constraints), then
   **continue immediately** with the next batch. No report and no commit title between batches.

When the block is done, run the full `python3 tools/difftest.py -n 1500` once (2-3 min, `-j N` for cores)
to catch regressions in already ported functions, then `make check`.

## When to stop and ask the user

Only these cases:
- A function cannot be made to pass after two real attempts at different causes; report the diff.
- A decision outside this block is needed (new shared struct layout, renaming across modules, change of difftest semantics).
- A needed address/value is not in the asm, symbols or docs (do not guess; mark `TODO`).
- The environment is broken (WSL, toolchain, splat output missing).

Otherwise do not stop. **Rule (user, 2026-11-15): if difftest/Unicorn cannot verify a function (COP2/GTE, unsupported hardware), port it as well as possible anyway and put a comment right above it: `// UNVERIFIED: not verified by difftest (<reason>).` Do not add it to config/verification/port_verified.txt; it stays listed as converted-untested in the tracker. This is not a blocker and not a reason to stop.**
A skipped function (left as `INCLUDE_ASM`/asm slot) is allowed if it blocks, but
must be listed in the final report with the reason.

## Final report (Russian, short) - only when the block has no code left to port

Do not write a report or a commit title after an intermediate batch; just stage it and go on.

- Block name, functions ported / skipped (with reasons), difftest result, mutation checks done.
- Files changed (`git status` summary; confirm nothing that must not be tracked appears).
- Update `docs/claude/status_reimpl.md` with a one-sentence note about the block (and any new
  tooling lessons learned), unless nothing noteworthy.
- Suggested commit title, as specified above. Do not run git commit. Everything of the block should be staged.

## Next module rule

As soon as a block is finished (final report given, everything staged), do not wait for the user: re-run this skill
with `next` and take the next block. Stop only in the cases of "When to stop and ask the user".
