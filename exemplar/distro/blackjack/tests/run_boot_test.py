#!/usr/bin/env python3
import os, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
T32 = ROOT.parents[2]
RUN = T32 / "vm" / "t32-run" / "bin" / ("t32-run.exe" if os.name == "nt" else "t32-run")
IMG = ROOT / "build" / "blackjack.img"
checks = []

def check(name, ok):
    checks.append(bool(ok)); print(("PASS" if ok else "FAIL"), name)

def boot(commands, steps=16000000):
    keys = "".join("key " + c + "\\r\n" for c in commands)
    script = keys + f"set run steps {steps}\nrun\ndisplay\nstatus\nquit\n"
    p = subprocess.run([str(RUN), "--disk0", str(IMG)], input=script,
                       text=True, capture_output=True, timeout=30)
    return p.returncode, p.stdout + p.stderr

check("t32-run exists", RUN.exists())
check("Blackjack GPT+EXT2 image exists", IMG.exists())
if not all(checks): sys.exit(1)

rc, boot_out = boot(["exit"])
check("Blackjack BIOS run succeeds", rc == 0)
check("BIOS 0.0.12 boots", "T32 BIOS 0.0.12" in boot_out)
check("GPT/EXT2 is detected", "DISK0 GPT/EXT2 detected" in boot_out)
check("/boot/kernel loads", "EXT2 /boot/kernel loaded - jumping" in boot_out)
check("BIOS-to-loader cursor handoff does not overprint", "detectedEXT2" not in boot_out)
check("loader-to-Blackjack cursor handoff does not overprint", "jumpingBLACKJACK" not in boot_out)
check("Blackjack 0.0.29 executes", "BLACKJACK/T32 0.0.29" in boot_out)
check("Blackjack mounts its own rootfs", "rootfs: EXT2 mounted read-write" in boot_out)
check("shell omits help hint banner", "Type 'help' for commands." not in boot_out)
check("shell prompt executes", "# exit" in boot_out)
check("Blackjack returns to BIOS", "Returning to BIOS." in boot_out and "EXT2 kernel returned to BIOS" in boot_out)

rc, root_out = boot(["ls", "exit"])
rc, fs_out = boot(["ls /boot", "ls /bin", "ls /etc", "exit"])
rc2, dev_out = boot(["ls /dev", "exit"])
rc3, fs2_out = boot(["ls /usr/local/bin", "exit"])
check("filesystem command run succeeds", rc == 0 and rc2 == 0 and rc3 == 0)
check("real ls root sees boot", "# ls\nboot" in root_out)
check("real ls root sees bin", "\nbin\n" in root_out)
check("real ls root sees etc", "\netc\n" in root_out)
check("root home directory exists", "\nroot\n" in root_out)
check("real ls /boot sees kernel", "kernel\n# ls /bin" in fs_out)
check("real ls /bin sees base utilities", "cat" in fs_out and "ls" in fs_out and "true" in fs_out and "false" in fs_out)
check("real ls /etc sees motd", "# ls /etc\nmotd" in fs_out)
check("real ls root sees dev", "\ndev\n" in root_out)
check("real ls /dev sees console", "# ls /dev\nconsole" in dev_out)
check("real ls /dev sees null", "\nnull\n" in dev_out)
check("real ls /dev sees zero", "\nzero\n" in dev_out)
check("real ls /dev sees tty", "\ntty\n" in dev_out)
check("real ls /usr/local/bin sees hello", "# ls /usr/local/bin\nhello" in fs2_out)
check("real ls /usr/local/bin sees netprobe", "netprobe" in fs2_out)
check("real ls /usr/local/bin sees benchmarks", "cpubench" in fs2_out and "dhrystone" in fs2_out)
check("/usr/local/bin holds local programs", "cpubench" in fs2_out and "dhrystone" in fs2_out)

rc, long_out = boot(["ls -la /etc", "exit"])
check("ls -la command run succeeds", rc == 0)
check("ls -la includes dot entries", "drwxr-xr-x" in long_out and " .\n" in long_out and " ..\n" in long_out)
check("ls -la resolves root owner/group", "root root" in long_out)
check("ls -la sees passwd/group", "passwd" in long_out and "group" in long_out)

rc, mkdir_out = boot(["mkdir /tmp", "mkdir /tmp/foo", "ls -la /tmp", "exit"])
check("mkdir command run succeeds", rc == 0)
check("mkdir creates nested EXT2 directories", "foo" in mkdir_out and "drwxr-xr-x" in mkdir_out)

rc, rmdir_out = boot(["rmdir /tmp/foo", "ls /tmp", "rmdir /etc", "exit"])
check("rmdir command run succeeds", rc == 0)
check("rmdir removes empty directory", "# ls /tmp" in rmdir_out and "rmdir: Directory not empty" in rmdir_out)
check("rmdir rejects non-empty directory", "rmdir: Directory not empty" in rmdir_out)

rc, util_out = boot(["cat /etc/motd", "echo hello", "uname", "exit"])
check("utility command run succeeds", rc == 0)
check("real cat reads /etc/motd", "# cat /etc/motd\nWelcome to Blackjack/T32" in util_out)
check("echo executes", "# echo hello\nhello" in util_out)
check("uname executes", "# uname\nBlackjack/T32 0.0.29" in util_out)

rc, exec_out = boot(["hello", "uname", "exit"])
check("external hello command run succeeds", rc == 0)
check("external hello executes from EXT2 through SVC write", "# hello\nHello from /usr/local/bin/hello" in exec_out)
check("external hello returns to shell", "Hello from /usr/local/bin/hello\n# uname\nBlackjack/T32 0.0.29" in exec_out)

rc, spawn_out = boot(["spawntest", "uname", "exit"], steps=20000000)
check("wait SVC command run succeeds", rc == 0)
check("wait returns true exit status 0", "waittest: true status 0 PASS" in spawn_out)
check("wait returns false exit status 1", "waittest: false status 1 PASS" in spawn_out)
check("wait parent completes after both children", "waittest: PASS" in spawn_out)
check("wait test returns to kernel shell", "waittest: PASS" in spawn_out and "# uname\nBlackjack/T32 0.0.29" in spawn_out)
check("chdir SVC changes process CWD", "cwdtest: inherited /etc PASS" in spawn_out)
check("spawn inherits parent CWD", "cwdchild: relative open PASS" in spawn_out)


rc, net_out = boot(["netprobe", "uname", "exit"])
check("external netprobe command run succeeds", rc == 0)
check("external netprobe sees T3N1", "# netprobe\nT32 network probe\nNIC: T3N1" in net_out)
check("unattached netprobe reports no link", "link: down (NIC not attached to Switchyard)" in net_out and "netprobe: NO LINK" in net_out)
check("external netprobe returns to shell", "netprobe: NO LINK\n# uname\nBlackjack/T32 0.0.29" in net_out)

rc, ps_out = boot(["ps", "hello", "ps", "exit"])
check("process command run succeeds", rc == 0)
check("ps identifies shell as PID 1", "PID  PPID  STATE    COMMAND\n1    0      RUNNING  shell" in ps_out)
check("external child returns and is reaped", ps_out.count("1    0      RUNNING  shell") == 2 and "Hello from /usr/local/bin/hello" in ps_out)

rc, worker_out = boot(["worker1", "worker2", "ps", "exit"])
check("foreground workers execute", rc == 0)
check("worker1 yields safely when alone", "# worker1\nworker1: 1\nworker1: 2\nworker1: 3\n# worker2" in worker_out)
check("worker2 uses ordinary foreground process path", "# worker2\nworker2: 1\nworker2: 2\nworker2: 3\n# ps" in worker_out)
check("foreground workers are reaped", "PID  PPID  STATE    COMMAND\n1    0" in worker_out)

rc, sched_out = boot(["schedtest", "ps", "exit"])
check("cooperative scheduler command run succeeds", rc == 0)
check("worker1 and worker2 alternate on yield", "# schedtest\nworker1: 1\nworker2: 1\nworker1: 2\nworker2: 2\nworker1: 3\nworker2: 3" in sched_out)
check("scheduler returns to shell", "worker2: 3\n# ps" in sched_out)
check("workers are reaped after cooperative run", sched_out.count("1    0      RUNNING  shell") == 1)

rc, date_out = boot(["date", "exit"])
check("date/semicolon command run succeeds", rc == 0)
check("date prints UTC timestamp", date_out.count(" UTC") >= 1)
check("date returns to shell", " UTC\n# exit" in date_out)

rc, cpu_out = boot(["cpubench", "uname", "exit"], 120000000)
check("cpubench executes and returns", rc == 0 and "T32 CPU benchmark" in cpu_out and "# uname\nBlackjack/T32 0.0.29" in cpu_out)

rc, dhry_out = boot(["dhrystone", "uname", "exit"], 200000000)
check("dhrystone executes and returns", rc == 0 and "Dhrystone/T32 integer benchmark" in dhry_out and "dhrystones/second:" in dhry_out and "# uname\nBlackjack/T32 0.0.29" in dhry_out)

rc, os_out = boot(["cat /etc/os-release", "set EDITOR=vi", "set TERM=t32", "show EDITOR", "show", "exit"])
check("os-release installed", 'PRETTY_NAME = "Blackjack"' in os_out)
check("set/show named variable", "# show EDITOR\nvi" in os_out)
check("show lists environment", "EDITOR=vi" in os_out and "TERM=t32" in os_out)

rc, vi_out = boot(["vi /tmp/vitest", ":wq", "ls /tmp", "cat /tmp/vitest", "uname", "exit"], 30000000)
check("external FAUX VI launches and returns", rc == 0 and "# ls /tmp\nvitest" in vi_out)
check("external FAUX VI creates file on :wq", "# cat /tmp/vitest\n# uname\nBlackjack/T32 0.0.29" in vi_out)


rc, fd_out = boot(["fdtest", "uname", "exit"])
check("FD /dev/tty open-write-close works", rc == 0 and "fdtest: /dev/tty PASS" in fd_out and "# uname\nBlackjack/T32 0.0.29" in fd_out)


rc, ttyread_out = boot(["ttyreadtest", "Z", "uname", "exit"])
check("FD /dev/tty read works", rc == 0 and "ttyread: PASS" in ttyread_out and "# uname\nBlackjack/T32 0.0.29" in ttyread_out)

rc, clear_out = boot(["echo BEFORECLEAR", "clear", "echo AFTERCLEAR", "exit"])
check("clear executes through ANSI TTY write and returns", rc == 0 and "AFTERCLEAR" in clear_out and "command not found" not in clear_out)

rc, help_out = boot(["help", "exit"])
check("help command run succeeds", rc == 0)
check("help includes vi/environment", "vi path   FAUX VI editor" in help_out and "set NAME=value" in help_out and "show [NAME]" in help_out)
check("help includes filesystem commands", "cat path  print file" in help_out and "ls [-l|-a|-la] [path] list directory" in help_out and "mkdir path create directory" in help_out and "rmdir path remove empty directory" in help_out)
check("help includes PATH", "PATH      /bin:/usr/bin:/usr/local/bin" in help_out)
check("help includes ps", "ps        show processes" in help_out)
check("help includes schedtest", "schedtest cooperative scheduler test" in help_out)

rc, cwd_out = boot(["pwd", "cd /usr/local/bin", "pwd", "hello", "exit"])
rc2, cwd_ls_out = boot(["cd /usr/local/bin", "ls", "exit"])
check("CWD/PATH command run succeeds", rc == 0 and rc2 == 0)
check("pwd starts at root", "# pwd\n/" in cwd_out)
check("cd changes CWD", "# cd /usr/local/bin\n# pwd\n/usr/local/bin" in cwd_out)
check("bare ls uses CWD", "# ls\nhello\nnetprobe" in cwd_ls_out)
check("PATH finds bare hello", "# hello\nHello from /usr/local/bin/hello" in cwd_out)

rc, rel_out = boot(["cd /usr/local/bin", "./hello", "cd ../..", "pwd", "exit"])
check("relative executable path works", "# ./hello\nHello from /usr/local/bin/hello" in rel_out)
check("dot-dot normalization works", "# cd ../..\n# pwd\n/usr" in rel_out)

rc, cat_rel_out = boot(["cd /etc", "cat motd", "cd /", "pwd", "cd does-not-exist", "exit"])
check("relative cat uses CWD", "# cat motd\nWelcome to Blackjack/T32" in cat_rel_out)
check("cd root works", "# cd /\n# pwd\n/" in cat_rel_out)
check("bad cd is rejected", "# cd does-not-exist\ncd: not found" in cat_rel_out)


rc, status_out = boot(["true", "echo $?", "false", "echo $?", "cat /etc/bogus", "echo $?", "exit"], steps=18000000)
check("exit-status command run succeeds", rc == 0)
check("true returns status zero", "# true\n# echo $?\n0" in status_out)
check("false returns status one", "# false\n# echo $?\n1" in status_out)
check("failed cat sets status one", "cat: /etc/bogus: No such file or directory\n# echo $?\n1" in status_out)

rc, success_status_out = boot(["cat /etc/os-release", "echo $?", "exit"], steps=12000000)
check("successful cat resets status zero", 'PRETTY_NAME = "Blackjack"' in success_status_out and "# echo $?\n0" in success_status_out)

rc, and_out = boot(["true && echo YES", "false && echo BAD", "echo $?"], steps=16000000)
check("AND executes after success", "# true && echo YES\nYES" in and_out)
check("AND skips after failure", "\nBAD\n" not in and_out and "# echo $?\n1" in and_out)

rc, or_out = boot(["false || echo RECOVERED", "true || echo BAD"], steps=16000000)
check("OR executes after failure", "# false || echo RECOVERED\nRECOVERED" in or_out)
check("OR skips after success", "\nBAD\n" not in or_out)

rc, chain1_out = boot(["false && echo BAD || echo RECOVERED2"], steps=12000000)
check("AND/OR chain recovers left-to-right", "RECOVERED2" in chain1_out and "\nBAD\n" not in chain1_out)

rc, chain2_out = boot(["true || echo BAD && echo YES2"], steps=12000000)
check("OR/AND chain is left-associative", "YES2" in chain2_out and "\nBAD\n" not in chain2_out)

# PATH/layout 0.0.29
rc_path1, path1_out = boot(["show PATH", "cat /etc/os-release", "exit"], steps=12000000)
check("default PATH is initialized", "/bin:/usr/bin:/usr/local/bin" in path1_out)
check("default PATH finds /bin cat", "PRETTY_NAME" in path1_out)
rc_path2, path2_out = boot(["set PATH=/usr/local/bin", "cat /etc/os-release", "hello", "exit"], steps=14000000)
check("modified PATH hides /bin cat", "# cat /etc/os-release\ncommand not found" in path2_out)
check("modified PATH still finds local hello", "Hello from /usr/local/bin/hello" in path2_out)
rc_path3, path3_out = boot(["set PATH=/bin:/usr/bin:/usr/local/bin", "true", "echo $?", "exit"], steps=14000000)
check("restored PATH finds /bin true and echo", "# echo $?\n0" in path3_out)
rc_path4, path4_out = boot(["ls /usr/bin", "exit"], steps=12000000)
check("/usr/bin contains system user utilities", "clear" in path4_out and "vi" in path4_out)

ok = all(checks)
print("Blackjack PATH/Layout 0.0.29: " + ("PASS" if ok else "FAIL"))
if not ok:
    print("--- boot output ---"); print(boot_out)
    print("--- PATH 1 output ---"); print(path1_out)
    print("--- PATH 2 output ---"); print(path2_out)
    print("--- PATH 3 output ---"); print(path3_out)
    print("--- PATH 4 output ---"); print(path4_out)
    sys.exit(1)
