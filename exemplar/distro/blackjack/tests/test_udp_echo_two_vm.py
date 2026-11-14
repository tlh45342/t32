"""Run the one-shot UDP echo diagnostics across two independent T32 guests."""
from pathlib import Path
import subprocess,sys,time,socket
root=Path(__file__).resolve().parents[1]
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
switch=Path('O:/Switchyard/switchyardd.py')
daemon=None
vms=[]
def launch(name,mac,disk,commands):
 p=subprocess.Popen([str(runner),'--mac',mac,'--disk0',str(root/'build'/disk),'--net','127.0.0.1'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,bufsize=1)
 vms.append((name,p))
 script=''
 for cmd in commands:
  script+=f'key {cmd}\\r\nset run steps 30000000\nrun\ndisplay\n'
 script+='status\nquit\n'
 p.stdin.write(script);p.stdin.flush();p.stdin.close()
 return p
try:
 sock=socket.socket();sock.settimeout(0.5)
 try: sock.connect(('127.0.0.1',9999));external=True
 except OSError: external=False
 sock.close()
 if not external:
  daemon=subprocess.Popen([sys.executable,str(switch)],cwd=str(switch.parent),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
  time.sleep(1)
 launch('VM1','02:53:59:00:02:01','blackjack.vhd',['test-receive &','netstat -i','netstat -i','netstat -i'])
 time.sleep(0.4)
 launch('VM2','02:53:59:00:02:02','vm2.vhd',['netstat -i','test-send','netstat -i'])
 outputs={}
 for name,p in vms:
  out=p.stdout.read();outputs[name]=out
  print('\n===== '+name+' =====\n'+out[-18000:])
  print('EXIT',p.wait(timeout=15))
 print('RECEIVER_ECHO', 'test-receive: echoing 13 bytes' in outputs['VM1'])
 print('SENDER_PASS', 'test-send: PASS (echo verified)' in outputs['VM2'])
 if 'test-send: PASS (echo verified)' not in outputs['VM2']:sys.exit(1)
finally:
 for _,p in vms:
  if p.poll() is None:p.kill()
 if daemon is not None:daemon.terminate()
