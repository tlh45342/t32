from pathlib import Path
import subprocess,time
root=Path(__file__).resolve().parents[1]
exe=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
for disk in ('blackjack.img','cache-test.img'):
    path=root/'build'/disk
    for command in ('date','ls','ls -la'):
        script='set run steps 30000000\nrun\nkey '+command+'\\r\nset run steps 100000\n'+('run\ndisplay\nstatus\n'*80)+'quit\n'
        start=time.perf_counter()
        p=subprocess.run([str(exe),'--disk0',str(path)],input=script,text=True,capture_output=True,timeout=120)
        frames=p.stdout.split('state=stopped')
        count=next((i for i in range(1,len(frames)) if frames[i-1].count('root@vm1:')>=2),None)
        print(disk,command,'instructions',count*100000 if count else None,'total',round(time.perf_counter()-start,3),'rc',p.returncode,flush=True)
