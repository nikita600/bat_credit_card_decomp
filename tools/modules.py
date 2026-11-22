"""Module table shared by reimpl_build.py, difftest.py, symeq.py and port_status.py.

A module is the main EXE ('main') or one overlay ('ovl1'..'ovl6'). Everything that differs between them is here:
load address, size of the file header that is not loaded, ELF / image names, the source directory of the C code,
and where the build tools put their output.

  main  src/reimpl/<dir>/*.c  build/main.bin   build/main_reimpl.{bin,ovf,ovf.json}   build/reimpl/<func>.bin
  ovlN  src/reimpl/overlayN/*.c build/ovlN.bin   build/ovlN_reimpl.{bin,ovf,ovf.json}   build/reimpl_ovlN/<func>.bin

The overlay base comes from config/ovlN.yaml (first `vram:` of the segment list), so there is one place to fix it
once the base of OVERLAY3/4 is confirmed.
"""
import glob, os, re

MAIN_BASE, MAIN_HDR = 0x80010000, 0x800
NAMES = ['main', 'ovl1', 'ovl2', 'ovl3', 'ovl4', 'ovl5', 'ovl6']
SYMBOL_MAPS = {
    name: 'config/symbols/symbol_addrs%s.txt' % ('' if name == 'main' else '_' + name)
    for name in NAMES
}


class Module:
    def __init__(self, name):
        if name not in NAMES:
            raise SystemExit('unknown module %r (one of %s)' % (name, ', '.join(NAMES)))
        self.name = name
        self.is_main = name == 'main'
        self.elf = 'build/%s.elf' % name
        self.orig = 'build/%s.bin' % name
        self.out = 'build/%s_reimpl' % name            # + .bin / .ovf / .ovf.json
        self.objdir = 'build/reimpl' if self.is_main else 'build/reimpl_%s' % name
        self.src_glob = 'src/reimpl/{core,mocap}/*.c' if self.is_main else 'src/reimpl/overlay%s/*.c' % name[3:]
        self.symbol_files = [SYMBOL_MAPS['main']]
        if not self.is_main:
            self.symbol_files.append(SYMBOL_MAPS[name])
        self.hdr = MAIN_HDR if self.is_main else 0
        self.base = MAIN_BASE if self.is_main else self._overlay_base()

    def _overlay_base(self):
        for line in open('config/%s.yaml' % self.name, encoding='utf8'):
            m = re.match(r'\s*vram:\s*(0x[0-9A-Fa-f]+)', line)
            if m:
                return int(m[1], 16)
        raise SystemExit('config/%s.yaml: no vram: line' % self.name)

    def sources(self):
        if self.is_main:    # every directory that is not an overlay (core/, mocap/ ...)
            return sorted(f for f in glob.glob('src/reimpl/*/*.c')
                          if not os.path.basename(os.path.dirname(f)).startswith('overlay'))
        return sorted(glob.glob(self.src_glob))

    def func_bins(self):
        return sorted(os.path.basename(f)[:-4] for f in glob.glob(self.objdir + '/*.bin'))

    def offset(self, addr):
        """Offset of a RAM address in the module image (the file header is not part of the load image)."""
        return addr - self.base + self.hdr


def all_sources():
    """Every reimplementation C file of every module: (module name, path)."""
    return [(n, f) for n in NAMES for f in Module(n).sources()]
