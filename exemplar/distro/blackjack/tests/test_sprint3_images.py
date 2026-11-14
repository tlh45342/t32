#!/usr/bin/env python3
"""Sprint 3: boot and utility smoke tests for both disposable raw images."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
checks={
 'wc /etc/hostname':lambda host:f'1 1 4 /etc/hostname',
 'wc /etc/hostname /etc/hostname':lambda host:'2 2 8 total',
 'hexdump -p /etc/hostname':lambda host:host.encode().hex()+'0a',
 'hexdump -w 2 /etc/hostname':lambda host:'00000002:',
 'cat /etc/hostname':lambda host:host,
}
fail=0
for name,host in [('blackjack','vm1'),('vm2','vm2')]:
 disk=root/'build'/f'{name}.img'
 for command,expect in checks.items():
  script=f'key {command}\\r\nset run steps 12000000\nrun\ndisplay\nquit\n'
  p=subprocess.run(['t32-run','--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=90,cwd=root)
  output=p.stdout+p.stderr
  expected=expect(host)
  ok=p.returncode==0 and expected in output and '[ERROR]' not in output and f'root@{host}:' in output
  print('PASS' if ok else 'FAIL',name,command,flush=True)
  if not ok:print(output[-1000:]);fail+=1
print('FAILURES',fail)
raise SystemExit(1 if fail else 0)
