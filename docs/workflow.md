# PS1 build and verification

For the native Windows build, see the [PC port guide](pc_port/README.md). The steps here use Linux or WSL from the repository root.

## Prepare the original files

Extract Track 1 from your own US disc (SLUS-00393) into `disc/file_system/`. Keep the original directory structure and filename case. The [Makefile](../Makefile) reads these seven files.

```text
disc/file_system/
├── SLUS_003.93
└── MISC/
    ├── OVERLAY1.OVL
    ├── OVERLAY2.OVL
    ├── OVERLAY3.OVL
    ├── OVERLAY4.OVL
    ├── OVERLAY5.OVL
    └── OVERLAY6.OVL
```

The repository already supplies [main.yaml](../config/main.yaml) and `config/ovl1.yaml` through `config/ovl6.yaml`. If splat reports a hash mismatch, check the disc version and extraction against the corresponding configuration.

## Install the tools

On Debian or Ubuntu with the MIPS cross-toolchain packages available, use a Linux virtual environment. Keep it active for the build and tests.

```sh
sudo apt install build-essential python3-venv binutils-mipsel-linux-gnu gcc-mipsel-linux-gnu
python3 -m venv .venv
. .venv/bin/activate
python -m pip install 'splat64[mips]' unicorn z3-solver
```

The [split script](../tools/split_all.sh) prefers `.venv/Scripts/python` if present. If you already use a Windows virtual environment in this checkout, run the split there and use a separate Linux environment for the MIPS build and tests.

## Verify the assembly reconstruction

```sh
sh tools/split_all.sh
make check
```

Inspect the split output for errors. The script filters progress messages and can finish even if a split failed. It generates local assembly in `asm/`, data in `assets/` and linker files in `build/`. After changing segment boundaries, clear stale generated files for the affected module in `asm/` and `assets/` before splitting again.

Expect seven byte-for-byte matches, one for `main` and one per overlay. To check a single module, run `make check-main` or, for example, `make check-ovl2`. These targets check the assembly reconstruction only.

### Optional PsyQ libraries

If you own PsyQ 4.0, placing your `PSX/LIB/*.LIB` files in the ignored `psyq/lib/` directory enables [PsyQ object matching](../tools/psyq_objs.py). The build uses bytes from the executable for unmatched modules and writes `build/psyq_syms.ld` for data references. Without these libraries the build uses the split assembly. See [psyq_match.py](../tools/analysis/psyq_match.py) for a read-only report.

## Build and test C functions

The main executable and overlays have separate targets. For the main executable, run

```sh
make reimpl
python3 tools/difftest.py
```

For overlay 2, run

```sh
make reimpl-ovl2
python3 tools/difftest.py -m ovl2
```

Use `ovl1` through `ovl6` for other overlays. Append function names to the test command to limit the run. Use `--no-cache` to repeat cached tests or `--no-sym` to skip symbolic equivalence checks.

[reimpl_build.py](../tools/reimpl_build.py) compiles C with MIPS GCC and patches the matching assembly build into `build/<module>_reimpl.bin`. Functions that exceed their original slots use a jump to overflow code. Keep the corresponding `.ovf` and `.ovf.json` files with the test build when present.

[difftest.py](../tools/difftest.py) can use symbolic equivalence and randomized execution in Unicorn. The execution tests compare return values, calls and arguments, memory writes, preserved registers and termination. Most callees are stubbed. Check integration and gameplay separately in a PS1 emulator.

## Prepare files for a PS1 disc

```sh
make reimpl-files
```

Use `build/ps1-files/SLUS_003.93` and all six overlays in `build/ps1-files/MISC/` from the same build. The executable loads shared overflow code for the modules. The overlays retain their original sizes and entry offsets. When rebuilding your own disc, preserve the XA/STR sector formats and CD audio tracks.

## Contributing

- Follow the [naming conventions](claude/naming.md). Edit the appropriate `config/symbols/symbol_addrs*.txt` map and regenerate local assembly.
- Keep the original address and a short English description above each ported function in `src/reimpl/`. Put shared declarations in the owning module header under `include/`.
- Document file structures in the [format reference](file_formats/README.md). Keep original data local.
- Check `git status` before committing. Exclude disc images, original executables, extracted assets, generated assembly, SDK files and built binaries.
