#include "../main/game.c"
#include <stdio.h>
void snd(int a,int b,int c,int d,int e,int f){}
int main(void){uint32_t t=1000;g_begin(t);int tot=0,st=0;for(int l=0;l<21;l++){load_(l);go_(PLAY);s_time=2;int n=0,stuck=0;float ex=0,ez=0;for(int z=1;z<GZ-1;z++)for(int x=1;x<GX-1;x++){if(s_map[z][x])continue;bool a=s_map[z][x-1]&&s_map[z][x+1],b=s_map[z-1][x]&&s_map[z+1][x];if(!a&&!b)continue;n++;
int s=(a?s_map[z][x-1]:s_map[z-1][x])-1;float h=top_(s,x+.5f,z+.5f);
bool out=false;for(int dir=0;dir<4&&!out;dir++){load_(l);go_(PLAY);s_time=2;put_(V(x+.5f,h+.9f,z+.5f),0);B.ground=false;s_push=0;float y0=B.p.y;for(int f=0;f<150;f++){t+=33;g_tilt(dir==0?16:dir==1?-16:0,dir==2?16:dir==3?-16:0);g_frame(t,0,0);if(s_st!=PLAY||(B.ground&&hypotf(B.p.x-x-.5f,B.p.z-z-.5f)>1)){out=true;break;}}}if(!out){stuck++;ex=x;ez=z;}}
if(n)printf("level %2d %-16s %3d narrow spots, %3d you can't tip your way out of (like %.0f,%.0f)\n",l+1,L->name,n,stuck,ex,ez);tot+=n;st+=stuck;}printf("total %d, trapped %d\n",tot,st);return 0;}
