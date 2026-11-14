#!/usr/bin/env python3
"""Build BLACKJACK DNS programs from the distro's downstream C snapshots.

The compiler driver selects shared crt0 and runtime; no app start.s.
"""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[1]
canonical = root / 'downstream' / 'named' / 'src'
build = root / 'build'
build.mkdir(exist_ok=True)
for name in ('named', 'nslookup', 'test-receive', 'test-send'):
    source = canonical / (name + '.c')
    if not source.is_file():
        raise RuntimeError('Missing canonical DNS source: ' + str(source))
    output = build / (name + '.bin')
    subprocess.run(['t32-cc', '--blackjack', str(source), '-o', str(output)], cwd=root, check=True)
    if not output.is_file() or not output.stat().st_size:
        raise RuntimeError('Empty DNS binary: ' + str(output))
    print('PASS shared-crt0 native DNS', name, output.stat().st_size, 'bytes', flush=True)
