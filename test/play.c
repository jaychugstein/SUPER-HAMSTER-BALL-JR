// a robot hand plays every level, and saves what's on the screen. play LEVEL SPEED CLUMSY(0..) SEED [save]
#include "../main/game.h"
#include "../main/gfx.h"
#include "../main/levels.h"
#include "../main/render.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void g_peek(float *o); void g_jump(int); v3 g_slab(int); v3 g_blk(int); float g_ang(int); void snd(int a,int b,int c,int d,int e,int f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
typedef struct { float x, z, cap; int wait; } w_t;      // wait: 100+s get on slab s when it's close. 200+i don't go till block i is out of the way. 300+s off a mover
static const w_t W[20][40] = {
 { {14.5,9},{14.5,18},{12,23},{12,29},{15,33},{15,51},{15,67} },
 { {14,10.5,4},{15,14.5,3},{19.5,15,4},{20,28,5},{18.5,31.5,3},{12,32,4},{10,33.5,3},{10,45.5,4},{19,46.5,4},{20,60,5},{21,63.5,3},{24,64.5,3},{24,77,4},{18,78.5,4},{17,93} },
 { {14,8},{13.5,12},{13.5,24},{14.5,29},{14.5,33},{14,38},{13,43},{13,51},{16,55.5},{15.8,61},{15,64},{15,84},{14,98} },
 { {15,7},{15,10,3},{8,10.5,3},{7.3,14,3},{7.3,20,3},{8,24.6,2.5},{15,25,2.5},{15,34},{15,40,4},{15,53,4},{15,78} },
 { {14,9,6},{16.5,16,6},{16.5,22,6},{11.6,28,6},{11.6,33,6},{14,42,5},{14,50,6},{16.5,56,6},{16.5,60,6},{11.6,65,6},{11.6,70,6},{14,78,6},{14,91,5},{14,105} },
 { {15,10.3,4},{0,0,6,200},{15,17.6,3},{0,0,6,201},{15,31.3,4},{0,0,6,202},{0,0,6,203},{15,47,4},{15,60,6},{15,67,4},{0,0,6,204},{0,0,6,205},{0,0,6,206},{15,94},{15,106} },
 { {14.5,6.6,3},{0,0,3,101},{14.5,0,3,301},{14.5,22,3},{16,23.8,2},{0,0,3,103},{20.5,0,3,303},{20.5,33,3},{0,0,4,105},{20.5,0,4,305},{20.5,45.5,3},{0,0,3,107},{20.5,0,3,307},{18,62.5,3},{17.5,64.8,2},{0,0,3,109},{13.5,0,3,309},{14,74.5,3},{0,0,4,111},{14,0,4,311},{14,86,3},{14,114} },
 { {15,60,40},{14.3,74,40},{15.7,84,40},{15.9,101,40},{15,110,40},{15,151,10} },
 { {14,6.8,4},{0,0,0,400},{14,27,4},{14,0,5,501},{14,49,4},{14,58.6,4},{0,0,0,403},{14,83,4},{14,92.6,4},{0,0,0,404},{14,122} },
 { {14.8,6,4},{15,16.5,4},{15,20,3},{16.8,21,2},{17,31.5,4},{16,34,3},{11.3,34.3,3},{11,36,2.5},{11,45.5,3.5},{12,49.5,3},{12,64.5,3.5},{14,66.5,3},{17.8,67.3,2},{18,81.5,4},{16.5,83.8,3},{16,85,2.5},{16,95,3.5},{20.5,95.5,2.5},{21,96.5,2},{21,107.5,3.5},{17.5,110,3},{17,111.3,2.5},{17,126.5,3.5},{19,140} },
 { {14,36,40},{14,50,5},{14,70,6},{14,76.6,4},{14,92,40},{14,131,8} },
 { {14,6,4},{14,9,5.4},{14,20,5.4},{14,21.5,3},{14,24,5},{14,34,5.4},{14,36,3},{14,39,5},{14,50,5.4},{14,52,4},{14,55,5.4},{14,79,6},{14,97,5},{14,121,6} },
 { {13.5,8,4},{14.8,12.5,4},{15.4,17.5,3.5},{12.6,18.6,2.5},{12.6,22.8,3},{15,24,3},{15,29,4},{14,32,4},{14,37,4},{12,39,3},{12,45,3},{13.5,45.8,2.5},{13.5,51.6,3},{17,52,3},{17,58.2,3},{13.4,58.4,3},{13.4,64,3},{14,67,3},{14,74.5,3},{13,76,3},{13,82,3},{15,82.8,3},{15,88,3},{16,89,3},{16,94.5,3},{14,97,3},{14,111} },
 { {15,11,4},{0,0,6,200},{0,0,6,201},{0,0,6,202},{15,29,4},{15,40,4},{0,0,6,203},{0,0,6,204},{0,0,6,205},{15,60,4},{15,76,4},{15,81,3},{0,0,6,206},{0,0,6,207},{15,114} },
 { {14,19,6},{14.5,20.5,3},{20,20.7,3},{20,31.3,4},{0,0,4,105},{20,0,4,305},{20,40.3,3},{10,40.5,4},{10,54,5.5},{10,63,5.5},{12.5,64.5,3},{13,70,3},{13,104,7},{13,129} },
 { {15,16,5},{12,21,4},{15,26.5,4},{15,34,5},{13,39,4},{13,45,4},{15,51,4},{15,56,4},{13,62,4},{13,67,4},{13,73,4},{15,79,4},{13,83,4},{13,90,4},{15,96,4},{15,113} },
 { {13.5,9.5,4},{13.7,11.5,2.5},{20.3,11.5,4},{20.5,12.5,2.5},{20.5,23.3,4},{19.8,24.5,2.5},{9.8,24.5,4},{9.5,25.8,2.5},{9.5,36.3,4},{10.3,37.5,2.5},{20.2,37.5,4},{20.5,39,2.5},{20.5,49.3,4},{19.5,50.5,2.5},{11.8,50.5,4},{11.5,52,2.5},{11.5,64.3,4},{12.3,65.5,2.5},{18.2,65.5,4},{18.5,67,2.5},{18.5,79.2,4},{17.5,80.5,2.5},{7.8,80.5,4},{7.5,82,2.5},{7.5,94.3,4},{8.5,95.5,2.5},{14.2,95.5,4},{14.5,97,2.5},{14.5,106,4},{14.5,120} },
 { {14.5,6.6,3},{0,0,3,101},{14.5,0,3,301},{14.5,22,3},{16,22.8,2},{0,0,3,103},{20.5,0,3,303},{20.5,32,3},{0,0,3,105},{20.5,0,3,305},{20.5,47,3},{19,48.8,2},{0,0,3,107},{14.5,0,3,307},{14.5,58.5,3},{0,0,4,109},{14.5,0,4,309},{14.5,70,3},{14.5,74.5,3},{0,0,3,111},{14.5,0,3,311},{14.5,102} },
 { {14.3,14,40},{15.7,25,40},{15.9,46,40},{15,60,40},{15,88,10},{15,126,40},{15,163,12} },
 { {15,18,6},{15,21.8,3},{15,26,3},{0,0,3,104},{15,0,3,304},{15,42,4},{0,0,0,401},{15,62,4},{15,88,40},{15,98.5,3},{15,112.5,3.5},{15,115,3},{0,0,4,113},{15,0,4,313},{15,125,3},{0,0,6,204},{0,0,6,205},{15,148.5,4},{0,0,0,406},{15,173.5,4},{15,213,40},{15,219,6},{0,0,6,200},{15,238,9} } };
const level_t *g_lv(void);
static float wz(const w_t *a) { const level_t *L = g_lv(); const int k = a->wait; if (k >= 200 && k < 300) return L->b[k - 200].z; if (k >= 400) return L->b[k % 100].z + L->b[k % 100].hl; if (k) { const slab_t *s = &L->s[k % 100]; return (s->z0 + s->z1) * .5f; } return a->z; }
static bool any(const w_t *a) { return a->z || a->wait; }
int main(int c, char **v)
{
    int lv = atoi(v[1]); const float sp = atof(v[2]), clum = atof(v[3]); srand(atoi(v[4])); const int save = c > 5; g_begin(1000); const bool FULL = getenv("FULL") != NULL; if (!FULL) g_jump(lv); int rolls = 0, was_ = -1; float tot = 0; uint32_t t0 = 0; KEEP.sound = 0; uint32_t t = 1000; int w = 0, n = 0; float p[15], tx = 0, ty = 0, ox = 0, oy = 0; int f; float fell = 0, h[12][2] = {{0}}; const int fps_ = getenv("FPS") ? atoi(getenv("FPS")) : 30; const float sm = 1 - powf(.6f, 30.f / fps_); int lag = clum > 0 ? (int)(fps_ * (getenv("LAZY") ? .33f : .2f) + .5f) : 0; float px = 0, pz = 0; int stuck = 0;
    for (f = 0; f < 30 * (FULL ? 6000 : 400); f++) {
        { static int F_ = 0, J_ = 0; if (!F_) { F_ = getenv("FPS") ? atoi(getenv("FPS")) : 30; J_ = getenv("JIT") != NULL; } t += 1000 / F_ + (J_ ? rand() % 30 + (rand() % 60 == 0 ? 150 : 0) : 0); } g_peek(p); if (p[8] != fell) { if (getenv("F")) printf("fell %.1f %.1f w%d  ", p[0], p[2], w); fell = p[8]; w = -1; } if (w < 0 && p[6] == 4) { w = 0; while (any(&W[lv][w + 1]) && wz(&W[lv][w]) < p[2] - .4f) w++; }
        if (FULL && p[6] != was_) { const int st = (int)p[6]; if (st == 2) { printf("  %s%d: reach %d\n", p[12] == 21 ? "bowling " : p[12] == 20 ? "PARK " : "level ", (int)p[12] + 1, KEEP.reach); w = 0; fell = 0; lv = (int)p[12]; } if (st == 8) { tot += p[8]; printf("  level %d done, falls %.0f, time %.0f, best %d, medals %d\n", lv + 1, p[8], p[7], KEEP.best[lv] * 10, KEEP.star[lv]); } if (st == 10) { rolls++; printf("  bowled, pins best %d\n", KEEP.pins); } if (st == 9) printf("  THE END at %.1f minutes, %.0f falls, %d bowling rolls, reach %d\n", (t - 1000) / 60000.f, tot, rolls, KEEP.reach); was_ = st; t0 = t; if (p[12] == 20 && st == 4) { printf("  in the stunt park\n"); return 0; } }
        if (FULL && p[6] == 4 && p[12] == 21) { g_tilt(0, 14); g_level(); g_still = 1.5f; g_fps = 30; g_frame(t, 0, 0); continue; }
        if (p[6] == 4 && w >= 0) {
            const w_t *a = &W[lv][w]; float X = a->x, Z = a->z, cap = (a->cap ? a->cap : 6) * (getenv("LEARN") ? fmaxf(.75f, sp * powf(.94f, fell)) : sp), vx0 = 0, vz0 = 0; bool next = false; const int k = a->wait;
            const level_t *L = g_lv();
            if (k >= 100 && k < 200) { const slab_t *s = &L->s[k - 100]; const v3 q = g_slab(k - 100); const int m = s->f & 3; const float dock = s->z0 - (m == MZ ? s->amp : 0), cx = (s->x0 + s->x1) * .5f, hw = (s->x1 - s->x0) * .5f, wx = m == MX ? p[0] : cx; const bool in = m == MZ ? q.z - (s->z1 - s->z0) * .5f < dock + .5f : m == MX ? fabsf(q.x - p[0]) < hw - .8f : q.y < -s->amp + .3f; X = q.x; Z = q.z; if (p[2] < dock && !in) { X = wx; Z = dock - 1.1f; } else if (p[2] < dock) X = wx; next = p[2] > dock + 1.2f && hypotf(X - p[0], Z - p[2]) < 1.3f; }
            else if (k >= 300 && k < 400) { const slab_t *s = &L->s[k - 300]; const v3 q = g_slab(k - 300); const int m = s->f & 3; const float far = s->z1 + (m == MZ ? s->amp : 0), hz = (s->z1 - s->z0) * .5f; const bool in = m == MZ ? q.z + hz > far - .4f : m == MX ? fabsf(q.x - a->x) < 1.4f : q.y > s->amp - .25f; if (p[2] < far) { X = q.x; Z = in ? far + 3 : m == MY ? s->z1 - .9f : q.z; if (in) X = a->x; } else { X = a->x; Z = far + 2; } next = p[2] > far + .9f; }
            else if (k >= 200 && k < 300) { const v3 b = g_blk(k - 200); const float bx = L->b[k - 200].x, ahead = b.z - p[2]; static float lx; const float bv = (b.x - lx) * fps_; lx = b.x; const float o = L->b[k - 200].amp + .6f; X = b.x > bx ? bx - o : bx + o; if (getenv("WAIT")) { const int side = p[0] > bx ? 1 : -1; X = bx + side * o; const float off = (b.x - bx) * side; if (ahead > 1.2f && !(off < 0 && bv * side < 0) && !(ahead < 1.9f && off < .3f)) Z = b.z - 2.3f; else Z = b.z + 3; next = p[2] > b.z + 1.2f; } else if (ahead > 1.2f && (fabsf(b.x - bx) < .5f || bv * (b.x - bx) < 0) && fabsf(X - p[0]) > 1.1f) Z = b.z - 2.3f; else Z = b.z + 3; next = p[2] > b.z + 1.2f; }
            else if (k >= 400) { const int i = k % 100; const v3 b = g_blk(i); const float hl = L->b[i].hl, r = hl + .3f, rx = p[0] - b.x, rz = p[2] - b.z;
                if (k >= 500) { const float a1 = fmodf(fabsf(g_ang(i)), PI); X = a->x; Z = b.z + 7.5f; if (p[2] < b.z - 4 && !(a1 > .5f && a1 < 1.3f)) Z = b.z - 6; next = p[2] > b.z + 6; }
                else { const float goz = b.z + hl + 1; if (rz < -r + .8f) { float d = fmodf(atan2f(rz, rx) - g_ang(i) + 200 * PI, PI); X = b.x; Z = b.z - r - .4f; if ((d > .5f && d < 1.f && fabsf(rx) < 1) || rz > -r + .1f) Z = b.z - r + 2.4f; } else { const float an = g_ang(i), me = atan2f(rz, rx), d = fmodf(me - an + 200 * PI, PI), go = me + (d < 1.1f ? .9f : d < 1.8f ? .5f : .2f), rr = hl * .72f; X = b.x + cosf(go) * rr; Z = b.z + sinf(go) * rr; cap = 9; if (rz > hl * .52f || (rz > 2 && fabsf(rx) < 3)) { X = b.x; Z = goz + 1; cap = 6; } } next = p[2] > goz - 1.6f; } }
            else next = hypotf(X - p[0], Z - p[2]) < 1.1f || (a->cap >= 30 && p[2] > Z);
            if (next && any(&W[lv][w + 1])) { w++; f--; continue; }
            const float dx = X - p[0], dz = Z - p[2], l = hypotf(dx, dz) + .001f, s = fminf(cap, l * 1.7f + (any(&W[lv][w + 1]) ? 1.f : 3)); const float vx = dx / l * s + vx0 - p[3], vz = dz / l * s + vz0 - p[4], r = vx * cosf(p[5]) - vz * sinf(p[5]), g = vx * sinf(p[5]) + vz * cosf(p[5]); static float GN = 0; if (!GN) GN = getenv("LAZY") ? 3.5f : 9; float qx = fmaxf(-22, fminf(22, r * GN)), qy = fmaxf(-22, fminf(getenv("TMAX") ? atof(getenv("TMAX")) : 22, g * 9)); memmove(h[1], h[0], sizeof(float) * 22); h[0][0] = qx; h[0][1] = qy; qx = h[lag][0]; qy = h[lag][1]; ox += (((rand() % 200) / 100.f - 1) * clum * 3 - ox) * .12f; oy += (((rand() % 200) / 100.f - 1) * clum * 3 - oy) * .12f; tx += (qx + ox - tx) * sm; ty += (qy + oy - ty) * sm;
        } else tx = ty = 0;
        g_tilt(tx, ty); g_level(); g_still = 1.5f; g_fps = 30; { static int H_ = -1; if (H_ < 0) H_ = getenv("HOLD") ? atoi(getenv("HOLD")) : 0; static int mood, left; if (FULL && p[6] == 4) { if (left-- < 0) { const int q = rand() % 14; mood = q == 0 ? K_A : q < 3 ? K_B : q == 3 ? K_L : q == 4 ? K_R : q == 5 ? K_U : q == 6 ? K_D : 0; left = mood == K_A ? 5 + rand() % 8 : 8 + rand() % 25; } } const bool tap = FULL ? p[6] != 4 && t - t0 > (p[6] == 7 ? 5000 : 1500) && f % 20 == 0 : f == 60; g_frame(t, tap ? K_A : 0, p[6] == 4 ? FULL ? mood : H_ : 0); } if (p[6] == 4) { if (hypotf(p[0] - px, p[2] - pz) < .5f) stuck++; else { stuck = 0; px = p[0]; pz = p[2]; } }
        if (save && f % 3 == 0) { char q[50]; sprintf(q, "out/p%04d.pgm", n++); FILE *O = fopen(q, "wb"); fprintf(O, "P5 128 64 255\n"); for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) fputc(fb[(y >> 3) * 128 + x] >> (y & 7) & 1 ? 255 : 0, O); fclose(O); }
        if (p[6] == 8 && !save && !FULL) break; if (p[6] == 8 && t % 7 == 0 && n > 300) break; if (getenv("V") && f % 30 == 0) printf("%.0fs at %.1f %.1f %.1f v %.1f %.1f w%d falls %.0f\n", f / 30.f, p[0], p[1], p[2], p[3], p[4], w, p[8]);
    }
    printf("level %d: %s in %.1fs, falls %.0f, seeds %.0f/%.0f, flower %.0f (way %d at %.1f %.1f)\n", lv + 1, p[6] == 8 ? "DONE" : "STUCK", p[7], p[8], p[9], p[10], p[11], w, p[0], p[2]); return p[6] != 8;
}
