# Windows PC port

If you have a packaged build, follow the [player guide](../../platform/pc/release/README.txt) for disc setup, controls, saves and troubleshooting. The steps below build the port from source.

## Build from source

The [build script](../../platform/pc/scripts/build.bat) expects MSYS2 in `C:\msys64`. Install the MinGW toolchain and SDL2 for your target architecture. The build uses GCC, `windres`, `mingw32-make`, `sdl2-config` and MSYS shell utilities.

Run the commands for your target in **Command Prompt** from the repository root. The game files are only needed at runtime.

| Target | MinGW directory | Output |
| --- | --- | --- |
| x86 (default) | `C:\msys64\mingw32\bin` | `build\pc\batman.exe` |
| x64 | `C:\msys64\mingw64\bin` | `build\pc64\batman.exe` |

### x86

```bat
set "BATMAN_ARCH=x86"
platform\pc\scripts\build.bat
```

### x64

The MSYS2 packages are `mingw-w64-x86_64-gcc`, `mingw-w64-x86_64-make` and `mingw-w64-x86_64-SDL2`. If you use a local x64 SDL2 MinGW development archive, add its `mingw64\bin` directory to `PATH` for both building and running.

```bat
set "BATMAN_ARCH=x64"
platform\pc\scripts\build.bat
```

## Run and diagnose problems

Follow the [disc setup instructions](../../platform/pc/release/README.txt) using the repository root as the game folder. Check that `disc\file_system\SLUS_003.93` exists. Run the launcher in the same Command Prompt so it picks up `BATMAN_ARCH`.

```bat
platform\pc\scripts\run.bat
```

The launcher writes `build\log.txt`. Check `build\crash.txt` after a crash. For a backtrace, install GDB in the matching MinGW directory and set `BATMAN_GDB=1` before running. Use `set "BATMAN_GDB="` to disable it.

## Package an x86 build

**The packaging script always uses `build\pc\batman.exe` and the 32-bit SDL2 DLL.** It ignores `BATMAN_ARCH` and can pick up an older x86 executable after an x64 build. Build x86 first and check that it succeeded.

```bat
set "BATMAN_ARCH=x86"
platform\pc\scripts\build.bat && platform\pc\scripts\package.bat
```

The script recreates `dist\batman_pc_<short-commit>.zip` and its staging folder. Inspect the ZIP for `batman.exe`, `SDL2.dll`, `run.bat`, `README.txt` and `disc\PUT_GAME_FILES_HERE.txt`. Test a separate extracted copy with your own files. Keep game data, saves and logs out of the archive.

## Design and history

- [Native port plan and replay verification](native_plan.md)
- [Implementation milestones](../claude/status_pc.md)
- [Migration to typed data and host pointers](pc_port_plan.md)
- [Runtime design](pc_native_plan.md)
- [Initial portability assessment](pc_port_assessment.md)
