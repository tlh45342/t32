from pathlib import Path
p=Path(r'O:\t32\toolchain\t32-cc\src\t32-cc.c')
s=p.read_text()
start=s.index('static void emit_bool_nonzero(')
end=s.index('#define MAX_CALL_SCRATCH_SLOTS',start)
assert 'static void emit_signed_less_than(' in s[start:end]
s=s[:start]+s[end:]
p.write_text(s)
print('Removed 3 unused legacy comparison emitters')
