#!/usr/bin/env python3
"""Run packaged wc/hexdump commands on a disposable Blackjack disk."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
disk=root/'build/sprint5a-test.img'
cases={
 'wc /etc/hostname':'1 1 4 /etc/hostname',
 'wc -c /etc/hostname':'4 /etc/hostname',
 'wc /etc/hostname /etc/hostname':'2 2 8 total',
 'wc -l /etc/hostname /etc/hostname':'2 total',
 'wc -w /etc/hostname /etc/hostname':'2 total',
 'hexdump /etc/hostname':'76 6d 31 0a',
 'hexdump -p /etc/hostname':'766d310a',
 'hexdump -w 2 /etc/hostname':'00000002: 31 0a  | 1.',
 'hexdump -w 1 /etc/hostname':'00000003: 0a  | .',
 'hexdump -d -s 1 -n 2 /etc/hostname':'00000001: 6d 31',
 'hexdump -w 32 /etc/hostname':'00000000: 76 6d 31 0a',
 'hexdump -n 4 /etc/hostname':'76 6d 31 0a',
}
failed=0
for command,expected in cases.items():
 script='key '+command+'\\r\nset run steps 12000000\nrun\ndisplay\nquit\n'
 p=subprocess.run(['t32-run','--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=60)
 out=p.stdout+p.stderr
 ok=p.returncode==0 and expected in out and '[ERROR]' not in out
 print(('PASS' if ok else 'FAIL'),command)
 if not ok:print(out[-700:]);failed+=1
raise SystemExit(1 if failed else 0)
