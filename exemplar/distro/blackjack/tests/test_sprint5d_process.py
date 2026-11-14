from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[1]
script='key getpid\\r\nset run steps 12000000\nrun\nkey getpid\\r\nset run steps 12000000\nrun\nkey echo SCHED5B\\r\nset run steps 12000000\nrun\ndisplay\nquit\n'
p=subprocess.run(['t32-run','--disk0',str(r/'build/sprint5d-test.vhd')],input=script,text=True,capture_output=True,timeout=100)
out=p.stdout+p.stderr
(r/'build/sprint5d-process.log').write_text(out)
print(out[-1400:]);print('runner:',p.returncode,'getpid commands:',out.count('root@vm1:getpid'),'echo:', 'SCHED5B\n' in out)
sys.exit(0 if p.returncode==0 and out.count('root@vm1:getpid')>=2 and 'SCHED5B\n' in out else 1)
