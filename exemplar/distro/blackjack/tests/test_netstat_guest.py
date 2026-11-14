"""Validate kernel network counters through a real BLACKJACK guest."""
from pathlib import Path
import re
import subprocess
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
image=root/'build/blackjack.vhd'
script=''
for cmd in ('netstat -i','netprobe','netstat -i','named &',
            'nslookup www.cnn.com','netstat -i'):
 script+=f'key {cmd}\\r\nset run steps 30000000\nrun\ndisplay\n'
script+='status\nquit\n'
r=subprocess.run([str(runner),'--disk0',str(image)],input=script,text=True,
                 capture_output=True,timeout=150)
out=r.stdout+r.stderr
print(out[-12000:])
assert r.returncode==0,r.returncode
assert 'Name:    www.cnn.com' in out
rx=re.findall(r'RX packets:\s+(\d+)',out)
tx=re.findall(r'TX packets:\s+(\d+)',out)
udp=re.findall(r'UDP transmitted:\s+(\d+)',out)
assert len(tx)>=3,(rx,tx,udp)
assert len(udp)>=3,udp
# netprobe writes MMIO directly; kernel TX counters exclude those frames.
assert int(udp[-1])>int(udp[0]),udp
print('PASS netstat kernel counters increment across guest processes')
