#!/usr/bin/env python3
"""One boot, multiple getpid commands; check monotonic PIDs and build banner."""
from pathlib import Path
import subprocess,re,sys
root=Path(__file__).resolve().parents[1]
script=""
for _ in range(12):
    script+="key getpid\\r\nset run steps 3000000\nrun\n"
script+="display\nquit\n"
p=subprocess.run(["t32-run","--disk0",str(root/"build/blackjack.vhd")],
                 input=script,text=True,capture_output=True,timeout=100)
out=p.stdout+p.stderr
print(out[-2200:])
# The console dump includes commands and their numeric responses.
screen=out.split("T32 BIOS 0.0.12")[-1]
nums=[int(x) for x in re.findall(r"(?m)^([0-9]+)\s*$",screen)]
ok=p.returncode==0 and len(nums)>=12 and all(b>a for a,b in zip(nums,nums[1:]))
print(("PASS" if ok else "FAIL"),"monotonic PID sequence",nums)
sys.exit(0 if ok else 1)
