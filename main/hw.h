// The POOM's screen, buttons, lights, buzzer and motion chip (pins from the POOM's bsp_pong.h)
#pragma once
#include <stdbool.h>
#include <stdint.h>
void hw_init(void);
void hw_screen(const uint8_t fb[1024]);      // only before hw_show has been used
void hw_show(const uint8_t fb[1024]);        // sends it in the background. waits only if the last one is still going
void hw_wait(void);
void hw_dim(int how);
uint8_t hw_hits(uint8_t *held);       // buttons pressed since last time, and what's down now
void hw_leds(const uint8_t q[27]);
bool hw_tilt(float *right, float *fwd);      // degrees away from flat. false: the motion chip isn't answering
float hw_still(void);                 // seconds it's been held still
void hw_level(void);                  // however it's held now is flat
uint8_t hw_seated(bool on);           // on: notice which way up it's held. gives back which way that is
void hw_upis(uint8_t u);
void hw_volume(int v);                // 0 to 256
void hw_quiet(void);
void hw_menu(void);                   // back to the POOM's menu
