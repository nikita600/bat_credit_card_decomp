# Status: source layout (hypothetical original files)

- [x] Plan: `docs/source_layout_plan.md`; seed map `docs/source_layout_map.tsv` (address range -> hypothetical source file, confidence A/L/G); checker `tools/layout_map.py` (`--moves`, `--asm`, `--uncovered`, `--tsv`).
- [ ] Boundary finder `tools/layout_hints.py` (rodata/data/call spans per gap), then split the `G` rows by hand.
- [ ] Dissolve `exe_small.c` / `exe_stubs.c` into the files named by the map; move the C functions (cflags, `@cfile` entries of port_verified.txt, modules.py globs).
- [ ] Re-cut the splat segments of `config/*.yaml` along the map.
- Key fact: a file's string pool straddles its assert string, so the minimal extents from `find_source_anchors.py` are too small.
