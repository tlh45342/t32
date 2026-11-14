from pathlib import Path
import subprocess
r=Path(__file__).resolve().parents[1]
exe=r.parents[2]/'vm/t32-run/bin/t32-run.exe'
script='set run steps 30000000\nrun\nkey /usr/local/bin/pipeparent\\r\nset run steps 10000000\nrun\nkey echo $?\\r\nset run steps 1000000\nrun\ndisplay\nquit\n'
p=subprocess.run([str(exe),'--disk0',str(r/'build/pipe-inherit-test.img')],input=script,text=True,capture_output=True,timeout=120)
s=p.stdout+p.stderr
print(s[-1400:])
assert p.returncode==0
assert 'PIPE INHERIT PASS' in s
print('PASS child inherited pipe writer; parent observed data and EOF')
