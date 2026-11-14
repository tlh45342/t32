#!/usr/bin/env python3
"""End-to-end ANSI green foreground test against freshly built raw images."""
from pathlib import Path
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/"vm"/"t32-run"/"bin"/"t32-run.exe"
for name in ("blackjack","vm2"):
    disk=root/"build"/(name+".img")
    script="key ansitest\\r\nset run steps 30000000\nrun\ndisplay\ne 0x900080f0 5\nquit\n"
    p=subprocess.run([str(runner),"--disk0",str(disk)],input=script,
                     capture_output=True,text=True,timeout=100)
    out=p.stdout+p.stderr
    ok=(p.returncode==0 and "ANSI SPRINT3 PASS" in out and
        "GREEN" in out and "0x900080f0: 02 02 02 02 02" in out)
    print(("PASS" if ok else "FAIL"),name,"green ANSI SGR and per-cell attributes")
    if not ok:
        print(out[-900:])
        sys.exit(1)
