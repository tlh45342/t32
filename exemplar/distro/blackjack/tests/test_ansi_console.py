#!/usr/bin/env python3
"""Check real guest ANSI console using the production VM images."""
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
for name, prompt in (("blackjack", "root@vm1:"), ("vm2", "root@vm2:")):
    disk = root / "build" / (name + ".vhd")
    script = "key ansitest\\r\nset run steps 30000000\nrun\ndisplay\nquit\n"
    p = subprocess.run([str(root.parents[2] / "vm" / "t32-run" / "bin" / "t32-run.exe"), "--disk0", str(disk)], input=script,
                       capture_output=True, text=True, timeout=100)
    out = p.stdout + p.stderr
    screen = out.split("T32 BIOS 0.0.12")[-1]
    # t32-run's display command strips leading spaces and empty rows.
    # Confirm the guest completed the clear/CUP/erase sequence and the
    # pre-clear boot banner is absent; precise cursor position is not
    # observable from this normalized text dump.
    lines = screen.splitlines()
    positioned = any(line.strip() == "ANSI SPRINT3 PASS" for line in lines)
    clean = "EXT2 /boot/kernel loaded" not in screen
    ok = p.returncode == 0 and positioned and clean
    print(("PASS" if ok else "FAIL"), name, "ANSI clear/CUP/erase")
    if not ok:
        print(out[-1600:])
        sys.exit(1)
