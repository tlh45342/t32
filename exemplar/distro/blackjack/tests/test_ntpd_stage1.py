"""Stage 1 NTP daemon config regression (requires fixed test VHD)."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
img=root/"build"/"blackjack-ntpd-test.vhd"
script="key ntpd --check"+chr(92)+"r\nset run steps 50000000\nrun\ndisplay\nquit\n"
p=subprocess.run(["t32-run","--disk0",str(img)],input=script,text=True,capture_output=True,timeout=90)
out=p.stdout+p.stderr
expected="ntpd: server=time.example.test poll=128s"
ok=expected in out and "root@vm1:" in out.split(expected)[-1] and p.returncode==0
print(out[-700:])
print("PASS" if ok else "FAIL","ntpd configuration parse and return")
sys.exit(0 if ok else 1)
