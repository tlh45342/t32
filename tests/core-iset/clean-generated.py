#!/usr/bin/env python3
"""Cross-platform cleanup for instruction test generated artifacts."""
from pathlib import Path
import sys

for pattern in sys.argv[1:]:
    for path in Path(".").glob(pattern):
        if path.is_file():
            path.unlink()
