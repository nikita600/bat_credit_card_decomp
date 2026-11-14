# Workflow

1. The user's disc image goes into `disc/`.
2. The main executable is extracted from the image (name like `SLUS_xxx.xx`; **the exact name and addresses are not determined yet, check against the image**).
3. splat generates asm locally into `asm/` (never goes into git).
4. Use m2c (mips2c) or Ghidra for a first C draft, then refine by hand.
5. Verify behavior against the original in an emulator (DuckStation etc.) using a debugger.
6. Until a function is rewritten, it is pulled in via `INCLUDE_ASM` from the local `asm/`.
7. A rewritten function replaces its `INCLUDE_ASM`.
