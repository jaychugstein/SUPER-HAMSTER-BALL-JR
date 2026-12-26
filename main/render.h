// Solid 3D on a 128 x 64 screen, for a chip with no maths unit. By Jay Chugstein. MIT License.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifndef FAR_
#define FAR_ 160                // how far off you can still see the ground, and things on it
#define NEARBY_ 60             // and the stars
#endif
#define F 78                   // how wide the view is
#define PI 3.14159265f
typedef struct { float x, y, z; } v3;
static inline v3 V(float x, float y, float z) { return (v3){ x, y, z }; }
static inline float dot3(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
enum { K_SKY, K_TOP, K_SIDE, K_FRONT, K_FLAT, K_BTOP, K_BSIDE, K_ZTOP, K_ZSIDE, K_PIC, K_FAST, K_JUMP };      // B: things in the way. Z: the bouncy ones
typedef struct { uint8_t w, h; const uint64_t *on, *in; } pic_t;      // a picture: which dots are white, and which are there at all
#define GONE 16              // in the table: this square is a hole
typedef struct { int w, d; const uint8_t *edge; int stride, steep; bool calm; } tiles_t;      // for a K_TOP: how many squares, and which sides of each you could fall off (1 left 2 right 4 near 8 far). no table: all the way round
extern uint32_t r_tick; void r_pic(v3 a, v3 b, v3 c, v3 d, const pic_t *p, bool flip);
extern v3 r_cam, r_rt, r_up, r_fw; extern int r_look;
extern uint16_t r_dep[8192]; extern uint8_t r_kind[8192];
void r_begin(int look);
v3 r_view(v3 p); v3 r_turn(v3 p);
void r_quad(v3 a, v3 b, v3 c, v3 d, int kind, int on, const tiles_t *t);      // a b c d go round. the pattern runs a to b, and a to d
void r_finish(void);           // the lines round things
