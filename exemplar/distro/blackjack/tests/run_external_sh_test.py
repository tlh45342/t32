#!/usr/bin/env python3
import os, shutil, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
T32 = ROOT.parents[2]
RUN = T32 / "vm" / "t32-run" / "bin" / ("t32-run.exe" if os.name == "nt" else "t32-run")
IMG = ROOT / "build" / "blackjack.img"
GUPPY = shutil.which("guppy")
checks = []

def check(name, ok):
    checks.append(bool(ok)); print(("PASS" if ok else "FAIL"), name)

def boot(commands, image=IMG, steps=30000000):
    keys = "".join("key " + c + "\\r\n" for c in commands)
    script = keys + f"set run steps {steps}\nrun\ndisplay\nstatus\nquit\n"
    p = subprocess.run([str(RUN), "--disk0", str(image)], input=script,
                       text=True, capture_output=True, timeout=30)
    return p.returncode, p.stdout + p.stderr

check("t32-run exists", RUN.exists())
check("Blackjack image exists", IMG.exists())
if not all(checks): sys.exit(1)

rc, basic = boot(["uname", "pwd", "hello", "echo hello", "exit"])
check("external /bin/sh boots", rc == 0 and "BLACKJACK/T32 0.0.32" in basic and "# uname" in basic)
check("shell starts in /root", "# pwd\n/root" in basic)
check("PATH launches external hello", "Hello from /usr/local/bin/hello" in basic)
check("spawn carries command arguments", "# echo hello\nhello" in basic)
check("shell exit returns to BIOS", "EXT2 kernel returned to BIOS" in basic)

rc, cwd = boot(["cd /etc", "pwd", "cat motd", "cd", "pwd", "show PWD", "exit"])
check("cd uses chdir SVC", "# pwd\n/etc" in cwd)
check("child inherits shell CWD", "# cat motd\nWelcome to Blackjack/T32" in cwd)
check("bare cd returns to /root", cwd.count("# pwd\n/root") >= 1)
check("PWD environment follows cd", "# show PWD\n/root" in cwd)

rc, stat1 = boot(["true", "echo $?", "false", "echo $?", "exit"])
check("wait returns true status", "# true\n# echo $?\n0" in stat1)
check("wait returns false status", "# false\n# echo $?\n1" in stat1)
rc, stat2 = boot(["false || echo RECOVERED", "true && echo YES", "exit"])
check("external shell implements ||", "RECOVERED" in stat2)
check("external shell implements &&", "YES" in stat2)

rc, env = boot(["set EDITOR=vi", "set TERM=t32", "show EDITOR", "show", "exit"])
check("set/show named variable", "# show EDITOR\nvi" in env)
check("environment lives in userspace shell", "EDITOR=vi" in env and "TERM=t32" in env and "HOME=/root" in env)

rc, path = boot(["set PATH=/usr/local/bin", "hello", "cat /etc/motd", "exit"])
check("mutable PATH still finds local hello", "Hello from /usr/local/bin/hello" in path)
check("mutable PATH can hide /bin", "# cat /etc/motd\ncommand not found" in path)

if GUPPY:
    with tempfile.TemporaryDirectory() as td:
        no_sh = Path(td) / "nosh.img"
        shutil.copyfile(IMG, no_sh)
        script = Path(td) / "remove-sh.script"
        script.write_text(f"use -i {no_sh} /dev/a\npartscan /dev/a\nmount /dev/a1 /\nrm /bin/sh\n", encoding="ascii")
        p = subprocess.run([GUPPY], input=f"do {script}\nexit\n", text=True,
                           capture_output=True, timeout=30)
        rc, missing = boot([], image=no_sh, steps=6000000)
        check("no-/bin/sh image was prepared", p.returncode == 0)
        check("missing /bin/sh is fatal to init", "init: cannot execute /bin/sh" in missing)
        check("kernel has no fallback shell", "# " not in missing and "EXT2 kernel returned to BIOS" in missing)
else:
    print("SKIP negative no-/bin/sh test (guppy not on PATH)")

ok = all(checks)
print("Blackjack external /bin/sh 0.0.32: " + ("PASS" if ok else "FAIL"))
sys.exit(0 if ok else 1)
