# T32 firmware disk0 Makefile
#
# Builds the bootable SIMPLE-FLAT disk0 image using the separately
# installed flatdisk utility.

FLATDISK ?= flatdisk

IMAGE  := disk0.img
SCRIPT := build.script

BOOT   := ../boot/boot.bin
NEXT   := ../monitor/monitor.bin
HELLO  := ../apps/hello/hello.bin
T32_RUN ?= ../../vm/t32-run/bin/t32-run.exe

all: $(IMAGE)

$(IMAGE): $(BOOT) $(NEXT) $(HELLO) $(SCRIPT)
	$(FLATDISK) do "$(SCRIPT)"

$(BOOT):
	$(MAKE) -C ../boot

$(NEXT):
	$(MAKE) -C ../monitor

$(HELLO):
	$(MAKE) -C ../apps/hello

clean:
	@if exist "$(IMAGE)" del /Q "$(IMAGE)"

info: $(IMAGE)
	$(FLATDISK) info "$(IMAGE)"

list: $(IMAGE)
	$(FLATDISK) list "$(IMAGE)"

rebuild: clean all

test-monitor-boot: $(IMAGE)
	python tests/run_monitor_boot.py "$(T32_RUN)" "$(IMAGE)"

.PHONY: all clean info list rebuild test-monitor-boot
