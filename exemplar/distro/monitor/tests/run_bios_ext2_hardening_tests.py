#!/usr/bin/env python3
import os, shutil, struct, subprocess, sys, tempfile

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

def root_block(image):
    with open(image, 'rb') as f:
        f.seek(4096 + 8)
        inode_table = struct.unpack('<I', f.read(4))[0]
        root_inode = inode_table * 4096 + 128  # inode #2, 128-byte inode
        f.seek(root_inode + 40)
        return struct.unpack('<I', f.read(4))[0]

if len(sys.argv) != 4:
    print('usage: run_bios_ext2_hardening_tests.py <t32-run> <ext2-indirect.img> <monitor.img>')
    sys.exit(2)
runner, indirect, sflat = sys.argv[1:]
fails = 0
fails += ck(os.path.isfile(runner), 't32-run exists')
fails += ck(os.path.getsize(indirect) == 16777216, 'indirect EXT2 fixture exists')
fails += ck(os.path.isfile(sflat), 'SIMPLE-FLAT regression image exists')
if fails: sys.exit(1)

rc, out = run(runner, indirect)
for ok, msg in [
    (rc == 0, 'large-kernel BIOS run succeeds'),
    ('T32 BIOS 0.0.10' in out, 'BIOS 0.0.10 boots'),
    ('DISK0 EXT2 detected' in out, 'EXT2 is classified'),
    ('EXT2 /boot/kernel loaded - jumping' in out, 'large /boot/kernel loads'),
    ('EXT2 INDIRECT LOAD TEST PASS' in out, 'data beyond direct-block boundary is present'),
    ('EXT2 kernel returned to BIOS' in out, 'large kernel returns to BIOS'),
    ('state=halted' in out, 'large-kernel test halts cleanly'),
]: fails += ck(ok, msg, out if not ok else '')

rc, out = run(runner, sflat, 1500000)
fails += ck('T32 BOOT 0.0.5' in out, 'SIMPLE-FLAT boot path still reaches BOOT', out)

with tempfile.TemporaryDirectory() as td:
    bad_magic = os.path.join(td, 'bad-magic.img')
    shutil.copyfile(indirect, bad_magic)
    with open(bad_magic, 'r+b') as f:
        f.seek(1024 + 56); f.write(b'\0\0')
    rc, out = run(runner, bad_magic, 500000)
    fails += ck('state=halted' in out and 'EXT2 /boot/kernel loaded' not in out,
                'bad EXT2 magic fails closed', out)

    bad_geom = os.path.join(td, 'bad-geometry.img')
    shutil.copyfile(indirect, bad_geom)
    with open(bad_geom, 'r+b') as f:
        f.seek(1024 + 24); f.write(struct.pack('<I', 1))  # 2048-byte blocks unsupported
    rc, out = run(runner, bad_geom, 500000)
    fails += ck('EXT2 geometry unsupported' in out and 'state=halted' in out,
                'unsupported EXT2 geometry is rejected cleanly', out)

    bad_dir = os.path.join(td, 'bad-directory.img')
    shutil.copyfile(indirect, bad_dir)
    rb = root_block(bad_dir)
    with open(bad_dir, 'r+b') as f:
        f.seek(rb * 4096 + 4); f.write(b'\0\0')  # first dirent rec_len = 0
    rc, out = run(runner, bad_dir, 500000)
    fails += ck('EXT2 /boot not found' in out and 'state=halted' in out,
                'corrupt directory record fails closed', out)

print('T32 BIOS EXT2 hardening: ' + ('PASS' if not fails else 'FAIL'))
sys.exit(1 if fails else 0)
