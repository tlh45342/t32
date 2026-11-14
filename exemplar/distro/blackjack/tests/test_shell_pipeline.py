"""Blackjack/T32 shell pipe regression: fail if either producer or pager stalls."""
from pathlib import Path
import subprocess
ROOT = Path(__file__).resolve().parents[1]
RUN = ROOT.parents[2] / 'vm/t32-run/bin/t32-run.exe'
IMAGE = ROOT / 'build/blackjack.img'
CASES = [('echo hello | more', 'hello'), ('ls -la /bin | more', 'ls')]
for command, marker in CASES:
    script = ('set run steps 30000000\nrun\nkey ' + command +
              '\\r\nset run steps 30000000\nrun\ndisplay\nquit\n')
    proc = subprocess.run([str(RUN), '--disk0', str(IMAGE)], input=script,
                          capture_output=True, text=True, timeout=120)
    output = (proc.stdout + proc.stderr).replace('\r', '')
    tail = output.split('root@vm1:' + command, 1)[-1]
    ok = proc.returncode == 0 and marker in tail and 'root@vm1:' in tail
    print(('PASS' if ok else 'FAIL'), command)
    if not ok: print(tail[-600:])
    assert ok, 'pipeline did not deliver output and return to shell'
