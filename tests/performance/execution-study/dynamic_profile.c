/* Dynamic opcode profiler. Diagnostic only: per-step memory reads affect runtime. */
#include "t32.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static const char *names[256] = {
 [0x00]="HALT",[0x08]="MOV",[0x09]="MOVI",[0x12]="LDW",[0x15]="STW",
 [0x18]="ADD",[0x19]="ADDI",[0x1a]="SUB",[0x1b]="SUBI",[0x1c]="MUL",
 [0x20]="AND",[0x21]="OR",[0x22]="XOR",[0x23]="NOT",[0x25]="SHR",
 [0x2a]="JMP",[0x2b]="JZ",[0x2c]="JNZ",[0x32]="CALL",[0x33]="RET",
 [0x34]="LDWO",[0x35]="STWO",[0x36]="SEQ",[0x37]="SNE",[0x38]="SLT",
 [0x39]="SLTU",[0x3a]="SLE",[0x3b]="SLEU",[0x3c]="ADDS",[0x3d]="SUBS"
};
static int ext(unsigned op) {
 return op==0x02||op==0x09||op==0x19||op==0x1b||op==0x29||
 op==0x2a||op==0x2b||op==0x2c||op==0x32;
}
int main(int argc,char**argv) {
 unsigned long long counts[256]={0},total=0,words=0;
 uint32_t expected;
 t32_machine_t *m;
 t32_step_result_t rc=T32_STEP_OK;
 if(argc!=3)return 2;
 expected=(uint32_t)strtoul(argv[2],NULL,0);
 m=t32_create(1024*1024);
 if(!m||!t32_load_file(m,argv[1],0x40000))return 3;
 t32_set_pc(m,0x40000);t32_set_register(m,15,0x80000);
 while(total<1000000) {
  uint8_t raw[4];uint32_t pc=t32_get_pc(m);unsigned op;
  if(!t32_read_memory(m,pc,raw,4)){fprintf(stderr,"fetch error %08x\n",pc);return 4;}
  op=raw[3];counts[op]++;total++;words+=1+ext(op);
  rc=t32_step(m);
  if(rc!=T32_STEP_OK)break;
 }
 printf("file=%s rc=%d r0=%u dynamic_instructions=%llu dynamic_fetch_words=%llu\n",
 argv[1],rc,t32_get_register(m,0),total,words);
 for(unsigned op=0;op<256;op++)if(counts[op])
  printf("%-12s 0x%02x %10llu %6.2f%%\n",names[op]?names[op]:"OTHER",op,
  counts[op],100.0*(double)counts[op]/(double)total);
 int ok=rc==T32_STEP_HALTED&&t32_get_register(m,0)==expected;
 t32_destroy(m);return ok?0:1;
}
