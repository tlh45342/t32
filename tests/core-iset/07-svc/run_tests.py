#!/usr/bin/env python3
from __future__ import annotations
import os, subprocess
from pathlib import Path
VM=os.environ.get("T32_RUN", "t32-run.exe" if os.name=="nt" else "t32-run")
CHECKS=(
 ("binary loaded","loaded svc.bin at 0x00001000"),
 ("service number survives entry","r0 =0x0000002a"),
 ("handler sees IE cleared","r4 =0x00000000"),
 ("handler sees incoming STATUS","r5 =0x0000000f"),
 ("handler executed marker","r11=0xdeadbeef"),
 ("IRET restores STATUS","r8 =0x0000000f"),
 ("IRET restores CONTROL.IE","r9 =0x00000001"),
 ("stack restored","r15=0x00003000"),
 ("carry restored","carry=1"),
 ("zero restored","zero=1"),
 ("negative restored","negative=1"),
 ("overflow restored","overflow=1"),
 ("halted","state=halted"),
 ("instruction count","instructions=18"),
)
def main()->int:
 here=Path(__file__).resolve().parent; log=here/'svc.log'; log.unlink(missing_ok=True)
 print('Running svc exception round-trip...')
 with (here/'test.script').open('r',encoding='utf-8') as script:
  p=subprocess.run([VM],cwd=here,stdin=script,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,check=False)
 if p.returncode!=0 or not log.exists(): print(p.stdout); print('svc: FAIL'); return 1
 text=log.read_text(encoding='utf-8',errors='replace'); passed=True
 for label,expected in CHECKS:
  ok=expected in text; print(f"  {'PASS' if ok else 'FAIL'} {label}"); passed &= ok
 data=(here/'svc.bin').read_bytes()
 # SVC is one word: opcode 0x07 with all operand bits zero.
 found=any(data[i:i+4]==bytes.fromhex('00000007') for i in range(0,len(data),4))
 print(f"  {'PASS' if found else 'FAIL'} SVC assembler encoding"); passed &= found
 print(f"svc: {'PASS' if passed else 'FAIL'}")
 return 0 if passed else 1
if __name__=='__main__': raise SystemExit(main())
