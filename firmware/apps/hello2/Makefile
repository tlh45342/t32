T32_CC ?= t32-cc

TARGET := hello2.bin

.PHONY: all clean

all: $(TARGET)

$(TARGET): hello2.c
	$(T32_CC) hello2.c -o $@

clean:
ifeq ($(OS),Windows_NT)
	@if exist "$(TARGET)" del /F /Q "$(TARGET)"
else
	rm -f "$(TARGET)"
endif
