/* T32 interpreter microbenchmark. No production files modified. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "t32.h"
#define N 6000000u
#define RUNS 7
static void put32(uint8_t *p, uint32_t v) { for(int i=0;i<4;i++) p[i]=(uint8_t)(v>>(8*i)); }
static double seconds(void) { return (double)clock()/CLOCKS_PER_SEC; }
static int bench(const char *name, int kind) {
    double times[RUNS], tmp;
    for(int trial=0;trial<RUNS;trial++) {
        t32_machine_t *m=t32_create(1024*1024);
        uint8_t code[16]={0};
        uint32_t op=0;
        if(!m) return 1;
        /* instruction at 0x100; jump back from 0x104 or 0x108 */
        switch(kind) {
            case 0: op=T32_OPCODE_NOP<<24; break;
            case 1: op=(T32_OPCODE_ADD<<24)|(1u<<20)|(1u<<16)|(2u<<12); break;
            case 2: op=(T32_OPCODE_CMP<<24)|(1u<<16)|(2u<<12); break;
            case 3: op=(T32_OPCODE_LDW<<24)|(1u<<20)|(3u<<16); break;
            case 4: op=(T32_OPCODE_ADDI<<24)|(1u<<20)|(1u<<16); break;
            case 5: op=(T32_OPCODE_JZ<<24)|(1u<<16); break;
        }
        put32(code,op);
        int ext=(kind==4 || kind==5);
        if(ext) put32(code+4,kind==4?1:0x100);
        put32(code+(ext?8:4),T32_OPCODE_JMP<<24);
        put32(code+(ext?12:8),0x100);
        if(!t32_write_memory(m,0x100,code,ext?16:12)) return 2;
        t32_set_pc(m,0x100);
        t32_set_register(m,1,3);
        t32_set_register(m,2,1);
        t32_set_register(m,3,0x400);
        uint8_t data[4]={0x78,0x56,0x34,0x12};
        t32_write_memory(m,0x400,data,4);
        double start=seconds();
        t32_step_result_t rc=t32_run(m,N);
        times[trial]=seconds()-start;
        if(rc!=T32_STEP_OK || t32_get_instruction_count(m)!=N) {
            printf("ERROR %s rc=%d count=%llu reason=%s\n",name,rc,(unsigned long long)t32_get_instruction_count(m),t32_get_halt_reason(m));
            return 3;
        }
        t32_destroy(m);
    }
    for(int i=0;i<RUNS;i++) for(int j=i+1;j<RUNS;j++) if(times[j]<times[i]) {tmp=times[i];times[i]=times[j];times[j]=tmp;}
    printf("%-9s median_seconds=%.6f guest_mips=%.3f range=[%.6f,%.6f]\n",name,times[RUNS/2],N/(times[RUNS/2]*1e6),times[0],times[RUNS-1]);
    return 0;
}
int main(void) {
    const char *names[]={"NOP","ADD","CMP","LDW","ADDI","JZ"};
    for(int i=0;i<6;i++) if(bench(names[i],i)) return 1;
    return 0;
}
