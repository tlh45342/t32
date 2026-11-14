#!/usr/bin/env python3
import os, shutil, subprocess, sys, tempfile

def ck(ok, msg, out=''):
    print(('  PASS ' if ok else '  FAIL ') + msg)
    if not ok and out:
        print(out)
    return 0 if ok else 1

def run(runner, image, steps=5000000):
    script = f'set run steps {steps}\nrun\ndisplay\nstatus\nquit\n'
    p = subprocess.run([runner, '--disk0', os.path.abspath(image)], input=script,
                       text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       timeout=45)
    return p.returncode, p.stdout

if len(sys.argv) != 4:
    print('usage: run_bios_gpt_ext2_tests.py <t32-run> <gpt-ext2.img> <whole-ext2.img>')
    sys.exit(2)
runner, gpt, whole = sys.argv[1:]
fails = 0
fails += ck(os.path.isfile(runner), 't32-run exists')
fails += ck(os.path.getsize(gpt) == 33554432, 'GPT EXT2 fixture exists')
fails += ck(os.path.isfile(whole), 'whole-disk EXT2 regression fixture exists')
if fails: sys.exit(1)

rc, out = run(runner, gpt)
for ok, msg in [
    (rc == 0, 'GPT BIOS run succeeds'),
    ('T32 BIOS 0.0.11' in out, 'BIOS 0.0.11 boots'),
    ('DISK0 GPT/EXT2 detected' in out, 'GPT and partitioned EXT2 are classified'),
    ('EXT2 /boot/kernel loaded - jumping' in out, 'GPT /boot/kernel loads'),
    ('EXT2 INDIRECT LOAD TEST PASS' in out, 'partition-relative direct + indirect data loads'),
    ('EXT2 kernel returned to BIOS' in out, 'GPT-loaded kernel returns to BIOS'),
    ('state=halted' in out, 'GPT test halts cleanly'),
]: fails += ck(ok, msg, out if not ok else '')

rc, out = run(runner, whole)
fails += ck('DISK0 EXT2 detected' in out and 'EXT2 INDIRECT LOAD TEST PASS' in out,
            'whole-disk EXT2 boot path remains intact', out)

with tempfile.TemporaryDirectory() as td:
    bad = os.path.join(td, 'bad-gpt.img')
    shutil.copyfile(gpt, bad)
    with open(bad, 'r+b') as f:
        f.seek(512); f.write(b'BAD GPT!')
    rc, out = run(runner, bad, 500000)
    fails += ck('DISK0 GPT invalid or unsupported' in out and 'state=halted' in out,
                'bad GPT signature fails closed', out)

    badfs = os.path.join(td, 'bad-gpt-ext2.img')
    shutil.copyfile(gpt, badfs)
    # Fixture partition starts at LBA 2048; EXT2 magic is +1024+56 bytes.
    with open(badfs, 'r+b') as f:
        f.seek(2048 * 512 + 1024 + 56); f.write(b'\0\0')
    rc, out = run(runner, badfs, 500000)
    fails += ck('DISK0 GPT partition is not EXT2' in out and 'state=halted' in out,
                'GPT partition with bad EXT2 magic fails closed', out)

print('T32 BIOS GPT/EXT2 phase 5: ' + ('PASS' if not fails else 'FAIL'))
sys.exit(1 if fails else 0)
