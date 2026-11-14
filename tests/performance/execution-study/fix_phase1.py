from pathlib import Path
p=Path(r'O:\t32\vm\libt32vm\src\t32.c')
s=p.read_text()
a='''    case T32_OPCODE_LDWO:
    case T32_OPCODE_STWO:
        allowed = 0xffffffffu;'''
b='''    case T32_OPCODE_LDWO:
    case T32_OPCODE_STWO:
    case T32_OPCODE_ADDS:
    case T32_OPCODE_SUBS:
        allowed = 0xffffffffu;'''
assert s.count(a)==1
p.write_text(s.replace(a,b))
