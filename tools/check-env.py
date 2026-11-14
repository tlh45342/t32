#!/usr/bin/env python3
import os, shutil, sys
from pathlib import Path

checks = []

def command(name):
    path = shutil.which(name)
    checks.append((name, bool(path), path or "not found in PATH"))

def filecheck(label, path):
    p = Path(path).expanduser()
    checks.append((label, p.is_file(), str(p)))

command("gcc")
command("python" if os.name == "nt" else "python3")
command("flatdisk")
command("guppy")

home = Path(os.environ.get("USERPROFILE") or Path.home())
filecheck(str(home / ".local/lib/libvdisk.a"), home / ".local/lib/libvdisk.a")
filecheck(str(home / ".local/include/vdisk.h"), home / ".local/include/vdisk.h")

print("T32 environment check")
print("=" * 64)
for label, ok, detail in checks:
    print(f"[{'OK' if ok else 'MISS'}] {label}")
    if not ok:
        print(f"       {detail}")
print("=" * 64)
if all(ok for _, ok, _ in checks):
    print("Environment check PASS")
    raise SystemExit(0)
print("Environment check FAIL")
raise SystemExit(1)
