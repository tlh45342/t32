#!/usr/bin/env python3
"""Check external /bin/ps and kernel-reported process owners."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[1]
runner = root.parents[2] / 'vm/t32-run/bin/t32-run.exe'
image = root / 'build/blackjack-ps-test.vhd'
cases = [
    ('ps', ['PID PPID STATE COMMAND', '/bin/ps']),
    ('ps aux', ['USER PID PPID STAT COMMAND', 'root', '/bin/ps']),
    ('service named start', ['named: started as UID 53', 'named ', '/usr/sbin/named']),
]
for command, expected in cases:
    script = 'key ' + command + '\r\nset run steps 30000000\nrun\n'
    if command == 'service named start':
        script += 'key ps aux\r\nset run steps 30000000\nrun\n'
    script += 'display\nstatus\nquit\n'
    result = subprocess.run([str(runner), '--disk0', str(image)], input=script,
                            text=True, capture_output=True, timeout=120)
    output = result.stdout + result.stderr
    print(command, output[-2600:], flush=True)
    assert result.returncode == 0
    for item in expected:
        assert item in output, (command, item)
print('PASS external ps and named process ownership')
