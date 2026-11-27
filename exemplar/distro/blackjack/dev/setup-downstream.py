#!/usr/bin/env python3
"""Synchronize portable upstream utilities into T32 local sources."""
from pathlib import Path
import shutil

root = Path(__file__).resolve().parents[1]
down = root / "local"
up = Path("O:/local")
mapping = {
    "named": ("named.c", "nslookup.c", "test-receive.c", "test-send.c"),
    "spinners": ("spin1.c", "spin2.c"),
}
for package, names in mapping.items():
    source = up / package / "src"
    dest = down / package / "src"
    dest.mkdir(parents=True, exist_ok=True)
    for name in names:
        if not (source / name).is_file():
            raise FileNotFoundError(source / name)
        shutil.copy2(source / name, dest / name)
        print("LOCAL", dest / name)
dns = root / "network" / "dns"
for name in ("named.conf", "resolv.conf"):
    dest = down / "named" / "config" / name
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(dns / name, dest)
for file in (dns / "zones").glob("*.zone"):
    dest = down / "named" / "config" / "zones" / file.name
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(file, dest)
