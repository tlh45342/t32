PYTHON ?= python

PREFIX ?= $(USERPROFILE)\.local
T32_LIBDIR ?= $(PREFIX)\lib\t32

ARCHIVE := build/libt32.a

SOURCES := \
	src/io/putchar.s \
	src/io/puts.s \
	src/convert/atoi.s \
	src/convert/hex_to_string.s \
	src/convert/string_to_hex.s \
	src/memory/memchr.s \
	src/memory/memcmp.s \
	src/memory/memcpy.s \
	src/memory/memmove.s \
	src/memory/memset.s \
	src/string/strchr.s \
	src/string/strcmp.s \
	src/string/strcpy.s \
	src/string/strlen.s \
	src/string/strncmp.s \
	src/string/strncpy.s \
	src/string/strrev.s \
	src/string/strstr.s

LIB_INPUTS := \
	$(SOURCES) \
	manifest.json \
	tools/build.py \
	tools/check_manifest.py

.PHONY: all check objects archive inspect test install clean

all: archive

check:
	$(PYTHON) tools/check_manifest.py

archive: $(ARCHIVE)

$(ARCHIVE): $(LIB_INPUTS)
	$(PYTHON) tools/check_manifest.py
	$(PYTHON) tools/build.py archive

objects:
	$(PYTHON) tools/check_manifest.py
	$(PYTHON) tools/build.py objects

inspect: $(ARCHIVE)
	$(PYTHON) tools/build.py inspect

test: $(ARCHIVE)
	$(PYTHON) tests/run_tests.py

install: $(ARCHIVE)
	@if not exist "$(T32_LIBDIR)" mkdir "$(T32_LIBDIR)"
	copy /Y "$(ARCHIVE)" "$(T32_LIBDIR)\libt32.a"
	@echo Installed T32 target library to $(T32_LIBDIR)\libt32.a

clean:
	$(PYTHON) tools/build.py clean