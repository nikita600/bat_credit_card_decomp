# Workflow summary

Use the [PS1 workflow](../workflow.md) for dependencies and the [Windows guide](../pc_port/README.md) for the native port. Run commands from the repository root.

- Extract the US game into `disc/file_system/`. The main executable is `SLUS_003.93` and the six overlays live in `MISC/`.
- For PS1 assembly verification, run `sh tools/split_all.sh` and then `make check` in Linux or WSL. Expect seven matches.
- For C verification, run `make reimpl` and `python3 tools/difftest.py` for the main executable. For an overlay, use the matching pair, for example `make reimpl-ovl2` and `python3 tools/difftest.py -m ovl2`.
- For PS1 disc files, use `make reimpl-files` and keep the seven outputs together.
- For Windows, run `platform\pc\scripts\build.bat` and `platform\pc\scripts\run.bat` in Command Prompt. Set `BATMAN_ARCH=x64` for both commands to select x64. Packaging uses x86 only.

Review the [repository rules](legal_rules.md) before sharing changes.
