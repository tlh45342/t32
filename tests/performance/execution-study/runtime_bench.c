/* Whole-program uninstrumented t32_run benchmark; startup/reset included. */
#include "t32.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
int main(int argc,char **argv) {
 if(argc!=4)return 2;
 int repeats=atoi(argv[3]);uint32_t expected=(uint32_t)strtoul(argv[2],0,0);
 t32_machine_t *m=t32_create(1024*1024);
 if(!m||repeats<1)return 3;
 clock_t begin=clock();unsigned long long total=0;
 for(int i=0;i<repeats;i++) {
  t32_reset(m);
  if(!t32_load_file(m,argv[1],0x40000))return 4;
  t32_set_pc(m,0x40000);t32_set_register(m,15,0x80000);
  t32_step_result_t result=t32_run(m,10000000);
  if(result!=T32_STEP_HALTED||t32_get_register(m,0)!=expected) {
   printf("FAIL at %d result=%d r0=%u\n",i,result,t32_get_register(m,0));return 5;
  }
  total+=t32_get_instruction_count(m);
 }
 double seconds=(double)(clock()-begin)/CLOCKS_PER_SEC;
 printf("%s repeats=%d cpu_seconds=%.6f total_guest_instructions=%llu\n",
 argv[1],repeats,seconds,total);
 t32_destroy(m);return 0;
}
