T32_CC ?= t32-cc

TARGET := sort.bin

.PHONY: all clean

all: $(TARGET)

$(TARGET): sort.c
	$(T32_CC) sort.c -o $@

clean:
ifeq ($(OS),Windows_NT)
	@if exist "$(TARGET)" del /F /Q "$(TARGET)"
else
	rm -f "$(TARGET)"
endif
