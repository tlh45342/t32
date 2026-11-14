# libt32vm
#
# Canonical host-native T32 virtual-machine core.
#
# Builds:
#   lib/libt32vm.a
#
# This project owns the T32 CPU, RAM, display MMIO, disk MMIO,
# keyboard MMIO, and platform-control MMIO implementation.

PROJECT := libt32vm

SRC_DIR   := src
INC_DIR   := include
BUILD_DIR := build
LIB_DIR   := lib
TEST_DIR  := tests

ifeq ($(OS),Windows_NT)
	CC := gcc
	AR := ar
	EXEEXT := .exe

	PREFIX ?= $(USERPROFILE)/.local
	LIBDIR ?= $(PREFIX)/lib
	INCLUDEDIR ?= $(PREFIX)/include

	MKDIR_P = if exist "$(subst /,\,$1)" (echo directory exists>NUL) else (mkdir "$(subst /,\,$1)")
	RM_RF = if exist "$(subst /,\,$1)" rmdir /S /Q "$(subst /,\,$1)"
	COPY_FILE = copy /Y "$(subst /,\,$1)" "$(subst /,\,$2)" >NUL
else
	CC ?= cc
	AR ?= ar
	EXEEXT :=

	PREFIX ?= $(HOME)/.local
	LIBDIR ?= $(PREFIX)/lib
	INCLUDEDIR ?= $(PREFIX)/include

	MKDIR_P = mkdir -p "$1"
	RM_RF = rm -rf "$1"
	COPY_FILE = cp -f "$1" "$2"
endif

CPPFLAGS ?= -I$(INC_DIR) -I$(INCLUDEDIR)
ifneq ($(OS),Windows_NT)
	CPPFLAGS += -D_POSIX_C_SOURCE=200809L
endif

CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

LIBT32VM := $(LIB_DIR)/libt32vm.a
CORE_OBJECT := $(BUILD_DIR)/t32.o
TEST_BIN := $(BUILD_DIR)/test_libt32vm$(EXEEXT)
NET_TEST_BIN := $(BUILD_DIR)/test_network$(EXEEXT)
NET_MULTI_TEST_BIN := $(BUILD_DIR)/test_network_multi$(EXEEXT)
SOCKLIBS :=
ifeq ($(OS),Windows_NT)
SOCKLIBS := -lws2_32
endif
VDISK_LIB := $(LIBDIR)/libvdisk.a
SY_LIB := $(LIBDIR)/libsy.a

.PHONY: all test test-network test-network-multi install clean rebuild

all: $(LIBT32VM)

$(LIBT32VM): $(CORE_OBJECT)
	@$(call MKDIR_P,$(LIB_DIR))
	$(AR) rcs $@ $^

$(CORE_OBJECT): $(SRC_DIR)/t32.c $(INC_DIR)/t32.h $(INC_DIR)/t32_opcodes.h
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_DIR)/test_libt32vm.c $(LIBT32VM)
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBT32VM) $(VDISK_LIB) $(SY_LIB) $(SOCKLIBS) -o $@

test: $(TEST_BIN)
	"$(TEST_BIN)"

$(NET_TEST_BIN): $(TEST_DIR)/test_network.c $(LIBT32VM)
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBT32VM) $(VDISK_LIB) $(SY_LIB) $(SOCKLIBS) -o $@

test-network: $(NET_TEST_BIN)
	"$(NET_TEST_BIN)" $(SY_HOST)

$(NET_MULTI_TEST_BIN): $(TEST_DIR)/test_network_multi.c $(LIBT32VM)
	@$(call MKDIR_P,$(BUILD_DIR))
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBT32VM) $(VDISK_LIB) $(SY_LIB) $(SOCKLIBS) -o $@

test-network-multi: $(NET_MULTI_TEST_BIN)
	"$(NET_MULTI_TEST_BIN)" $(SY_HOST)

install:
	@$(call MKDIR_P,$(LIBDIR))
	@$(call MKDIR_P,$(INCLUDEDIR))
	@$(call COPY_FILE,$(LIBT32VM),$(LIBDIR)/libt32vm.a)
	@$(call COPY_FILE,$(INC_DIR)/t32.h,$(INCLUDEDIR)/t32.h)
	@$(call COPY_FILE,$(INC_DIR)/t32_opcodes.h,$(INCLUDEDIR)/t32_opcodes.h)
	@echo Installed libt32vm.a to $(LIBDIR)
	@echo Installed libt32vm headers to $(INCLUDEDIR)

clean:
	@$(call RM_RF,$(BUILD_DIR))
	@$(call RM_RF,$(LIB_DIR))

rebuild: clean all
