// Super Hamster Ball Jr: everything but the hardware. By Jay Chugstein. MIT License.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "ui.h"
// what's kept when it's switched off. reach: how far you've got (20 opens the stunt park). sound: S_OFF below, and the volume from 1 to 5 in the top half. dim: 0 bright lights 1 soft 2 off. view: how steeply you look down, in degrees. park: which dares are done. star: 1 finished 2 every star 4 the big star. best: your quickest time, in tenths of a second. bestpark: points in the stunt park. pins: the best roll. most: the most stars you've had in one go
typedef struct { uint8_t ver, reach, sound, up, view, dim, park, pins; uint8_t star[20]; uint16_t best[20]; uint32_t bestpark; uint8_t most[20]; } keep_t;
enum { S_OFF = 2 }; int g_volume(void);      // 0 to 256
extern keep_t KEEP; extern uint8_t LED[9][3]; extern bool g_leave, g_save, g_nochip; extern int g_fps; extern float g_still;      // g_still: seconds it's been held still
void g_begin(uint32_t ms);
void g_tilt(float right, float fwd);   // degrees away from how you were holding it
bool g_level(void);                    // true once: take how it's held now as flat
bool g_seated(void);                   // on a menu, where it's safe to notice which way up it's held
void g_frame(uint32_t ms, uint8_t hits, uint8_t held);
void snd(int in, int ms, int f0, int f1, int vol, int kind);
