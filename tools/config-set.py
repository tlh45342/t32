#!/usr/bin/env python3
"""Write the small T32 project-local config.mk file."""
from pathlib import Path
import sys

ALLOWED = ("PERF", "DEBUG")

def parse_bool(name, value):
    if value not in ("0", "1"):
        raise ValueError(f"{name} must be 0 or 1")
    return value

def main(argv):
    quiet = False
    if "--quiet" in argv:
        quiet = True
        argv = [arg for arg in argv if arg != "--quiet"]
    if len(argv) < 2:
        print("usage: config-set.py CONFIG [NAME=VALUE ...]", file=sys.stderr)
        return 2
    path = Path(argv[1])
    values = {"PERF": "0", "DEBUG": "0"}
    if path.exists():
        for raw in path.read_text(encoding="utf-8").splitlines():
            if "=" in raw and not raw.lstrip().startswith("#"):
                k, v = raw.split("=", 1)
                k, v = k.strip().upper(), v.strip()
                if k in values and v in ("0", "1"):
                    values[k] = v
    for arg in argv[2:]:
        if "=" not in arg:
            print(f"config-set: expected NAME=VALUE, got {arg!r}", file=sys.stderr)
            return 2
        k, v = arg.split("=", 1)
        k = k.strip().upper(); v = v.strip()
        if k not in ALLOWED:
            print(f"config-set: unknown setting {k}", file=sys.stderr)
            return 2
        try:
            values[k] = parse_bool(k, v)
        except ValueError as e:
            print(f"config-set: {e}", file=sys.stderr)
            return 2
    path.write_text(
        f"PERF={values['PERF']}\n"
        f"DEBUG={values['DEBUG']}\n",
        encoding="ascii",
    )
    if not quiet:
        print(f"Updated {path}")
        for k in ALLOWED:
            print(f"  {k}={values[k]}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
