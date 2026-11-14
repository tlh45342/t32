extern int puts(char *s);
extern int putchar(int ch);
extern int t32_rtc_epoch(void);

int print_uint(int v) { char b[16]; int n; if(v==0){putchar(48);return 0;} n=0; while(v>0){b[n]=48+(v-(v/10)*10);n=n+1;v=v/10;} while(n>0){n=n-1;putchar(b[n]);} return 0; }

int main(void)
{
    int i; int x; int start; int finish; int elapsed;
    puts("T32 CPU benchmark");
    puts("integer mix: 1000000 iterations");
    i=0; x=1; start=t32_rtc_epoch();
    while(i<1000000){x=x*3+1;x=x/2;x=x+17;x=x-9;if(x>100000)x=x/7;i=i+1;}
    finish=t32_rtc_epoch(); elapsed=finish-start;
    puts("checksum:"); print_uint(x); putchar(10);
    puts("elapsed seconds:"); print_uint(elapsed); putchar(10);
    if(elapsed>0){puts("iterations/second:");print_uint(1000000/elapsed);putchar(10);}
    else puts("iterations/second: >1000000");
    return 0;
}
