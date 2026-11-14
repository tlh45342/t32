#!/usr/bin/env python3
"""Build guest binaries needed by disk-common.script from source.

Special builds (kernel, network, date, ntpd, ANSI, local tools) remain
owned by their dedicated scripts.
"""
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[1]
build = root / "build"
build.mkdir(exist_ok=True)
script = (root / "dev" / "disk-common.script").read_text()
coreutils = {'cat', 'ls', 'mkdir', 'rmdir', 'rm', 'more', 'true', 'false',
             'echo', 'sleep', 'kill', 'date', 'wc', 'hexdump', 'clear', 'which', 'stat', 'shutdown'}
required = sorted(set(re.findall(r"\blcp\s+build/([\w.-]+)\.bin\b", script)) | coreutils)
special = {"blackjack", "getpid", "lsblk", "ntpd", "ip", "named", "nslookup", "test-receive", "test-send", "spin1", "spin2",
           "ifup", "ifdown", "netdev", "hello-crt0"}
special.update(x.removesuffix(".bin") for x in
               ["black.bin", "blue.bin", "bright-blue.bin", "bright-cyan.bin",
                "bright-green.bin", "bright-magenta.bin", "bright-red.bin",
                "bright-white.bin", "bright-yellow.bin", "cyan.bin",
                "default.bin", "gray.bin", "green.bin", "magenta.bin",
                "red.bin", "reset.bin", "white.bin", "yellow.bin"])
def run(*cmd):
    subprocess.run(cmd, cwd=root, check=True)

for name in required:
    if name in special:
        continue
    # Legacy scheduler-test install name uses the worker2 program.
    source_name = "worker2" if name == "worker2-sched" else name
    app = root / "apps" / source_name
    if name == "vim":
        local_vim = Path("O:/local/vim/t32")
        for filename in ("main.c",):
            origin = local_vim / filename
            if not origin.is_file():
                raise RuntimeError(f"Missing LOCAL vim source: {origin}")
            app.mkdir(parents=True, exist_ok=True)
            (app / filename).write_bytes(origin.read_bytes())
    output = build / (name + ".bin")
    if not app.exists():
        raise RuntimeError(f"No source directory for required guest binary: {name}")
    # All applications share the installed BLACKJACK crt0 and runtime.
    # Keep the shell's distinct 0x70000 load address.
    objects = [str(Path.home() / ".local/lib/t32/crt0-blackjack.o")]
    source = Path('O:/local/coreutil/src/ls.c') if name == 'ls' else app / 'main.c'
    if source.exists():
        asm = build / (name + "-main.s")
        obj = build / (name + "-main.o")
        run("t32-cc", "-S", str(source), "-o", str(asm))
        run("t32-as", "-f", "obj", str(asm), "-o", str(obj))
        objects.append(str(obj))
    if name == 'date':
        rtc_obj = build / 'date-rtc.o'
        run('t32-as', '-f', 'obj', str(app / 'rtc_epoch.s'), '-o', str(rtc_obj))
        objects.append(str(rtc_obj))
    # PID 1 shell is loaded at 0x70000; spawned children use 0x68000.
    load_address = "0x00070000" if name == "sh" else "0x00068000"
    run("t32-ld", "-Ttext", load_address, *objects,
        "O:/t32/runtime/libt32/build/libt32.a", "-o", str(output))
    print("PASS guest app", name, flush=True)
missing = [name for name in required if not (build / (name + ".bin")).is_file()]
if missing:
    raise RuntimeError("Required binaries missing: " + ", ".join(missing))
print("PASS all", len(required), "disk-common guest binaries present")
