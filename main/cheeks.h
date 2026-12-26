// Mr. Cheeks, close up. He catches the ball, rolls it from cheek to cheek, swells right up, and spits it at the screen. By Jay Chugstein. MIT License.
// Nothing here is a saved picture: every frame is drawn from a handful of soft shapes, so he can stretch, wobble and squash smoothly.
#pragma once
#include "gfx.h"
#include <math.h>
#include <string.h>
enum { C_SHUT = 430, C_CHEW = 660, C_WIDE = 1920, C_SPIT = 2440, C_SPLAT = 2690, C_SLIP = 3190, C_GONE = 3560, C_BURP = 3640, C_OOPS = 4150, C_END = 5500 };
#include <stdlib.h>
static float c_cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float c_to(float t, float a, float b) { const float k = c_cl((t - a) / (b - a), 0, 1); return k * k * (3 - 2 * k); }      // eases from 0 to 1
static float c_wob(float t, float a, float size, float fast, float fade) { return t < a ? 0 : size * expf(-(t - a) * fade) * cosf((t - a) * fast); }      // a jelly wobble that dies away
static void c_ell(float cx, float cy, float rx, float ry, int c)
{
    if (rx < .5f || ry < .5f) return; int y0 = (int)ceilf(cy - ry - .5f), y1 = (int)floorf(cy + ry - .5f); if (y0 < 0) y0 = 0; if (y1 > 63) y1 = 63; const float k = 1 / (ry * ry);
    for (int y = y0; y <= y1; y++) { const float d = y + .5f - cy, w = 1 - d * d * k; if (w <= 0) continue; const float h = rx * sqrtf(w); int a = (int)ceilf(cx - h - .5f), b = (int)floorf(cx + h - .5f); if (a < 0) a = 0; if (b > 127) b = 127; for (; a <= b; a++) dot(a, y, c); }
}
static void c_blob(float cx, float cy, float rx, float ry) { c_ell(cx, cy, rx + 1.6f, ry + 1.6f, 0); c_ell(cx, cy, rx, ry, 1); }
static void c_pen(float x, float y, int t, int c) { const int a = (int)floorf(x), b = (int)floorf(y); for (int j = 0; j < t; j++) for (int i = 0; i < t; i++) dot(a + i, b + j, c); }
static void c_arc(float cx, float cy, float rx, float ry, float a, float b, int t, int c) { const int n = 6 + (int)((rx + ry) * fabsf(b - a) * .7f); for (int i = 0; i <= n; i++) { const float q = a + (b - a) * i / n; c_pen(cx + cosf(q) * rx - (t > 1) * .5f, cy + sinf(q) * ry - (t > 1) * .5f, t, c); } }
static void c_line(float x0, float y0, float x1, float y1, int t, int c) { const float l = fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)); const int n = 1 + (int)l; for (int i = 0; i <= n; i++) c_pen(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, t, c); }
// him, in his ball. r is how big. wide squashes him flat. look: 0 fine, 1 squashed on the glass, 2 dizzy
static void c_pal(float x, float y, float r, float wide, int look, float t)
{
    const float X = r * (1 + wide), Y = r * (1 - wide * .8f); const int th = r > 11 ? 2 : 1; c_ell(x, y, X + 1.5f, Y + 1.5f, 0); c_ell(x, y, X, Y, 1); c_ell(x, y, X - th, Y - th, 0);
    for (int s = -1; s < 2; s += 2) { c_ell(x + s * X * .42f, y - Y * .5f, X * .2f, Y * .2f, 1); if (r > 12) c_ell(x + s * X * .42f, y - Y * .5f, X * .09f, Y * .1f, 0); }
    const float fat = look == 1 ? 1.1f : 1; c_ell(x, y - Y * .05f, X * .56f * fat, Y * .53f, 1); c_ell(x, y + Y * .2f, X * .72f * fat, Y * .4f, 1); c_ell(x, y + Y * .46f, X * .56f, Y * .34f, 1); if (r < 6) return;
    for (int s = -1; s < 2; s += 2) {
        const float ex = x + s * X * .29f, ey = y - Y * .1f, e = r * .13f;
        if (look == 1 && r > 11) { c_line(ex + s * e * 1.2f, ey - e, ex - s * e, ey, 2, 0); c_line(ex + s * e * 1.2f, ey + e, ex - s * e, ey, 2, 0); }
        else if (look == 2 && r > 11) { for (int i = 0; i < 40; i++) { const float a = t * 14 * s + i * .27f, q = e * 1.7f * i / 39; c_pen(ex + cosf(a) * q, ey + sinf(a) * q, 1, 0); } }
        else { c_ell(ex, ey, e < 1 ? 1 : e, e < 1 ? 1 : e * 1.15f, 0); if (r > 14) c_ell(ex + e * .3f, ey - e * .4f, e * .4f, e * .4f, 1); }
        if (r > 14) { const float px = x + s * X * .62f, py = y + Y * (look == 1 ? .24f : .42f), p = r * .15f; c_ell(px, py, p + 1.3f, p + 1.3f, 0); c_ell(px, py, p, p, 1); if (look == 1) { c_ell(px, py + p * .3f, p * .42f, p * .36f, 0); for (int k = -1; k < 2; k++) c_pen(px + k * p * .55f, py - p * .5f, 1, 0); } }      // paws, pressed on the glass
    }
    c_ell(x, y + Y * .05f, r * .08f + .4f, r * .055f + .4f, 0); if (look == 1) c_ell(x, y + Y * .27f, r * .15f, r * .12f, 0); else if (r > 11) { c_arc(x - r * .09f, y + Y * .13f, r * .09f, r * .1f, 0, PI, 1, 0); c_arc(x + r * .09f, y + Y * .13f, r * .09f, r * .1f, 0, PI, 1, 0); }
}
// side: which way he came in from. day: the sky's white
static void c_scene(uint32_t in, float side, bool day)
{
    const float ms = in, t = ms * .001f; cls(); if (day) box(0, 0, 128, 64, 1);
    // ---- how he's feeling
    float sq = c_wob(t, C_SHUT * .001f, .2f, 26, 7) + c_wob(t, C_SPIT * .001f, -.24f, 21, 5) + c_wob(t, C_BURP * .001f, -.1f, 24, 6) + .012f * sinf(t * 5), L = 0, Rr = 0, lookx = 0, looky = 0, shx = 0, shy = 0, jaw = 0, open = 0; const float pan = c_to(ms, C_OOPS - 60, C_OOPS + 240) * 19;
    if (ms < C_SHUT) { open = 1 - c_to(ms, C_SHUT - 90, C_SHUT); sq -= .07f * open; looky = 2; }
    const bool chew = ms >= C_CHEW && ms < C_WIDE; if (ms >= C_SHUT && ms < C_CHEW) { const float k = c_to(ms, C_SHUT, C_CHEW); L = Rr = 4 * k; }
    if (chew) { const float q = (ms - C_CHEW) / 315, p = sinf(q * PI), a = p < 0 ? -p : p, big = 13 * sqrtf(a) + sinf(t * 34) * .8f; L = 3 + (p < 0 ? big : -a * 3); Rr = 3 + (p > 0 ? big : -a * 3); lookx = p * 2.6f; looky = 1; shx = p * 2; jaw = fabsf(cosf(q * PI)) * 1.6f; sq += .035f * cosf(q * 2 * PI); }
    if (ms >= C_WIDE && ms < C_SPIT) { const float k = c_to(ms, C_WIDE + 130, C_SPIT - 40), m = k * k; L = Rr = 3 + 16 * k; shx = sinf(t * 71) * 2.6f * m; shy = sinf(t * 57) * 1.6f * m; sq += .1f * m; }
    if (ms >= C_SPIT) { const float k = 1 - c_to(ms, C_SPIT, C_SPIT + 70); L = Rr = 19 * k; }
    const float burp = ms >= C_BURP && ms < C_OOPS ? 1 - c_to(ms, C_OOPS - 90, C_OOPS) : 0, oops = c_to(ms, C_OOPS + 20, C_OOPS + 220); if (burp > 0) { shx = sinf(t * 80) * 1.2f; L = Rr = 2; } if (oops > 0) { lookx = 2.4f * sinf((ms - C_OOPS) * .0062f); L = Rr = 3 * oops; }
    const float sx = 1 + sq, sy = 1 - sq, ox = 64 + shx, oy = 72 + shy + pan;      // everything squashes from the ground up
    #define PX(x) (ox + (x) * sx)
    #define PY(y) (oy - (y) * sy)
    // ---- fast lines while he winds up and lets go
    if (ms >= C_WIDE + 200 && ms < C_SPLAT) for (int i = 0; i < 20; i++) { const float a = i * .314f + .1f, r0 = 60 + ((i * 37 + (int)(ms / 40) * 11) % 14); c_line(64 + cosf(a) * r0, 36 + sinf(a) * r0 * .62f, 64 + cosf(a) * 90, 36 + sinf(a) * 90 * .62f, i & 1 ? 1 : 2, !day); }
    // ---- his head
    const float ew = (L + Rr) * .12f; for (int s = -1; s < 2; s += 2) { const float fl = chew ? sinf(t * 20 + s) * .8f : 0; c_blob(PX(s * (25 + ew)), PY(61 + fl), 10 * sx, 10 * sy); } c_blob(PX(0), PY(33), 34 * sx, 30 * sy);
    const float up = 1 + sq * .5f; c_blob(PX(-21 - L * .75f), PY(20 + L * .22f), (20 + L * .5f) * up, (18 + L * .5f) * sy); c_blob(PX(21 + Rr * .75f), PY(20 + Rr * .22f), (20 + Rr * .5f) * up, (18 + Rr * .5f) * sy);
    c_ell(PX(0), PY(33), 34 * sx, 30 * sy, 1); c_ell(PX(-21 - L * .75f), PY(20 + L * .22f), (20 + L * .5f) * up, (18 + L * .5f) * sy, 1); c_ell(PX(21 + Rr * .75f), PY(20 + Rr * .22f), (20 + Rr * .5f) * up, (18 + Rr * .5f) * sy, 1); c_ell(PX(0), PY(4), 40 * sx, 14 * sy, 1);
    for (int s = -1; s < 2; s += 2) { const float fl = chew ? sinf(t * 20 + s) * .8f : 0; c_ell(PX(s * (25.5f + ew)), PY(61.5f + fl), 5 * sx, 5 * sy, 0); }
    // ---- the lump: you can see the ball going round in there
    for (int s = -1; s < 2; s += 2) { const float b = s < 0 ? L : Rr; if (b < 7 || ms >= C_SPIT) continue; const float x = PX(s * (24 + b * .95f)), y = PY(21 + b * .2f), r = 5.5f + b * .42f; if (s < 0) c_arc(x, y, r, r, -.9f, 1.0f, 2, 0); else c_arc(x, y, r, r, PI - 1.0f, PI + .9f, 2, 0); if (chew) { c_arc(x, y, r * .62f, r * .62f, s < 0 ? 2.5f : -.6f, s < 0 ? 3.7f : .6f, 1, 0); } }
    // ---- eyes
    for (int s = -1; s < 2; s += 2) {
        const float x = PX(s * 15.5f) + lookx * .5f, y = PY(45) + looky * .4f; const bool ouch = (ms >= C_SHUT && ms < C_CHEW - 40) || (ms >= C_SPIT && ms < C_SPLAT + 260), wide = (ms >= C_WIDE && ms < C_SPIT) || burp > 0;
        if (ouch) { c_line(x + s * 5, y - 4, x - s * 4, y, 2, 0); c_line(x + s * 5, y + 4, x - s * 4, y, 2, 0); }
        else if (wide) { const float g = burp > 0 ? 1 : c_to(ms, C_WIDE, C_WIDE + 110), r = 5 + 3.2f * g; c_ell(x, y, r + 1.6f, r + 2, 0); c_ell(x, y, r, r + .4f, 1); c_ell(x + sinf(t * 90 + s) * (ms < C_SPIT ? c_to(ms, C_WIDE + 200, C_SPIT) * 1.4f : 0), y, 1.8f, 1.8f, 0); }
        else if ((chew && ms < C_CHEW + 640) || (ms >= C_SPLAT + 260 && ms < C_BURP)) c_arc(x, y + 3, 5.4f, 5, PI, 2 * PI, 2, 0);      // happy
        else { c_ell(x + lookx, y, 5.2f, 6.2f, 0); c_ell(x + lookx * 1.7f + 1.6f, y - 2.4f + looky * .5f, 1.9f, 2, 1); }
    }
    if (oops > 0) for (int s = -1; s < 2; s += 2) for (int k = 0; k < 3; k++) c_line(PX(s * 27 + k * 3 - 2), PY(35), PX(s * 27 + k * 3 - 4), PY(32), 1, 0);      // a blush
    // ---- nose and mouth
    const float nx = PX(shx * .3f), ny = PY(38); c_ell(nx, ny, 3.6f, 2.5f, 0);
    if (open > 0 || burp > 0) {
        const float o = open > 0 ? open : burp, w = 19 * (open > 0 ? .55f + .45f * o : .62f) * sx, top = ny + 4, h = (open > 0 ? 31 : 19) * o + 1, cy = top + h * .5f; c_ell(nx, cy, w, h * .5f + 2, 0);
        if (h > 9) c_ell(nx, cy + h * (burp > 0 ? .2f : .42f), w * (burp > 0 ? .48f : .6f), h * .2f, 1); if (burp > 0) for (int s = -1; s < 2; s += 2) for (int k = -1; k < 2; k++) { const float a = k * .42f, q = 42 + ((int)(ms / 45) % 3) * 4; c_line(64 + s * cosf(a) * q, cy - 2 + sinf(a) * q * .6f, 64 + s * cosf(a) * (q + 11), cy - 2 + sinf(a) * (q + 11) * .6f, 2, day ? 0 : 1); }
        if (ms < C_SHUT) { const float k = c_cl(ms / 330, 0, 1), e = 1 - (1 - k) * (1 - k); c_pal(64 + side * (1 - e) * 30, 63 - 17 * e - sinf(k * PI) * 7, 16 - 8.5f * e, 0, 0, t); }      // in he goes
        c_line(nx, top - 1, nx, top + 1, 1, 0); for (int s = -1; s < 2; s += 2) { c_ell(nx + s * 3.6f, top + 3.4f, 4.4f, 5.6f, 0); c_ell(nx + s * 3.6f, top + 3, 3.1f, 4.8f, 1); }      // two big front teeth, over the ball
    } else if (ms >= C_SPIT && ms < C_SPLAT + 260) { const float r = 7.5f * (1 - .45f * c_to(ms, C_SPIT, C_SPLAT)); c_ell(nx, ny + 12, r, r * 1.2f, 0); }
    else if (ms >= C_WIDE && ms < C_SPIT) { for (int k = 0; k < 13; k++) c_pen(nx - 6 + k, ny + 9 + 1.5f * sinf(k * 1.6f + t * 40), 2, 0); }      // lips squeezed tight
    else { const float mx = nx + shx * .8f, my = ny + 6 + jaw; c_line(nx, ny + 2, mx, my, 1, 0); for (int s = -1; s < 2; s += 2) c_arc(mx + s * 5, my, 5, 4.4f + jaw * .6f, s < 0 ? 0 : 0, PI, 2, 0); }
    if (ms >= C_SHUT && ms < C_SHUT + 170) { const float q = 38 + (ms - C_SHUT) * .13f; for (int s = -1; s < 2; s += 2) for (int k = -1; k < 2; k++) { const float a = k * .4f; c_line(64 + s * cosf(a) * q, 50 + sinf(a) * q, 64 + s * cosf(a) * (q + 8), 50 + sinf(a) * (q + 8), 2, day ? 0 : 1); } }      // CHOMP
    if (oops > 0) for (int s = -1; s < 2; s += 2) { const float px = nx + s * (30 - 23.5f * oops), py = ny + 30 - 21 * oops; c_blob(px, py, 7, 5.6f); for (int k = -1; k < 2; k++) c_line(px + k * 3, py - 5, px + k * 3, py - 2, 1, 0); }      // oops. paws over his mouth
    // ---- and out he comes, right at you
    if (ms >= C_SPIT && ms < C_GONE) {
        if (ms < C_SPLAT) { const float k = (ms - C_SPIT) / (C_SPLAT - C_SPIT), e = k * k; for (int i = 1; i < 4; i++) { const float q = k - i * .13f; if (q > 0) c_arc(64, 52 - 20 * q * q, 5 + 25 * q * q, 5 + 25 * q * q, 0, 2 * PI, 1, i & 1); } c_pal(64, 52 - 20 * e, 5 + 25 * e, -.08f, 0, t); }
        else { const float s_ = (ms - C_SPLAT) * .001f, slow = c_to(ms, C_SPLAT + 220, C_SLIP) * 6, f = ms > C_SLIP ? (ms - C_SLIP) * .001f : 0, wide = .17f * expf(-s_ * 7) * cosf(s_ * 30) + .06f * (1 - c_to(ms, C_SLIP, C_SLIP + 90)), y = 32 + slow + f * f * 720 + f * 20;
            if (s_ < .2f) for (int i = 0; i < 14; i++) { const float a = i * .449f, q = 38 + s_ * 120; c_line(64 + cosf(a) * q * 1.25f, 32 + sinf(a) * q * .85f, 64 + cosf(a) * (q + 13) * 1.25f, 32 + sinf(a) * (q + 13) * .85f, 2, day ? 0 : 1); }
            c_pal(64, y, 28, wide, ms < C_SLIP ? 1 : 2, t); }
    }
    // ---- GOAL, and paper everywhere
    if (ms > C_OOPS) {
        const float g = (ms - C_OOPS) * .001f; for (int i = 0; i < 34; i++) { const float h = (i * 53 % 128), v = 22 + i * 29 % 23, y = g * v - 8 - (i * 17 % 34), x = h + sinf(g * 3 + i) * 5; if (y < 0 || y > 63) continue; const int X = (int)x, Y = (int)y, w = 1 + ((int)(g * 9 + i) & 1); for (int b = 0; b < 2; b++) for (int a = 0; a < w; a++) { const int q = X + a, z = Y + b; if (q >= 0 && q < 128 && z < 64) dot(q, z, !(fb[(z >> 3) * 128 + q] >> (z & 7) & 1)); } }
    }
    #undef PX
    #undef PY
}
// ---------------------------------------------------------------- the title: he rolls in, his name jumps up behind him, and now and then somebody gets hungry
enum { T_ROLL = 1300, T_JR = 1500, T_HUNT = 6500, T_LOOP = 11000 };
static void c_face(float x, float y, float k, float open, float look, bool shut)      // Mr. Cheeks, small
{
    for (int s = -1; s < 2; s += 2) { c_blob(x + s * 24 * k, y - 27 * k, 10 * k, 10 * k); c_ell(x + s * 24 * k, y - 27 * k, 5 * k, 5 * k, 0); } c_blob(x, y, 33 * k, 29 * k); for (int s = -1; s < 2; s += 2) c_blob(x + s * 20 * k, y + 13 * k, 20 * k, 17 * k); c_ell(x, y, 33 * k, 29 * k, 1); c_ell(x, y + 14 * k, 34 * k, 16 * k, 1);
    for (int s = -1; s < 2; s += 2) { const float ex = x + s * 14 * k + look, ey = y - 11 * k; if (shut) c_arc(ex, ey + 1, 6 * k, 5 * k, PI, 2 * PI, 1, 0); else { c_ell(ex, ey, 5.4f * k, 6.4f * k, 0); c_pen(ex + look * .5f, ey - 2, 1, 1); } } c_ell(x + look, y - 3 * k, 4 * k, 2.8f * k, 0);
    if (open > .1f) { c_ell(x + look, y + (4 + 10 * open) * k, 17 * k, 13 * open * k, 0); for (int s = -1; s < 2; s += 2) c_ell(x + look + s * 4 * k, y + 5 * k, 3.4f * k, 5 * k, 1); } else for (int s = -1; s < 2; s += 2) c_arc(x + look + s * 4.5f * k, y + 3 * k, 4.5f * k, 4.5f * k, 0, PI, 1, 0);
}
static float c_hill(float x) { const float d = (x - 64) / 64; return 56.5f + 3 * d * d; }
static float c_titleball(uint32_t in, float *hop)      // where he is on the screen, and how high off the ground
{
    const float ms = in, q = in < T_HUNT ? 0 : (float)((in - T_HUNT) % T_LOOP); float x = -20 + 126 * (1 - (1 - c_cl(ms / T_ROLL, 0, 1)) * (1 - c_cl(ms / T_ROLL, 0, 1))); *hop = 0;
    if (in >= T_ROLL && in < T_ROLL + 420) *hop = 9 * sinf((ms - T_ROLL) / 420 * PI);
    if (in >= T_HUNT && q < 3600) { x -= 25 * (c_to(q, 1000, 1330) - c_to(q, 2500, 3300)); if (q > 960 && q < 1360) *hop = 12 * sinf((q - 960) / 400 * PI); } return x;
}
static void c_title(uint32_t in)
{
    const float ms = in, t = ms * .001f, roll = t * 26 + 90 * (1 - expf(-t * 2)); cls(); float hop; const float x = c_titleball(in, &hop), q = in < T_HUNT ? -1 : (float)((in - T_HUNT) % T_LOOP);
    for (int i = 0; i < 34; i++) { const int far = 1 + i % 3, X = 127 - ((int)(roll * far * .16f) + i * 47) % 128, Y = i * 29 % 52; dot(X, Y, 1); if (i % 11 == 0) { dot(X + 1, Y, 1); dot(X, Y + 1, 1); dot(X + 1, Y + 1, 1); } }
    if (q >= 0 && q < 3000) { const float up = c_to(q, 150, 520) - c_to(q, 2050, 2700), snap = q > 760 && q < 1180 ? 1 - c_to(q, 1090, 1170) : 0, lunge = c_to(q, 900, 1120) * 7 * (1 - c_to(q, 1300, 1700)); c_face(146 - 26 * up - lunge, 46 + (q > 1180 && q < 1330 ? 1 : 0), .62f, snap * c_to(q, 760, 880), -2.2f, q > 1160 && q < 1500); }
    // ---- the ground, rolling by underneath
    for (int X = 0; X < 128; X++) { const float h = c_hill(X + .5f); const int y0 = (int)h; for (int y = y0 - 1; y < 64; y++) { const int d = y - y0; if (y < 0) continue; if (d < 1) { dot(X, y, d == 0); continue; } const int row = d < 4 ? 0 : 1; const float w = row ? 11 : 8, u = ((X - 64) * (row ? 1.f : 1.12f) + roll * (row ? 1.3f : 1.15f)) / w; dot(X, y, ((int)floorf(u) + row) & 1 ? 1 : (X + y) & 1); } }
    // ---- the name. each letter jumps up as he rolls past, and now and then they do a wave
    static const struct { const char *t; int x, y, k; } W[3] = { { "SUPER", 3, -1, 1 }, { "HAMSTER", 2, 10, 2 }, { "BALL", 2, 32, 2 } };
    for (int pass = 0; pass < 2; pass++) for (int w = 0; w < 3; w++) for (int i = 0; W[w].t[i]; i++) {
        char a[9] = {0}; memcpy(a, W[w].t, i); int X = W[w].x + (i ? Jw(a, W[w].k) + W[w].k + (W[w].k == 2 ? i : 0) : 0); a[0] = W[w].t[i]; a[1] = 0; const float mid = X + 7, at = T_ROLL * (1 - sqrtf(1 - c_cl((mid + 20) / 126, 0, .985f))) + w * 40, s = ms - at; if (s < 0) continue;
        float up = s < 700 ? 40 * expf(-s * .0075f) * cosf(s * .0165f) : 0; { const float wave = fmodf(ms, 3400) - 2200 - mid * 5; if (ms > 3000 && wave > 0 && wave < 300) up -= 2.6f * sinf(wave / 300 * PI); } const int Y = W[w].y + (int)lroundf(up), k = W[w].k; 
        if (!pass) { for (int v = -1; v < 2; v++) for (int u = -1; u < 2; u++) J(a, X + u, Y + v, 0, k); } else J(a, X, Y, 1, k); }
    { const float g = fmodf(ms, 5200) - 3400; if (ms > 3400 && g > 0 && g < 700) for (int y = 11; y < 53; y++) { const int X = (int)(g * .24f) - 20 + (52 - y) / 2; for (int a = 0; a < 5; a++) if (a != 3 && X + a >= 0 && X + a < 118) dot(X + a, y, 0); } }      // a shine, sweeping over it
    if (in > T_JR) { const float s = ms - T_JR, up = 14 * expf(-s * .007f) * cosf(s * .018f); const int Y = 42 - (int)up; for (int v = -1; v < 2; v++) for (int u = -1; u < 2; u++) J("Jr.", 68 + u, Y + v, 0, 1); J("Jr.", 68, Y, 1, 1); }
    // ---- and him
    const bool scared = q > 560 && q < 1500, blink = fmodf(ms, 2700) < 110; const float r = 15.5f, y = c_hill(x) - r - .3f - hop - fabsf(sinf(roll * .2f)) * .9f, land = in > T_ROLL + 420 ? .16f * expf(-(ms - T_ROLL - 420) * .009f) * cosf((ms - T_ROLL - 420) * .03f) : 0;
    c_ell(x, y, r * (1 + land) + 1.6f, r * (1 - land) + 1.6f, 0); c_ell(x, y, r * (1 + land), r * (1 - land), 1); c_ell(x, y, r * (1 + land) - 1.4f, r * (1 - land) - 1.4f, 0); for (int i = 0; i < 3; i++) { const float a = roll * .07f + i * 2.094f; c_arc(x, y, r - .8f, r - .8f, a, a + .16f, 2, 0); }      // chinks of light on the ball, so you can see it turn
    { const uint32_t *h = (int)(roll * .1f) & 1 ? H_BIG1 : H_BIG0; const int X = (int)lroundf(x) - 13, Y = (int)lroundf(y + land * 14) - 11; for (int j = 0; j < 24; j++) for (int i = 0; i < 26; i++) if (h[j] >> i & 1) dot(X + i, Y + j, 1);
      for (int s = 0; s < 2 && (scared || blink); s++) { const int ex = X + (s ? 16 : 7), ey = Y + 8; box(ex, ey, 3, 3, 1); if (blink && !scared) box(ex, ey + 1, 3, 1, 0); else { box(ex - 1, ey - 2, 5, 6, 0); box(ex, ey - 1, 3, 4, 1); dot(ex + 2, ey + 1, 0); } } if (scared) { box(X + 9, Y + 12, 8, 3, 1); box(X + 12, Y + 13, 3, 3, 0); } }
    if (scared && q < 1000) { for (int k = -1; k < 2; k++) c_line(x + k * 7, y - 19 + abs(k) * 2, x + k * 10, y - 24 + abs(k) * 3, 2, 1); }
}
