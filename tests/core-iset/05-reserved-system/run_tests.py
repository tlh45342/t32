#!/usr/bin/env python3
from __future__ import annotations
import os, subprocess
from pathlib import Path
VM=os.environ.get("T32_RUN", "t32-run.exe" if os.name=="nt" else "t32-run")
def main()->int:
 here=Path(__file__).resolve().parent
 raw=here/'invalid_svc.bin'; raw.write_bytes(bytes.fromhex('01000007')+bytes.fromhex('00000000'))
 log=here/'reserved-system.log'; log.unlink(missing_ok=True)
 script='\n'.join([f'logfile {log}','reset',f'load {raw.name} 0x1000','set pc 0x1000','run','status','logfile off',''])
 p=subprocess.run([VM],cwd=here,input=script,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,check=False)
 text=log.read_text(encoding='utf-8',errors='replace') if log.exists() else p.stdout
 checks=[('binary loaded','loaded invalid_svc.bin at 0x00001000'),('reserved operand bits rejected','invalid encoding for SVC'),('machine faults','state=error')]
 print('Running reserved system-encoding validation...'); ok=True
 for label,needle in checks:
  hit=needle in text; print(f"  {'PASS' if hit else 'FAIL'} {label}"); ok &= hit
 print(f"reserved-system: {'PASS' if ok else 'FAIL'}")
 return 0 if ok else 1
if __name__=='__main__': raise SystemExit(main())
