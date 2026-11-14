#!/usr/bin/env python3
"""Run Blackjack's dynamic VHD via a fixed VHD compatibility image.

Current libvdisk accepts fixed VHD but rejects dynamic VHD. Changes during
this run remain in the generated build/blackjack.vhd, not blackjack.vhd.
"""
from pathlib import Path
import shutil
import subprocess
import sys
root = Path(__file__).resolve().parents[1]
source = root / "blackjack.vhd"
runtime = root / "build" / "blackjack.vhd"
qemu = shutil.which("qemu-img")
runner = shutil.which("t32-run")
if not source.exists() or not qemu or not runner:
    sys.exit("Missing blackjack.vhd, qemu-img, or t32-run on PATH")
runtime.parent.mkdir(exist_ok=True)
subprocess.run([qemu, "convert", "-f", "vpc", "-O", "vpc",
                "-o", "subformat=fixed", str(source), str(runtime)], check=True)
print("Booting fixed-format compatibility image:", runtime, flush=True)
print("Original dynamic blackjack.vhd is unchanged.", flush=True)
sys.exit(subprocess.call([runner, "--disk0", str(runtime), *sys.argv[1:]]))
