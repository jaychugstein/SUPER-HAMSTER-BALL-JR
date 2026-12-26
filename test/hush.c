// nothing should make a noise by itself: sit still on every screen and count
#include "../main/game.c"
#include <stdio.h>
static int n; void snd(int a,int b,int c,int d,int e,int f){n++;}
int main(void){uint32_t t=1000;g_begin(t);static const char*const N[]={"title","level list","level intro","hold still","playing","menu in a level"};int bad=0;for(int st=PICK;st<=PAUSE;st++)for(int l=0;l<22;l+=3){load_(l);put_(s_safe,0);s_time=3;s_resume=false;go_(st);g_still=0;n=0;for(int f=0;f<150;f++){t+=33;g_tilt(0,0);g_frame(t,0,0);if(st==STEADY)s_in=t;if(s_st!=st)break;}if(n){bad++;printf("%s, level %d: %d notes\n",N[st],l+1,n);}}go_(MENU);n=0;for(int f=0;f<300;f++){t+=33;g_frame(t,0,0);}printf("main menu %d notes. noisy screens: %d\n",n,bad);
load_(0);put_(s_safe,0);go_(PLAY);s_time=3;n=0;for(int f=0;f<60;f++){t+=33;g_tilt(0,9);g_frame(t,0,f>20?K_A:0);}printf("rolling and boosting still makes noises: %s\n",n?"yes":"NO");return 0;}
