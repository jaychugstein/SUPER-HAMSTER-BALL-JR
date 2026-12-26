// Every noise in the game. By Jay Chugstein. MIT License.
// One small buzzer, so one clean note at a time: short, soft, and all in the same key. No hiss, no chords, and nothing low enough to rattle.
#pragma once
#include "game.h"
#include <math.h>
#define P_ 9                  // a pluck, like a little bell: strongest at the start, then it fades
#define G_ 1                  // a glide, from one note to another
static uint32_t a_now, a_till, a_rnd = 99; static int a_imp; static int a_r(int n) { a_rnd = a_rnd * 1103515245u + 12345u; return (int)((a_rnd >> 16) % (uint32_t)n); }      // a_now: the time, set once a picture
static const int16_t KEY_[9] = { 1047, 1175, 1319, 1568, 1760, 2093, 2349, 2637, 3136 };      // C D E G A C D E G. any two of these sound right together
// starts a sound. a more important one can't be cut off by a lesser one, and a new one always stops the old one cleanly. imp: 1 little things to 6 big moments
static bool start_(int imp, int ms) { if (KEEP.sound & S_OFF) return false; if ((int32_t)(a_till - a_now) > 0 && imp < a_imp) return false; a_imp = imp; a_till = a_now + ms; snd(0, 0, -1, 0, 0, 0); return true; }
static void note_(int in, int ms, int f, int loud) { snd(in, ms, f, f, loud, P_); }                 // loud: up to 55, which is as loud as the buzzer goes
static void glide_(int in, int ms, int f0, int f1, int loud) { snd(in, ms, f0, f1, loud, G_); }
static void tune_(const int8_t *n, int count, int step, int last) { for (int i = 0; i < count; i++) if (n[i] >= 0) note_(i * step, i == count - 1 ? last : step - 6, KEY_[n[i]], 48); }      // -1: a rest
// menus
static void a_tick(void) { if (start_(1, 30)) note_(0, 30, 2093, 30); }
static void a_yes(void) { if (start_(3, 130)) { note_(0, 50, 1568, 40); note_(56, 90, 2093, 44); } }
static void a_no(void) { if (start_(3, 190)) { note_(0, 70, 1319, 38); note_(80, 110, 1047, 38); } }
// stars
static void a_seed(int streak) { if (start_(2, 100)) note_(0, 110, KEY_[streak > 8 ? 8 : streak], 46); }      // a run of them climbs
static void a_flower(void) { static const int8_t N[] = { 7, 5, 7, 8 }; if (start_(5, 460)) tune_(N, 4, 80, 240); }
static void a_allseeds(void) { static const int8_t N[] = { 5, 6, 4, -1, 7, 8 }; if (start_(6, 760)) tune_(N, 6, 90, 320); }
static void a_star(int i) { if (start_(4, 160)) note_(0, 170, KEY_[3 + i * 2 > 8 ? 8 : 3 + i * 2], 48); }
// rolling about
static void a_go(void) { if (start_(4, 260)) { note_(0, 70, 1568, 44); note_(80, 200, 2349, 48); } }
static void a_boost(void) { if (start_(2, 150)) glide_(0, 150, 1175, 2349, 40); }
static void a_skid(float v) { if (start_(2, 120)) glide_(0, v > 12 ? 140 : 90, 1760, 1319, 32); }
static void a_zoom(void) { if (start_(3, 210)) glide_(0, 210, 1319, 3136, 42); }
static void a_boing(void) { if (start_(3, 170)) glide_(0, 170, 1047, 2349, 46); }
static void a_thud(float hard) { if (hard > 3 && start_(1, 45)) glide_(0, 45, 1175, 980, hard > 12 ? 40 : 14 + (int)(hard * 2.1f)); }
static void a_ratchet(int ms) { if (!start_(5, ms)) return; int t = 0, g = 130, k = 0; while (t < ms) { note_(t, 22, KEY_[k++ & 1 ? 3 : 4], 40); t += g; g = g * 86 / 100; if (g < 40) g = 40; } }      // the wheel, winding up
static void a_fall(void) { if (start_(5, 620)) glide_(0, 620, 2637, 1000, 38); }
static void a_splat(void) { if (start_(5, 60)) glide_(0, 60, 1319, 980, 46); }
// things he meets
static void a_squeak(void) { if (start_(3, 130)) { glide_(0, 60, 1760, 2637, 40); glide_(64, 66, 2637, 2093, 38); } }
static void a_meow(void) { if (start_(3, 270)) { glide_(0, 90, 1319, 1976, 42); glide_(92, 180, 1976, 1319, 40); } }
static void a_clonk(void) { if (start_(3, 60)) note_(0, 70, 1047, 48); }
static void a_crunch(void) { if (start_(4, 110)) { glide_(0, 40, 1568, 1047, 48); note_(50, 60, 1175, 44); } }
// Mr. Cheeks
static void a_chomp(void) { if (start_(5, 130)) { glide_(0, 50, 1568, 1000, 50); note_(80, 50, 1047, 42); } }
static void a_munch(int side) { if (start_(5, 180)) { glide_(0, 46, side ? 1319 : 1175, side ? 1175 : 1047, 38); note_(150, 34, side ? 1175 : 1047, 26); } }
static void a_uhoh(void) { if (start_(5, 340)) { note_(0, 120, 1319, 46); note_(150, 190, 1047, 46); } }
static void a_swell(int ms) { if (start_(5, ms)) glide_(0, ms, 1047, 2637, 36); }
static void a_spit(void) { if (start_(5, 130)) glide_(0, 130, 1319, 3136, 50); }
static void a_glass(void) { if (start_(5, 70)) glide_(0, 70, 1760, 1000, 50); }
static void a_slide(int ms) { if (!start_(5, ms)) return; for (int t = 0, k = 0; t + 90 <= ms; t += 130, k++) glide_(t, 90, 2349 - k * 130, 2200 - k * 130, 24); }      // a squeaky window
static void a_drop(void) { if (start_(5, 280)) glide_(0, 280, 2349, 1047, 38); }
static void a_burp(void) { if (start_(5, 330)) { glide_(0, 90, 1000, 1175, 44); glide_(94, 230, 1175, 980, 46); } }
static void a_goal(void) { static const int8_t N[] = { 3, 1, 4, -1, 5, 7 }; if (start_(6, 760)) tune_(N, 6, 90, 320); }
static void a_oops(void) { if (start_(4, 220)) { note_(0, 80, 2093, 34); note_(96, 130, 1760, 34); } }
// bowling, the title, and the crowd
static void a_pin(void) { if (start_(4, 40)) note_(0, 45, KEY_[2 + a_r(4)], 46); }
static void a_strike(void) { static const int8_t N[] = { 5, 3, 5, 7, -1, 8 }; if (start_(6, 800)) tune_(N, 6, 95, 340); }
static void a_gutter(void) { static const int8_t N[] = { 3, 2, 1, 0 }; if (start_(5, 640)) tune_(N, 4, 130, 260); }
static void a_letter(int i) { if (start_(1, 60)) note_(0, 60, KEY_[i > 8 ? 8 : i], 32); }      // a name, popping up
static void a_cheer(void) { static const int8_t N[] = { 5, 7, 6, 8 }; if (start_(1, 330)) tune_(N, 4, 70, 130); }      // only if nothing better's playing
