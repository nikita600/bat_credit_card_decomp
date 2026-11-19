# PC (hosted) build. Run from the repository root with the MSYS2 mingw32 toolchain:
#   C:\msys64\mingw32\bin\mingw32-make.exe -f platform/pc/Makefile
# Needs your own game files in disc/ at run time (not at build time). Output: build/pc/batman.exe
CC      ?= gcc
CFLAGS  := -O1 -g -w -DPLATFORM_PC -Iinclude -fno-strict-aliasing -MMD -MP -std=gnu99 -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-int -Wno-error=return-mismatch
# MapCellFlagsWords is a view of the map table 2 bytes into OverlayLoadArea (two names for one place; C names carry the target's label prefix)
PFX     := $(shell echo | $(CC) -dM -E - | sed -n 's/^\#define __USER_LABEL_PREFIX__ *//p')
ALIASES := $(shell awk '!/^\#/ && NF==3 {printf "-Wl,--defsym,$(PFX)%s=$(PFX)%s+%s ", $$1, $$2, $$3}' src/data/aliases.txt)
# defsym aliases are absolute symbols (no relocation): the image must load at its preferred base, so ASLR is off
LDFLAGS += $(ALIASES) -Wl,--disable-dynamicbase -Wl,--large-address-aware -Wl,--defsym,$(PFX)MapCellFlagsWords=$(PFX)OverlayLoadArea+2
OUT     := build/pc
SRCS    := $(shell find src -name '*.c') $(wildcard platform/pc/*.c)
OBJS    := $(patsubst %.c,$(OUT)/%.o,$(SRCS))

$(OUT)/batman.exe: $(OBJS)
	$(CC) -o $@ $(OBJS) -lm $(LDFLAGS)

$(OUT)/src/reimpl/core/main.o: src/reimpl/core/main.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Dmain=GameMain -c $< -o $@

$(OUT)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OUT)

-include $(OBJS:.o=.d)
