"""Two real concurrent T32 guests connected to a private Switchyard fabric."""
from pathlib import Path
import subprocess,sys,time,socket
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
switch=Path('O:/Switchyard/switchyardd.py')
host='127.0.0.1'
daemon=None
vms=[]
def launch(name,mac,disk,commands):
 p=subprocess.Popen([str(runner),'--mac',mac,'--disk0',str(root/'build'/disk),'--net',host],
    stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
    text=True,bufsize=1)
 vms.append((name,p))
 # A command is queued, then the CPU is run; both processes remain connected
 # while the other VM executes.
 script=''
 for cmd in commands:
  script+=f'key {cmd}\\r\nset run steps 30000000\nrun\ndisplay\n'
 script+='status\nquit\n'
 p.stdin.write(script);p.stdin.flush();p.stdin.close()
 return p
try:
 sock=socket.socket();sock.settimeout(0.5)
 try: sock.connect((host,9999));external=True
 except OSError: external=False
 sock.close()
 if not external:
  daemon=subprocess.Popen([sys.executable,str(switch)],cwd=str(switch.parent),
       stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
  time.sleep(1)
 a=launch('VM1','02:53:59:00:02:01','blackjack.vhd',
       ['named &','netstat -i','netstat -i','netstat -i'])
 time.sleep(0.25)
 b=launch('VM2','02:53:59:00:02:02','vm2.vhd',
       ['netstat -i','nslookup www.cnn.com','netstat -i'])
 for name,p in vms:
  try: out=p.stdout.read()
  except Exception as e: out=str(e)
  print('\n===== '+name+' =====\n'+out[-16000:])
  print('EXIT',p.wait(timeout=15))
  if name=='VM1': assert 'named: listening UDP 53' in out
  if name=='VM2': assert 'Name:    www.cnn.com' in out and 'Address: 151.101.3.5' in out
 print('PASS cross-VM DNS lookup')
finally:
 for _,p in vms:
  if p.poll() is None:p.kill()
 if daemon is not None:daemon.terminate()
