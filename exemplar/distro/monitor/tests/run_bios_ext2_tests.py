#!/usr/bin/env python3
import os, subprocess, sys

def ck(ok, msg, out=''):
    print(('  PASS ' if ok else '  FAIL ') + msg)
    if not ok and out:
        print(out)
    return 0 if ok else 1

if len(sys.argv) != 3:
    print('usage: run_bios_ext2_tests.py <t32-run> <ext2.img>')
    sys.exit(2)
runner, ext2 = sys.argv[1:]
fails = 0
fails += ck(os.path.isfile(runner), 't32-run exists')
fails += ck(os.path.isfile(ext2) and os.path.getsize(ext2) > 0, 'Guppy EXT2 fixture exists')
if fails:
    sys.exit(1)

script = 'set run steps 3000000\nrun\ndisplay\nstatus\nquit\n'
p = subprocess.run([runner, '--disk0', os.path.abspath(ext2)], input=script,
                   text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                   timeout=30)
out = p.stdout
checks = [
    (p.returncode == 0, 'BIOS EXT2 execution succeeds'),
    ('T32 BIOS 0.0.10' in out, 'BIOS 0.0.10 boots'),
    ('DISK0 EXT2 detected' in out, 'BIOS classifies DISK0 as EXT2'),
    ('EXT2 /boot/kernel loaded - jumping' in out, 'BIOS resolves and loads /boot/kernel'),
    ('EXT2 KERNEL LOAD TEST' in out, 'EXT2-loaded kernel executes'),
    ('EXT2 kernel returned to BIOS' in out, 'test kernel returns to BIOS'),
    ('state=halted' in out, 'BIOS test halts cleanly'),
]
for ok, msg in checks:
    fails += ck(ok, msg, out if not ok else '')
print('T32 BIOS EXT2 phase 4: ' + ('PASS' if not fails else 'FAIL'))
sys.exit(1 if fails else 0)
