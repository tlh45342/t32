# t32-runx 0.0.12
#
# Windows-only interactive developer host for T32.
# Canonical VM implementation is owned by ../libt32vm.
# The default BIOS header is generated centrally by firmware/bios.

CC      := gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2
PYTHON  ?= python

COPY_FILE = copy /Y "$(subst /,\,$1)" "$(subst /,\,$2)" >NUL

LIBT32VM_DIR := ../libt32vm
T32_INCLUDE  := $(LIBT32VM_DIR)/include
T32_LIB      := $(LIBT32VM_DIR)/lib/libt32vm.a
VDISK_LIB    := $(USERPROFILE)/.local/lib/libvdisk.a
SY_LIB       := $(USERPROFILE)/.local/lib/libsy.a

BUILD_DIR := build
BIN_DIR   := bin
TARGET    := $(BIN_DIR)/t32-runx.exe
OBJECT    := $(BUILD_DIR)/runx.o
MACHINE_CONFIG_DIR := ../../tools/machine-config
MACHINE_CONFIG_OBJ := $(BUILD_DIR)/machine_config.o
BIOS_DIR  := ../../firmware/bios
BIOS_SOURCE := $(BIOS_DIR)/bios.s
BIOS_HDR    := $(BIOS_DIR)/build/default_bios.h
BIOS_GEN    := $(BIOS_DIR)/tools/embed_bios.py

.PHONY: all clean test test-network-identity install install-force

all: $(TARGET)

LIBT32VM_INPUTS := $(wildcard $(LIBT32VM_DIR)/src/*.c $(LIBT32VM_DIR)/include/*.h)

$(T32_LIB): $(LIBT32VM_INPUTS)
	$(MAKE) -C $(LIBT32VM_DIR)

$(BIOS_HDR): $(BIOS_SOURCE) $(BIOS_GEN)
	$(MAKE) -C $(BIOS_DIR) headers

$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(BIN_DIR):
	@if not exist "$(BIN_DIR)" mkdir "$(BIN_DIR)"

$(OBJECT): src/runx.c $(BIOS_HDR) $(MACHINE_CONFIG_DIR)/machine_config.h | $(BUILD_DIR)
	$(CC) -I"$(T32_INCLUDE)" -I"$(BIOS_DIR)/build" -I"$(MACHINE_CONFIG_DIR)" $(CFLAGS) -c $< -o $@

$(MACHINE_CONFIG_OBJ): $(MACHINE_CONFIG_DIR)/machine_config.c $(MACHINE_CONFIG_DIR)/machine_config.h | $(BUILD_DIR)
	$(CC) -I"$(MACHINE_CONFIG_DIR)" $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJECT) $(MACHINE_CONFIG_OBJ) $(T32_LIB) | $(BIN_DIR)
	$(CC) $(OBJECT) $(MACHINE_CONFIG_OBJ) "$(T32_LIB)" "$(VDISK_LIB)" "$(SY_LIB)" -lws2_32 -mwindows -lgdi32 -luser32 -lcomdlg32 -o $@

test: all
	$(PYTHON) tests/run_tests.py

test-network-identity:
	$(PYTHON) tests/test_network_identity.py

install:
	@if not exist "$(USERPROFILE)\.local\bin" mkdir "$(USERPROFILE)\.local\bin"
	@copy /Y "$(subst /,\,$(TARGET))" "$(USERPROFILE)\.local\bin\t32-runx.exe" >NUL || ( \
		echo ERROR: cannot replace $(USERPROFILE)\.local\bin\t32-runx.exe & \
		echo        t32-runx.exe is probably still running. & \
		echo        Close it and run "make install" again, or use "make install-force". & \
		exit /B 1 \
	)
	@echo Installed t32-runx.exe to $(USERPROFILE)\.local\bin

install-force:
	@taskkill /IM t32-runx.exe /F >NUL 2>NUL || ver >NUL
	@$(MAKE) install

clean:
	@if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
	@if exist "$(BIN_DIR)" rmdir /S /Q "$(BIN_DIR)"
