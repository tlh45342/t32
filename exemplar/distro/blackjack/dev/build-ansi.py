#!/usr/bin/env python3
"""Build Blackjack/T32 ANSI color utilities from O:/local/ansi-colors names."""
from pathlib import Path
import re
import subprocess
root=Path(__file__).resolve().parents[1]
source=Path("O:/local/ansi-colors")
app=root/"apps"/"ansi-colors"
app.mkdir(parents=True,exist_ok=True)
codes={"black":30,"red":31,"green":32,"yellow":33,"blue":34,"magenta":35,"cyan":36,"white":37,
       "gray":90,"bright-red":91,"bright-green":92,"bright-yellow":93,"bright-blue":94,
       "bright-magenta":95,"bright-cyan":96,"bright-white":97,"reset":0,"default":39}
names=sorted(p.stem for p in source.glob("*.c"))
for name in names:
    if name not in codes: raise SystemExit("Unknown ANSI utility: "+name)
    code=codes[name]
    # Encode escape as a C character literal, avoid unsupported stdio/unistd.
    seq="\\x1b["+str(code)+"m"
    c=app/(name+".c")
    raw=[27,91]+[ord(ch) for ch in str(code)]+[109]
    assigns=' '.join('s['+str(i)+']='+str(v)+';' for i,v in enumerate(raw))
    c.write_text('extern int blackjack_write(int fd, char *p, int n);\n'
        'int main(void) { char s[8]; '+assigns+' '
        'if (blackjack_write(1,s,'+str(len(raw))+') == '+str(len(raw))+') return 0; return 1; }\n')
    s=root/"build"/("ansi-"+name+".s")
    o=root/"build"/("ansi-"+name+".o")
    dest=root/"build"/(name+".bin")
    def run(*args):
        subprocess.run(args,cwd=root,check=True)
    run("t32-cc","-S",str(c),"-o",str(s))
    run("t32-as","-f","obj",str(s),"-o",str(o))
    run("t32-ld","-Ttext","0x00068000",str(Path.home()/".local/lib/t32/crt0-blackjack.o"),str(o),"O:/t32/runtime/libt32/build/libt32.a","-o",str(dest))
    print(name, dest.stat().st_size)
print("Built",len(names),"ANSI color utilities")
