#!/usr/bin/env python3
import subprocess, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
RUN=ROOT.parents[2]/'vm'/'t32-run'/'bin'/'t32-run'
IMG=ROOT/'build'/'blackjack.img'
checks=[]
def check(n,v): checks.append(bool(v)); print(('PASS' if v else 'FAIL'),n)
def boot(cmds,steps=30000000):
 s=''.join('key '+c+'\\r\\n' for c in cmds)+f'set run steps {steps}\nrun\ndisplay\nstatus\nquit\n'
 p=subprocess.run([str(RUN),'--disk0',str(IMG)],input=s,text=True,capture_output=True,timeout=70)
 return p.stdout+p.stderr
x=boot(['sleep 120 &','kill -9 3','exit'])
check('background launch returns PID', '# sleep 120 &\n[3]\n#' in x)
check('kill -9 terminates background child', '# kill -9 3\n# exit' in x)
check('shell survives background kill', 'EXT2 kernel returned to BIOS' in x and 'unknown opcode' not in x)
x=boot(['mem -f','exit'])
check('mem -f reports installed RAM', 'Mem: total 1048576' in x and 'free 524288' in x)
x=boot(['shutdown -h'],15000000)
check('shutdown -h requests platform poweroff', 'System halted.' in x and 'reason=platform power off requested' in x)
ok=all(checks); print('Blackjack process/system 0.0.31a: '+('PASS' if ok else 'FAIL')); sys.exit(0 if ok else 1)
