#!/usr/bin/env python3
import os, subprocess, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
T32=ROOT.parents[2]
RUN=T32/'vm'/'t32-run'/'bin'/('t32-run.exe' if os.name=='nt' else 't32-run')
IMG=ROOT/'build'/'blackjack.img'
checks=[]
def check(n,v): checks.append(bool(v)); print(('PASS' if v else 'FAIL'),n)
def boot(cmd,steps=30000000):
 s='key '+cmd+'\\r\\n\n'+f'set run steps {steps}\nrun\ndisplay\nstatus\nquit\n'
 p=subprocess.run([str(RUN),'--disk0',str(IMG)],input=s,text=True,capture_output=True,timeout=35)
 return p.stdout+p.stderr
x=boot('ls /bin'); check('userspace ls via directory FD/getdents','sh\ncat\nls\n' in x and 'BLACKJACK/T32 0.0.32' in x)
x=boot('ls -la /bin'); check('ls -la metadata via stat','root root' in x and '2026-' in x and ' sh\n' in x)
x=boot('which cat'); check('which finds /bin/cat','/bin/cat' in x)
x=boot('which vi'); check('which finds /usr/bin/vi','/usr/bin/vi' in x)
x=boot('stat /etc/motd'); check('stat exposes inode metadata','File: /etc/motd' in x and 'Inode:' in x and 'Size: 25' in x)
ok=all(checks); print('Blackjack filesystem API 0.0.32: '+('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
