#include "../main/game.c"
#include "../main/synth.h"
static double now_; static bool loud; void snd(int in,int ms,int f0,int f1,int vol,int kind){if(loud)sy_add(now_+in,ms,f0,f1,vol,kind);}
static uint32_t t=1000; static int bad;
#define BAD(...) (printf("PROBLEM: " __VA_ARGS__),bad++)
static void drive(float X,float Z,float cap,float dt){float dx=X-B.p.x,dz=Z-B.p.z,l=sqrtf(dx*dx+dz*dz)+.001f,s=fminf(cap,l*2+.5f),vx=dx/l*s-B.v.x,vz=dz/l*s-B.v.z;s_yaw=0;s_tx=clampf(vx*9,-22,22);s_ty=clampf(vz*9,-22,22);step_(dt,true);}
int main(void){
 sy_init();g_begin(t);g_still=9;KEEP.reach=PARK;
 // 1 stars
 int n=0,got=0,air=0,big=0;for(int l=0;l<=PARK;l++){load_(l);s_st=PLAY;int N=s_seeds;for(int i=-1;i<N;i++){load_(l);s_wheelgo=-99;v3 p=i<0?s_flower:s_seed[i].p;n++;int s=at_(p.x,p.z,50);if(i>=0&&(s<0||p.y-top_(s,p.x,p.z)>1.5f)){air++;continue;}
   if(s<0){BAD("level %d big star over nothing\n",l+1);continue;}bool ok=false;static const float A[8][2]={{0,-2.5f},{-2.5f,0},{2.5f,0},{0,2.5f},{0,-1.5f},{-1.5f,0},{1.5f,0},{0,1.5f}};for(int k=0;k<8&&!ok;k++){float x=p.x+A[k][0],z=p.z+A[k][1];int q=at_(x,z,p.y+2);if(q<0||fabsf(top_(q,x,z)-top_(s,p.x,p.z))>2.5f||at_((x+p.x)/2,(z+p.z)/2,p.y+2)<0)continue;put_(V(x,top_(q,x,z)+R,z),0);s_clk=0;for(int f=0;f<400;f++){drive(p.x,p.z,3,.01f);float X=p.x-B.p.x,Y=p.y-B.p.y,Z=p.z-B.p.z;if(X*X+Y*Y*.5f+Z*Z<1.21f){ok=true;break;}if(B.p.y<p.y-4)break;}
     if(ok){for(int f=0;f<150;f++)drive(x,z,3,.01f);if(B.p.y<p.y-3)ok=false;}}      // and get back off it again
   if(ok){got++;if(i<0)big++;}else BAD("level %d star %d at %.1f %.1f can't be fetched\n",l+1,i,p.x,p.z);}}
 printf("stars: %d in the game. %d on the ground, all fetched and back safely (%d big ones). %d hang in jumps\n",n,got,big,air);
 // 2 restart spots
 int sp=0;for(int l=0;l<PARK;l++)for(int q=-1;q<LV[l].ns;q++){load_(l);if(q>=0&&!(L->s[q].f&SAFE))continue;sp++;const slab_t*a=q<0?NULL:&L->s[q];float x=q<0?L->sx:(a->x0+a->x1)*.5f,z=q<0?L->sz:(a->z0+a->z1)*.5f;put_(V(x,top_(q<0?at_(x,z,50):q,x,z)+R,z),0);s_st=PLAY;s_tx=s_ty=0;for(int f=0;f<3000;f++)step_(.01f,false);if(fabsf(B.p.x-x)>.3f||fabsf(B.p.z-z)>.3f||B.p.y<0-99)BAD("level %d restart spot %d: moved to %.1f %.1f from %.1f %.1f\n",l+1,q,B.p.x,B.p.z,x,z);}
 printf("restart spots: %d, each left alone for 30 seconds\n",sp);
 // 3 thrown about
 srand(3);long steps=0;int odd=0;for(int l=0;l<22;l++)for(int k=0;k<120;k++){load_(l);s_st=PLAY;s_clk=rand()%900*.01f;const slab_t*a=&L->s[rand()%L->ns];float x=a->x0+(rand()%100)*.01f*(a->x1-a->x0),z=a->z0+(rand()%100)*.01f*(a->z1-a->z0);int q=at_(x,z,50);if(q<0)continue;put_(V(x,top_(q,x,z)+R+rand()%4,z),(rand()%628)*.01f);B.ground=false;B.v=V(rand()%30-15,rand()%20-8,rand()%30-15);float dt=.004f+rand()%7*.001f;for(int f=0;f<900;f++){if(f%60==0){s_tx=rand()%69-34;s_ty=rand()%69-34;}step_(dt,true);steps++;if(!isfinite(B.p.x+B.p.y+B.p.z+B.v.x+B.v.y+B.v.z)){BAD("level %d not a number\n",l+1);break;}float v=sqrtf(B.v.x*B.v.x+B.v.y*B.v.y+B.v.z*B.v.z);if(v>90&&B.p.y>-60){BAD("level %d speed %f\n",l+1,v);break;}if(l==PARK&&B.p.y<-.5f){BAD("fell out of the park at %.1f %.1f\n",B.p.x,B.p.z);break;}
   if(B.p.y>-90){int u=at_(B.p.x,B.p.z,B.p.y+20);if(u>=0&&!(L->s[u].f&3)&&L->s[u].f&SOLID&&B.p.y<top_(u,B.p.x,B.p.z)-.4f)odd++;}}}
 printf("thrown about: %ld steps, %d of them inside a solid ramp\n",steps,odd);if(odd>steps/2000)BAD("gets inside ramps\n");
 // 4 volume
 loud=true;double last=0;for(int v=0;v<=5;v++){KEEP.sound=v?v<<4:S_OFF;sy_master=g_volume();if(!v)sy_master=256;memset(s_q,0,sizeof s_q);memset(s_v,0,sizeof s_v);now_=sy_now;a_till=0;if(start_(6,400))snd(0,400,2000,2000,55,1);double re=0,im=0;uint32_t b[80];long N=0;for(int k=0;k<100;k++){sy_block(b,80);for(int i=0;i<80;i++)for(int q=0;q<32;q+=2,N++)if(b[i]>>(31-q)&1){double a=2*M_PI*2000*N/320000.;re+=cos(a);im+=sin(a);}}double m=sqrt(re*re+im*im)/N;printf("volume %d: loudness %.3f%s\n",v,m,v?"":" (sound off)");if(v&&m<=last)BAD("volume %d isn't louder\n",v);if(!v&&m>0)BAD("off isn't silent\n");last=m;}
 // 5 words that fit
 for(int l=0;l<22;l++){const char*s=LV[l].say;int c=0,k=strlen(s);if(Tw(s)>99){for(int i=0;i<k;i++)if(s[i]==' '&&Twn(s,i)<=99)c=i;if(!c||Tw(s+c+1)>99)BAD("level %d line too long\n",l+1);}if(Tw(LV[l].yay)>120)BAD("level %d ending line too long: %d\n",l+1,Tw(LV[l].yay));if(Jw(LV[l].name,1)>108)BAD("level %d name too long %d\n",l+1,Jw(LV[l].name,1));}
 for(int i=0;i<6;i++)if(Tw(DARE[i])>98)BAD("dare %d too long\n",i);
 printf(bad?"%d problems\n":"no problems\n",bad);return bad>0;}
