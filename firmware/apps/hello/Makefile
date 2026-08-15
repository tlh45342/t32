T32_CC ?= t32-cc
T32_AS ?= t32-as
T32_LD ?= t32-ld

TARGET := hello.bin
MAP := build/hello.map
APP_BASE := 0x00040000
LIBT32 := ../../../runtime/libt32/build/libt32.a

.PHONY: all clean libt32

all: $(TARGET)

build:
ifeq ($(OS),Windows_NT)
	@if not exist build mkdir build
else
	@mkdir -p build
endif

build/hello.s: hello.c | build
	$(T32_CC) -S hello.c -o $@

build/hello.o: build/hello.s | build
	$(T32_AS) -f obj $< -o $@

build/start.o: start.s | build
	$(T32_AS) -f obj $< -o $@

libt32:
	$(MAKE) --no-print-directory -C ../../../runtime/libt32 archive

$(TARGET): build/start.o build/hello.o libt32
	$(T32_LD) -Ttext $(APP_BASE) build/start.o build/hello.o $(LIBT32) -Map $(MAP) -o $@

clean:
ifeq ($(OS),Windows_NT)
	@if exist build rmdir /S /Q build
	@if exist "$(TARGET)" del /F /Q "$(TARGET)"
else
	rm -rf build "$(TARGET)"
endif
