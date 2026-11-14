#!/usr/bin/env python3
"""Build T32 ports of O:/local lsblk and getpid."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
for name,helper in (("getpid","getpid"),("lsblk","diskinfo")):
    app=root/"apps"/name
    out=root/"build"
    def run(*cmd): subprocess.run(cmd,cwd=root,check=True)
    run("t32-cc","-S",str(app/"main.c"),"-o",str(out/(name+"-main.s")))
    run("t32-as","-f","obj",str(out/(name+"-main.s")),"-o",str(out/(name+"-main.o")))
    run("t32-as","-f","obj",str(app/(helper+".s")),"-o",str(out/(name+"-helper.o")))
    run("t32-ld","-Ttext","0x00068000",str(Path.home()/".local/lib/t32/crt0-blackjack.o"),
        str(out/(name+"-main.o")),str(out/(name+"-helper.o")),"O:/t32/runtime/libt32/build/libt32.a",
        "-o",str(out/(name+".bin")))
    print("Built",name)
