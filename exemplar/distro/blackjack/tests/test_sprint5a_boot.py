from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[1]
image=r/'build/sprint5a-test.vhd'
if not image.is_file(): sys.exit('FAIL missing disposable VHD; run guppy do dev/sprint5a-test.script and qemu-img convert')
script='key echo SPRINT5A\\r\nset run steps 30000000\nrun\ndisplay\nstatus\nquit\n'
p=subprocess.run(['t32-run','--disk0',str(image)],input=script,text=True,capture_output=True,timeout=100)
out=p.stdout+p.stderr
(r/'build/sprint5a-boot.log').write_text(out)
assert p.returncode==0, 'runner returned '+str(p.returncode)
assert 'EXT2-fs (tda1): mounted filesystem read-write' in out, 'filesystem mount missing'
assert 'root@vm1:' in out, 'shell prompt missing'
assert 'SPRINT5A\n' in out, 'echo marker missing'
print('PASS rebuilt disposable Blackjack kernel: mount, shell, echo')
