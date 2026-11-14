from pathlib import Path
import subprocess
root=Path('O:/t32/exemplar/distro/blackjack')
runner=Path('O:/t32/vm/t32-run/bin/t32-run.exe')
image=root/'build/blackjack-named-uid-test.vhd'
cases=[
 ('ps aux', 'key ps aux\\r\nset run steps 30000000\nrun\ndisplay\nstatus\nquit\n', ['USER PID PPID STAT COMMAND','root 1']),
 ('service named start; ps aux', 'key service named start\\r\nset run steps 30000000\nrun\nkey ps aux\\r\nset run steps 30000000\nrun\ndisplay\nstatus\nquit\n', ['named: started as UID 53','USER PID PPID STAT COMMAND','named']),
]
for cmd,script,checks in cases:
 r=subprocess.run([str(runner),'--disk0',str(image)],input=script,text=True,capture_output=True,timeout=90)
 out=r.stdout+r.stderr
 print('CASE',cmd,'rc',r.returncode)
 print(out[-3500:])
 for value in checks:
  assert value in out,(cmd,value)
print('PASS guest ps aux and named UID')
