#!/usr/bin/env python3
from __future__ import annotations

import os
import subprocess
from pathlib import Path

VM = os.environ.get("T32_RUN", "t32-run.exe" if os.name == "nt" else "t32-run")

CHECKS = (
    ("binary loaded", "loaded msr.bin at 0x00001000"),
    ("CONTROL masks reserved bits", "r1 =0x00000001"),
    ("STATUS masks reserved bits", "r2 =0x0000000f"),
    ("VBR is word aligned", "r4 =0x12345678"),
    ("carry restored", "carry=1"),
    ("zero restored", "zero=1"),
    ("negative restored", "negative=1"),
    ("overflow restored", "overflow=1"),
    ("halted", "state=halted"),
    ("instruction count", "instructions=10"),
)


def main() -> int:
    here = Path(__file__).resolve().parent
    log_path = here / "msr.log"
    log_path.unlink(missing_ok=True)
    print("Running msr...")

    with (here / "test.script").open("r", encoding="utf-8") as script:
        completed = subprocess.run(
            [VM], cwd=here, stdin=script,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, check=False,
        )

    if completed.returncode != 0 or not log_path.exists():
        print(completed.stdout)
        print("msr: FAIL")
        return 1

    log = log_path.read_text(encoding="utf-8", errors="replace")
    passed = True
    for label, expected in CHECKS:
        if expected in log:
            print(f"  PASS {label}")
        else:
            print(f"  FAIL {label}: missing {expected}")
            passed = False

    data = (here / "msr.bin").read_bytes()
    # MSR control,r0 at +8; status,r0 at +16; vbr,r3 at +32.
    encodings = ((8, bytes.fromhex("00001006")), (16, bytes.fromhex("00000006")), (32, bytes.fromhex("00002306")))
    for offset, expected in encodings:
        ok = data[offset:offset+4] == expected
        print(f"  {'PASS' if ok else 'FAIL'} encoding @+0x{offset:02x}")
        passed &= ok

    print(f"msr: {'PASS' if passed else 'FAIL'}")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
