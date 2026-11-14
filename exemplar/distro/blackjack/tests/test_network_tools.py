#!/usr/bin/env python3
"""Regression: NIC reporter and ifup/ifdown return to Blackjack shell."""
from pathlib import Path
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
disk=root/"build/blackjack.vhd"
failed=False
for command,marker in (
    ("netdev","Blackjack/T32 network hardware"),
    ("ifdown eth0","root@vm1:ifdown eth0"),
    ("ifup eth0","root@vm1:ifup eth0"),
):
    script=f"key {command}\\r\nset run steps 30000000\nrun\ndisplay\nquit\n"
    result=subprocess.run(["t32-run","--disk0",str(disk)],input=script,
                          text=True,capture_output=True,timeout=90)
    output=result.stdout+result.stderr
    ok=result.returncode==0 and marker in output and output.count("root@vm1:")>=2
    print(("PASS" if ok else "FAIL"),command)
    if not ok:
        print(output[-900:])
        failed=True
sys.exit(1 if failed else 0)
