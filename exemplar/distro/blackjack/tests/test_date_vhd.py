from pathlib import Path
import subprocess, re, sys
root = Path(__file__).resolve().parents[1]
script = "key date" + chr(92) + "r\nset run steps 60000000\nrun\ndisplay\nstatus\nquit\n"
p = subprocess.run(["t32-run", "--disk0", str(root/"build"/"blackjack.vhd")],input=script,text=True,capture_output=True,timeout=60)
out=p.stdout+p.stderr
print(out[-1400:])
ok = bool(re.search(r"20\d\d-\d\d-\d\d \d\d:\d\d:\d\d UTC",out))
print("PASS" if ok else "FAIL","/bin/date from VHD")
sys.exit(0 if ok and p.returncode==0 else 1)
