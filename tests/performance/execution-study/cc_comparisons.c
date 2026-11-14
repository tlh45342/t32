int main(void) {
 int a = -2147483647 - 1;
 int b = 2147483647;
 int z = 0;
 int n = -1;
 int one = 1;
 int mask = 0;
 if(a<b) mask=mask+1;
 if(b>a) mask=mask+2;
 if(a<=b) mask=mask+4;
 if(b>=a) mask=mask+8;
 if(z==z) mask=mask+16;
 if(n!=one) mask=mask+32;
 if(b<a) mask=mask+64;
 if(a>b) mask=mask+128;
 if(a>=b) mask=mask+256;
 if(b<=a) mask=mask+512;
 if(n==one) mask=mask+1024;
 if(z!=z) mask=mask+2048;
 return mask;
}
