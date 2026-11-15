# Notes for Claude Code

- Do not invent addresses, file names, or values: if unknown, mark them `TODO` and ask the user or check against the image.
- Communicate with the author in Russian; code and code comments in English.
- Fixed-point values and angles in C are written PsyQ-style (`ONE`, `ONE / 2`, `ANGLE_FULL`, `ANGLE_QUARTER` from `include/types.h`), never as hex like `0x1000`; types stay plain integers (details in docs/porting_plan.md, "Keeping the code portable").
- Commit and push only when the user asks.
- At the end of every work iteration (a finished batch of functions, a tooling change) give the author a suggested commit title in English, 8-10 words, imperative, written as a proper sentence: capital first letter and a full stop at the end, correct punctuation throughout, e.g. `Convert more core modules to C.` Only suggest it; do not run git commit unless asked.
- When porting, as soon as one module/block is finished, restart the `port-block` skill with `next` and take the next block (no waiting for the user).
- **Every ported function gets a description (user rule, 2026-11-15):** directly under the `// 0xADDRESS` line put a short `/* ... */` comment saying what the function does (what it reads/writes, its role in the screen/system, return value meaning). Applies to EXE and overlays, to new code and to anything touched. If the purpose is only inferred, say so (e.g. "probably"). Do not leave a function with the address comment alone.
