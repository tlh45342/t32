from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
s=(root/'dev/disk.script').read_text()
s=s.replace('build/blackjack.img','build/pipe-test.img')
s=s.replace('do dev/disk-common.script','do dev/disk-common.script\nlcp build/pipetest.bin /usr/local/bin/pipetest')
assert 'pipe-test.img' in s and 'lcp build/pipetest.bin' in s
(root/'build/pipe-test.script').write_text(s)
subprocess.run(['guppy','do','build/pipe-test.script'],cwd=root,check=True)
print('PASS isolated pipe-test.img')
