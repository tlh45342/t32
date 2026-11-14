#include "t32.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){
 if(argc!=3)return 2;
 t32_machine_t*m=t32_create(1024*1024);
 if(!m||!t32_load_file(m,argv[1],0x40000))return 3;
 t32_set_pc(m,0x40000);t32_set_register(m,15,0x80000);
 t32_step_result_t rc=t32_run(m,100000);
 printf("result=%d r0=%u pc=%08x count=%llu reason=%s\n",(int)rc,t32_get_register(m,0),t32_get_pc(m),(unsigned long long)t32_get_instruction_count(m),t32_get_halt_reason(m));
 int ok=(rc==T32_STEP_HALTED&&t32_get_register(m,0)==(uint32_t)strtoul(argv[2],NULL,0));
 t32_destroy(m);return ok?0:1;
}
