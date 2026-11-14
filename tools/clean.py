#!/usr/bin/env python3
"""Clean T32 generated artifacts by major subsystem.

Each component owns its clean target. The dispatcher preserves the existing
child-before-parent ordering, skips protected trees, and reports failures.
"""
from pathlib import Path
import argparse
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
COMPONENTS = ("toolchain", "runtime", "vm", "firmware", "tests", "validation")
LABELS = {
    "toolchain": "toolchain",
    "runtime": "runtime",
    "vm": "VM",
    "firmware": "firmware",
    "tests": "test",
    "validation": "validation",
}
EXCLUDE = {Path("firmware/disk0"), Path("tests/performance")}


def targets():
    result = []
    for component in COMPONENTS:
        for makefile in sorted((ROOT / component).rglob("Makefile")):
            rel = makefile.parent.relative_to(ROOT)
            if any(rel == x or x in rel.parents for x in EXCLUDE):
                continue
            content = makefile.read_text(encoding="utf-8", errors="replace")
            if not any(line.startswith("clean:") for line in content.splitlines()):
                continue
            result.append(rel)
    # Preserve the established ordering: deepest components before parents.
    return sorted(set(result), key=lambda p: (-len(p.parts), str(p)))


def run_clean(rel, verbose):
    command = ["make", "--no-print-directory", "clean"]
    if verbose:
        return subprocess.run(command, cwd=ROOT / rel, check=False).returncode, ""
    # Suppress routine command chatter, but retain diagnostics on failure.
    proc = subprocess.run(command, cwd=ROOT / rel, check=False,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          text=True, errors="replace")
    return proc.returncode, proc.stdout


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args(argv)
    work = targets()
    errors = []
    print("T32 clean: preserving exemplar/, firmware/disk0/, "
          "tests/performance/, installed tools" if args.verbose else
          "Cleaning T32 generated artifacts", flush=True)
    # Group output by major subsystem, while preserving child-first execution.
    for component in COMPONENTS:
        subset = [rel for rel in work if rel.parts[0] == component]
        if not subset:
            continue
        label = LABELS[component]
        print(f"{'Would clean' if args.dry_run else 'Cleaning'} "
              f"{label} artifacts" +
              (f" ({len(subset)} components)" if args.verbose else ""),
              flush=True)
        for rel in subset:
            if args.verbose:
                print(f"  {'WOULD CLEAN' if args.dry_run else 'CLEAN'} {rel}",
                      flush=True)
            if args.dry_run:
                continue
            try:
                status, output = run_clean(rel, args.verbose)
                if status:
                    errors.append((rel, status))
                    print(f"  FAILED {rel} (exit {status})", file=sys.stderr,
                          flush=True)
                    if output:
                        print(output.rstrip(), file=sys.stderr, flush=True)
            except OSError as exc:
                errors.append((rel, str(exc)))
                print(f"  FAILED {rel}: {exc}", file=sys.stderr, flush=True)
    if errors:
        print(f"T32 clean failed: {len(errors)} component(s)", file=sys.stderr,
              flush=True)
        return 1
    print("Dry run complete" if args.dry_run else "Clean complete", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
