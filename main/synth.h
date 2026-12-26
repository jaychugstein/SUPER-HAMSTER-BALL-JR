/* The game's sound, for a buzzer that only knows on and off. Every note is a row of full strength pulses at its own pitch, and how wide they are is how loud it is.
   Up to three notes share the pin by fitting their pulses in between each other's, so chords, slides and fades come out the way the computer version plays them.
   (Mixing it like a loudspeaker and switching the pin at 40000 a second gave the right notes, but the POOM's buzzer hardly made a sound.)
   Nothing in here knows about the chip, so it runs on a computer too. */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define SY_FS 20000
#define SY_NOTES 160
#define SY_STEP 40      /* fades and slides move on every 40 samples, 2 thousandths of a second */
#define SY_BITS 32      /* the pin can change 32 times in a sample, 640000 times a second */
#define SY_FULL 55      /* a note this strong is as loud as the buzzer goes */
#define SY_VOICES 10
#define SY_CUT 64       /* a note that is stopped fades out over this many samples, so it never clicks */
typedef struct { uint32_t at, end; int16_t f0, f1; uint16_t vol; uint8_t kind; bool on, ex; } qnote_t;      /* waiting its turn */
typedef struct { bool on, ex; uint8_t kind; uint16_t vol; int16_t f0; uint32_t at, n, len, slide, cut, per, next, wob, winc; int32_t e, k; } note_t;      /* being played */
static qnote_t s_q[SY_NOTES]; static note_t s_v[SY_VOICES]; static uint32_t sy_rnd = 0x1234567, sy_now;      /* the time in ms at the start of the next block */

static volatile int sy_master = 256;      // the volume: 256 is all of it
static uint16_t sy_wide[257];
static void sy_init(void) { for (int i = 0; i <= 256; i++) sy_wide[i] = (uint16_t)(65536 / 3.1415927f * asinf(powf(i / 256.f, .7f))); }      /* how much of each wave the pin is on, for a loudness of 0 to 256. half is as loud as it goes */
static void sy_stop(note_t *v, uint32_t in) { if (v->on && v->cut > v->n + in) { v->cut = v->n + in; if (v->len > v->cut + SY_CUT) v->len = v->cut + SY_CUT; } }
/* kind: 0 sine 1 triangle 2 square 3 saw 4 noise 5 an arcade machine, which has one voice. +8: dies away from the start */
static void sy_add(double at, int ms, int f0, int f1, int vol, int kind)
{
    if (f0 < 0 && ms > 0) { for (int i = 0; i < SY_NOTES; i++) { const int32_t d = (int32_t)(s_q[i].at - (uint32_t)at); if (s_q[i].on && s_q[i].f0 == f1 && d > -5 && d < 60) s_q[i].on = false; } for (int i = 0; i < SY_VOICES; i++) { const int32_t d = (int32_t)(s_v[i].at - (uint32_t)at); if (s_v[i].on && s_v[i].f0 == f1 && d > -5 && d < 60) sy_stop(&s_v[i], 0); } return; }      /* one note taken back */
    if (f0 < 0) { for (int i = 0; i < SY_NOTES; i++) s_q[i].on = false; for (int i = 0; i < SY_VOICES; i++) sy_stop(&s_v[i], 0); return; }      /* quiet, please */
    if (ms <= 0 || vol <= 0) return;
    const uint32_t t = at <= sy_now ? sy_now : (uint32_t)at; uint32_t far = 0; int k = -1;
    for (int i = 0; i < SY_NOTES; i++) { if (!s_q[i].on) { k = i; break; } if (s_q[i].at > far) { far = s_q[i].at; k = i; } }
    if (k < 0) return;      // full up, and nothing to push out
    if (!s_q[k].on || far > t) s_q[k] = (qnote_t){ t, t + ms, f0 > 9000 ? 9000 : f0, f1 > 9000 ? 9000 : f1, vol > 1000 ? 1000 : vol, kind & 7, true, kind >> 3 & 1 };
}
static int32_t sy_q16(float v) { return (int32_t)(v * 65536.f); }
static uint32_t sy_per(float f) { return (uint32_t)(SY_FS * SY_BITS * 256.f / (f < 40 ? 40 : f)); }      /* from one pulse to the next, in 256ths of a bit */
static void sy_wake(note_t *n, const qnote_t *q)
{
    *n = (note_t){ .on = true, .ex = q->ex, .kind = q->kind, .vol = q->vol, .f0 = q->f0, .at = q->at, .cut = 0x7FFFFFFF }; n->len = (uint32_t)((uint64_t)(q->end - q->at) * SY_FS / 1000); if (n->len < SY_STEP) n->len = SY_STEP; const float steps = (float)n->len / SY_STEP, f = q->f0 < 40 ? 40 : q->f0, g = q->f1 < 40 ? 40 : q->f1;
    n->per = sy_per(f); n->slide = f == g ? 65536 : sy_q16(powf(f / g, 1.f / steps)); n->e = (int32_t)n->vol << 12; const float v = n->vol / 1000.f; n->k = sy_q16(powf(.0001f / (v > .0002f ? v : .0002f), 1.f / steps)); n->winc = (f > 5000 ? 46 : f > 4100 && f < 4400 ? 70 : 24) * 65536 / (SY_FS / SY_STEP);
}
/* how strong a note is right now, times 4096. moves it on by one step */
static int32_t sy_level(note_t *q)
{
    int32_t e = q->e; const uint32_t p = q->n + SY_STEP / 2, L = q->len;
    if (q->ex) q->e = (int32_t)(((int64_t)q->e * q->k) >> 16);
    else { uint32_t a = q->kind == 4 ? L * 3 / 10 : L / 4, r = a; const uint32_t c = q->kind == 4 ? SY_FS * 12 / 100 : q->kind == 5 ? 20 : SY_FS * 12 / 1000; if (a > c) a = c; r = q->kind == 4 ? L / 4 : a; if (p < a) e = (int32_t)((int64_t)e * p / a); else if (p > L) e = 0; else if (p > L - r) e = (int32_t)((int64_t)e * (L - p) / r); }
    if (q->n > q->cut) { const uint32_t u = q->n - q->cut; e = u >= SY_CUT ? 0 : (int32_t)((int64_t)e * (SY_CUT - u) / SY_CUT); }
    if (q->kind == 4) { q->wob += q->winc; const uint32_t w = q->wob >> 7 & 511; e = (int32_t)((int64_t)e * (128 + (w < 256 ? w < 128 ? w * 2 : 511 - w * 2 : 0)) / 512); }      /* a hiss flutters */
    if (q->slide != 65536) q->per = (uint32_t)(((uint64_t)q->per * q->slide) >> 16);
    q->n += SY_STEP; if (q->n >= q->len) q->on = false; return e;
}
static void sy_on(uint32_t *o, uint32_t from, uint32_t to) { while (from < to) { const uint32_t w = from >> 5, b = from & 31; uint32_t n = 32 - b; if (n > to - from) n = to - from; o[w] |= (n == 32 ? 0xFFFFFFFFu : ((1u << n) - 1) << (32 - b - n)); from += n; } }      /* the first bit out is the top one */
/* the next n samples, 32 bits each, first bit on top (n * 1000 / SY_FS must be whole, and n a number of steps). true if there was anything to hear */
static uint8_t sy_arc[SY_VOICES];      /* which voices belong to an arcade machine */
static bool sy_block(uint32_t *out, int n)
{
    static uint32_t over; memset(out, 0, n * 4); bool any = false; if (over) { const uint32_t t = (uint32_t)n * 32; sy_on(out, 0, over < t ? over : t); over -= over < t ? over : t; any = true; }      /* a pulse left over from last time */
    for (int s = 0; s < n; s += SY_STEP) {
        const uint32_t t0 = sy_now, t1 = t0 + SY_STEP * 1000 / SY_FS, S = SY_STEP * SY_BITS;
        for (int i = 0; i < SY_NOTES; i++) {
            qnote_t *q = &s_q[i]; if (!q->on || (int32_t)(q->at - t1) >= 0) continue; q->on = false; if ((int32_t)(q->at - t0) < 0) { q->end += t0 - q->at; q->at = t0; }
            if (q->kind == 5) { for (int k = 0; k < SY_VOICES; k++) if (sy_arc[k]) s_v[k].on = false; if (q->f0 < 30) continue; }
            int k = 0, least = -1; uint32_t left = 0xFFFFFFFF; for (; k < SY_VOICES && s_v[k].on; k++) if (s_v[k].len - s_v[k].n < left) { left = s_v[k].len - s_v[k].n; least = k; } if (k == SY_VOICES) k = least;      /* all busy: the one nearest its end makes room */
            sy_wake(&s_v[k], q); sy_arc[k] = q->kind == 5; s_v[k].next = ((q->at - t0) * SY_FS / 1000 * SY_BITS + (uint32_t)k * 97 % 200) << 8;      /* not all at the same moment */
        }
        int32_t e[SY_VOICES], sum = 0; int top[3] = {-1, -1, -1};
        for (int k = 0; k < SY_VOICES; k++) { e[k] = 0; if (!s_v[k].on) continue; e[k] = sy_level(&s_v[k]); int c = k; for (int i = 0; i < 3; i++) if (c >= 0 && (top[i] < 0 || e[c] > e[top[i]])) { const int x = top[i]; top[i] = c; c = x; } }
        int32_t wide[3] = {0}; for (int i = 0; i < 3; i++) if (top[i] >= 0 && e[top[i]] * 14 >= e[top[0]]) { const int32_t v = e[top[i]] / (SY_FULL * 16); wide[i] = v <= 0 ? 0 : sy_wide[(v > 256 ? 256 : v) * sy_master >> 8]; sum += wide[i]; }
        if (sum > 36000) for (int i = 0; i < 3; i++) wide[i] = (int64_t)wide[i] * 36000 / sum;      /* room for everybody */
        for (int k = 0; k < SY_VOICES; k++) {
            note_t *q = &s_v[k]; if (!e[k] && !q->on) continue; int32_t w = 0; for (int i = 0; i < 3; i++) if (top[i] == k) w = wide[i];
            while (q->next < S << 8) {
                const uint32_t a = (q->next >> 8) + s * SY_BITS, b = a + (uint32_t)(((uint64_t)q->per * w) >> 24), T = (uint32_t)n * SY_BITS; if (b > a) { any = true; sy_on(out, a, b < T ? b : T); if (b > T && b - T > over) over = b - T; }
                uint32_t p = q->per; if (q->kind == 4) { sy_rnd ^= sy_rnd << 13; sy_rnd ^= sy_rnd >> 17; sy_rnd ^= sy_rnd << 5; p = p / 2 + (uint32_t)(((uint64_t)p * (sy_rnd >> 16)) >> 16); } q->next += p;
            }
            q->next -= S << 8;
        }
        sy_now = t1;
    }
    return any;
}
