// plays every sound through the real buzzer engine and checks that it comes out clean: one note at a time, never flattened, never too low
#include AUDIO
#include "../main/synth.h"
#include <stdio.h>
#include <stdlib.h>
keep_t KEEP; static int nn,hi,lo_,over; static float S[60][2];
void snd(int in,int ms,int f0,int f1,int vol,int kind){if(ms>0){S[nn][0]=in;S[nn][1]=in+ms;nn++;if(vol>55)hi++;if(f0<900||f1<900)lo_++;}sy_add((double)(sy_now+26+in),ms,f0,f1,vol,kind);}
int main(void){sy_init();int tot=0,bad=0,oh=0,ol=0,oo=0;
#define T(name,call) {for(int i=0;i<400;i++){uint32_t b[80];sy_block(b,80);}nn=hi=lo_=over=0;NOW;call;for(int i=0;i<nn;i++)for(int j=0;j<i;j++)if(S[i][0]<S[j][1]-1&&S[j][0]<S[i][1]-1)over++;int peak=0;long on=0,n=0;for(int i=0;i<500;i++){uint32_t b[80];sy_block(b,80);int c=0,v=0;for(int k=0;k<80;k++)c+=__builtin_popcount(b[k]);for(int k=0;k<SY_VOICES;k++)v+=s_v[k].on;if(v>peak)peak=v;if(c){on+=c;n+=2560;}}printf("%-10s %2d notes  %4.0f ms  too loud %2d  too low %2d  on top of each other %2d  voices at once %d\n",name,nn,nn?S[nn-1][1]:0,hi,lo_,over,peak);tot++;oh+=hi;ol+=lo_;oo+=over;bad+=hi||lo_||over;}
T("tick",a_tick())T("yes",a_yes())T("no",a_no())T("star 1",a_seed(0))T("star 8",a_seed(7))T("big star",a_flower())T("all stars",a_allseeds())T("medal",a_star(1))T("go",a_go())T("boost",a_boost())T("brake",a_skid(14))T("arrows",a_zoom())T("bounce",a_boing())T("bump",a_thud(9))T("wheel",a_ratchet(1300))T("fall",a_fall())T("squeak",a_squeak())T("cat",a_meow())T("clonk",a_clonk())T("crunch",a_crunch())T("chomp",a_chomp())T("chew",a_munch(1))T("uh oh",a_uhoh())T("swell",a_swell(330))T("spit",a_spit())T("glass",a_glass())T("slide",a_slide(270))T("drop",a_drop())T("burp",a_burp())T("goal",a_goal())T("oops",a_oops())T("pin",a_pin())T("strike",a_strike())T("gutter",a_gutter())T("letter",a_letter(4))T("crowd",a_cheer())
printf("%d sounds, %d not clean. notes too loud %d, too low %d, clashing %d\n",tot,bad,oh,ol,oo);return bad!=0&&STRICT;}
