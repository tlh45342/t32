extern int blackjack_getargs(int b,int n); extern int blackjack_kill(int pid,int sig); extern int blackjack_peek(int a);
int num(int s){int i;int v;int c;i=0;v=0;while(1){c=blackjack_peek(s+i);if(c<48)break;if(c>57)break;v=v*10+c-48;i=i+1;}return v;}
int main(void){char b[64];int i;int pid;blackjack_getargs(b,64);i=0;while(b[i]!=0){if(b[i]==32)break;i=i+1;}while(b[i]==32)i=i+1;if(b[i]==45){i=i+1;if(b[i]!=57)return 1;i=i+1;while(b[i]==32)i=i+1;}pid=num(b+i);if(pid<2)return 1;if(blackjack_kill(pid,9)<0)return 1;return 0;}
