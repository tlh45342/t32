"""Pipeline regression against the disposable Blackjack VHD.
Expected to fail until pipe/pager scheduling is corrected.
"""
from pathlib import Path
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
image=root/'build/sprint5d-test.vhd'
commands=[('echo hello | more','hello'),('ls -la /bin | more','-rwx')]
failures=[]
for cmd,marker in commands:
    script='key '+cmd+'\\r\nset run steps 30000000\nrun\ndisplay\nquit\n'
    p=subprocess.run(['t32-run','--disk0',str(image)],input=script,text=True,capture_output=True,timeout=110)
    output=(p.stdout+p.stderr).replace('\r','')
    (root/'build'/('pipeline-'+cmd.split()[0]+'.log')).write_text(output)
    tail=output.split('root@vm1:'+cmd,1)[-1]
    ok=p.returncode==0 and marker in tail and 'root@vm1:' in tail
    print(('PASS' if ok else 'FAIL'),cmd,flush=True)
    if not ok: failures.append(cmd)
sys.exit(1 if failures else 0)
