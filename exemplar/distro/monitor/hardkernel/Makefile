T32_AS ?= t32-as
TARGET := kernel-large.bin
BASE := build/kernel-base.bin

ifeq ($(OS),Windows_NT)
PYTHON ?= python
MKDIR_BUILD = if not exist build mkdir build
RM_BUILD = if exist build rmdir /S /Q build
RM_TARGET = if exist "$(TARGET)" del /F /Q "$(TARGET)"
else
PYTHON ?= python3
MKDIR_BUILD = mkdir -p build
RM_BUILD = rm -rf build
RM_TARGET = rm -f "$(TARGET)"
endif

all: $(TARGET)

build:
	@$(MKDIR_BUILD)

$(BASE): kernel.s | build
	$(T32_AS) -f bin kernel.s -o $(BASE)

$(TARGET): $(BASE) make_fixture.py
	$(PYTHON) make_fixture.py $(BASE) $(TARGET)

clean:
	@$(RM_BUILD)
	@$(RM_TARGET)

.PHONY: all clean
