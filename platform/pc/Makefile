# PC build. Run from the repository root with matching MSYS2 MinGW and SDL2.
# ARCH=x86 outputs build/pc/batman.exe; ARCH=x64 outputs build/pc64/batman.exe.
# The user's game files are needed at run time.
.DELETE_ON_ERROR:
ARCH    ?= x86
CC      ?= gcc
WINDRES ?= windres
SDL_CFLAGS ?= $(shell sdl2-config --cflags)
SDL_LIBS   ?= $(shell sdl2-config --libs)
CFLAGS  := -O1 -g -w -DPLATFORM_PC -Iinclude $(SDL_CFLAGS) -fno-strict-aliasing -MMD -MP -std=gnu99 -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-int -Wno-error=return-mismatch
# Layout aliases and game pointers require a fixed, low image base.
LDFLAGS += -Wl,--image-base,0x400000,--disable-dynamicbase
OUT     := build/pc
PC_SRC  := platform/pc/src
PC_RES  := platform/pc/resources
SRCS    := $(shell find src -name '*.c') $(sort $(shell find $(PC_SRC) -name '*.c'))
LAYOUT_LD := $(wildcard src/data/objects_*.ld) $(wildcard src/state/*.ld)
ifeq ($(ARCH),x64)
OUT := build/pc64
CFLAGS += -DPTR32_HANDLES
LDFLAGS += -Wl,--disable-high-entropy-va
# The checked-in linker fragments use the 32-bit MinGW C symbol prefix.
LAYOUT_LD := $(addprefix $(OUT)/,$(LAYOUT_LD))
else ifeq ($(ARCH),x86)
# The x86 low-memory mirror is at 0x80000000.
LDFLAGS += -Wl,--large-address-aware
else
$(error Unsupported ARCH '$(ARCH)'; use x86 or x64)
endif

OBJS    := $(patsubst %.c,$(OUT)/%.o,$(SRCS))
RESOURCE := $(OUT)/$(PC_RES)/resources.o
EXE     ?= $(OUT)/batman.exe
$(EXE): $(OBJS) $(RESOURCE) $(LAYOUT_LD) platform/pc/Makefile
	$(CC) -o $@ $(OBJS) $(RESOURCE) $(LAYOUT_LD) -lm $(LDFLAGS) $(SDL_LIBS)

$(OUT)/%.ld: %.ld platform/pc/Makefile
	@mkdir -p $(dir $@)
	sed -e 's/^_//' -e 's/= _/= /' $< > $@

$(RESOURCE): $(PC_RES)/resources.rc $(PC_RES)/resources.h $(PC_RES)/bat-credit-card.ico
	@mkdir -p $(dir $@)
	$(WINDRES) -I $(PC_RES) -i $< -o $@

$(OUT)/src/reimpl/main.o: src/reimpl/main.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Dmain=GameMain -c $< -o $@

# the software GPU / GTE are the hot spots
$(OUT)/$(PC_SRC)/graphics/gpu.o $(OUT)/$(PC_SRC)/graphics/gte.o: CFLAGS += -O3
$(OUT)/$(PC_SRC)/graphics/window_icon.o: CFLAGS += -I$(PC_RES)

ifeq ($(ARCH),x64)
# Use the same floating-point precision as x86 in the movie decoder.
$(OUT)/$(PC_SRC)/media/mdec_core.o: CFLAGS += -mfpmath=387
$(OUT)/$(PC_SRC)/media/mdec_core.o: platform/pc/Makefile
endif

$(OUT)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OUT)

-include $(OBJS:.o=.d)
