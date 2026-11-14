#!/usr/bin/env python3
import subprocess, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
RUN=ROOT.parents[2]/'vm'/'t32-run'/'bin'/'t32-run'; IMG=ROOT/'build'/'blackjack.img'
checks=[]
def check(n,v): checks.append(bool(v)); print(('PASS' if v else 'FAIL'),n)
def run_script(lines, timeout=110):
 p=subprocess.run([str(RUN),'--disk0',str(IMG)],input='\n'.join(lines)+'\n',text=True,capture_output=True,timeout=timeout)
 return p.stdout+p.stderr
x=run_script([
 'key sleep 120 &\\r\\n','key sleep 120 &\\r\\n','key sleep 120 &\\r\\n','set run steps 30000000','run',
 'key sleep 120 &\\r\\n','key sleep 120 &\\r\\n','key sleep 120 &\\r\\n','set run steps 30000000','run',
 'key ps\\r\\n','key kill -9 5\\r\\n','key ps\\r\\n','set run steps 10000000','run','display','status','quit'])
for pid in (3,4,5,6,7,8): check(f'PID {pid} created', f'{pid} 1 3 /bin/sleep' in x)
last=x.rsplit('PID PPID STATE COMMAND',1)[-1]
check('kill removes only selected PID', '5 1 3 /bin/sleep' not in last)
for pid in (3,4,6,7,8): check(f'PID {pid} survives kill', f'{pid} 1 3 /bin/sleep' in last)
y=run_script(['key echo hellp\\bo\\r\\n','set run steps 16000000','run','display','status','quit'],45)
check('backspace edits command buffer and display','echo hello' in y and '\nhello\n' in y)
ok=all(checks);print('Blackjack independent process spaces 0.0.31a: '+('PASS' if ok else 'FAIL'));sys.exit(0 if ok else 1)
