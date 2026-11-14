#!/usr/bin/env python3
"""Verify that ANSI foreground attributes follow their rows after scrolling."""
from pathlib import Path
import re
import subprocess
root=Path(__file__).resolve().parents[1]
disk=root/'build'/'sprint5a-test.img'
script='key ansi-colors\\r\nset run steps 30000000\nrun\ne 0x90008000 2000\ndisplay\nquit\n'
p=subprocess.run(['t32-run','--disk0',str(disk)],input=script,text=True,capture_output=True,timeout=100)
out=p.stdout+p.stderr
attributes=[]
for match in re.finditer(r'^0x90008[0-7][0-9a-f]{2}: ((?:[0-9a-f]{2} ?)+)$',out,re.M|re.I):
    attributes.extend(int(v,16) for v in match.group(1).split())
checks={'BRIGHT-RED':12,'BRIGHT-GREEN':10,'BRIGHT-BLUE':9,'BRIGHT-YELLOW':14,'BRIGHT-MAGENTA':13,'BRIGHT-CYAN':11}
lines=out.split('0x900087c0:')[-1].splitlines()[1:]
passed=p.returncode==0 and len(attributes)==2000
for row,line in enumerate(lines):
    for name,expected in checks.items():
        if line.startswith(name+' '):
            actual=attributes[row*80] & 15 if row<25 and len(attributes)==2000 else -1
            good=actual==expected
            print(('PASS' if good else 'FAIL'),name,'row',row,'attribute',actual,'expected',expected)
            passed &= good
print(('PASS' if passed else 'FAIL'),'ANSI scroll attribute alignment')
raise SystemExit(0 if passed else 1)
