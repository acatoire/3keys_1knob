# ===================================================================================
# Mythic Keys firmware, CH552. After Stefan Wagner's MacroPad Mini Makefile (2023,
# https://github.com/wagiminator).
# Type "make help" in the command line.
# ===================================================================================
#
# Sources in src/, everything built in build/: the firmware is build/3keys_1knob.bin.
# The hardware check firmware (src/check/, docs/hardware-check.md) is build/check.bin.
# It is not committed: CI keeps it with each run, and a tag v* publishes it as a
# GitHub release (.github/workflows/release.yml).

# Input and Output File Names
TARGET     = 3keys_1knob
SRC        = src
BUILD      = build
OBJ        = $(BUILD)/obj
MAIN       = $(SRC)/$(TARGET).c
CHECK      = check
CHECK_SRC  = $(SRC)/check
CHECK_OBJ  = $(BUILD)/obj-check
VERSION   ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo dev)

# Microcontroller Settings
FREQ_SYS   = 16000000
XRAM_SIZE  = 0x0300
XRAM_LOC   = 0x0100
CODE_SIZE  = 0x3800

# Toolchain. macOS has no GNU objcopy: Homebrew's binutils is used when installed.
CC         = sdcc
OBJCOPY   ?= $(firstword $(wildcard /opt/homebrew/opt/binutils/bin/objcopy /usr/local/opt/binutils/bin/objcopy) objcopy)
PACK_HEX   = packihx
WCHISP    ?= $(if $(wildcard .venv/bin/python),.venv/bin/python,python3) tools/chprog.py

# Compiler Flags
CFLAGS  = -mmcs51 --model-small --no-xinit-opt
CFLAGS += --xram-size $(XRAM_SIZE) --xram-loc $(XRAM_LOC) --code-size $(CODE_SIZE)
CFLAGS += -I$(SRC) -DFREQ_SYS=$(FREQ_SYS)
CFILES  = $(MAIN) $(filter-out $(MAIN),$(wildcard $(SRC)/*.c))   # main first: SDCC links it first
RFILES  = $(patsubst $(SRC)/%.c,$(OBJ)/%.rel,$(CFILES))

# The check firmware: its own main first, then the shared code of src/ (USB, LEDs, boot)
CHECK_MAIN   = $(CHECK_SRC)/$(CHECK).c
CHECK_CFILES = $(CHECK_MAIN) $(filter-out $(CHECK_MAIN),$(wildcard $(CHECK_SRC)/*.c)) \
               $(filter-out $(MAIN),$(wildcard $(SRC)/*.c))
CHECK_RFILES = $(addprefix $(CHECK_OBJ)/,$(notdir $(CHECK_CFILES:.c=.rel)))
CHECK_CFLAGS = $(CFLAGS) -I$(CHECK_SRC) -DMK_CHECK -DCHK_VERSION=\"$(VERSION)\"

# Symbolic Targets
help:
	@echo "Use the following commands:"
	@echo "make bin     build $(BUILD)/$(TARGET).bin"
	@echo "make hex     build $(BUILD)/$(TARGET).hex"
	@echo "make all     build both"
	@echo "make check   build $(BUILD)/$(CHECK).bin, the hardware check firmware"
	@echo "make flash-check   build and upload it"
	@echo "make flash   build and upload $(BUILD)/$(TARGET).bin to the pad (bootloader mode)"
	@echo "make test    run the unit tests on this computer"
	@echo "make clean   remove the build files"

$(OBJ)/%.rel : $(SRC)/%.c $(wildcard $(SRC)/*.h)
	@mkdir -p $(OBJ)
	@echo "Compiling $< ..."
	@$(CC) -c $(CFLAGS) $< -o $@

$(OBJ)/$(TARGET).ihx: $(RFILES)
	@echo "Building $(TARGET).ihx ..."
	@$(CC) $(RFILES) $(CFLAGS) -o $@

$(BUILD)/$(TARGET).hex: $(OBJ)/$(TARGET).ihx
	@echo "Building $@ ..."
	@$(PACK_HEX) $< > $@

$(BUILD)/$(TARGET).bin: $(OBJ)/$(TARGET).ihx
	@echo "Building $@ ..."
	@$(OBJCOPY) -I ihex -O binary $< $@

# The check firmware
$(CHECK_OBJ)/%.rel : $(CHECK_SRC)/%.c $(wildcard $(CHECK_SRC)/*.h) $(wildcard $(SRC)/*.h)
	@mkdir -p $(CHECK_OBJ)
	@echo "Compiling $< (check) ..."
	@$(CC) -c $(CHECK_CFLAGS) $< -o $@

$(CHECK_OBJ)/%.rel : $(SRC)/%.c $(wildcard $(SRC)/*.h)
	@mkdir -p $(CHECK_OBJ)
	@echo "Compiling $< (check) ..."
	@$(CC) -c $(CHECK_CFLAGS) $< -o $@

$(CHECK_OBJ)/$(CHECK).ihx: $(CHECK_RFILES)
	@echo "Building $(CHECK).ihx ..."
	@$(CC) $(CHECK_RFILES) $(CHECK_CFLAGS) -o $@

$(BUILD)/$(CHECK).bin: $(CHECK_OBJ)/$(CHECK).ihx
	@echo "Building $@ ..."
	@$(OBJCOPY) -I ihex -O binary $< $@
	@echo "CHECK FLASH: $(shell awk '$$1 == "ROM/EPROM/FLASH" {print $$4}' $(CHECK_OBJ)/$(CHECK).mem 2>/dev/null) bytes"

check: $(BUILD)/$(CHECK).bin

flash-check: check
	@echo "Uploading the check firmware to CH55x ..."
	@$(WCHISP) $(BUILD)/$(CHECK).bin

bin: $(BUILD)/$(TARGET).bin size

hex: $(BUILD)/$(TARGET).hex size

all: bin hex check

flash: bin
	@echo "Uploading to CH55x ..."
	@$(WCHISP) $(BUILD)/$(TARGET).bin

install: flash

test:
	@tests/run.sh

size: $(OBJ)/$(TARGET).ihx
	@echo "------------------"
	@echo "FLASH: $(shell awk '$$1 == "ROM/EPROM/FLASH"      {print $$4}' $(OBJ)/$(TARGET).mem) bytes"
	@echo "IRAM:  $(shell awk '$$1 == "Stack"           {print 248-$$10}' $(OBJ)/$(TARGET).mem) bytes"
	@echo "XRAM:  $(shell awk '$$1 == "EXTERNAL" {print $(XRAM_LOC)+$$5}' $(OBJ)/$(TARGET).mem) bytes"
	@echo "------------------"

clean:
	@echo "Cleaning all up ..."
	@rm -rf $(OBJ) $(CHECK_OBJ) $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex $(BUILD)/$(CHECK).bin

.PHONY: help bin hex all check flash flash-check install test size clean
