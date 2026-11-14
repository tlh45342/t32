# Blackjack/T32 distribution build contract

## Default build

Running `make` (or `make all`) from the distro root compiles the kernel and guest tools, builds the ANSI package, constructs **both** disk images, and runs the image boot/ANSI regression checks. `make compile` builds binaries without touching either disk. `make image` explicitly performs the same two-image build and tests; `make vm2` rebuilds only VM2 after compilation.

## Published disk artifacts

- `build/blackjack.vhd`: VM1; hostname `vm1`; address `10.0.0.1`.
- `build/vm2.vhd`: VM2; hostname `vm2`; address `10.0.0.2`.

Both are fixed-format VHDs converted from independent 32 MiB Guppy raw images, each with GPT and EXT2 root filesystem. The shared install manifest is `dev/disk-common.script`; VM-specific setup is in `dev/disk.script` and `dev/disk-vm2.script`.

## Safety and output

**Stop both VMs before rebuilding.** `dev/build-images.py` stages each converted VHD as `.pending.vhd`, validates it with `qemu-img info`, and publishes the requested image(s) only after successful staging. `make clean` preserves disk images and the persistent build counter; `distclean` refuses automatic deletion.

Normal image construction should not print per-file `stat` or directory `ls -lah` inventories. Use explicit inspection or tests when needed; successful installation must still be checked by the image boot tests.

## Packages

`dev/build-ansi-deb.py` uses Guppy `dpkg-deb --build` to create `build/ansi-colors_0.0.1_t32.deb` with 18 color commands and the `ansi-colors` diagnostic. The shared disk manifest installs it with `pkg install local:build/ansi-colors_0.0.1_t32.deb /` on both disks. `ansitest` remains a separate terminal regression utility. Blackjack does not require guest `dpkg`. The default `make compile` also runs `dev/build-coreutils-package.py`, which stages 16 compiled guest utilities and calls `guppy dpkg-deb --build` to create `build/coreutils.deb`. During each VM disk build, `dev/disk-common.script` installs the package with `pkg install local:build/coreutils.deb /`. Guppy records package status and file lists in the guest filesystem. Other guest binaries not yet packaged remain individual `lcp` installations. Guppy reports the package as `install ok unpacked`; no guest-side `dpkg` execution is implied.
