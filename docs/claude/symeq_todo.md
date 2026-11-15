# Status: fast verification (difftest cache + symbolic tier), open work

State 2026-11-15. Details of how it works: the "difftest cache" and "Symbolic tier" paragraphs in `status_reimpl.md`.

## What exists
- [x] Per-function result cache of difftest (`build/difftest_cache.json`), `--no-cache`.
- [x] `tools/symeq.py` (z3): proves original == C by symbolic execution; difftest runs it before the random runs (`--no-sym` disables, `--loose-sym` accepts `bounded`). Jump tables supported, paths merged at joins, calls uninterpreted, own stack private, locals passed to callees compared byte-wise.
- [x] Numbers (main EXE, orig vs C, 761 functions): 426 proved, 66 bounded (loops unrolled 4 times, NOT accepted by default), 269 unknown (fall back to the random runs). Mutation check on a sample (every 10th function, 4 mutants each): 9 survivors of 155, mostly equivalent mutants (dead stores, spill slots) and loop bodies of `bounded` results.

## Open work, most useful first
1. "not proved" (~124 functions): frame layout / order of memory accesses the model cannot match. Look at examples with `python3 tools/symeq.py -v <names>` (prints which comparison differs and the argument expressions).
2. Loops (56 "all paths dropped" plus the `bounded` ones): matching loop headers of both sides with an induction step (a relation between the states that holds at entry and is preserved by one iteration). Start with simple copies / fills / list walks.
3. "different number of calls" (36): partly real differences, partly model gaps (look at them one by one).
4. "too many paths" (28): merging more aggressively (calls on only one arm prevent merging now).
5. Missing instructions: lwl/lwr/swl/swr, bgezal/bltzal, a few special opcodes.
6. GTE: the model (COP2 commands as uninterpreted functions of the register file) is untested on the real GTE functions (func_8002A160, text_a1, text_a2 are UNVERIFIED because Unicorn has no COP2): try symeq on them.
7. symeq.py CLI is serial (a full run takes ~25 min); difftest runs it inside its worker pool.

## Known false negatives / limits (they only cost speed: the function goes to the random runs)
- GCC `-fipa-ra`: values kept in caller-saved registers across a call to a function of the same file (e.g. func_80027688) are "undefined" in the ABI model.
- Assumptions that make a "proved" weaker than a difftest OK: pointers built from different variables do not alias; divisors are non-zero; calls with equal arguments and memory return equal results; only the first word behind a local pointer must be initialised on both sides.

## Rule
The final full `python3 tools/difftest.py --no-sym --no-cache` over every module at the end of the port stays mandatory: it corrects whatever a symbolic OK or a cached OK let through.
