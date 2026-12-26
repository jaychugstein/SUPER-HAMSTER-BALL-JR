// The talking font. By Jay Chugstein.
#include "gfx.h"
#include "font_t.h"
int Twn(const char *s,int n){int w=0;for(;*s&&n--;s++){int c=(unsigned char)*s-32;if(c>=0&&c<95)w+=FT_W[c];}return w?w-1:0;}
int Tw(const char *s){return Twn(s,9999);}
int T(const char *s,int x,int y,int c){for(;*s;s++){int k=(unsigned char)*s-32;if(k<0||k>=95)continue;for(int i=0;i<FT_W[k]-1;i++)for(int b=0;b<8;b++)if(FT_COLS[FT_OFF[k]+i]>>b&1)dot(x+i,y+b,c);x+=FT_W[k];}return x;}
int Tm(const char *s,int cx,int y,int c){return T(s,cx-Tw(s)/2,y,c);}
