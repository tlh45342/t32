from pathlib import Path
import subprocess,os
root=Path(r'O:\t32\tests\algorithm')
assembler='O:/t32/toolchain/t32-as/t32-as.exe'
fail=[]
for p in sorted(root.iterdir()):
 if not p.is_dir() or not (p/'Makefile').is_file():continue
 r=subprocess.run(['make','-B','test','ASM='+assembler],cwd=p,capture_output=True,text=True,timeout=35)
 print(p.name,'PASS' if r.returncode==0 else 'FAIL',flush=True)
 if r.returncode:fail.append((p.name,(r.stdout+r.stderr)[-800:]))
print('RESULT',len(list(root.glob('*/Makefile')))-len(fail),'passed,',len(fail),'failed')
for name,detail in fail:print('FAILURE',name,detail)
raise SystemExit(bool(fail))
