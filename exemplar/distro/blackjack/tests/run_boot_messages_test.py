#!/usr/bin/env python3
"""Boot-console regression for the T32 (not x86) Blackjack image."""
from pathlib import Path
import subprocess
import sys
root = Path(__file__).resolve().parents[4]
distro = Path(__file__).resolve().parents[1]
exe = root / "vm" / "t32-run" / "bin" / "t32-run.exe"
img = distro / "build" / "blackjack-boot-test.img"
if not exe.exists() or not img.exists():
    sys.exit("FAIL: build t32-run and blackjack-boot-test.img first")
p = subprocess.run([str(exe), "--disk0", str(img)],
    input="set run steps 30000000\nrun\ndisplay\nstatus\nquit\n",
    capture_output=True, text=True, timeout=40)
out = p.stdout + p.stderr
checks = {
    "BIOS": "T32 BIOS 0.0.12" in out,
    "disk MMIO": "TDA T3D1 0x90001000" in out,
    "no blank after BIOS": "T32 BIOS 0.0.12\nTDA" in out,
    "kernel version": "Blackjack 0.0.1 (1)" in out,
    "correct GPT partition": "root=/dev/tda1 rw" in out,
    "EXT2 mounted": "EXT2-fs (tda1): mounted filesystem read-write" in out,
    "NIC MMIO": "eth0: T3N1 at 0x90005000 detected" in out,
    "shell reachable": "root@vm1:" in out,
}
for name, ok in checks.items():
    print(("PASS " if ok else "FAIL ") + name)
sys.exit(0 if p.returncode == 0 and all(checks.values()) else 1)
