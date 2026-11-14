from pathlib import Path
p=Path(r'O:\t32\toolchain\t32-as\src\t32-asm.c')
s=p.read_text().replace('\\n        ','\n        ')
p.write_text(s)
