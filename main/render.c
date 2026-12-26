// Solid 3D on a 128 x 64 screen, for a chip with no maths unit: every dot has a depth, and all the work per dot is in whole numbers. By Jay Chugstein. MIT License.
#include "render.h"
#include "gfx.h"
#include "levels.h"
#include <math.h>
#include <string.h>
uint32_t r_tick; static const pic_t *s_pic; static bool s_flip;
v3 r_cam, r_rt, r_up, r_fw; int r_look; uint16_t r_dep[8192]; uint8_t r_kind[8192];
#ifndef FADE_
#define FADE_ 36000      // the pattern on the ground melts away between about 18 and 29 squares off, dot by dot, so it never pops up in front of you
#endif
static const uint8_t BAY[4][4] = { {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5} };      // out of 16
static v3 crs(v3 a, v3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
v3 r_turn(v3 p) { return V(dot3(p, r_rt), dot3(p, r_up), dot3(p, r_fw)); }
v3 r_view(v3 p) { return r_turn(V(p.x - r_cam.x, p.y - r_cam.y, p.z - r_cam.z)); }
static inline void set_(int o, int on) { uint8_t *p = &fb[(o >> 10) * 128 + (o & 127)], m = 1 << ((o >> 7) & 7); if (on) *p |= m; else *p &= ~m; }
void r_begin(int look) { r_look = look; memset(fb, look == DAY ? 255 : 0, 1024); memset(r_dep, 0, sizeof r_dep); memset(r_kind, 0, sizeof r_kind); }
void r_quad(v3 qa, v3 qb, v3 qc, v3 qd, int kind, int flat, const tiles_t *t)
{
    const v3 w[4] = { qa, qb, qc, qd }; v3 a[4], c[6]; int n = 0; const float N = .3f; float near = 1e9f;
    for (int i = 0; i < 4; i++) { a[i] = r_view(w[i]); if (a[i].z < near) near = a[i].z; } if (near > FAR_ || (kind == K_PIC && near < .9f)) return;
    for (int i = 0; i < 4; i++) { const v3 p = a[i], q = a[(i + 1) & 3]; if (p.z >= N) c[n++] = p; if ((p.z >= N) != (q.z >= N)) { const float k = (N - p.z) / (q.z - p.z); c[n++] = V(p.x + (q.x - p.x) * k, p.y + (q.y - p.y) * k, N); } } if (n < 3) return;
    float sx[6], sy[6], lo = 1e9f, hi = -1e9f, le = 1e9f, ri = -1e9f; for (int i = 0; i < n; i++) { const float k = F / c[i].z; sx[i] = 64 + c[i].x * k; sy[i] = 32 - c[i].y * k; if (sy[i] < lo) lo = sy[i]; if (sy[i] > hi) hi = sy[i]; if (sx[i] < le) le = sx[i]; if (sx[i] > ri) ri = sx[i]; } if (hi < 0 || lo > VH || ri < 0 || le > VW) return;
    v3 u = V(a[1].x - a[0].x, a[1].y - a[0].y, a[1].z - a[0].z), v = V(a[3].x - a[0].x, a[3].y - a[0].y, a[3].z - a[0].z); int U = 1, W = 1; if (t) { U = t->w; W = t->d; }      // the pattern is counted in squares, or in quarters of a unit round a box
    const float ul = 1.f / U, vl = 1.f / W; u = V(u.x * ul, u.y * ul, u.z * ul); v = V(v.x * vl, v.y * vl, v.z * vl); const v3 A = crs(a[0], v), B = crs(u, a[0]), C = crs(v, u); const float pc = dot3(a[0], C); if (fabsf(pc) < 1e-5f) return; const float K = 1048576.f / (pc * F);      // everything below is over the distance, times a million or so
    const float dz = C.x * K; const int32_t iz_ = (int32_t)dz, uz_ = (int32_t)(A.x * K), vz_ = (int32_t)(B.x * K); int y0 = lo < 0 ? 0 : (int)ceilf(lo - .5f), y1 = hi > VH ? VH : (int)ceilf(hi - .5f); const int um = U - 1, vm = W - 1; const bool day = r_look == DAY;
    // each side of the shape, as whole numbers in 65536ths: which rows it's on, where it starts, and how far it moves a row
    int ea[6], eb[6]; int64_t ex[6], es[6]; for (int i = 0; i < n; i++) { const int j = i + 1 == n ? 0 : i + 1, up = sy[i] <= sy[j], a_ = up ? i : j, b_ = up ? j : i; ea[i] = (int)ceilf(fmaxf(sy[a_], -1) - .5f); eb[i] = (int)ceilf(fminf(sy[b_], VH + 1) - .5f); if (ea[i] < y0) ea[i] = y0; if (eb[i] > y1) eb[i] = y1; if (ea[i] >= eb[i]) continue; const float s = (sx[b_] - sx[a_]) / (sy[b_] - sy[a_]); es[i] = (int64_t)(s * 65536); ex[i] = (int64_t)((sx[a_] + (ea[i] + .5f - sy[a_]) * s) * 65536); }
    int64_t bi = 0, bu = 0, bv = 0, ix = 0, ux = 0, vx = 0, iy = 0, uy = 0, vy = 0; int xb = 0, yb = 0; bool have = false;
    for (int y = y0; y < y1; y++) {
        int64_t l = INT64_MAX, r = INT64_MIN; for (int i = 0; i < n; i++) if (y >= ea[i] && y < eb[i]) { const int64_t x = ex[i]; ex[i] += es[i]; if (x < l) l = x; if (x > r) r = x; } if (l > r) continue; int x0 = l < 0 ? 0 : (int)((l + 32767) >> 16), x1 = r > (int64_t)VW << 16 ? VW : (int)((r + 32767) >> 16); if (x0 >= x1) continue;
        if (!have) { have = true; xb = x0; yb = y; const float X = x0 + .5f - 64, Y = 31.5f - y, k = K * 256; bi = (int64_t)((X * C.x + Y * C.y + F * C.z) * k); bu = (int64_t)((X * A.x + Y * A.y + F * A.z) * k); bv = (int64_t)((X * B.x + Y * B.y + F * B.z) * k); ix = (int64_t)(C.x * k); ux = (int64_t)(A.x * k); vx = (int64_t)(B.x * k); iy = (int64_t)(-C.y * k); uy = (int64_t)(-A.y * k); vy = (int64_t)(-B.y * k); }
        const int dx = x0 - xb, dy = y - yb; int32_t iz = (int32_t)((bi + ix * dx + iy * dy) >> 8), uz = (int32_t)((bu + ux * dx + uy * dy) >> 8), vz = (int32_t)((bv + vx * dx + vy * dy) >> 8); const uint8_t *const by = BAY[y & 3];
        for (int o = y * VW + x0; x0 < x1; x0++, o++, iz += iz_, uz += uz_, vz += vz_) {
            if (iz < 64) continue; const uint32_t d = iz >> 6; if (d <= r_dep[o]) continue; int on = flat;
            if ((kind == K_SIDE || kind == K_FRONT) && !t) on = 0;
            else if (kind != K_FLAT) {
                const int32_t q = iz >> 4, a_ = (int32_t)((uint32_t)uz << 4) / q, b_ = (int32_t)((uint32_t)vz << 4) / q; int gx = a_ >> 8, gz = b_ >> 8; const int fx = a_ & 255, fz = b_ & 255; if (gx < 0) gx = 0; if (gz < 0) gz = 0; if (gx > um) gx = um; if (gz > vm) gz = vm;
                if (kind == K_SIDE || kind == K_FRONT) {      // a slab of earth: layers in it, and a rocky bottom
                    static const uint8_t ROCK[16] = { 0, 26, 58, 30, 8, 44, 70, 38, 12, 0, 34, 62, 48, 16, 40, 20 }; const int v = b_ < 0 ? 0 : b_, bot = 255 - ROCK[((a_ >> 6) + flat * 5) & 15]; if (v > bot) continue; const int e = 14 + (5 << 20) / iz;
                    if (day) on = v > 88 && v < 88 + (e > 40 ? 40 : e) && iz > 52000; else on = v > bot - e - 34 || (kind == K_FRONT && v > 84 && v < 84 + (e > 44 ? 44 : e) && iz > 52000); }      // in shadow, with a bright rocky lip
                else if (kind == K_PIC) { const uint64_t at = 1ull << (s_flip ? um - gx : gx); if (!(s_pic->in[gz] & at)) continue; on = (s_pic->on[gz] & at) != 0; }
                else if (kind == K_TOP || kind >= K_FAST) {
                    const int e = 32 + (4 << 20) / iz; const uint8_t ed = t->edge ? t->edge[gz * t->stride + gx] : (gx == 0) | (gx == um) << 1 | (gz == 0) << 2 | (gz == vm) << 3; if (ed & GONE) continue; const bool rim = ed && (((ed & 1) && fx < e) || ((ed & 2) && fx > 255 - e) || ((ed & 4) && fz < e) || ((ed & 8) && fz > 255 - e));
                    if (kind == K_FAST) { const int m = a_ - (U << 7); on = rim ? !day : ((b_ + (m < 0 ? -m : m) - (int)(r_tick >> 1)) >> 7) & 1; }      // arrows, running the way you'll go
                    else if (kind == K_JUMP) { int m = a_ - (U << 7), n_ = b_ - (W << 7); m = m < 0 ? -m : m; n_ = n_ < 0 ? -n_ : n_; on = rim ? !day : (((m > n_ ? m : n_) - (int)(r_tick >> 2)) >> 6) & 1; }      // rings, spreading out
                    else if (rim) on = !day;
                    else if (t->steep) on = iz < FADE_ + by[x0 & 3] * 1500 || fz > 20 + (3 << 20) / iz;      // slopes and curved walls: clean lines across, like cardboard
                    else { const int big = t->calm; on = iz < FADE_ + by[x0 & 3] * 1500 || (((gx >> big) + (gz >> big) + flat) & 1) || (day ? 12 : 8) > by[x0 & 3]; }      // squares up close, plain further off
                } else { const int e = 60 + (6 << 20) / iz; const bool rim = (gx == 0 && fx < e) || (gx == um && fx > 255 - e) || (gz == 0 && fz < e) || (gz == vm && fz > 255 - e); on = kind == K_BTOP || kind == K_ZSIDE ? !(day && rim) : rim && !day; }
            }
            r_dep[o] = d > 65535 ? 65535 : d; r_kind[o] = kind; set_(o, on);
        }
    }
}
#define HARD(k) ((k) >= K_FLAT && (k) < K_FAST)
void r_pic(v3 a, v3 b, v3 c, v3 d, const pic_t *p, bool flip) { const tiles_t t = { p->w, p->h, NULL, 0 }; s_pic = p; s_flip = flip; r_quad(a, b, c, d, K_PIC, 0, &t); }
void r_finish(void)
{
    const int look = r_look; for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) {
        const int o = y * VW + x, k = r_kind[o]; if (HARD(k)) continue; const int up = y ? r_kind[o - VW] : k, dn = y < VH - 1 ? r_kind[o + VW] : k, le = x ? r_kind[o - 1] : k, ri = x < VW - 1 ? r_kind[o + 1] : k;
        if (HARD(up) || HARD(dn) || HARD(le) || HARD(ri)) { set_(o, 0); continue; } if (k == K_SKY) continue;      // a dark line right round anything solid
        if (k == K_TOP || k >= K_FAST) { if (look == DAY && (!up || !dn || !le || !ri) && y && x) set_(o, 0); continue; }
        if (look == SPACE) { if (up == K_TOP || up >= K_FAST || le == K_TOP || le >= K_FAST || ri == K_TOP || ri >= K_FAST) set_(o, 0); } else if (!dn || !le || !ri || up == K_TOP || up >= K_FAST || !up) { if (x && x < VW - 1 && y < VH - 1) set_(o, 0); }
    }
}
