extern int puts(char *s);
extern int putchar(int ch);
extern int t32_rtc_epoch(void);

int print_uint(int v) { char b[16]; int n; if(v==0){putchar(48);return 0;} n=0; while(v>0){b[n]=48+(v-(v/10)*10);n=n+1;v=v/10;} while(n>0){n=n-1;putchar(b[n]);} return 0; }
int proc1(int a,int b){int c;c=a+b;if(c>1000)c=c-997;return c;}
int proc2(int a){if(a<10)return a+3;return a-7;}

int main(void)
{
    int runs; int i; int a; int b; int c; int start; int finish; int elapsed;
    runs=500000; i=0; a=1; b=2; c=3;
    puts("Dhrystone/T32 integer benchmark");
    puts("runs:"); print_uint(runs); putchar(10);
    start=t32_rtc_epoch();
    while(i<runs){a=proc1(a,b);b=proc2(b+c);if(b>2000)b=b/5;c=proc1(c,a);if(c>2000)c=c/3;i=i+1;}
    finish=t32_rtc_epoch(); elapsed=finish-start;
    puts("checksum:"); print_uint(a+b+c); putchar(10);
    puts("elapsed seconds:"); print_uint(elapsed); putchar(10);
    if(elapsed>0){puts("dhrystones/second:");print_uint(runs/elapsed);putchar(10);}
    else puts("dhrystones/second: >500000");
    return 0;
}
