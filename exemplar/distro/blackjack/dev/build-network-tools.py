#!/usr/bin/env python3
"""Compile the Blackjack/T32 ifup, ifdown and NIC inventory utilities."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
def run(*args): subprocess.run(args,cwd=root,check=True)
for name in ("ifup","ifdown","netdev"):
    run("t32-cc","-S",f"apps/{name}/main.c","-o",f"build/{name}-main.s")
    run("t32-as","-f","obj",f"build/{name}-main.s","-o",f"build/{name}-main.o")
    run("t32-ld","-Ttext","0x00068000",str(Path.home()/".local/lib/t32/crt0-blackjack.o"),
        f"build/{name}-main.o","O:/t32/runtime/libt32/build/libt32.a","-o",f"build/{name}.bin")
    print("PASS build",name)
