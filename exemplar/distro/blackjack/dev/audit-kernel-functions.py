from pathlib import Path
import re
roots={
"ARM7":Path("O:/arm7/exemplar/distro/blackjack/kernel/kernel.c"),
"x86":Path("O:/x86-exemplar/blackjack/kernel/kernel.c"),
"T32":Path("O:/t32/exemplar/distro/blackjack/src/main.c"),
}
pattern=re.compile(r"^\s*(?:(?:static|extern|inline|const|unsigned|signed|void|int|char|long|short|uint32_t|size_t|ssize_t|struct\s+\w+)\s+)+\**\s*([a-zA-Z_]\w*)\s*\([^;]*\)\s*(?:\{|$)")
for name,p in roots.items():
    lines=p.read_text(errors="replace").splitlines()
    print("\n###",name,p,"lines",len(lines))
    found=[]
    for i,line in enumerate(lines):
        m=pattern.match(line)
        if m and not line.rstrip().endswith(";"):
            found.append((i+1,m.group(1)))
    print("FUNCTIONS",len(found))
    for line,fn in found:
        print(f"{line:5} {fn}")
