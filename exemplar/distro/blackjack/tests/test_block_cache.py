#!/usr/bin/env python3
"""Guest EXT2 cache smoke and stats on isolated disposable raw image."""
from pathlib import Path
import subprocess,re,sys
root=Path(__file__).resolve().parents[1]
exe=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
disk=root/'build/cache-test.img'
script='set run steps 30000000\nrun\nkey ls -la\\r\nset run steps 10000000\nrun\ndisplay\ne 0x000e0100 8\nstatus\nquit\n'
p=subprocess.run([str(exe),'--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=120)
out=p.stdout+p.stderr
print(out[-1400:])
assert p.returncode==0
assert '.profile' in out and 'root@vm1:' in out
m=re.search(r'0x000e0100:\s*((?:[0-9A-Fa-f]{2}\s+){8})',out)
assert m, 'cache counters not readable'
b=bytes.fromhex(m.group(1))
hits=int.from_bytes(b[:4],'little')
misses=int.from_bytes(b[4:],'little')
print('CACHE HITS',hits,'MISSES',misses)
assert hits>0 and misses>0
print('PASS guest cache hit/miss and ls -la')
