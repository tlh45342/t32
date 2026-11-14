from pathlib import Path
r=Path(r'O:\t32')
h=r/'vm/libt32vm/include/t32_opcodes.h'
c=r/'vm/libt32vm/src/t32.c'
hs=h.read_text();cs=c.read_text()
assert 'T32_OPCODE_LDWO' not in hs
hs=hs.replace('    T32_OPCODE_RET   = 0x33','''    T32_OPCODE_RET   = 0x33,

    /* T32+ experimental, version 1: signed imm12 in bits 11..0 */
    T32_OPCODE_LDWO  = 0x34,
    T32_OPCODE_STWO  = 0x35,
    T32_OPCODE_SEQ   = 0x36,
    T32_OPCODE_SNE   = 0x37,
    T32_OPCODE_SLT   = 0x38,
    T32_OPCODE_SLTU  = 0x39,
    T32_OPCODE_SLE   = 0x3A,
    T32_OPCODE_SLEU  = 0x3B,
    T32_OPCODE_ADDS  = 0x3C,
    T32_OPCODE_SUBS  = 0x3D''')
needle='''    case T32_OPCODE_ADD:
    case T32_OPCODE_SUB:
'''
assert cs.count(needle)==1
cs=cs.replace(needle,'''    case T32_OPCODE_SEQ:
    case T32_OPCODE_SNE:
    case T32_OPCODE_SLT:
    case T32_OPCODE_SLTU:
    case T32_OPCODE_SLE:
    case T32_OPCODE_SLEU:
    case T32_OPCODE_ADDS:
    case T32_OPCODE_SUBS:
'''+needle)
needle='''    case T32_OPCODE_STB:
    case T32_OPCODE_STH:
'''
assert cs.count(needle)==1
cs=cs.replace(needle,'''    case T32_OPCODE_LDWO:
    case T32_OPCODE_STWO:
        allowed = 0xffffffffu; /* opcode, rd, ra, signed imm12 */
        break;

'''+needle)
needle='''    case T32_OPCODE_ADD:
        machine->registers[rd] ='''
assert cs.count(needle)==1
insert='''    case T32_OPCODE_LDWO: {
        int32_t disp = (int32_t)(instruction & 0xfffu);
        if (disp & 0x800) disp -= 0x1000;
        address = machine->registers[ra] + (uint32_t)disp;
        if (!fetch_u32(machine, address, &machine->registers[rd]))
            return memory_fault(machine, "LDWO read", address);
        break;
    }
    case T32_OPCODE_STWO: {
        int32_t disp = (int32_t)(instruction & 0xfffu);
        if (disp & 0x800) disp -= 0x1000;
        address = machine->registers[ra] + (uint32_t)disp;
        if (!store_u32(machine, address, machine->registers[rd]))
            return memory_fault(machine, "STWO write", address);
        break;
    }
    case T32_OPCODE_SEQ:
        machine->registers[rd] = machine->registers[ra] == machine->registers[rb];
        break;
    case T32_OPCODE_SNE:
        machine->registers[rd] = machine->registers[ra] != machine->registers[rb];
        break;
    case T32_OPCODE_SLT:
        machine->registers[rd] = (int32_t)machine->registers[ra] < (int32_t)machine->registers[rb];
        break;
    case T32_OPCODE_SLTU:
        machine->registers[rd] = machine->registers[ra] < machine->registers[rb];
        break;
    case T32_OPCODE_SLE:
        machine->registers[rd] = (int32_t)machine->registers[ra] <= (int32_t)machine->registers[rb];
        break;
    case T32_OPCODE_SLEU:
        machine->registers[rd] = machine->registers[ra] <= machine->registers[rb];
        break;
    case T32_OPCODE_ADDS:
        machine->registers[rd] = machine->registers[ra] + (uint32_t)(int32_t)((int32_t)(instruction << 20) >> 20);
        break;
    case T32_OPCODE_SUBS:
        machine->registers[rd] = machine->registers[ra] - (uint32_t)(int32_t)((int32_t)(instruction << 20) >> 20);
        break;

'''
cs=cs.replace(needle,insert+needle)
# Fix signed shifts to use unsigned sign-extension expression with explicit arithmetic.
cs=cs.replace('(uint32_t)(int32_t)((int32_t)(instruction << 20) >> 20)','(uint32_t)((instruction & 0x800u) ? (int32_t)(instruction & 0xfffu) - 4096 : (int32_t)(instruction & 0xfffu))')
c.write_text(cs);h.write_text(hs)
print('Installed 10 experimental opcodes in core and shared header')
