#!/usr/bin/env python3
"""Build T32 downstream spinner programs using the shared crt0."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
for name in ('spin1','spin2'):
    src=root/'downstream'/'spinners'/'src'/(name+'.c')
    dst=root/'build'/(name+'.bin')
    subprocess.run(['t32-cc','--blackjack',str(src),'-o',str(dst)],cwd=root,check=True)
    print('PASS spinner',name,dst.stat().st_size,'bytes',flush=True)
