"""Compatibility entry point for multi-zone DNS and UID regression."""
from pathlib import Path
import subprocess
import sys
here=Path(__file__).resolve().parent
raise SystemExit(subprocess.call([sys.executable,str(here/'test_dns_service_guest.py')]))
