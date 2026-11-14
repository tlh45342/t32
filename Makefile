# T32 repository root Makefile
.DEFAULT_GOAL := all

ifeq ($(OS),Windows_NT)
PYTHON ?= python
EXEEXT := .exe
else
PYTHON ?= python3
EXEEXT :=
endif

PERF ?= 0
DEBUG ?= 0
-include config.mk
export PERF DEBUG

# Build the five tools in dependency order. Never recurse into toolchain/
# itself: it has no Makefile.
TOOLS := t32-as t32-ld t32-nm t32-ar t32-cc
# Use the just-built compiler/assembler/linker when building firmware.
ifeq ($(OS),Windows_NT)
export PATH := $(abspath toolchain/t32-as);$(abspath toolchain/t32-ld);$(abspath toolchain/t32-cc);$(PATH)
else
export PATH := $(abspath toolchain/t32-as):$(abspath toolchain/t32-ld):$(abspath toolchain/t32-cc):$(PATH)
endif

.PHONY: all check toolchain toolchain-install runtime firmware vm blackjack \
        test test-blackjack install clean clean-dry-run rebuild \
        config-set show-config help info

all: check toolchain runtime firmware vm
	@$(PYTHON) tools/bump-build.py BUILD
	@echo T32 build complete

check:
	@$(PYTHON) tools/check-env.py

toolchain:
	@$(MAKE) --no-print-directory -C toolchain/t32-as all
	@$(MAKE) --no-print-directory -C toolchain/t32-ld all
	@$(MAKE) --no-print-directory -C toolchain/t32-nm all
	@$(MAKE) --no-print-directory -C toolchain/t32-ar all
	@$(MAKE) --no-print-directory -C toolchain/t32-cc all

toolchain-install: toolchain
	@$(MAKE) --no-print-directory -C toolchain/t32-as install
	@$(MAKE) --no-print-directory -C toolchain/t32-ld install
	@$(MAKE) --no-print-directory -C toolchain/t32-nm install
	@$(MAKE) --no-print-directory -C toolchain/t32-ar install
	@$(MAKE) --no-print-directory -C toolchain/t32-cc install

runtime: toolchain
	@$(MAKE) --no-print-directory -C runtime/crt0 all
	@$(MAKE) --no-print-directory -C runtime/libt32 all

firmware: runtime
	@$(MAKE) --no-print-directory -C firmware/bios all
	@$(MAKE) --no-print-directory -C firmware/boot all
	@$(MAKE) --no-print-directory -C firmware/stage3 all
	@$(MAKE) --no-print-directory -C firmware/monitor all
	@$(MAKE) --no-print-directory -C firmware/apps/hello all
	@$(MAKE) --no-print-directory -C firmware/apps/hello2 all
	@$(MAKE) --no-print-directory -C firmware/apps/sort all
	@$(MAKE) --no-print-directory -C firmware/apps/date all

vm: firmware
	@$(MAKE) --no-print-directory -C vm/libt32vm all
	@$(MAKE) --no-print-directory -C vm/t32-run all
ifeq ($(OS),Windows_NT)
	@$(MAKE) --no-print-directory -C vm/t32-runx all
endif

# Blackjack/T32 is a separately maintained guest distribution.
# Compile the guest without replacing any running VM disk images.
# Explicit 'make -C exemplar/distro/blackjack image' remains the only
# disk-image publication path; stop guest VMs before using it.
blackjack: vm
	@$(MAKE) --no-print-directory -C exemplar/distro/blackjack all

test: all
	@$(MAKE) --no-print-directory -C vm/libt32vm test
	@$(MAKE) --no-print-directory -C vm/t32-run test

test-blackjack: vm
	@$(MAKE) --no-print-directory -C exemplar/distro/blackjack test-cache

install: vm toolchain-install
	@$(MAKE) --no-print-directory -C vm/libt32vm install
	@$(MAKE) --no-print-directory -C vm/t32-run install
ifeq ($(OS),Windows_NT)
	@$(MAKE) --no-print-directory -C vm/t32-runx install
endif

clean:
	@$(PYTHON) tools/clean.py $(if $(filter 1,$(V)),--verbose,)

clean-dry-run:
	@$(PYTHON) tools/clean.py --dry-run $(if $(filter 1,$(V)),--verbose,)

rebuild: clean all

show-config:
	@echo T32 build configuration
	@echo PERF=$(PERF) DEBUG=$(DEBUG)

config-set:
	@$(PYTHON) tools/config-set.py config.mk PERF=$(PERF) DEBUG=$(DEBUG)

help info:
	@echo T32 root targets:
	@echo   make                Build toolchain, runtime, firmware and VM
	@echo   make toolchain      Build the five T32 tools
	@echo   make runtime        Build crt0 and libt32
	@echo   make firmware       Build T32 firmware and examples
	@echo   make vm             Build libt32vm, t32-run and t32-runx
	@echo   make blackjack      Compile Blackjack/T32 guest (no disk replacement)
	@echo   make test-blackjack Run isolated Blackjack/T32 cache regression tests
	@echo   make test           Run VM smoke tests after building
	@echo   make install        Install T32 tools and VM binaries
	@echo   make clean          Clean by subsystem (quiet, safe)
	@echo   make clean V=1      Show component cleanup commands
	@echo   make clean-dry-run  Preview cleanup without deleting files
	@echo   make rebuild        Clean and rebuild
	@echo   make show-config    Show build settings
