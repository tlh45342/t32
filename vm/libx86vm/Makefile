# libx86vm - x86 VM core static library
#
# First migration layer: keep the proven CPU/VM/disassembler/util sources in
# the legacy src tree while giving x86-run and future x86-runx/x86-node one
# common core library to link against.

PROJECT := libx86vm

ROOT       := ../..
LEGACY_SRC := $(ROOT)/src
BUILD_DIR  := build
LIB_DIR    := lib

ifeq ($(OS),Windows_NT)
	CC := gcc
	AR := ar
	EXEEXT := .exe

	PREFIX ?= $(USERPROFILE)/.local
	LIBDIR ?= $(PREFIX)/lib

	MKDIR_P = if not exist "$(subst /,\,$1)" mkdir "$(subst /,\,$1)"
	RM_RF = if exist "$(subst /,\,$1)" rmdir /S /Q "$(subst /,\,$1)"
	COPY_FILE = copy /Y "$(subst /,\,$1)" "$(subst /,\,$2)" >NUL
else
	CC ?= cc
	AR ?= ar
	EXEEXT :=

	PREFIX ?= $(HOME)/.local
	LIBDIR ?= $(PREFIX)/lib

	MKDIR_P = mkdir -p "$1"
	RM_RF = rm -rf "$1"
	COPY_FILE = cp -f "$1" "$2"
endif

VDISK_PREFIX ?= $(PREFIX)
VDISK_INCLUDEDIR ?= $(VDISK_PREFIX)/include

CPPFLAGS ?= -I$(LEGACY_SRC) -I$(LEGACY_SRC)/include -I$(VDISK_INCLUDEDIR)
ifneq ($(OS),Windows_NT)
CPPFLAGS += -D_POSIX_C_SOURCE=200809L
endif
CFLAGS ?= -std=c11 -Wall -Wextra -O2
CFLAGS += -DX64VM_TRACE=1

CPU_SRC    := $(wildcard $(LEGACY_SRC)/cpu/*.c)
VM_SRC     := $(wildcard $(LEGACY_SRC)/vm/*.c)
UTIL_SRC   := $(wildcard $(LEGACY_SRC)/util/*.c)
DISASM_SRC := $(wildcard $(LEGACY_SRC)/disasm/*.c)

CPU_OBJ    := $(patsubst $(LEGACY_SRC)/cpu/%.c,$(BUILD_DIR)/cpu/%.o,$(CPU_SRC))
VM_OBJ     := $(patsubst $(LEGACY_SRC)/vm/%.c,$(BUILD_DIR)/vm/%.o,$(VM_SRC))
UTIL_OBJ   := $(patsubst $(LEGACY_SRC)/util/%.c,$(BUILD_DIR)/util/%.o,$(UTIL_SRC))
DISASM_OBJ := $(patsubst $(LEGACY_SRC)/disasm/%.c,$(BUILD_DIR)/disasm/%.o,$(DISASM_SRC))

OBJECTS := $(CPU_OBJ) $(VM_OBJ) $(UTIL_OBJ) $(DISASM_OBJ)
LIBX86VM := $(LIB_DIR)/libx86vm.a

.PHONY: all install clean rebuild info

all: $(LIBX86VM)

info:
	@echo Project: $(PROJECT)
	@echo Legacy source root: $(LEGACY_SRC)
	@echo CPU sources: $(words $(CPU_SRC))
	@echo VM sources: $(words $(VM_SRC))
	@echo UTIL sources: $(words $(UTIL_SRC))
	@echo DISASM sources: $(words $(DISASM_SRC))
	@echo Library: $(LIBX86VM)

$(LIBX86VM): $(OBJECTS)
	@$(call MKDIR_P,$(LIB_DIR))
	$(AR) rcs $@ $^
	@echo Built $(LIBX86VM)

$(BUILD_DIR)/cpu/%.o: $(LEGACY_SRC)/cpu/%.c
	@$(call MKDIR_P,$(BUILD_DIR)/cpu)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/vm/%.o: $(LEGACY_SRC)/vm/%.c
	@$(call MKDIR_P,$(BUILD_DIR)/vm)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/util/%.o: $(LEGACY_SRC)/util/%.c
	@$(call MKDIR_P,$(BUILD_DIR)/util)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/disasm/%.o: $(LEGACY_SRC)/disasm/%.c
	@$(call MKDIR_P,$(BUILD_DIR)/disasm)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

install: $(LIBX86VM)
	@$(call MKDIR_P,$(LIBDIR))
	@$(call COPY_FILE,$(LIBX86VM),$(LIBDIR)/libx86vm.a)
	@echo Installed libx86vm.a to $(LIBDIR)

clean:
	@$(call RM_RF,$(BUILD_DIR))
	@$(call RM_RF,$(LIB_DIR))

rebuild: clean all
