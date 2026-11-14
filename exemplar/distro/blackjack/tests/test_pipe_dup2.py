from pathlib import Path
import subprocess
r=Path(__file__).resolve().parents[1]
exe=r.parents[2]/'vm/t32-run/bin/t32-run.exe'
script='set run steps 30000000\nrun\nkey /usr/local/bin/dup2test\\r\nset run steps 8000000\nrun\nkey echo $?\\r\nset run steps 1000000\nrun\ndisplay\nstatus\nquit\n'
p=subprocess.run([str(exe),'--disk0',str(r/'build/dup2-test.img')],input=script,text=True,capture_output=True,timeout=120)
out=p.stdout+p.stderr
print(out[-1800:])
assert p.returncode==0
assert 'PIPE DUP2 PASS' in out
print('PASS dup2 redirection, refcounts, EOF, invalid source, self dup')
