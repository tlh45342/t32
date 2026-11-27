"""Build the supported Coreutils package from checked-in T32 ports."""
from pathlib import Path
import subprocess
import sys
root = Path(__file__).resolve().parents[1]
build = root / "build"
build.mkdir(exist_ok=True)
package = root / "local/coreutils"
programs = ("cat", "ls", "mkdir", "rmdir", "rm", "more", "true", "false",
            "echo", "sleep", "kill", "date", "wc", "clear", "which", "stat", "shutdown")
def run(*args):
    subprocess.run(args, cwd=root, check=True)
run("make", "-C", str(root.parents[2] / "runtime/libt32"))
for name in programs:
    source = package / "src" / (name + ".c")
    asm = build / (name + "-main.s")
    obj = build / (name + "-main.o")
    run("t32-cc", "-S", str(source), "-o", str(asm))
    run("t32-as", "-f", "obj", str(asm), "-o", str(obj))
    objects = [str(Path.home() / ".local/lib/t32/crt0-blackjack.o"), str(obj)]
    if name == "date":
        rtc = build / "date-rtc.o"
        run("t32-as", "-f", "obj", str(package / "src/rtc_epoch.s"), "-o", str(rtc))
        objects.append(str(rtc))
    run("t32-ld", "-Ttext", "0x00068000", *objects,
        str(root.parents[2] / "runtime/libt32/build/libt32.a"),
        "-o", str(build / (name + ".bin")))
    print("PASS local coreutils", name, flush=True)
run(sys.executable, str(root / "dev/build-coreutils-package.py"))
