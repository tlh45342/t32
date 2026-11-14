#!/usr/bin/env python3
import os, subprocess, sys

def ck(ok, msg, out=''):
    print(('  PASS ' if ok else '  FAIL ') + msg)
    if not ok and out: print(out)
    return 0 if ok else 1

def run_case(runner, image, ext2, keys, steps):
    script = '\n'.join([
        'disk attach ' + os.path.abspath(image),
        'disk attach 1 ' + os.path.abspath(ext2),
        'key ' + keys,
        'set run steps ' + str(steps), 'run', 'display', 'status', 'quit', ''])
    p = subprocess.run([runner], input=script, text=True, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=30)
    return p.returncode, p.stdout

if len(sys.argv) != 4:
    print('usage: run_ext2_tests.py <t32-run> <monitor.img> <ext2.img>')
    sys.exit(2)
runner, image, ext2 = sys.argv[1:]
fails = 0
fails += ck(os.path.isfile(runner), 't32-run exists')
fails += ck(os.path.isfile(image) and os.path.getsize(image) > 0, 'SIMPLE-FLAT boot image exists')
fails += ck(os.path.isfile(ext2) and os.path.getsize(ext2) > 0, 'Guppy EXT2 fixture exists')
if fails: sys.exit(1)

rc, probe = run_case(runner, image, ext2, r'disk type 0\rdisk type 1\rext2 info 1\rhalt\r', 2500000)
probe_checks = [
    (rc == 0, 'T32 EXT2 probe execution succeeds'),
    ('T32 MONITOR 0.0.5' in probe, 'MONITOR 0.0.5 boots'),
    ('SIMPLE-FLAT' in probe, 'DISK0 classifies as SIMPLE-FLAT'),
    ('EXT2' in probe, 'DISK1 classifies as EXT2'),
    ('superblock: OK' in probe, 'EXT2 superblock validates'),
    ('root: OK' in probe, 'EXT2 root inode is readable'),
    ('/boot: FOUND' in probe, 'EXT2 root lookup finds /boot'),
    ('/boot/kernel: FOUND' in probe, 'EXT2 /boot lookup finds kernel'),
    ('boot path probe: PASS' in probe, 'EXT2 boot path probe completes'),
    ('state=halted' in probe, 'probe machine halts cleanly'),
]
for ok, msg in probe_checks: fails += ck(ok, msg, probe if not ok else '')

rc, boot = run_case(runner, image, ext2, r'ext2 boot 1\rhalt\r', 5000000)
boot_checks = [
    (rc == 0, 'T32 EXT2 load execution succeeds'),
    ('T32 MONITOR 0.0.5' in boot, 'MONITOR 0.0.5 boots for load test'),
    ('EXT2: /boot/kernel' in boot, 'loader resolves /boot/kernel'),
    ('loading @ 0x00040000' in boot, 'loader targets application slot'),
    ('load: OK' in boot, 'EXT2 kernel bytes load into application slot'),
    ('EXT2 KERNEL LOAD TEST' in boot, 'EXT2-loaded kernel executes'),
    ('EXT2 kernel returned' in boot, 'EXT2-loaded kernel returns to monitor'),
    ('state=halted' in boot, 'load-test machine halts cleanly'),
]
for ok, msg in boot_checks: fails += ck(ok, msg, boot if not ok else '')
print('T32 EXT2 boot-path phase 2: ' + ('PASS' if not fails else 'FAIL'))
sys.exit(1 if fails else 0)
