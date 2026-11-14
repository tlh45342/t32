#!/usr/bin/env python3
"""Approximate guest instruction count per command; no GUI or VHD writes."""
from pathlib import Path
import subprocess,time
root=Path(__file__).resolve().parents[1]
exe=root.parents[2]/"vm/t32-run/bin/t32-run.exe"
disk=root/"build/blackjack.img"
for command in ("echo READY","date","ls","ls -la","date; ls -la; date"):
    script="set run steps 30000000\nrun\n"+f"key {command}\\r\n"+"set run steps 100000\n"
    script+=("run\ndisplay\nstatus\n"*100)+"quit\n"
    start=time.perf_counter()
    p=subprocess.run([str(exe),"--disk0",str(disk)],input=script,
                     capture_output=True,text=True,timeout=120)
    elapsed=time.perf_counter()-start
    frames=p.stdout.split("state=stopped")
    completed=None
    for i in range(1,len(frames)):
        # display for run i is the suffix of the preceding state block
        if frames[i-1].count("root@vm1:")>=2:
            completed=i
            break
    print(f"{command:24} {elapsed:7.3f}s total, guest ~{completed*100000 if completed else 'not completed'} instructions, rc={p.returncode}",flush=True)
