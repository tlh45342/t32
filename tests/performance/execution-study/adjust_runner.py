from pathlib import Path
p=Path(r'O:\t32\tests\performance\execution-study\run_cc_sample.c')
s=p.read_text().replace('#include <stdio.h>','#include <stdio.h>\n#include <stdlib.h>').replace('if(argc!=2)return 2;','if(argc!=3)return 2;').replace('t32_get_register(m,0)==12','t32_get_register(m,0)==(uint32_t)strtoul(argv[2],NULL,0)')
p.write_text(s)
