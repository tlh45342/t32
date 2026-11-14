from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
exe=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
image=root/'build/blackjack.img'
for command,expected in [('ls /bin','ping   sh'),('ls -l /bin','root root'),('ls -1 /bin','ping\nsh')]:
    script='set run steps 30000000\nrun\nkey '+command+'\\r\nset run steps 12000000\nrun\nkey echo $?\\r\nset run steps 3000000\nrun\ndisplay\nquit\n'
    p=subprocess.run([str(exe),'--disk0',str(image)],input=script,text=True,capture_output=True,timeout=120)
    output=(p.stdout+p.stderr).replace('\r','')
    assert p.returncode==0 and expected in output and 'echo $?\n0\n' in output,(command,output[-1600:])
    print('PASS',command)
