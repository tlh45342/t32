#!/usr/bin/env python3
"""Persistent per-project build counters. Invoke only on successful builds."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument("file",type=Path)
p.add_argument("--show",action="store_true")
args=p.parse_args()
f=args.file
n=int(f.read_text().strip()) if f.exists() else 0
if not args.show:
    n+=1
    f.write_text(str(n)+"\n")
print(f"{f}: build {n:04d}")
