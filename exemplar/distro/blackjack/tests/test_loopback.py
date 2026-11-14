#!/usr/bin/env python3
"""Boot real T32 guest and validate local ICMP and interface inventory."""
from pathlib import Path
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
disk=root/"build/blackjack.vhd"
cases=[
    ("ping 127.0.0.1","reply from 127.0.0.1"),
    ("ping 10.0.0.1","reply from 10.0.0.1"),
    ("ip a","1: lo: <LOOPBACK,UP,LOWER_UP>"),
    ("netdev","lo: software loopback 127.0.0.1/8 (UP)"),
]
fail=0
for command,expected in cases:
    script=f"key {command}\\r\nset run steps 30000000\nrun\ndisplay\nquit\n"
    p=subprocess.run(["t32-run","--disk0",str(disk)],input=script,
                     capture_output=True,text=True,timeout=90)
    output=p.stdout+p.stderr
    ok=p.returncode==0 and expected in output and output.count("root@vm1:")>=2
    print(("PASS" if ok else "FAIL"),command)
    if not ok:
        fail+=1
        print(output[-900:])
sys.exit(1 if fail else 0)
