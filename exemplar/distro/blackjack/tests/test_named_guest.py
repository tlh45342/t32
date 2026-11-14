"""Compatibility entry point for the native DNS guest regression."""
from pathlib import Path
import subprocess
import sys
here=Path(__file__).resolve().parent
raise SystemExit(subprocess.call([sys.executable,str(here/'test_dns_udp_guest.py')]))
