#!/usr/bin/env python3
import os, subprocess, sys

def ck(ok,msg,out=''):
    print(('  PASS ' if ok else '  FAIL ')+msg)
    if not ok and out: print(out)
    return 0 if ok else 1

if len(sys.argv)!=4:
    print('usage: run_tests.py <t32-run> <monitor.img> <disk2.img>'); sys.exit(2)
runner,image,disk2=sys.argv[1:]
fails=0
fails+=ck(os.path.isfile(runner),'t32-run exists')
fails+=ck(os.path.isfile(image) and os.path.getsize(image)>0,'monitor distro image exists')
fails+=ck(os.path.isfile(disk2) and os.path.getsize(disk2)==8*1024*1024,'disk2.img exists at deterministic size')
with open(disk2,'rb') as f: sig=f.read(22)
fails+=ck(sig==b'T32 DISK2 TEST - LBA 0','disk2 LBA0 signature is deterministic')
if fails: sys.exit(1)
keys=r'disk\rdisk info 1\rdisk read 1 0\rls\rhalt\r'
script='\n'.join([
    'disk attach '+os.path.abspath(image),
    'disk attach 1 '+os.path.abspath(disk2),
    'key '+keys,
    'set run steps 900000','run','display','status','quit',''])
p=subprocess.run([runner],input=script,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=20)
out=p.stdout
checks=[
(p.returncode==0,'t32-run boot execution succeeds'),
('disk attached:' in out,'boot Disk0 attaches through compatibility path'),
('disk1 attached:' in out,'disk2.img attaches as VM DISK1'),
('T32 MONITOR 0.0.2' in out,'MONITOR 0.0.2 boots'),
('DISK0:' in out and 'DISK1:' in out,'monitor disk command enumerates both slots'),
(out.count('PRESENT')>=3,'monitor sees both disks present'),
('sectors:' in out and '16384' in out,'monitor reports DISK1 geometry'),
('first 32 bytes:' in out,'monitor raw sector read executes'),
('54 33 32 20 44 49 53 4B 32 20 54 45 53 54' in out,'monitor reads disk2 LBA0 signature'),
('BOOT.BIN' in out and 'NEXT.BIN' in out,'boot-disk ls still works after DISK1 access'),
('state=halted' in out,'machine halts cleanly')]
for ok,msg in checks: fails+=ck(ok,msg,out if not ok else '')
print('T32 Monitor storage phase 1: '+('PASS' if not fails else 'FAIL'))
sys.exit(1 if fails else 0)
