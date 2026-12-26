// the real saving code from main.c, with a pretend memory chip
#include <stdio.h>
#include <string.h>
#include "../main/game.h"
#include "../main/levels.h"
keep_t KEEP; static unsigned char mem[256]; static size_t len; static int have;
typedef int nvs_handle_t; typedef int esp_err_t;
#define ESP_OK 0
#define NVS_READONLY 0
#define NVS_READWRITE 1
static int nvs_flash_init(void){return 0;} static int nvs_open(const char*n,int m,int*h){*h=1;return m||have?0:-1;} static void nvs_close(int h){} static int nvs_commit(int h){return 0;}
static int nvs_get_blob(int h,const char*k,void*p,size_t*n){if(!have)return -1;if(*n<len)return -2;memcpy(p,mem,len);*n=len;return 0;} static int nvs_set_blob(int h,const char*k,const void*p,size_t n){memcpy(mem,p,n);len=n;have=1;return 0;}
#include "save_cut.h"
#define FRESH() (memset(&KEEP,0,sizeof KEEP),KEEP.ver=3,KEEP.up=2,KEEP.view=45)
int main(void){int bad=0;
#define T(name,c) do{int ok=(c);printf("%s %s\n",ok?"ok ":"BAD",name);bad+=!ok;}while(0)
FRESH();load_();T("nothing saved yet",KEEP.view==45&&KEEP.reach==0);
keep1_t o={0};o.ver=1;o.reach=9;o.sound=1;o.up=2;for(int i=0;i<10;i++){o.star[i]=1+i%7;o.best[i]=100+i;}o.view=52;memcpy(mem,&o,36);len=36;have=1;FRESH();load_();T("from 0.4 and 0.5: every star lands on its own level",KEEP.star[0]==1&&KEEP.star[5]==5&&KEEP.best[9]==0&&KEEP.star[19]==3&&KEEP.star[4]==0&&KEEP.reach==10&&KEEP.view==52);
len=34;FRESH();load_();T("from 0.1 to 0.3",KEEP.star[19]==3&&KEEP.view==45);
FRESH();KEEP.reach=7;KEEP.sound=S_OFF|3<<4;KEEP.dim=1;KEEP.park=5;KEEP.pins=8;KEEP.bestpark=70000;KEEP.star[12]=7;keep_t a=KEEP;save_();FRESH();load_();T("everything comes back as it was",!memcmp(&a,&KEEP,sizeof a));
mem[2]=2;FRESH();load_();T("sound off from 0.6 to 0.8 stays off",KEEP.sound&S_OFF);mem[2]=0xFF;FRESH();load_();keep_t z=a;z.ver=2;for(int i=0;i<20;i++)z.best[i]=500+i;memcpy(mem,&z,72);len=72;FRESH();load_();T("from 0.6 to 0.17: levels, stars and options stay, points don't turn into times",KEEP.ver==3&&KEEP.reach==7&&KEEP.star[12]==7&&KEEP.dim==1&&KEEP.pins==8&&KEEP.bestpark==70000&&KEEP.best[3]==0&&KEEP.most[3]==0);save_();FRESH();load_();T("and that saves again as the new kind",KEEP.reach==7&&KEEP.ver==3&&len==sizeof(keep_t));mem[2]=0xFF;FRESH();load_();T("a silly volume is put right",(KEEP.sound>>4)<=5);
len=sizeof(keep_t);for(int i=0;i<(int)len;i++)mem[i]=i*37;FRESH();load_();T("rubbish is ignored",KEEP.reach==0);mem[0]=2;mem[1]=200;FRESH();load_();T("half rubbish is ignored",KEEP.reach==0);len=50;FRESH();load_();T("the wrong length is ignored",KEEP.reach==0);return bad;}
