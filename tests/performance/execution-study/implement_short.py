from pathlib import Path
p=Path(r'O:\t32\toolchain\t32-cc\src\t32-cc.c')
s=p.read_text()
a='''    fprintf(output, "    movi r10, 0x%08X\\n", offset);
    fprintf(output, "    add  r%u, r15, r10\\n", reg);'''
b='''    if (offset <= 2047u)
        fprintf(output, "    adds r%u, r15, %u\\n", reg, offset);
    else {
        fprintf(output, "    movi r10, 0x%08X\\n", offset);
        fprintf(output, "    add  r%u, r15, r10\\n", reg);
    }'''
assert s.count(a)==1;s=s.replace(a,b)
a='''        if (offset == 0u) fprintf(output, "    stw  r%u, [r15]\\n", reg);
        else { fprintf(output, "    movi r10, 0x%08X\\n", offset); fprintf(output, "    add  r10, r15, r10\\n"); fprintf(output, "    stw  r%u, [r10]\\n", reg); }'''
b='''        if (offset <= 2047u) fprintf(output, "    stwo r%u, r15, %u\\n", reg, offset);
        else { fprintf(output, "    movi r10, 0x%08X\\n", offset); fprintf(output, "    add  r10, r15, r10\\n"); fprintf(output, "    stw  r%u, [r10]\\n", reg); }'''
assert s.count(a)==1;s=s.replace(a,b)
a='''        if (offset == 0u) fprintf(output, "    ldw  r%u, [r15]\\n", reg);
        else { fprintf(output, "    movi r10, 0x%08X\\n", offset); fprintf(output, "    add  r10, r15, r10\\n"); fprintf(output, "    ldw  r%u, [r10]\\n", reg); }'''
b='''        if (offset <= 2047u) fprintf(output, "    ldwo r%u, r15, %u\\n", reg, offset);
        else { fprintf(output, "    movi r10, 0x%08X\\n", offset); fprintf(output, "    add  r10, r15, r10\\n"); fprintf(output, "    ldw  r%u, [r10]\\n", reg); }'''
assert s.count(a)==1;s=s.replace(a,b)
# frame change via replacing format strings with conditional expressions
a='''                "    subi r15, r15, %u\\n",
                program->local_count, frame_size, frame_size);'''
b='''                "    %s r15, r15, %u\\n",
                program->local_count, frame_size,
                frame_size <= 2047u ? "subs" : "subi", frame_size);'''
assert s.count(a)==2;s=s.replace(a,b)
a='''        fprintf(output, "    addi r15, r15, %u\\n", frame_size);'''
b='''        fprintf(output, "    %s r15, r15, %u\\n",
                frame_size <= 2047u ? "adds" : "addi", frame_size);'''
assert s.count(a)==1;s=s.replace(a,b)
p.write_text(s);print('short frame, scratch and address generation installed')
