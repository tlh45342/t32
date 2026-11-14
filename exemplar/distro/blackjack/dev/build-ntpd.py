#!/usr/bin/env python3
"""Build Stage-1 Blackjack/T32 ntpd from apps/ntpd."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
def run(*args): subprocess.run(args,cwd=root,check=True)
run("t32-cc","-S","apps/ntpd/ntpd.c","-o","build/ntpd-main.s")
run("t32-as","-f","obj","build/ntpd-main.s","-o","build/ntpd-main.o")
run("t32-ld","-Ttext","0x00068000",str(Path.home()/".local/lib/t32/crt0-blackjack.o"),"build/ntpd-main.o","O:/t32/runtime/libt32/build/libt32.a","-o","build/ntpd.bin")
print("PASS: build/ntpd.bin")
