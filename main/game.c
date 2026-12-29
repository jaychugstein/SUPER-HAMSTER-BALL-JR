// Super Hamster Ball Jr: the rolling, the camera and the screens. By Jay Chugstein. MIT License.
#include "game.h"
#include "art.h"
#include "audio.h"
#include "pics.h"
#include "gfx.h"
#include "levels.h"
#include "render.h"
#include <math.h>
#include "cheeks.h"
#include <stdio.h>
#include <string.h>
#ifndef VERSION
#define VERSION "TEST"
#endif
#ifdef TEST_OPEN
#define VER_(x, y) S("V" VERSION, x, y, 1)      // only test builds say which one they are
#else
#define VER_(x, y) (void)0
#endif
keep_t KEEP = { .ver = 3, .up = 2, .view = 45 }; uint8_t LED[9][3]; bool g_leave, g_save, g_nochip; int g_fps; float g_still;
#define R .72f                 // the ball
#define GRAV 26.f
#define ROLLS .62f             // a rolling ball only gets this much of a slope's pull: the rest goes into spinning it
#ifndef PUSH
#define PUSH .44f              // how hard a degree of tilt pulls
#define DRAG .22f              // what slows him down: a bit at any speed
#define WIND .009f             // and the air, more and more the faster he goes
#define BOOST 20.f             // A
#define BOOSTTOP 26.f
#endif
#define THICK .8f
#define GX 48
#define GZ 240
#define Q(h) ((h) * .25f)
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
enum { TITLE, PICK, LOOK, STEADY, PLAY, PAUSE, FELL, GOAL, TALLY, END, BOWLED, MENU, OPTS, HOWTO }; static int s_st = TITLE, s_lv, s_row; static uint32_t s_ms, s_in, s_note; static const char *s_say;
static void burst_(v3 p, int n, float sp); static void add_(int p); static void pop_(int r, int g, int b); static void done_(int k); static int s_crushed;
static void go_(int st) { s_st = st; s_in = s_ms; }
static void say_(const char *t) { s_say = t; s_note = s_ms; }

// ---------------------------------------------------------------- the level
static const level_t *L; static bool s_movers; static uint8_t s_map[GZ][GX], s_edge[GZ][GX], s_vis[48]; static float s_clk; static v3 s_off[48], s_blk[16]; static float s_ang[16], s_hit[16];
typedef struct { v3 p; bool got; } seed_t; static seed_t s_seed[64]; static int s_seeds, s_got; static v3 s_flower; static bool s_flgot; static float s_goaly, s_calm; static v3 s_safe; static int s_safeat;
typedef struct { v3 p; float flat; } car_t; static car_t s_car[12]; static float s_wheel, s_wheely, s_wheelgo, s_wheelyaw;      // how long till each toy car pops back up. the hamster wheel: how far round, and how long he's been in it
static bool park_(void) { return s_lv == PARK; } static bool bowl_(void) { return s_lv == BOWL; }
// ten pins
static struct { float x, z, vx, vz, lean, dx, dz; bool down; } s_pin[10]; static int s_pins, s_after; static bool s_gut; static uint32_t s_first; static float s_idle, s_lean;      // s_lean: which way the lane slopes, and how much. it's drawn on the screen, so you can aim off
static float top_(int s, float x, float z) { const slab_t *a = &L->s[s]; const float t = a->f & XS ? (x - a->x0 - s_off[s].x) / (a->x1 - a->x0) : (z - a->z0 - s_off[s].z) / (a->z1 - a->z0); return Q(a->h0) + s_off[s].y + (a->h0 == a->h1 ? 0 : Q(a->h1 - a->h0) * clampf(t, 0, 1)); }
static void slope_(int s, float *x, float *z) { const slab_t *a = &L->s[s]; const float d = Q(a->h1 - a->h0); *x = a->f & XS ? d / (a->x1 - a->x0) : 0; *z = a->f & XS ? 0 : d / (a->z1 - a->z0); }
static bool on_(int s, float x, float z) { const slab_t *a = &L->s[s]; x -= s_off[s].x; z -= s_off[s].z; return x >= a->x0 && x < a->x1 && z >= a->z0 && z < a->z1; }
static int at_(float x, float z, float foot)      // what's under here: the highest thing that isn't above your foot
{
    int best = -1; float h = -99; const int i = (int)floorf(x), j = (int)floorf(z); if (i >= 0 && j >= 0 && i < GX && j < GZ && s_map[j][i]) { const int s = s_map[j][i] - 1; const float t = top_(s, x, z); if (t <= foot + (L->s[s].f & SOLID ? 1.f : .35f)) { best = s; h = t; } }
    if (s_movers) for (int s = 0; s < L->ns; s++) if (L->s[s].f & 3 && on_(s, x, z)) { const float t = top_(s, x, z); if (t <= foot + .35f && t > h) { best = s; h = t; } } return best;
}
static bool drop_(int x, int z, float by, float bx, float bz) { const int o = x < 0 || z < 0 || x >= GX || z >= GZ ? 0 : s_map[z][x]; return !o || fabsf(top_(o - 1, bx, bz) - by) > .05f; }
static void move_(void)
{
    if (s_movers)
    for (int s = 0; s < L->ns; s++) { const slab_t *a = &L->s[s]; const int m = a->f & 3; if (!m) continue; const float o = a->amp * clampf(1.8f * sinf(2 * PI * (s_clk / a->per + a->ph)), -1, 1);      // they wait a moment at each end
        s_off[s] = V(m == MX ? o : 0, m == MY ? o : 0, m == MZ ? o : 0); }
    for (int i = 0; i < L->nb; i++) { const blk_t *b = &L->b[i]; const int m = b->f & 3; const float o = m ? b->amp * sinf(2 * PI * (s_clk / b->per + b->ph)) : 0; { const float bx = b->x + (m == MX ? o : 0), bz = b->z + (m == MZ ? o : 0); if (b->h == AUTO) { if (!s_clk) { const int p = at_(bx, bz, 50); s_blk[i] = V(bx, (p < 0 ? 0 : top_(p, bx, bz)) - .1f, bz); } } else s_blk[i] = V(bx, Q(b->h), bz); } s_ang[i] = b->spin * PI / 180 * s_clk; }
}
static void load_(int n)
{
    s_lv = n; L = &LV[n]; s_clk = 0; s_movers = false; memset(s_off, 0, sizeof s_off); memset(s_map, 0, sizeof s_map); memset(s_edge, 0, sizeof s_edge); memset(s_hit, 0, sizeof s_hit); for (int s = 0; s < L->ns; s++) { const slab_t *a = &L->s[s]; s_vis[s] = 0; if (a->f & 3) { s_movers = true; s_vis[s] = 15; } else for (int z = a->z0; z < a->z1; z++) for (int x = a->x0; x < a->x1; x++) s_map[z][x] = s + 1; }
    for (int i = 0; i < L->no; i++) { const hole_t *o = &L->o[i]; for (int z = o->z; z < o->z + o->d; z++) for (int x = o->x; x < o->x + o->w; x++) { s_map[z][x] = 0; s_edge[z][x] = GONE; } }
    for (int z = 0; z < GZ; z++) for (int x = 0; x < GX; x++) { const int s = s_map[z][x] - 1; if (s < 0) continue; const slab_t *a = &L->s[s]; const int e = drop_(x - 1, z, top_(s, x, z + .5f), x, z + .5f) | drop_(x + 1, z, top_(s, x + 1, z + .5f), x + 1, z + .5f) << 1 | drop_(x, z - 1, top_(s, x + .5f, z), x + .5f, z) << 2 | drop_(x, z + 1, top_(s, x + .5f, z + 1), x + .5f, z + 1) << 3; s_edge[z][x] = e; if (x == a->x0) s_vis[s] |= e & 1; if (x == a->x1 - 1) s_vis[s] |= e & 2; if (z == a->z0) s_vis[s] |= e & 4; if (z == a->z1 - 1) s_vis[s] |= e & 8; }      // only the sides that anybody could ever see get drawn
    move_(); s_seeds = s_got = 0; for (int i = 0; i < L->nr; i++) { const row_t *r = &L->r[i]; float a = 0, b = 0; { const int p = at_(r->x0, r->z0, 50), q = at_(r->x1, r->z1, 50); if (p >= 0) a = b = top_(p, r->x0, r->z0); if (q >= 0) { b = top_(q, r->x1, r->z1); if (p < 0) a = b; } } for (int k = 0; k < r->n && s_seeds < 64; k++) { const float t = r->n > 1 ? (float)k / (r->n - 1) : 0, x = r->x0 + (r->x1 - r->x0) * t, z = r->z0 + (r->z1 - r->z0) * t; const int p = at_(x, z, 50); const float y = p >= 0 && !(L->s[p].f & 3) && !r->up ? top_(p, x, z) : a + (b - a) * t; s_seed[s_seeds++] = (seed_t){ V(x, y + .65f + r->up * 4 * t * (1 - t), z), false }; } }
    { const int p = at_(L->fx, L->fz, 50); s_flower = V(L->fx, (p >= 0 ? top_(p, L->fx, L->fz) : 0) + .85f, L->fz); s_flgot = false; } { const int p = at_(L->gx, L->gz, 50); s_goaly = p < 0 ? 0 : top_(p, L->gx, L->gz); } { const int p = at_(L->sx, L->sz, 50); s_safe = V(L->sx, top_(p, L->sx, L->sz) + R, L->sz); } s_safeat = -1;
    for (int i = 0; i < L->nc; i++) { const spot_t *c = &L->c[i]; const int p = at_(c->x, c->z, 50); s_car[i] = (car_t){ V(c->x, p < 0 ? 0 : top_(p, c->x, c->z), c->z), 0 }; } { int k = 0; for (int row = 0; row < 4; row++) for (int i = 0; i <= row; i++, k++) { memset(&s_pin[k], 0, sizeof s_pin[k]); s_pin[k].x = 14 + (i - row * .5f) * 1.25f; s_pin[k].z = 50 + row * 1.1f; } s_pins = 0; s_gut = false; s_first = 0; s_idle = 0; } s_wheel = s_wheelgo = 0; if (L->wx) { const int p = at_(L->wx, L->wz, 50); s_wheely = top_(p, L->wx, L->wz); }
}

// ---------------------------------------------------------------- the ball
static struct { v3 p, v; float m[9]; bool ground; } B = { .m = {1, 0, 0, 0, 1, 0, 0, 0, 1} }; static float s_yaw, s_yawv, s_auto = 1, s_hand, s_tx, s_ty, s_lx, s_ly, s_camy, s_worn; static float s_boing, s_high, s_air, s_flip, s_push; static int s_was = -1, s_streak, s_combo, s_falls, s_pts; static uint32_t s_seedat, s_comboat; static char s_trick[28];      // s_push: 1 boosting (A), -1 braking (B)
static void spin_(float ax, float az, float a)      // rolls it by a, round an axis lying flat
{
    const float c = cosf(a), s = sinf(a), t = 1 - c, q[9] = { t * ax * ax + c, -s * az, t * ax * az, s * az, c, -s * ax, t * ax * az, s * ax, t * az * az + c }; float n[9], *m = B.m; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) n[i * 3 + j] = q[i * 3] * m[j] + q[i * 3 + 1] * m[3 + j] + q[i * 3 + 2] * m[6 + j]; memcpy(m, n, sizeof n);
    for (int k = 0; k < 2; k++) { float *r = m + k * 3; if (k) { const float d = r[0] * m[0] + r[1] * m[1] + r[2] * m[2]; for (int i = 0; i < 3; i++) r[i] -= d * m[i]; } const float l = 1 / sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); for (int i = 0; i < 3; i++) r[i] *= l; } m[6] = m[1] * m[5] - m[2] * m[4]; m[7] = m[2] * m[3] - m[0] * m[5]; m[8] = m[0] * m[4] - m[1] * m[3];
}
static float s_hill;
#define KIND 6      // this many falls in one level and he gets careful near edges
static void put_(v3 p, float yaw) { s_air = s_flip = 0; s_was = -1; s_yawv = s_hand = 0; s_auto = 1; B.p = p; B.v = V(0, 0, 0); B.ground = true; s_yaw = yaw; s_camy = p.y - R; s_lx = s_ly = s_hill = 0; }
void g_tilt(float right, float fwd) { const float l = sqrtf(right * right + fwd * fwd), k = l < .8f ? 0 : (l - .8f) / l; s_tx = clampf(right * k, -26, 26); s_ty = clampf(fwd * k, -26, 26); }      // the first degree or so does nothing, so he can sit still
static void land_(float hard)      // back on the ground: was that worth anything?
{
    const float air = s_air; const int fl = (int)((s_flip + 1.4f) / (2 * PI)); s_air = s_flip = 0; a_thud(hard); if (hard > 4) { pop_(255, 255, 255); burst_(V(B.p.x, B.p.y - R + .1f, B.p.z), hard > 9 ? 8 : 5, 3); } if (air < .5f || s_high < 2.2f || s_st != PLAY) return;      // skimming over the top of a hill isn't a trick. you've got to see daylight under him
    static const char *const F_[] = { "", "FLIP", "DOUBLE FLIP", "TRIPLE FLIP", "MEGA FLIP" }; const int p = (int)(air * 10) * 50 + fl * 250; s_pts += p; const char *const w = fl ? F_[fl > 4 ? 4 : fl] : "BIG AIR"; if (park_()) snprintf(s_trick, sizeof s_trick, "%s +%d", w, p); else snprintf(s_trick, sizeof s_trick, "%s!", w); say_(s_trick); if (park_()) { if (air >= 1.f) done_(1); if (fl >= 2) done_(2); if (p >= 1000) a_cheer(); }
}
// everything solid he can touch: sides he bumps into, and corners he tips over instead of dropping past
static void touch_(int s, float x0, float x1, float z0, float z1, uint8_t face, bool low)
{
    const float qx = clampf(B.p.x, x0, x1), qz = clampf(B.p.z, z0, z1), dx = B.p.x - qx, dz = B.p.z - qz, d2 = dx * dx + dz * dz; if (d2 >= R * R || d2 < 1e-6f) return; const float t = top_(s, qx, qz), b = L->s[s].f & SOLID ? -.8f : t - THICK; if (B.p.y - R > t || B.p.y + R < b) return;
    if (!((dx < 0 && face & 1) || (dx > 0 && face & 2) || (dz < 0 && face & 4) || (dz > 0 && face & 8))) return; float dy = B.p.y > t ? B.p.y - t : B.p.y < b ? B.p.y - b : 0; if (dy > 0 && !low) return; if (dy == 0 && t - (B.p.y - R) < .3f) return;      // a lip too small to notice
    const float d = sqrtf(d2 + dy * dy); if (d >= R || d < 1e-4f) return; const float nx = dx / d, ny = dy / d, nz = dz / d, out = R - d, vn = B.v.x * nx + B.v.y * ny + B.v.z * nz; B.p.x += nx * out; B.p.y += ny * out; B.p.z += nz * out; if (vn < 0) { const float e = dy == 0 ? 1.5f : 1.12f; B.v.x -= nx * vn * e; B.v.y -= ny * vn * e; B.v.z -= nz * vn * e; if (vn < -3.5f) a_thud(-vn * .8f); }
}
static void touches_(bool low)
{
    const int i = (int)floorf(B.p.x), j = (int)floorf(B.p.z); for (int z = j - 1; z <= j + 1; z++) for (int x = i - 1; x <= i + 1; x++) { if (x < 0 || z < 0 || x >= GX || z >= GZ || !s_map[z][x] || !(s_edge[z][x] & 15)) continue; touch_(s_map[z][x] - 1, x, x + 1, z, z + 1, s_edge[z][x], low); }
    if (s_movers) for (int s = 0; s < L->ns; s++) { const slab_t *a = &L->s[s]; if (a->f & 3) touch_(s, a->x0 + s_off[s].x, a->x1 + s_off[s].x, a->z0 + s_off[s].z, a->z1 + s_off[s].z, 15, low); }
}
// coming down just short of a platform? he's helped onto it. it looks at where he's going to land, and if that's a near miss it leans him over
#define NEAR_ (s_sprung ? 1.25f : .5f)      // off a bouncy bit you get more help: you can't steer much up there
static bool s_sprung;
static void help_down_(void)
{
    if (B.v.y > -1.5f || s_air < (s_sprung ? .1f : .3f)) return; const float foot = B.p.y - R; const int I = (int)floorf(B.p.x), J_ = (int)floorf(B.p.z); float best = NEAR_ * NEAR_, gx = 0, gz = 0, gt = 0, gp = 0, gq = 0;
    for (int pass = 0; pass < 2; pass++) for (int k = 0, n = pass ? s_movers ? L->ns : 0 : 49; k < n; k++) {      // every square round here, then everything that moves
        float x0, x1, z0, z1; int s; if (pass) { const slab_t *a = &L->s[k]; if (!(a->f & 3)) continue; s = k; x0 = a->x0 + s_off[s].x; x1 = a->x1 + s_off[s].x; z0 = a->z0 + s_off[s].z; z1 = a->z1 + s_off[s].z; } else { const int x = I - 3 + k % 7, z = J_ - 3 + k / 7; if (x < 0 || z < 0 || x >= GX || z >= GZ || !s_map[z][x]) continue; s = s_map[z][x] - 1; x0 = x; x1 = x + 1; z0 = z; z1 = z + 1; }
        const float t = top_(s, clampf(B.p.x, x0, x1), clampf(B.p.z, z0, z1)), h = foot - t; if (h < .02f || h > 6) continue; const float T = (B.v.y + sqrtf(B.v.y * B.v.y + 2 * GRAV * h)) / GRAV; if (T > .4f) continue;
        const float px = B.p.x + B.v.x * T, pz = B.p.z + B.v.z * T, qx = clampf(px, x0 + .2f, x1 - .2f), qz = clampf(pz, z0 + .2f, z1 - .2f), dx = qx - px, dz = qz - pz, d = dx * dx + dz * dz; if (px >= x0 && px < x1 && pz >= z0 && pz < z1) return;      // he'll make it by himself
        if (d < best) { best = d; gx = dx; gz = dz; gt = T; gp = px; gq = pz; } }
    if (gt > 0 && at_(gp, gq, foot) < 0) { const float q = 1 / (gt > .05f ? gt : .05f); B.v.x += clampf(gx * q, -9, 9); B.v.z += clampf(gz * q, -9, 9); }
}
static void step_(float dt, bool tilt)
{
    if (s_wheelgo > 0) {      // in the hamster wheel: round and round, then out of the front like a rocket
        s_wheelgo += dt; const float k = clampf(dt * 12, 0, 1); B.p.x += (L->wx - B.p.x) * k; B.p.z += (L->wz - B.p.z) * k; B.p.y += (s_wheely + R + .25f - B.p.y) * k; s_wheel += dt * (4 + s_wheelgo * 16); s_worn += dt * (4 + s_wheelgo * 14); spin_(1, 0, dt * (4 + s_wheelgo * 14)); s_clk += dt; move_(); if (s_wheelgo > 1.35f) { s_wheelgo = -1.2f; B.v = V(sinf(s_wheelyaw) * 20, 0, cosf(s_wheelyaw) * 20); a_zoom(); pop_(255, 255, 255); } return;
    } if (s_wheelgo < 0) { s_wheelgo += dt; if (s_wheelgo > 0) s_wheelgo = 0; }
    v3 was[48]; if (s_movers) memcpy(was, s_off, sizeof was); v3 bw[16]; memcpy(bw, s_blk, sizeof bw); s_clk += dt; { const float foot = B.p.y - R; const int s = s_movers ? at_(B.p.x, B.p.z, foot) : -1; move_(); if (s >= 0 && B.ground && (L->s[s].f & 3)) { B.p.x += s_off[s].x - was[s].x; B.p.y += s_off[s].y - was[s].y; B.p.z += s_off[s].z - was[s].z; } }      // carried along
    const float sy = sinf(s_yaw), cy = cosf(s_yaw), ar = tilt ? s_tx * PUSH : 0, af = tilt ? s_ty * PUSH : 0; const int s = at_(B.p.x, B.p.z, B.p.y - R + (B.v.y < 0 ? -B.v.y * dt : 0)); float sx = 0, sz = 0; if (s >= 0) slope_(s, &sx, &sz); const float g = s < 0 ? -99 : top_(s, B.p.x, B.p.z) + R, vy = sx * B.v.x + sz * B.v.z;      // vy: how fast the ground itself rises under you
    if (s >= 0 && (B.p.y <= g + .01f || (B.ground && B.p.y < g + .12f && B.v.y < vy + 1.2f))) {
        const float in = B.v.y - vy; const uint8_t f = L->s[s].f; if (f & BOUNCE) { if (s_air > .3f) land_(0); B.v.y = park_() ? 16 : 14.4f; if (!park_()) { const float v = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z); if (v < 10 && v > .3f) { B.v.x *= 7.2f / v; B.v.z *= 7.2f / v; } }      // they always throw you far enough
        B.p.y = g + .05f; B.ground = false; s_sprung = true; a_boing(); pop_(0, 255, 255); if (park_()) s_combo++; return; }
        if (!B.ground && in < -1.5f) land_(-in); s_air = s_flip = 0; if (in < -4 && !B.ground) { B.v.y = vy - in * .36f; B.p.y = g + .02f; B.ground = false; }      // a plastic ball bounces a bit
        else { if (s != s_was && s_was >= 0 && B.ground) { const float h2 = B.v.x * B.v.x + B.v.z * B.v.z; if (h2 > .5f) { const float k = sqrtf((h2 + B.v.y * B.v.y) / (h2 + vy * vy)), k_ = clampf(k, .4f, 1.6f); B.v.x *= k_; B.v.z *= k_; } }      // going into a slope turns speed along into speed up. none comes from nowhere
            s_sprung = false; B.ground = true; B.v.y = sx * B.v.x + sz * B.v.z; B.p.y = g; }
        B.v.x += (ar * cy + af * sy) * dt - GRAV * ROLLS * sx / (1 + sx * sx) * dt; B.v.z += (-ar * sy + af * cy) * dt - GRAV * ROLLS * sz / (1 + sz * sz) * dt; if (s_push && tilt) {
            const float v = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z); if (s_push > 0) { const float k = BOOST * dt * clampf((BOOSTTOP - v) / 6, 0, 1); if (v > 1.2f) { B.v.x += B.v.x / v * k; B.v.z += B.v.z / v * k; } else { B.v.x += sy * k; B.v.z += cy * k; } }      // A: his little legs go mad. whichever way he's rolling, or straight ahead from a standstill
            else if (v > .01f) { const float d = clampf(1 - (2.2f + 5.f / v) * dt, 0, 1); B.v.x *= d; B.v.z *= d; } }      // B: he digs his heels in
        if (bowl_() && B.p.z > 10) B.v.x += s_lean * dt; if (f & FAST) { const float v = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z), k = v < 24 ? 44 * dt : 0; if (v > 1) { B.v.x += B.v.x / v * k; B.v.z += B.v.z / v * k; } else B.v.z += k; if (s != s_was) { a_zoom(); pop_(255, 120, 0); } }
        { const bool still = ar * ar + af * af < 1.2f, kind = s_falls >= KIND; const float v2 = B.v.x * B.v.x + B.v.z * B.v.z; if ((still || kind) && s_push <= 0 && !park_() && !bowl_() && v2 < (kind ? 9 : 4) && v2 > .01f && at_(B.p.x + B.v.x * .24f, B.p.z + B.v.z * .24f, B.p.y - R) < 0) {      // hands still and nearly stopped by an edge: he'll stay put. tip it and over he goes. fall a lot in one level, though, and he starts digging his little feet in
            const float e = 1 - 4 * dt, hard = 11 * PUSH, wx = (ar * cy + af * sy) * (B.v.x < 0 ? -1 : 1), wz = (-ar * sy + af * cy) * (B.v.z < 0 ? -1 : 1); if (wx < hard && at_(B.p.x + B.v.x * .24f, B.p.z, B.p.y - R) < 0) B.v.x *= e; if (wz < hard && at_(B.p.x, B.p.z + B.v.z * .24f, B.p.y - R) < 0) B.v.z *= e; } }
        { const float v = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z), d = clampf(1 - (DRAG + WIND * v + .3f / (v < .12f ? .12f : v)) * dt, 0, 1); B.v.x *= d; B.v.z *= d; } s_was = s; if (s != s_safeat && (f & SAFE)) { s_safeat = s; const slab_t *a = &L->s[s]; s_safe = V((a->x0 + a->x1) * .5f, 0, (a->z0 + a->z1) * .5f); s_safe.y = top_(s, s_safe.x, s_safe.z) + R; }
    } else { const float in_ = park_() ? .6f : .28f; B.ground = false; B.v.y -= GRAV * dt; B.v.x += (ar * cy + af * sy) * dt * in_; B.v.z += (-ar * sy + af * cy) * dt * in_; if (s_air <= 0) s_high = 0; { const int u = at_(B.p.x, B.p.z, B.p.y - R); const float up = u < 0 ? 9 : B.p.y - R - top_(u, B.p.x, B.p.z); if (up > s_high) s_high = up; } B.p.y += B.v.y * dt; s_air += dt; if (tilt && !park_() && !bowl_()) help_down_();
        { static float at, held; if (fabsf(B.p.y - at) > .06f) { at = B.p.y; held = 0; } else held += dt; if (held > .4f && !bowl_()) { s_air = s_flip = 0; const float ax = ar * cy + af * sy, az = -ar * sy + af * cy, l = sqrtf(ax * ax + az * az); if (tilt && l > .8f) { held = 0; B.v = V(ax / l * 3.4f, 5.2f, az / l * 3.4f); a_squeak(); burst_(V(B.p.x, B.p.y - .3f, B.p.z), 4, 3); } } }      // not on the ground but not falling: he's wedged in a crack. tip it and he pops out that way
        const float t = sqrtf(s_tx * s_tx + s_ty * s_ty) * .28f * dt; if (tilt && t > .001f) { s_flip += t; spin_(1, 0, t); s_worn += t * R; } }
    for (int i = 0; i < L->nb; i++) {      // things in the way
        const blk_t *b = &L->b[i]; if (B.p.y - R > s_blk[i].y + b->tall || B.p.y + R < s_blk[i].y) continue; const float dx = B.p.x - s_blk[i].x, dz = B.p.z - s_blk[i].z; { const float far = b->hl + R; if (dx > far || dx < -far || dz > far || dz < -far) continue; } const float c = cosf(s_ang[i]), n = sinf(s_ang[i]), lx = dx * c + dz * n, lz = -dx * n + dz * c, qx = clampf(lx, -b->hl, b->hl), qz = clampf(lz, -b->hw, b->hw); float ex = lx - qx, ez = lz - qz, d = sqrtf(ex * ex + ez * ez); if (d >= R * .92f) continue;
        if (d < 1e-4f) { ex = 0; ez = lz < 0 ? -1 : 1; d = -(b->hw - fabsf(lz)); } else { ex /= d; ez /= d; } const float nx = ex * c - ez * n, nz = ex * n + ez * c, w = b->spin * PI / 180, vx = (s_blk[i].x - bw[i].x) / dt - w * dz, vz = (s_blk[i].z - bw[i].z) / dt + w * dx, out = R * .92f - d; B.p.x += nx * out; B.p.z += nz * out; const float vn = (B.v.x - vx) * nx + (B.v.z - vz) * nz;
        if (b->boing) { const float k = fmaxf(6.f, -vn * .9f) - vn; B.v.x += nx * k; B.v.z += nz * k; s_boing = .25f; if (s_clk - s_hit[i] > .15f || s_hit[i] == 0) { a_squeak(); s_pts += 20; } s_hit[i] = s_clk; pop_(255, 0, 200); } else if (vn < 0) { B.v.x -= nx * vn * 1.7f; B.v.z -= nz * vn * 1.7f; if (vn < -1.2f && (s_clk - s_hit[i] > .5f || s_hit[i] == 0)) { s_hit[i] = s_clk; pop_(255, 60, 0); if (b->spin) a_clonk(); else a_meow(); } }
    }
    for (int i = 0; i < L->nc; i++) { car_t *c = &s_car[i]; if (c->flat > 0) { c->flat -= dt; continue; } const float x = c->p.x - B.p.x, z = c->p.z - B.p.z, y = B.p.y - R - c->p.y; if (x * x + z * z > 1.5f || y > .8f || y < -.6f) continue; c->flat = 14; s_combo++; s_comboat = s_ms; const int p = 250 * s_combo; s_pts += p; B.v.y = 7; B.p.y += .05f; B.ground = false; a_crunch(); burst_(c->p, 9, 6); pop_(255, 40, 0); s_crushed++; snprintf(s_trick, sizeof s_trick, s_combo > 1 ? "%d CARS! +%d" : "CRUNCH! +%d", s_combo > 1 ? s_combo : p, p); say_(s_trick); if (s_crushed >= 10) done_(0); if (s_combo >= 3) { done_(3); a_cheer(); } }
    if (L->wx && s_wheelgo == 0 && B.ground) { const float x = L->wx - B.p.x, z = L->wz - B.p.z; if (x * x + z * z < 1.1f) { s_wheelgo = .01f; s_wheelyaw = park_() ? PI : 0; B.v = V(0, 0, 0); a_ratchet(1300); say_("RUN RUN RUN!"); } }
    const float dx = B.v.x * dt, dz = B.v.z * dt;
    const float l = sqrtf(dx * dx + dz * dz); B.p.x += dx; B.p.z += dz; if (park_()) { float *const p[2] = { &B.p.x, &B.p.z }, *const v[2] = { &B.v.x, &B.v.z }; static const float LO[2] = { 2.8f, 2.8f }, HI[2] = { 45.2f, 65.2f }; for (int k = 0; k < 2; k++) if (*p[k] < LO[k] || *p[k] > HI[k]) { const float s_ = *p[k] < LO[k] ? 1 : -1; *p[k] = s_ > 0 ? LO[k] : HI[k]; if (*v[k] * s_ < 0) { const float up = sqrtf(*v[k] * *v[k] + (B.v.y > 0 ? B.v.y * B.v.y : 0)); if (up > 4 && B.ground) { B.v.y = up * .92f; B.p.y += .06f; B.ground = false; *v[k] = s_ * 1.6f; } else *v[k] *= -.5f; } } }      // off the top of the curved wall: all that speed goes straight up
    if (l > 1e-5f) { spin_(dz / l, -dx / l, l / R); s_worn += l; if (!B.ground) s_flip += l / R * .45f; } touches_(!B.ground);
    if (park_()) { B.p.x = clampf(B.p.x, 2.8f, 45.2f); B.p.z = clampf(B.p.z, 2.8f, 65.2f); if (B.v.y > 27) B.v.y = 27; }      // whatever just happened, he's still in the park
}

// ---------------------------------------------------------------- the bowling
static void knock_(int i, float dx, float dz) { if (s_pin[i].down) return; s_pin[i].down = true; const float l = sqrtf(dx * dx + dz * dz) + .001f; s_pin[i].dx = dx / l; s_pin[i].dz = dz / l; s_pins++; if (!s_first) s_first = s_ms; add_(500); a_pin(); pop_(255, 255, 255); }
#ifndef P_HIT      // how the pins behave: heavy, so they don't all go down for any old roll
#define P_HIT .88f
#define P_KICK .33f
#define P_WIDE .69f
#define P_REACH .03f
#define P_DRAG 2.7f
#define P_TIP 2.3f
#endif
static void pins_(float dt)
{
    for (int i = 0; i < 10; i++) {
        { const float x = s_pin[i].x - B.p.x, z = s_pin[i].z - B.p.z, d = sqrtf(x * x + z * z) + .001f; if (d < R + .34f && B.p.y < 2.2f && B.p.y > .3f && (!s_pin[i].down || s_pin[i].lean < .8f)) { const float nx = x / d, nz = z / d, v = (B.v.x - s_pin[i].vx) * nx + (B.v.z - s_pin[i].vz) * nz; if (v > 0) { s_pin[i].vx += nx * v * P_HIT; s_pin[i].vz += nz * v * P_HIT; B.v.x -= nx * v * P_KICK; B.v.z -= nz * v * P_KICK; if (v > .5f) knock_(i, nx, nz); } } }
        for (int j = i + 1; j < 10; j++) { const float x = s_pin[j].x - s_pin[i].x, z = s_pin[j].z - s_pin[i].z; if (x > 1 || x < -1 || z > 1 || z < -1) continue; const float d = sqrtf(x * x + z * z) + .001f, reach = P_WIDE + P_REACH * ((s_pin[i].down && s_pin[i].lean < 1.5f) || (s_pin[j].down && s_pin[j].lean < 1.5f)); if (d > reach) continue; const float nx = x / d, nz = z / d, v = (s_pin[i].vx - s_pin[j].vx) * nx + (s_pin[i].vz - s_pin[j].vz) * nz; if (v <= .2f) continue; const float k = v * .82f; s_pin[i].vx -= nx * k; s_pin[i].vz -= nz * k; s_pin[j].vx += nx * k; s_pin[j].vz += nz * k; if (v > P_TIP) { knock_(j, nx, nz); knock_(i, -nx, -nz); } }
        s_pin[i].x += s_pin[i].vx * dt; s_pin[i].z += s_pin[i].vz * dt; const float f = 1 - (s_pin[i].down ? P_DRAG : 3) * dt; s_pin[i].vx *= f; s_pin[i].vz *= f; if (s_pin[i].down && s_pin[i].lean < 1.45f) { s_pin[i].lean += dt * (2.2f + s_pin[i].lean * 6); if (s_pin[i].lean > 1.45f) s_pin[i].lean = 1.45f; }
    }
}

// ---------------------------------------------------------------- the camera. the world leans when you tilt, but it's the camera that really moves
static void aim_(v3 at, float yaw, float pitch, float roll, float D, float H, float down)
{
    const float sy = sinf(yaw), cy = cosf(yaw), ca = cosf(pitch), sa = sinf(pitch), cb = cosf(roll), sb = sinf(roll), pc = cosf(down), ps = sinf(down); const v3 r0 = V(cy, 0, -sy); const v3 f = V(sy * ca, sa, cy * ca), u0 = V(-sy * sa, ca, -cy * sa); const v3 r = V(r0.x * cb + u0.x * sb, u0.y * sb, r0.z * cb + u0.z * sb), u = V(u0.x * cb - r0.x * sb, u0.y * cb, u0.z * cb - r0.z * sb);
    r_cam = V(at.x - f.x * D + u.x * H, at.y - f.y * D + u.y * H, at.z - f.z * D + u.z * H); r_rt = r; r_fw = V(f.x * pc - u.x * ps, f.y * pc - u.y * ps, f.z * pc - u.z * ps); r_up = V(u.x * pc + f.x * ps, u.y * pc + f.y * ps, u.z * pc + f.z * ps);
}
static float s_wide, s_view = 45, s_near, s_turnv; static uint32_t s_viewat; static bool s_viewed, s_resume, s_again;      // s_resume: levelling in the middle of a run. s_again: after a fall, which is quicker
static void follow_(float dt)
{
    // the camera has some weight to it. it leans into a turn, swings round behind you and settles, and it never snaps. turn it by hand and it stays where you put it for a moment before it drifts back
    const float sp = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z); { const bool free = s_st == PLAY && s_boing <= 0 && s_hand == 0 && sp > .6f; if (free) s_auto += dt * 1.3f; else if (s_auto > 0) s_auto = fmaxf(0, s_auto - dt * 5); if (s_auto > 1) s_auto = 1; const float au = s_auto > 0 ? s_auto : 0; float d = atan2f(B.v.x, B.v.z) - s_yaw; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; const float a = fabsf(d);
        float want = d * (a * a / (a * a + .012f)) * clampf((sp - .6f) * .55f, 0, 2.3f) * clampf((2.25f - a) * 2, 0, 1); want = clampf(want, -2.1f, 2.1f) * au * au; if (s_hand != 0) want = s_hand * 1.9f; else if (s_st != PLAY) want = 0;
        s_yawv += (want - s_yawv) * (1 - expf(-dt * (s_hand != 0 ? 14 : 6.5f))); s_yaw += s_yawv * dt; while (s_yaw > PI) s_yaw -= 2 * PI; while (s_yaw < -PI) s_yaw += 2 * PI; }
    s_lx += (s_tx - s_lx) * clampf(dt * 11, 0, 1); s_ly += (s_ty - s_ly) * clampf(dt * 11, 0, 1); const float want = s_st == FELL ? s_camy : B.p.y - R; s_camy += (want - s_camy) * clampf(dt * 8, 0, 1); { const int g = at_(B.p.x, B.p.z, B.p.y - R); float k = 0; if (g >= 0 && s_st != FELL && !park_()) { float a, b; slope_(g, &a, &b); k = b * cosf(s_yaw) + a * sinf(s_yaw); } if (g >= 0 || s_st == FELL) s_hill += (k - s_hill) * clampf(dt * 4, 0, 1); }      // looks down the hills
    s_wide += (clampf(sp * .07f, 0, 1.2f) - s_wide) * clampf(dt * 2, 0, 1);
    // how steeply you look down is up to you (UP and DOWN). going fast, it backs off and looks a little further ahead
    s_view += (KEEP.view - s_view) * clampf(dt * 9, 0, 1); { const float to = L->gz - B.p.z; const float k = L->gz && to > 0 && to < 15 && s_st != FELL ? clampf((15 - to) / 8, 0, 1) : 0; s_near += (k - s_near) * clampf(dt * 5, 0, 1); }      // coming up to Mr. Cheeks, look up at his silly face
    const float v_ = bowl_() ? 30 : s_view - s_wide * 5, down = (v_ > 24 ? v_ - (v_ - 24) * s_near * .8f : v_) * PI / 180, up = down + .2f, far = 7.2f + s_wide * 1.4f + (park_() ? 1.f + clampf(s_air * 2.2f, 0, 2.5f) : 0); aim_(bowl_() && B.p.z > 30 ? V(14 + (B.p.x - 14) * (B.p.z > 44 ? .2f : .6f), 0, B.p.z > 40.6f ? 45.9f : B.p.z + (B.p.z - 30) * .5f) : V(B.p.x, s_camy, B.p.z), bowl_() ? s_yaw * .3f : s_yaw, s_ly * .55f * PI / 180 + s_hill * .8f, s_lx * .8f * PI / 180, cosf(up) * far, sinf(up) * far, down);
}

// ---------------------------------------------------------------- drawing
static uint32_t s_rnd = 7; static uint32_t rnd_(void) { s_rnd ^= s_rnd << 13; s_rnd ^= s_rnd >> 17; s_rnd ^= s_rnd << 5; return s_rnd; }
static v3 s_star[64];
static void disc_(int cx, int cy, int r, int c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) dot(cx + x, cy + y, c); }
static bool spot_(v3 dir, int *x, int *y) { const v3 p = r_turn(dir); if (p.z < .25f) return false; *x = 64 + (int)(p.x * F / p.z); *y = 32 - (int)(p.y * F / p.z); return *x > -40 && *x < 168 && *y > -30 && *y < 94; }
static void sky_(int look)
{
    int x, y; if (look == DAY) { static const int8_t P[5][3] = { {-13, 1, 4}, {-6, -3, 6}, {3, -4, 7}, {11, -1, 5}, {0, 2, 5} }; for (int i = 0; i < 7; i++) { const float a = i * .9f + .3f; if (!spot_(V(sinf(a), .06f + .05f * (i * 3 % 4), cosf(a)), &x, &y)) continue; if (i % 3 == 1) { disc_(x - 5, y - 10, 4, 0); disc_(x + 6, y - 10, 4, 0); } for (int k = 0; k < 5; k++) disc_(x + P[k][0], y + P[k][1], P[k][2] + 1, 0); if (i % 3 == 1) { disc_(x - 5, y - 10, 3, 1); disc_(x + 6, y - 10, 3, 1); } for (int k = 0; k < 5; k++) disc_(x + P[k][0], y + P[k][1], P[k][2], 1); box(x - 17, y + 5, 35, 5, 1); line(x - 15, y + 4, x + 14, y + 4, 0); } return; }
    for (int i = 0; i < 64; i++) if (spot_(s_star[i], &x, &y)) { dot(x, y, 1); if (i % 12 == 0) { dot(x + 1, y, 1); dot(x, y + 1, 1); dot(x + 1, y + 1, 1); } }
    if (spot_(V(.36f, .08f, .93f), &x, &y)) { const int r = 11; for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { const int d = i * i + j * j, l = (i + 4) * (i + 4) + (j + 4) * (j + 4); if (d <= r * r + 4) dot(x + i, y + j, d > r * r - 14 || l < 70 || (l < 150 && ((x + i + y + j) & 1))); } if (s_lv / 5 == 2) { disc_(x - 4, y - 3, 2, 0); disc_(x + 3, y + 3, 3, 0); disc_(x + 2, y - 6, 1, 0); disc_(x - 4, y + 5, 1, 0); } } if (spot_(V(-.7f, .16f, .7f), &x, &y)) { disc_(x, y, 5, 1); disc_(x + 3, y - 1, 4, 0); }
}
static void slab_(int s)
{
    const slab_t *a = &L->s[s]; const float x0 = a->x0 + s_off[s].x, x1 = a->x1 + s_off[s].x, z0 = a->z0 + s_off[s].z, z1 = a->z1 + s_off[s].z, l = Q(a->h0) + s_off[s].y, h = Q(a->h1) + s_off[s].y; { const v3 c = r_view(V((x0 + x1) * .5f, (l + h) * .5f, (z0 + z1) * .5f)); const float r = (x1 - x0 + z1 - z0) * .5f + 1; if (c.z < -r || c.z > FAR_ + r || (c.y > 0 ? c.y : -c.y) > (c.z > 0 ? c.z : 0) * .42f + r || (c.x > 0 ? c.x : -c.x) > (c.z > 0 ? c.z : 0) * .85f + r + 2) return; }
    const bool xs = a->f & XS, mv = a->f & 3, solid = a->f & SOLID; const float A = l, B_ = xs ? h : l, C = h, D = xs ? l : h;      // the four corners: near left, near right, far right, far left
    const tiles_t t = { a->x1 - a->x0, a->z1 - a->z0, mv ? NULL : &s_edge[a->z0][a->x0], GX, l != h && (xs || solid), park_() && !s }; r_quad(V(x0, A, z0), V(x1, B_, z0), V(x1, C, z1), V(x0, D, z1), a->f & FAST ? K_FAST : a->f & BOUNCE ? K_JUMP : K_TOP, (a->x0 + a->z0) & 1, &t); const uint8_t v = s_vis[s];
    if (solid) { if (v & 1 && r_cam.x < x0) r_quad(V(x0, A, z0), V(x0, D, z1), V(x0, -.4f, z1), V(x0, -.4f, z0), K_SIDE, 0, NULL); if (v & 2 && r_cam.x > x1) r_quad(V(x1, B_, z0), V(x1, C, z1), V(x1, -.4f, z1), V(x1, -.4f, z0), K_SIDE, 0, NULL); if (v & 4 && r_cam.z < z0) r_quad(V(x0, A, z0), V(x1, B_, z0), V(x1, -.4f, z0), V(x0, -.4f, z0), K_FRONT, 0, NULL); if (v & 8 && r_cam.z > z1) r_quad(V(x0, D, z1), V(x1, C, z1), V(x1, -.4f, z1), V(x0, -.4f, z1), K_FRONT, 0, NULL); return; }
    // thick, and sloping out a little on the way down, so you can always see it's a chunk of something
    // each side leans out just enough for the camera to catch it, even looking straight along a path
    const float dp = mv ? 1.2f : 1.9f, up = r_cam.y - (l + h) * .5f; const tiles_t tz = { a->z1 - a->z0, 1, NULL, 0 }, tx = { a->x1 - a->x0, 1, NULL, 0 };
    if (up < .5f) return;
    #define LEAN(in) clampf((in) * dp / up + .55f, .3f, 2.2f)
    const float oa = LEAN(r_cam.x - x0), ob = LEAN(x1 - r_cam.x), oc = LEAN(r_cam.z - z0), od = LEAN(z1 - r_cam.z);
    const float ea = v & 1 ? oa : 0, eb = v & 2 ? ob : 0, ec = v & 4 ? oc : 0, ed = v & 8 ? od : 0;      // corners meet
    if (v & 1 && (x0 - r_cam.x) * dp + up * oa > 0) r_quad(V(x0, A, z0), V(x0, D, z1), V(x0 - oa, D - dp, z1 + ed), V(x0 - oa, A - dp, z0 - ec), K_SIDE, s, &tz);
    if (v & 2 && (r_cam.x - x1) * dp + up * ob > 0) r_quad(V(x1, B_, z0), V(x1, C, z1), V(x1 + ob, C - dp, z1 + ed), V(x1 + ob, B_ - dp, z0 - ec), K_SIDE, s + 3, &tz);
    if (v & 4 && (z0 - r_cam.z) * dp + up * oc > 0) r_quad(V(x0, A, z0), V(x1, B_, z0), V(x1 + eb, B_ - dp, z0 - oc), V(x0 - ea, A - dp, z0 - oc), K_FRONT, s + 1, &tx);
    if (v & 8 && (r_cam.z - z1) * dp + up * od > 0) r_quad(V(x0, D, z1), V(x1, C, z1), V(x1 + eb, C - dp, z1 + od), V(x0 - ea, D - dp, z1 + od), K_FRONT, s + 2, &tx);
}
static void block_(int i)      // a cat, a squeaky toy or a giant carrot
{
    const blk_t *b = &L->b[i]; const float n_ = b->spin ? 1 : 0; const float c = cosf(s_ang[i]), n = sinf(s_ang[i]), sq = b->boing && s_hit[i] && s_clk - s_hit[i] < .3f ? .75f : 1, h = s_blk[i].y, t = h + b->tall * sq; { const v3 q = r_view(V(s_blk[i].x, h, s_blk[i].z)); if (q.z < -b->hl || q.z > FAR_ + b->hl) return; } v3 p[4];
    for (int k = 0; k < 4; k++) { const float lx = k == 1 || k == 2 ? b->hl : -b->hl, hw = b->hw * (n_ ? lx < 0 ? 1.7f : .35f : 1), lz = k > 1 ? hw : -hw; p[k] = V(s_blk[i].x + lx * c - lz * n, h, s_blk[i].z + lx * n + lz * c); }      // a carrot is fat at one end
    const bool cat = !b->boing && !b->spin; const int L4 = (int)(b->hl * 8 + .5f), W4 = (int)(b->hw * 8 + .5f), T4 = (int)(b->tall * 4 + .5f); const tiles_t tp = { L4, W4, NULL, 0 }; r_quad(V(p[0].x, t, p[0].z), V(p[1].x, t, p[1].z), V(p[2].x, t, p[2].z), V(p[3].x, t, p[3].z), b->boing ? K_ZTOP : cat ? K_FLAT : K_BTOP, 0, cat ? NULL : &tp);
    for (int k = 0; k < 4; k++) { const v3 u = p[k], w = p[(k + 1) & 3]; if ((r_cam.x - u.x) * (w.z - u.z) - (r_cam.z - u.z) * (w.x - u.x) <= 0) continue; const tiles_t ts = { k & 1 ? W4 : L4, T4, NULL, 0 }; r_quad(V(u.x, t, u.z), V(w.x, t, w.z), w, u, b->boing ? K_ZSIDE : cat ? K_FLAT : K_BSIDE, 0, cat ? NULL : &ts); }
    if (cat) for (int k = -1; k < 2; k += 2) { const float x = s_blk[i].x + k * b->hl * .68f, z = s_blk[i].z - b->hw; r_quad(V(x - .42f, t - .05f, z), V(x + .42f, t - .05f, z), V(x + k * .12f + .05f, t + .95f, z), V(x + k * .12f - .05f, t + .95f, z), K_FLAT, 0, NULL); }      // ears
    if (n_) for (int k = -1; k < 2; k++) { const float e = b->hl, q = k * .55f, x = s_blk[i].x, z = s_blk[i].z, y = h + b->tall * .5f; r_quad(V(x - e * c + .3f * n, y, z - e * n - .3f * c), V(x - e * c - .3f * n, y, z - e * n + .3f * c), V(x - (e + 1.5f) * c - (q + .12f) * n, y + .7f, z - (e + 1.5f) * n + (q + .12f) * c), V(x - (e + 1.5f) * c - (q - .12f) * n, y + .7f, z - (e + 1.5f) * n + (q - .12f) * c), K_FLAT, L->look != DAY, NULL); }      // leaves
}
static void gate_(void)      // Mr. Cheeks. he's hungry
{
    if (!L->gz || r_view(V(L->gx, s_goaly + 3, L->gz)).z > FAR_) return; const float w = 4.2f, h = 7.2f + .12f * sinf(s_ms * .003f);
    r_pic(V(L->gx - w, s_goaly + h, L->gz), V(L->gx + w, s_goaly + h, L->gz), V(L->gx + w, s_goaly - .05f, L->gz), V(L->gx - w, s_goaly - .05f, L->gz), &P_CHEEKS0, false);
}
#define PUT(X, Y, C) do { const int x_ = (X), y_ = (Y); if (x_ >= 0 && y_ >= 0 && x_ < VW && y_ < VH && r_dep[y_ * VW + x_] <= dep + 60) dot(x_, y_, C); } while (0)
static void card_(v3 p, float wide, const pic_t *a)      // a flat picture standing up, facing you
{
    const v3 c = r_view(p); if (c.z < 1.2f || c.z > 60) return; const float k = F / c.z; const int w = (int)(wide * k), h = w * a->h / a->w, x = (int)(64 + c.x * k) - w / 2, y = (int)(32 - c.y * k) - h, dep = (int)(16384 / c.z) + 40; if (w < 3 || w > 90 || x > VW || y > VH || x + w < 0 || y + h < 0) return;
    for (int j = 0; j < h; j++) { const int v = j * a->h / h; for (int i = 0; i < w; i++) { const int u = i * a->w / w; if (a->in[v] >> u & 1) PUT(x + i, y + j, (a->on[v] >> u & 1) != (L->look == DAY)); } }
}
static void fan_(v3 p, int i)      // somebody in the crowd
{
    static const uint16_t H4[4][9] = { { 0x82, 0xC6, 0x7C, 0xD6, 0xFE, 0x7C, 0x7C, 0x7C, 0x44 }, { 0x82, 0xC6, 0x7C, 0xD6, 0xEE, 0x7C, 0x7D, 0x7C, 0x44 } }; const bool wild = s_ms - s_note < 1300 && s_say == s_trick; p.y += fabsf(sinf(s_ms * (wild ? .014f : .005f) + i * 1.7f)) * (wild ? .9f : .3f); const v3 c = r_view(p); if (c.z < 2 || c.z > 70) return; const float k = F / c.z; const int w = (int)(1.7f * k), x = (int)(64 + c.x * k) - w / 2, y = (int)(32 - c.y * k) - w, dep = (int)(16384 / c.z) + 80; if (w < 4 || w > 40) return; const uint16_t *a = H4[(s_ms / 200 + i) & 1];
    for (int j = 0; j < w; j++) for (int q = 0; q < w; q++) if (a[j * 9 / w] >> (q * 8 / w) & 1) PUT(x + q, y + j, L->look != DAY);
}
static void wheel_(void)      // the hamster wheel
{
    if (!L->wx) return; const v3 c = r_view(V(L->wx, s_wheely + 1.95f, L->wz + .2f)); if (c.z < 2 || c.z > 70) return; const float k = F / c.z, r = 1.85f * k; const int cx = (int)(64 + c.x * k), cy = (int)(32 - c.y * k), dep = (int)(16384 / c.z), fy = cy + (int)(1.95f * k); const bool d = L->look == DAY; const int th = r > 14 ? 2 : 1; if (r > 60) return;
    for (int e = -1; e < 2; e += 2) for (int j = 0; j < (int)(1.95f * k); j++) { const int x = cx + e * (int)(j * .55f); PUT(x, cy + j, !d); PUT(x + e, cy + j, !d); PUT(x - e, cy + j, d); }
    for (int i = 0; i < 96; i++) { const float a = i * PI / 48, x = cosf(a), y = sinf(a); for (int q = 0; q <= th; q++) PUT(cx + (int)(x * (r - q)), cy + (int)(y * (r - q)), !d); PUT(cx + (int)(x * (r + 1.5f)), cy + (int)(y * (r + 1.5f)), d); }
    for (int i = 0; i < 12; i++) { const float a = s_wheel + i * PI / 6, x = cosf(a), y = sinf(a); const int from = i % 3 ? (int)(r * .8f) : 1; for (int q = from; q < (int)r; q++) PUT(cx + (int)(x * q), cy + (int)(y * q), !d); } (void)fy;
}
static void things_(void)      // the stars, and the one big one
{
    for (int i = -1; i < s_seeds; i++) {
        if (i < 0 ? s_flgot : s_seed[i].got) continue; v3 p = i < 0 ? s_flower : s_seed[i].p; p.y += .09f * sinf(s_ms * .004f + i * .8f); const v3 c = r_view(p); if (c.z < 1 || c.z > NEARBY_) continue; const float k = F / c.z; const int x = (int)(64 + c.x * k), y = (int)(32 - c.y * k), dep = (int)(16384 / c.z), want = (int)((i < 0 ? 2.1f : 1.15f) * k); if (x < -12 || x > 140 || y < -12 || y > 76) continue;
        int z = 0; while (z < (i < 0 ? 6 : 4) && STARW[z + 1] <= want) z++; if (i < 0 && z < 2) z = 2; const int w = STARW[z], h = w / 2; const uint32_t *const a = STARS[z]; for (int o = 1; o >= 0; o--) for (int b = 0; b < w; b++) for (int q = 0; q < w; q++) if (a[b] >> q & 1) { if (!o) PUT(x - h + q, y - h + b, 0); else for (int v = -1; v < 2; v++) for (int u = -1; u < 2; u++) PUT(x - h + q + u, y - h + b + v, 1); }
        if (i < 0 && s_ms / 180 & 1) { const int q = h + 4; for (int e = 0; e < 4; e++) { const int u = e & 1 ? q : -q, v = e & 2 ? q - 1 : -q + 1; PUT(x + u, y + v, 0); PUT(x + u + 1, y + v, 0); PUT(x + u, y + v + 1, 0); PUT(x + u + 1, y + v + 1, 0); } }      // the big one twinkles
    }
}
static int s_hdep = -1;      // drawing him in his ball: anything in front of the ball hides him too
#define HSEEN(X, Y) (s_hdep < 0 || ((X) >= 0 && (Y) >= 0 && (X) < VW && (Y) < VH && r_dep[(Y) * VW + (X)] <= s_hdep))
static void hamster_(int x, int y, const uint16_t *h, bool flip, bool clear) { for (int j = 0; j < 14; j++) for (int i = 0; i < 15; i++) if (h[j] >> i & 1) { const int X = x + (flip ? 14 - i : i); if (clear) for (int b = -1; b < 2; b++) for (int a = -1; a < 2; a++) if (HSEEN(X + a, y + j + b)) dot(X + a, y + j + b, 0); } for (int j = 0; j < 14; j++) for (int i = 0; i < 15; i++) if (h[j] >> i & 1 && HSEEN(x + (flip ? 14 - i : i), y + j)) dot(x + (flip ? 14 - i : i), y + j, 1); }
static void ball_(void)
{
    const int s = at_(B.p.x, B.p.z, B.p.y - R); if (s >= 0) { const float g = top_(s, B.p.x, B.p.z); const v3 c = r_view(V(B.p.x, g, B.p.z)); if (c.z > .5f) { const float k = F / c.z; const int cx = (int)(64 + c.x * k), cy = (int)(32 - c.y * k), rx = (int)(R * k * .95f), ry = rx * 9 / 20, q = rx * rx * ry * ry; for (int y = -ry; y <= ry; y++) for (int x = -rx; x <= rx; x++) { const int X = cx + x, Y = cy + y; if (x * x * ry * ry + y * y * rx * rx < q && X >= 0 && Y >= 0 && X < VW && Y < VH && r_kind[Y * VW + X] == K_TOP) dot(X, Y, 0); } } }
    const v3 c = r_view(B.p); if (c.z < .8f) return; const float k = F / c.z; const int cx = (int)(64 + c.x * k), r0 = (int)(R * k * 1.14f + .5f), r = r0 > 3 && r0 < 11 ? 11 : r0, cy = (int)(32 - c.y * k) - r / 9, dep = (int)(16384 / c.z) + 250; if (r < 1 || r > 40 || cx < -40 || cx > 168 || cy < -40 || cy > 104) return; const int r2 = r * r; if (r < 40) for (int y = -r - 1; y <= r + 1; y++) for (int x = -r - 1; x <= r + 1; x++) { const int d = x * x + y * y, X = cx + x, Y = cy + y; if (d > r2 + r * 2 + 2 || X < 0 || Y < 0 || X >= VW || Y >= VH || r_dep[Y * VW + X] > dep) continue; dot(X, Y, L->look != DAY ? d <= r2 + r && d > r2 - r : d > r2 + r); }
    // two seams, so you can see it roll. in front of the hamster they're left out
    const v3 bk = V(-r_fw.x, -r_fw.y, -r_fw.z); float m[9]; for (int i = 0; i < 3; i++) { const v3 a = V(B.m[i], B.m[3 + i], B.m[6 + i]); m[i] = dot3(a, r_rt); m[3 + i] = dot3(a, r_up); m[6 + i] = dot3(a, bk); } const float q = r - 1.5f; if (r > 4) for (int i = 0; i < 64; i++) { const float a = i * PI / 32, u = cosf(a) * q, w = sinf(a) * q; for (int e = 0; e < 2; e++) { const float X = e ? m[1] * u + m[2] * w : m[0] * u + m[1] * w, Y = e ? m[4] * u + m[5] * w : m[3] * u + m[4] * w, Z = e ? m[7] * u + m[8] * w : m[6] * u + m[7] * w; const int px = cx + (int)(X + 100.5f) - 100, py = cy - (int)(Y + 100.5f) + 100; if (Z > 0 && px >= 0 && py >= 0 && px < VW && py < VH && r_dep[py * VW + px] <= dep) dot(px, py, 1); } }
    if (r < 8) { if (r > 3) disc_(cx, cy + 1, r / 2, 1); return; } const float sy = sinf(s_yaw), cy_ = cosf(s_yaw), fw = B.v.x * sy + B.v.z * cy_, rt = B.v.x * cy_ - B.v.z * sy, sp = fabsf(fw) + fabsf(rt); static int way; const int f = s_push > 0 ? s_ms / 55 & 1 : (int)(s_worn * 2.6f) & 1; if (sp > 1) way = fabsf(rt) > fabsf(fw) * 1.3f ? (rt > 0 ? 1 : 2) : fw < 0 ? 3 : 0; if (s_st == GOAL || s_st == FELL) way = 3; if (s_wheelgo > 0) way = 1; s_hdep = dep; hamster_(cx - 7, cy - 6 - (sp > 3 && f), way == 0 ? f ? H_BACK1 : H_BACK0 : way == 3 ? f ? H_FRONT1 : H_FRONT0 : f ? H_SIDE1 : H_SIDE0, way == 2, true); s_hdep = -1;
}
static struct { v3 p, v; float left; } s_bit[28]; static void burst_(v3 p, int n, float sp) { static int at; while (n--) { at = (at + 1) % 28; const float a = (rnd_() % 628) * .01f, u = .4f + (rnd_() % 100) * .008f; s_bit[at].p = p; s_bit[at].v = V(cosf(a) * sp * u, sp * (.5f + u * .7f), sinf(a) * sp * u); s_bit[at].left = .35f + u * .35f; } }
static void bits_(float dt) { for (int i = 0; i < 28; i++) if (s_bit[i].left > 0) { s_bit[i].left -= dt; s_bit[i].v.y -= 15 * dt; s_bit[i].p.x += s_bit[i].v.x * dt; s_bit[i].p.y += s_bit[i].v.y * dt; s_bit[i].p.z += s_bit[i].v.z * dt; } }
static void eyes_(void)      // the cats are black shapes with two big eyes, and they watch you go by
{
    for (int i = 0; i < L->nb; i++) { const blk_t *b = &L->b[i]; if (b->boing || b->spin) continue; const float look = clampf((B.p.x - s_blk[i].x) * .3f, -1, 1); for (int e = -1; e < 2; e += 2) { const v3 c = r_view(V(s_blk[i].x + e * .55f, s_blk[i].y + b->tall - .12f, s_blk[i].z - b->hw - .04f)); if (c.z < 1.5f || c.z > 44) continue; const float k = F / c.z; const int x = (int)(64 + c.x * k), y = (int)(32 - c.y * k), q = (int)(.30f * k), dep = (int)(16384 / c.z) + 90; for (int v = -q; v <= q; v++) for (int u = -q; u <= q; u++) if (u * u + v * v <= q * q + q / 2) PUT(x + u, y + v, 1); const int p = q > 2 ? 1 : 0, px = x + (int)(look * (q - 1)); if (q > 1) for (int v = -q + 1; v < q; v++) for (int u = 0; u <= p; u++) PUT(px + u, y + v, 0); } }
}
static void bitsdraw_(void) { for (int i = 0; i < 28; i++) if (s_bit[i].left > 0) { const v3 c = r_view(s_bit[i].p); if (c.z < 1) continue; const float k = F / c.z; const int x = (int)(64 + c.x * k), y = (int)(32 - c.y * k), dep = (int)(16384 / c.z) + 80; for (int q = 0; q < 4; q++) PUT(x + (q & 1), y + (q >> 1), 0); } }
static void pinsdraw_(void)
{
    static const float T[7] = { .10f, .24f, .38f, .52f, .66f, .80f, .92f }, W[7] = { .27f, .40f, .43f, .31f, .19f, .25f, .23f }; uint16_t done = 0; for (int n = 0; n < 10; n++) {
        int i = -1; float far = -1; for (int k = 0; k < 10; k++) if (!(done >> k & 1)) { const float z = s_pin[k].z; if (z > far) { far = z; i = k; } } if (i < 0) break; done |= 1 << i; const float a = s_pin[i].lean, sn = sinf(a), cs = cosf(a), H = 2.35f, off = s_pin[i].x < 11 || s_pin[i].x > 17 || s_pin[i].z > 60 ? -1.1f : 0; int cx[7], cy[7], r[7], dep = 0; bool ok = true;
        for (int k = 0; k < 7; k++) { const v3 c = r_view(V(s_pin[i].x + s_pin[i].dx * sn * T[k] * H, off + .12f + cs * T[k] * H + sn * .2f, s_pin[i].z + s_pin[i].dz * sn * T[k] * H)); if (c.z < 1) { ok = false; break; } const float q = F / c.z; cx[k] = (int)(64 + c.x * q); cy[k] = (int)(32 - c.y * q); r[k] = (int)(W[k] * q + .5f); dep = (int)(16384 / c.z) + 60; } if (!ok) continue;
        for (int o = 1; o >= 0; o--) for (int k = 0; k < 7; k++) for (int y = -r[k] - o; y <= r[k] + o; y++) for (int x = -r[k] - o; x <= r[k] + o; x++) if (x * x + y * y <= (r[k] + o) * (r[k] + o) + 1) PUT(cx[k] + x, cy[k] + y, !o && !(k == 4 && r[4] > 0 && y == 0)); if (r[2] > 3) { PUT(cx[6] - 1, cy[6], 0); PUT(cx[6] + 1, cy[6], 0); }
    }
}
static void scene_(bool ball) { r_tick = s_ms; r_begin(L->look); sky_(L->look); for (int s = L->ns - 1; s >= 0; s--) slab_(s); for (int i = 0; i < L->nb; i++) block_(i); gate_(); r_finish(); if (park_()) for (int i = 0; i < 22; i++) fan_(i < 8 ? V(10 + i * 4, 4, 66.5f) : i < 14 ? V(1.3f, 4, 12 + (i - 8) * 8) : i < 20 ? V(46.7f, 4, 12 + (i - 14) * 8) : V(18 + (i - 20) * 12, 4, 1.3f), i); for (int i = 0; i < L->nc; i++) card_(s_car[i].p, 2.1f, s_car[i].flat > 0 && !(s_car[i].flat < 1.5f && (s_ms >> 7 & 1)) ? &P_CARSQ : &P_CAR); wheel_(); eyes_(); things_(); if (bowl_() && B.p.z < 51) pinsdraw_(); if (ball && B.p.y > s_camy - 16) ball_(); if (bowl_() && B.p.z >= 51) pinsdraw_(); bitsdraw_(); }

// ---------------------------------------------------------------- the words
static void pane_(int x, int y, int w, int h) { box(x, y, w, h, 0); box(x + 1, y + 1, w - 2, h - 2, 1); box(x + 2, y + 2, w - 4, h - 4, 0); }
static void tag_(const char *t, int x, int y, int how) { const int w = Sw(t); if (how == 1) x -= w; if (how == 2) x -= w / 2; box(x - 2, y - 1, w + 4, 8, 0); S(t, x, y, 1); }
static void star_(int x, int y, bool on) { static const uint8_t A[7] = { 8, 8, 127, 62, 28, 54, 34 }; for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (A[j] >> i & 1) { const bool in = on || !(j && j < 6 && i && i < 6 && (A[j - 1] >> i & 1) && (A[j + 1] >> i & 1) && (A[j] >> (i - 1) & 1) && (A[j] >> (i + 1) & 1)); dot(x + i, y + j, in); } }
static void talk_(const char *t)      // the hamster says something along the bottom
{
    pane_(0, 41, 128, 23); hamster_(5, 46, s_ms / 180 & 1 && s_ms - s_in < 2200 ? H_FRONT1 : H_FRONT0, false, false); char a[40]; int cut = 0; const int n = strlen(t); if (Tw(t) > 99) { for (int i = 0; i < n; i++) if (t[i] == ' ' && Twn(t, i) <= 99) cut = i; } if (!cut) { T(t, 25, 49, 1); return; } snprintf(a, sizeof a, "%.*s", cut, t); T(a, 25, 44, 1); T(t + cut + 1, 25, 53, 1);
}
static bool s_newbest, s_newmost; static float s_time, s_fly; static int s_new;
static void clock_(char *b, int t, bool fine) { if (t > 59999) t = 59999; if (fine) snprintf(b, 24, "%d:%02d.%d", t / 600, t / 10 % 60, t % 10); else snprintf(b, 24, "%d:%02d", t / 600, t / 10 % 60); }      // t: tenths of a second
static void lean_(int y)      // which way the lane leans, top right: two arrows for a little, three for a lot
{
    const int n = fabsf(s_lean) > 2 ? 3 : 2, w = Sw("LEANS") + 5 + n * 7; box(127 - w, y - 1, w + 1, 9, 0); S("LEANS", 129 - w, y, 1); for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) { const int x = 127 - n * 7 + i * 7 + (s_lean > 0 ? k : 3 - k); box(x, y + k, 2, 1, 1); box(x, y + 6 - k, 2, 1, 1); }
}
static void rush_(void)      // going flat out: the air goes by
{
    const float sp = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z), k = clampf((sp - 13) / 9, 0, 1); if (k <= 0 || s_st != PLAY || s_wheelgo > 0) return; const int c = L->look != DAY;
    for (int i = 0; i < 10; i++) { const float a = i * 2 * PI / 10 + .31f + .5f * sinf(i * 7.f), t = fmodf(s_ms * .0032f + i * .37f, 1), x = cosf(a), y = sinf(a) * .62f, p = 50 + t * 34, q = p + 5 + 9 * k; if (i & 1 && k < .5f) continue; const int x0 = 64 + (int)(x * p), y0 = 34 + (int)(y * p), x1 = 64 + (int)(x * q), y1 = 34 + (int)(y * q); if (y0 < 11) continue; line(x0, y0 + 1, x1, y1 + 1, !c); line(x0, y0 - 1, x1, y1 - 1, !c); line(x0, y0, x1, y1, c); }
}
static void hud_(void)
{
    char b[24]; if (bowl_()) { snprintf(b, sizeof b, "PINS %d", s_pins); tag_(b, 3, 2, 0); lean_(1); return; }
    snprintf(b, sizeof b, "%d/%d", park_() ? s_crushed : s_got, park_() ? 10 : s_seeds); if (park_() && s_crushed > 10) snprintf(b, sizeof b, "%d", s_crushed); const int w = Sw(b); box(0, 0, w + (park_() ? 20 : 15), 10, 0); if (park_()) { static const uint16_t A[6] = { 0x0F8, 0x18C, 0x3FE, 0x7FF, 0x7FF, 0x18C }; for (int j = 0; j < 6; j++) for (int i = 0; i < 11; i++) if (A[j] >> i & 1) dot(3 + i, 2 + j, 1); } else star_(2, 1, true);
    S(b, park_() ? 17 : 12, 2, 1); if (park_()) snprintf(b, sizeof b, "%d", s_pts); else clock_(b, (int)(s_time * 10), false); tag_(b, 125, 2, 1);      // the clock. points are only for the stunt park
    if (park_()) { const int x = w + 20; snprintf(b, sizeof b, "%d/%d", s_got, s_seeds); box(x, 0, Sw(b) + 15, 10, 0); star_(x + 2, 1, true); S(b, x + 12, 2, 1); }      // the park's stars too, next to the cars, for the EVERY STAR dare
    if (s_flgot) { box(0, 10, 25, 9, 0); S("BIG", 3, 11, 1); star_(17, 10, true); }
}
static void big_(const char *t, int y) { const int w = Jw(t, 2), x = 64 - w / 2; for (int b = -2; b < 3; b++) for (int a = -2; a < 3; a++) J(t, x + a, y + b, 0, 2); J(t, x, y, 1, 2); }
// every world has its own colours, they run round the lights as fast as you roll, and everything you do makes a splash
static uint32_t s_pop; static uint8_t s_popc[3]; static void pop_(int r, int g, int b) { s_pop = s_ms; s_popc[0] = r; s_popc[1] = g; s_popc[2] = b; }
static void hue_(float h, float v, int *c) { h -= floorf(h); h *= 6; const int i = (int)h; const float f = h - i, V_ = v * 255, d = V_ * (1 - f), u = V_ * f; const float T3[6][3] = { {V_, u, 0}, {d, V_, 0}, {0, V_, u}, {0, d, V_}, {u, 0, V_}, {V_, 0, d} }; for (int k = 0; k < 3; k++) c[k] = (int)T3[i % 6][k]; }
// the lights are two groups: 6 under the arrows, bottom left (0 to 5), and 3 by the buttons (6 to 8). X_: where each one is, left to right across the POOM.
// D_: how far each is from the middle of its own group, 0 to 4, so a burst starts in the middle of both groups at once
static const uint8_t X_[9] = { 2, 1, 4, 0, 3, 5, 6, 7, 8 }; static const float D_[9] = { 3.1f, 1.f, 0, 1.8f, .6f, 4, 4, 0, 3.7f };
static void lights_(void)
{
    static float run; static uint32_t was; const float dt = clampf((s_ms - was) * .001f, 0, .1f), sp = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z), t = s_ms * .001f; was = s_ms; run += dt * (.15f + sp * .16f); const uint32_t in = s_ms - s_in; const float f = clampf(sp / 14, 0, 1);
    static const float FROM[5] = { .52f, .12f, .10f, .78f, 0 }, TO[5] = { .92f, .42f, .20f, 1.08f, 1 };      // space: icy blue to pink. clouds: gold to green. cheese: orange to yellow. cats: purple to orange. the park: everything
    const int w3 = s_lv / 5 == 0 ? 0 : s_lv / 5 == 1 ? 1 : s_lv / 5 == 2 ? 2 : s_lv / 5 == 3 ? 3 : 4; for (int i = 0; i < 9; i++) { const int x = X_[i];
        int c[3] = {0}; const float at = x / 9.f; switch (s_st) {
        case TITLE: if (in < T_ROLL) { float h; const float w = clampf(1 - fabsf(c_titleball(in, &h) / 14.2f - x) * .45f, 0, 1); hue_(at, .03f + .97f * w, c); } else hue_(at + t * .25f, .55f + .3f * sinf(t * 3 + x), c); break;
        case MENU: case OPTS: case HOWTO: hue_(at + t * .15f, .45f, c); break;
        case PICK: { const int k = s_row <= KEEP.reach && s_row < PARK ? KEEP.star[s_row] : 0; hue_(s_row * .1f, .35f, c); if (x % 3 == 1 && (k >> (x / 3) & 1)) { c[0] = 255; c[1] = 190; c[2] = 20; } break; }
        case STEADY: { const int n = (int)(s_calm * 9) + 1; if (x < n) hue_(.02f + .31f * s_calm, .8f, c); break; }      // fills up, red to green
        case FELL: { const float w = fabsf(((in / 90) % 9) - (float)x); hue_(.0f, w < 1 ? 1 : .15f, c); break; }
        case BOWLED: if (s_pins < 7) { hue_(.55f, x < s_pins ? 1 : .05f, c); break; } /* fall through */
        case GOAL: {      // the lights go where the ball goes
            if (in < C_SHUT) hue_(.93f, D_[i] < in * .011f ? .8f : .05f, c); else if (in < C_WIDE) { const float p = in < C_CHEW ? 0 : sinf((in - C_CHEW) / 315.f * PI), w = clampf(1 - fabsf(x - (4 + p * 4)) * .5f, 0, 1); hue_(.08f + p * .06f, .04f + .96f * w, c); } else if (in < C_SPIT) { const float k = (in - C_WIDE) / (float)(C_SPIT - C_WIDE); hue_(.1f - .1f * k, D_[i] < k * 5 ? .3f + .7f * ((in / 50) & 1) : .03f, c); } else if (in < C_SPLAT) { hue_(.14f, fabsf(D_[i] - (in - C_SPIT) * .018f) < 1 ? 1 : .05f, c); } else if (in < C_OOPS) hue_(in < C_GONE ? .55f : .3f, in >= C_GONE ? (in >= C_BURP ? .3f + .5f * ((in / 40 + x) & 1) : .1f) : (in < C_SLIP ? .45f : .45f * (C_GONE - in) / (C_GONE - C_SLIP)) * (.6f + .4f * sinf(t * 9 + x)), c); else hue_(at * 2 + t * 1.8f, ((x + s_ms / 90) & 1) ? 1 : .1f, c); break; }
        case END: hue_(at * 2 + t * 1.8f, ((x + s_ms / 90) & 1) ? 1 : .1f, c); break;
        case TALLY: hue_(.13f + .05f * sinf(t * 4 + x), x * 170 < (int)in ? .9f : .12f, c); break;
        default: { const float w0 = .5f + .5f * sinf((at - run) * 2 * PI), w = w0 * w0, k = FROM[w3] + (TO[w3] - FROM[w3]) * clampf(f + .25f * sinf(at * 6 + t), 0, 1); hue_(k, .05f + .95f * w * (.5f + .5f * f), c); if (s_st == PLAY && f > .7f && ((x * 7 + s_ms / 45) % 9) < 2) c[0] = c[1] = c[2] = 255; if (s_st == PLAY && s_push < 0) { hue_(0, .25f + .75f * ((s_ms / 90) & 1), c); } else if (s_st == PLAY && s_push > 0) { const int q = (x * 2 + s_ms / 38) % 9; hue_(.02f + q * .017f, q < 4 ? 1 : .12f, c); if (!q) c[0] = c[1] = c[2] = 255; } else if (s_st == PLAY && s_wheelgo > 0) { const bool on = (x + (int)(s_wheel * 2.5f)) % 3 == 0; hue_(s_wheelgo * .5f, on ? 1 : .03f, c); } else if (s_st == PLAY && s_air > .3f && s_high > 2.2f) hue_(at + t * 2.2f, ((x + s_ms / 70) % 3) ? .12f : 1, c); }
        }
        if (s_ms - s_pop < 45 && s_pop) c[0] = c[1] = c[2] = 255; else if (s_ms - s_pop < 420 && s_pop) { const float k = 1 - (s_ms - s_pop) / 420.f; for (int q = 0; q < 3; q++) c[q] = (int)(c[q] * (1 - k) + s_popc[q] * k); }
        for (int k = 0; k < 3; k++) LED[i][k] = KEEP.dim == 2 ? 0 : (int)clampf(c[k] * (KEEP.dim ? .42f : 1.f), 0, 255);
    }
}

// ---------------------------------------------------------------- the game
static int s_from, s_opt, s_last; static int vol_(void) { const int v = KEEP.sound >> 4; return v < 1 || v > 5 ? 5 : v; } int g_volume(void) { static const int16_t V_[6] = { 0, 6, 17, 44, 108, 256 }; return V_[vol_()]; }      // each step sounds about twice as loud as the one before
static bool s_take; bool g_level(void) { const bool t = s_take; s_take = false; return t; }
bool g_seated(void) { return s_st == PICK || s_st == LOOK || s_st == MENU || s_st == OPTS; }
static const char *const DARE[6] = { "CRUSH 10 CARS", "1 SECOND OF AIR", "DOUBLE FLIP", "3 CARS IN ONE GO", "EVERY STAR", "50000 POINTS" };
static void done_(int k) { if (!park_() || KEEP.park >> k & 1) return; KEEP.park |= 1 << k; g_save = true; snprintf(s_trick, sizeof s_trick, "%s!", DARE[k]); say_(s_trick); a_allseeds(); a_cheer(); pop_(0, 255, 90); }
static bool open_(void) { return KEEP.reach >= PARK; }
static int next_(void) { for (int i = 0; i < 20; i++) if (!(KEEP.star[i] & 1)) return i <= KEEP.reach ? i : KEEP.reach; return s_last; }      // the menu opens on the first level you haven't beaten. beaten them all? the last one you played
static void help_(void) { box(0, 47, 128, 17, 0); Sm("HOLD A: BOOST   HOLD B: BRAKE", 48, 1); Sm("HOLD BOTH: MENU", 56, 1); }
void g_begin(uint32_t ms) { s_ms = s_in = ms; for (int i = 0; i < 64; i++) { const float a = (rnd_() % 6283) / 1000.f, y = (rnd_() % 1100) / 1000.f - .45f, l = 1 / sqrtf(1 + y * y); s_star[i] = V(sinf(a) * l, y * l, cosf(a) * l); } if (KEEP.reach > PARK) KEEP.reach = PARK;
#ifdef TEST_OPEN      // the test build has everything open
    KEEP.reach = PARK;
#endif
    load_(0); put_(s_safe, 0); s_row = 0; }
static void tick_(void) { a_tick(); }
static void enter_(int n) { if (n < BOWL) s_last = n; load_(n); if (n == BOWL) { s_safe.x += rnd_() & 256 ? 1.5f : -1.5f; s_lean = (1.3f + (rnd_() >> 9 & 1) * 1.1f) * (rnd_() & 512 ? 1 : -1); }      // you start off to one side, so you've got to line it up
    put_(s_safe, 0); s_got = s_pts = s_falls = s_crushed = s_combo = s_streak = 0; s_time = 0; s_boing = 0; s_wide = s_near = 0; go_(LOOK); }
static void add_(int p) { s_pts += p; }
static void pickup_(void)
{
    for (int i = 0; i < s_seeds; i++) { seed_t *a = &s_seed[i]; if (a->got) continue; const float x = a->p.x - B.p.x, y = a->p.y - B.p.y, z = a->p.z - B.p.z; if (x * x + y * y * .5f + z * z > 1.21f) continue; a->got = true; s_got++;  s_streak = s_ms - s_seedat < 1600 ? s_streak + 1 : 0; s_seedat = s_ms; add_(100 + (s_streak > 7 ? 7 : s_streak) * 20); pop_(255, 170, 0); a_seed(s_streak); if (s_got == s_seeds) { add_(1000); say_("ALL THE STARS!"); pop_(0, 255, 90); a_allseeds(); done_(4); } }
    if (!s_flgot) { const float x = s_flower.x - B.p.x, y = s_flower.y - B.p.y, z = s_flower.z - B.p.z; if (x * x + y * y * .5f + z * z < 1.6f) { s_flgot = true; burst_(s_flower, 16, 5); add_(1000); say_("THE BIG STAR!"); pop_(255, 255, 60); a_flower(); } }
}
static bool s_list, s_ask;
static void draw_(void)
{
    char b[32]; const uint32_t in = s_ms - s_in; switch (s_st) {
    case TITLE: c_title(in); if (s_ask) { pane_(16, 8, 96, 48); Tm("GO BACK TO THE", 64, 14, 1); Tm("POOM MENU?", 64, 23, 1); Tm("A: YES     B: NO", 64, 39, 1); break; } if (in > T_ROLL + 700 && in / 500 % 3 != 2) { box(17, 56, 35, 8, 0); S("PRESS A", 35 - Sw("PRESS A") / 2, 57, 1); } VER_(125 - Sw("V" VERSION), 1); break;
    case PICK: { cls(); const int w = s_row / 5; Jm(WORLD[w], 1, 1, 1); if (w) { line(6, 7, 9, 4, 1); line(6, 7, 9, 10, 1); } if (w < 4) { line(121, 7, 118, 4, 1); line(121, 7, 118, 10, 1); }
        if (w < 4) for (int i = 0; i < 5; i++) { const int n = w * 5 + i, x = 5 + i * 24, y = 18; const bool on = n == s_row; box(x, y, 22, 26, 1); if (!on) box(x + 1, y + 1, 20, 24, 0); if (n > KEEP.reach) { J("?", x + 11 - Jw("?", 1) / 2, y + 7, !on, 1); continue; } snprintf(b, sizeof b, "%d", n + 1); J(b, x + 11 - Jw(b, 1) / 2, y + 3, !on, 1); for (int k = 0; k < 3; k++) { const int q = x + 3 + k * 6; box(q, y + 18, 5, 5, !on); if (!(KEEP.star[n] >> k & 1)) box(q + 1, y + 19, 3, 3, on); } }
        else for (int i = 0; i < 2; i++) { const bool on = s_row == PARK + i, ok = i ? KEEP.reach >= 5 : open_(); const int x = 4 + i * 61; box(x, 16, 59, 32, 1); if (!on) box(x + 1, 17, 57, 30, 0); const char *t = i ? "BOWLING" : "STUNT PARK"; S(t, x + 30 - Sw(t) / 2, 20, !on); if (!ok) { T("LOCKED", x + 30 - Tw("LOCKED") / 2, 32, !on); continue; } if (i) { for (int k = 0; k < 10; k++) { const int row = k < 4 ? 0 : k < 7 ? 1 : k < 9 ? 2 : 3, c = k < 4 ? k : k < 7 ? k - 4 : k < 9 ? k - 7 : 0, px = x + 19 + row * 4 + c * 8, py = 30 + row * 4; if (k < KEEP.pins) box(px - 1, py - 1, 3, 3, !on); else dot(px, py, !on); } } else for (int k = 0; k < 6; k++) { box(x + 9 + k * 7, 34, 6, 6, !on); if (!(KEEP.park >> k & 1)) box(x + 10 + k * 7, 35, 4, 4, on); } }
        const char *nm = s_row == BOWL ? KEEP.reach < 5 ? "Beat a world to open it" : "ONE ROLL, TEN PINS" : w == 4 ? open_() ? "GO NUTS!" : "Beat all 20 to open it" : s_row <= KEEP.reach ? LV[s_row].name : "NOT YET"; T(nm, 5, 53, 1); if (s_row == PARK && KEEP.bestpark) snprintf(b, sizeof b, "%u", (unsigned)KEEP.bestpark); else if (s_row < PARK && KEEP.best[s_row]) clock_(b, KEEP.best[s_row], false); else b[0] = 0; T(b, 123 - Tw(b), 53, 1); } break;
    case LOOK: { const float t = in * .001f, p = .5f - .5f * cosf(fmodf(t / (8 + (L->gz - L->sz) * .12f), 1) * 2 * PI); aim_(V(L->sx + (L->gx - L->sx) * p, s_safe.y - R + (s_goaly - s_safe.y + R) * p, L->sz + 3 + (L->gz - L->sz - 3) * p), sinf(t * .5f) * .5f, 0, 0, 7.5f, 5.2f, .52f); scene_(false); box(0, 0, 128, 12, 0); snprintf(b, sizeof b, "%d", s_lv + 1); { const int w = Jw(L->name, 1), x = 64 - w / 2, n = Jw(b, 1); if (park_() || bowl_()) J(L->name, x, 0, 1, 1); else if (n + 8 + w <= 122) { J(b, 3, 0, 1, 1); J(L->name, x < n + 11 ? n + 11 : x, 0, 1, 1); } else { S(b, 1, 4, 1); J(L->name, 127 - w, 0, 1, 1); } } if (park_()) aim_(V(24, 0, 34), t * .35f, 0, 0, 21, 17, .66f), scene_(false), box(0, 0, 128, 12, 0), Jm(L->name, 0, 1, 1); talk_(g_nochip ? "I can't feel the tilt. Motion chip trouble!" : L->say); if (in > 1500 && in / 500 % 3 != 2) tag_("PRESS A", 64, 33, 2); } break;
    case STEADY: follow_(0); scene_(true); pane_(18, 1, 92, 25); Jm("HOLD IT STILL", 4, 1, 1); box(24, 17, 80, 5, 1); box(25, 18, 78, 3, 0); box(26, 19, (int)(76 * s_calm), 1, 1); if (!s_again && !bowl_()) help_(); if (bowl_()) { box(0, 52, 128, 12, 0); Sm("STEER TILL THE ARROWS END", 55, 1); lean_(27); } break;
    case PLAY: scene_(true); rush_(); hud_(); if (in < 700 && !s_time) big_("GO!", 4); else if (s_time < .7f) big_("GO!", 4); else if (s_wheelgo > 0) big_("RUN!", 2); else if (s_viewat && s_ms - s_viewat < 700) { snprintf(b, sizeof b, "ANGLE %d", KEEP.view); tag_(b, 64, 2, 2); } else if (s_say && s_ms - s_note < 1100) { const int w = Jw(s_say, 1); box(64 - w / 2 - 4, 10, w + 8, 14, 0); Jm(s_say, 11, 1, 1); } break;
    case PAUSE: { scene_(true); if (s_list) { pane_(6, 1, 116, 62); for (int i = 0; i < 6; i++) { star_(11, 6 + i * 9, KEEP.park >> i & 1); T(DARE[i], 22, 5 + i * 9, 1); } break; } pane_(20, 1, 88, 62); const char *const M[6] = { "KEEP ROLLING", "LEVEL THE TILT", park_() ? "SEE THE DARES" : bowl_() ? "SKIP IT" : "START AGAIN", "OPTIONS", "PICK A LEVEL", "POOM MENU" }; for (int i = 0; i < 6; i++) { if (i == s_row) box(24, 4 + i * 9, 80, 9, 1); T(M[i], 64 - Tw(M[i]) / 2, 5 + i * 9, i != s_row); }
#ifdef TEST_OPEN
        snprintf(b, sizeof b, "%d", g_fps); tag_(b, 3, 55, 0);      // pictures a second, test builds only
#endif
        } break;
    case MENU: case OPTS: case HOWTO: {
        cls(); if (s_st == MENU) { { const int w = Jw("HAMSTER BALL", 1), x = 58 - w / 2; J("HAMSTER BALL", x, 1, 1, 1); S("JR.", x + w + 4, 6, 1); } static const char *const M[4] = { "PLAY", "OPTIONS", "HOW TO PLAY", "QUIT" }; for (int i = 0; i < 4; i++) { const int y = 18 + i * 11; if (i == s_opt) box(44, y - 1, 78, 10, 1); T(M[i], 83 - Tw(M[i]) / 2, y + 1, i != s_opt); } VER_(3, 57); for (int j = 0; j < 24; j++) for (int i = 0; i < 26; i++) if ((s_ms / 260 & 1 ? H_BIG1 : H_BIG0)[j] >> i & 1) dot(9 + i, 26 + j, 1); }
        else if (s_st == OPTS) {
            Jm("OPTIONS", 1, 1, 1); const bool off = KEEP.sound & S_OFF; static const char *const N[4] = { "SOUND", "VOLUME", "LIGHTS", "DONE" }, *const LI[3] = { "BRIGHT", "SOFT", "OFF" }; for (int i = 0; i < 4; i++) {
                const int y = 17 + i * 11; const bool on = i == s_opt; if (on) box(4, y - 1, 120, 10, 1); if (i == 3) { T(N[i], 64 - Tw(N[i]) / 2, y + 1, !on); continue; } T(N[i], 9, y + 1, !on);
                if (i == 1) { const int v = vol_(); for (int k = 0; k < 5; k++) { const int h = 3 + k, x = 74 + k * 9; if (off || k >= v) box(x, y + 6, 7, 1, !on); else box(x, y + 7 - h, 7, h, !on); } }
                else { const char *t = i == 0 ? off ? "OFF" : "ON" : LI[KEEP.dim]; T(t, 95 - Tw(t) / 2, y + 1, !on); }
                if (on) { for (int k = 0; k < 3; k++) { line(69 - k, y + 4 - (2 - k), 69 - k, y + 4 + (2 - k), 0); line(120 + k, y + 4 - (2 - k), 120 + k, y + 4 + (2 - k), 0); } } } }
        else { Jm("HOW TO PLAY", 1, 1, 1); static const char *const H[6][2] = { { "TILT", "roll him around" }, { "HOLD A", "speed boost" }, { "HOLD B", "brake" }, { "HOLD BOTH", "the menu" }, { "UP / DOWN", "camera angle" }, { "< AND >", "turn camera" } }; for (int i = 0; i < 6; i++) { S(H[i][0], 3, 16 + i * 8, 1); T(H[i][1], 46, 15 + i * 8, 1); } }
    } break;
    case BOWLED: scene_(true); { const bool st = s_pins == 10; pane_(14, 3, 100, 30); if (st) snprintf(b, sizeof b, "STRIKE!"); else if (!s_pins) snprintf(b, sizeof b, "OH DEAR."); else snprintf(b, sizeof b, "%d PIN%s!", s_pins, s_pins == 1 ? "" : "S"); if (!st || in / 150 & 1) Jm(b, 7, 1, 1); snprintf(b, sizeof b, "BEST ROLL %d", KEEP.pins); T(b, 64 - Tw(b) / 2, 21, 1); if (in > 1200 && in / 500 % 3 != 2) tag_("PRESS A", 64, 55, 2); } break;
    case FELL: scene_(true); { static const char *const W[] = { "WHOOPS!", "AAAH!", "EEEEK!", "OH NO!", "WHEEE!" }; big_(W[s_falls % 5], 4); } break;
    case GOAL: c_scene(in, s_fly, L->look == DAY); if (in > C_OOPS) { const float k = (in - C_OOPS) * .001f, b_ = expf(-k * 7) * cosf(k * 20); big_("GOAL!", 2 - (int)(b_ * 24)); } break;
    case TALLY: {      // your time and your stars, next to your best
        cls(); pane_(0, 0, 128, 64); Jm(L->name, 3, 1, 1); T("TIME", 6, 17, 1); clock_(b, (int)(s_time * 10), true); T(b, 79 - Tw(b), 17, 1); S("BEST", 6, 26, 1); clock_(b, KEEP.best[s_lv], true); S(b, 79 - Sw(b), 26, 1);
        T("STARS", 6, 34, 1); snprintf(b, sizeof b, "%d/%d", s_got, s_seeds); T(b, 79 - Tw(b), 34, 1); S("BEST", 6, 43, 1); snprintf(b, sizeof b, "%d/%d", KEEP.most[s_lv], s_seeds); S(b, 79 - Sw(b), 43, 1);
        static const char *const G[] = { "GOAL", "ALL", "BIG ONE" }; for (int i = 0; i < 3; i++) { star_(84, 17 + i * 11, (int)in > 500 + i * 300 && s_new >> i & 1); S(G[i], 93, 18 + i * 11, 1); }
        const char *const news = s_newbest ? s_newmost && s_ms / 1600 & 1 ? "MOST STARS YET!" : "NEW BEST TIME!" : s_newmost ? "MOST STARS YET!" : NULL; if (news && in > 1500 && s_ms / 400 & 1) T(news, 64 - Tw(news) / 2, 53, 1); else if (!news || in <= 1500) T(L->yay, 64 - Tw(L->yay) / 2, 53, 1); } break;
    case END: { L = &LV[0]; const float t = in * .001f; aim_(V(0, 0, t * 4), 0, 0, sinf(t) * .2f, 5, 3, .4f); r_begin(SPACE); sky_(SPACE); r_finish(); int st = 0; for (int i = 0; i < 20; i++) { for (int k = 0; k < 3; k++) st += KEEP.star[i] >> k & 1; } for (int i = 0; i < 5; i++) hamster_(8 + i * 24, 47 - (int)(fabsf(sinf(t * 5 + i * .7f)) * 6), (int)(t * 5 + i) & 1 ? H_FRONT1 : H_FRONT0, false, true); box(8, 0, 112, 39, 0); Jm("YOU ARE A", 1, 1, 1); Jm("SUPER HAMSTER!", 12, 1, 1); snprintf(b, sizeof b, "%d/60 MEDALS", st); Sm(b, 25, 1); Sm(s_ms / 1400 & 1 ? "BY JAY CHUGSTEIN" : "THE STUNT PARK IS OPEN!", 33, 1); } break;
    }
}
void g_frame(uint32_t ms, uint8_t hit, uint8_t held)
{
    const int32_t since = (int32_t)(ms - s_ms); const float dt = clampf(since * .001f, 0, .08f); s_ms = a_now = ms; const uint32_t in = ms - s_in; if (s_boing > 0) s_boing -= dt;
#define AT(t) ((int32_t)in >= (int32_t)(t) && (int32_t)in - since < (int32_t)(t))      // exactly once, however long the frame took
#define STEPS(t) for (float left = dt; left > 0; left -= .01f) step_(left < .01f ? left : .01f, t)
    switch (s_st) {
    case TITLE: { const int32_t d = since; for (int i = 0; i < 7; i++) if (AT(330u + i * 110)) a_letter(i); if (AT(T_ROLL)) a_boing(); if (AT(T_ROLL + 420)) a_thud(6); if (AT(T_JR + 60)) a_squeak(); if (in >= T_HUNT && in < T_HUNT + T_LOOP) { const int32_t q = (int32_t)((in - T_HUNT) % T_LOOP); if (q >= 560 && q - d < 560) a_uhoh(); if (q >= 1120 && q - d < 1120) { a_chomp(); pop_(255, 60, 120); } } }
        if (s_ask) { if (hit & K_A) { a_yes(); g_leave = true; } else if (hit & K_B) { tick_(); s_ask = false; } break; }      // B on the title asks first
        if (hit & K_B) { tick_(); s_ask = true; } else if (hit & K_A) { a_yes(); s_opt = 0; go_(MENU); } break;
    case MENU: { const int w = s_opt; if (hit & K_U) s_opt = (s_opt + 3) % 4; if (hit & K_D) s_opt = (s_opt + 1) % 4; if (w != s_opt) tick_(); if (hit & K_B) { tick_(); go_(TITLE); } else if (hit & K_A) { a_yes(); if (s_opt == 0) { s_row = next_(); go_(PICK); } else if (s_opt == 1) { s_from = MENU; s_opt = 0; go_(OPTS); } else if (s_opt == 2) go_(HOWTO); else g_leave = true; } } break;
    case HOWTO: if (hit & (K_A | K_B)) { tick_(); go_(MENU); } break;
    case OPTS: {
        const int w = s_opt; if (hit & K_U) s_opt = (s_opt + 3) % 4; if (hit & K_D) s_opt = (s_opt + 1) % 4; if (w != s_opt) { tick_(); break; } const int way = hit & K_L ? -1 : hit & (K_R | K_A) ? 1 : 0; if (hit & K_B || (s_opt == 3 && hit & K_A)) { tick_(); g_save = true; if (s_from == PAUSE) { s_row = 3; go_(PAUSE); } else { s_opt = 1; go_(MENU); } break; } if (!way || s_opt == 3) break;
        if (s_opt == 0) { KEEP.sound ^= S_OFF; if (!(KEEP.sound & S_OFF)) a_yes(); } else if (s_opt == 1) { int v = vol_() + way; if (hit & K_A && v > 5) v = 1; v = v < 1 ? 1 : v > 5 ? 5 : v; KEEP.sound = v << 4; a_seed(3); } else { KEEP.dim = (KEEP.dim + 3 + way) % 3; tick_(); } g_save = true; } break;
    case PICK: { const int w = s_row; if (hit & K_L) s_row = (s_row + 21) % 22; if (hit & K_R) s_row = (s_row + 1) % 22; if (hit & K_D) s_row = s_row >= PARK ? s_row : s_row >= 15 ? PARK : s_row + 5; if (hit & K_U) s_row = s_row >= PARK ? 15 : s_row >= 5 ? s_row - 5 : s_row; if (w != s_row) tick_(); if (hit & K_B) { tick_(); load_(0); s_opt = 0; go_(MENU); } else if (hit & K_A) { if (s_row == BOWL ? KEEP.reach >= 5 : s_row <= KEEP.reach) { a_yes(); s_after = -1; enter_(s_row); } else a_no(); } } break;
    case LOOK: s_clk += dt; move_(); if (hit & K_B) { tick_(); s_row = s_lv; go_(PICK); } else if (hit & K_A) { a_yes(); s_clk = 0; move_(); put_(s_safe, 0); s_tx = s_ty = 0; s_resume = s_again = false; s_calm = 0; go_(STEADY); } break;
    case STEADY: if (hit & K_B) { if (s_resume) { s_resume = s_again = false; s_row = 0; go_(PAUSE); } else enter_(s_lv); break; } s_calm = clampf((g_still - .15f) / (s_again ? .5f : 1.1f), 0, 1); if (s_calm > in / 400.f) s_calm = in / 400.f; if (in > (s_again ? 3000 : 6000)) s_calm = 1; if (s_calm >= 1) { const bool back = s_resume; s_resume = false; if (back) { s_take = true; s_say = NULL; s_note = 0; go_(PLAY); if (s_again) say_(s_falls == 3 ? "SMALL TIPS!" : s_falls == KIND ? "CAREFUL PAWS!" : "AGAIN!"); s_again = false; a_go(); break; } s_take = true; s_tx = s_ty = 0; s_say = NULL; s_note = 0; go_(PLAY); a_go(); } break;
    case PLAY: { static float both; const bool two = (held & (K_A | K_B)) == (K_A | K_B); both = two ? both + dt : 0; if (both > .45f) { both = 0; tick_(); s_row = 0; s_list = false; s_push = 0; go_(PAUSE); if (s_viewed) { s_viewed = false; g_save = true; } if (park_() && (uint32_t)s_pts > KEEP.bestpark) { KEEP.bestpark = s_pts; g_save = true; } break; } }
        { const bool two = (held & (K_A | K_B)) == (K_A | K_B); const float was = s_push, v = sqrtf(B.v.x * B.v.x + B.v.z * B.v.z); s_push = two || (bowl_() && B.p.z > 32) ? 0 : held & K_A ? 1 : held & K_B ? -1 : 0; if (s_push > 0 && was <= 0) { a_boost(); pop_(255, 110, 0); if (B.ground) burst_(V(B.p.x, B.p.y - R + .1f, B.p.z), 6, 3); } if (s_push < 0 && was >= 0 && v > 3) a_skid(v); }
        s_hand = held & K_L ? -1 : held & K_R ? 1 : 0; if (s_hand != 0) s_auto = -.6f; if (held & (K_U | K_D)) { s_turnv += dt * 32; while (s_turnv >= 1) { s_turnv -= 1; const int v = KEEP.view + ((held & K_U) ? 1 : -1); KEEP.view = v < 20 ? 20 : v > 70 ? 70 : v; } s_viewat = ms; s_viewed = true; }
        if (s_combo && ms - s_comboat > 3500) s_combo = 0; if (park_() && B.p.y < -1) { B.p.y = 3; B.v = V(0, 0, 0); } if (park_() && s_pts >= 50000) done_(5);
        { const v3 o = B.p; if (bowl_()) { const bool mine = B.p.z < 32; STEPS(mine); for (float left = dt; left > 0; left -= .01f) pins_(left < .01f ? left : .01f); } else STEPS(true); s_time += dt; follow_(dt); pickup_(); const float gz = L->gz; if (gz) {      // he breathes in when you get close, so near enough is good enough
                const float x = L->gx - B.p.x, z = gz - B.p.z; if (z > -.5f && z < 5 && fabsf(x) < 5) { const float k = (6 - (z < 0 ? 0 : z)) * 2.2f * dt; B.v.x += clampf(x, -1.5f, 1.5f) * k; if (B.v.z < 7) B.v.z += k; } }
            const bool over = (o.z <= gz) != (B.p.z <= gz); if (gz && B.p.y > s_goaly - .3f && B.p.y < s_goaly + 6.5f && ((over && fabsf(B.p.x - L->gx) < 3.9f) || (fabsf(B.p.z - gz) < 1.1f && fabsf(B.p.x - L->gx) < 2.6f))) { s_fly = clampf((B.p.x - L->gx) * .5f, -1, 1); s_wheelgo = 0; s_push = 0; go_(GOAL); break; } }
        if (bowl_()) {
            const float sp = fabsf(B.v.x) + fabsf(B.v.z); if (!s_gut && !s_first && B.p.y < 0 && B.p.z < 60 && (B.p.x < 11 || B.p.x > 17)) { s_gut = true; say_("GUTTER BALL!"); a_gutter(); pop_(80, 0, 255); } s_idle = B.p.z > 30 && sp < .6f ? s_idle + dt : 0;
            if (B.p.y < -6 || s_idle > 2 || (s_first && ms - s_first > 3800) || (B.p.z > 62 && !s_first && B.p.y < -.8f)) { s_new = 0; if (s_pins == 10) { add_(5000); a_strike(); pop_(255, 255, 0); } else if (s_pins > 6) { a_cheer(); a_yes(); } else if (!s_pins) a_burp(); if (s_pins > KEEP.pins) KEEP.pins = s_pins; g_save = true; s_push = 0; go_(BOWLED); }
        } else if (!park_()) { float fl = 99; for (int i = 0; i < L->ns; i++) { const slab_t *a = &L->s[i]; const float dz = fmaxf(fmaxf(a->z0 - B.p.z, B.p.z - a->z1), 0); if (dz < 14) { const float t = Q(a->h0 < a->h1 ? a->h0 : a->h1); if (t < fl) fl = t; } } if (B.p.y < fl - 1.2f || fl > 90) { s_falls++; s_push = 0; s_combo = 0; go_(FELL); a_fall(); } } break;
    case FELL: STEPS(false); follow_(dt); if (AT(700)) a_splat(); if (in > 820) { put_(s_safe, 0); s_tx = s_ty = 0; s_resume = s_again = true; s_calm = 0; go_(STEADY); } break;      // back he goes, and it levels to however you're holding it now
    case PAUSE: { if (s_list) { if (hit & (K_A | K_B)) { s_list = false; tick_(); } break; } const int w = s_row; if (hit & K_U) s_row = (s_row + 5) % 6; if (hit & K_D) s_row = (s_row + 1) % 6; if (w != s_row) tick_(); if (in < 250) break; if (hit & K_B) { tick_(); go_(PLAY); } else if (hit & K_A) { a_yes(); if (s_row == 0) go_(PLAY); else if (s_row == 1) { s_resume = true; s_again = false; s_calm = 0; go_(STEADY); } else if (s_row == 2) { if (park_()) s_list = true; else if (bowl_()) { if (s_after == PARK) go_(END); else if (s_after >= 0) enter_(s_after); else { s_row = BOWL; go_(PICK); } } else enter_(s_lv); } else if (s_row == 3) { s_from = PAUSE; s_opt = 0; go_(OPTS); } else if (s_row == 4) { s_row = s_lv; go_(PICK); } else g_leave = true; } } break;
    case GOAL: {      // the close-up. cheeks.h draws it, this makes the noises
        B.v = V(0, 0, 0); if (AT(C_SHUT)) { a_chomp(); pop_(255, 60, 120); } for (int i = 0; i < 4; i++) if (AT(C_CHEW + 100 + (uint32_t)i * 315)) a_munch(i & 1); if (AT(C_WIDE)) a_uhoh(); if (AT(C_WIDE + 170)) a_swell(C_SPIT - C_WIDE - 190); if (AT(C_SPIT)) { a_spit(); pop_(255, 255, 0); } if (AT(C_SPLAT)) { a_glass(); pop_(255, 255, 255); } if (AT(C_SPLAT + 230)) a_slide(C_SLIP - C_SPLAT - 230); if (AT(C_SLIP)) a_drop(); if (AT(C_OOPS)) { a_goal(); a_cheer(); pop_(0, 255, 120); } if (AT(C_BURP)) a_burp(); if (AT(C_OOPS + 950)) a_oops();
        if (AT(C_SHUT)) {      // in his mouth, so it counts. kept right now, in case the POOM's switched off in the middle of all this
            const int tm = s_time > 6500 ? 65000 : s_time < .1f ? 1 : (int)(s_time * 10); uint16_t *const best = &KEEP.best[s_lv]; uint8_t *const most = &KEEP.most[s_lv]; s_newbest = *best && tm < *best; s_newmost = *best && s_got > *most; if (!*best || tm < *best) *best = tm; if (s_got > *most) *most = s_got;
            s_new = 1 | (s_got == s_seeds) << 1 | s_flgot << 2; KEEP.star[s_lv] |= s_new; if (KEEP.reach < s_lv + 1) KEEP.reach = s_lv + 1; g_save = true; s_viewed = false; }
        if (in > C_END || (in > 500 && (hit & K_A))) go_(TALLY); } break;
    case TALLY: for (int i = 0, n = 0; i < 3; i++) if (s_new >> i & 1) { if (AT(500 + i * 300)) { a_star(n); pop_(255, 220, 0); } n++; } if (AT(1500) && (s_newbest || s_newmost)) a_allseeds();
        if (hit & K_A) { if (in < 1400) { s_in = ms - 1500; break; } a_yes(); if (s_lv % 5 == 4) { s_after = s_lv + 1; enter_(BOWL); } else enter_(s_lv + 1); } else if (hit & K_B) { tick_(); s_row = s_lv; go_(PICK); } break;
    case BOWLED: for (float left = dt; left > 0; left -= .01f) pins_(left < .01f ? left : .01f); if (in > 900 && (hit & (K_A | K_B))) { a_yes(); if (s_after == PARK) { go_(END); a_allseeds(); a_cheer(); } else if (s_after >= 0) enter_(s_after); else { s_row = BOWL; go_(PICK); } } break;
    case END: if (in > 1500 && (hit & (K_A | K_B))) { s_row = PARK; load_(0); go_(PICK); } break;
    }
    bits_(dt); draw_(); lights_();
}
#ifdef HOST
void g_peek(float *o) { o[0] = B.p.x; o[1] = B.p.y; o[2] = B.p.z; o[3] = B.v.x; o[4] = B.v.z; o[5] = s_yaw; o[6] = s_st; o[7] = s_time; o[8] = s_falls; o[9] = s_got; o[10] = s_seeds; o[11] = s_flgot; o[12] = s_lv; o[13] = s_clk; o[14] = B.p.y - R - s_camy; }
const level_t *g_lv(void) { return L; } void g_jump(int n) { KEEP.reach = PARK; enter_(n); } v3 g_slab(int s) { const slab_t *a = &L->s[s]; return V((a->x0 + a->x1) * .5f + s_off[s].x, s_off[s].y, (a->z0 + a->z1) * .5f + s_off[s].z); } v3 g_blk(int i) { return s_blk[i]; } float g_ang(int i) { return s_ang[i]; }
#endif
