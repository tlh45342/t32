from pathlib import Path
import subprocess
root=Path(__file__).resolve().parent
assembler=root.parents[2]/"toolchain"/"t32-as"/"t32-as.exe"
out=root/"build"/"assembler_boundaries"
out.mkdir(exist_ok=True)
tests=[("adds r1, r2, -2048",True),("subs r1, r2, 2047",True),
       ("ldwo r1, r2, -2048",True),("stwo r1, r2, 2047",True),
       ("adds r1, r2, -2049",False),("subs r1, r2, 2048",False),
       ("ldwo r1, r2, -2049",False),("stwo r1, r2, 2048",False)]
fail=0
for mode in ("bin","obj"):
 for i,(line,expected) in enumerate(tests):
  src=out/("case_%d.s"%i);src.write_text(line+"\nhalt\n")
  dst=out/("case_%d.%s"%(i,mode))
  r=subprocess.run([str(assembler),"-f",mode,str(src),"-o",str(dst)],capture_output=True,text=True)
  good=(r.returncode==0)==expected
  print(mode,line,"PASS" if good else "FAIL",r.stderr.strip()[:100] if not good else "")
  fail+=not good
print("Assembler boundaries:",16-fail,"/16")
raise SystemExit(bool(fail))
