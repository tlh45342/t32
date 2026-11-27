# Blackjack/T32 distro build. All commands run from this directory.
PYTHON ?= python
GUPPY ?= guppy
QEMU_IMG ?= qemu-img
BUILD := build
DEV := dev

.PHONY: coreutils all compile help kernel network local-tools ntpd ip named image vm2 run test test-loopback test-pid test-network test-named test-scheduler test-cache clean distclean build-number

all: image

# Compile utilities once; image publication is the default build.
compile: kernel network local-tools ntpd ip named spinners coreutils
	$(PYTHON) $(DEV)/build-ansi-deb.py
	$(PYTHON) $(DEV)/build-guest-apps.py
coreutils: | $(BUILD)
	$(PYTHON) $(DEV)/build-coreutils.py

help:
	@echo Targets: all compile kernel network local-tools ntpd ip image vm2 run test clean build-number
	@echo 'image' builds build/blackjack.vhd (VM1) and build/vm2.vhd (VM2). Stop both VMs first.
	@echo 'clean' removes generated objects only; preserves disk images and build/BUILD_NUMBER.txt.

$(BUILD):
	$(PYTHON) -c "from pathlib import Path; Path('build').mkdir(exist_ok=True)"

kernel: | $(BUILD)
	$(PYTHON) $(DEV)/build-kernel.py

network: | $(BUILD)
	$(PYTHON) $(DEV)/build-network-tools.py
	t32-cc --blackjack apps/netstat/main.c -o build/netstat.bin

local-tools: | $(BUILD)
	$(PYTHON) $(DEV)/build-local-tools.py

ntpd: | $(BUILD)
	$(PYTHON) $(DEV)/build-ntpd.py

named: | $(BUILD)
	$(PYTHON) $(DEV)/build-named.py

spinners: | $(BUILD)
	$(PYTHON) $(DEV)/build-spinners.py

upstream-sync:
	$(PYTHON) $(DEV)/setup-downstream.py

ip: | $(BUILD)
	t32-cc --blackjack apps/ip/main.c -o build/ip.bin

# Requires guest utilities in build/. Stop VMs before rebuilding disks.
# Build both independent guest disks from the same compiled binaries.
# Use temporary image names and replace only after successful conversion.
image: compile
	$(PYTHON) $(DEV)/build-images.py
	$(PYTHON) tests/test_image_shell_boot.py
	$(PYTHON) tests/test_ansi_console.py
	$(PYTHON) tests/test_ansi_color.py
	$(PYTHON) tests/test_crt0_guest.py
	$(PYTHON) tests/test_stack_guest.py

vm2: compile
	$(PYTHON) $(DEV)/build-images.py --vm2-only

run:
	$(PYTHON) $(DEV)/run-vhd.py

test-loopback:
	$(PYTHON) tests/test_loopback.py

test-pid:
	$(PYTHON) tests/test_pid_sequence.py

test-scheduler:
	$(PYTHON) tests/test_spinners_guest.py

test-network:
	$(PYTHON) tests/test_network_tools.py
	$(PYTHON) tests/test_netstat_guest.py
	$(PYTHON) tests/test_udp_echo_two_vm.py

test-named:
	$(PYTHON) network/dns/test_dns.py
	$(PYTHON) tests/test_dns_udp_guest.py
	$(PYTHON) tests/test_dns_service_guest.py
	$(PYTHON) tests/test_dns_two_vm.py

test-color:
	$(PYTHON) tests/test_ansi_color.py

# Disposable raw image: never replaces VM1/VM2 production images.
test-cache: kernel
	$(PYTHON) dev/build-cache-test.py
	$(PYTHON) tests/test_block_cache.py
	$(PYTHON) tests/test_cache_mutations.py

test: test-loopback test-pid test-network test-named

build-number:
	$(PYTHON) O:/t32/tools/bump-build.py $(BUILD)/BUILD_NUMBER.txt --show

# Do not remove build/*.vhd, build/*.img, or the persistent build counter.
clean:
	$(PYTHON) -c "from pathlib import Path; p=Path('build'); n=0; patterns=('*.o','*.s','*.map'); files=[f for pat in patterns for f in p.glob(pat) if f.is_file()]; [(f.unlink()) for f in files]; print('Removed',len(files),'generated object/assembly/map files; disks and build counter preserved')"

distclean:
	@echo Refusing automatic disk deletion. Remove disposable build images manually.
