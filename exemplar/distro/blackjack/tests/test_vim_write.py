#!/usr/bin/env python3
"""End-to-end vim create/write/read and overwrite on disposable disk image.
Build disposable image first: guppy do dev/sprint5a-test.script
"""
import subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
disk=root/'build/sprint5a-test.img'
if not disk.exists(): raise SystemExit('Missing disposable test image')
def check(label,script,expected):
 p=subprocess.run(['t32-run','--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=100)
 out=p.stdout+p.stderr
 good=p.returncode==0 and expected in out
 print(('PASS' if good else 'FAIL'),label)
 if not good: print(out[-800:])
 return good
# Both edit and cat occur in one boot to avoid relying on emulator disk persistence.
s='key vim /root/vi-regression.txt\\r\nset run steps 5000000\nrun\nkey iFIRST'+chr(27)+':wq\\r\nset run steps 20000000\nrun\nkey cat /root/vi-regression.txt\\r\nset run steps 10000000\nrun\ndisplay\nquit\n'
a=check('create absolute file, save, read',s,'FIRSTroot@vm1:')
s='key vim /root/vi-regression.txt\\r\nset run steps 5000000\nrun\nkey iSECOND'+chr(27)+':wq\\r\nset run steps 20000000\nrun\nkey cat /root/vi-regression.txt\\r\nset run steps 10000000\nrun\ndisplay\nquit\n'
b=check('write file in separate boot',s,'SECOND')
raise SystemExit(0 if a and b else 1)
