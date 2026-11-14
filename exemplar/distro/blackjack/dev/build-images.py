#!/usr/bin/env python3
"""Build both Blackjack VHDs, staging conversions before publication.

Stop VM1 and VM2 before invoking make image. Existing VHDs are kept
until every requested image has been built and validated.
"""
from pathlib import Path
import argparse
import os
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--vm2-only", action="store_true")
args = parser.parse_args()
images = ([("vm2", "disk-vm2.script")] if args.vm2_only else
          [("blackjack", "disk.script"), ("vm2", "disk-vm2.script")])
staged = []
try:
    for name, script in images:
        raw = root / "build" / (name + ".img")
        tmp = root / "build" / (name + ".pending.vhd")
        final = root / "build" / (name + ".vhd")
        if tmp.exists():
            tmp.unlink()
        subprocess.run(["guppy", "do", "dev/" + script], cwd=root, check=True)
        subprocess.run(["qemu-img", "convert", "-f", "raw", "-O", "vpc",
                        "-o", "subformat=fixed", str(raw), str(tmp)],
                       cwd=root, check=True)
        subprocess.run(["qemu-img", "info", "-f", "vpc", str(tmp)],
                       cwd=root, check=True)
        staged.append((tmp, final))
    for tmp, final in staged:
        os.replace(tmp, final)
        print("PASS", final, flush=True)
finally:
    for name, _ in images:
        tmp = root / "build" / (name + ".pending.vhd")
        if tmp.exists():
            tmp.unlink()
