"""End-to-end authoritative DNS over local UDP in a BLACKJACK guest."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
image=root/'build/blackjack.vhd'
script=(
 'key named &\\r\nset run steps 30000000\nrun\n'
 'key nslookup www.cnn.com\\r\nset run steps 30000000\nrun\n'
 'display\nstatus\nquit\n'
)
r=subprocess.run([str(runner),'--disk0',str(image)],input=script,text=True,capture_output=True,timeout=120)
out=r.stdout+r.stderr
print(out[-6000:])
for marker in ('named: loaded example.local','named: loaded google.com',
               'named: loaded cnn.com','named: listening UDP 53',
               'Server:  10.0.0.1','Name:    www.cnn.com','Address: 151.101.3.5'):
 assert marker in out,marker
assert r.returncode==0,r.returncode
print('PASS named resident and nslookup A query via UDP')
