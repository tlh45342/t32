#!/usr/bin/env python3
"""Stage compiled Blackjack/T32 utilities and ask Guppy to build coreutils.deb."""
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
stage = root / 'build' / 'packages' / 'coreutils'
deb = root / 'build' / 'coreutils.deb'
# Explicit manifest: do not accidentally package shell, test apps, or kernel.
programs = {
    'cat': 'bin', 'ls': 'bin', 'mkdir': 'bin', 'rmdir': 'bin',
    'rm': 'bin', 'more': 'bin', 'true': 'bin', 'false': 'bin',
    'echo': 'bin', 'sleep': 'bin', 'kill': 'bin', 'date': 'bin', 'wc': 'usr/bin',
    'clear': 'usr/bin', 'which': 'usr/bin', 'stat': 'usr/bin',
    'shutdown': 'sbin',
}
if stage.exists():
    shutil.rmtree(stage)
(stage / 'DEBIAN').mkdir(parents=True)
(stage / 'DEBIAN' / 'control').write_text(
    'Package: coreutils\nVersion: 0.0.1\nArchitecture: t32\n'
    'Maintainer: Blackjack Development\n'
    'Description: Blackjack/T32 core command-line utilities\n'
)
for name, directory in programs.items():
    binary = root / 'build' / (name + '.bin')
    if not binary.is_file():
        raise SystemExit('Missing compiled core utility: ' + str(binary))
    target = stage / directory / name
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(binary, target)
    target.chmod(0o755)
subprocess.run(['guppy', 'dpkg-deb', '--build', str(stage), str(deb)],
               cwd=root, check=True)
subprocess.run(['guppy', 'pkg', 'info', 'local:' + str(deb)],
               cwd=root, check=True)
print('PASS Guppy coreutils package:', deb, 'programs:', len(programs))
