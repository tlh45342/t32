#!/usr/bin/env python3
from __future__ import annotations

import os
import subprocess
from pathlib import Path

VM = os.environ.get("T32_RUN", "t32-run.exe" if os.name == "nt" else "t32-run")

CHECKS = (
    ("binary loaded", "loaded mrs.bin at 0x00001000"),
    ("STATUS packs N after 0-1 compare", "r2 =0x00000004"),
    ("CONTROL resets clear", "r3 =0x00000000"),
    ("VBR resets clear", "r4 =0x00000000"),
    ("carry preserved", "carry=0"),
    ("zero preserved", "zero=0"),
    ("negative preserved", "negative=1"),
    ("overflow preserved", "overflow=0"),
    ("halted", "state=halted"),
    ("instruction count", "instructions=7"),
)


def main() -> int:
    here = Path(__file__).resolve().parent
    log_path = here / "mrs.log"
    log_path.unlink(missing_ok=True)
    print("Running mrs...")

    with (here / "test.script").open("r", encoding="utf-8") as script:
        completed = subprocess.run(
            [VM], cwd=here, stdin=script,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, check=False,
        )

    if completed.returncode != 0 or not log_path.exists():
        print(completed.stdout)
        print("mrs: FAIL")
        return 1

    log = log_path.read_text(encoding="utf-8", errors="replace")
    passed = True
    for label, expected in CHECKS:
        if expected in log:
            print(f"  PASS {label}")
        else:
            print(f"  FAIL {label}: missing {expected}")
            passed = False

    data = (here / "mrs.bin").read_bytes()
    # MRS r2,status at +20; r3,control at +24; r4,vbr at +28.
    encodings = ((20, bytes.fromhex("00002005")), (24, bytes.fromhex("00003105")), (28, bytes.fromhex("00004205")))
    for offset, expected in encodings:
        ok = data[offset:offset+4] == expected
        print(f"  {'PASS' if ok else 'FAIL'} encoding @+0x{offset:02x}")
        passed &= ok

    print(f"mrs: {'PASS' if passed else 'FAIL'}")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
