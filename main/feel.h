// Which way is down, and how far that is from flat. No hardware in here, so test/feel.c tests this exact file. By Jay Chugstein. MIT License.
// It carries an arrow that points up. The turning sensor swings the arrow, and gravity pulls it back, so it works at any angle you like to hold it.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef struct { float up[3], flat[3], bias[3], af[3], as[3], gf[3], gs[3], sum[3], still, turn; int n, way; bool on; } feel_t;
static float fl_(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void feel_axes(const feel_t *f, const float *v, float *x, float *y, float *z)      // chip to screen: x is right, y is down, z is out of the screen
{
    const int w = f->way; const float u = (w & 1) ? -v[w >> 1] : v[w >> 1], o = f->flat[2] < 0 ? -1.f : 1.f; *x = v[1 - (w >> 1)] * ((w >> 1) ? 1.f : -1.f) * ((w & 1) ? -1.f : 1.f) * o; *y = -u; *z = v[2] * o;
}
static void feel_flat(feel_t *f) { if (f->n > 40) for (int i = 0; i < 3; i++) f->flat[i] = f->sum[i] / f->n; else memcpy(f->flat, f->up, sizeof f->flat); }      // however it's been held since it last moved is flat
// a: thousandths of gravity. d: degrees a second. dt: seconds
static void feel_add(feel_t *f, const float a[3], const float d[3], float dt, bool seated)
{
    if (!f->on) { f->on = true; for (int i = 0; i < 3; i++) { f->up[i] = f->flat[i] = f->af[i] = f->as[i] = a[i]; f->gf[i] = f->gs[i] = d[i]; } f->still = 0; f->n = 0; }
    const float kf = fl_(dt / .06f, 0, 1), ks = fl_(dt / .35f, 0, 1); float ea = 0, eg = 0; for (int i = 0; i < 3; i++) { f->af[i] += (a[i] - f->af[i]) * kf; f->as[i] += (a[i] - f->as[i]) * ks; f->gf[i] += (d[i] - f->gf[i]) * kf; f->gs[i] += (d[i] - f->gs[i]) * ks; const float p = f->af[i] - f->as[i], q = f->gf[i] - f->gs[i]; ea += p * p; eg += q * q; }
    if (ea < 26 * 26 && eg < 4 * 4) f->still += dt; else { f->still = 0; f->n = 0; memset(f->sum, 0, sizeof f->sum); }
    if (f->still > .15f) { if (f->n >= 400) { for (int i = 0; i < 3; i++) f->sum[i] *= .5f; f->n /= 2; } for (int i = 0; i < 3; i++) f->sum[i] += a[i]; f->n++; }
    if (f->still > .5f && ea < 12 * 12 && eg < 2 * 2) for (int i = 0; i < 3; i++) f->bias[i] = fl_(f->bias[i] + (f->gs[i] - f->bias[i]) * dt / .8f, -12, 12);      // properly still: whatever the turning sensor says now is its own mistake
    const float k = dt * .0174533f; float w[3], u[3]; for (int i = 0; i < 3; i++) { w[i] = (d[i] - f->bias[i]) * k; u[i] = f->up[i]; } f->up[0] += u[1] * w[2] - u[2] * w[1]; f->up[1] += u[2] * w[0] - u[0] * w[2]; f->up[2] += u[0] * w[1] - u[1] * w[0];
    const float off = (sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) - 1000) / 60, tr = fl_(2.6f * dt / (1 + off * off), 0, 1); for (int i = 0; i < 3; i++) f->up[i] += (a[i] - f->up[i]) * tr;
    if (seated) { for (int i = 0; i < 2; i++) if (fabsf(f->as[i]) > 550 && fabsf(f->as[i]) > 1.6f * fabsf(f->as[1 - i])) { const int way = i * 2 + (f->as[i] < 0); if (way == f->way) f->turn = 0; else if ((f->turn += dt) > .8f) { f->way = way; f->turn = 0; } } }
}
static void feel_get(const feel_t *f, float *right, float *fwd)
{
    float x, y, z, a, b, c; feel_axes(f, f->up, &x, &y, &z); feel_axes(f, f->flat, &a, &b, &c); const float m = sqrtf(x * x + y * y + z * z) + 1, n = sqrtf(a * a + b * b + c * c) + 1; float p = (atan2f(y, z) - atan2f(b, c)) * 57.2958f; if (p > 180) p -= 360; if (p < -180) p += 360; *right = -(asinf(fl_(x / m, -1, 1)) - asinf(fl_(a / n, -1, 1))) * 57.2958f; *fwd = p;
}
