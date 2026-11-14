#include "t32.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static unsigned checks, failures;
static void check(int ok,const char *name) {checks++;if(!ok){failures++;printf("FAIL %s\n",name);}}
static void put32(uint8_t *p,uint32_t x){for(int i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
static uint32_t get32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static t32_machine_t*machine(uint32_t insn) {
 t32_machine_t*m=t32_create(1024*1024);uint8_t b[4];
 if(!m)return NULL;put32(b,insn);t32_write_memory(m,0x100,b,4);t32_set_pc(m,0x100);return m;
}
static uint32_t enc(unsigned op,unsigned rd,unsigned ra,unsigned rb) {
 return (op<<24)|(rd<<20)|(ra<<16)|(rb<<12);
}
static uint32_t imm(unsigned op,unsigned rd,unsigned ra,int displacement){
 return enc(op,rd,ra,0)|((uint32_t)displacement&4095u);
}
static void cmp(unsigned op,uint32_t a,uint32_t b,uint32_t want,const char *name){
 t32_machine_t*m=machine(enc(op,1,2,3));t32_flags_t before,after;
 if(!m){check(0,name);return;}
 t32_set_register(m,2,a);t32_set_register(m,3,b);
 before=t32_get_flags(m);
 check(t32_step(m)==T32_STEP_OK,name);
 check(t32_get_register(m,1)==want,name);
 after=t32_get_flags(m);
 check(memcmp(&before,&after,sizeof(before))==0,"comparison flags unchanged");
 t32_destroy(m);
}
static void arith(unsigned op,int displacement,uint32_t a,uint32_t want,const char*name){
 t32_machine_t*m=machine(imm(op,1,2,displacement));t32_flags_t before,after;
 if(!m){check(0,name);return;}
 t32_set_register(m,2,a);before=t32_get_flags(m);
 check(t32_step(m)==T32_STEP_OK,name);
 check(t32_get_register(m,1)==want,name);
 after=t32_get_flags(m);
 check(memcmp(&before,&after,sizeof(before))==0,"short arithmetic flags unchanged");
 t32_destroy(m);
}
static void memop(unsigned op,int displacement,uint32_t base,uint32_t val,int should_fault,const char*name){
 t32_machine_t*m=machine(imm(op,1,2,displacement));uint8_t b[4]={0};
 uint32_t address=base+(uint32_t)displacement;
 if(!m){check(0,name);return;}
 t32_set_register(m,2,base);t32_set_register(m,1,val);
 if(op==T32_OPCODE_LDWO&&!should_fault){put32(b,val);check(t32_write_memory(m,address,b,4),"setup RAM");}
 t32_step_result_t result=t32_step(m);
 check(should_fault?(result==T32_STEP_FAULT):(result==T32_STEP_OK),name);
 if(!should_fault){
  if(op==T32_OPCODE_LDWO)check(t32_get_register(m,1)==val,name);
  else {check(t32_read_memory(m,address,b,4),name);check(get32(b)==val,name);}
 }
 t32_destroy(m);
}
static void invalid_encoding(void){
 t32_machine_t*m=machine(enc(T32_OPCODE_SEQ,1,2,3)|1u);
 check(m&&t32_step(m)==T32_STEP_FAULT,"SEQ reserved bit rejects");
 if(m)t32_destroy(m);
}
int main(void){
 cmp(T32_OPCODE_SEQ,7,7,1,"SEQ equal");
 cmp(T32_OPCODE_SEQ,7,8,0,"SEQ unequal");
 cmp(T32_OPCODE_SNE,7,8,1,"SNE unequal");
 cmp(T32_OPCODE_SNE,7,7,0,"SNE equal");
 cmp(T32_OPCODE_SLT,0x80000000u,0x7fffffffu,1,"SLT signed overflow edge");
 cmp(T32_OPCODE_SLT,0x7fffffffu,0x80000000u,0,"SLT reverse");
 cmp(T32_OPCODE_SLTU,0x80000000u,0x7fffffffu,0,"SLTU unsigned");
 cmp(T32_OPCODE_SLTU,0,0xffffffffu,1,"SLTU zero");
 cmp(T32_OPCODE_SLE,0xffffffffu,0xffffffffu,1,"SLE equal");
 cmp(T32_OPCODE_SLE,0x7fffffffu,0x80000000u,0,"SLE signed");
 cmp(T32_OPCODE_SLEU,0xffffffffu,0xffffffffu,1,"SLEU equal");
 cmp(T32_OPCODE_SLEU,0xffffffffu,0,0,"SLEU reverse");
 arith(T32_OPCODE_ADDS,-2048,2048,0,"ADDS lower bound");
 arith(T32_OPCODE_ADDS,2047,1,2048,"ADDS upper bound");
 arith(T32_OPCODE_ADDS,-1,0,0xffffffffu,"ADDS wrap");
 arith(T32_OPCODE_SUBS,-2048,0,2048,"SUBS lower bound");
 arith(T32_OPCODE_SUBS,2047,2047,0,"SUBS upper bound");
 arith(T32_OPCODE_SUBS,1,0,0xffffffffu,"SUBS wrap");
 memop(T32_OPCODE_LDWO,-2048,0x3000,0x12345678u,0,"LDWO lower bound");
 memop(T32_OPCODE_STWO,-2048,0x3000,0x87654321u,0,"STWO lower bound");
 memop(T32_OPCODE_LDWO,2047,0x3001,0xaabbccddu,0,"LDWO upper bound");
 memop(T32_OPCODE_STWO,2047,0x3001,0xdeadbeefu,0,"STWO upper bound");
 memop(T32_OPCODE_LDWO,-4,0,0,1,"LDWO underflow faults");
 memop(T32_OPCODE_STWO,2047,0x100000u,0,1,"STWO overflow faults");
 invalid_encoding();
 printf("T32+ edge regression: %u checks, %u failures\n",checks,failures);
 return failures?1:0;
}
