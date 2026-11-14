# T32 development workspace

Keep the repository root limited to the build entry point, project documentation, configuration, and major source directories. Avoid putting one-off patches, command output, temporary test images, or debug logs in the root.

- `dev/logs/`: disposable build, test, diagnostic, and clean-preview output. Ignored by Git. Do not use this directory for durable test fixtures or documentation.
- `dev/archive/`: archived one-time engineering scripts. In particular, `dev-sector-cache.py` was used to install the original emulator sector cache and **must not be run again** against the already-patched source; it is kept for provenance only.
- `tools/`: maintained, reusable project-wide utilities referenced by Makefiles.
- `tests/` and `validation/`: repeatable tests and instruction validation.
- `docs/`: durable design notes, performance measurements, and architecture decisions.
- `exemplar/distro/blackjack/dev/`: guest-specific build and image tooling; guest disposable images stay under that exemplar's `build/` directory.

The root `Makefile` now offers `make blackjack` to compile the guest without replacing disk images and `make test-blackjack` for the isolated cache tests. The latter creates a disposable raw test image. Use `make clean-dry-run` to inspect cleanup targets before running `make clean`; the root clean dispatcher deliberately preserves `exemplar/` and disk images.

Root `make` and `make test` do not automatically rebuild guest disk images. The explicit guest `make image` target is the image-publication path and should only be used after stopping VMs that have those images open.
