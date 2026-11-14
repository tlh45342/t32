#!/usr/bin/env python3
"""Package T32 hexdump from the util-linux source adaptation."""
from pathlib import Path
import shutil
import subprocess
root=Path(__file__).resolve().parents[1]
stage=root/'build/packages/linux-util'
deb=root/'build/linux-util.deb'
if stage.exists():shutil.rmtree(stage)
(stage/'DEBIAN').mkdir(parents=True)
(stage/'DEBIAN/control').write_text('Package: linux-util\nVersion: 0.0.1\nArchitecture: t32\nMaintainer: Blackjack Development\nDescription: Blackjack/T32 Linux-style utilities\n')
source=root/'build/hexdump.bin'
if not source.is_file():raise SystemExit('Missing build/hexdump.bin')
target=stage/'usr/bin/hexdump'
target.parent.mkdir(parents=True)
shutil.copyfile(source,target)
target.chmod(0o755)
subprocess.run(['guppy','dpkg-deb','--build',str(stage),str(deb)],cwd=root,check=True)
subprocess.run(['guppy','pkg','info','local:'+str(deb)],cwd=root,check=True)
print('PASS linux-util package',deb)
