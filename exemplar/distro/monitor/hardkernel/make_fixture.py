#!/usr/bin/env python3
from pathlib import Path
import sys
src = Path(sys.argv[1])
dst = Path(sys.argv[2])
marker_offset = 60000
b = bytearray(src.read_bytes())
if len(b) > marker_offset:
    raise SystemExit(f"base kernel too large: {len(b)} > {marker_offset}")
b.extend(b"\0" * (marker_offset - len(b)))
b.append(0xA5)
dst.write_bytes(b)
print(f"built {dst} ({len(b)} bytes, marker @ {marker_offset})")
