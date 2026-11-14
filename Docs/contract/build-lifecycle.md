# T32 Build Lifecycle Contract

**Status:** Implemented (cleanup interface)
**Scope:** Root cleanup and participating component Makefiles

## Purpose

The root build system orchestrates cleanup without owning the generated-file
lists of its components. Each component owns its own `clean` target; the
root dispatcher discovers and invokes those targets.

## Interface

- `make clean`: concise subsystem progress, suppressing routine commands.
- `make clean V=1`: show individual component paths and command output.
- `make clean-dry-run`: preview subsystem cleanup without deleting files.
- `make clean-dry-run V=1`: enumerate all component targets.

The dispatcher is `tools/clean.py`. It discovers Makefiles containing an
explicit `clean:` rule under registered subsystems and invokes deeper
component paths before parents within each subsystem.

The registered groups are toolchain, runtime, VM, firmware, tests and
validation. The guest exemplar is deliberately excluded.

## Safety

Preserve `exemplar/`, `firmware/disk0/`, `tests/performance/`, installed
tools, persistent guest disk images, source files and user-managed data.
The dispatcher delegates deletion to component Makefiles: maintainers must
ensure that each `clean` target removes only disposable generated artifacts.
This contract is not a filesystem sandbox.

## Failure behavior

On a nonzero exit status or launch failure, print the component path and
error. Quiet mode captures command output and reveals it only on failure.
Continue attempting other components, but return nonzero overall when any
component fails. Never report success after a failure.

## Maintenance and acceptance

A new component participates by providing an explicit `clean:` rule under
a registered subsystem. Register new subsystems in the dispatcher.
Cleanup must be idempotent. Verify both dry-run modes, normal and verbose
cleanup, repeated cleanup, protected data preservation and failure
propagation. Document and commit lifecycle changes together.
