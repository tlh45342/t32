CC := gcc
AR := ar
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -O2
PREFIX := $(USERPROFILE)/.local

ifeq ($(OS),Windows_NT)
EXE := .exe
SOCKLIBS := -lws2_32
MKDIR_P = if not exist "$(1)" mkdir "$(1)"
CP = copy /Y
RMF = del /Q
else
EXE :=
SOCKLIBS :=
MKDIR_P = mkdir -p "$(1)"
CP = cp
RMF = rm -f
endif

all: libsy.a sy-test$(EXE)

sy.o: sy.c sy.h
	$(CC) $(CFLAGS) -c sy.c -o sy.o

libsy.a: sy.o
	$(AR) rcs $@ $^

sy-test$(EXE): sy-test.c libsy.a sy.h
	$(CC) $(CFLAGS) sy-test.c libsy.a $(SOCKLIBS) -o $@

test: all
	python test_libsy.py

install: all
	$(call MKDIR_P,$(PREFIX)/include)
	$(call MKDIR_P,$(PREFIX)/lib)
	$(CP) sy.h "$(PREFIX)/include/"
	$(CP) libsy.a "$(PREFIX)/lib/"

clean:
	-$(RMF) sy.o libsy.a sy-test$(EXE)

.PHONY: all test install clean
