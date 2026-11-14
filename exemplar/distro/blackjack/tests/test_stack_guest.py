#!/usr/bin/env python3
"""Guest nested-frame regression plus static process-stack layout assertions."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
kernel=(root/'src/main.c').read_text()
assert 'return 0x00080000+(slot-1)*8192-4' in kernel
assert 'return 0x00080000+(slot-2)*8192' in kernel
assert 'return 0x0007C000' in kernel
runner=root.parents[2]/'vm/t32-run/bin/t32-run.exe'
script='key stackprobe\\r\nset run steps 30000000\nrun\ndisplay\nstatus\nquit\n'
r=subprocess.run([str(runner),'--disk0',str(root/'build/blackjack.vhd')],input=script,capture_output=True,text=True,timeout=90)
out=r.stdout+r.stderr
if r.returncode or 'stackprobe: PASS' not in out:
 print(out[-4000:]);raise SystemExit('FAIL nested stack frames')
print('PASS child stack layout and nested C frames')
