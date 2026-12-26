// the stunt park's edges, hit flat out from everywhere
#include "../main/game.c"
#include <stdio.h>
#include <stdlib.h>
void snd(int a,int b,int c,int d,int e,int f){}
int main(void){uint32_t t=1000;srand(3);g_begin(t);int out=0,low=0,stuck=0,runs=0,nan_=0,trap=0;float maxy=0,maxv=0,minx=99,maxx=0,minz=99,maxz=0;float ex=0,ez=0;
for(int k=0;k<150;k++){load_(PARK);s_wheelgo=0;go_(PLAY);s_time=2;float side=(k%360)*PI/180,px=24+cosf(side)*18,pz=34+sinf(side)*27;px=clampf(px,3.5f,44.5f);pz=clampf(pz,3.5f,64.5f);int g=at_(px,pz,50);float y=g<0?3:top_(g,px,pz)+R;put_(V(px,y,pz),(rand()%628)*.01f);float a=side+((rand()%200)-100)*.012f,v=8+rand()%18;B.v=V(cosf(a)*v,k%3==0?6+rand()%12:0,sinf(a)*v);if(k%3==0){B.p.y+=rand()%6;B.ground=false;}s_hand=0;
int still=0;runs++;float lx=px,lz=pz;float ang=a;for(int f=0;f<200;f++){t+=33;if(f%40==39)ang=(rand()%628)*.01f;float s=sinf(s_yaw),c=cosf(s_yaw),wx=cosf(ang)*24,wz=sinf(ang)*24;g_tilt(wx*c-wz*s,wx*s+wz*c);const float y0=B.p.y;g_frame(t,0,f%50<40?K_A:0);if(B.p.y-y0>2.5f&&y0<0)low++;
if(!(B.p.x==B.p.x)||!(B.v.x==B.v.x)){nan_++;break;}if(B.p.x<2.7f||B.p.x>45.3f||B.p.z<2.7f||B.p.z>65.3f){out++;ex=B.p.x;ez=B.p.z;}if(B.p.y<-.5f){low++;ex=B.p.x;ez=B.p.z;}
if(B.p.y>maxy)maxy=B.p.y;float V_=sqrtf(B.v.x*B.v.x+B.v.z*B.v.z);if(V_>maxv)maxv=V_;if(s_st!=PLAY)trap++;if(s_wheelgo<=0&&hypotf(B.p.x-lx,B.p.z-lz)<.25f){if(++still==90){stuck++;ex=B.p.x;ez=B.p.z;}}else{still=0;lx=B.p.x;lz=B.p.z;}
if(B.p.x<minx)minx=B.p.x;if(B.p.x>maxx)maxx=B.p.x;if(B.p.z<minz)minz=B.p.z;if(B.p.z>maxz)maxz=B.p.z;}}
printf("%d runs: got out %d, fell through %d, stuck %d, broke %d, sent back or lost %d (last at %.1f,%.1f) | highest %.1f fastest %.1f | x %.2f..%.2f z %.2f..%.2f\n",runs,out,low,stuck,nan_,trap,ex,ez,maxy,maxv,minx,maxx,minz,maxz);return 0;}
