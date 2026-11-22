# PC (hosted) build. Run from the repository root with the MSYS2 mingw32 toolchain:
#   C:\msys64\mingw32\bin\mingw32-make.exe -f platform/pc/Makefile
# Needs your own game files in disc/ at run time (not at build time). Output: build/pc/batman.exe
CC      ?= gcc
WINDRES ?= windres
CFLAGS  := -O1 -g -w -DPLATFORM_PC -Iinclude $(shell sdl2-config --cflags) -fno-strict-aliasing -MMD -MP -std=gnu99 -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-int -Wno-error=return-mismatch
# the game variables are symbols inside the typed data objects Data<module> (src/data/layout_<module>.c / .ld, tools/codegen/gen_layout.py);
# the PS1 RAM window (heap, load areas) is still mapped at its address until step 2 of docs/pc_port/pc_port_plan.md
LDFLAGS += -Wl,--disable-dynamicbase -Wl,--large-address-aware   # fixed image base: the crash window resolves addresses with addr2line; LAA only for the lowmem mirror at 0x80000000 (platform/pc/lowmem.c)
OUT     := build/pc
SRCS    := $(shell find src -name '*.c') $(wildcard platform/pc/*.c)
OBJS    := $(patsubst %.c,$(OUT)/%.o,$(SRCS))
RESOURCE := $(OUT)/platform/pc/resources.o

LAYOUT_LD := $(wildcard src/data/layout_*.ld) $(wildcard src/state/*.ld)
EXE     ?= $(OUT)/batman.exe
$(EXE): $(OBJS) $(RESOURCE) $(LAYOUT_LD)
	$(CC) -o $@ $(OBJS) $(RESOURCE) $(LAYOUT_LD) -lm $(LDFLAGS) $(shell sdl2-config --libs)

$(RESOURCE): platform/pc/resources.rc platform/pc/resources.h platform/pc/bat-credit-card.ico
	@mkdir -p $(dir $@)
	$(WINDRES) -I platform/pc -i $< -o $@

$(OUT)/src/reimpl/core/main.o: src/reimpl/core/main.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Dmain=GameMain -c $< -o $@

# the software GPU / GTE are the hot spots
$(OUT)/platform/pc/gpu.o $(OUT)/platform/pc/gte.o: CFLAGS += -O3

$(OUT)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OUT)

-include $(OBJS:.o=.d)
