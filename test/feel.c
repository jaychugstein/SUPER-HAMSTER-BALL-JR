// tests feel.h: different ways of holding it, a noisy hand, a chip with mistakes of its own
#include "../main/feel.h"
#include <stdio.h>
#include <stdlib.h>
#define D .0174533f
static float rn(void) { float s = 0; for (int i = 0; i < 6; i++) s += rand() / (float)RAND_MAX - .5f; return s * 1.41f; }
// attitude: pitch p (top edge up), then roll r of the right edge up. gravity's up arrow in the chip's axes, way 2
static void arrow(float p, float r, float *u) { u[0] = sinf(r * D); u[1] = cosf(r * D) * sinf(p * D); u[2] = cosf(r * D) * cosf(p * D); }
int main(void)
{
    int bad = 0; for (int pose = 0; pose < 5; pose++) for (int sd = 0; sd < 40; sd++) {
        srand(sd * 7 + pose); const float P = pose * 15; feel_t f = { .way = 2 }; float bias[3] = { rn() * 2, rn() * 2, rn() * 2 }, wp = 0, wr = 0, prev[3], worst = 0, end = 0, zero = 0; int nz = 0; arrow(P, 0, prev); float t = 0; bool lev = false; float P0 = P, R0 = 0;
        for (int i = 0; i < 200 * 40; i++, t += .005f) {
            wp += (-wp * .8f) * .005f + rn() * .035f; wr += (-wr * .8f) * .005f + rn() * .035f; float p = P + wp, r = wr; if (t > 6 && t < 30) { p += 14 * sinf((t - 6) * 2.1f); r += 14 * sinf((t - 6) * 2.9f); } float u[3]; arrow(p, r, u);
            // how it must have turned: w = u x du/dt is one that does it
            float w[3], du[3]; for (int k = 0; k < 3; k++) du[k] = (u[k] - prev[k]) / .005f; w[0] = -(u[1] * du[2] - u[2] * du[1]); w[1] = -(u[2] * du[0] - u[0] * du[2]); w[2] = -(u[0] * du[1] - u[1] * du[0]); memcpy(prev, u, sizeof u); float a[3], d[3]; for (int k = 0; k < 3; k++) { a[k] = u[k] * 1000 + rn() * 6; d[k] = -w[k] / D * -1 + bias[k] + rn() * .15f; d[k] = w[k] / D + bias[k] + rn() * .15f; }
            feel_add(&f, a, d, .005f, false); if (!lev && t > 1 && (f.still > 1.25f || t > 6)) { lev = true; feel_flat(&f); P0 = p; R0 = r; } if (!lev) continue; float x, y; feel_get(&f, &x, &y); const float ex = x + (r - R0), ey = y + (p - P0), e = sqrtf(ex * ex + ey * ey); if (t > 8 && t < 30 && e > worst) worst = e; if (t > 34) { zero += e; nz++; } end = e; }
        (void)end; zero /= nz; static float mw, mz; if (!sd) mw = mz = 0; if (worst > mw) mw = worst; if (zero > mz) mz = zero; if (sd == 39) { printf("held at %.0f: worst while rolling %.1f degrees, resting error %.1f\n", P, mw, mz); if (mw > 4 || mz > 1.6f) bad = 1; } }
    return bad;
}
