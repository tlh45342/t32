from pathlib import Path
import subprocess,sys,re
root=Path(__file__).resolve().parents[1]
runner="t32-run"
img=root/"build"/"blackjack.vhd"
for name in ("getpid","lsblk"):
    script="key "+name+chr(92)+"r\nset run steps 50000000\nrun\ndisplay\nstatus\nquit\n"
    p=subprocess.run([runner,"--disk0",str(img)],input=script,text=True,capture_output=True,timeout=90)
    out=p.stdout+p.stderr
    print(name,"\n",out[-1000:])
    if name=="getpid":ok=bool(re.search(r"root@vm1:getpid\s*\d+\s*root@vm1:",out))
    else:ok="NAME       SIZE TYPE MOUNTPOINT" in out and "tda" in out
    print("PASS" if ok else "FAIL",name)
    if not ok:sys.exit(1)
