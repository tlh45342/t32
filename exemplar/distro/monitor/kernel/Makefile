T32_CC ?= t32-cc
T32_AS ?= t32-as
T32_LD ?= t32-ld
TARGET := kernel.bin
LIBT32 := ../../../../runtime/libt32/build/libt32.a
all: $(TARGET)
build:
ifeq ($(OS),Windows_NT)
	@if not exist build mkdir build
else
	@mkdir -p build
endif
build/main.s: main.c | build
	$(T32_CC) -S $< -o $@
build/main.o: build/main.s | build
	$(T32_AS) -f obj $< -o $@
build/start.o: start.s | build
	$(T32_AS) -f obj $< -o $@
libt32:
	$(MAKE) --no-print-directory -C ../../../../runtime/libt32 archive
$(TARGET): build/start.o build/main.o libt32
	$(T32_LD) -Ttext 0x00040000 build/start.o build/main.o $(LIBT32) -Map build/kernel.map -o $@
clean:
ifeq ($(OS),Windows_NT)
	@if exist build rmdir /S /Q build
	@if exist "$(TARGET)" del /F /Q "$(TARGET)"
else
	rm -rf build "$(TARGET)"
endif
.PHONY: all clean libt32
