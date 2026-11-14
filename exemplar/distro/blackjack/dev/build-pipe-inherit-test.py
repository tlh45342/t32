from pathlib import Path
import subprocess
r=Path(__file__).resolve().parents[1]
def run(*args):subprocess.run(args,cwd=r,check=True)
for name in ('pipeparent','pipechild'):
 run('t32-cc','-S',f'apps/{name}/main.c','-o',f'build/{name}-main.s')
 run('t32-as','-f','obj',f'build/{name}-main.s','-o',f'build/{name}-main.o')
 run('t32-ld','-Ttext','0x00068000',str(Path.home()/'.local/lib/t32/crt0-blackjack.o'),f'build/{name}-main.o','O:/t32/runtime/libt32/build/libt32.a','-o',f'build/{name}.bin')
s=(r/'dev/disk.script').read_text().replace('build/blackjack.img','build/pipe-inherit-test.img').replace('do dev/disk-common.script','do dev/disk-common.script\nlcp build/pipeparent.bin /usr/local/bin/pipeparent\nlcp build/pipechild.bin /usr/local/bin/pipechild')
(r/'build/pipe-inherit-test.script').write_text(s)
run('guppy','do','build/pipe-inherit-test.script')
print('PASS isolated pipe inheritance image')
