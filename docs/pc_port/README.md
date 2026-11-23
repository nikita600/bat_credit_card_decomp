# PC port

On Windows with the MSYS2 mingw32 toolchain, use these commands from the repository root.

```bat
platform\pc\scripts\build.bat
platform\pc\scripts\run.bat
platform\pc\scripts\package.bat
```

The launcher reads your game files from `disc/`. The package script writes the release archive to `dist/`.

For the Windows x64 build, install the MSYS2 x86-64 MinGW compiler, make, and SDL2 packages
(`mingw-w64-x86_64-gcc`, `mingw-w64-x86_64-make`, `mingw-w64-x86_64-SDL2`). From the repository root in Command Prompt, run

```bat
set BATMAN_ARCH=x64
platform\pc\scripts\build.bat
platform\pc\scripts\run.bat
```

This build writes `build/pc64/batman.exe`. Clear `BATMAN_ARCH` to select the default x86 build in `build/pc/`.

With a local x64 SDL2 MinGW development archive, add its `mingw64\bin` directory to `PATH` before building and running. It provides both `sdl2-config` and `SDL2.dll`.

- [Native code plan](native_plan.md) records the latest direction and the replay-based verification workflow.
- [Hosted port status](../claude/status_pc.md) records the implementation milestones.
- [Hosted port migration plan](pc_port_plan.md) describes the move to typed data and host pointers.
- [Native runtime design](pc_native_plan.md) describes renderer, audio, input, and filesystem work.
- [Portability assessment](pc_port_assessment.md) captures the starting point measured on 2026-11-18.
