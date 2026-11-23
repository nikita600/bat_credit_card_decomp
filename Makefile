# Byte-matching build of the main EXE and the overlays from splat-generated asm.
# Run from WSL / Linux. Needs: sudo apt install binutils-mipsel-linux-gnu
# Generate asm first with tools/split_all.sh (needs your own disc files, see README).
#
#   make check          build everything and compare with the originals
#   make check-ovl2     one module only (main, ovl1, ovl2, ovl5, ovl6)

CROSS    := mipsel-linux-gnu-
AS       := $(CROSS)as
LD       := $(CROSS)ld
OBJCOPY  := $(CROSS)objcopy

ASFLAGS  := -EL -march=r3000 -mabi=32 -no-pad-sections -G0 -Iinclude -I.

MODULES  := main ovl1 ovl2 ovl3 ovl4 ovl5 ovl6
ORIG_main := disc/file_system/SLUS_003.93
ORIG_ovl1 := disc/file_system/MISC/OVERLAY1.OVL
ORIG_ovl2 := disc/file_system/MISC/OVERLAY2.OVL
ORIG_ovl3 := disc/file_system/MISC/OVERLAY3.OVL
ORIG_ovl4 := disc/file_system/MISC/OVERLAY4.OVL
ORIG_ovl5 := disc/file_system/MISC/OVERLAY5.OVL
ORIG_ovl6 := disc/file_system/MISC/OVERLAY6.OVL

.PHONY: all check $(MODULES:%=check-%)
all: $(MODULES:%=build/%.bin)
check: $(MODULES:%=check-%)

build/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

build/%.o: %.bin
	@mkdir -p $(dir $@)
	$(LD) -r -b binary -EL -o $@ $<

# splat pads every segment to 16 bytes; our segments are not 16-byte aligned, so strip the padding.
build/%_nopad.ld: build/%.ld
	sed -e '/= ALIGN(/d' $< > $@

# Optional: real PsyQ objects built from your own copy of the libraries in psyq/lib/*.LIB.
# Without them the psyq_* segments of the main EXE are built from the splat asm.
ifneq ($(wildcard psyq/lib/*.LIB),)
PSYQ_SKIP_main := build/asm/main/psyq_%.o
PSYQ_DEP_main  := build/psyq.stamp
PSYQ_LD_main   := -T build/psyq_syms.ld
endif

build/psyq.stamp: tools/psyq_objs.py config/main.yaml $(wildcard psyq/lib/*.LIB) $(ORIG_main)
	@mkdir -p build
	python3 tools/psyq_objs.py $(ORIG_main) psyq/lib
	@touch $@

# $(1) = module name
define MODULE_RULES
$(1)_OBJS := $$(filter-out $$(PSYQ_SKIP_$(1)),$$(patsubst %.s,build/%.o,$$(shell find asm/$(1) -name '*.s'))) \
             $$(patsubst %.bin,build/%.o,$$(shell find assets/$(1) -name '*.bin' 2>/dev/null))

build/$(1).elf: $$($(1)_OBJS) build/$(1)_nopad.ld $$(PSYQ_DEP_$(1))
	$(LD) -EL -T build/$(1)_nopad.ld $$(PSYQ_LD_$(1)) -T build/$(1)_undefined_syms_auto.txt -T build/$(1)_undefined_funcs_auto.txt -Map build/$(1).map -o $$@

build/$(1).bin: build/$(1).elf
	$(OBJCOPY) -O binary $$< $$@

check-$(1): build/$(1).bin
	@cmp $$< $$(ORIG_$(1)) && echo "OK   $(1): matches the original byte for byte" || (echo "FAIL $(1)"; false)
endef
$(foreach m,$(MODULES),$(eval $(call MODULE_RULES,$(m))))

# Behaviour-equivalent C reimplementation (src/reimpl/*.c) written over the matching asm build.
# Not byte-identical to the original; see tools/reimpl_build.py.
.PHONY: reimpl
reimpl: build/main.bin
	python3 tools/reimpl_build.py

# Same for one overlay (ovl1 ... ovl6): src/reimpl/<ovl>/*.c over build/<ovl>.bin -> build/<ovl>_reimpl.bin.
.PHONY: $(MODULES:%=reimpl-%)
$(filter-out reimpl-main,$(MODULES:%=reimpl-%)): reimpl-%: build/%.bin
	python3 tools/reimpl_build.py $*

# The disc files share overflow code loaded by the main executable.
.PHONY: reimpl-files
reimpl-files: $(MODULES:%=build/%.bin)
	python3 tools/build_ps1_files.py
