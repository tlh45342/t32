T32_AS ?= t32-as
TARGET := bios.bin
SOURCE := bios.s
BUILD_DIR := build
BIOS_HDR := $(BUILD_DIR)/default_bios.h
BIOS_GEN := tools/embed_bios.py

ifeq ($(OS),Windows_NT)
	EXEEXT := .exe
	PYTHON ?= python
	RM_FILE = if exist "$(subst /,\,$1)" del /Q "$(subst /,\,$1)"
	RM_DIR = if exist "$(subst /,\,$1)" rmdir /S /Q "$(subst /,\,$1)"
	MKDIR_P = if not exist "$(subst /,\,$1)" mkdir "$(subst /,\,$1)"
else
	EXEEXT :=
	PYTHON ?= python3
	RM_FILE = rm -f "$1"
	RM_DIR = rm -rf "$1"
	MKDIR_P = mkdir -p "$1"
endif

RUNNER ?= ../../vm/t32-run/bin/t32-run$(EXEEXT)
DISK_TOOL ?= flatdisk
BOOT_IMAGE := ../boot/boot.bin
NEXT_IMAGE := ../stage3/next.bin
HELLO_IMAGE := ../apps/hello/hello.bin
SUBMAKE := $(MAKE) --no-print-directory

.PHONY: all headers test clean

all: $(TARGET) headers

$(TARGET): $(SOURCE)
	$(T32_AS) -f bin $(SOURCE) -o $(TARGET)

headers: $(BIOS_HDR)

$(BUILD_DIR):
	@$(call MKDIR_P,$(BUILD_DIR))

$(BIOS_HDR): $(TARGET) $(BIOS_GEN) | $(BUILD_DIR)
	$(PYTHON) "$(BIOS_GEN)" "$(TARGET)" "$(BIOS_HDR)"

test: all
	$(SUBMAKE) -C ../boot
	$(SUBMAKE) -C ../stage3
	$(SUBMAKE) -C ../apps/hello
	$(SUBMAKE) -C ../../vm/t32-run
	$(PYTHON) tests/run_tests.py "$(RUNNER)" "$(TARGET)" "$(BOOT_IMAGE)" "$(NEXT_IMAGE)" "$(HELLO_IMAGE)" "$(DISK_TOOL)"

clean:
	@$(call RM_FILE,$(TARGET))
	@$(call RM_DIR,$(BUILD_DIR))
