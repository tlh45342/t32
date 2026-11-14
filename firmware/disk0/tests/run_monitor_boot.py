#!/usr/bin/env python3
import os
import subprocess
import sys

def check(ok, text):
    print(("  PASS " if ok else "  FAIL ") + text)
    return 0 if ok else 1

if len(sys.argv) != 3:
    print("usage: run_monitor_boot.py <t32-run> <disk0.img>")
    sys.exit(2)

runner = sys.argv[1]
disk = sys.argv[2]
failures = 0

failures += check(os.path.isfile(runner), "t32-run exists")
failures += check(os.path.isfile(disk) and os.path.getsize(disk) > 0,
                  "boot disk exists and is non-empty")

if failures:
    sys.exit(1)

script = "\n".join([
    "disk attach " + os.path.abspath(disk),
    r"key version\rhalt\r",
    "set run steps 500000",
    "run",
    "display",
    "status",
    "quit",
    "",
])

p = subprocess.run([runner], input=script, text=True,
                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
out = p.stdout

checks = [
    (p.returncode == 0, "boot-chain t32-run execution succeeds"),
    ("disk attached:" in out, "Disk0 attaches"),
    ("T32 BIOS " in out, "BIOS executes"),
    ("T32 BOOT " in out, "BOOT executes"),
    ("BOOTINFO v0.2 OK" in out, "BOOTINFO handoff is valid"),
    ("T32 MONITOR 0.0.3" in out, "MONITOR boots as NEXT.BIN"),
    ("Type 'help' for commands." in out, "MONITOR reaches interactive mode"),
    ("Hello from BOOT.BIN" not in out, "obsolete BOOT greeting is absent"),
    ("T32 MONITOR 0.0.1" not in out, "obsolete MONITOR 0.0.1 banner is absent"),
    ("MONITOR interactive shell" not in out, "obsolete assembly shell banner is absent"),
    (out.find("T32 BIOS ") < out.find("T32 BOOT ") <
     out.find("BOOTINFO v0.2 OK") < out.find("T32 MONITOR 0.0.3"),
     "startup trace is in compact boot order"),
    ("t32> version" in out, "queued command reaches MONITOR"),
    (out.count("T32 MONITOR 0.0.3") >= 2, "MONITOR version command responds"),
    ("t32> halt" in out, "MONITOR halt command executes"),
    ("state=halted" in out, "machine halts cleanly"),
    ("reason=HALT instruction" in out, "halt reason is correct"),
]

for ok, text in checks:
    failures += check(ok, text)

if failures:
    print("\n--- t32-run output ---")
    print(out)
    print("monitor boot-chain: FAIL")
    sys.exit(1)

print("monitor boot-chain: PASS")
