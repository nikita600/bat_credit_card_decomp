# Hard rules (legal hygiene)

Never break these:
1. **Never commit:** disc images, the original EXE, extracted assets, generated assembly (`asm/*.s`), PsyQ/SDK files, built binaries.
2. All of the above is in `.gitignore`. Before every commit, check `git status` for anything that shouldn't be there.
3. Only original work goes into the repository: C code, `config/symbols/symbol_addrs.txt`, splat configs, linker scripts, build scripts, documentation.
4. Do not use leaked original source code and do not copy from it.
5. Do not add logos, official artwork, or screenshots showing original assets to the README.
6. Always keep the disclaimer in the README and repository description: unofficial project, no assets included, requires your own copy of the game.
7. Tools for viewing/editing assets live in a separate repository, `bat_credit_card_tools`, not here.
