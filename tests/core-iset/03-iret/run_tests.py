#!/usr/bin/env python3
from __future__ import annotations
import os, subprocess
from pathlib import Path

TEST_NAME = "iret"
VM = os.environ.get("T32_RUN", "t32-run.exe" if os.name == "nt" else "t32-run")
CASES = [
    {"name":"forward", "steps":11, "checks":["r3 =0x0000002a","r15=0x00003000"]},
    {"name":"next_instruction", "steps":10, "checks":["r3 =0x0000002a","r15=0x00003000"]},
    {"name":"over_multiword", "steps":11, "checks":["r4 =0x00000000","r5 =0x00000000","r6 =0x0000002a","r15=0x00003000"]},
    {"name":"stack_data_below_pc", "steps":14, "checks":["r4 =0x12345678","r5 =0x12345678","r15=0x00003000"]},
    {"name":"preserve_registers", "steps":13, "checks":["r7 =0xabcdef01","r8 =0x0000000f","r9 =0x00000001","r15=0x00003000"]},
]

def run_case(here: Path, case: dict[str, object]) -> bool:
    name=str(case["name"]); binary=f"{TEST_NAME}_{name}.bin"; log=f"{TEST_NAME}_{name}.log"
    bp=here/binary; lp=here/log
    print(f"  {name}")
    if not bp.exists(): print(f"    FAIL missing binary: {binary}"); return False
    data=bp.read_bytes()
    # Every case contains one architected IRET encoding.
    if bytes.fromhex("00000003") not in [data[i:i+4] for i in range(0,len(data),4)]:
        print("    FAIL assembler IRET encoding missing"); return False
    print("    PASS assembler encoding")
    lp.unlink(missing_ok=True)
    steps=int(case["steps"])
    script="\n".join([f"logfile {log}","version","reset",f"load {binary} 0x1000",f"set pc 0x1000",f"set run steps {steps}","run","regs","status","logfile off",""])
    p=subprocess.run([VM],cwd=here,input=script,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,check=False)
    if p.returncode != 0: print(p.stdout); print(f"    FAIL runner exit code {p.returncode}"); return False
    if not lp.exists(): print(p.stdout); print(f"    FAIL missing log: {log}"); return False
    text=lp.read_text(encoding="utf-8")
    expected=[f"loaded {binary} at 0x00001000","state=halted",*case["checks"]]
    ok=True
    for value in expected:
        if value in text: print(f"    PASS {value}")
        else: print(f"    FAIL missing: {value}"); ok=False
    return ok

def main()->int:
    here=Path(__file__).resolve().parent
    print("Running IRET exception-frame validation...")
    results=[run_case(here,c) for c in CASES]
    passed=all(results)
    print(f"iret: {'PASS' if passed else 'FAIL'} ({sum(results)}/{len(results)} cases)")
    return 0 if passed else 1
if __name__=='__main__': raise SystemExit(main())
