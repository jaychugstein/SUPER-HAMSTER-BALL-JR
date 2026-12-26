static float P_HIT=1.35f,P_KICK=.16f,P_WIDE=.7f,P_REACH=.35f,P_DRAG=1.3f,P_TIP=.7f;
#define P_HIT P_HIT
#include "../main/game.c"
#include <stdlib.h>
void snd(int a,int b,int c,int d,int e,int f){}
static int roll(float x,float vx,float v){load_(21);go_(PLAY);s_time=2;put_(V(x-vx*(50-44)/v,R,44),0);B.v=V(vx,0,v);s_ms=5000;for(int f=0;f<350;f++){s_ms+=10;step_(.01f,false);pins_(.01f);}return s_pins;}
int main(int c,char**v){g_begin(1000);if(c>6){P_HIT=atof(v[1]);P_KICK=atof(v[2]);P_WIDE=atof(v[3]);P_REACH=atof(v[4]);P_DRAG=atof(v[5]);P_TIP=atof(v[6]);}
if(c>7){for(float x=-1.8f;x<=1.81f;x+=.1f){printf("%5.1f:",x);for(int k=-2;k<=2;k++)printf(" %2d",roll(14+x,k*.8f,14));puts("");}}
int h[11]={0},n=0;float a=0;srand(5);for(int i=0;i<1500;i++){float e=0,w=0;for(int k=0;k<6;k++){e+=(rand()%1000)/1000.f-.5f;w+=(rand()%1000)/1000.f-.5f;}int p=roll(14+e*.75f,w*.7f,11+(rand()%700)/100.f);h[p]++;a+=p;n++;}
printf("avg %.1f strikes %d%% | ",a/n,h[10]*100/n);for(int i=0;i<11;i++)printf("%d ",h[i]*100/n);printf("| dead straight:");for(int q=9;q<20;q+=2)printf(" %d",roll(14,0,q));puts("");return 0;}
