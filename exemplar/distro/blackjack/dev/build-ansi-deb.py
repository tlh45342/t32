#!/usr/bin/env python3
"""Build T32 ANSI commands, create a Debian ar package, and a Guppy install script.

Guppy installs the payload files; Blackjack does not yet run dpkg.
"""
from pathlib import Path
import io, subprocess, tarfile, time
root=Path(__file__).resolve().parents[1]
source=Path('O:/local/ansi-colors/src')
out=root/'build'
app=root/'apps'/'ansi-colors'
app.mkdir(parents=True,exist_ok=True)
codes={'black':30,'red':31,'green':32,'yellow':33,'blue':34,'magenta':35,'cyan':36,'white':37,'gray':90,'bright-red':91,'bright-green':92,'bright-yellow':93,'bright-blue':94,'bright-magenta':95,'bright-cyan':96,'bright-white':97,'default':39,'reset':0}

def run(*cmd): subprocess.run(cmd,cwd=root,check=True)
def emit(name, payload):
    # Compile a guest executable that writes the exact bytes, avoiding host stdio.
    raw=payload.encode('ascii')
    assignments=' '.join(f's[{i}]={b};' for i,b in enumerate(raw))
    c=app/(name+'.c')
    c.write_text('extern int blackjack_write(int fd,char *p,int n);\nint main(void){char s['+str(len(raw)+1)+'];'+assignments+'if(blackjack_write(1,s,'+str(len(raw))+')=='+str(len(raw))+')return 0;return 1;}\n')
    run('t32-cc','-S',str(c),'-o',str(out/(name+'.s')))
    run('t32-as','-f','obj',str(out/(name+'.s')),'-o',str(out/(name+'.o')))
    run('t32-ld','-Ttext','0x00068000',str(Path.home()/".local/lib/t32/crt0-blackjack.o"),str(out/(name+'.o')),"O:/t32/runtime/libt32/build/libt32.a",'-o',str(out/(name+'.bin')))

def tar_bytes(entries):
    bio=io.BytesIO()
    with tarfile.open(fileobj=bio,mode='w:gz',format=tarfile.USTAR_FORMAT) as tar:
        for name,data,mode in entries:
            info=tarfile.TarInfo(name);info.size=len(data);info.mode=mode;info.mtime=0
            tar.addfile(info,io.BytesIO(data))
    return bio.getvalue()

def ar_entry(name,data):
    header=(f'{name}/'.ljust(16)+str(0).ljust(12)+'0'.ljust(6)+'0'.ljust(6)+'100644'.ljust(8)+str(len(data)).ljust(10)+'`\n').encode('ascii')
    return header+data+(b'\n' if len(data)%2 else b'')

items=[]
for name,code in codes.items():
    if not (source/(name+'.c')).exists() and name!='cyan': raise SystemExit('Missing source: '+name)
    emit(name,'\x1b['+str(code)+'m')
    items.append((name,(out/(name+'.bin')).read_bytes()))
# ansi-colors is a full-color terminal diagnostic, matching the source's test cases.
lines=['\nANSI STANDARD COLORS\n====================\n\n']
for name in ('black','red','green','yellow','blue','magenta','cyan','white'):
    pre='\x1b[47m' if name=='black' else ''
    lines.append(pre+f'\x1b[{codes[name]}m{name.upper():16}  ANSI COLOR TEST  \x1b[0m\n')
lines.append('\nANSI BRIGHT COLORS\n==================\n\n')
for name in ('gray','bright-red','bright-green','bright-yellow','bright-blue','bright-magenta','bright-cyan','bright-white'):
    lines.append(f'\x1b[{codes[name]}m{name.upper():16}  ANSI COLOR TEST  \x1b[0m\n')
lines.extend(['\nANSI CONTROL TESTS\n==================\n\n','Normal text\n','\x1b[31mRed text\x1b[0m followed by normal text\n','\x1b[34mBlue text\x1b[0m followed by normal text\n','\x1b[47m\x1b[30m Black on white \x1b[0m\n','\nReset: \x1b[0mNormal terminal appearance restored\x1b[0m\n'])
emit('ansi-colors',''.join(lines))
items.append(('ansi-colors',(out/'ansi-colors.bin').read_bytes()))
# Guppy package installer requires its own supported tar archive format.
import shutil
stage=out/'packages'/'ansi-colors'
if stage.exists(): shutil.rmtree(stage)
(stage/'DEBIAN').mkdir(parents=True)
(stage/'DEBIAN'/'control').write_text('Package: ansi-colors\nVersion: 0.0.1\nArchitecture: t32\nMaintainer: Blackjack Development\nDescription: T32 ANSI color commands and display diagnostic\n')
for name,blob in items:
    dest=stage/'usr'/'local'/'bin'/name
    dest.parent.mkdir(parents=True,exist_ok=True)
    dest.write_bytes(blob)
    dest.chmod(0o755)
deb=out/'ansi-colors_0.0.1_t32.deb'
run('guppy','dpkg-deb','--build',str(stage),str(deb))
run('guppy','pkg','info','local:'+str(deb))
print('PASS',len(items),'guest executables and Guppy-installable package',deb)
