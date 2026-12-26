// The machine. By Jay Chugstein. Pin map and screen setup follow the POOM firmware (MIT, (c) 2026 THE POOM).
#include "hw.h"
#include "ui.h"
#include <math.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "heap_memory_layout.h"
#define PIN_SDA 0
#define PIN_SCL 1
#define PIN_LEDS 27
#define PIN_BUZZER 26
// the POOM's own Left + A + B watcher lives at the top of this memory while an app runs. leave it alone
SOC_RESERVE_MEMORY_REGION(0x50003E00, 0x50003FC0, poom_exit_watcher);

// ---------------------------------------------------------------- screen
static i2c_master_bus_handle_t s_bus; static i2c_master_dev_handle_t s_oled, s_imu; static uint8_t s_sent[1024]; static bool s_ok, s_fast = true;
static void add_(i2c_master_dev_handle_t *d, int a, int hz) { i2c_device_config_t c = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = a, .scl_speed_hz = hz }; i2c_master_bus_add_device(s_bus, &c, d); }
static void tx_(const uint8_t *b, int n) { if (i2c_master_transmit(s_oled, b, n, 100) == ESP_OK) return; if (s_fast) { s_fast = false; i2c_master_bus_rm_device(s_oled); add_(&s_oled, 0x3C, 100000); s_ok = false; i2c_master_transmit(s_oled, b, n, 100); } }
static void cmd_(const uint8_t *c, int n) { uint8_t b[32]; b[0] = 0; memcpy(b + 1, c, n); tx_(b, n + 1); }
void hw_screen(const uint8_t fb[1024]) { for (int p = 0; p < 8; p++) { const uint8_t *r = fb + p * 128; if (s_ok && !memcmp(r, s_sent + p * 128, 128)) continue; const uint8_t at[3] = { 0xB0 | p, 0x02, 0x10 }; cmd_(at, 3); uint8_t d[129]; d[0] = 0x40; memcpy(d + 1, r, 128); tx_(d, 129); memcpy(s_sent + p * 128, r, 128); } s_ok = true; }
void hw_dim(int how) { static int was = 0; if (how == was) return; was = how; const uint8_t a[2] = { 0x81, how ? 0x08 : 0xFF }, b[1] = { how == 2 ? 0xAE : 0xAF }; cmd_(a, 2); cmd_(b, 1); }

// ---------------------------------------------------------------- buttons
static const struct { uint8_t pin, k; } KEY[6] = { {7, K_U}, {24, K_D}, {3, K_L}, {23, K_R}, {28, K_A}, {9, K_B} }; static volatile uint8_t s_down, s_hit;
static volatile bool s_going;
void hw_menu(void) { s_going = true; const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL), *n = esp_ota_get_boot_partition(); if (p && (!n || n->address != p->address)) esp_ota_set_boot_partition(p); esp_restart(); }
static void keys_(void *a)
{
    static uint8_t c[6]; static int64_t both; for (int i = 0; i < 6; i++) { const bool on = !gpio_get_level(KEY[i].pin); if (on) { if (c[i] < 4) c[i]++; if (c[i] == 2 && !(s_down & KEY[i].k)) { s_down |= KEY[i].k; __atomic_fetch_or(&s_hit, KEY[i].k, __ATOMIC_RELAXED); } } else { if (c[i]) c[i]--; if (!c[i]) s_down &= ~KEY[i].k; } }
    const int64_t t = esp_timer_get_time(); if ((s_down & (K_L | K_A | K_B)) == (K_L | K_A | K_B)) { if (!both) both = t; else if (t - both > 5000000 && !s_going) esp_restart(); } else both = 0;
}
uint8_t hw_hits(uint8_t *held) { if (held) *held = s_down; return __atomic_exchange_n(&s_hit, 0, __ATOMIC_RELAXED); }

// ---------------------------------------------------------------- the nine lights. the total is held down so they never pull too much
static rmt_channel_handle_t s_rmt; static rmt_encoder_handle_t s_enc;
void hw_leds(const uint8_t q[27])
{
    static uint8_t b[27], was[27]; static bool have; int sum = 0; uint8_t o[27]; for (int i = 0; i < 27; i++) { o[i] = (q[i] * q[i] + 127) / 255; if (q[i] > 8 && !o[i]) o[i] = 1; sum += o[i]; } if (sum > 2300) for (int i = 0; i < 27; i++) o[i] = o[i] * 2300 / sum;
    if (have && !memcmp(o, was, 27)) return; if (rmt_tx_wait_all_done(s_rmt, 0) != ESP_OK) return; memcpy(was, o, 27); have = true; for (int i = 0; i < 9; i++) { b[i * 3] = o[i * 3 + 1]; b[i * 3 + 1] = o[i * 3]; b[i * 3 + 2] = o[i * 3 + 2]; } const rmt_transmit_config_t t = { .loop_count = 0 }; rmt_transmit(s_rmt, s_enc, b, 27, &t);
}

// ---------------------------------------------------------------- the buzzer (see synth.h)
#include "synth.h"
#define BLOCK 80
static portMUX_TYPE s_nmx = portMUX_INITIALIZER_UNLOCKED; static volatile bool s_mute; static i2s_chan_handle_t s_port;
static uint32_t ms_(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
void snd(int in, int ms, int f0, int f1, int vol, int kind) { taskENTER_CRITICAL(&s_nmx); sy_add((double)(ms_() + 26 + in), ms, f0, f1, vol, kind); taskEXIT_CRITICAL(&s_nmx); }
void hw_volume(int v) { sy_master = v < 0 ? 0 : v > 256 ? 256 : v; }
void hw_quiet(void) { s_mute = true; vTaskDelay(pdMS_TO_TICKS(40)); }
static void sound_(void *a) { static uint32_t b[BLOCK]; size_t n; sy_now = ms_(); for (;;) { const uint32_t now = ms_(); const int32_t d = (int32_t)(now + 16 - sy_now); if (d > 24 || d < -24) sy_now = now + 16; sy_block(b, BLOCK); if (s_mute) memset(b, 0, sizeof b); if (i2s_channel_write(s_port, b, sizeof b, &n, 100) != ESP_OK) vTaskDelay(pdMS_TO_TICKS(4)); } }
static void buzz_(void)
{
    sy_init(); i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER); cc.dma_desc_num = 4; cc.dma_frame_num = BLOCK / 2; cc.auto_clear = true;
    i2s_std_config_t c = { .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SY_FS / 2), .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO), .gpio_cfg = { .mclk = I2S_GPIO_UNUSED, .bclk = I2S_GPIO_UNUSED, .ws = I2S_GPIO_UNUSED, .dout = PIN_BUZZER, .din = I2S_GPIO_UNUSED } };
    c.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_512; if (i2s_new_channel(&cc, &s_port, NULL) != ESP_OK || i2s_channel_init_std_mode(s_port, &c) != ESP_OK || i2s_channel_enable(s_port) != ESP_OK) { ESP_LOGE("hamster", "no sound"); return; }
    static StackType_t st[2560 / sizeof(StackType_t)]; static StaticTask_t tcb; xTaskCreateStatic(sound_, "sound", sizeof st / sizeof *st, NULL, 20, st, &tcb);      // above everything, so it never stutters
}

// ---------------------------------------------------------------- the screen goes out by itself while the next picture is being drawn
static uint8_t s_next[1024]; static SemaphoreHandle_t s_go, s_free; static StaticSemaphore_t s_gob, s_freeb;
static void show_(void *a) { for (;;) { xSemaphoreTake(s_go, portMAX_DELAY); hw_screen(s_next); xSemaphoreGive(s_free); } }
void hw_show(const uint8_t fb[1024]) { xSemaphoreTake(s_free, portMAX_DELAY); memcpy(s_next, fb, 1024); xSemaphoreGive(s_go); }
void hw_wait(void) { xSemaphoreTake(s_free, portMAX_DELAY); xSemaphoreGive(s_free); }

// ---------------------------------------------------------------- the tilt, the way I'm Losing My Marbles feels it: the turning sensor does the quick part, and gravity keeps it honest
static bool ird_(uint8_t r, uint8_t *to, int n) { return i2c_master_transmit_receive(s_imu, &r, 1, to, n, 20) == ESP_OK; }
static bool iwr_(uint8_t r, uint8_t v) { const uint8_t b[2] = { r, v }; return i2c_master_transmit(s_imu, b, 2, 20) == ESP_OK; }
static volatile bool s_moves, s_seated, s_flat = true; static volatile uint8_t s_up = 2; static volatile float s_right, s_fwd; static portMUX_TYPE s_tmx = portMUX_INITIALIZER_UNLOCKED;
static bool imu_(void)
{
    uint8_t v = 0; if (!s_imu || !ird_(0x0F, &v, 1) || v != 0x6A) return false; iwr_(0x01, 0); if (!iwr_(0x12, 0x01)) return false; for (int i = 0; i < 25; i++) { vTaskDelay(pdMS_TO_TICKS(2)); if (ird_(0x12, &v, 1) && !(v & 1)) break; }
    return iwr_(0x12, 0x44) && iwr_(0x10, 0x50) && iwr_(0x11, 0x54) && ird_(0x10, &v, 1) && v == 0x50 && ird_(0x11, &v, 1) && v == 0x54;      // both 208 times a second, up to 2 g and 500 degrees a second
}
#include "feel.h"
static volatile float s_still;
static void feel_(void *q)
{
    static feel_t f; int bad = 0; int64_t was = esp_timer_get_time(); vTaskDelay(pdMS_TO_TICKS(60)); TickType_t tick = xTaskGetTickCount();
    for (;;) {
        if (!s_moves) { s_moves = imu_(); if (!s_moves) { vTaskDelay(pdMS_TO_TICKS(700)); tick = xTaskGetTickCount(); continue; } f.on = false; bad = 0; vTaskDelay(pdMS_TO_TICKS(120)); was = esp_timer_get_time(); tick = xTaskGetTickCount(); }
        vTaskDelayUntil(&tick, pdMS_TO_TICKS(5)); int16_t r[6]; if (!ird_(0x22, (uint8_t *)r, sizeof r)) { if (++bad > 40) s_moves = false; continue; } bad = 0; const int64_t now = esp_timer_get_time(); const float dt = fl_((now - was) * 1e-6f, .001f, .05f); was = now; float d[3], a[3]; for (int i = 0; i < 3; i++) { d[i] = r[i] * .0175f; a[i] = r[i + 3] * .061f; }
        f.way = s_up; feel_add(&f, a, d, dt, s_seated); s_up = f.way; if (s_flat) { s_flat = false; feel_flat(&f); } float x, y; feel_get(&f, &x, &y); taskENTER_CRITICAL(&s_tmx); s_right = x; s_fwd = y; s_still = f.still; taskEXIT_CRITICAL(&s_tmx);
    }
}
float hw_still(void) { return s_moves ? s_still : 9; }
bool hw_tilt(float *right, float *fwd) { taskENTER_CRITICAL(&s_tmx); *right = s_right; *fwd = s_fwd; taskEXIT_CRITICAL(&s_tmx); if (!s_moves) *right = *fwd = 0; return s_moves; }
void hw_level(void) { s_flat = true; }
uint8_t hw_seated(bool on) { s_seated = on; return s_up; }
void hw_upis(uint8_t u) { if (u < 4) s_up = u; }
void hw_init(void)
{
    i2c_master_bus_config_t bc = { .i2c_port = 0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL, .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true }; i2c_new_master_bus(&bc, &s_bus); add_(&s_oled, 0x3C, 400000); add_(&s_imu, 0x6B, 400000);
    static const uint8_t I[] = { 0xAE, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0xA1, 0xC8, 0xD5, 0x80, 0xDA, 0x12, 0x81, 0xFF, 0xA4, 0xDB, 0x40, 0x20, 0x02, 0x00, 0x10, 0x8D, 0x14, 0x2E, 0xA6 }; cmd_(I, sizeof I); static const uint8_t blank[1024]; hw_screen(blank); const uint8_t on = 0xAF; cmd_(&on, 1);
    for (int i = 0; i < 6; i++) { gpio_config_t c = { .pin_bit_mask = 1ULL << KEY[i].pin, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE }; gpio_config(&c); } esp_timer_create_args_t a = { .callback = keys_, .name = "keys" }; esp_timer_handle_t h; if (esp_timer_create(&a, &h) == ESP_OK) esp_timer_start_periodic(h, 5000);
    rmt_tx_channel_config_t tc = { .gpio_num = PIN_LEDS, .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 10000000, .mem_block_symbols = 48, .trans_queue_depth = 2 }; rmt_new_tx_channel(&tc, &s_rmt); rmt_bytes_encoder_config_t ec = { .bit0 = { .level0 = 1, .duration0 = 3, .level1 = 0, .duration1 = 9 }, .bit1 = { .level0 = 1, .duration0 = 9, .level1 = 0, .duration1 = 3 }, .flags.msb_first = 1 }; rmt_new_bytes_encoder(&ec, &s_enc); rmt_enable(s_rmt); buzz_();
    s_go = xSemaphoreCreateBinaryStatic(&s_gob); s_free = xSemaphoreCreateBinaryStatic(&s_freeb); xSemaphoreGive(s_free); static StackType_t s1[3072 / sizeof(StackType_t)], s2[3584 / sizeof(StackType_t)]; static StaticTask_t t1, t2; xTaskCreateStatic(show_, "show", sizeof s1 / sizeof *s1, NULL, 10, s1, &t1); xTaskCreateStatic(feel_, "feel", sizeof s2 / sizeof *s2, NULL, 12, s2, &t2);
}
