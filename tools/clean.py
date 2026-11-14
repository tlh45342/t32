#!/usr/bin/env python3
"""Clean T32 build outputs via each component's own Makefile.

Disk images and exemplar directories are deliberately excluded.
No source files or installed tools are removed by this dispatcher.
"""
from pathlib import Path
import argparse
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
COMPONENTS = ("toolchain", "runtime", "vm", "firmware", "tests", "validation")
# These contain potentially valuable guest disks or separately maintained trees.
EXCLUDE = {
    Path("firmware/disk0"),
    Path("tests/performance"),
}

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
    # Children first, then parents. Parent clean targets may recursively clean children.
    return sorted(set(result), key=lambda p: (-len(p.parts), str(p)))

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    work = targets()
    print(f"T32 clean: {len(work)} component Makefiles", flush=True)
    print("Preserved: exemplar/, firmware/disk0/, tests/performance/, installed tools", flush=True)
    errors = []
    for rel in work:
        print(f"  {'WOULD CLEAN' if args.dry_run else 'CLEAN'} {rel}", flush=True)
        if args.dry_run:
            continue
        try:
            proc = subprocess.run(["make", "--no-print-directory", "clean"],
                                  cwd=ROOT / rel, check=False)
            if proc.returncode:
                errors.append((str(rel), proc.returncode))
        except OSError as exc:
            errors.append((str(rel), str(exc)))
    if errors:
        print("Failed components:", errors, file=sys.stderr)
        return 1
    print("T32 clean complete" if not args.dry_run else "Dry run complete", flush=True)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
