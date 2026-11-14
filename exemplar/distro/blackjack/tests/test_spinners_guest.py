#!/usr/bin/env python3
"""Verify cursor-independent spinner syscalls and cooperative scheduling."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
script='set run steps 12000000\nrun\n'
for cmd in ('spin1 --test &','spin2 --test &','ps'):
    script+=f'key {cmd}\\r\nset run steps 12000000\nrun\ndisplay\n'
script+='set run steps 12000000\nrun\ndisplay\nkey ps\\r\nset run steps 12000000\nrun\ndisplay\nstatus\nquit\n'
p=subprocess.run([str(runner),'--disk0',str(root/'build/blackjack.vhd')],input=script,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=90)
log=root/'build/spinners-guest.log'
log.write_text(p.stdout)
print('RUNNER',p.returncode)
for name in ('spin1','spin2'):
    marker=name+': PASS frames=32'
    found=marker in p.stdout
    print(name,'PASS marker',found)
    if not found:
        raise SystemExit('FAIL '+name+' did not finish 32 frames; see '+str(log))
if 'root@vm1:' not in p.stdout:
    raise SystemExit('FAIL shell prompt missing')
print('PASS both spinner processes run to completion while shell remains responsive')
