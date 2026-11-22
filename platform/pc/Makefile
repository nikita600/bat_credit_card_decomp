# PC (hosted) build. Run from the repository root with the MSYS2 mingw32 toolchain:
#   C:\msys64\mingw32\bin\mingw32-make.exe -f platform/pc/Makefile
# Needs your own game files in disc/ at run time (not at build time). Output: build/pc/batman.exe
CC      ?= gcc
WINDRES ?= windres
CFLAGS  := -O1 -g -w -DPLATFORM_PC -Iinclude $(shell sdl2-config --cflags) -fno-strict-aliasing -MMD -MP -std=gnu99 -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-int -Wno-error=return-mismatch
# the game variables are symbols inside the typed data objects Data<module> (src/data/layout_<module>.c / .ld, tools/codegen/gen_layout.py);
# the PS1 RAM window (heap, load areas) is still mapped at its address until step 2 of docs/pc_port/pc_port_plan.md
LDFLAGS += -Wl,--disable-dynamicbase -Wl,--large-address-aware   # fixed image base: the crash window resolves addresses with addr2line; LAA only for the lowmem mirror at 0x80000000 (platform/pc/src/runtime/lowmem.c)
OUT     := build/pc
PC_SRC  := platform/pc/src
PC_RES  := platform/pc/resources
SRCS    := $(shell find src -name '*.c') $(sort $(shell find $(PC_SRC) -name '*.c'))
OBJS    := $(patsubst %.c,$(OUT)/%.o,$(SRCS))
RESOURCE := $(OUT)/$(PC_RES)/resources.o

LAYOUT_LD := $(wildcard src/data/layout_*.ld) $(wildcard src/state/*.ld)
EXE     ?= $(OUT)/batman.exe
$(EXE): $(OBJS) $(RESOURCE) $(LAYOUT_LD)
	$(CC) -o $@ $(OBJS) $(RESOURCE) $(LAYOUT_LD) -lm $(LDFLAGS) $(shell sdl2-config --libs)

$(RESOURCE): $(PC_RES)/resources.rc $(PC_RES)/resources.h $(PC_RES)/bat-credit-card.ico
	@mkdir -p $(dir $@)
	$(WINDRES) -I $(PC_RES) -i $< -o $@

$(OUT)/src/reimpl/core/main.o: src/reimpl/core/main.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Dmain=GameMain -c $< -o $@

# the software GPU / GTE are the hot spots
$(OUT)/$(PC_SRC)/graphics/gpu.o $(OUT)/$(PC_SRC)/graphics/gte.o: CFLAGS += -O3
$(OUT)/$(PC_SRC)/graphics/window_icon.o: CFLAGS += -I$(PC_RES)

$(OUT)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OUT)

-include $(OBJS:.o=.d)
