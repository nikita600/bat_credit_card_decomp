# Build the main executable from splat-generated asm (byte-matching target).
# Run from WSL / Linux. Needs: sudo apt install binutils-mipsel-linux-gnu
# The original EXE (disc/file_system/SLUS_003.93) is only used by splat and `make check`.

CROSS    := mipsel-linux-gnu-
AS       := $(CROSS)as
LD       := $(CROSS)ld
OBJCOPY  := $(CROSS)objcopy

BASENAME := bnr
TARGET   := build/$(BASENAME).exe
ELF      := build/$(BASENAME).elf
LDSCRIPT := build/$(BASENAME)_nopad.ld
ORIG     := disc/file_system/SLUS_003.93

ASFLAGS  := -EL -march=r3000 -mabi=32 -no-pad-sections -G0 -Iinclude -I.

ASM_SRCS := $(shell find asm -name '*.s')
ASM_OBJS := $(ASM_SRCS:%.s=build/%.o)
BIN_SRCS := $(shell find assets -name '*.bin')
BIN_OBJS := $(BIN_SRCS:%.bin=build/%.o)

.PHONY: all check clean
all: $(TARGET)

build/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

build/%.o: %.bin
	@mkdir -p $(dir $@)
	$(LD) -r -b binary -EL -o $@ $<

$(ELF): $(ASM_OBJS) $(BIN_OBJS) $(LDSCRIPT)
	$(LD) -EL -T $(LDSCRIPT) -T build/undefined_syms_auto.txt -T build/undefined_funcs_auto.txt -Map $(ELF:.elf=.map) -o $@

$(TARGET): $(ELF)
	$(OBJCOPY) -O binary $< $@

check: $(TARGET)
	@cmp $(TARGET) $(ORIG) && echo "OK: $(TARGET) matches the original byte for byte" || (echo MISMATCH; sha1sum $(TARGET) $(ORIG); false)

clean:
	rm -rf build/asm build/assets $(ELF) $(TARGET)

# splat pads every segment to 16 bytes; our segments are not 16-byte aligned, so strip the padding.
$(LDSCRIPT): build/$(BASENAME).ld
	sed -e '/= ALIGN(/d' $< > $@
