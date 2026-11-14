from pathlib import Path
import datetime
import re
import subprocess
import sys

here = Path(__file__).resolve().parent
root = here.parents[2]
runner = root / "vm/t32-run/bin/t32-run.exe"
binary = here / "date.bin"
if not runner.is_file() or not binary.is_file():
    raise SystemExit("date regression: missing runner or date.bin")
script = "\n".join([
    f"load {binary.as_posix()} 0x40000",
    "set pc 0x40000",
    "set r15 0x80000",
    "set run steps 2000000",
    "run",
    "display",
    "status",
    "quit", ""
])
result = subprocess.run([str(runner)], input=script, text=True,
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=20)
out = result.stdout
found = re.search(r"(20\d\d)-(\d\d)-(\d\d) (\d\d):(\d\d):(\d\d) UTC", out)
assert result.returncode == 0, out
assert found, out
guest = datetime.datetime(*map(int, found.groups()), tzinfo=datetime.timezone.utc)
host = datetime.datetime.now(datetime.timezone.utc)
assert abs((guest-host).total_seconds()) < 120, (guest, host)
assert "state=halted" in out, out
print("PASS T32 date RTC UTC:", guest.isoformat(), "HALT")
