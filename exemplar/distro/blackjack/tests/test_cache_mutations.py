#!/usr/bin/env python3
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
exe=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
disk=root/'build/cache-test.img'
script='set run steps 30000000\nrun\n'
for cmd in ('mkdir /root/cacheprobe','ls -la /root','rmdir /root/cacheprobe','ls -la /root'):
    script+='key '+cmd+'\\r\nset run steps 10000000\nrun\ndisplay\n'
script+='quit\n'
p=subprocess.run([str(exe),'--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=120)
out=p.stdout+p.stderr
print(out[-3500:])
assert p.returncode==0
assert 'cacheprobe' in out
assert 'rmdir: No such file' not in out
assert 'drwxr-xr-x' in out
print('PASS directory mutation smoke')
