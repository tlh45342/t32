# t32-run 0.0.6
#
# Command-line monitor / headless host for T32.
# Canonical VM implementation is owned by ../libt32vm.

PROJECT := t32-run

SRC_DIR   := src
INC_DIR   := include
BUILD_DIR := build
BIN_DIR   := bin
TEST_DIR  := tests

LIBT32VM_DIR := ../libt32vm
LIBT32VM := $(LIBT32VM_DIR)/lib/libt32vm.a
BIOS_DIR := ../../firmware/bios
BIOS_SOURCE := $(BIOS_DIR)/bios.s
BIOS_HDR := $(BIOS_DIR)/build/default_bios.h
BIOS_GEN := $(BIOS_DIR)/tools/embed_bios.py
MACHINE_CONFIG_DIR := ../../tools/machine-config

ifeq ($(OS),Windows_NT)
	CC := gcc
	EXEEXT := .exe

	PREFIX ?= $(USERPROFILE)/.local
	BINDIR ?= $(PREFIX)/bin
	LIBDIR ?= $(PREFIX)/lib

	MKDIR_P = if exist "$(subst /,\,$1)" (echo directory exists>NUL) else (mkdir "$(subst /,\,$1)")
	RM_RF = if exist "$(subst /,\,$1)" rmdir /S /Q "$(subst /,\,$1)"
	SOCKLIBS := -lws2_32
	COPY_FILE = copy /Y "$(subst /,\,$1)" "$(subst /,\,$2)" >NUL
else
	CC ?= cc
	EXEEXT :=

	PREFIX ?= $(HOME)/.local
	BINDIR ?= $(PREFIX)/bin
	LIBDIR ?= $(PREFIX)/lib

	MKDIR_P = mkdir -p "$1"
	RM_RF = rm -rf "$1"
	SOCKLIBS :=
	COPY_FILE = cp -f "$1" "$2"
endif

CPPFLAGS ?= -I$(LIBT32VM_DIR)/include -I$(INC_DIR) -I$(BIOS_DIR)/build -I$(MACHINE_CONFIG_DIR)
ifneq ($(OS),Windows_NT)
	CPPFLAGS += -D_POSIX_C_SOURCE=200809L
endif

CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2
PYTHON ?= python

T32_RUN := $(BIN_DIR)/t32-run$(EXEEXT)

RUN_OBJECTS := \
	$(BUILD_DIR)/main.o \
	$(BUILD_DIR)/cli.o \
	$(BUILD_DIR)/log.o \
	$(BUILD_DIR)/machine_config.o

.PHONY: all test install clean rebuild

all: $(T32_RUN)

LIBT32VM_INPUTS := $(wildcard $(LIBT32VM_DIR)/src/*.c $(LIBT32VM_DIR)/include/*.h)

$(LIBT32VM): $(LIBT32VM_INPUTS)
	$(MAKE) -C $(LIBT32VM_DIR)

$(BIOS_HDR): $(BIOS_SOURCE) $(BIOS_GEN)
	$(MAKE) -C $(BIOS_DIR) headers

$(T32_RUN): $(LIBT32VM) $(RUN_OBJECTS)
	@$(call MKDIR_P,$(BIN_DIR))
	$(CC) $(RUN_OBJECTS) $(LIBT32VM) "$(LIBDIR)/libvdisk.a" "$(LIBDIR)/libsy.a" $(SOCKLIBS) -o $@

$(BUILD_DIR)/main.o: $(SRC_DIR)/main.c $(BIOS_HDR) $(MACHINE_CONFIG_DIR)/machine_config.h
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/machine_config.o: $(MACHINE_CONFIG_DIR)/machine_config.c $(MACHINE_CONFIG_DIR)/machine_config.h
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(T32_RUN)
	$(PYTHON) $(TEST_DIR)/run_tests.py "$(T32_RUN)"

install:
	@$(call MKDIR_P,$(BINDIR))
	@$(call COPY_FILE,$(T32_RUN),$(BINDIR)/t32-run$(EXEEXT))
	@echo Installed t32-run to $(BINDIR)

clean:
	@$(call RM_RF,$(BUILD_DIR))
	@$(call RM_RF,$(BIN_DIR))
	@$(call RM_RF,$(TEST_DIR)/build)

rebuild: clean all
