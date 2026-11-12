# bat_credit_card_decomp

Unofficial work-in-progress decompilation and reimplementation of a 1998 PlayStation (PS1) game. No assets included, bring your own disc. Unlimited credit limit not included.

> **Status:** early stage / work in progress.

## Disclaimer

- This is a fan reverse-engineering project made for research, education and game preservation.
- It is **not affiliated with, endorsed by, or connected to** the original developers, publishers, or any rights holders. All trademarks and copyrights belong to their respective owners.
- This repository contains **no game assets, no disc images, no original executables, no proprietary SDK files, and no generated disassembly of the original code**.
- To use this project you need **your own legally obtained copy** of the original game.

## What this repository is

- Own C source code written while studying the original program (reimplementation; byte-identical output is *not* required).
- Symbol names and addresses (`symbol_addrs.txt`), splat configuration, linker scripts, and build scripts.
- Documentation of formats and findings (`docs/`).

Assembly is generated locally from **your** disc at build/setup time and is excluded via `.gitignore`.

## Layout

```
.
├── CLAUDE.md          # context for Claude Code (see this first when resuming work)
├── config/            # splat config, linker script templates
├── docs/              # workflow notes, file formats, findings
├── include/           # headers
├── src/               # own C source
├── tools/             # helper scripts (no proprietary SDK files)
├── disc/              # put your own disc image here (ignored by git)
├── asm/               # generated asm from your disc (ignored by git)
├── assets/            # extracted assets (ignored by git)
├── build/             # build output (ignored by git)
└── symbol_addrs.txt   # address -> name mapping (our own work)
```

## Getting started

See [docs/workflow.md](docs/workflow.md).

Short version:
1. Put your own disc image into `disc/`.
2. Extract the main executable from the image.
3. Run splat with the config in `config/` to generate asm locally.
4. Name functions in `symbol_addrs.txt`, rewrite them in C under `src/`.

## Related

Asset viewers and editing tools live in a separate repository (`bat_credit_card_tools`) so this one stays code-only.

## License

TBD. Own code only; nothing here grants rights to the original game.
