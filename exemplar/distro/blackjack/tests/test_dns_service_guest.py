"""Service UID and multi-zone DNS integration regression."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
image=root/'build/blackjack.vhd'
commands=['service named start','ps aux','nslookup www.cnn.com',
          'nslookup www.google.com','nslookup www.example.local',
          'nslookup nonexistent.cnn.com']
script=''
for command in commands:
 script+=f'key {command}\\r\nset run steps 30000000\nrun\ndisplay\n'
script+='display\nstatus\nquit\n'
r=subprocess.run([str(runner),'--disk0',str(image)],input=script,
                 text=True,capture_output=True,timeout=120)
out=r.stdout+r.stderr
print(out[-9000:])
for marker in ('named: started as UID 53','named: listening UDP 53',
               'USER PID PPID STAT COMMAND','named ',
               'Name:    www.cnn.com','Address: 151.101.3.5',
               'Name:    www.google.com','Address: 142.250.72.14',
               'Name:    www.example.local','Address: 10.0.0.10',
               'nslookup: no A record'):
 assert marker in out,marker
assert r.returncode==0,r.returncode
print('PASS service named UID and three-zone nslookup')
