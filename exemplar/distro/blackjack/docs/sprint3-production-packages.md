# Sprint 3: production package integration

Completed 2026-11-11.

## Artifacts
- `build/coreutils.deb` includes T32 `wc` at `/usr/bin/wc`.
- `build/linux-util.deb` includes T32 `hexdump` at `/usr/bin/hexdump`.
- `dev/disk-common.script` installs both packages using Guppy.
- Published `build/blackjack.vhd` (VM1) and `build/vm2.vhd` (VM2).

## Safety and validation
- Recompiled guest applications and rebuilt both packages successfully.
- Built `build/blackjack.img` and `build/vm2.img` via Guppy.
- `python tests/test_sprint3_images.py`: 10/10 PASS across both raw images (boot, hostname, wc, totals, hexdump, cat).
- Converted both raw images to fixed VHD with qemu-img.
- qemu-img VPC `info` passed for both. VHD-to-raw roundtrip matched all original raw image bytes for both images.
- `qemu-img check` is unsupported for VPC, so roundtrip verification was used instead.
- Backed up previous production VHDs to `build/backups/sprint3-20261111/` and verified SHA-256 checksums before publication.
- Published both validated VHDs.

## Scope
This sprint verifies boot and utility commands on raw images and verifies byte-for-byte VHD roundtrip. GUI/VM Manager boot from the published VHDs has not been tested. Production image replacement means any prior changes stored only in the old VHDs are preserved in backups, not merged into the new images.
