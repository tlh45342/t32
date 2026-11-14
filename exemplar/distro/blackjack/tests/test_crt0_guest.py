#!/usr/bin/env python3
"""Regression: compiler-linked BLACKJACK crt0 and exit syscall."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[1]
assert not list((root / 'apps').glob('*/start.s')), 'Legacy app startup still present'
runner = root.parents[2] / 'vm/t32-run/bin/t32-run.exe'
image = root / 'build/blackjack.vhd'
script = 'key hello-crt0\\r\nset run steps 30000000\nrun\ndisplay\nstatus\nquit\n'
result = subprocess.run([str(runner), '--disk0', str(image)], input=script, capture_output=True, text=True, timeout=90)
output = result.stdout + result.stderr
if result.returncode or 'Hello from /usr/local/bin/hello' not in output:
    print(output[-4000:]); raise SystemExit('FAIL BLACKJACK crt0 hello')
print('PASS BLACKJACK crt0 hello and return to shell')
