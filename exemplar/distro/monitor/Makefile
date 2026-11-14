# T32 Monitor exemplar distro
FLATDISK ?= flatdisk
GUPPY    ?= guppy
BUILD   := build
IMAGE   := $(BUILD)/monitor.img
DISK2   := $(BUILD)/disk2.img
EXT2    := $(BUILD)/ext2.img
EXT2_INDIRECT := $(BUILD)/ext2-indirect.img
GPT_EXT2 := $(BUILD)/gpt-ext2.img
BOOT    := ../../../firmware/boot/boot.bin
MONITOR := ../../../firmware/monitor/monitor.bin
KERNEL  := kernel/kernel.bin

ifeq ($(OS),Windows_NT)
	PYTHON ?= python
	EXEEXT := .exe
	MKDIR_BUILD = if not exist "$(BUILD)" mkdir "$(BUILD)"
	RM_BUILD = if exist "$(BUILD)" rmdir /S /Q "$(BUILD)"
else
	PYTHON ?= python3
	EXEEXT :=
	MKDIR_BUILD = mkdir -p "$(BUILD)"
	RM_BUILD = rm -rf "$(BUILD)"
endif

T32_RUN ?= ../../../vm/t32-run/bin/t32-run$(EXEEXT)

.PHONY: all image firmware test test-ext2 test-bios-ext2 test-bios-ext2-hardening test-bios-gpt-ext2 run info clean

all: image
image: $(IMAGE) $(DISK2) $(EXT2)

$(BUILD):
	@$(MKDIR_BUILD)

firmware:
	$(MAKE) --no-print-directory -C kernel
	$(MAKE) --no-print-directory -C ../../../firmware/boot
	$(MAKE) --no-print-directory -C ../../../firmware/monitor

$(IMAGE): firmware disk.script | $(BUILD)
	$(FLATDISK) do disk.script
	@echo Built T32 Monitor distro image: $(IMAGE)

$(DISK2): disk2.script fixtures/disk2-lba0.bin fixtures/disk2-lba1.bin fixtures/disk2-lba7.bin fixtures/disk2-lba100.bin | $(BUILD)
	$(GUPPY) < disk2.script
	@echo Built T32 raw DISK1 regression fixture: $(DISK2)

$(EXT2): firmware ext2.script | $(BUILD)
	$(GUPPY) < ext2.script
	@echo Built T32 EXT2 boot-path fixture: $(EXT2)

$(EXT2_INDIRECT): hardkernel/kernel-large.bin ext2-indirect.script | $(BUILD)
	$(GUPPY) < ext2-indirect.script
	@echo Built T32 EXT2 single-indirect fixture: $(EXT2_INDIRECT)

$(GPT_EXT2): hardkernel/kernel-large.bin gpt-ext2.script | $(BUILD)
	$(GUPPY) < gpt-ext2.script
	@echo Built T32 GPT + EXT2 boot fixture: $(GPT_EXT2)

hardkernel/kernel-large.bin:
	$(MAKE) --no-print-directory -C hardkernel

test: $(IMAGE) $(DISK2)
	$(PYTHON) tests/run_tests.py "$(T32_RUN)" "$(IMAGE)" "$(DISK2)"

test-ext2: $(IMAGE) $(EXT2)
	$(PYTHON) tests/run_ext2_tests.py "$(T32_RUN)" "$(IMAGE)" "$(EXT2)"

test-bios-ext2: $(EXT2)
	$(PYTHON) tests/run_bios_ext2_tests.py "$(T32_RUN)" "$(EXT2)"

test-bios-ext2-hardening: $(IMAGE) $(EXT2_INDIRECT)
	$(PYTHON) tests/run_bios_ext2_hardening_tests.py "$(T32_RUN)" "$(EXT2_INDIRECT)" "$(IMAGE)"

test-bios-gpt-ext2: $(GPT_EXT2) $(EXT2_INDIRECT)
	$(PYTHON) tests/run_bios_gpt_ext2_tests.py "$(T32_RUN)" "$(GPT_EXT2)" "$(EXT2_INDIRECT)"

run: $(IMAGE) $(EXT2)
	"$(T32_RUN)" --disk0 "$(IMAGE)" --disk1 "$(EXT2)"

info:
	@echo T32 Monitor distro 0.0.5
	@echo Image:  $(IMAGE)
	@echo Disk2:  $(DISK2)
	@echo EXT2:   $(EXT2)
	@echo Format: SIMPLE-FLAT v0.1
	@echo Boot: BIOS to BOOT.BIN to NEXT.BIN ^(monitor.bin^)

clean:
	@$(RM_BUILD)
	$(MAKE) --no-print-directory -C kernel clean
	$(MAKE) --no-print-directory -C hardkernel clean
