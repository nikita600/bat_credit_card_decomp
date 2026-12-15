# Batman & Robin (PS1, 1998)

Unofficial decompilation and C reimplementation of *Batman & Robin* for the original PlayStation, with a native Windows port in development.

**You need your own legally obtained copy of the US game (SLUS-00393).** No game assets are included. The project is a work in progress. Expect bugs and keep backups of your saves.

## Getting started

| Goal | Where to start |
| --- | --- |
| Run a packaged Windows build | Extract the ZIP, [set up your disc files](platform/pc/release/README.txt), then open `run.bat`. |
| Build the Windows port from source | Follow the [x86 and x64 build guide](docs/pc_port/README.md). |
| Rebuild and verify the PS1 modules | Follow the [Linux / WSL workflow](docs/workflow.md). |
| Explore the game data | Browse the [file format reference](docs/file_formats/README.md) and [analysis reports](docs/reports/README.md). |

## How the project works

The PS1 game loads six overlays alongside its main executable. The project uses two checks to track the reconstruction.

- **Assembly** — split the seven modules locally with splat, rebuild them and compare each one byte for byte with the original.
- **C** — compare function behavior against the original MIPS code. The compiler can produce different instructions for equivalent behavior.

The Windows port builds directly from C. It uses SDL2 and reads game data from your extracted disc at runtime. You can build it without running the PS1 tools.

## Repository layout

| Path | Contents |
| --- | --- |
| [src/reimpl](src/reimpl/) | Game code for the main executable and six overlays |
| [src/data](src/data/) and [src/state](src/state/) | Data definitions, state and linker layouts |
| [include](include/) | Shared types and module headers |
| [platform/pc](platform/pc/) | Windows runtime, graphics, audio, input and build scripts |
| [config](config/) | splat configurations, symbol maps and verification records |
| [tools](tools/) | Build, analysis, code generation and differential testing tools |

Asset viewers and editors live in the separate `bat_credit_card_tools` repository.

## Disclaimer

This fan project is intended for research, education and game preservation. It is not affiliated with or endorsed by the original developers, publishers or rights holders. All trademarks and copyrights belong to their respective owners.

The repository contains no game assets, disc images, original executables, proprietary SDK files or generated disassembly of the original code. Supply your own legally obtained copy of the game.

## License

The license for the project's own code is still to be decided. Nothing here grants rights to the original game.
