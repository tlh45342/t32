from pathlib import Path
p=Path(r'O:\t32\toolchain\t32-as\src\t32-asm.c')
s=p.read_text()
def once(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
once('    OP_RET     = 0x33','''    OP_RET     = 0x33,
    OP_LDWO    = 0x34,
    OP_STWO    = 0x35,
    OP_SEQ     = 0x36,
    OP_SNE     = 0x37,
    OP_SLT     = 0x38,
    OP_SLTU    = 0x39,
    OP_SLE     = 0x3A,
    OP_SLEU    = 0x3B,
    OP_ADDS    = 0x3C,
    OP_SUBS    = 0x3D''')
# helper after parse_value is defined, before flat emission; inject before flat emitter
marker='''    } else if (strcmp(operation, "ldb") == 0) {'''
helper='''    } else if (strcmp(operation, "ldwo") == 0 || strcmp(operation, "stwo") == 0 ||
               strcmp(operation, "adds") == 0 || strcmp(operation, "subs") == 0) {
        uint8_t code = !strcmp(operation,"ldwo")?OP_LDWO:!strcmp(operation,"stwo")?OP_STWO:
                       !strcmp(operation,"adds")?OP_ADDS:OP_SUBS;
        uint32_t imm;
        REQUIRE_COUNT(4, "usage: ldwo/stwo/adds/subs rd, ra, signed_imm12");
        imm = parse_value(tokens[3], line_number);
        if (!(imm <= 2047u || imm >= 0xfffff800u))
            fail_line(line_number, "signed immediate must fit -2048..2047");
        write_u32(output, encode_instruction(code,
            (uint8_t)parse_register(tokens[1],line_number),
            (uint8_t)parse_register(tokens[2],line_number),0) | (imm & 0xfffu));
    } else if (!strcmp(operation,"seq") || !strcmp(operation,"sne") ||
               !strcmp(operation,"slt") || !strcmp(operation,"sltu") ||
               !strcmp(operation,"sle") || !strcmp(operation,"sleu")) {
        uint8_t code = !strcmp(operation,"seq")?OP_SEQ:!strcmp(operation,"sne")?OP_SNE:
                       !strcmp(operation,"slt")?OP_SLT:!strcmp(operation,"sltu")?OP_SLTU:
                       !strcmp(operation,"sle")?OP_SLE:OP_SLEU;
        REQUIRE_COUNT(4, "usage: comparison rd, ra, rb");
        EMIT_RRR(code,tokens[1],tokens[2],tokens[3]);
'''
once(marker,helper+marker)
marker='''    else if(!strcmp(op,"ldb")){OREQ(3,"usage: ldb rd, [ra]");ORR(OP_LDB,tokens[1],tokens[2]);}'''
block='''    else if(!strcmp(op,"ldwo")||!strcmp(op,"stwo")||!strcmp(op,"adds")||!strcmp(op,"subs")){
        uint8_t code=!strcmp(op,"ldwo")?OP_LDWO:!strcmp(op,"stwo")?OP_STWO:!strcmp(op,"adds")?OP_ADDS:OP_SUBS;
        uint32_t imm;
        OREQ(4,"usage: ldwo/stwo/adds/subs rd, ra, signed_imm12");
        if(!obj_parse_numeric(tokens[3],&imm))fail_line(line_number,"signed immediate must be numeric");
        if(!(imm<=2047u||imm>=0xfffff800u))fail_line(line_number,"signed immediate must fit -2048..2047");
        obj_emit_u32(obj_current_section,encode_instruction(code,
            (uint8_t)parse_register(tokens[1],line_number),
            (uint8_t)parse_register(tokens[2],line_number),0)|(imm&0xfffu));
    }
    else if(!strcmp(op,"seq")||!strcmp(op,"sne")||!strcmp(op,"slt")||!strcmp(op,"sltu")||!strcmp(op,"sle")||!strcmp(op,"sleu")){
        uint8_t code=!strcmp(op,"seq")?OP_SEQ:!strcmp(op,"sne")?OP_SNE:!strcmp(op,"slt")?OP_SLT:!strcmp(op,"sltu")?OP_SLTU:!strcmp(op,"sle")?OP_SLE:OP_SLEU;
        OREQ(4,"usage: comparison rd, ra, rb");ORRR(code,tokens[1],tokens[2],tokens[3]);
    }
'''
once(marker,block+marker)
p.write_text(s)
print('Assembler both emission paths updated')
