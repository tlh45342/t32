from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
exe=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
disk=root/'build/pipe-test.img'
script='set run steps 30000000\nrun\nkey /usr/local/bin/pipetest\\r\nset run steps 8000000\nrun\nkey echo $?\\r\nset run steps 1000000\nrun\ndisplay\nstatus\nquit\n'
p=subprocess.run([str(exe),'--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=120)
out=p.stdout+p.stderr
print(out[-1700:])
assert p.returncode==0
assert 'PIPE SPRINT1 PASS' in out, 'pipe kernel integration failed'
print('PASS pipe roundtrip, EAGAIN and EOF')
