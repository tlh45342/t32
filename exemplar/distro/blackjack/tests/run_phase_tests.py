from pathlib import Path
import os, shutil, struct, subprocess, sys, tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
REPO = ROOT.parents[2]
phase = sys.argv[1] if len(sys.argv) > 1 else "all"

def ok(label): print(f"PASS {label}")
def fail(label, detail=""):
    print(f"FAIL {label}" + (f": {detail}" if detail else "")); raise SystemExit(1)

def backing():
    p = ROOT / "blackjack-flat.vmdk"
    if not p.exists(): fail("VMDK flat backing exists", str(p))
    return p

def phase1():
    boot=(ROOT/'boot.bin').read_bytes(); s2=(ROOT/'stage2.bin').read_bytes()
    if len(boot)>446: fail("Stage 1 fits PMBR bootstrap", len(boot))
    ok(f"Stage 1 fits PMBR bootstrap ({len(boot)} bytes)")
    if len(s2)>2048: fail("Stage 2 fits bootstrap read window", len(s2))
    ok(f"Stage 2 is separate BIOSBOOT payload ({len(s2)} bytes)")
    with backing().open('rb') as f:
        f.seek(34*512); ondisk=f.read(len(s2))
    if ondisk != s2: fail("Stage 2 stored at BIOSBOOT start")
    ok("Stage 1 -> BIOSBOOT Stage 2 disk contract")

def gpt_entries():
    with backing().open('rb') as f:
        f.seek(512); hdr=f.read(512)
        if hdr[:8] != b'EFI PART': fail("GPT signature")
        entries_lba=struct.unpack_from('<Q',hdr,72)[0]
        count=struct.unpack_from('<I',hdr,80)[0]
        entsz=struct.unpack_from('<I',hdr,84)[0]
        f.seek(entries_lba*512); data=f.read(min(count,16)*entsz)
    out={}
    for i in range(min(count,16)):
        e=data[i*entsz:(i+1)*entsz]
        if not any(e[:16]): continue
        first,last=struct.unpack_from('<QQ',e,32)
        name=e[56:128].decode('utf-16le','ignore').split('\0',1)[0]
        out[name]=(first,last)
    return out

def phase2():
    e=gpt_entries()
    if e.get('BIOSBOOT') != (34,2047): fail("BIOSBOOT GPT partition", repr(e.get('BIOSBOOT')))
    ok("GPT BIOSBOOT partition [34..2047]")
    if 'BLACKJACK' not in e or e['BLACKJACK'][0] != 2048: fail("BLACKJACK GPT partition", repr(e.get('BLACKJACK')))
    ok("GPT BLACKJACK partition discovered from metadata")

def phase3():
    guppy=os.environ.get('GUPPY') or shutil.which('guppy')
    if not guppy: fail("guppy available")
    copy=HERE/'kernel-copy.bin'; script=HERE/'phase3-guppy.tmp'
    script.write_text(f"use -i {ROOT/'blackjack.vmdk'} /dev/a\npartscan /dev/a\nmount /dev/a2 /mnt\nlget /mnt/boot/kernel {copy}\n",encoding='utf-8')
    try:
        p=subprocess.run([guppy,'do',str(script)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=15)
        print(p.stdout,end='')
        if p.returncode != 0 or not copy.exists(): fail("Guppy reopens EXT2 /boot/kernel")
        if copy.read_bytes() != (ROOT/'kernel.bin').read_bytes(): fail("/boot/kernel matches built kernel")
        ok("fresh Guppy reopen finds /boot/kernel")
        ok("EXT2 /boot/kernel matches kernel.bin")
    finally:
        script.unlink(missing_ok=True); copy.unlink(missing_ok=True)

def phase4():
    exe='x86-run.exe' if os.name=='nt' else 'x86-run'
    runner=REPO/'vm'/'x86-run'/'bin'/exe
    if not runner.exists(): fail("x86-run built",str(runner))
    ini=HERE/'blackjack-test.ini'
    ini.write_text("[machine]\nname=Blackjack-regression\narchitecture=x86\nmemory=16\ncpus=1\n\n[firmware]\nbios=default\n\n[ide0]\n"+f"master={ROOT/'blackjack.vmdk'}\nslave=\n\n[ide1]\nmaster=\nslave=\n",encoding='utf-8')
    p=subprocess.run([str(runner),'--machine',str(ini),'--run'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=15)
    print(p.stdout,end='')
    if p.returncode != 0: fail("x86-run completes",p.returncode)
    if 'Stopped: status=1 CS:IP=1000:0022' not in p.stdout: fail("kernel entry/halt proof")
    ok("BIOS -> Stage 1 -> Stage 2 -> GPT -> EXT2 -> kernel")
    ok("kernel executed at 1000:0000 and halted at 1000:0022")

funcs={'phase1':phase1,'phase2':phase2,'phase3':phase3,'phase4':phase4}
if phase=='all':
    for f in funcs.values(): f()
elif phase in funcs: funcs[phase]()
else: fail("known phase",phase)
