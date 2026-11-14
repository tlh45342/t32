#include "t32.h"
#include <stdint.h>
#include <stdio.h>
static void put32(uint8_t *p,uint32_t x){for(int i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
static int run(uint8_t op,unsigned rd,unsigned ra,unsigned rb,int disp,uint32_t a,uint32_t b,uint32_t expected,int checkmem){
 t32_machine_t*m=t32_create(1024*1024);uint8_t code[8]={0};int ok;
 if(!m)return 1;
 uint32_t w=((uint32_t)op<<24)|(rd<<20)|(ra<<16)|(rb<<12);
 if(op==T32_OPCODE_LDWO||op==T32_OPCODE_STWO||op==T32_OPCODE_ADDS||op==T32_OPCODE_SUBS)w=(w&~0xfffu)|((uint32_t)disp&0xfffu);
 put32(code,w);put32(code+4,(uint32_t)T32_OPCODE_HALT<<24);
 t32_write_memory(m,0x100,code,8);t32_set_pc(m,0x100);
 t32_set_register(m,ra,a);t32_set_register(m,rb,b);
 if(op==T32_OPCODE_STWO)t32_set_register(m,rd,b);
 if(op==T32_OPCODE_LDWO){uint8_t val[4];put32(val,b);t32_write_memory(m,a+disp,val,4);}
 if(t32_step(m)!=T32_STEP_OK){printf("FAIL opcode %02x fault %s\n",op,t32_get_halt_reason(m));return 1;}
 uint32_t actual=t32_get_register(m,rd);
 if(checkmem){uint8_t val[4];t32_read_memory(m,a+disp,val,4);actual=(uint32_t)val[0]|((uint32_t)val[1]<<8)|((uint32_t)val[2]<<16)|((uint32_t)val[3]<<24);}
 ok=actual==expected;
 if(!ok)printf("FAIL %02x expected=%08x actual=%08x\n",op,expected,actual);
 t32_destroy(m);return !ok;
}
int main(void){int fails=0;
 fails+=run(T32_OPCODE_SEQ,1,2,3,0,5,5,1,0);
 fails+=run(T32_OPCODE_SNE,1,2,3,0,5,7,1,0);
 fails+=run(T32_OPCODE_SLT,1,2,3,0,0xffffffffu,1,1,0);
 fails+=run(T32_OPCODE_SLTU,1,2,3,0,0xffffffffu,1,0,0);
 fails+=run(T32_OPCODE_SLE,1,2,3,0,1,1,1,0);
 fails+=run(T32_OPCODE_SLEU,1,2,3,0,2,1,0,0);
 fails+=run(T32_OPCODE_ADDS,1,2,3,-3,10,0,7,0);
 fails+=run(T32_OPCODE_SUBS,1,2,3,-3,10,0,13,0);
 fails+=run(T32_OPCODE_LDWO,1,2,3,-4,0x400,0x12345678u,0x12345678u,0);
 fails+=run(T32_OPCODE_STWO,1,2,3,12,0x400,0x12345678u,0x12345678u,1);
 printf("T32+ phase1: %s (%d/10)\n",fails?"FAIL":"PASS",10-fails);
 return fails?1:0;}
