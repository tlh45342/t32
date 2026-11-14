#!/usr/bin/env python3
"""Differential integration: original installed compiler vs new local compiler.
This tests same-VM return and halt equivalence, NOT independent C correctness."""
import os, pathlib, subprocess, sys, time
ROOT=pathlib.Path(__file__).resolve().parent
CASES=ROOT.parents[2]/"toolchain"/"t32-cc"/"tests"/"cases"
OLD=pathlib.Path.home()/".local"/"bin"/"t32-cc.exe"
NEW=ROOT.parents[2]/"toolchain"/"t32-cc"/"t32-cc.exe"
AS=ROOT.parents[2]/"toolchain"/"t32-as"
LD=ROOT.parents[2]/"toolchain"/"t32-ld"
RUN=ROOT/"build"/"run_cc_sample.exe"
OUT=ROOT/"build"/"differential"
OUT.mkdir(parents=True,exist_ok=True)
env=os.environ.copy();env["PATH"]=str(AS)+os.pathsep+str(LD)+os.pathsep+env["PATH"]
# Keep tests to stand-alone no-I/O programs. Other tests need a guest OS or compiler diagnostics.
exclude=("invalid_","undeclared_","multi_duplicate_","multi_late_","multi_initializer_",
         "init_forward_","init_self_","function_bad_","function_undefined_",
         "puts_","char_pointer_typed_","user_ordinary_","string_literal_",
         "array_decay_","function_external_","function_call_undefined_")
files=[p for p in sorted(CASES.glob("*.c")) if not p.stem.startswith(exclude)]
print("differential candidate programs:",len(files),flush=True)
def run(cmd,timeout=12):
 try:return subprocess.run([str(x) for x in cmd],capture_output=True,text=True,timeout=timeout,env=env)
 except subprocess.TimeoutExpired:return None
def vm(path):
 # runner checks expected return; we use diagnostic output independently
 r=run([RUN,path,"0"],timeout=5)
 if r is None:return "TIMEOUT"
 import re
 match=re.search(r"result=(\d+) r0=(\d+).*reason=([^\r\n]+)",r.stdout)
 return (int(match.group(1)),int(match.group(2))) if match else "ERROR:"+r.stdout[:100]+r.stderr[:100]
ok=0;differ=0;skipped=0;failures=[]
for i,p in enumerate(files,1):
 bins=[]
 for tag,cc in [("old",OLD),("new",NEW)]:
  binary=OUT/(p.stem+"-"+tag+".bin")
  result=run([cc,p,"-o",binary])
  bins.append(binary if result and result.returncode==0 and binary.is_file() else None)
 if not all(bins):
  skipped+=1;continue
 a,b=vm(bins[0]),vm(bins[1])
 if isinstance(a,tuple) and a==b and a[0]==1:ok+=1
 else:
  differ+=1;failures.append((p.name,str(a),str(b)))
  print("DIFF",p.name,a,b,flush=True)
 if i%25==0:print("progress",i,"/",len(files),flush=True)
print("RESULT identical_halted",ok,"differences",differ,"not_both_compiled",skipped,"candidates",len(files),flush=True)
(OUT/"summary.txt").write_text("identical_halted=%d differences=%d not_both_compiled=%d candidates=%d\n"%(ok,differ,skipped,len(files))+"\n".join(map(str,failures)))
sys.exit(1 if differ else 0)
