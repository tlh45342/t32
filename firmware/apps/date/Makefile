T32_CC ?= t32-cc
T32_AS ?= t32-as
T32_LD ?= t32-ld
TARGET := date.bin
.PHONY: all test clean
all: $(TARGET)
build:
	@if not exist build mkdir build
build/date.s: date.c | build
	$(T32_CC) -S date.c -o $@
build/date.o: build/date.s
	$(T32_AS) -f obj $< -o $@
build/rtc_epoch.o: rtc_epoch.s | build
	$(T32_AS) -f obj $< -o $@
$(TARGET): build/date.o build/rtc_epoch.o
	$(T32_LD) -Ttext 0x00040000 ../../../runtime/crt0/build/crt0.o build/date.o build/rtc_epoch.o ../../../runtime/libt32/build/libt32.a -o $@
test: all
	python test_date.py
clean:
	@if exist build rmdir /S /Q build
	@if exist "$(TARGET)" del /F /Q "$(TARGET)"
