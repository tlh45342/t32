#!/usr/bin/env python3
import os, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
T32 = ROOT.parents[2]
RUN = T32 / "vm" / "t32-run" / "bin" / ("t32-run.exe" if os.name == "nt" else "t32-run")
IMG = ROOT / "build" / "blackjack.img"
HOST = os.environ.get("SY_HOST", "").strip()

if not HOST:
    print("FAIL SY_HOST is required (example: make test-network SY_HOST=192.168.150.111)")
    sys.exit(2)
if not RUN.exists() or not IMG.exists():
    print("FAIL build t32-run and Blackjack image first")
    sys.exit(1)

keys = "".join("key " + c + "\\r\n" for c in ["netprobe", "uname", "exit"])
script = keys + "set run steps 2000000\nrun\ndisplay\nstatus\nquit\n"
p = subprocess.run([str(RUN), "--disk0", str(IMG), "--net", HOST],
                   input=script, text=True, capture_output=True, timeout=30)
out = p.stdout + p.stderr
checks = [
    ("runner succeeds", p.returncode == 0),
    ("netprobe sees T3N1", "NIC: T3N1" in out),
    ("Switchyard link is up", "link: up" in out),
    ("development MAC visible", "02:53:59:00:02:01" in out),
    ("test frame sent", "TX: 60-byte test frame sent" in out),
    ("netprobe passes", "netprobe: PASS" in out),
    ("returns to Blackjack", "netprobe: PASS\n# uname\nBlackjack/T32 0.0.12" in out),
]
for name, ok in checks:
    print(("PASS" if ok else "FAIL"), name)
if not all(ok for _, ok in checks):
    print("--- output ---")
    print(out)
    sys.exit(1)
print("Blackjack external netprobe + Switchyard: PASS")
