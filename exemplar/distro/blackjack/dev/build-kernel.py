#!/usr/bin/env python3
"""Build Blackjack/T32 kernel from independent C translation units."""
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[1]

def run(*args):
    subprocess.run(args, cwd=root, check=True)

# Every module is independently compiled; do not concatenate C sources.
modules = [("kernel/console_cell.c", "build/console_cell.o"),
           ("kernel/udp.c", "build/udp.o"),
           ("kernel/tcp.c", "build/tcp.o"),
           ("kernel/pid.c", "build/pid.o"),
           ("kernel/process.c", "build/process.o"),
           ("kernel/scheduler.c", "build/scheduler.o"),
           ("src/main.c", "build/main.o"),
           ("O:/local/blackjack/kernel/sched.c", "build/sched.o"),
           ("O:/local/blackjack/kernel/exec.c", "build/exec.o"),
           ("O:/local/blackjack/kernel/tty.c", "build/tty.o"),
           ("O:/local/blackjack/platform/t32/tty.c", "build/tty-t32.o")]
for source, obj in modules:
    run("t32-cc", "-c", source, "-o", obj)
run("t32-as", "-f", "obj", "src/start.s", "-o", "build/start.o")
run("t32-ld", "-Ttext", "0x00040000", "build/start.o",
    *(obj for _, obj in modules),
    "O:/t32/runtime/libt32/build/libt32.a",
    "-o", "build/blackjack.bin")
print("PASS Blackjack/T32 independent-TU kernel build")
