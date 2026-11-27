"""Explicit developer import; normal builds use checked-in sources."""
from pathlib import Path
import shutil
root = Path(__file__).resolve().parents[1]
up = Path("O:/local/coreutil")
dest = root / "local/coreutils"
for p in up.rglob("*"):
    if p.is_file() and p.suffix in (".c", ".h", ".md") and p.name != "pp-debug.c":
        target = dest / "upstream" / p.relative_to(up)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(p, target)
