from pathlib import Path
import subprocess, sys
root=Path(__file__).resolve().parents[1]
cmd="key green"+chr(92)+"r\nset run steps 50000000\nrun\ndisplay\nstatus\nquit\n"
p=subprocess.run([str(Path("O:/t32/vm/t32-run/bin/t32-run.exe")),"--disk0",str(root/"build"/"blackjack.vhd")],input=cmd,text=True,capture_output=True,timeout=60)
out=p.stdout+p.stderr
print(out[-1300:])
print("PASS" if "root@vm1:green" in out and "root@vm1:" in out.split("root@vm1:green")[-1] else "CHECK", "green utility return")
