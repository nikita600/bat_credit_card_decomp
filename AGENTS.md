# Repository guide

This is an unofficial PS1 decompilation and C reimplementation project. See [project overview](docs/claude/overview.md) and [source layout](docs/claude/structure.md).

## Working in this repository

- Read [repository rules](docs/claude/legal_rules.md) and [collaboration notes](docs/claude/notes_for_claude.md) before making changes. Use Russian when talking to the maintainer and English in code and code comments. Commit and push only when explicitly requested.
- Before changing C code or symbols, read [naming conventions](docs/claude/naming.md). Keep the original address and a short English description above each ported function you touch. Use the project's fixed-point and angle constants from `include/types.h`.
- After includes, put file-scope macros first, then types and variables, then function prototypes and definitions. Keep declarations in their required preprocessor branches and dependency order. Use one variable or struct member per line. Put shared declarations in the owning module header.
- Keep original game and SDK files, extracted assets, generated assembly, and built binaries out of commits. Check `git status` before committing.

## Where to look for details

Open the documents relevant to the task. Check dated status notes against the current code and build scripts.

| Task | Start here |
| --- | --- |
| Local setup and build | [Workflow](docs/workflow.md), [workflow summary](docs/claude/workflow_summary.md) |
| Executable and overlay splitting | [Splitting status](docs/claude/status_splitting.md), [source layout](docs/claude/structure.md) |
| C reimplementation and verification | [Reimplementation status](docs/claude/status_reimpl.md), [status tracker](docs/claude/status_tracker.md), [symbol equivalence TODOs](docs/claude/symeq_todo.md) |
| Data layout and relocation | [Layout status](docs/claude/status_layout.md), [data regions](docs/reports/data_regions.md) |
| PC port | [PC port plans](docs/pc_port/README.md), [PC port status](docs/claude/status_pc.md) |
| Game file formats | [Format index](docs/file_formats/README.md) |
