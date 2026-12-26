#include "../main/game.c"
#include <stdlib.h>
static int hits; void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)c;(void)d;(void)e;(void)f; hits++;}
int main(void){int lo=1<<30,hi=0,miss=0;srand(4);int cnt[400]={0};for(int k=0;k<400;k++){uint32_t t=1000+k*7;g_begin(t);a_till=0;a_imp=0;KEEP.sound=0;load_(0);put_(V(L->gx,s_goaly+R,L->gz-3),0);go_(PLAY);s_time=3;g_frame(t,0,0);s_fly=0;go_(GOAL);hits=0;while(s_st==GOAL){t+=22+rand()%25+(rand()%40==0?60:0);g_frame(t,0,0);}cnt[k]=hits;if(hits>hi)hi=hits;}for(int k=0;k<400;k++){miss+=cnt[k]!=hi;if(cnt[k]<lo)lo=cnt[k];}printf("goal scene played 400 times: %d of them had a sound missing (notes %d..%d)\n",miss,lo,hi);return 0;}
