# PC port

On Windows with the MSYS2 mingw32 toolchain, use these commands from the repository root.

```bat
platform\pc\scripts\build.bat
platform\pc\scripts\run.bat
platform\pc\scripts\package.bat
```

The launcher reads your game files from `disc/`. The package script writes the release archive to `dist/`.

- [Native code plan](native_plan.md) records the latest direction and the replay-based verification workflow.
- [Hosted port status](../claude/status_pc.md) records the implementation milestones.
- [Hosted port migration plan](pc_port_plan.md) describes the move to typed data and host pointers.
- [Native runtime design](pc_native_plan.md) describes renderer, audio, input, and filesystem work.
- [Portability assessment](pc_port_assessment.md) captures the starting point measured on 2026-11-18.
