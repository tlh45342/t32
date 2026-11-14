#!/usr/bin/env python3
"""Static instruction histogram for T32 flat binaries; never call this dynamic frequency."""
import argparse, collections, pathlib, struct
NAMES={0x00:"HALT",0x01:"NOP",0x02:"TRAP",0x03:"IRET",0x04:"CPUID",0x05:"MRS",0x06:"MSR",0x07:"SVC",0x08:"MOV",0x09:"MOVI",
0x10:"LDB",0x11:"LDH",0x12:"LDW",0x13:"STB",0x14:"STH",0x15:"STW",0x18:"ADD",0x19:"ADDI",0x1a:"SUB",0x1b:"SUBI",0x1c:"MUL",0x1d:"MULU",0x1e:"DIV",0x1f:"DIVU",0x20:"AND",0x21:"OR",0x22:"XOR",0x23:"NOT",0x24:"SHL",0x25:"SHR",0x26:"SAR",0x28:"CMP",0x29:"CMPI",0x2a:"JMP",0x2b:"JZ",0x2c:"JNZ",0x30:"PUSH",0x31:"POP",0x32:"CALL",0x33:"RET",0x34:"LDWO",0x35:"STWO",0x36:"SEQ",0x37:"SNE",0x38:"SLT",0x39:"SLTU",0x3a:"SLE",0x3b:"SLEU",0x3c:"ADDS",0x3d:"SUBS"}
EXT={0x02,0x09,0x19,0x1b,0x29,0x2a,0x2b,0x2c,0x32}
def analyze(path):
    data=path.read_bytes(); counts=collections.Counter(); pc=0; words=0
    while pc+4<=len(data):
        op=data[pc+3]; counts[NAMES.get(op,"UNKNOWN_%02X"%op)]+=1; pc+=4;words+=1
        if op in EXT:
            if pc+4>len(data):raise ValueError("truncated extension word at %d"%pc)
            pc+=4;words+=1
    if pc!=len(data):raise ValueError("unaligned trailing bytes")
    print("File:",path,"bytes:",len(data),"decoded instructions:",sum(counts.values()),"fetch words:",words)
    for name,n in counts.most_common():
        print("%-12s %6d %6.2f%%"%(name,n,100*n/sum(counts.values())))
if __name__=="__main__":
    a=argparse.ArgumentParser();a.add_argument("files",nargs="+",type=pathlib.Path);args=a.parse_args()
    for p in args.files:analyze(p)
