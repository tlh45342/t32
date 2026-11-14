#!/usr/bin/env python3
"""Regression: rebuilt VM1 and VM2 images reach an interactive shell."""
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
for name, prompt in (("blackjack", "root@vm1:"), ("vm2", "root@vm2:")):
    image = root / "build" / (name + ".vhd")
    if not image.is_file():
        sys.exit(f"FAIL missing {image}")
    script = "key echo READY\\r\nset run steps 30000000\nrun\ndisplay\nstatus\nquit\n"
    result = subprocess.run([str(root.parents[2] / "vm" / "t32-run" / "bin" / "t32-run.exe"), "--disk0", str(image)], input=script,
                            capture_output=True, text=True, timeout=90)
    output = result.stdout + result.stderr
    if result.returncode or prompt not in output or "READY\n" not in output:
        print(output[-1600:])
        sys.exit(f"FAIL {name}: no interactive shell")
    print(f"PASS {name}: boot, shell prompt, echo READY")
