#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[1]
src = (root / "src" / "runx.c").read_text(encoding="utf-8")
core = (root.parent / "libt32vm" / "src" / "t32.c").read_text(encoding="utf-8")

def check(ok, label):
    print(("PASS " if ok else "FAIL ") + label)
    if not ok:
        raise SystemExit(1)

check("char machine_name[64];" in src, "runx stores Switchyard endpoint identity")
check("g_runx.machine_name" in src and "cfg.name" in src, "machine name is copied from machine definition")
check('g_runx.machine_name[0] ? g_runx.machine_name : "t32-runx"' in src, "direct-run fallback remains available")
check('sy_open(host,port,name)' in core, "libt32vm uses endpoint name as Switchyard client name")
check('sy_open(host,port,"libt32vm")' not in core, "hard-coded libt32vm client name removed")
print("T32 Switchyard identity: PASS")
