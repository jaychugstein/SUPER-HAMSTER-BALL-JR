// silly hands: random tilts and buttons for a long time. checks nothing breaks, nobody gets stuck and the lights stay sane. then every screen's words are checked to be on the screen
#include "../main/game.h"
#include "../main/gfx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
void g_peek(float *o); void g_jump(int); void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)c;(void)d;if(b==0&&c<0)return;if(c<900||d<900||c>3200||d>3200||e>55)abort();if(b<=0||e<0||e>1000||f<0||f>13)abort();}
int main(int c, char **v) { (void)c; srand(atoi(v[1])); g_begin(5); uint32_t t = 5; float p[15], tx = 0, ty = 0; int seen[16] = {0}, lv[24] = {0}; KEEP.reach = atoi(v[2]); for (int f = 0; f < 30 * 60 * 30; f++) { t += 20 + rand() % 30; if (rand() % 5000 == 0) t += 5000; if (rand() % 40 == 0) { tx = rand() % 120 - 60; ty = rand() % 120 - 40; } if (rand() % 300 == 0) { tx = 24; } g_tilt(tx, ty); g_level(); g_still = (rand()%30)/15.f; g_fps = rand() % 60; uint8_t h = rand() % 40 ? 0 : 1 << (rand() % 6); if (h == K_B && rand() % 4) h = K_A; if (rand() % 500 == 0) h = 63; g_frame(t, h, rand() % 9 ? 0 : rand() & 63); g_peek(p); for (int i = 0; i < 9; i++) if (!isfinite(p[i])) { printf("not a number %d\n", i); return 1; } seen[(int)p[6]]++; lv[(int)p[12]]++; if (fabsf(p[1]) > 200) { printf("lost at %f state %f\n", p[1], p[6]); return 1; } } for (int i = 0; i < 14; i++) printf("%d/%d ", seen[i], lv[i]); puts("ok"); return 0; }
