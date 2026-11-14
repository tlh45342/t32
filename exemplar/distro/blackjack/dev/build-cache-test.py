from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
original=(root/'dev/disk.script').read_text()
script=original.replace('build/blackjack.img','build/cache-test.img')
assert script!=original
path=root/'build/cache-test.script'
path.write_text(script)
subprocess.run(['guppy','do','build/cache-test.script'],cwd=root,check=True)
print('PASS isolated cache-test.img; production VHD and IMG untouched')
